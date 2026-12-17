modded class SCR_CharacterDamageManagerComponent : SCR_DamageManagerComponent
{
	protected bool m_bKDK_PostRevivePenaltyActive;
	protected float m_fKDK_PostRevivePenaltyEndTimeMS = -float.INFINITY;
	protected bool m_bKDK_PostReviveMorphineDone;
	protected bool m_bKDK_PostReviveMedkitDone;

	void KDK_StartPostRevivePenalty()
	{
		if (!Replication.IsServer() || !GetOwner())
			return;

		float durationSeconds = KDK_MedicalConfig.Get().postRevivePenaltyDurationSeconds;
		if (durationSeconds <= 0)
			return;

		ChimeraWorld world = GetOwner().GetWorld();
		if (!world)
			return;

		m_bKDK_PostRevivePenaltyActive = true;
		m_fKDK_PostRevivePenaltyEndTimeMS = world.GetWorldTime() + durationSeconds * 1000.0;
		m_bKDK_PostReviveMorphineDone = false;
		m_bKDK_PostReviveMedkitDone = false;

		if (m_ACE_Medical_PainHitZone && m_ACE_Medical_PainHitZone.GetHealthScaled() > 0.35)
			m_ACE_Medical_PainHitZone.SetHealthScaled(0.30);

		SCR_CharacterStaminaComponent stamina = SCR_CharacterStaminaComponent.Cast(GetOwner().FindComponent(SCR_CharacterStaminaComponent));
		if (stamina)
			stamina.KDK_ApplyInitialPostReviveExhaustion();

		KDK_NotifyOwnerPostRevivePenalty(true, Math.Round(durationSeconds * 1000.0));
	}

	void KDK_OnMorphineApplied(IEntity user)
	{
		if (!Replication.IsServer() || !m_bKDK_PostRevivePenaltyActive)
			return;

		if (!KDK_MedicalHelper.IsMedic(user))
			return;

		m_bKDK_PostReviveMorphineDone = true;
		KDK_TryClearPostRevivePenalty();
	}

	void KDK_OnMedicalKitHealed(IEntity user)
	{
		if (!Replication.IsServer() || !m_bKDK_PostRevivePenaltyActive)
			return;

		if (!KDK_MedicalHelper.IsMedic(user))
			return;

		m_bKDK_PostReviveMedkitDone = true;
		KDK_TryClearPostRevivePenalty();
	}

	protected void KDK_TryClearPostRevivePenalty()
	{
		if (!m_bKDK_PostReviveMorphineDone)
			return;

		if (m_bKDK_PostReviveMedkitDone || ACE_Medical_GetHealthScaled() >= 0.99)
			KDK_ClearPostRevivePenalty();
	}

	void KDK_UpdatePostRevivePenalty(float worldTime)
	{
		if (!Replication.IsServer() || !m_bKDK_PostRevivePenaltyActive)
			return;

		if (worldTime >= m_fKDK_PostRevivePenaltyEndTimeMS || IsDestroyed())
			KDK_ClearPostRevivePenalty();
	}

	void KDK_ClearPostRevivePenalty()
	{
		if (!m_bKDK_PostRevivePenaltyActive)
			return;

		m_bKDK_PostRevivePenaltyActive = false;
		m_fKDK_PostRevivePenaltyEndTimeMS = -float.INFINITY;
		m_bKDK_PostReviveMorphineDone = false;
		m_bKDK_PostReviveMedkitDone = false;

		if (Replication.IsServer() && m_ACE_Medical_PainHitZone && !IsDestroyed())
			m_ACE_Medical_PainHitZone.SetHealthScaled(1.0);

		if (Replication.IsServer())
			KDK_NotifyOwnerPostRevivePenalty(false, 0);
	}

	bool KDK_IsPostRevivePenaltyActive()
	{
		return m_bKDK_PostRevivePenaltyActive;
	}

	protected void KDK_NotifyOwnerPostRevivePenalty(bool active, int remainingMs)
	{
		if (!GetOwner())
			return;

		PlayerManager playerManager = GetGame().GetPlayerManager();
		if (!playerManager)
			return;

		int playerId = playerManager.GetPlayerIdFromControlledEntity(GetOwner());
		if (playerId <= 0)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(playerManager.GetPlayerController(playerId));
		if (pc)
			pc.KDK_SendPostRevivePenalty(active, remainingMs);
	}
}

modded class SCR_HealSupportStationComponent : SCR_BaseDamageHealSupportStationComponent
{
	override void OnExecutedServer(notnull IEntity actionOwner, notnull IEntity actionUser, notnull SCR_BaseUseSupportStationAction action)
	{
		super.OnExecutedServer(actionOwner, actionUser, action);

		if (!GetOwner() || !GetOwner().FindComponent(ACE_Medical_MedicalKitInventoryStorageComponent))
			return;

		SCR_BaseDamageHealSupportStationAction damageHealAction = SCR_BaseDamageHealSupportStationAction.Cast(action);
		if (!damageHealAction)
			return;

		SCR_CharacterDamageManagerComponent targetDamageManager = SCR_CharacterDamageManagerComponent.Cast(damageHealAction.GetActionDamageManager());
		if (targetDamageManager)
			targetDamageManager.KDK_OnMedicalKitHealed(actionUser);
	}
}

modded class SCR_CharacterStaminaComponent
{
	protected bool m_bKDK_ApplyingStaminaPenalty;

	void KDK_ApplyInitialPostReviveExhaustion()
	{
		float cap = KDK_MedicalConfig.GetPostReviveInitialStaminaCap();
		float current = GetStamina();
		if (current > cap)
			AddStamina(cap - current);
	}

	override void OnStaminaDrain(float pDrain)
	{
		super.OnStaminaDrain(pDrain);

		if (pDrain >= 0 || m_bKDK_ApplyingStaminaPenalty)
			return;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		bool penaltyActive = false;
		if (owner == SCR_PlayerController.GetLocalControlledEntity())
		{
			penaltyActive = KDK_MedicalClientState.IsPostRevivePenaltyActive();
		}
		else if (Replication.IsServer())
		{
			SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(owner.FindComponent(SCR_CharacterDamageManagerComponent));
			if (damageManager)
				penaltyActive = damageManager.KDK_IsPostRevivePenaltyActive();
		}

		if (!penaltyActive)
			return;

		float extraFactor = KDK_MedicalConfig.GetPostReviveStaminaDrainMultiplier() - 1.0;
		if (extraFactor <= 0)
			return;

		m_bKDK_ApplyingStaminaPenalty = true;
		AddStamina(pDrain * extraFactor);
		m_bKDK_ApplyingStaminaPenalty = false;
	}
}
