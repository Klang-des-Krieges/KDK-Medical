# KDK-Medical

`KDK-Medical` passt **ACE Medical Core Dev** (`6586079789278413`) so an, dass sich normale Gefechte bis zur tödlichen Verwundung wie im Basisspiel anfühlen, tödliche Treffer (außer Kopfschüssen, Stürzen und Overkill) jedoch einen kritischen Zustand erzeugen, für den ein Sanitäter nötig ist.

**Abhängigkeiten:** Arma Reforger, `ACE Core Dev` (`65AD7D0D9941A380`), `ACE Medical Core Dev` (`6586079789278413`), `KDK-Core` (`6A70C684F641059A`), `WCS_LoadoutEditor` (`61D57616CAFBB23D`). `ACE Medical Hitzones Dev` wird nicht verwendet; `KDK-Core` bleibt frei von ACE-Abhängigkeiten.

## Konfiguration (`$profile:KDK_Medical.json`)

Beim Serverstart lädt `KDK_MedicalConfig.c` die Datei `$profile:KDK_Medical.json` (bzw. legt sie mit den Standardwerten neu an) und überträgt die ACE-Parameter über `ACE_SettingsHelper` auf `ACE_Medical_Core_Settings`. Änderungen greifen nach einem Server-Neustart.

Wichtige Standardwerte:

| Schlüssel | Standard | Wirkung |
| --- | --- | --- |
| `defaultResilienceRegenScale` | `1.0` | Normales Aufwachen aus Ohnmacht wie in Vanilla |
| `secondChanceResilienceRegenScale` | `0.0` | Im kritischen Zustand kein selbstständiges Aufwachen |
| `bleedingRateScale` / `bloodRegenScale` / `resilienceDamageScale` | `1.0` | Blutverlust, Blutregeneration und Resilienzschaden wie in Vanilla |
| `bleedOutForPlayersEnabled` | `true` | Verbluten für Spieler aktiv |
| `minHealthScaledForEpinephrine` | `0.33` | Mindestgesundheit für Epinephrin |
| `medicalKitMaxHealScaled` / `medicalKitHealingPerExecution` | `1.0` / `10.0` | MedicalKit heilt überall bis 100 % |
| `secondChanceOnHead` / `Chest` / `Abdomen` | `0.0` / `1.0` / `1.0` | Zweite Chance bei Brust/Bauch, nicht bei Kopf |
| `secondChanceForFallDamageEnabled` / `secondChanceForAIEnabled` | `false` | Keine Zweite Chance bei Stürzen oder KI |
| `litterEnabled` | `false` | Medizinischer Müll deaktiviert |
| `painScreenEffectType` | `"WHITE_FLASH"` | Schmerz-Effekt (nur nach Second-Chance-Wiederbelebung sichtbar) |
| `overkillDamageThreshold` | `300.0` | Schadensschwelle für sofortigen Tod ohne Zweite Chance |
| `criticalTimeoutSeconds` | `300` | Automatischer Tod nach 5 Minuten im kritischen Zustand |
| `criticalGiveUpDelaySeconds` / `normalGiveUpDelaySeconds` | `15` / `30` | Sperrzeit für Aufgeben (kritisch / normale Ohnmacht) |
| `giveUpHoldSeconds` | `3.0` | Haltezeit der Feuertaste zum Aufgeben |
| `medicCheckRadiusMeters` | `150.0` | Suchradius für Sanitäter und Triage-Marker |
| `medicTreatmentSpeedMultiplier` | `1.5` | Behandlungsgeschwindigkeit für Sanitäter |
| `postRevivePenaltyDurationSeconds` | `60.0` | Dauer des Nachwirkungs-Malus nach kritischer Wiederbelebung |
| `postReviveStaminaDrainMultiplier` / `postReviveInitialStaminaCap` | `1.5` / `0.45` | Ausdauerverbrauch und maximale Startausdauer im Malus |

## Normaler Kampf und Hybrid-Morphin

- **Morphin** (`KDK_MedicalMorphine.c`): `ACE_Medical_ConsumableMorphine` prüft sowohl physischen Schaden als auch Schmerz/Nachwirkungs-Malus und wendet zusätzlich zu `ACE_Medical_MorphineDamageEffect` das reguläre `SCR_MorphineDamageEffect` (0,5 HP/s über 25 s) auf alle physischen HitZones an. Bewegung während der Injektion bleibt wie in Vanilla erlaubt.
- **Schmerzeffekt**: `ACE_Medical_PainScreenEffect` wird nur aktiviert, solange beim Spieler nach einer Second-Chance-Wiederbelebung der Nachwirkungs-Malus aktiv ist.

## Second Chance, Overkill und Timeout

- **Wiederholbare Zweite Chance**: ACE setzt beim Erwachen (`ALIVE`) den Second-Chance-Verlauf zurück, sodass jeder spätere tödliche Treffer erneut in den kritischen Zustand führen kann.
- **Overkill-Bypass** (`KDK_MedicalSecondChance.c`): `SCR_CharacterHealthHitZone::ComputeEffectiveDamage` prüft auf dem Server:
  - Explosionen und Splitter (Einzelschaden oder Summe innerhalb von 150 ms) ≥ `overkillDamageThreshold`
  - Kinetische Treffer (z. B. schwere Kaliber / Fahrzeugwaffen) ≥ `overkillDamageThreshold`
  - Tödlicher Feuer-/Brandschaden (`FIRE`, `INCENDIARY`) sowie tödliche Fahrzeugkollisionen (`COLLISION` auf physische HitZones)
  - In diesen Fällen gibt `ACE_Medical_IsSecondChanceEnabled()` `false` zurück und tötet sofort.
