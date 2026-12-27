sealed class KDK_MedicalConfigData
{
	float defaultResilienceRegenScale = 1.0;
	float secondChanceResilienceRegenScale = 0.0;
	float resilienceDamageScale = 1.0;
	float bleedingRateScale = 1.0;
	float bloodRegenScale = 1.0;
	float maxTotalBleedingRate = -1.0;
	bool bleedOutForPlayersEnabled = true;
	float minHealthScaledForEpinephrine = 0.33;
	float medicalKitMaxHealScaled = 1.0;
	float medicalKitHealingPerExecution = 10.0;
	float defaultSecondChance = 1.0;
	float secondChanceOnHead = 0.0;
	float secondChanceOnChest = 1.0;
	float secondChanceOnAbdomen = 1.0;
	bool secondChanceForFallDamageEnabled = false;
	bool secondChanceForAIEnabled = false;
	bool playerCannotDie = false;
	bool litterEnabled = false;
	float litterCleanUpTime = 600.0;
	string painScreenEffectType = "WHITE_FLASH";

	float overkillDamageThreshold = 300.0;
	bool overkillExplosiveEnabled = true;
	bool overkillHeavyKineticEnabled = true;
	bool overkillFireEnabled = true;
	bool overkillCollisionEnabled = true;

	int criticalTimeoutSeconds = 300;
	int criticalGiveUpDelaySeconds = 15;
	float giveUpHoldSeconds = 1.5;
	float cprSuccessCheckTimeoutSeconds = 20.0;
	float medicCheckRadiusMeters = 150.0;
	float medicTreatmentSpeedMultiplier = 1.5;
	float postRevivePenaltyDurationSeconds = 60.0;
	float postReviveStaminaDrainMultiplier = 1.5;
	float postReviveInitialStaminaCap = 0.45;

	void Validate()
	{
		if (defaultResilienceRegenScale < 0)
			defaultResilienceRegenScale = 0;

		if (secondChanceResilienceRegenScale < 0)
			secondChanceResilienceRegenScale = 0;

		if (resilienceDamageScale < 0)
			resilienceDamageScale = 0;

		if (bleedingRateScale < 0)
			bleedingRateScale = 0;

		if (bloodRegenScale < 0)
			bloodRegenScale = 0;

		if (maxTotalBleedingRate < -1.0)
			maxTotalBleedingRate = -1.0;

		minHealthScaledForEpinephrine = Math.Clamp(minHealthScaledForEpinephrine, 0.0, 1.0);
		medicalKitMaxHealScaled = Math.Clamp(medicalKitMaxHealScaled, 0.0, 1.0);

		if (medicalKitHealingPerExecution < 0)
			medicalKitHealingPerExecution = 0;

		defaultSecondChance = Math.Clamp(defaultSecondChance, 0.0, 1.0);
		secondChanceOnHead = Math.Clamp(secondChanceOnHead, 0.0, 1.0);
		secondChanceOnChest = Math.Clamp(secondChanceOnChest, 0.0, 1.0);
		secondChanceOnAbdomen = Math.Clamp(secondChanceOnAbdomen, 0.0, 1.0);

		if (litterCleanUpTime < 0)
			litterCleanUpTime = 0;

		if (overkillDamageThreshold < 0)
			overkillDamageThreshold = 0;

		if (criticalTimeoutSeconds < 0)
			criticalTimeoutSeconds = 0;

		if (criticalGiveUpDelaySeconds < 0)
			criticalGiveUpDelaySeconds = 0;

		if (giveUpHoldSeconds < 0.5)
			giveUpHoldSeconds = 0.5;

		if (cprSuccessCheckTimeoutSeconds < 1.0)
			cprSuccessCheckTimeoutSeconds = 1.0;

		if (medicCheckRadiusMeters < 0)
			medicCheckRadiusMeters = 0;

		if (medicTreatmentSpeedMultiplier < 0.1)
			medicTreatmentSpeedMultiplier = 0.1;

		if (postRevivePenaltyDurationSeconds < 0)
			postRevivePenaltyDurationSeconds = 0;

		if (postReviveStaminaDrainMultiplier < 1.0)
			postReviveStaminaDrainMultiplier = 1.0;

		postReviveInitialStaminaCap = Math.Clamp(postReviveInitialStaminaCap, 0.0, 1.0);
	}

	ACE_Medical_EPainEffectType ResolvePainEffectType()
	{
		if (painScreenEffectType == "NONE")
			return ACE_Medical_EPainEffectType.NONE;

		if (painScreenEffectType == "GREY_FLASH")
			return ACE_Medical_EPainEffectType.GREY_FLASH;

		if (painScreenEffectType == "CHROMATIC_ABERRATION")
			return ACE_Medical_EPainEffectType.CHROMATIC_ABERRATION;

		if (painScreenEffectType == "RADIAL_BLUR")
			return ACE_Medical_EPainEffectType.RADIAL_BLUR;

		return ACE_Medical_EPainEffectType.WHITE_FLASH;
	}
}

