sealed class KDK_MedicalHud
{
	protected static const ResourceName UNCONSCIOUS_LAYOUT = "{6A7E4D1C8B2F9301}UI/layouts/KDK_Medical_UnconsciousHud.layout";
	protected static const int GIVEUP_COOLDOWN_MS = 2000;
	protected static const float RELEASE_DEBOUNCE_SECONDS = 0.15;

	protected static Widget s_wUnconsciousRoot;
	protected static TextWidget s_wStateText;
	protected static TextWidget s_wMedicText;
	protected static TextWidget s_wTreatmentText;
	protected static TextWidget s_wGiveUpText;
	protected static Widget s_wGiveUpBarBg;
	protected static ProgressBarWidget s_wGiveUpBarFill;
	protected static Widget s_wStateAccent;
	protected static TextWidget s_wDismissHint;
	protected static SCR_ChimeraCharacter s_UnconsciousCharacter;
	protected static bool s_bHudHidden;

	protected static int s_iLastUpdateTick;
	protected static float s_fHoldSeconds;
	protected static int s_iLastGiveUpSentTick;
	protected static bool s_bFireWasUp;
	protected static float s_fFireUpSeconds;
	protected static bool s_bFireReleased;

	static void Update(notnull SCR_HUDManagerComponent hudManager)
	{
		if (System.IsConsoleApp() || !GetGame().InPlayMode())
			return;

		int nowTick = System.GetTickCount();
		float dt = 0;
		if (s_iLastUpdateTick > 0)
			dt = Math.Clamp(System.GetTickCount(s_iLastUpdateTick) / 1000.0, 0.0, 0.25);

		s_iLastUpdateTick = nowTick;

		SCR_ChimeraCharacter localChar = SCR_ChimeraCharacter.Cast(SCR_PlayerController.GetLocalControlledEntity());
		if (!localChar)
		{
			HideUnconscious();
			s_fHoldSeconds = 0;
			return;
		}

		CharacterControllerComponent controller = localChar.GetCharacterController();
		if (!controller)
		{
			HideUnconscious();
			s_fHoldSeconds = 0;
			return;
		}

		ECharacterLifeState lifeState = controller.GetLifeState();
		if (lifeState == ECharacterLifeState.ALIVE)
			KDK_MedicalClientState.DiscardStaleUnconsciousState();

		if (lifeState == ECharacterLifeState.INCAPACITATED && KDK_MedicalClientState.IsLocalCritical())
		{
			if (s_UnconsciousCharacter != localChar)
			{
				HideUnconscious();
				s_UnconsciousCharacter = localChar;
				s_fHoldSeconds = 0;
			}
			UpdateUnconscious(hudManager, dt, nowTick);
			return;
		}

		HideUnconscious();
		s_fHoldSeconds = 0;
	}

	static void Destroy()
	{
		HideUnconscious();
		if (s_wUnconsciousRoot)
		{
			s_wUnconsciousRoot.RemoveFromHierarchy();
			s_wUnconsciousRoot = null;
		}

		s_wStateText = null;
		s_wMedicText = null;
		s_wTreatmentText = null;
		s_wGiveUpText = null;
		s_wGiveUpBarBg = null;
		s_wGiveUpBarFill = null;
		s_wStateAccent = null;
		s_wDismissHint = null;

		s_iLastUpdateTick = 0;
		s_fHoldSeconds = 0;
	}

