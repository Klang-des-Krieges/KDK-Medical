// Based on ACE Anvil, Copyright (C) 2024 acemod, https://github.com/acemod/ACE-Anvil
// Changed by zJanny (Klang des Krieges), 2026-12-17 to 2026-12-28. GPL-2.0-or-later, see license.txt
[BaseContainerProps()]
modded class ACE_Medical_ConsumableMedication
{
	protected static const float KDK_MORPHINE_HEAL_PER_SECOND = 0.5;
	protected static const float KDK_MORPHINE_HEAL_DURATION_SECONDS = 25;

	override void ApplyEffect(notnull IEntity target, notnull IEntity user, IEntity item, ItemUseParameters animParams)
	{
		super.ApplyEffect(target, user, item, animParams);
		if (Replication.IsServer() && m_eDeviceType == SCR_EConsumableType.MORPHINE && target.FindComponent(ACE_Medical_MedicationComponent))
		{
			SCR_CharacterDamageManagerComponent manager = SCR_CharacterDamageManagerComponent.Cast(target.FindComponent(SCR_CharacterDamageManagerComponent));
			if (manager)
			{
				KDK_AddMorphineHealing(manager, user);
				manager.KDK_OnMorphineApplied(user);
			}
		}
	}

	protected void KDK_AddMorphineHealing(notnull SCR_CharacterDamageManagerComponent manager, notnull IEntity user)
	{
		if (manager.GetState() == EDamageState.DESTROYED || !manager.GetAllPersistentEffectsOfType(SCR_MorphineDamageEffect).IsEmpty())
			return;

		if (!KDK_HasDamagedBodyPart(manager))
			return;

		SCR_MorphineDamageEffect effect = new SCR_MorphineDamageEffect();
		effect.SetInstigator(Instigator.CreateInstigator(user));
		effect.SetDamageType(effect.GetDefaultDamageType());
		effect.SetAffectedHitZone(manager.GetDefaultHitZone());
		effect.SetDPS(-KDK_MORPHINE_HEAL_PER_SECOND);
		effect.SetMaxDuration(KDK_MORPHINE_HEAL_DURATION_SECONDS);
		manager.AddDamageEffect(effect);
	}

	protected bool KDK_HasDamagedBodyPart(notnull SCR_CharacterDamageManagerComponent manager)
	{
		array<HitZone> hitZones = {};
		manager.GetPhysicalHitZones(hitZones);
		foreach (HitZone hitZone : hitZones)
		{
			if (SCR_RegeneratingHitZone.Cast(hitZone) && hitZone.GetDamageState() != EDamageState.UNDAMAGED)
				return true;
		}

		return false;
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
