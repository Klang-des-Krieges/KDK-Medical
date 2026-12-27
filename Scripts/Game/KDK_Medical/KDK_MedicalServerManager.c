sealed class KDK_MedicalResponderEntry
{
	IEntity m_Character;
	int m_iTick;
	bool m_bMedic;
	ref array<SCR_ConsumableEffectBase> m_aSupplies = {};
}

sealed class KDK_MedicalServerManager
{
	protected static const int TICK_INTERVAL_MS = 500;
	protected static const int RESPONDER_CACHE_MS = 2000;

	protected static ref KDK_MedicalServerManager s_Instance;
	protected static bool s_bImmediateSyncQueued;
	protected static ref map<int, ref KDK_MedicalResponderEntry> s_mResponderCache = new map<int, ref KDK_MedicalResponderEntry>();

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
		s_mResponderCache.Clear();
		s_Instance = null;
	}

	protected static void OnGameModeEnd(SCR_GameModeEndData endData)
	{
		Stop();
	}

	static void SchedulePlayerSync(IEntity character)
	{
		if (!Replication.IsServer() || !s_Instance || s_bImmediateSyncQueued || !character)
			return;

		if (GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(character) <= 0)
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

		array<int> livingIds = {};
		array<SCR_ChimeraCharacter> livingCharacters = {};
		CollectLivingPlayers(livingIds, livingCharacters);

		bool responderIsMedic;
		return FindNearestResponderMeters(character, livingIds, livingCharacters, responderIsMedic) >= 0;
	}

	protected static void CollectLivingPlayers(notnull array<int> livingIds, notnull array<SCR_ChimeraCharacter> livingCharacters)
	{
		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return;

		array<int> playerIds = {};
		playerManager.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			if (!character)
				continue;

			CharacterControllerComponent controller = character.GetCharacterController();
			if (!controller || controller.GetLifeState() != ECharacterLifeState.ALIVE)
				continue;

			livingIds.Insert(playerId);
			livingCharacters.Insert(character);
		}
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
		PruneResponderCache();

		array<int> playerIds = {};
		playerManager.GetPlayers(playerIds);

		array<SCR_PlayerController> criticalControllers = {};
		array<SCR_ChimeraCharacter> criticalCharacters = {};
		array<SCR_CharacterDamageManagerComponent> criticalDamageManagers = {};

		foreach (int playerId : playerIds)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(playerManager.GetPlayerController(playerId));
			if (!pc)
				continue;

			SCR_ChimeraCharacter ch = SCR_ChimeraCharacter.Cast(playerManager.GetPlayerControlledEntity(playerId));
			SCR_CharacterControllerComponent cc;
			SCR_CharacterDamageManagerComponent dm;
			if (ch)
			{
				cc = SCR_CharacterControllerComponent.Cast(ch.GetCharacterController());
				dm = SCR_CharacterDamageManagerComponent.Cast(ch.GetDamageManager());
			}

			if (cc && dm)
			{
				dm.KDK_UpdatePostRevivePenalty(worldTime);

				if (cc.GetLifeState() == ECharacterLifeState.INCAPACITATED)
				{
					if (dm.KDK_UpdateCriticalTimeout())
					{
						KDK_MedicalConfig.Log(string.Format("Spieler %1 kritisch abgelaufen (Timeout)", playerId));
						KDK_MedicalHelper.KillWithOriginalInstigator(dm);
						continue;
					}

					if (dm.ACE_Medical_WasSecondChanceGranted())
					{
						criticalControllers.Insert(pc);
						criticalCharacters.Insert(ch);
						criticalDamageManagers.Insert(dm);
						continue;
					}
				}
			}

			if (m_mLastUnconsciousSync.Contains(playerId))
			{
				pc.KDK_SendUnconsciousState(false, -1, false, false, KDK_EMedicalPatientState.CRITICAL);
				ForgetUnconsciousSync(playerId);
			}
		}

		int nowTick = System.GetTickCount();

		array<int> livingIds = {};
		array<SCR_ChimeraCharacter> livingCharacters = {};
		if (!criticalControllers.IsEmpty())
			CollectLivingPlayers(livingIds, livingCharacters);

		foreach (int i, SCR_PlayerController pc : criticalControllers)
		{
			int pid = pc.GetPlayerId();
			bool responderIsMedic;
			int nearestDistMeters = FindNearestResponderMeters(criticalCharacters[i], livingIds, livingCharacters, responderIsMedic);
			bool isBeingTreated = criticalDamageManagers[i].KDK_IsBeingTreated();
			int patientState = criticalDamageManagers[i].KDK_GetPatientState();

			string syncKey = string.Format("%1|%2|%3|%4", nearestDistMeters, responderIsMedic, isBeingTreated, patientState);
			string prevKey;
			m_mLastUnconsciousSync.Find(pid, prevKey);
			int lastTick;
			m_mLastUnconsciousTick.Find(pid, lastTick);

			if (syncKey != prevKey || System.GetTickCount(lastTick) >= 1500)
			{
				m_mLastUnconsciousSync.Set(pid, syncKey);
				m_mLastUnconsciousTick.Set(pid, nowTick);
				pc.KDK_SendUnconsciousState(true, nearestDistMeters, responderIsMedic, isBeingTreated, patientState);
			}
		}

		for (int i = m_mLastUnconsciousSync.Count() - 1; i >= 0; i--)
		{
			int syncedId = m_mLastUnconsciousSync.GetKey(i);
			if (!playerIds.Contains(syncedId))
				ForgetUnconsciousSync(syncedId);
		}
	}

	protected void ForgetUnconsciousSync(int playerId)
	{
		m_mLastUnconsciousSync.Remove(playerId);
		m_mLastUnconsciousTick.Remove(playerId);
	}

	protected static int FindNearestResponderMeters(notnull IEntity patient, notnull array<int> livingIds, notnull array<SCR_ChimeraCharacter> livingCharacters, out bool responderIsMedic)
	{
		responderIsMedic = false;
		float radius = KDK_MedicalConfig.GetMedicCheckRadiusMeters();
		float radiusSq = radius * radius;
		float bestSq = radiusSq + 1.0;
		bool found = false;
		vector origin = patient.GetOrigin();

		foreach (int i, SCR_ChimeraCharacter candidate : livingCharacters)
		{
			if (radius <= 0)
				break;

			if (candidate == patient)
				continue;

			float distSq = vector.DistanceSq(origin, candidate.GetOrigin());
			if (distSq > radiusSq)
				continue;

			if (!KDK_MedicalHelper.AreFriendly(patient, candidate))
				continue;

			int playerId = livingIds[i];
			KDK_MedicalResponderEntry entry = GetResponderEntry(playerId, candidate);
			if (responderIsMedic && !entry.m_bMedic)
				continue;

			if (!entry.m_bMedic && !KDK_MedicalHelper.CanHelpPatient(candidate, patient, entry.m_aSupplies))
				continue;

			if (distSq < bestSq || (entry.m_bMedic && !responderIsMedic))
			{
				responderIsMedic = entry.m_bMedic;
				bestSq = distSq;
				found = true;
			}
		}

		if (found)
			return Math.Round(Math.Sqrt(bestSq));

		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
		if (damageManager && damageManager.ACE_Medical_WasSecondChanceGranted() && damageManager.KDK_IsBeingTreated())
			return 0;

		return -1;
	}

	protected static KDK_MedicalResponderEntry GetResponderEntry(int playerId, notnull IEntity character)
	{
		KDK_MedicalResponderEntry entry;
		if (s_mResponderCache.Find(playerId, entry) && entry.m_Character == character && System.GetTickCount(entry.m_iTick) < RESPONDER_CACHE_MS)
			return entry;

		entry = new KDK_MedicalResponderEntry();
		entry.m_Character = character;
		entry.m_iTick = System.GetTickCount();
		entry.m_bMedic = KDK_MedicalHelper.IsMedic(character, entry.m_aSupplies);
		s_mResponderCache.Set(playerId, entry);
		return entry;
	}

	protected static void PruneResponderCache()
	{
		for (int i = s_mResponderCache.Count() - 1; i >= 0; i--)
		{
			if (System.GetTickCount(s_mResponderCache.GetElement(i).m_iTick) >= RESPONDER_CACHE_MS)
				s_mResponderCache.RemoveElement(i);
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
