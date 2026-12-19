modded class ACE_Medical_BloodLossDamageEffect
{
	override protected float ComputeEffectiveTotalBloodLoss(float timeSlice, SCR_ExtendedDamageManagerComponent dmgManager)
	{
		float bloodLoss = super.ComputeEffectiveTotalBloodLoss(timeSlice, dmgManager);
		SCR_CharacterDamageManagerComponent characterDamageManager = SCR_CharacterDamageManagerComponent.Cast(dmgManager);
		if (!characterDamageManager || characterDamageManager.ACE_Medical_WasSecondChanceGranted())
			return bloodLoss;

		return characterDamageManager.GetBloodHitZone().GetTotalBleedingAmount() * timeSlice;
	}
}

modded class SCR_CharacterDamageManagerComponent : SCR_DamageManagerComponent
{
	override void ACE_Medical_UpdateResilienceRegenScale()
	{
		super.ACE_Medical_UpdateResilienceRegenScale();

		if (!s_ACE_Medical_Core_Settings)
			return;

		if (KDK_NeedsCPR() || GetBloodHitZone().GetDamageState() == ECharacterBloodState.UNCONSCIOUS)
			m_fACE_Medical_ResilienceRegenScale = 0;
		else
			m_fACE_Medical_ResilienceRegenScale = s_ACE_Medical_Core_Settings.m_fDefaultResilienceRegenScale;

		if (ACE_Medical_WasSecondChanceGranted())
			m_fACE_Medical_ResilienceRegenScale = Math.Min(m_fACE_Medical_ResilienceRegenScale, s_ACE_Medical_Core_Settings.m_fSecondChanceResilienceRegenScale);
	}

	bool KDK_NeedsCPR()
	{
		if (!m_ACE_Medical_Vitals)
			return false;

		ACE_Medical_EVitalStateID state = m_ACE_Medical_Vitals.GetVitalStateID();
		return state == ACE_Medical_EVitalStateID.CARDIAC_ARREST || state == ACE_Medical_EVitalStateID.RESUSCITATION;
	}

	override bool ACE_Medical_CanApplyEpinephrine(out SCR_EConsumableFailReason failReason)
	{
		if (!super.ACE_Medical_CanApplyEpinephrine(failReason))
			return false;

		if (!KDK_NeedsCPR())
			return true;

		failReason = SCR_EConsumableFailReason.KDK_MEDICAL_CPR_REQUIRED;
		return false;
	}
}

modded class ACE_Medical_VitalStateThresholdTransition
{
	override bool ShouldBePerformed(ACE_Medical_CharacterContext context, float timeSlice)
	{
		bool crossedThreshold = super.ShouldBePerformed(context, timeSlice);
		return crossedThreshold && context.m_pDamageManager.ACE_Medical_WasSecondChanceGranted() && !context.m_pVitals.WasRevived();
	}
}

modded class ACE_Medical_ReviveTransition
{
	override bool ShouldBePerformed(ACE_Medical_CharacterContext context, float timeSlice)
	{
		if (!context.m_pVitals.IsCPRPerformed())
		{
			context.m_fCPRSuccessCheckTimerS = 0;
			return false;
		}

		return super.ShouldBePerformed(context, timeSlice);
	}
}

modded class ACE_Medical_CPRUserAction
{
	protected bool KDK_CanResuscitate(IEntity patient)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(patient);
		if (!character)
			return false;

		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(character.GetDamageManager());
		if (!damageManager)
			return false;

		return damageManager.KDK_NeedsCPR();
	}

	override bool CanBeShownScript(IEntity user)
	{
		return KDK_CanResuscitate(GetOwner()) && super.CanBeShownScript(user);
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return KDK_CanResuscitate(GetOwner()) && super.CanBePerformedScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (KDK_CanResuscitate(pOwnerEntity))
			super.PerformAction(pOwnerEntity, pUserEntity);
	}
}

[BaseContainerProps()]
modded class ACE_Medical_ConsumableAmmoniumCarbonate
{
	override bool CanApplyEffect(notnull IEntity target, notnull IEntity user, out SCR_EConsumableFailReason failReason)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(target);
		if (!character)
			return false;

		SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(character.GetDamageManager());
		if (!damageManager || damageManager.ACE_Medical_WasSecondChanceGranted())
			return false;

		return super.CanApplyEffect(target, user, failReason);
	}

	override bool CanApplyEffectToHZ(notnull IEntity target, notnull IEntity user, ECharacterHitZoneGroup group, out SCR_EConsumableFailReason failReason = SCR_EConsumableFailReason.NONE)
	{
		return CanApplyEffect(target, user, failReason) && super.CanApplyEffectToHZ(target, user, group, failReason);
	}

	override void ApplyEffect(notnull IEntity target, notnull IEntity user, IEntity item, ItemUseParameters animParams)
	{
		SCR_EConsumableFailReason reason;
		if (CanApplyEffect(target, user, reason))
			super.ApplyEffect(target, user, item, animParams);
	}
}
