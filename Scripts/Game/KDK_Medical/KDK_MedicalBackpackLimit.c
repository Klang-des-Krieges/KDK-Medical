modded class SCR_UniversalInventoryStorageComponent
{
	override bool CanStoreItem(IEntity item, int slotID)
	{
		if (!super.CanStoreItem(item, slotID))
			return false;

		if (KDK_MedicalHelper.IsMedicalKitItem(GetOwner()) && (!item || !item.FindComponent(SCR_ConsumableItemComponent)))
			return false;

		BaseInventoryStorageComponent backpack = KDK_MedicalHelper.FindBackpackStorage(this);
		if (!backpack)
			return true;

		int incomingCount = KDK_MedicalHelper.CountMedicalKitsInItem(item);
		if (incomingCount == 0)
			return true;

		if (KDK_MedicalHelper.IsEntityInsideStorage(item, backpack))
			return true;

		return KDK_MedicalHelper.CountMedicalKitsInStorage(backpack) + incomingCount <= KDK_MedicalHelper.MAX_MEDICAL_KITS_PER_BACKPACK;
	}

	override bool CanStoreResource(ResourceName resourceName, int slotID)
	{
		if (!super.CanStoreResource(resourceName, slotID))
			return false;

		BaseInventoryStorageComponent backpack = KDK_MedicalHelper.FindBackpackStorage(this);
		if (!backpack)
			return true;

		if (!KDK_MedicalHelper.IsMedicalKitResource(resourceName))
			return true;

		return KDK_MedicalHelper.CountMedicalKitsInStorage(backpack) < KDK_MedicalHelper.MAX_MEDICAL_KITS_PER_BACKPACK;
	}

	override bool CanReplaceItem(IEntity nextItem, int slotID)
	{
		if (!super.CanReplaceItem(nextItem, slotID))
			return false;

		BaseInventoryStorageComponent backpack = KDK_MedicalHelper.FindBackpackStorage(this);
		if (!backpack)
			return true;

		int incomingCount = KDK_MedicalHelper.CountMedicalKitsInItem(nextItem);
		if (incomingCount == 0)
			return true;

		if (KDK_MedicalHelper.IsEntityInsideStorage(nextItem, backpack))
			return true;

		IEntity replacedItem = Get(slotID);
		return KDK_MedicalHelper.CountMedicalKitsInStorage(backpack, replacedItem) + incomingCount <= KDK_MedicalHelper.MAX_MEDICAL_KITS_PER_BACKPACK;
	}

	override int GetEstimatedCountFitForResourceWeight(ResourceName prefab)
	{
		int count = super.GetEstimatedCountFitForResourceWeight(prefab);
		if (count <= 0)
			return count;

		BaseInventoryStorageComponent backpack = KDK_MedicalHelper.FindBackpackStorage(this);
		if (!backpack)
			return count;

		if (!KDK_MedicalHelper.IsMedicalKitResource(prefab))
			return count;

		int remaining = KDK_MedicalHelper.MAX_MEDICAL_KITS_PER_BACKPACK - KDK_MedicalHelper.CountMedicalKitsInStorage(backpack);
		if (remaining < 0)
			remaining = 0;

		if (count > remaining)
			return remaining;

		return count;
	}
}
