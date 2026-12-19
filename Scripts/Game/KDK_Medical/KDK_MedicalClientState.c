sealed class KDK_MedicalTriageEntry
{
	vector m_vPosition;
	bool m_bBleeding;
}

sealed class KDK_MedicalClientState
{
	protected static bool s_bHasUnconsciousSync;
	protected static bool s_bIsCritical;
	protected static int s_iNearestResponderDistMeters = -1;
	protected static bool s_bResponderIsMedic;
	protected static bool s_bIsBeingTreated;
	protected static int s_iServerRemainingMs;
	protected static int s_iUnconsciousSyncTick;

	protected static bool s_bPostRevivePenaltyActive;
	protected static int s_iPostReviveEndTick;

	protected static bool s_bIsLocalMedic;
	protected static ref array<ref KDK_MedicalTriageEntry> s_aTriageEntries = {};

	static void SetUnconsciousState(bool isCritical, int nearestResponderDistMeters, bool responderIsMedic, bool isBeingTreated, int lockRemainingMs)
	{
		s_bHasUnconsciousSync = true;
		s_bIsCritical = isCritical;
		s_iNearestResponderDistMeters = nearestResponderDistMeters;
		s_bResponderIsMedic = responderIsMedic;
		s_bIsBeingTreated = isBeingTreated;
		s_iServerRemainingMs = lockRemainingMs;
		s_iUnconsciousSyncTick = System.GetTickCount();
	}

	static void ClearUnconsciousState()
	{
		s_bHasUnconsciousSync = false;
		s_bIsCritical = false;
		s_iNearestResponderDistMeters = -1;
		s_bIsBeingTreated = false;
		s_iServerRemainingMs = 0;
		s_iUnconsciousSyncTick = 0;
	}

	static bool HasUnconsciousSync()
	{
		return s_bHasUnconsciousSync;
	}

	static bool IsCritical()
	{
		return s_bIsCritical;
	}

	static int GetNearestResponderDistanceMeters()
	{
		return s_iNearestResponderDistMeters;
	}

	static bool IsResponderMedic()
	{
		return s_bResponderIsMedic;
	}

	static bool HasFriendlyResponderNearby()
	{
		return s_iNearestResponderDistMeters >= 0;
	}

	static bool IsBeingTreated()
	{
		return s_bIsBeingTreated;
	}

	static int GetCurrentLockDurationMs()
	{
		if (s_bIsCritical)
			return KDK_MedicalConfig.GetCriticalGiveUpDelaySeconds() * 1000;

		return KDK_MedicalConfig.GetNormalGiveUpDelaySeconds() * 1000;
	}

	static int GetRemainingGiveUpMs()
	{
		if (!s_bHasUnconsciousSync || s_iNearestResponderDistMeters < 0)
			return 0;

		int elapsed = System.GetTickCount(s_iUnconsciousSyncTick);
		int remaining = s_iServerRemainingMs - elapsed;
		if (remaining < 0)
			remaining = 0;

		return remaining;
	}

	static void SetPostRevivePenalty(bool active, int remainingMs)
	{
		s_bPostRevivePenaltyActive = active;
		if (active && remainingMs > 0)
			s_iPostReviveEndTick = System.GetTickCount() + remainingMs;
		else
			s_iPostReviveEndTick = 0;
	}

	static bool IsPostRevivePenaltyActive()
	{
		if (!s_bPostRevivePenaltyActive)
			return false;

		if (System.GetTickCount() >= s_iPostReviveEndTick)
		{
			s_bPostRevivePenaltyActive = false;
			return false;
		}

		return true;
	}

	static void SetTriageMarkers(bool isMedic, notnull array<float> flatCoords, notnull array<int> bleedingStates)
	{
		s_bIsLocalMedic = isMedic;
		s_aTriageEntries.Clear();

		if (!isMedic)
			return;

		int entryCount = bleedingStates.Count();
		if (flatCoords.Count() < entryCount * 3)
			entryCount = flatCoords.Count() / 3;

		for (int i = 0; i < entryCount; i++)
		{
			KDK_MedicalTriageEntry entry = new KDK_MedicalTriageEntry();
			int baseIdx = i * 3;
			entry.m_vPosition = Vector(flatCoords[baseIdx], flatCoords[baseIdx + 1], flatCoords[baseIdx + 2]);
			entry.m_bBleeding = bleedingStates[i] != 0;
			s_aTriageEntries.Insert(entry);
		}
	}

	static bool IsLocalMedic()
	{
		return s_bIsLocalMedic;
	}

	static array<ref KDK_MedicalTriageEntry> GetTriageEntries()
	{
		return s_aTriageEntries;
	}
}