sealed class KDK_MedicalConfig
{
	static const string CONFIG_PATH = "$profile:KDK_Medical.json";
	static const string LOG_PREFIX = "[KDK_Medical]";

	protected static ref KDK_MedicalConfigData s_Data;
	protected static bool s_bAceApplied;
	protected static bool s_bClientSynced;
	protected static int s_iClientCriticalGiveUpDelaySeconds = 15;
	protected static float s_fClientGiveUpHoldSeconds = 1.5;
	protected static float s_fClientMedicCheckRadiusMeters = 150.0;
	protected static float s_fClientMedicTreatmentSpeedMultiplier = 1.5;
	protected static float s_fClientPostReviveStaminaDrainMultiplier = 1.5;
	protected static float s_fClientPostReviveInitialStaminaCap = 0.45;
	protected static ACE_Medical_EPainEffectType s_eClientPainEffectType = ACE_Medical_EPainEffectType.WHITE_FLASH;

	static void Log(string message, bool warning = false)
	{
		LogLevel level = LogLevel.NORMAL;
		if (warning)
			level = LogLevel.WARNING;

		Print(string.Format("%1 %2", LOG_PREFIX, message), level);
	}

	static KDK_MedicalConfigData Get()
	{
		if (!s_Data)
			Load();

		return s_Data;
	}

