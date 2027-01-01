# KDK-Medical

`KDK-Medical` passt **ACE Medical Core Dev** (`6586079789278413`) und **ACE Medical Circulation Dev** (`65AD7D4F994EA327`) an. Ein tödlicher Treffer mit Zweiter Chance führt zum Herzstillstand. Gewöhnliche Ohnmacht löst keinen Herzstillstand aus.

**Abhängigkeiten:** Arma Reforger, `ACE Core Dev` (`65AD7D0D9941A380`), `ACE Medical Core Dev` (`6586079789278413`), `ACE Medical Circulation Dev` (`65AD7D4F994EA327`). `ACE Medical Hitzones Dev` wird nicht verwendet; `KDK-Core` und `WCS_LoadoutEditor` sind keine Abhängigkeiten.

## Konfiguration (`$profile:KDK_Medical.json`)

Beim Serverstart lädt `KDK_MedicalConfig.c` die Datei `$profile:KDK_Medical.json` (bzw. legt sie mit den Standardwerten neu an) und überträgt die ACE-Parameter über `ACE_SettingsHelper` auf `ACE_Medical_Core_Settings`. Änderungen greifen nach einem Server-Neustart.

Wichtige Standardwerte. Werte außerhalb des erlaubten Bereichs setzt der Server beim Laden auf die nächste Grenze:

| Schlüssel | Standard | Erlaubt | Wirkung |
| --- | --- | --- | --- |
| `defaultResilienceRegenScale` | `1.0` | `0`–`10` | Normales Aufwachen aus Ohnmacht wie in Vanilla |
| `secondChanceResilienceRegenScale` | `0.0` | `0`–`10` | ACE-Core-Wert. Circulation regelt die Erholung nach Herzstillstand |
| `bleedingRateScale` / `bloodRegenScale` / `resilienceDamageScale` | `1.0` | `0`–`10` | Multiplikatoren für Blutung, Blutregeneration und Resilienzschaden |
| `maxTotalBleedingRate` | `-1.0` | ab `-1` | Höchste gesamte Blutungsrate in ml/s, negativ = unbegrenzt |
| `bleedOutForPlayersEnabled` | `true` | | Verbluten für Spieler aktiv |
| `minHealthScaledForEpinephrine` | `0.33` | `0`–`1` | ACE-Core-Wert ohne Einfluss auf den Circulation-Injektor |
| `medicalKitMaxHealScaled` | `1.0` | `0`–`1` | MedicalKit heilt überall bis 100 % |
| `medicalKitHealingPerExecution` | `10.0` | `0`–`100` | Heilung des MedicalKits pro Durchgang |
| `defaultSecondChance` | `1.0` | `0`–`1` | Zweite Chance an Armen, Beinen, Hüfte und Hals |
| `secondChanceOnHead` / `secondChanceOnChest` / `secondChanceOnAbdomen` | `0.0` / `1.0` / `1.0` | `0`–`1` | Zweite Chance an Kopf, Brust und Bauch |
| `secondChanceForFallDamageEnabled` / `secondChanceForAIEnabled` | `false` | | Keine Zweite Chance bei Stürzen oder KI |
| `playerCannotDie` | `false` | | ACE-Core-Schalter: Spieler sterben nicht |
| `litterEnabled` | `false` | | Medizinischer Müll deaktiviert |
| `litterCleanUpTime` | `600.0` | `0`–`3600` | Sekunden, bis Müll entfernt wird |
| `painScreenEffectType` | `"WHITE_FLASH"` | `NONE`, `WHITE_FLASH`, `GREY_FLASH`, `CHROMATIC_ABERRATION`, `RADIAL_BLUR` | Schmerz-Effekt (nur nach Second-Chance-Wiederbelebung sichtbar) |
| `overkillDamageThreshold` | `300.0` | `50`–`10000` | Schadensschwelle für sofortigen Tod ohne Zweite Chance |
| `overkillExplosiveEnabled` / `overkillHeavyKineticEnabled` / `overkillFireEnabled` / `overkillCollisionEnabled` | `true` | | Schaltet die einzelnen Overkill-Regeln |
| `criticalTimeoutSeconds` | `300` | `0`–`3600` | Automatischer Tod nach 5 Minuten ohne Behandlung im kritischen Zustand, `0` schaltet das ab |
| `criticalGiveUpDelaySeconds` | `15` | `0`–`600` | Sperrzeit für Aufgeben im kritischen Zustand |
| `giveUpHoldSeconds` | `1.5` | `0.5`–`10` | Haltezeit der Feuertaste zum Aufgeben |
| `cprSuccessCheckTimeoutSeconds` | `20.0` | `1`–`300` | Sekunden zwischen den Erfolgsprüfungen der Reanimation (ACE: 22) |
| `medicCheckRadiusMeters` | `150.0` | `0`–`1000` | Suchradius für Sanitäter und Helfer |
| `medicTreatmentSpeedMultiplier` | `1.5` | `0.1`–`10` | Behandlungsgeschwindigkeit für Sanitäter |
| `postRevivePenaltyDurationSeconds` | `60.0` | `0`–`3600` | Dauer des Nachwirkungs-Malus nach kritischer Wiederbelebung |
| `postReviveStaminaDrainMultiplier` | `1.5` | `1`–`10` | Ausdauerverbrauch im Malus |
| `postReviveInitialStaminaCap` | `0.45` | `0`–`1` | Maximale Startausdauer im Malus |

