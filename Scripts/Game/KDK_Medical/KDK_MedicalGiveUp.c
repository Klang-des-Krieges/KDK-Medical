// Based on ACE Anvil, Copyright (C) 2024 acemod, https://github.com/acemod/ACE-Anvil
// Changed by zJanny (Klang des Krieges), 2026-12-17 to 2027-01-01. GPL-2.0-or-later, see license.txt
modded class SCR_CharacterControllerComponent
{
	protected int m_iKDK_ServerIncapTick = -1;
	protected int m_iKDK_MedicalIncapTick = -1;

	override void OnLifeStateChanged(ECharacterLifeState previousLifeState, ECharacterLifeState newLifeState, bool isJIP)
	{
		bool wasSecondChance = false;
		SCR_CharacterDamageManagerComponent damageManager;

		if (Replication.IsServer() && previousLifeState != newLifeState)
		{
			SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
			if (ownerChar)
				damageManager = SCR_CharacterDamageManagerComponent.Cast(ownerChar.GetDamageManager());

			if (damageManager)
				wasSecondChance = damageManager.ACE_Medical_WasSecondChanceGranted();
		}

		super.OnLifeStateChanged(previousLifeState, newLifeState, isJIP);

		if (Replication.IsServer() && previousLifeState != newLifeState)
		{
			switch (newLifeState)
			{
				case ECharacterLifeState.INCAPACITATED:
				{
					m_iKDK_ServerIncapTick = System.GetTickCount();
					if (damageManager)
						damageManager.KDK_NoteIncapacitated();

					KDK_MedicalServerManager.SchedulePlayerSync(GetOwner());
					break;
				}

				case ECharacterLifeState.ALIVE:
				{
					m_iKDK_ServerIncapTick = -1;
					if (previousLifeState == ECharacterLifeState.INCAPACITATED && wasSecondChance && damageManager)
						damageManager.KDK_StartPostRevivePenalty();

					KDK_MedicalServerManager.SchedulePlayerSync(GetOwner());
					break;
				}

				case ECharacterLifeState.DEAD:
				{
					if (previousLifeState == ECharacterLifeState.INCAPACITATED && wasSecondChance && damageManager)
						KDK_LogGiveUpLockBypass(damageManager);

					m_iKDK_ServerIncapTick = -1;
					if (damageManager)
						damageManager.KDK_ClearPostRevivePenalty();

					KDK_MedicalServerManager.SchedulePlayerSync(GetOwner());
					break;
				}
			}
		}

		if (previousLifeState != newLifeState)
		{
			if (newLifeState == ECharacterLifeState.INCAPACITATED)
				m_iKDK_MedicalIncapTick = System.GetTickCount();
			else
				m_iKDK_MedicalIncapTick = -1;
		}

		if (KDK_Medical_IsLocalPlayerCharacter() && newLifeState != ECharacterLifeState.INCAPACITATED)
			KDK_MedicalClientState.ClearUnconsciousState();
	}

	protected bool KDK_Medical_IsLocalPlayerCharacter()
	{
		IEntity localEntity = SCR_PlayerController.GetLocalControlledEntity();
		return localEntity && localEntity == GetOwner();
	}

	protected void KDK_LogGiveUpLockBypass(notnull SCR_CharacterDamageManagerComponent damageManager)
	{
		if (damageManager.KDK_WasKillRequested() || m_iKDK_ServerIncapTick < 0)
			return;

		if (System.GetTickCount(m_iKDK_ServerIncapTick) >= KDK_MedicalConfig.GetCriticalGiveUpDelaySeconds() * 1000)
			return;

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(GetOwner());
		if (playerId <= 0 || !KDK_MedicalServerManager.HasFriendlyResponderNearby(GetOwner()))
			return;

		KDK_MedicalConfig.Log(string.Format("Spieler %1 ist waehrend der Aufgeben-Sperre ohne Schaden, Timeout oder gueltiges Aufgeben gestorben (moegliche Umgehung)", playerId), true);
	}

	int KDK_Medical_GetGiveUpBlockRemainingMs()
	{
		if (GetLifeState() != ECharacterLifeState.INCAPACITATED)
			return -1;

		if (KDK_Medical_IsLocalPlayerCharacter())
		{
			if (!KDK_MedicalClientState.IsLocalCritical())
				return -1;

			if (!KDK_MedicalClientState.HasFriendlyResponderNearby())
				return 0;

			if (m_iKDK_MedicalIncapTick < 0)
				m_iKDK_MedicalIncapTick = System.GetTickCount();

			int delayMs = KDK_MedicalClientState.GetCurrentLockDurationMs();
			int remaining = delayMs - System.GetTickCount(m_iKDK_MedicalIncapTick);
			if (remaining < 0)
				remaining = 0;

			return remaining;
		}

		if (Replication.IsServer() && KDK_IsServerCritical())
			return KDK_GetServerGiveUpRemainingMs();

		return -1;
	}

	bool KDK_IsServerCritical()
	{
		SCR_ChimeraCharacter ownerChar = SCR_ChimeraCharacter.Cast(GetOwner());
		if (!ownerChar)
			return false;

		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(ownerChar.GetDamageManager());
		return damageManager && damageManager.ACE_Medical_WasSecondChanceGranted();
	}

	int KDK_GetServerGiveUpRemainingMs()
	{
		if (GetLifeState() != ECharacterLifeState.INCAPACITATED)
			return 0;

		if (!KDK_MedicalServerManager.HasFriendlyResponderNearby(GetOwner()))
			return 0;

		if (m_iKDK_ServerIncapTick < 0)
			m_iKDK_ServerIncapTick = System.GetTickCount();

		int remaining = KDK_MedicalConfig.GetCriticalGiveUpDelaySeconds() * 1000 - System.GetTickCount(m_iKDK_ServerIncapTick);
		if (remaining < 0)
			remaining = 0;

		return remaining;
	}
}

