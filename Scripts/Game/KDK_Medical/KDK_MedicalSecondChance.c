modded class SCR_CharacterHealthHitZone : SCR_HitZone
{
	override float ComputeEffectiveDamage(notnull BaseDamageContext damageContext, bool isDOT)
	{
		float effectiveDamage = super.ComputeEffectiveDamage(damageContext, isDOT);

		if (Replication.IsServer() && effectiveDamage > 0)
		{
			SCR_CharacterDamageManagerComponent damageManager = SCR_CharacterDamageManagerComponent.Cast(GetHitZoneContainer());
			if (damageManager)
				damageManager.KDK_EvaluateHealthDamageForOverkill(damageContext, effectiveDamage, GetHealth(), isDOT);
		}

		return effectiveDamage;
	}
}

modded class SCR_CharacterDamageManagerComponent : SCR_DamageManagerComponent
{
	protected static const float KDK_OVERKILL_WINDOW_MS = 1050.0;
	protected static const float KDK_EXPLOSIVE_BURST_WINDOW_MS = 150.0;
	protected static const float KDK_SUPPORT_STATION_TIMEOUT_MS = 1500.0;
	protected static const float KDK_TREATING_MAX_DISTANCE_SQ = 25.0;

	protected float m_fKDK_LastOverkillTimeMS = -float.INFINITY;
	protected float m_fKDK_ExplosiveBurstWindowEndMS = -float.INFINITY;
	protected float m_fKDK_ExplosiveBurstAccumulated = 0;
	protected float m_fKDK_CriticalLastUpdateMS = -float.INFINITY;
	protected float m_fKDK_CriticalUntreatedMS = 0;
	protected bool m_bKDK_KillRequested = false;
	protected float m_fKDK_BeingTreatedUntilMS = -float.INFINITY;
	protected IEntity m_KDK_TreatingUser;
	protected bool m_bKDK_SupportStationTreating = false;
	protected float m_fKDK_SupportStationHeartbeatMS = -float.INFINITY;
	protected ref Instigator m_KDK_LastDamagingInstigator;
	protected ref Instigator m_KDK_DownedInstigator;

	override bool HijackDamageHandling(notnull BaseDamageContext damageContext)
	{
		bool hijacked = super.HijackDamageHandling(damageContext);

		if (Replication.IsServer() && !hijacked)
			KDK_EvaluateImpactDamageForOverkill(damageContext);

		if (Replication.IsServer() && !hijacked && damageContext.damageValue > 0 && damageContext.instigator)
		{
			if (damageContext.damageType != EDamageType.HEALING && damageContext.damageType != EDamageType.REGENERATION && damageContext.damageType != EDamageType.BLEEDING && damageContext.damageType != EDamageType.ACE_MEDICAL_HYPOXIA)
			{
				if (damageContext.instigator.GetInstigatorType() != InstigatorType.INSTIGATOR_NONE)
					m_KDK_LastDamagingInstigator = damageContext.instigator;
			}
		}

		return hijacked;
	}

	void KDK_EvaluateHealthDamageForOverkill(notnull BaseDamageContext damageContext, float effectiveHealthDamage, float healthBefore, bool isDOT)
	{
		if (!Replication.IsServer() || !GetOwner())
			return;

		ChimeraWorld world = GetOwner().GetWorld();
		if (!world)
			return;

		KDK_MedicalConfigData config = KDK_MedicalConfig.Get();
		float worldTime = world.GetWorldTime();
		EDamageType dmgType = damageContext.damageType;

		if ((dmgType == EDamageType.FIRE || (dmgType == EDamageType.INCENDIARY && isDOT)) && config.overkillFireEnabled)
		{
			if (healthBefore - effectiveHealthDamage <= 0.01 || effectiveHealthDamage >= config.overkillDamageThreshold)
			{
				m_fKDK_LastOverkillTimeMS = worldTime;
				KDK_MedicalConfig.Log(string.Format("Overkill durch Feuer/Brand (Schaden=%1)", effectiveHealthDamage));
			}

			return;
		}

		if (dmgType == EDamageType.COLLISION && config.overkillCollisionEnabled)
		{
			if (damageContext.struckHitZone != GetDefaultHitZone() && (healthBefore - effectiveHealthDamage <= 0.01 || effectiveHealthDamage >= config.overkillDamageThreshold))
			{
				m_fKDK_LastOverkillTimeMS = worldTime;
				KDK_MedicalConfig.Log(string.Format("Overkill durch Fahrzeugkollision (Schaden=%1)", effectiveHealthDamage));
			}

			return;
		}

		if (isDOT)
			return;

		if ((dmgType == EDamageType.EXPLOSIVE || dmgType == EDamageType.FRAGMENTATION || dmgType == EDamageType.PROCESSED_FRAGMENTATION) && config.overkillExplosiveEnabled)
		{
			if (worldTime <= m_fKDK_ExplosiveBurstWindowEndMS)
				m_fKDK_ExplosiveBurstAccumulated += effectiveHealthDamage;
			else
				m_fKDK_ExplosiveBurstAccumulated = effectiveHealthDamage;

			m_fKDK_ExplosiveBurstWindowEndMS = worldTime + KDK_EXPLOSIVE_BURST_WINDOW_MS;

			if (effectiveHealthDamage >= config.overkillDamageThreshold || m_fKDK_ExplosiveBurstAccumulated >= config.overkillDamageThreshold)
			{
				m_fKDK_LastOverkillTimeMS = worldTime;
				KDK_MedicalConfig.Log(string.Format("Overkill durch Explosion/Splitter (Einzel=%1, Summe=%2, Schwelle=%3)", effectiveHealthDamage, m_fKDK_ExplosiveBurstAccumulated, config.overkillDamageThreshold));
			}
		}
	}

	protected void KDK_EvaluateImpactDamageForOverkill(notnull BaseDamageContext damageContext)
	{
		KDK_MedicalConfigData config = KDK_MedicalConfig.Get();
		if (damageContext.damageType != EDamageType.KINETIC || !config.overkillHeavyKineticEnabled || damageContext.damageValue < config.overkillDamageThreshold || !GetOwner())
			return;

		ChimeraWorld world = GetOwner().GetWorld();
		if (!world)
			return;

		m_fKDK_LastOverkillTimeMS = world.GetWorldTime();
		KDK_MedicalConfig.Log(string.Format("Overkill durch schweres Kaliber (Roh=%1, Schwelle=%2)", damageContext.damageValue, config.overkillDamageThreshold));
	}

	override bool ACE_Medical_IsSecondChanceEnabled()
	{
		if (!super.ACE_Medical_IsSecondChanceEnabled())
			return false;

		if (Replication.IsServer() && m_fKDK_LastOverkillTimeMS >= 0 && GetOwner())
		{
			ChimeraWorld world = GetOwner().GetWorld();
			if (world && (world.GetWorldTime() - m_fKDK_LastOverkillTimeMS) <= KDK_OVERKILL_WINDOW_MS)
				return false;
		}

		return true;
	}

	[Friend(ACE_Medical_SecondChanceSystem)]
	override protected void ACE_Medical_OnSecondChanceGranted()
	{
		if (Replication.IsServer() && GetOwner())
		{
			ChimeraWorld world = GetOwner().GetWorld();
			if (world)
				m_fKDK_CriticalLastUpdateMS = world.GetWorldTime();

			m_fKDK_CriticalUntreatedMS = 0;

			array<ref SCR_PersistentDamageEffect> effects = {};
			FindDamageEffectsOnHitZone(GetResilienceHitZone(), effects);
			foreach (SCR_PersistentDamageEffect effect : effects)
			{
				if (effect.GetDamageType() == EDamageType.HEALING)
					TerminateDamageEffect(effect);
			}

			KDK_CaptureDownedInstigator();
		}

		super.ACE_Medical_OnSecondChanceGranted();
	}

	override void ACE_Medical_ClearSecondChanceHistory()
	{
		m_fKDK_CriticalLastUpdateMS = -float.INFINITY;
		m_fKDK_CriticalUntreatedMS = 0;
		m_bKDK_KillRequested = false;
		m_fKDK_LastOverkillTimeMS = -float.INFINITY;
		m_fKDK_ExplosiveBurstWindowEndMS = -float.INFINITY;
		m_fKDK_ExplosiveBurstAccumulated = 0;
		m_KDK_DownedInstigator = null;
		m_KDK_LastDamagingInstigator = null;
		KDK_ClearBeingTreated();

		super.ACE_Medical_ClearSecondChanceHistory();
	}

	override void Kill(notnull Instigator instigator)
	{
		m_bKDK_KillRequested = true;

		Instigator resolved = instigator;
		if (Replication.IsServer() && m_KDK_DownedInstigator && m_KDK_DownedInstigator.GetInstigatorType() != InstigatorType.INSTIGATOR_NONE)
		{
			IEntity instigatorEnt = instigator.GetInstigatorEntity();
			bool keepIncoming = instigator.GetInstigatorType() != InstigatorType.INSTIGATOR_NONE && instigatorEnt != GetOwner();
			if (keepIncoming && instigatorEnt && KDK_MedicalHelper.AreFriendly(GetOwner(), instigatorEnt))
			{
				IEntity downedEnt = m_KDK_DownedInstigator.GetInstigatorEntity();
				if (downedEnt && !KDK_MedicalHelper.AreFriendly(GetOwner(), downedEnt) && !KDK_IsLastDamagingInstigator(instigator))
					keepIncoming = false;
			}

			if (!keepIncoming)
				resolved = m_KDK_DownedInstigator;
		}

		super.Kill(resolved);
	}

	protected bool KDK_IsLastDamagingInstigator(notnull Instigator instigator)
	{
		if (!m_KDK_LastDamagingInstigator)
			return false;

		int playerId = instigator.GetInstigatorPlayerID();
		int lastPlayerId = m_KDK_LastDamagingInstigator.GetInstigatorPlayerID();
		if (playerId > 0 && lastPlayerId > 0)
			return playerId == lastPlayerId;

		IEntity instigatorEnt = instigator.GetInstigatorEntity();
		return instigatorEnt && instigatorEnt == m_KDK_LastDamagingInstigator.GetInstigatorEntity();
	}

	bool KDK_WasKillRequested()
	{
		return m_bKDK_KillRequested;
	}

	void KDK_NoteIncapacitated()
	{
		if (!Replication.IsServer())
			return;

		KDK_CaptureDownedInstigator();
	}

	protected void KDK_CaptureDownedInstigator()
	{
		if (m_KDK_DownedInstigator && m_KDK_DownedInstigator.GetInstigatorType() != InstigatorType.INSTIGATOR_NONE)
			return;

		if (m_KDK_LastDamagingInstigator && m_KDK_LastDamagingInstigator.GetInstigatorType() != InstigatorType.INSTIGATOR_NONE)
		{
			m_KDK_DownedInstigator = m_KDK_LastDamagingInstigator;
			return;
		}

		Instigator current = GetInstigator();
		if (current && current.GetInstigatorType() != InstigatorType.INSTIGATOR_NONE)
			m_KDK_DownedInstigator = current;
	}

	Instigator KDK_GetDownedInstigator()
	{
		return m_KDK_DownedInstigator;
	}

	bool KDK_UpdateCriticalTimeout()
	{
		if (!Replication.IsServer() || !ACE_Medical_WasSecondChanceGranted() || m_fKDK_CriticalLastUpdateMS < 0 || !GetOwner())
			return false;

		int timeoutSeconds = KDK_MedicalConfig.Get().criticalTimeoutSeconds;
		if (timeoutSeconds <= 0)
			return false;

		ChimeraWorld world = GetOwner().GetWorld();
		if (!world)
			return false;

		float worldTime = world.GetWorldTime();
		float elapsedMS = worldTime - m_fKDK_CriticalLastUpdateMS;
		m_fKDK_CriticalLastUpdateMS = worldTime;

		if (m_ACE_Medical_Vitals && m_ACE_Medical_Vitals.WasRevived())
			return false;

		if (!KDK_IsBeingTreated())
			m_fKDK_CriticalUntreatedMS += elapsedMS;

		return m_fKDK_CriticalUntreatedMS >= timeoutSeconds * 1000.0;
	}

	void KDK_SetTreatingUser(IEntity user, float durationSeconds)
	{
		if (!GetOwner())
			return;

		ChimeraWorld world = GetOwner().GetWorld();
		if (!world)
			return;

		m_KDK_TreatingUser = user;
		m_fKDK_BeingTreatedUntilMS = world.GetWorldTime() + durationSeconds * 1000.0;
	}

	void KDK_SetSupportStationTreating(bool active)
	{
		m_bKDK_SupportStationTreating = active;
		if (!active || !GetOwner())
		{
			m_fKDK_SupportStationHeartbeatMS = -float.INFINITY;
			return;
		}

		ChimeraWorld world = GetOwner().GetWorld();
		if (world)
			m_fKDK_SupportStationHeartbeatMS = world.GetWorldTime();
	}

	void KDK_ClearBeingTreated()
	{
		m_KDK_TreatingUser = null;
		m_fKDK_BeingTreatedUntilMS = -float.INFINITY;
		m_bKDK_SupportStationTreating = false;
		m_fKDK_SupportStationHeartbeatMS = -float.INFINITY;
	}

	bool KDK_IsBeingTreated()
	{
		if (m_ACE_Medical_Vitals && m_ACE_Medical_Vitals.IsCPRPerformed())
			return true;

		if (m_aBeingHealedGroup && !m_aBeingHealedGroup.IsEmpty())
			return true;

		if (!GetOwner())
			return false;

		ChimeraWorld world = GetOwner().GetWorld();
		if (!world)
			return false;

		float worldTime = world.GetWorldTime();

		if (m_bKDK_SupportStationTreating && (worldTime - m_fKDK_SupportStationHeartbeatMS) <= KDK_SUPPORT_STATION_TIMEOUT_MS)
			return true;

		m_bKDK_SupportStationTreating = false;

		if (m_KDK_TreatingUser && worldTime <= m_fKDK_BeingTreatedUntilMS)
		{
			ChimeraCharacter treater = ChimeraCharacter.Cast(m_KDK_TreatingUser);
			if (treater)
			{
				CharacterControllerComponent controller = treater.GetCharacterController();
				if (controller && controller.GetLifeState() == ECharacterLifeState.ALIVE && controller.IsUsingItem())
				{
					if (vector.DistanceSq(treater.GetOrigin(), GetOwner().GetOrigin()) <= KDK_TREATING_MAX_DISTANCE_SQ)
						return true;
				}
			}
		}

		return false;
	}
}