	static void Load()
	{
		s_Data = new KDK_MedicalConfigData();

		if (!Replication.IsServer())
			return;

		if (!FileIO.FileExists(CONFIG_PATH))
		{
			Log("Keine Config gefunden - lege Standard-Config an: " + CONFIG_PATH);
			s_Data.Validate();
			Save();
			return;
		}

		JsonLoadContext context = new JsonLoadContext();
		if (!context.LoadFromFile(CONFIG_PATH))
		{
			Log("Config ist kein gueltiges JSON, es gelten die Standardwerte: " + CONFIG_PATH, true);
			s_Data.Validate();
			return;
		}

		context.ReadValue("defaultResilienceRegenScale", s_Data.defaultResilienceRegenScale);
		context.ReadValue("secondChanceResilienceRegenScale", s_Data.secondChanceResilienceRegenScale);
		context.ReadValue("resilienceDamageScale", s_Data.resilienceDamageScale);
		context.ReadValue("bleedingRateScale", s_Data.bleedingRateScale);
		context.ReadValue("bloodRegenScale", s_Data.bloodRegenScale);
		context.ReadValue("maxTotalBleedingRate", s_Data.maxTotalBleedingRate);
		context.ReadValue("bleedOutForPlayersEnabled", s_Data.bleedOutForPlayersEnabled);
		context.ReadValue("minHealthScaledForEpinephrine", s_Data.minHealthScaledForEpinephrine);
		context.ReadValue("medicalKitMaxHealScaled", s_Data.medicalKitMaxHealScaled);
		context.ReadValue("medicalKitHealingPerExecution", s_Data.medicalKitHealingPerExecution);
		context.ReadValue("defaultSecondChance", s_Data.defaultSecondChance);
		context.ReadValue("secondChanceOnHead", s_Data.secondChanceOnHead);
		context.ReadValue("secondChanceOnChest", s_Data.secondChanceOnChest);
		context.ReadValue("secondChanceOnAbdomen", s_Data.secondChanceOnAbdomen);
		context.ReadValue("secondChanceForFallDamageEnabled", s_Data.secondChanceForFallDamageEnabled);
		context.ReadValue("secondChanceForAIEnabled", s_Data.secondChanceForAIEnabled);
		context.ReadValue("playerCannotDie", s_Data.playerCannotDie);
		context.ReadValue("litterEnabled", s_Data.litterEnabled);
		context.ReadValue("litterCleanUpTime", s_Data.litterCleanUpTime);
		context.ReadValue("painScreenEffectType", s_Data.painScreenEffectType);
		context.ReadValue("overkillDamageThreshold", s_Data.overkillDamageThreshold);
		context.ReadValue("overkillExplosiveEnabled", s_Data.overkillExplosiveEnabled);
		context.ReadValue("overkillHeavyKineticEnabled", s_Data.overkillHeavyKineticEnabled);
		context.ReadValue("overkillFireEnabled", s_Data.overkillFireEnabled);
		context.ReadValue("overkillCollisionEnabled", s_Data.overkillCollisionEnabled);
		context.ReadValue("criticalTimeoutSeconds", s_Data.criticalTimeoutSeconds);
		context.ReadValue("criticalGiveUpDelaySeconds", s_Data.criticalGiveUpDelaySeconds);
		context.ReadValue("giveUpHoldSeconds", s_Data.giveUpHoldSeconds);
		context.ReadValue("cprSuccessCheckTimeoutSeconds", s_Data.cprSuccessCheckTimeoutSeconds);
		context.ReadValue("medicCheckRadiusMeters", s_Data.medicCheckRadiusMeters);
		context.ReadValue("medicTreatmentSpeedMultiplier", s_Data.medicTreatmentSpeedMultiplier);
		context.ReadValue("postRevivePenaltyDurationSeconds", s_Data.postRevivePenaltyDurationSeconds);
		context.ReadValue("postReviveStaminaDrainMultiplier", s_Data.postReviveStaminaDrainMultiplier);
		context.ReadValue("postReviveInitialStaminaCap", s_Data.postReviveInitialStaminaCap);

		s_Data.Validate();
		Log(string.Format("Config geladen: KO-Regen=%1, Overkill=%2, Sanitaeter-Radius=%3 m, Sperre=%4 s",
			s_Data.defaultResilienceRegenScale,
			s_Data.overkillDamageThreshold,
			s_Data.medicCheckRadiusMeters,
			s_Data.criticalGiveUpDelaySeconds));
	}

