modded enum SCR_EConsumableFailReason
{
	KDK_MEDICAL_MEDIC_ONLY,
	KDK_MEDICAL_CPR_REQUIRED
}

[BaseContainerProps()]
modded class ACE_Medical_ConsumableMedication
{
	override bool CanApplyEffect(notnull IEntity target, notnull IEntity user, out SCR_EConsumableFailReason failReason)
	{
		if (m_eDeviceType == SCR_EConsumableType.ACE_MEDICAL_EPINEPHRINE_INJECTOR)
		{
			if (!KDK_MedicalHelper.IsMedic(user))
			{
				failReason = SCR_EConsumableFailReason.KDK_MEDICAL_MEDIC_ONLY;
				return false;
			}

			SCR_CharacterDamageManagerComponent manager = SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
			if (manager && manager.KDK_NeedsCPR())
			{
				failReason = SCR_EConsumableFailReason.KDK_MEDICAL_CPR_REQUIRED;
				return false;
			}
		}

		return super.CanApplyEffect(target, user, failReason);
	}

	override bool CanApplyEffectToHZ(notnull IEntity target, notnull IEntity user, ECharacterHitZoneGroup group, out SCR_EConsumableFailReason failReason = SCR_EConsumableFailReason.NONE)
	{
		return CanApplyEffect(target, user, failReason) && super.CanApplyEffectToHZ(target, user, group, failReason);
	}

	override void ApplyEffect(notnull IEntity target, notnull IEntity user, IEntity item, ItemUseParameters animParams)
	{
		SCR_EConsumableFailReason reason;
		if (!CanApplyEffect(target, user, reason))
			return;

		super.ApplyEffect(target, user, item, animParams);
		if (Replication.IsServer() && m_eDeviceType == SCR_EConsumableType.MORPHINE && target.FindComponent(ACE_Medical_MedicationComponent))
		{
			SCR_CharacterDamageManagerComponent manager = SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
			if (manager)
				manager.KDK_OnMorphineApplied(user);
		}
	}
}

modded class SCR_MorphineUserAction
{
	override bool CanBePerformedScript(IEntity user)
	{
		if (m_eConsumableType != SCR_EConsumableType.ACE_MEDICAL_EPINEPHRINE_INJECTOR)
			return super.CanBePerformedScript(user);

		ChimeraCharacter userCharacter = ChimeraCharacter.Cast(user);
		if (!userCharacter)
			return false;

		SCR_ConsumableItemComponent consumableComponent = GetConsumableComponent(userCharacter);
		if (!consumableComponent)
			return false;

		int reason;
		if (!consumableComponent.GetConsumableEffect().CanApplyEffect(GetOwner(), userCharacter, reason))
		{
			if (reason == SCR_EConsumableFailReason.KDK_MEDICAL_CPR_REQUIRED)
			{
				SetCannotPerformReason("#KDK-Medical_FailReason_CprRequired");
				return false;
			}

			if (reason == SCR_EConsumableFailReason.KDK_MEDICAL_MEDIC_ONLY)
			{
				SetCannotPerformReason("#KDK-Medical_FailReason_MedicOnly");
				return false;
			}
		}

		return super.CanBePerformedScript(user);
	}
}

[BaseContainerProps()]
modded class SCR_ConsumableEffectBase
{
	override float GetUsageSpeedFactor(notnull SCR_ChimeraCharacter character)
	{
		if (KDK_MedicalHelper.IsMedicSpeedConsumable(m_eConsumableType) && KDK_MedicalHelper.IsMedic(character))
			return KDK_MedicalConfig.GetMedicTreatmentSpeedMultiplier();

		return 1.0;
	}
}

