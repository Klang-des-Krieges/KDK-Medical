sealed class KDK_MedicalServerManager
{
	protected static const int TICK_INTERVAL_MS = 500;
	protected static const int MAX_TRIAGE_MARKERS = 12;

	protected static ref KDK_MedicalServerManager s_Instance;
	protected static bool s_bImmediateSyncQueued;

	protected ref map<int, bool> m_mWasMedicSent = new map<int, bool>();
	protected ref map<int, string> m_mLastUnconsciousSync = new map<int, string>();
	protected ref map<int, int> m_mLastUnconsciousTick = new map<int, int>();

	static void Start(notnull SCR_BaseGameMode gameMode)
	{
		Stop();

		s_Instance = new KDK_MedicalServerManager();
		gameMode.GetOnGameModeEnd().Insert(OnGameModeEnd);
		GetGame().GetCallqueue().CallLater(s_Instance.Tick, TICK_INTERVAL_MS, true);
		KDK_MedicalConfig.Log("Server-Manager gestartet");
	}

	static void Stop()
	{
		if (!s_Instance)
			return;

		GetGame().GetCallqueue().Remove(s_Instance.Tick);
		s_bImmediateSyncQueued = false;
		s_Instance = null;
	}

	protected static void OnGameModeEnd(SCR_GameModeEndData endData)
	{
		Stop();
	}

	static void SchedulePlayerSync(IEntity character)
	{
		if (!Replication.IsServer() || !s_Instance || s_bImmediateSyncQueued)
			return;

		s_bImmediateSyncQueued = true;
		GetGame().GetCallqueue().CallLater(RunImmediateSync, 50, false);
	}

	protected static void RunImmediateSync()
	{
		s_bImmediateSyncQueued = false;
		if (s_Instance)
			s_Instance.Tick();
	}

	static bool HasFriendlyResponderNearby(IEntity character)
	{
		if (!character)
			return false;

		float radius = KDK_MedicalConfig.GetMedicCheckRadiusMeters();
		if (radius <= 0)
			return false;

		float radiusSq = radius * radius;
		vector origin = character.GetOrigin();

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return false;

		array<int> playerIds = {};
		playerManager.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			SCR_ChimeraCharacter other = SCR_ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			if (!other || other == character)
				continue;

			CharacterControllerComponent controller = other.GetCharacterController();
			if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE)
				continue;

			if (!KDK_MedicalHelper.AreFriendly(character, other))
				continue;

			if (vector.DistanceSq(origin, other.GetOrigin()) > radiusSq)
				continue;

			array<SCR_ConsumableEffectBase> supplies = {};
			if (KDK_MedicalHelper.IsMedic(other, supplies) || KDK_MedicalHelper.CanHelpPatient(other, character, supplies))
				return true;
		}

		return false;
	}

	void Tick()
	{
		if (!Replication.IsServer())
			return;

		ChimeraWorld world = GetGame().GetWorld();
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!world || !playerManager)
			return;

		float worldTime = world.GetWorldTime();
		float radius = KDK_MedicalConfig.GetMedicCheckRadiusMeters();
		float radiusSq = radius * radius;

		array<int> playerIds = {};
		playerManager.GetPlayers(playerIds);

		array<SCR_PlayerController> controllers = {};
		array<SCR_ChimeraCharacter> chars = {};
		array<SCR_CharacterControllerComponent> charControllers = {};
		array<SCR_CharacterDamageManagerComponent> damageManagers = {};
		array<bool> isAliveList = {};
		array<bool> isIncapList = {};
		array<bool> isMedicList = {};
		array<ref array<SCR_ConsumableEffectBase>> supplyList = {};
		array<bool> isCriticalList = {};
		array<bool> isBleedingList = {};

		foreach (int playerId : playerIds)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(playerManager.GetPlayerController(playerId));
			SCR_ChimeraCharacter ch = SCR_ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			if (!pc || !ch)
				continue;

			SCR_CharacterControllerComponent cc = SCR_CharacterControllerComponent.Cast(ch.GetCharacterController());
			SCR_CharacterDamageManagerComponent dm = SCR_CharacterDamageManagerComponent.Cast(ch.GetDamageManager());
			if (!cc || !dm)
				continue;

			dm.KDK_UpdatePostRevivePenalty(worldTime);

			ECharacterLifeState lifeState = cc.GetLifeState();
			bool alive = lifeState == ECharacterLifeState.ALIVE;
			bool incap = lifeState == ECharacterLifeState.INCAPACITATED;
			array<SCR_ConsumableEffectBase> supplies = {};
			bool medic = alive && KDK_MedicalHelper.IsMedic(ch, supplies);
			supplyList.Insert(supplies);
			bool critical = incap && dm.ACE_Medical_WasSecondChanceGranted();
			bool bleeding = incap && dm.IsBleeding();

			controllers.Insert(pc);
			chars.Insert(ch);
			charControllers.Insert(cc);
			damageManagers.Insert(dm);
			isAliveList.Insert(alive);
			isIncapList.Insert(incap);
			isMedicList.Insert(medic);
			isCriticalList.Insert(critical);
			isBleedingList.Insert(bleeding);
		}

		int count = controllers.Count();
		int nowTick = System.GetTickCount();

		for (int i = 0; i < count; i++)
		{
			SCR_PlayerController pc = controllers[i];
			int pid = pc.GetPlayerId();

			if (isIncapList[i] && damageManagers[i].KDK_IsCriticalTimedOut())
			{
				KDK_MedicalConfig.Log(string.Format("Spieler %1 kritisch abgelaufen (Timeout)", pid));
				KDK_MedicalHelper.KillWithOriginalInstigator(damageManagers[i]);
				continue;
			}

			if (isIncapList[i] && isCriticalList[i])
			{
				bool responderIsMedic;
				int nearestDistMeters = FindNearestResponderMeters(i, count, chars, isAliveList, isMedicList, supplyList, radiusSq, responderIsMedic);
				bool isCritical = isCriticalList[i];
				bool isBeingTreated = damageManagers[i].KDK_IsBeingTreated();
				int remainingMs = 0;
				if (nearestDistMeters >= 0)
					remainingMs = charControllers[i].KDK_GetServerGiveUpRemainingMs(true);

				string syncKey = string.Format("%1|%2|%3|%4|%5", isCritical, nearestDistMeters, responderIsMedic, isBeingTreated, remainingMs > 0);
				string prevKey;
				m_mLastUnconsciousSync.Find(pid, prevKey);
				int lastTick;
				m_mLastUnconsciousTick.Find(pid, lastTick);

				if (syncKey != prevKey || System.GetTickCount(lastTick) >= 1500)
				{
					m_mLastUnconsciousSync.Set(pid, syncKey);
					m_mLastUnconsciousTick.Set(pid, nowTick);
					pc.KDK_SendUnconsciousState(isCritical, nearestDistMeters, responderIsMedic, isBeingTreated, remainingMs);
				}
			}
			else
			{
				m_mLastUnconsciousSync.Remove(pid);
				m_mLastUnconsciousTick.Remove(pid);
			}

			if (isMedicList[i])
			{
				array<float> flatCoords = {};
				array<int> bleedingStates = {};
				CollectTriageMarkers(i, count, chars, isCriticalList, isBleedingList, radiusSq, flatCoords, bleedingStates);
				m_mWasMedicSent.Set(pid, true);
				pc.KDK_SendTriageMarkers(true, flatCoords, bleedingStates);
			}
			else
			{
				bool wasMedic;
				if (m_mWasMedicSent.Find(pid, wasMedic) && wasMedic)
				{
					m_mWasMedicSent.Set(pid, false);
					array<float> emptyCoords = {};
					array<int> emptyStates = {};
					pc.KDK_SendTriageMarkers(false, emptyCoords, emptyStates);
				}
			}
		}
	}

	protected int FindNearestResponderMeters(int targetIdx, int count, array<SCR_ChimeraCharacter> chars, array<bool> isAliveList, array<bool> isMedicList, array<ref array<SCR_ConsumableEffectBase>> supplyList, float radiusSq, out bool responderIsMedic)
	{
		if (radiusSq <= 0)
			return -1;

		SCR_ChimeraCharacter target = chars[targetIdx];
		vector origin = target.GetOrigin();
		float bestSq = radiusSq + 1.0;
		responderIsMedic = false;
		bool found = false;

		for (int j = 0; j < count; j++)
		{
			if (j == targetIdx || !isAliveList[j] || (responderIsMedic && !isMedicList[j]))
				continue;

			SCR_ChimeraCharacter candidate = chars[j];
			if (!KDK_MedicalHelper.AreFriendly(target, candidate))
				continue;

			float distSq = vector.DistanceSq(origin, candidate.GetOrigin());
			if (distSq > radiusSq || (!isMedicList[j] && !KDK_MedicalHelper.CanHelpPatient(candidate, target, supplyList[j])))
				continue;

			if (distSq < bestSq || (isMedicList[j] && !responderIsMedic))
			{
				responderIsMedic = isMedicList[j];
				bestSq = distSq;
				found = true;
			}
		}

		if (!found)
			return -1;

		return Math.Round(Math.Sqrt(bestSq));
	}

	protected void CollectTriageMarkers(
		int medicIdx,
		int count,
		array<SCR_ChimeraCharacter> chars,
		array<bool> isCriticalList,
		array<bool> isBleedingList,
		float radiusSq,
		notnull array<float> flatCoords,
		notnull array<int> bleedingStates)
	{
		if (radiusSq <= 0)
			return;

		SCR_ChimeraCharacter medic = chars[medicIdx];
		vector medicOrigin = medic.GetOrigin();

		array<int> candidateIndices = {};
		array<float> candidateDistSq = {};

		for (int j = 0; j < count; j++)
		{
			if (j == medicIdx || !isCriticalList[j])
				continue;

			SCR_ChimeraCharacter patient = chars[j];
			if (!KDK_MedicalHelper.AreFriendly(medic, patient))
				continue;

			float distSq = vector.DistanceSq(medicOrigin, patient.GetOrigin());
			if (distSq > radiusSq)
				continue;

			int insertAt = candidateIndices.Count();
			for (int k = 0; k < candidateDistSq.Count(); k++)
			{
				if (distSq < candidateDistSq[k])
				{
					insertAt = k;
					break;
				}
			}

			candidateIndices.InsertAt(j, insertAt);
			candidateDistSq.InsertAt(distSq, insertAt);

			if (candidateIndices.Count() > MAX_TRIAGE_MARKERS)
			{
				candidateIndices.Resize(MAX_TRIAGE_MARKERS);
				candidateDistSq.Resize(MAX_TRIAGE_MARKERS);
			}
		}

		foreach (int idx : candidateIndices)
		{
			vector pos = chars[idx].GetOrigin();
			flatCoords.Insert(pos[0]);
			flatCoords.Insert(pos[1]);
			flatCoords.Insert(pos[2]);
			if (isBleedingList[idx])
				bleedingStates.Insert(1);
			else
				bleedingStates.Insert(0);
		}
	}
}

modded class SCR_BaseGameMode
{
	override protected void OnGameStart()
	{
		super.OnGameStart();

		if (Replication.IsServer())
			KDK_MedicalServerManager.Start(this);
	}
}