	protected static bool EnsureUnconsciousWidgets(notnull SCR_HUDManagerComponent hudManager)
	{
		if (s_wUnconsciousRoot)
			return true;

		s_wUnconsciousRoot = hudManager.CreateLayout(UNCONSCIOUS_LAYOUT, EHudLayers.HIGH, 10);
		if (!s_wUnconsciousRoot)
			return false;

		s_wStateText = TextWidget.Cast(s_wUnconsciousRoot.FindAnyWidget("StateText"));
		s_wMedicText = TextWidget.Cast(s_wUnconsciousRoot.FindAnyWidget("MedicText"));
		s_wTreatmentText = TextWidget.Cast(s_wUnconsciousRoot.FindAnyWidget("TreatmentText"));
		s_wGiveUpText = TextWidget.Cast(s_wUnconsciousRoot.FindAnyWidget("GiveUpText"));
		s_wGiveUpBarBg = s_wUnconsciousRoot.FindAnyWidget("GiveUpBarBg");
		s_wGiveUpBarFill = ProgressBarWidget.Cast(s_wUnconsciousRoot.FindAnyWidget("GiveUpBarFill"));
		s_wStateAccent = s_wUnconsciousRoot.FindAnyWidget("StateAccent");
		s_wDismissHint = TextWidget.Cast(s_wUnconsciousRoot.FindAnyWidget("DismissHint"));
		if (s_wGiveUpBarFill)
		{
			s_wGiveUpBarFill.SetMin(0);
			s_wGiveUpBarFill.SetMax(1);
			s_wGiveUpBarFill.SetCurrent(0);
		}
		return true;
	}

	protected static void HideUnconscious()
	{
		s_UnconsciousCharacter = null;
		s_bHudHidden = false;
		s_bFireWasUp = false;
		s_fFireUpSeconds = 0;
		s_bFireReleased = false;
		if (s_wUnconsciousRoot)
			s_wUnconsciousRoot.SetVisible(false);
	}