	protected static void Save()
	{
		if (!s_Data)
			return;

		JsonSaveContext context = new JsonSaveContext();
		context.WriteValue("defaultResilienceRegenScale", s_Data.defaultResilienceRegenScale);
		context.WriteValue("secondChanceResilienceRegenScale", s_Data.secondChanceResilienceRegenScale);
		context.WriteValue("resilienceDamageScale", s_Data.resilienceDamageScale);
		context.WriteValue("bleedingRateScale", s_Data.bleedingRateScale);
		context.WriteValue("bloodRegenScale", s_Data.bloodRegenScale);
		context.WriteValue("maxTotalBleedingRate", s_Data.maxTotalBleedingRate);
		context.WriteValue("bleedOutForPlayersEnabled", s_Data.bleedOutForPlayersEnabled);
		context.WriteValue("minHealthScaledForEpinephrine", s_Data.minHealthScaledForEpinephrine);
		context.WriteValue("medicalKitMaxHealScaled", s_Data.medicalKitMaxHealScaled);
		context.WriteValue("medicalKitHealingPerExecution", s_Data.medicalKitHealingPerExecution);
		context.WriteValue("defaultSecondChance", s_Data.defaultSecondChance);
		context.WriteValue("secondChanceOnHead", s_Data.secondChanceOnHead);
		context.WriteValue("secondChanceOnChest", s_Data.secondChanceOnChest);
		context.WriteValue("secondChanceOnAbdomen", s_Data.secondChanceOnAbdomen);
		context.WriteValue("secondChanceForFallDamageEnabled", s_Data.secondChanceForFallDamageEnabled);
		context.WriteValue("secondChanceForAIEnabled", s_Data.secondChanceForAIEnabled);
		context.WriteValue("playerCannotDie", s_Data.playerCannotDie);
		context.WriteValue("litterEnabled", s_Data.litterEnabled);
		context.WriteValue("litterCleanUpTime", s_Data.litterCleanUpTime);
		context.WriteValue("painScreenEffectType", s_Data.painScreenEffectType);
		context.WriteValue("overkillDamageThreshold", s_Data.overkillDamageThreshold);
		context.WriteValue("overkillExplosiveEnabled", s_Data.overkillExplosiveEnabled);
		context.WriteValue("overkillHeavyKineticEnabled", s_Data.overkillHeavyKineticEnabled);
		context.WriteValue("overkillFireEnabled", s_Data.overkillFireEnabled);
		context.WriteValue("overkillCollisionEnabled", s_Data.overkillCollisionEnabled);
		context.WriteValue("criticalTimeoutSeconds", s_Data.criticalTimeoutSeconds);
		context.WriteValue("criticalGiveUpDelaySeconds", s_Data.criticalGiveUpDelaySeconds);
		context.WriteValue("giveUpHoldSeconds", s_Data.giveUpHoldSeconds);
		context.WriteValue("cprSuccessCheckTimeoutSeconds", s_Data.cprSuccessCheckTimeoutSeconds);
		context.WriteValue("medicCheckRadiusMeters", s_Data.medicCheckRadiusMeters);
		context.WriteValue("medicTreatmentSpeedMultiplier", s_Data.medicTreatmentSpeedMultiplier);
		context.WriteValue("postRevivePenaltyDurationSeconds", s_Data.postRevivePenaltyDurationSeconds);
		context.WriteValue("postReviveStaminaDrainMultiplier", s_Data.postReviveStaminaDrainMultiplier);
		context.WriteValue("postReviveInitialStaminaCap", s_Data.postReviveInitialStaminaCap);

		if (!context.SaveToFile(CONFIG_PATH))
			Log("Standard-Config konnte nicht geschrieben werden: " + CONFIG_PATH, true);
	}

	static void ApplyToAceSettings()
	{
		if (!Replication.IsServer())
			return;

		KDK_MedicalConfigData data = Get();
		ACE_Medical_Core_Settings settings = ACE_SettingsHelperT<ACE_Medical_Core_Settings>.GetModSettings();
		if (!settings)
			settings = new ACE_Medical_Core_Settings();

		settings.m_fDefaultResilienceRegenScale = data.defaultResilienceRegenScale;
		settings.m_fSecondChanceResilienceRegenScale = data.secondChanceResilienceRegenScale;
		settings.m_fResilienceDamageScale = data.resilienceDamageScale;
		settings.m_fBleedingRateScale = data.bleedingRateScale;
		settings.m_fBloodRegenScale = data.bloodRegenScale;
		settings.m_fMaxTotalBleedingRate = data.maxTotalBleedingRate;
		settings.m_bBleedOutForPlayersEnabled = data.bleedOutForPlayersEnabled;
		settings.m_fMinHealthScaledForEpinephrine = data.minHealthScaledForEpinephrine;
		settings.m_fMedicalKitMaxHealScaled = data.medicalKitMaxHealScaled;
		settings.m_fMedicalKitHealingPerExecution = data.medicalKitHealingPerExecution;
		settings.m_fDefaultSecondChance = data.defaultSecondChance;
		settings.m_fSecondChanceOnHead = data.secondChanceOnHead;
		settings.m_fSecondChanceOnChest = data.secondChanceOnChest;
		settings.m_fSecondChanceOnAbdomen = data.secondChanceOnAbdomen;
		settings.m_bSecondChanceForFallDamageEnabled = data.secondChanceForFallDamageEnabled;
		settings.m_bSecondChanceForAIEnabled = data.secondChanceForAIEnabled;
		settings.m_bPlayerCannotDie = data.playerCannotDie;
		settings.m_bLitterEnabled = data.litterEnabled;
		settings.m_fLitterCleanUpTime = data.litterCleanUpTime;
		settings.m_ePainScreenEffectType = data.ResolvePainEffectType();

		ACE_SettingsHelper.SetModSettings(settings);

		ACE_Medical_Circulation_Settings circulationSettings = ACE_SettingsHelperT<ACE_Medical_Circulation_Settings>.GetModSettings();
		if (circulationSettings)
		{
			circulationSettings.m_fCPRSuccessCheckTimeoutS = data.cprSuccessCheckTimeoutSeconds;
			ACE_SettingsHelper.SetModSettings(circulationSettings);
		}
		else if (!s_bAceApplied)
			Log("ACE Medical Circulation Einstellungen nicht gefunden - Reanimations-Intervall bleibt unveraendert", true);

		if (!s_bAceApplied)
		{
			s_bAceApplied = true;
			Log(string.Format("ACE Medical Einstellungen angewendet: Schmerz=%1, Muell=%2, SecondChance(Kopf=%3, Brust=%4, Bauch=%5), Reanimationspruefung=%6 s",
				data.painScreenEffectType,
				data.litterEnabled,
				data.secondChanceOnHead,
				data.secondChanceOnChest,
				data.secondChanceOnAbdomen,
				data.cprSuccessCheckTimeoutSeconds));
		}
	}

