// Based on ACE Anvil, Copyright (C) 2024 acemod, https://github.com/acemod/ACE-Anvil
// Changed by zJanny (Klang des Krieges), 2026-12-19. GPL-2.0-or-later, see license.txt
modded class SCR_CharacterDamageManagerComponent : SCR_DamageManagerComponent
{
	bool KDK_NeedsCPR()
	{
		if (!m_ACE_Medical_Vitals)
			return false;

		ACE_Medical_EVitalStateID state = m_ACE_Medical_Vitals.GetVitalStateID();
		return state == ACE_Medical_EVitalStateID.CARDIAC_ARREST || state == ACE_Medical_EVitalStateID.RESUSCITATION;
	}
}

modded class ACE_Medical_VitalStateThresholdTransition
{
	override bool ShouldBePerformed(ACE_Medical_CharacterContext context, float timeSlice)
	{
		bool crossedThreshold = super.ShouldBePerformed(context, timeSlice);
		if (ACE_Medical_VitalStateInverseThresholdTransition.Cast(this))
			return crossedThreshold;

		return crossedThreshold && context.m_pDamageManager.ACE_Medical_WasSecondChanceGranted() && !context.m_pVitals.WasRevived();
	}
}

modded class ACE_Medical_ReviveTransition
{
	override void OnPerform(ACE_Medical_CharacterContext context)
	{
		super.OnPerform(context);
		context.m_pDamageManager.RegenVirtualHitZone(context.m_pDamageManager.GetResilienceHitZone());
	}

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
		if (!character || !character.GetCharacterController() || character.GetCharacterController().GetLifeState() != ECharacterLifeState.INCAPACITATED)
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

modded class SCR_CharacterResilienceHitZone
{
	override float ComputeEffectiveDamage(notnull BaseDamageContext damageContext, bool isDOT)
	{
		float damage = super.ComputeEffectiveDamage(damageContext, isDOT);
		if (damageContext.damageType == EDamageType.HEALING)
		{
			SCR_CharacterDamageManagerComponent manager = SCR_CharacterDamageManagerComponent.Cast(GetHitZoneContainer());
			if (manager && manager.KDK_NeedsCPR())
				return 0;
		}

		return damage;
	}
}