	protected static void UpdateUnconscious(notnull SCR_HUDManagerComponent hudManager, float dt, int nowTick)
	{
		if (!EnsureUnconsciousWidgets(hudManager))
			return;

		MenuManager menuManager = GetGame().GetMenuManager();
		bool menuOpen = menuManager && menuManager.IsAnyMenuOpen();

		InputManager inputManager = GetGame().GetInputManager();
		if (!menuOpen && inputManager)
		{
			bool gamepad = inputManager.GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
			inputManager.ActivateContext("KDK_MedicalHudContext");
			if (inputManager.GetActionTriggered("KDK_MedicalDismissHud"))
				s_bHudHidden = !s_bHudHidden;
			if (s_wDismissHint)
			{
				if (gamepad)
					s_wDismissHint.SetText(WidgetManager.Translate("#KDK-Medical_DismissHintGamepad"));
				else
					s_wDismissHint.SetText(WidgetManager.Translate("#KDK-Medical_DismissHintKeyboard"));
			}
		}

		bool holdingFire = false;
		bool pollFire = !menuOpen && inputManager;
		if (pollFire)
		{
			inputManager.ActivateContext("CharacterWeaponContext");
			inputManager.ActivateAction("MouseLeft");
			holdingFire = inputManager.GetActionValue("CharacterFire") > 0.5 || inputManager.GetActionValue("MouseLeft") > 0.5;
		}

		int remainingMs = KDK_MedicalHelper.GetLocalGiveUpBlockRemainingMs();
		bool canRelease = pollFire && remainingMs <= 0;
		if (!canRelease)
			s_bFireReleased = false;

		bool fireUp = canRelease && !holdingFire;
		if (fireUp && s_bFireWasUp)
			s_fFireUpSeconds += dt;
		else
			s_fFireUpSeconds = 0;

		s_bFireWasUp = fireUp;
		if (s_fFireUpSeconds >= RELEASE_DEBOUNCE_SECONDS)
			s_bFireReleased = true;

		bool countingHold = holdingFire && s_bFireReleased;

		s_wUnconsciousRoot.SetVisible(!menuOpen && (!s_bHudHidden || countingHold));

		int patientState = KDK_MedicalClientState.GetPatientState();
		Color stateColor = Color(0.95, 0.35, 0.30, 1.0);
		string stateText = "#KDK-Medical_State_Critical";
		if (patientState == KDK_EMedicalPatientState.REVIVED_STABLE)
		{
			stateColor = Color(0.45, 0.80, 0.45, 1.0);
			stateText = "#KDK-Medical_State_Revived";
		}
		else if (patientState == KDK_EMedicalPatientState.REVIVED_UNSTABLE)
		{
			stateColor = Color(0.95, 0.75, 0.20, 1.0);
			stateText = "#KDK-Medical_State_RevivedUnstable";
		}

		if (s_wStateAccent)
			s_wStateAccent.SetColor(stateColor);

		if (s_wStateText)
		{
			s_wStateText.SetText(WidgetManager.Translate(stateText));
			s_wStateText.SetColor(stateColor);
		}

		if (s_wMedicText)
		{
			int dist = KDK_MedicalClientState.GetNearestResponderDistanceMeters();
			if (dist >= 0 && !KDK_MedicalClientState.IsResponderMedic())
				s_wMedicText.SetText(WidgetManager.Translate("#KDK-Medical_HelperDistance", dist.ToString()));
			else if (dist >= 0)
				s_wMedicText.SetText(WidgetManager.Translate("#KDK-Medical_MedicDistance", dist.ToString()));
			else
				s_wMedicText.SetText(WidgetManager.Translate("#KDK-Medical_NoMedicNearby"));
		}

		if (s_wTreatmentText)
		{
			bool treated = KDK_MedicalClientState.IsBeingTreated();
			s_wTreatmentText.SetVisible(treated);
			if (treated)
				s_wTreatmentText.SetText(WidgetManager.Translate("#KDK-Medical_BeingTreated"));
		}

		if (remainingMs > 0)
		{
			s_fHoldSeconds = 0;
			if (s_wGiveUpText)
			{
				s_wGiveUpText.SetText(WidgetManager.Translate("#KDK-Medical_GiveUpLocked", KDK_MedicalHelper.ToSeconds(remainingMs).ToString()));
				s_wGiveUpText.SetColor(Color(0.70, 0.72, 0.75, 1.0));
			}

			if (s_wGiveUpBarBg)
				s_wGiveUpBarBg.SetVisible(false);

			return;
		}

		float holdDuration = KDK_MedicalConfig.GetGiveUpHoldSeconds();
		if (countingHold)
		{
			s_fHoldSeconds += dt;
			float progress = Math.Clamp(s_fHoldSeconds / holdDuration, 0.0, 1.0);

			if (s_wGiveUpText)
			{
				s_wGiveUpText.SetText(WidgetManager.Translate("#KDK-Medical_GivingUp"));
				s_wGiveUpText.SetColor(Color(1.0, 0.80, 0.25, 1.0));
			}

			if (s_wGiveUpBarBg)
				s_wGiveUpBarBg.SetVisible(true);

			if (s_wGiveUpBarFill)
				s_wGiveUpBarFill.SetCurrent(progress);

			if (s_fHoldSeconds >= holdDuration && (s_iLastGiveUpSentTick == 0 || System.GetTickCount(s_iLastGiveUpSentTick) >= GIVEUP_COOLDOWN_MS))
			{
				s_iLastGiveUpSentTick = nowTick;
				SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
				if (pc)
					pc.KDK_RequestGiveUp();
			}
		}
		else
		{
			s_fHoldSeconds = 0;
			if (s_wGiveUpText)
			{
				s_wGiveUpText.SetText(WidgetManager.Translate("#KDK-Medical_GiveUpHint", holdDuration.ToString(-1, 1)));
				s_wGiveUpText.SetColor(Color(1.0, 0.80, 0.25, 1.0));
			}

			if (s_wGiveUpBarBg)
				s_wGiveUpBarBg.SetVisible(false);
		}
	}
}

modded class SCR_HUDManagerComponent
{
	protected override void OnUpdate(IEntity owner)
	{
		super.OnUpdate(owner);
		KDK_MedicalHud.Update(this);
	}

	override void OnDelete(IEntity owner)
	{
		KDK_MedicalHud.Destroy();
		super.OnDelete(owner);
	}
}
