// Based on ACE Anvil, Copyright (C) 2024 acemod, https://github.com/acemod/ACE-Anvil
// Changed by zJanny (Klang des Krieges), 2026-12-17 to 2026-12-19. GPL-2.0-or-later, see license.txt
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