[BaseContainerProps()]
modded class SCR_ConsumableSalineBag
{
	override ItemUseParameters GetAnimationParameters(IEntity item, notnull IEntity target, ECharacterHitZoneGroup group = ECharacterHitZoneGroup.VIRTUAL)
	{
		ItemUseParameters params = super.GetAnimationParameters(item, target, group);
		if (!params)
			return null;

		SCR_ChimeraCharacter character = GetItemUser(item);
		if (character)
		{
			float factor = GetUsageSpeedFactor(character);
			if (factor > 0)
				params.SetMaxAnimLength(m_fApplyToSelfDuration / factor);
		}

		return params;
	}
}

modded class SCR_HealSupportStationAction
{
	override void OnActionStart(IEntity pUserEntity)
	{
		super.OnActionStart(pUserEntity);

		m_bIsQualified = KDK_MedicalHelper.IsMedic(pUserEntity);
		m_fQualifiedPersonnelBonusUseSpeedFactor = KDK_MedicalConfig.GetMedicTreatmentSpeedMultiplier();

		if (Replication.IsServer())
		{
			SCR_CharacterDamageManagerComponent targetDamageManager = SCR_CharacterDamageManagerComponent.Cast(m_DamageManagerComponent);
			if (targetDamageManager)
				targetDamageManager.KDK_SetSupportStationTreating(true);
		}
	}

	protected override bool LoopActionUpdate(float timeSlice)
	{
		if (Replication.IsServer())
		{
			SCR_CharacterDamageManagerComponent targetDamageManager = SCR_CharacterDamageManagerComponent.Cast(m_DamageManagerComponent);
			if (targetDamageManager)
				targetDamageManager.KDK_SetSupportStationTreating(true);
		}

		return super.LoopActionUpdate(timeSlice);
	}

	override void OnActionCanceled(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (Replication.IsServer())
		{
			SCR_CharacterDamageManagerComponent targetDamageManager = SCR_CharacterDamageManagerComponent.Cast(m_DamageManagerComponent);
			if (targetDamageManager)
				targetDamageManager.KDK_SetSupportStationTreating(false);
		}

		super.OnActionCanceled(pOwnerEntity, pUserEntity);
	}
}

modded class SCR_HealingUserAction
{
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		super.PerformAction(pOwnerEntity, pUserEntity);

		if (!Replication.IsServer())
			return;

		ChimeraCharacter targetCharacter = ChimeraCharacter.Cast(GetOwner());
		SCR_ChimeraCharacter userCharacter = SCR_ChimeraCharacter.Cast(pUserEntity);
		if (!targetCharacter || !userCharacter)
			return;

		SCR_CharacterDamageManagerComponent targetDamageManager = SCR_CharacterDamageManagerComponent.Cast(targetCharacter.GetDamageManager());
		if (!targetDamageManager)
			return;

		float duration = 6.0;
		SCR_ConsumableItemComponent consumableComponent = GetConsumableComponent(userCharacter);
		if (consumableComponent)
		{
			SCR_ConsumableEffectHealthItems consumableEffect = SCR_ConsumableEffectHealthItems.Cast(consumableComponent.GetConsumableEffect());
			if (consumableEffect)
			{
				float factor = consumableEffect.GetUsageSpeedFactor(userCharacter);
				if (factor > 0)
					duration = consumableEffect.GetApplyToOtherDuraction() / factor;
			}
		}

		targetDamageManager.KDK_SetTreatingUser(pUserEntity, duration + 1.0);
	}
}

modded class SCR_ConsumableItemComponent
{
	override protected void OnApplyToCharacter(IEntity item, bool successful, ItemUseParameters animParams)
	{
		super.OnApplyToCharacter(item, successful, animParams);

		if (!Replication.IsServer())
			return;

		ChimeraCharacter patient = ChimeraCharacter.Cast(GetTargetCharacter());
		if (!patient)
			return;

		SCR_CharacterDamageManagerComponent targetDamageManager = SCR_CharacterDamageManagerComponent.Cast(patient.GetDamageManager());
		if (targetDamageManager)
			targetDamageManager.KDK_ClearBeingTreated();
	}
}