## Blut und Medikamente

- Circulation bestimmt Blutvolumen, Blutungsschwellen und Medikamentenwirkung. Morphin wirkt über das Dosissystem von Circulation (Schmerzlinderung, niedrigerer Puls). Zusätzlich heilt es wie in Vanilla 25 Sekunden lang alle Körperteile um 0,5 Punkte pro Sekunde (`KDK_MedicalMedic.c`). Eine weitere Dosis während der laufenden Heilung wirkt nur als Medikament und heilt nicht zusätzlich. Bei unverletzten Körperteilen startet keine Heilung, auch nicht für spätere Verletzungen. Gerät der Patient in den kritischen Zustand, endet eine laufende Heilung, damit sie einen tödlichen Kopftreffer nicht aufhebt. Eine neue Dosis heilt dann wieder die Körperteile, beendet aber weder den Herzstillstand noch die Bewusstlosigkeit. Eine Injektion durch einen Sanitäter zählt für die Nachbehandlung.

- **Schmerzeffekt**: `ACE_Medical_PainScreenEffect` wird nur aktiviert, solange beim Spieler nach einer Second-Chance-Wiederbelebung der Nachwirkungs-Malus aktiv ist.
- **Kochsalzlösung**: Ein Beutel gibt in 90 s 1500 ml von 3000 ml Blutvolumen (16,7 ml/s), eingestellt in `Prefabs/Items/Medicine/SalineBag_01/SalineBag_01_base.et`. Pro Patient läuft nur ein Beutel gleichzeitig. Ohne Blutung füllen zwei Beutel nacheinander ein leeres Blutvolumen auf. Bei Herzstillstand kann die Blutung 20 ml/s erreichen. Für die volle Wirkung ist sie deshalb zuerst zu stoppen.

## Second Chance, Overkill und Timeout

- **Zweite Chance**: Sie gilt für tödliche Treffer an jedem Körperteil außer dem Kopf. Brust und Bauch haben eigene Werte. Arme, Beine, Hüfte und Hals nutzen `defaultSecondChance`. Wer länger als eine Sekunde bewusstlos ist, stirbt durch den nächsten tödlichen Treffer.
- **Wiederholbare Zweite Chance**: ACE setzt beim Erwachen (`ALIVE`) den Second-Chance-Verlauf zurück, sodass jeder spätere tödliche Treffer erneut in den kritischen Zustand führen kann.
- **Overkill-Bypass** (`KDK_MedicalSecondChance.c`), geprüft auf dem Server:
  - Kinetische Treffer (schwere Kaliber, Fahrzeugwaffen, Hohlladungsstrahlen), Schalter `overkillHeavyKineticEnabled`: Der wirksame Schaden an der Gesundheit (nach Trefferzone und Panzerung) oder der dort ankommende Rohwert erreicht `overkillDamageThreshold`.
  - Explosionen und Splitter: Der wirksame Schaden (Einzelschaden oder Summe innerhalb von 150 ms) erreicht `overkillDamageThreshold`.
  - Feuerschaden (`FIRE` und Brandschaden über Zeit) sowie Fahrzeugkollisionen (`COLLISION` auf physische HitZones), wenn sie tödlich sind oder `overkillDamageThreshold` erreichen. Der einmalige Brandschaden beim Einschlag (`INCENDIARY`, z. B. Leuchtspur- oder Brandmunition) führt unabhängig von seiner Höhe nie zum sofortigen Tod.
  - In diesen Fällen gibt `ACE_Medical_IsSecondChanceEnabled()` `false` zurück und tötet sofort.
