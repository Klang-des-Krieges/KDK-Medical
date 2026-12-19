sealed class KDK_MedicalHud
{
	protected static const ResourceName UNCONSCIOUS_LAYOUT = "{6A7E4D1C8B2F9301}UI/layouts/KDK_Medical_UnconsciousHud.layout";
	protected static const ResourceName TRIAGE_LAYOUT = "{6A7E4D1C8B2F9302}UI/layouts/KDK_Medical_TriageMarker.layout";
	protected static const int MAX_TRIAGE_WIDGETS = 12;
	protected static const int GIVEUP_COOLDOWN_MS = 2000;

	protected static Widget s_wUnconsciousRoot;
	protected static TextWidget s_wStateText;
	protected static TextWidget s_wMedicText;
	protected static TextWidget s_wTreatmentText;
	protected static TextWidget s_wGiveUpText;
	protected static Widget s_wGiveUpBarBg;
	protected static ProgressBarWidget s_wGiveUpBarFill;
	protected static Widget s_wStateAccent;
	protected static Widget s_wDismissButton;
	protected static Widget s_wDismissText;
	protected static SCR_ChimeraCharacter s_UnconsciousCharacter;
	protected static bool s_bDismissed;
	protected static bool s_bDismissReady;

	protected static ref array<Widget> s_aTriageRoots = {};
	protected static int s_iLastUpdateTick;
	protected static float s_fHoldSeconds;
	protected static int s_iLastGiveUpSentTick;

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
			HideTriageMarkers();
			s_fHoldSeconds = 0;
			return;
		}

		CharacterControllerComponent controller = localChar.GetCharacterController();
		if (!controller)
		{
			HideUnconscious();
			HideTriageMarkers();
			s_fHoldSeconds = 0;
			return;
		}

		ECharacterLifeState lifeState = controller.GetLifeState();
		if (lifeState == ECharacterLifeState.INCAPACITATED)
		{
			if (s_UnconsciousCharacter != localChar)
			{
				HideUnconscious();
				s_UnconsciousCharacter = localChar;
				s_fHoldSeconds = 0;
			}
			UpdateUnconscious(hudManager, dt, nowTick);
			HideTriageMarkers();
			return;
		}

		HideUnconscious();
		s_fHoldSeconds = 0;

		if (lifeState == ECharacterLifeState.ALIVE && KDK_MedicalClientState.IsLocalMedic())
			UpdateTriageMarkers(hudManager, localChar);
		else
			HideTriageMarkers();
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
		s_wDismissButton = null;
		s_wDismissText = null;

		foreach (Widget w : s_aTriageRoots)
		{
			if (w)
				w.RemoveFromHierarchy();
		}

		s_aTriageRoots.Clear();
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
		s_wDismissButton = s_wUnconsciousRoot.FindAnyWidget("DismissButton");
		s_wDismissText = s_wUnconsciousRoot.FindAnyWidget("DismissText");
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
		s_bDismissed = false;
		s_bDismissReady = false;
		if (s_wUnconsciousRoot)
			s_wUnconsciousRoot.SetVisible(false);
	}

	protected static void UpdateUnconscious(notnull SCR_HUDManagerComponent hudManager, float dt, int nowTick)
	{
		if (!EnsureUnconsciousWidgets(hudManager))
			return;

		MenuManager menuManager = GetGame().GetMenuManager();
		bool menuOpen = menuManager && menuManager.IsAnyMenuOpen();
		bool showPopup = !s_bDismissed && !menuOpen;
		s_wUnconsciousRoot.SetVisible(showPopup);

		InputManager inputManager = GetGame().GetInputManager();
		bool overDismiss = false;
		if (showPopup && inputManager && s_wDismissButton)
		{
			bool gamepad = inputManager.GetLastUsedInputDevice() == EInputDeviceType.GAMEPAD;
			if (gamepad)
			{
				inputManager.ActivateAction("MenuSelect");
				bool pressed = inputManager.GetActionTriggered("MenuSelect");
				if (pressed && s_bDismissReady)
					DismissUnconscious();
				s_bDismissReady = !pressed;
			}
			else
			{
				inputManager.ActivateContext("KDK_MedicalCursorContext");
				overDismiss = IsMouseOverDismiss();
				s_bDismissReady = false;
			}
			if (s_wDismissText)
			{
				if (gamepad || overDismiss)
					s_wDismissText.SetColor(Color(0.761, 0.392, 0.078, 1));
				else
					s_wDismissText.SetColor(Color(1, 1, 1, 1));
			}
		}
		else
			s_bDismissReady = false;

		bool isCritical = KDK_MedicalClientState.IsCritical();
		if (s_wStateAccent)
		{
			if (isCritical)
				s_wStateAccent.SetColor(Color(0.95, 0.35, 0.30, 1.0));
			else
				s_wStateAccent.SetColor(Color(0.76, 0.39, 0.08, 1.0));
		}

		if (s_wStateText)
		{
			if (isCritical)
			{
				s_wStateText.SetText(WidgetManager.Translate("#KDK-Medical_State_Critical"));
				s_wStateText.SetColor(Color(0.95, 0.35, 0.30, 1.0));
			}
			else
			{
				s_wStateText.SetText(WidgetManager.Translate("#KDK-Medical_State_Unconscious"));
				s_wStateText.SetColor(Color(1.0, 1.0, 1.0, 1.0));
			}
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

		int remainingMs = KDK_RespawnLogic.GetLocalBlockRemainingMs();
		if (remainingMs > 0)
		{
			s_fHoldSeconds = 0;
			if (s_wGiveUpText)
				s_wGiveUpText.SetText(WidgetManager.Translate("#KDK-Medical_GiveUpLocked", KDK_RespawnLogic.ToSeconds(remainingMs).ToString()));

			if (s_wGiveUpBarBg)
				s_wGiveUpBarBg.SetVisible(false);

			return;
		}

		bool holdingFire = false;
		if (!menuOpen && inputManager)
		{
			inputManager.ActivateContext("CharacterWeaponContext");
			holdingFire = !overDismiss && inputManager.GetActionValue("CharacterFire") > 0.5;
		}

		float holdDuration = KDK_MedicalConfig.GetGiveUpHoldSeconds();
		if (holdingFire)
		{
			s_fHoldSeconds += dt;
			float progress = Math.Clamp(s_fHoldSeconds / holdDuration, 0.0, 1.0);

			if (s_wGiveUpText)
				s_wGiveUpText.SetText(WidgetManager.Translate("#KDK-Medical_GivingUp"));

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
				int holdSecondsInt = Math.Round(holdDuration);
				s_wGiveUpText.SetText(WidgetManager.Translate("#KDK-Medical_GiveUpHint", holdSecondsInt.ToString()));
			}

			if (s_wGiveUpBarBg)
				s_wGiveUpBarBg.SetVisible(false);
		}
	}

	static void DismissUnconscious()
	{
		if (!s_UnconsciousCharacter || !s_wUnconsciousRoot || !s_wUnconsciousRoot.IsVisible())
			return;

		MenuManager menuManager = GetGame().GetMenuManager();
		if (menuManager && menuManager.IsAnyMenuOpen())
			return;

		s_bDismissed = true;
		s_wUnconsciousRoot.SetVisible(false);
	}

	protected static bool IsMouseOverDismiss()
	{
		float x, y, width, height;
		s_wDismissButton.GetScreenPos(x, y);
		s_wDismissButton.GetScreenSize(width, height);
		int mouseX, mouseY;
		WidgetManager.GetMousePos(mouseX, mouseY);
		return mouseX >= x && mouseX < x + width && mouseY >= y && mouseY < y + height;
	}

	protected static void HideTriageMarkers()
	{
		foreach (Widget w : s_aTriageRoots)
		{
			if (w)
				w.SetVisible(false);
		}
	}

	protected static void UpdateTriageMarkers(notnull SCR_HUDManagerComponent hudManager, notnull SCR_ChimeraCharacter localChar)
	{
		array<ref KDK_MedicalTriageEntry> entries = KDK_MedicalClientState.GetTriageEntries();
		if (!entries || entries.IsEmpty())
		{
			HideTriageMarkers();
			return;
		}

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		BaseWorld world = GetGame().GetWorld();
		if (!workspace || !world)
		{
			HideTriageMarkers();
			return;
		}

		int winWidth = workspace.GetWidth();
		int winHeight = workspace.GetHeight();
		float maxRadius = KDK_MedicalConfig.GetMedicCheckRadiusMeters();
		vector localPos = localChar.GetOrigin();

		int count = Math.Min(entries.Count(), MAX_TRIAGE_WIDGETS);
		for (int i = 0; i < count; i++)
		{
			Widget root = EnsureTriageWidget(hudManager, i);
			if (!root)
				continue;

			KDK_MedicalTriageEntry entry = entries[i];
			float dist = vector.Distance(localPos, entry.m_vPosition);
			if (dist > maxRadius)
			{
				root.SetVisible(false);
				continue;
			}

			vector worldPos = entry.m_vPosition + Vector(0, 0.9, 0);
			vector screenPos = workspace.ProjWorldToScreen(worldPos, world);
			if (screenPos[2] <= 0)
			{
				root.SetVisible(false);
				continue;
			}

			int px = workspace.DPIScale(screenPos[0]);
			int py = workspace.DPIScale(screenPos[1]);
			if (px < 0 || px > winWidth || py < 0 || py > winHeight)
			{
				root.SetVisible(false);
				continue;
			}

			Widget markerBox = root.GetChildren();
			if (markerBox)
				FrameSlot.SetPos(markerBox, screenPos[0] - 32.0, screenPos[1] - 24.0);

			TextWidget iconText = TextWidget.Cast(root.FindAnyWidget("TriageIcon"));
			TextWidget distText = TextWidget.Cast(root.FindAnyWidget("TriageDistance"));
			Color color = Color(0.95, 0.75, 0.20, 0.85);
			if (entry.m_bBleeding)
				color = Color(0.90, 0.22, 0.20, 0.85);

			if (iconText)
				iconText.SetColor(color);

			if (distText)
			{
				distText.SetColor(color);
				distText.SetText(WidgetManager.Translate("#KDK-Medical_TriageDistance", Math.Round(dist).ToString()));
			}

			root.SetVisible(true);
		}

		for (int j = count; j < s_aTriageRoots.Count(); j++)
		{
			if (s_aTriageRoots[j])
				s_aTriageRoots[j].SetVisible(false);
		}
	}

	protected static Widget EnsureTriageWidget(notnull SCR_HUDManagerComponent hudManager, int index)
	{
		while (s_aTriageRoots.Count() <= index)
		{
			Widget w = hudManager.CreateLayout(TRIAGE_LAYOUT, EHudLayers.LOW, 0);
			if (!w)
				return null;

			w.SetVisible(false);
			s_aTriageRoots.Insert(w);
		}

		return s_aTriageRoots[index];
	}
}

sealed class KDK_MedicalDismissButton : ScriptedWidgetComponent
{
	override bool OnClick(Widget w, int x, int y, int button)
	{
		if (button != 0)
			return false;

		KDK_MedicalHud.DismissUnconscious();
		return true;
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