modded class PauseMenuUI
{
	protected static const float KDK_MEDICAL_PAUSE_UPDATE_INTERVAL_S = 0.25;

	protected SCR_ButtonTextComponent m_KDK_MedicalRespawnButton;
	protected bool m_bKDK_MedicalRespawnBlocked;
	protected float m_fKDK_MedicalUpdateTimer;

	override void OnMenuOpen()
	{
		super.OnMenuOpen();

		m_KDK_MedicalRespawnButton = null;
		m_bKDK_MedicalRespawnBlocked = false;
		m_fKDK_MedicalUpdateTimer = 0;

		if ("KDK_RespawnLogic".ToType())
			return;

		m_KDK_MedicalRespawnButton = SCR_ButtonTextComponent.GetButtonText("Respawn", m_wRoot);
		if (m_KDK_MedicalRespawnButton)
			KDK_MedicalUpdateRespawnButton(true);
	}

	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		if (!m_KDK_MedicalRespawnButton)
			return;

		m_fKDK_MedicalUpdateTimer += tDelta;
		if (m_fKDK_MedicalUpdateTimer < KDK_MEDICAL_PAUSE_UPDATE_INTERVAL_S)
			return;

		m_fKDK_MedicalUpdateTimer = 0;
		KDK_MedicalUpdateRespawnButton(false);
	}

	override protected bool CanRespawn()
	{
		if (!"KDK_RespawnLogic".ToType() && KDK_MedicalHelper.GetLocalGiveUpBlockRemainingMs() > 0)
			return false;

		return super.CanRespawn();
	}

	protected void KDK_MedicalUpdateRespawnButton(bool menuOpened)
	{
		bool blocked = KDK_MedicalHelper.GetLocalGiveUpBlockRemainingMs() > 0;
		if (!menuOpened && blocked == m_bKDK_MedicalRespawnBlocked)
			return;

		m_bKDK_MedicalRespawnBlocked = blocked;
		m_KDK_MedicalRespawnButton.SetEnabled(!blocked);
	}
}