- **5-Minuten-Timeout**: `KDK_MedicalServerManager.c` beendet kritische Zustände automatisch, wenn der Patient insgesamt `criticalTimeoutSeconds` lang nicht behandelt wurde. Während einer Behandlung pausiert die Zeit und läuft danach weiter. Die Herz-Lungen-Wiederbelebung zählt nur als Behandlung, solange ein anderer lebender Spieler höchstens 5 m vom Patienten entfernt ist. Nach einer erfolgreichen Reanimation endet sie ganz.
- **Kill-Zurechnung**: `m_KDK_DownedInstigator` speichert den Angreifer, der den Spieler niedergestreckt hat. Kommt `Kill()` mit einem anderen Angreifer, zählt dieser nur, wenn eines davon zutrifft, sonst zählt der gespeicherte:
  - Er ist ein Game Master.
  - Er hat den letzten echten Schaden verursacht und ist nicht der Patient selbst (auch ein Verbündeter, also Teamkill).
  - Er ist ein Gegner des Patienten. Bei toten oder wartenden Spielern wird die Fraktion über die Spieler-ID bestimmt. Eine unbekannte Fraktion gilt nicht als gegnerisch.

  Verbluten, Hirntod und weitere tödliche Treffer übergeben den Angreifer, den das Spiel gerade am Patienten führt. Eine Heilung überschreibt diesen mit dem Behandelnden: Ein verbündeter Behandelnder, der nicht selbst den letzten echten Schaden verursacht hat, bekommt den Abschuss nicht. Selbstschaden und fehlender Angreifer zählen für den gespeicherten. Aufgeben und Timeout zählen immer für den ursprünglichen Angreifer. So ordnen `KDK_Stat_Log`, `KDK_Equipment_Stats`, `KDK_Round_Events_Combat` und `KDK-Leaderboard` den Abschuss zu.
- **Protokoll bei Umgehung der Sperre**: Stirbt ein Spieler im kritischen Zustand während der laufenden Aufgeben-Sperre, ohne dass `Kill()` aufgerufen wurde (kein Schaden, Verbluten, Timeout oder gültiges Aufgeben), schreibt der Server eine Warnung mit der Spieler-ID ins Log. Es gibt keine Strafe.

## Sanitäter-Rolle und Nachwirkung

- **Sanitäter-Prüfung** (`KDK_MedicalHelper.c`): Als Sanitäter gilt, wer ein MedicalKit im Inventar oder in der Hand trägt. Neben Gegenständen mit `ACE_Medical_MedicalKitInventoryStorageComponent` zählen auch die beiden Standard-MedicalKits der USA und der UdSSR, falls die ACE-Komponente fehlt. `SCR_EGroupRole.MEDIC` wird ignoriert.
- **Helfer-Suche** (`KDK_MedicalServerManager.c`): Der Server sucht im 150-m-Radius um jeden kritischen Patienten nach lebenden verbündeten Spielern. Ein Sanitäter hat Vorrang vor einem näheren Helfer. Wer den Patienten gerade behandelt, zählt immer als Helfer, auch ohne passende Vorräte und bei Radius `0`. Findet die Suche während einer Behandlung niemanden, meldet sie einen Helfer in 0 m Abstand. Die lebenden Spieler werden nur ermittelt, wenn jemand kritisch ist, einmal pro Durchlauf. Inventare werden nur bei Verbündeten im Radius geprüft. Das Ergebnis pro Spieler gilt 2 Sekunden.
- Alle Spieler können die Medikamente im Arsenal beziehen und anwenden. Epinephrin kann auch bei Herzstillstand verabreicht werden und beschleunigt die Erfolgsprüfung der Reanimation um bis zu 50 Prozent.
- **Behandlungsgeschwindigkeit**: Sanitäter behandeln mit Faktor `1.5` bei Verbänden, Tourniquets, Kochsalzlösung, Epinephrin und `SCR_HealSupportStationAction`.
- **Nachwirkungs-Malus** (`KDK_MedicalPostRevive.c`): Nach dem Aufwachen aus dem kritischen Zustand bleiben für 60 s Schmerzen (Schmerz-HitZone auf max. 0,30 skaliert) und ein erhöhter Ausdauerverbrauch aktiv. Wendet ein Sanitäter anschließend Morphin und das MedicalKit an, endet der Malus sofort. Bei voller Gesundheit reicht Morphin.

