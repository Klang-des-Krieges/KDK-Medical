modded class SCR_Faction
{
	override void Init(IEntity owner)
	{
		if (!SCR_Global.IsEditMode() && m_aEntityCatalogs && (GetFactionKey() == "US" || GetFactionKey() == "USSR"))
		{
			foreach (SCR_EntityCatalog catalog : m_aEntityCatalogs)
			{
				SCR_EntityCatalogMultiList items = SCR_EntityCatalogMultiList.Cast(catalog);
				if (items && items.GetCatalogType() == EEntityCatalogType.ITEM && items.KDK_AddMedicalSupplies())
					break;
			}
		}

		super.Init(owner);
	}
}

[BaseContainerProps(), SCR_BaseContainerCustomEntityCatalogMultiListEntry("m_sIdentifier", "m_aEntities")]
modded class SCR_EntityCatalogMultiListEntry
{
	bool KDK_IsPPXCostList()
	{
		return m_sIdentifier == "Others - NonArsenalCosts";
	}
}

[BaseContainerProps(configRoot: true), SCR_BaseContainerCustomEntityCatalogCatalog(EEntityCatalogType, "m_eEntityCatalogType", "m_aEntityEntryList", "m_aMultiLists")]
modded class SCR_EntityCatalogMultiList
{
	bool KDK_AddMedicalSupplies()
	{
		if (!m_aMultiLists)
			return false;

		bool isPPX;
		set<ResourceName> existing = new set<ResourceName>();
		foreach (SCR_EntityCatalogMultiListEntry list : m_aMultiLists)
		{
			if (list.KDK_IsPPXCostList())
				isPPX = true;

			foreach (SCR_EntityCatalogEntry item : list.m_aEntities)
				existing.Insert(item.GetPrefab());
		}

		if (!isPPX)
			return false;

		foreach (SCR_EntityCatalogEntry direct : m_aEntityEntryList)
			existing.Insert(direct.GetPrefab());

		Resource resource = BaseContainerTools.LoadContainer("{A5E3827C546B8210}Configs/EntityCatalog/ACE_InventoryItems_EntityCatalog_Medical.conf");
		if (!resource || !resource.IsValid())
			return false;

		SCR_EntityCatalogMultiListEntry medical = SCR_EntityCatalogMultiListEntry.Cast(BaseContainerTools.CreateInstanceFromContainer(resource.GetResource().ToBaseContainer()));
		if (!medical)
			return false;

		for (int i = medical.m_aEntities.Count() - 1; i >= 0; i--)
		{
			if (existing.Contains(medical.m_aEntities[i].GetPrefab()))
				medical.m_aEntities.RemoveOrdered(i);
		}

		if (!medical.m_aEntities.IsEmpty())
		{
			medical.m_iACE_Priority = int.MAX;
			m_aMultiLists.Insert(medical);
		}

		return true;
	}
}