modded class SCR_RespawnComponent
{
	override void RequestPlayerSuicide()
	{
		if (m_PlayerController)
		{
			SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(m_PlayerController.GetControlledEntity());
			if (character)
			{
				CharacterControllerComponent controller = character.GetCharacterController();
				if (controller && controller.GetLifeState() == ECharacterLifeState.INCAPACITATED && KDK_MedicalClientState.IsLocalCritical())
				{
					SCR_PlayerController pc = SCR_PlayerController.Cast(m_PlayerController);
					if (pc)
					{
						pc.KDK_RequestGiveUp();
						return;
					}
				}
			}
		}

		super.RequestPlayerSuicide();
	}
}

modded class SCR_PlayerController : PlayerController
{
	protected static const int KDK_GIVEUP_REQUEST_INTERVAL_MS = 500;

	protected bool m_bKDK_MedicalConfigSent;
	protected int m_iKDK_LastGiveUpRequestTick;

	override protected void OnInit(IEntity owner)
	{
		super.OnInit(owner);

		if (!GetGame().InPlayMode())
			return;

		if (Replication.IsServer())
			GetGame().GetCallqueue().CallLater(KDK_SyncClientConfig, 500, false);
	}

	override void OnControlledEntityChanged(IEntity from, IEntity to)
	{
		super.OnControlledEntityChanged(from, to);

		if (Replication.IsServer() && to)
		{
			if (!m_bKDK_MedicalConfigSent)
				KDK_SyncClientConfig();

			KDK_SendPostRevivePenalty(false, 0);
		}

		if (GetGame().GetPlayerController() == this)
		{
			KDK_MedicalClientState.ClearUnconsciousState();
			KDK_MedicalClientState.SetPostRevivePenalty(false, 0);
			KDK_ApplyPainEffectTypeToHud();
		}
	}

	void KDK_SyncClientConfig()
	{
		if (!Replication.IsServer())
			return;

		m_bKDK_MedicalConfigSent = true;
		KDK_MedicalConfigData cfg = KDK_MedicalConfig.Get();
		KDK_SendClientConfig(
			cfg.criticalGiveUpDelaySeconds,
			cfg.giveUpHoldSeconds,
			cfg.medicTreatmentSpeedMultiplier,
			cfg.ResolvePainEffectType(),
			cfg.postReviveStaminaDrainMultiplier,
			cfg.postReviveInitialStaminaCap
		);
	}

	void KDK_RequestGiveUp()
	{
		if (Replication.IsServer())
			RpcAsk_KDK_RequestGiveUp();
		else
			Rpc(RpcAsk_KDK_RequestGiveUp);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void RpcAsk_KDK_RequestGiveUp()
	{
		if (!Replication.IsServer())
			return;

		if (m_iKDK_LastGiveUpRequestTick != 0 && System.GetTickCount(m_iKDK_LastGiveUpRequestTick) < KDK_GIVEUP_REQUEST_INTERVAL_MS)
			return;

		m_iKDK_LastGiveUpRequestTick = System.GetTickCount();

		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(GetControlledEntity());
		if (!character)
			return;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller || controller.GetLifeState() != ECharacterLifeState.INCAPACITATED)
			return;

		if (!controller.KDK_IsServerCritical())
			return;

		if (controller.KDK_GetServerGiveUpRemainingMs() > 0)
			return;

		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(character.GetDamageManager());
		if (!damageManager)
			return;

		KDK_MedicalConfig.Log(string.Format("Spieler %1 gibt auf (kritisch=%2)", GetPlayerId(), damageManager.ACE_Medical_WasSecondChanceGranted()));
		KDK_MedicalHelper.KillWithOriginalInstigator(damageManager);
	}

	void KDK_SendClientConfig(int criticalDelay, float holdSeconds, float medicSpeed, int painEffectType, float staminaMult, float staminaCap)
	{
		if (!Replication.IsServer())
			return;

		if (GetGame().GetPlayerController() == this)
			RpcDo_KDK_MedicalSyncClientConfig(criticalDelay, holdSeconds, medicSpeed, painEffectType, staminaMult, staminaCap);
		else
			Rpc(RpcDo_KDK_MedicalSyncClientConfig, criticalDelay, holdSeconds, medicSpeed, painEffectType, staminaMult, staminaCap);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_KDK_MedicalSyncClientConfig(int criticalDelay, float holdSeconds, float medicSpeed, int painEffectType, float staminaMult, float staminaCap)
	{
		KDK_MedicalConfig.ApplyClientSync(criticalDelay, holdSeconds, medicSpeed, painEffectType, staminaMult, staminaCap);
		KDK_ApplyPainEffectTypeToHud();
	}

	void KDK_SendUnconsciousState(bool isCritical, int nearestResponderDistMeters, bool responderIsMedic, bool isBeingTreated, int patientState)
	{
		if (!Replication.IsServer())
			return;

		if (GetGame().GetPlayerController() == this)
			RpcDo_KDK_MedicalUnconsciousState(isCritical, nearestResponderDistMeters, responderIsMedic, isBeingTreated, patientState);
		else
			Rpc(RpcDo_KDK_MedicalUnconsciousState, isCritical, nearestResponderDistMeters, responderIsMedic, isBeingTreated, patientState);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_KDK_MedicalUnconsciousState(bool isCritical, int nearestResponderDistMeters, bool responderIsMedic, bool isBeingTreated, int patientState)
	{
		KDK_MedicalClientState.SetUnconsciousState(isCritical, nearestResponderDistMeters, responderIsMedic, isBeingTreated, patientState);
	}

	void KDK_SendPostRevivePenalty(bool active, int remainingMs)
	{
		if (!Replication.IsServer())
			return;

		if (GetGame().GetPlayerController() == this)
			RpcDo_KDK_MedicalPostRevivePenalty(active, remainingMs);
		else
			Rpc(RpcDo_KDK_MedicalPostRevivePenalty, active, remainingMs);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void RpcDo_KDK_MedicalPostRevivePenalty(bool active, int remainingMs)
	{
		KDK_MedicalClientState.SetPostRevivePenalty(active, remainingMs);
		KDK_ApplyPainEffectTypeToHud();

		if (active)
		{
			IEntity controlled = GetControlledEntity();
			if (controlled)
			{
				SCR_CharacterStaminaComponent stamina = SCR_CharacterStaminaComponent.Cast(controlled.FindComponent(SCR_CharacterStaminaComponent));
				if (stamina)
					stamina.KDK_ApplyInitialPostReviveExhaustion();
			}
		}
	}

	protected void KDK_ApplyPainEffectTypeToHud()
	{
		SCR_HUDManagerComponent hudManager = SCR_HUDManagerComponent.Cast(FindComponent(SCR_HUDManagerComponent));
		if (!hudManager)
			return;

		array<BaseInfoDisplay> displays = {};
		hudManager.GetInfoDisplays(displays);

		SCR_ScreenEffectsManager effectsManager;
		foreach (BaseInfoDisplay display : displays)
		{
			effectsManager = SCR_ScreenEffectsManager.Cast(display);
			if (effectsManager)
				break;
		}

		if (!effectsManager)
			return;

		array<BaseInfoDisplay> effects = {};
		effectsManager.GetInfoDisplays(effects);
		foreach (BaseInfoDisplay effect : effects)
		{
			ACE_Medical_PainScreenEffect painEffect = ACE_Medical_PainScreenEffect.Cast(effect);
			if (!painEffect)
				continue;

			painEffect.SetPainEffectType(KDK_MedicalConfig.GetPainEffectType());
			painEffect.KDK_RefreshPainEffect();
			break;
		}
	}
}