## Aufgeben und Pausemenü

- `KDK_MedicalGiveUp.c` stellt auf `SCR_CharacterControllerComponent` die Methode `KDK_Medical_GetGiveUpBlockRemainingMs()` bereit:
  - Nur im kritischen Zustand (Zweite Chance) gilt die KDK-Medical-Sperre: Ohne verbündeten Sanitäter oder Helfer mit passenden Vorräten im 150-m-Radius ist Aufgeben sofort möglich (`0 ms`), sonst beträgt die Sperre `15 s`. Während einer Behandlung gilt der Behandelnde als Helfer. Länger als 15 Sekunden sperrt auch eine Behandlung nicht.
  - Bei normaler Ohnmacht oder außerhalb der Ohnmacht gibt die Methode `-1` zurück.
- Läuft `KDK-Medical` ohne `KDK-Core` (`"KDK_RespawnLogic".ToType() == null`), sperrt `KDK_MedicalGiveUp.c` den Respawn-Button im Pausemenü (`PauseMenuUI`) während der kritischen Sperrzeit selbst. Ist `KDK-Core` geladen, übernimmt dessen `PauseMenuUI` die Steuerung und fragt `KDK_Medical_GetGiveUpBlockRemainingMs()` per `ScriptModule.Call` ab, ohne dass eine der beiden Mods von der anderen abhängt.
- `SCR_RespawnComponent::RequestPlayerSuicide()` leitet nur im kritischen Zustand auf den Server-RPC `KDK_RequestGiveUp` auf `SCR_PlayerController` um statt `ForceDeath()` aufzurufen. Der Server lehnt den RPC bei nicht kritischen Spielern und während der Sperre ab. Pro Spieler bearbeitet er höchstens eine Anfrage je 500 ms, weitere verwirft er. Den kritischen Zustand sendet der Server nur für kritische Patienten. Endet er, folgt einmal die Meldung „nicht kritisch“. Lebt der lokale Charakter, verwirft der Client einen kritischen Zustand, der älter als 2 Sekunden ist.
- Das Bewusstlos-HUD (`KDK_Medical_UnconsciousHud.layout`) erscheint nur im kritischen Zustand und sitzt am unteren Bildschirmrand, mittig und knapp oberhalb des Kompasses von COALITIONSquadInterface. Von oben nach unten zeigt es den Zustand (kritisch in Rot; nach erfolgreicher Reanimation bei stabilem Kreislauf „Puls stabil: Aufwachen …“ in Grün, sonst „Puls vorhanden: Kreislauf noch instabil“ in Gelb; der schmale obere Rand hat dieselbe Farbe), die Aufgeben-Zeile, den Abstand zum nächsten verbündeten Sanitäter (ersatzweise zum nächsten geeigneten Helfer), den Hinweis „Wird behandelt …“ und eine dezente Hinweiszeile zum Ausblenden. Die Aufgeben-Zeile ist gelb hervorgehoben, sobald das Aufgeben möglich ist („Aufgeben möglich: Feuertaste 1.5s halten“, `CharacterFire`). Während der Sperre steht dort grau der Countdown. Beim Halten der Feuertaste erscheint der Fortschrittsbalken mittig unter der Aufgeben-Zeile. Zwei helle Striche markieren Anfang und Ende (0 und 100 %).
- Die Aktion `KDK_MedicalDismissHud` (Leertaste oder A am Controller, Kontext `KDK_MedicalHudContext`) blendet die Anzeige aus und beim nächsten Drücken wieder ein. Die Hinweiszeile nennt je nach zuletzt genutztem Gerät die passende Taste. Bei einer erneuten kritischen Ohnmacht erscheint die Anzeige wieder. Der Kontext braucht das Overlay-Flag (`Flags 0x2`): Ohne es sperrt er alle Kontexte mit niedrigerer Priorität, darunter `IngameContext` mit Pausemenü (ESC) und Game-Master-Umschaltung.
- Zum Aufgeben zählt die Feuertaste (`CharacterFire`) oder die linke Maustaste (`MouseLeft`), auch bei ausgeblendeter Anzeige. Die Haltezeit zählt erst, nachdem die Taste seit Beginn des kritischen Zustands einmal kurz (150 ms) losgelassen wurde, ebenso nach jeder Sperre und nach einem geöffneten Menü. Solange die Haltezeit zählt, ist die Anzeige mit Fortschrittsbalken auch dann sichtbar, wenn sie ausgeblendet wurde. Loslassen oder Öffnen eines Menüs setzt die Haltezeit zurück. Bei geöffnetem Menü reagiert die Anzeige auf keine Eingaben. Aufgeben bleibt auch bei stabilem Puls möglich.
- Bei Blutverlust der Klasse III oder IV zählen Helfer ohne MedicalKit nur mit anwendbarer Kochsalzlösung. Das gilt auch bei stabilem Kreislauf oder gleichzeitiger Blutung. Bei geringerem Blutverlust zählen Riechsalz bei stabilem Kreislauf, Verbände bei Blutungen und Tourniquets bei einer dafür geeigneten Extremitätenblutung. Nach einer erfolgreichen Reanimation zählt anwendbare Kochsalzlösung bei nicht stabilem Kreislauf auch unterhalb von Klasse III. Bereits angelegte Tourniquets und laufende Infusionen zählen nicht.
- Lokalisierung: Deutsch (`de_de`) und Englisch (`en_us` / Fallback) in `Language/KDK_Medical_Translations.st`.

