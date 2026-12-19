[BaseContainerProps()]
modded class ACE_Medical_ConsumableMorphine : SCR_ConsumableEffectHealthItems
{
	protected static const float KDK_VANILLA_MORPHINE_REGEN_SPEED = 0.5;
	protected static const float KDK_VANILLA_MORPHINE_REGEN_DURATION = 25.0;

	override bool CanApplyEffect(notnull IEntity target, notnull IEntity user, out SCR_EConsumableFailReason failReason)
	{
		ChimeraCharacter targetChar = ChimeraCharacter.Cast(target);
		if (!targetChar)
			return false;

		SCR_CharacterDamageManagerComponent targetDamageManager = SCR_CharacterDamageManagerComponent.Cast(targetChar.GetDamageManager());
		if (!targetDamageManager)
			return false;

		if (targetDamageManager.FindDamageEffectOfType(ACE_Medical_MorphineDamageEffect) || targetDamageManager.FindDamageEffectOfType(SCR_MorphineDamageEffect))
		{
			failReason = SCR_EConsumableFailReason.ALREADY_APPLIED;
			return false;
		}

		if (targetDamageManager.ACE_Medical_IsInPain() || targetDamageManager.KDK_IsPostRevivePenaltyActive())
			return true;

		array<HitZone> hitZones = {};
		targetDamageManager.GetPhysicalHitZones(hitZones);
		foreach (HitZone hitZone : hitZones)
		{
			SCR_RegeneratingHitZone regenHitZone = SCR_RegeneratingHitZone.Cast(hitZone);
			if (!regenHitZone)
				continue;

			if (regenHitZone.GetDamageState() != EDamageState.UNDAMAGED)
				return true;
		}

		failReason = SCR_EConsumableFailReason.UNDAMAGED;
		return false;
	}

	override void AddConsumableDamageEffects(notnull ChimeraCharacter char, IEntity instigator)
	{
		super.AddConsumableDamageEffects(char, instigator);

		SCR_CharacterDamageManagerComponent damageMgr = SCR_CharacterDamageManagerComponent.Cast(char.GetDamageManager());
		if (!damageMgr)
			return;

		SCR_MorphineDamageEffect physicalEffect = new SCR_MorphineDamageEffect();
		physicalEffect.SetInstigator(Instigator.CreateInstigator(instigator));
		physicalEffect.SetDamageType(physicalEffect.GetDefaultDamageType());
		physicalEffect.SetAffectedHitZone(damageMgr.GetDefaultHitZone());
		physicalEffect.SetDPS(-KDK_VANILLA_MORPHINE_REGEN_SPEED);
		physicalEffect.SetMaxDuration(KDK_VANILLA_MORPHINE_REGEN_DURATION);
		damageMgr.AddDamageEffect(physicalEffect);

		damageMgr.KDK_OnMorphineApplied(instigator);
	}

	override ItemUseParameters GetAnimationParameters(IEntity item, notnull IEntity target, ECharacterHitZoneGroup group = ECharacterHitZoneGroup.VIRTUAL)
	{
		ItemUseParameters itemUseParams = super.GetAnimationParameters(item, target, group);
		if (itemUseParams)
			itemUseParams.SetAllowMovementDuringAction(true);

		return itemUseParams;
	}
}

modded class ACE_Medical_PainScreenEffect : SCR_BaseScreenEffect
{
	override void DisplayControlledEntityChanged(IEntity from, IEntity to)
	{
		if (!m_SelectedMode && KDK_MedicalConfig.IsClientSynced())
			SetPainEffectType(KDK_MedicalConfig.GetPainEffectType());

		super.DisplayControlledEntityChanged(from, to);
	}

	override protected void UpdateEnablePainEffect()
	{
		if (!m_SelectedMode || !m_DamageManager || !m_CharController)
			return;

		if (KDK_MedicalClientState.IsPostRevivePenaltyActive() && m_DamageManager.ACE_Medical_IsInPain() && m_CharController.GetLifeState() == ECharacterLifeState.ALIVE)
			m_SelectedMode.EnableEffect(true);
		else
			m_SelectedMode.TerminateEffect();
	}

	override void SetPainEffectType(ACE_Medical_EPainEffectType type)
	{
		if (type == ACE_Medical_EPainEffectType.NONE)
		{
			ClearEffects();
			m_SelectedMode = null;
			return;
		}

		super.SetPainEffectType(type);

		if (!m_SelectedMode)
			return;

		SCR_ChimeraCharacter char = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!char)
			return;

		m_SelectedMode.InitEffect(char, m_wRoot);
		m_CharController = SCR_CharacterControllerComponent.Cast(char.GetCharacterController());
		m_DamageManager = SCR_CharacterDamageManagerComponent.Cast(char.GetDamageManager());
		if (m_DamageManager)
		{
			if (m_PainHitZone)
				m_PainHitZone.GetOnDamageStateChanged().Remove(OnPainStateChanged);

			m_PainHitZone = m_DamageManager.ACE_Medical_GetPainHitZone();
			if (m_PainHitZone)
				m_PainHitZone.GetOnDamageStateChanged().Insert(OnPainStateChanged);
		}

		UpdateEnablePainEffect();
	}

	void KDK_RefreshPainEffect()
	{
		UpdateEnablePainEffect();
	}
}
