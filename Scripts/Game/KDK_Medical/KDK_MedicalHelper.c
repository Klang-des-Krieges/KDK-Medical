sealed class KDK_MedicalHelper
{
	static bool IsMedic(IEntity entity)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(entity);
		if (!character)
			return false;

		CharacterControllerComponent controller = character.GetCharacterController();
		if (controller)
		{
			if (IsMedicalKitItem(controller.GetAttachedGadgetAtLeftHandSlot()))
				return true;

			if (IsMedicalKitItem(controller.GetRightHandItem()))
				return true;
		}

		InventoryStorageManagerComponent storageManager = InventoryStorageManagerComponent.Cast(character.FindComponent(InventoryStorageManagerComponent));
		if (!storageManager)
			return false;

		array<IEntity> items = {};
		storageManager.GetItems(items);
		foreach (IEntity item : items)
		{
			if (IsMedicalKitItem(item))
				return true;
		}

		return false;
	}

	static bool IsMedicalKitItem(IEntity item)
	{
		if (!item)
			return false;

		if (item.FindComponent(ACE_Medical_MedicalKitInventoryStorageComponent))
			return true;

		return item.FindComponent(SCR_HealSupportStationComponent) != null && item.FindComponent(InventoryItemComponent) != null;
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

	static void KillWithOriginalInstigator(notnull SCR_CharacterDamageManagerComponent damageManager)
	{
		if (!Replication.IsServer())
			return;

		damageManager.Kill(ResolveKillInstigator(damageManager));
	}
}