## Kompatibilität

- **WCS_LoadoutEditor / JXPLoadoutEditor / KDK-Arsenal**: `WCS_LoadoutEditor` überschreibt auf `MedicalKit_01_base.et` die Komponente `{5E4E8A7876A50FDC}` mit `SCR_UniversalInventoryStorageComponent` (`m_Size SLOT_1x1`). KDK-Medical setzt für dieselbe Komponente den ACE-Lagertyp mit Größe `SLOT_1x1`. Die Maße sind auf `5 5 5` gesetzt, weil der Fallschirm-Rucksack nur Gegenstände bis `5 5 5` aufnimmt. Das Volumen bleibt bei 3000, deshalb passt das MedicalKit nicht in kleine Taschen. Das Eigengewicht beträgt 1 kg. Lädt `WCS_LoadoutEditor` nach `KDK-Medical` (ohne gemeinsame Abhängigkeit), greift in `KDK_MedicalBackpackLimit.c` eine zusätzliche Prüfung in `SCR_UniversalInventoryStorageComponent::CanStoreItem`, sodass das MedicalKit auch dann nur Verbrauchsgüter (`SCR_ConsumableItemComponent`) aufnimmt. Die Sanitäter-Loadouts in KDK-Arsenal enthalten jeweils das passende MedicalKit.
- **MedicalKit-Limit pro Rucksack** (`KDK_MedicalBackpackLimit.c`): `SCR_UniversalInventoryStorageComponent` begrenzt jeden Rucksack (`LoadoutBackpackArea`) in `CanStoreItem`, `CanStoreResource`, `CanReplaceItem` und `GetEstimatedCountFitForResourceWeight` auf höchstens ein MedicalKit, auch über verschachtelte Unterbehälter hinweg. Das Umsortieren im selben Rucksack und das Ersetzen eines vorhandenen MedicalKits bleiben erlaubt. Die Prüfung läuft auf Client und Server und greift damit im Inventar, beim Aufheben, im Arsenal und beim Laden gespeicherter Loadouts.
- **Arsenal**: Beim Start ergänzt KDK-Medical die PPX-Gegenstandskataloge der USA und der UdSSR um fehlende Einträge aus der ACE-Medikamentenliste. Das Skript erkennt diese Kataloge an der Teilliste `Others - NonArsenalCosts`. ACE sortiert die Teillisten nach aufsteigender Priorität. Die ergänzte Medikamentenliste erhält `int.MAX` und steht damit am Ende des Katalogs, auch in der Kategorie `ALL` von WCS_LoadoutEditor V1. Epinephrin, Riechsalz, Metoprolol, Naloxon und Phenylephrin kosten jeweils einen Vorrat (`Configs/EntityCatalog/ACE_InventoryItems_EntityCatalog_Medical.conf`, Überschreibung der ACE-Preise). Der Loadout-Preis zählt auch den Inhalt des MedicalKits: Tasche 3, 8 Morphin 8, je 8 der fünf ACE-Medikamente 40, 3 Kochsalz 3, Verbände 0, zusammen 54 Vorräte.
