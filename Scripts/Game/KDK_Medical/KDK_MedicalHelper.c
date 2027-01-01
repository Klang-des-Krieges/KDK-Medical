enum KDK_EMedicalPatientState
{
	CRITICAL,
	REVIVED_UNSTABLE,
	REVIVED_STABLE
}

sealed class KDK_MedicalHelper
{
	static const int MAX_MEDICAL_KITS_PER_BACKPACK = 1;
	protected static ref map<ResourceName, bool> s_KDK_MedicalKitResourceCache;

	static bool IsMedic(IEntity entity, array<SCR_ConsumableEffectBase> supplies = null)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(entity);
		if (!character)
			return false;

		array<IEntity> items = {};
		InventoryStorageManagerComponent storage = InventoryStorageManagerComponent.Cast(character.FindComponent(InventoryStorageManagerComponent));
		if (storage)
			storage.GetItems(items);

		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller)
		{
			items.Insert(controller.GetAttachedGadgetAtLeftHandSlot());
			items.Insert(controller.GetRightHandItem());
		}

		foreach (IEntity item : items)
		{
			if (IsMedicalKitItem(item))
				return true;

			if (!item || !supplies)
				continue;

			SCR_ConsumableItemComponent consumable = SCR_ConsumableItemComponent.Cast(item.FindComponent(SCR_ConsumableItemComponent));
			if (!consumable)
				continue;

			SCR_ConsumableEffectBase effect = consumable.GetConsumableEffect();
			if (!effect || supplies.Contains(effect))
				continue;

			InventoryItemComponent inventoryItem = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
			if (inventoryItem && inventoryItem.GetParentSlot())
			{
				BaseInventoryStorageComponent parentStorage = inventoryItem.GetParentSlot().GetStorage();
				if (SCR_SalineStorageComponent.Cast(parentStorage) || SCR_TourniquetStorageComponent.Cast(parentStorage))
					continue;
			}

			supplies.Insert(effect);
		}

		return false;
	}

	static bool CanHelpPatient(IEntity helper, IEntity patient, array<SCR_ConsumableEffectBase> supplies)
	{
		SCR_CharacterDamageManagerComponent manager = SCR_CharacterDamageManagerComponent.Cast(patient.FindComponent(SCR_CharacterDamageManagerComponent));
		if (!manager || !manager.GetBloodHitZone())
			return false;

		bool severeBloodLoss = manager.GetBloodHitZone().GetDamageState() >= ACE_Medical_EBloodState.CLASS_3_HEMORRHAGE;
		bool needsVolume = severeBloodLoss || manager.KDK_GetPatientState() == KDK_EMedicalPatientState.REVIVED_UNSTABLE;
		SCR_EConsumableFailReason reason;
		foreach (SCR_ConsumableEffectBase effect : supplies)
		{
			if (!effect)
				continue;

			if (needsVolume && effect.m_eConsumableType == SCR_EConsumableType.SALINE && effect.CanApplyEffect(patient, helper, reason))
				return true;

			if (severeBloodLoss)
				continue;

			switch (effect.m_eConsumableType)
			{
				case SCR_EConsumableType.ACE_MEDICAL_AMMONIUM_CARBONATE:
					ACE_Medical_VitalsComponent vitals = ACE_Medical_VitalsComponent.Cast(patient.FindComponent(ACE_Medical_VitalsComponent));
					if (vitals && vitals.GetVitalStateID() == ACE_Medical_EVitalStateID.STABLE)
						return true;
					break;

				case SCR_EConsumableType.BANDAGE:
				case SCR_EConsumableType.TOURNIQUET:
					if (effect.CanApplyEffect(patient, helper, reason))
						return true;
					break;
			}
		}

		return false;
	}

	static bool IsMedicalKitItem(IEntity item)
	{
		if (!item)
			return false;

		if (item.FindComponent(ACE_Medical_MedicalKitInventoryStorageComponent))
			return true;

		EntityPrefabData data = item.GetPrefabData();
		if (!data)
			return false;

		ResourceName prefab = data.GetPrefabName();
		return prefab == "{AE578EEA4244D41F}Prefabs/Items/Equipment/Kits/MedicalKit_01/MedicalKit_01_US.et"
			|| prefab == "{21EF98BFC1EB3793}Prefabs/Items/Equipment/Kits/MedicalKit_01/MedicalKit_01_USSR.et";
	}

	static bool IsMedicalKitResource(ResourceName resourceName)
	{
		if (resourceName.IsEmpty())
			return false;

		if (resourceName == "{AE578EEA4244D41F}Prefabs/Items/Equipment/Kits/MedicalKit_01/MedicalKit_01_US.et"
			|| resourceName == "{21EF98BFC1EB3793}Prefabs/Items/Equipment/Kits/MedicalKit_01/MedicalKit_01_USSR.et"
			|| resourceName == "{46FD263F0F368A92}Prefabs/Items/Equipment/Kits/MedicalKit_01/MedicalKit_01_base.et")
			return true;

		if (!s_KDK_MedicalKitResourceCache)
			s_KDK_MedicalKitResourceCache = new map<ResourceName, bool>();

		bool cached;
		if (s_KDK_MedicalKitResourceCache.Find(resourceName, cached))
			return cached;

		Resource entityResource = Resource.Load(resourceName);
		if (!entityResource.IsValid())
			return false;

		bool isMedicalKit = false;
		BaseResourceObject resourceObj = entityResource.GetResource();
		if (resourceObj)
		{
			IEntitySource entitySrc = resourceObj.ToEntitySource();
			if (entitySrc)
			{
				for (int i, count = entitySrc.GetComponentCount(); i < count; i++)
				{
					IEntityComponentSource componentSrc = entitySrc.GetComponent(i);
					if (!componentSrc)
						continue;

					typename compType = componentSrc.GetClassName().ToType();
					if (compType && compType.IsInherited(ACE_Medical_MedicalKitInventoryStorageComponent))
					{
						isMedicalKit = true;
						break;
					}
				}
			}
		}

		s_KDK_MedicalKitResourceCache.Set(resourceName, isMedicalKit);
		return isMedicalKit;
	}

	static bool IsBackpackStorage(BaseInventoryStorageComponent storage)
	{
		if (!storage)
			return false;

		IEntity owner = storage.GetOwner();
		if (!owner)
			return false;

		BaseLoadoutClothComponent cloth = BaseLoadoutClothComponent.Cast(owner.FindComponent(BaseLoadoutClothComponent));
		if (!cloth)
			return false;

		LoadoutAreaType areaType = cloth.GetAreaType();
		return areaType && areaType.IsInherited(LoadoutBackpackArea);
	}

	static BaseInventoryStorageComponent FindBackpackStorage(BaseInventoryStorageComponent storage)
	{
		BaseInventoryStorageComponent current = storage;
		int depth = 0;
		while (current && depth < 16)
		{
			if (IsBackpackStorage(current))
				return current;

			InventoryStorageSlot parentSlot = current.GetParentSlot();
			if (!parentSlot)
				break;

			current = parentSlot.GetStorage();
			depth++;
		}

		return null;
	}

	static bool IsEntityInsideStorage(IEntity item, BaseInventoryStorageComponent storage)
	{
		if (!item || !storage)
			return false;

		InventoryItemComponent itemComp = InventoryItemComponent.Cast(item.FindComponent(InventoryItemComponent));
		if (!itemComp)
			return false;

		InventoryStorageSlot slot = itemComp.GetParentSlot();
		int depth = 0;
		while (slot && depth < 16)
		{
			BaseInventoryStorageComponent parentStorage = slot.GetStorage();
			if (!parentStorage)
				break;

			if (parentStorage == storage)
				return true;

			slot = parentStorage.GetParentSlot();
			depth++;
		}

		return false;
	}

	static int CountMedicalKitsInItem(IEntity item)
	{
		if (!item)
			return 0;

		if (IsMedicalKitItem(item))
			return 1;

		BaseInventoryStorageComponent itemStorage = BaseInventoryStorageComponent.Cast(item.FindComponent(BaseInventoryStorageComponent));
		if (!itemStorage)
			return 0;

		return CountMedicalKitsInStorage(itemStorage);
	}

	static int CountMedicalKitsInStorage(BaseInventoryStorageComponent storage, IEntity excludeItem = null)
	{
		if (!storage)
			return 0;

		array<IEntity> items = {};
		storage.GetAll(items, true);

		BaseInventoryStorageComponent excludeStorage;
		if (excludeItem)
			excludeStorage = BaseInventoryStorageComponent.Cast(excludeItem.FindComponent(BaseInventoryStorageComponent));

		int count = 0;
		foreach (IEntity stored : items)
		{
			if (!stored || stored == excludeItem)
				continue;

			if (excludeStorage && IsEntityInsideStorage(stored, excludeStorage))
				continue;

			if (IsMedicalKitItem(stored))
				count++;
		}

		return count;
	}

	static bool IsMedicSpeedConsumable(SCR_EConsumableType consumableType)
	{
		if (consumableType == SCR_EConsumableType.BANDAGE)
			return true;

		if (consumableType == SCR_EConsumableType.TOURNIQUET)
			return true;

		if (consumableType == SCR_EConsumableType.SALINE)
			return true;

		if (consumableType == SCR_EConsumableType.ACE_MEDICAL_EPINEPHRINE_INJECTOR)
			return true;

		return false;
	}

	static bool AreFriendly(IEntity a, IEntity b)
	{
		if (!a || !b)
			return false;

		FactionAffiliationComponent affA = FactionAffiliationComponent.Cast(a.FindComponent(FactionAffiliationComponent));
		FactionAffiliationComponent affB = FactionAffiliationComponent.Cast(b.FindComponent(FactionAffiliationComponent));
		if (!affA || !affB)
			return false;

		Faction factionA = affA.GetAffiliatedFaction();
		Faction factionB = affB.GetAffiliatedFaction();
		if (!factionA || !factionB)
			return false;

		return factionA.IsFactionFriendly(factionB);
	}

	static bool IsHostile(notnull IEntity victim, notnull Instigator instigator)
	{
		Faction victimFaction = SCR_FactionManager.SGetFaction(victim);
		Faction attackerFaction;
		IEntity attacker = instigator.GetInstigatorEntity();
		if (attacker)
			attackerFaction = SCR_FactionManager.SGetFaction(attacker);
		else if (instigator.GetInstigatorPlayerID() > 0)
			attackerFaction = SCR_FactionManager.SGetPlayerFaction(instigator.GetInstigatorPlayerID());

		return victimFaction && attackerFaction && !victimFaction.IsFactionFriendly(attackerFaction);
	}

	static Instigator ResolveKillInstigator(notnull SCR_CharacterDamageManagerComponent damageManager)
	{
		Instigator downed = damageManager.KDK_GetDownedInstigator();
		if (downed && downed.GetInstigatorType() != InstigatorType.INSTIGATOR_NONE)
			return downed;

		Instigator current = damageManager.GetInstigator();
		if (current)
			return current;

		return Instigator.CreateInstigator(null);
	}

	static int GetLocalGiveUpBlockRemainingMs()
	{
		SCR_ChimeraCharacter character = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!character)
			return 0;

		SCR_CharacterControllerComponent controller = SCR_CharacterControllerComponent.Cast(character.GetCharacterController());
		if (!controller)
			return 0;

		int remaining = controller.KDK_Medical_GetGiveUpBlockRemainingMs();
		if (remaining < 0)
			return 0;

		return remaining;
	}

	static int ToSeconds(int milliseconds)
	{
		return (milliseconds + 999) / 1000;
	}

	static void KillWithOriginalInstigator(notnull SCR_CharacterDamageManagerComponent damageManager)
	{
		if (!Replication.IsServer())
			return;

		damageManager.Kill(ResolveKillInstigator(damageManager));
	}
}