- **5-Minuten-Timeout**: `KDK_MedicalServerManager.c` beendet kritische Zustände nach `criticalTimeoutSeconds` automatisch.
- **Kill-Zurechnung**: `m_KDK_DownedInstigator` speichert den letzten feindlichen Schadensverursacher. `Kill()` ersetzt Selbst-, Verblutungs- oder durch Heilung überschriebene Instigator durch diesen Angreifer, sodass `KDK_Stat_Log`, `KDK_Equipment_Stats`, `KDK_Round_Events_Combat` und `KDK-Leaderboard` den Abschuss korrekt zuordnen.

## Sanitäter-Rolle, Triage und Nachwirkung

- **Sanitäter-Prüfung** (`KDK_MedicalHelper.c`): Ein Charakter ist Sanitäter, wenn er mindestens ein Item mit `ACE_Medical_MedicalKitInventoryStorageComponent` im Inventar oder in der Hand trägt. `SCR_EGroupRole.MEDIC` wird ignoriert.
- **Epinephrin** (`KDK_MedicalMedic.c`, `Configs/EntityCatalog/ACE_InventoryItems_EntityCatalog_Medical.conf`): `SCR_ArsenalItem` wird deaktiviert (`SCR_NonArsenalItemCostCatalogData` mit Versorgungskosten 3). Nur Sanitäter können Epinephrin verabreichen (`#KDK-Medical_FailReason_MedicOnly`).
- **Behandlungsgeschwindigkeit**: Sanitäter behandeln mit Faktor `1.5` bei Verbänden, Tourniquets, Kochsalzlösung, Epinephrin und `SCR_HealSupportStationAction`.
- **Triage-Marker** (`KDK_MedicalHud.c`): Lebende Sanitäter sehen bis zu 12 kritisch verletzte Verbündete innerhalb von 150 m als dezente 3D-Markierung (rot = blutend, gelb = stabilisiert). Es gibt keine Kartenmarker und keine XP-/Leaderboard-Belohnungen.
- **Nachwirkungs-Malus** (`KDK_MedicalPostRevive.c`): Nach einem Second-Chance-Revive bleiben für 60 s Schmerzen (Schmerz-HitZone auf max. 0,30 skaliert) und ein erhöhter Ausdauerverbrauch aktiv. Wendet ein Sanitäter anschließend Morphin und das MedicalKit an, endet der Malus sofort.

## Aufgeben und `KDK_Respawn_Logic.c`

- `KDK_MedicalGiveUp.c` erweitert `SCR_CharacterControllerComponent::KDK_GetRespawnBlockRemainingMs()` aus `KDK-Core`:
  - Ohne verbündeten Sanitäter im 150-m-Radius ist Aufgeben sofort möglich (`0 ms`).
  - Mit Sanitäter im Radius beträgt die Sperre `15 s` im kritischen Zustand und `30 s` bei normaler Ohnmacht.
- `SCR_RespawnComponent::RequestPlayerSuicide()` leitet bei `INCAPACITATED` auf den Server-RPC `KDK_RequestGiveUp` auf `SCR_PlayerController` um statt `ForceDeath()` aufzurufen.
- Das Bewusstlos-HUD (`KDK_Medical_UnconsciousHud.layout`) zeigt den Zustand, den Abstand zum nächsten Sanitäter, den Hinweis „Wird behandelt …“ und nach Ablauf der Sperre den Haltehinweis für die Feuertaste (`CharacterFire`, 3 s). Die kompakte Anzeige mit durchscheinendem Hintergrund und schmalem farbigen oberen Rand unterscheidet kritische Verletzungen (rot) von normaler Ohnmacht (orange). Der native Fortschrittsbalken erscheint beim Halten der Feuertaste und bleibt auf 0–100 % begrenzt. Das kleine Kreuz blendet die Anzeige für die aktuelle Ohnmacht aus. Auf dem Controller ist es orange hervorgehoben und wird mit A (Menüauswahl) aktiviert. Mit der Maus lässt es sich anklicken. Die Haltefunktion zum Aufgeben bleibt auch bei ausgeblendeter Anzeige aktiv. Bei einer erneuten Ohnmacht erscheint die Anzeige wieder.
- Lokalisierung: Deutsch (`de_de`) und Englisch (`en_us` / Fallback) in `Language/KDK_Medical_Translations.st`.

## Kompatibilität

- **WCS_LoadoutEditor / JXPLoadoutEditor / KDK-Arsenal**: `WCS_LoadoutEditor` überschreibt auf `MedicalKit_01_base.et` die Komponente `{5E4E8A7876A50FDC}` mit `SCR_UniversalInventoryStorageComponent` (`m_Size SLOT_1x1`). Da `KDK-Medical` von beiden Mods abhängt, lädt es danach und stellt `ACE_Medical_MedicalKitInventoryStorageComponent` auf `{5E4E8A7876A50FDC}` samt `m_Size SLOT_1x1` und den ACE-`MultiSlots` wieder her (so bleibt das MedicalKit auch für `MedicalKit_01_USSR.et` vollständig erhalten). Zusätzlich prüft `KDK_MedicalHelper.IsMedicalKitItem` auf `ACE_Medical_MedicalKitInventoryStorageComponent` sowie tragbare `SCR_HealSupportStationComponent`-Items. In `KDK-Arsenal` sind Epinephrin-Einträge nicht in `PPX_InventoryItems_EntityCatalog_US/USSR.conf` enthalten, und die Sanitäter-Loadouts `KDK_US_Medic.et` sowie `KDK_USSR_Medic.et` tragen jeweils das passende `MedicalKit`.