	static void ApplyClientSync(int criticalDelay, float holdSeconds, float medicRadius, float medicSpeed, int painEffectType, float staminaMult, float staminaCap)
	{
		s_bClientSynced = true;
		s_iClientCriticalGiveUpDelaySeconds = criticalDelay;
		s_fClientGiveUpHoldSeconds = holdSeconds;
		s_fClientMedicCheckRadiusMeters = medicRadius;
		s_fClientMedicTreatmentSpeedMultiplier = medicSpeed;
		s_eClientPainEffectType = painEffectType;
		s_fClientPostReviveStaminaDrainMultiplier = staminaMult;
		s_fClientPostReviveInitialStaminaCap = staminaCap;
	}

	static int GetCriticalGiveUpDelaySeconds()
	{
		if (Replication.IsServer())
			return Get().criticalGiveUpDelaySeconds;

		return s_iClientCriticalGiveUpDelaySeconds;
	}

	static float GetGiveUpHoldSeconds()
	{
		if (Replication.IsServer())
			return Get().giveUpHoldSeconds;

		return s_fClientGiveUpHoldSeconds;
	}

	static float GetMedicCheckRadiusMeters()
	{
		if (Replication.IsServer())
			return Get().medicCheckRadiusMeters;

		return s_fClientMedicCheckRadiusMeters;
	}

	static float GetMedicTreatmentSpeedMultiplier()
	{
		if (Replication.IsServer())
			return Get().medicTreatmentSpeedMultiplier;

		return s_fClientMedicTreatmentSpeedMultiplier;
	}

	static ACE_Medical_EPainEffectType GetPainEffectType()
	{
		if (Replication.IsServer())
			return Get().ResolvePainEffectType();

		return s_eClientPainEffectType;
	}

	static float GetPostReviveStaminaDrainMultiplier()
	{
		if (Replication.IsServer())
			return Get().postReviveStaminaDrainMultiplier;

		return s_fClientPostReviveStaminaDrainMultiplier;
	}

	static float GetPostReviveInitialStaminaCap()
	{
		if (Replication.IsServer())
			return Get().postReviveInitialStaminaCap;

		return s_fClientPostReviveInitialStaminaCap;
	}

	static bool IsClientSynced()
	{
		return s_bClientSynced;
	}
}

modded class ArmaReforgerScripted : ChimeraGame
{
	override void OnAfterInit(BaseWorld world)
	{
		super.OnAfterInit(world);

		if (Replication.IsServer())
			KDK_MedicalConfig.ApplyToAceSettings();
	}

	override protected void OnMissionSet(MissionHeader mission)
	{
		super.OnMissionSet(mission);

		if (Replication.IsServer())
			KDK_MedicalConfig.ApplyToAceSettings();
	}
}
