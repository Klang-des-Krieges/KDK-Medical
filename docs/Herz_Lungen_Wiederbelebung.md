# Herz-Lungen-Wiederbelebung

ACE Medical Circulation Dev erweitert die Behandlung nach einer Zweiten Chance um den Herzstillstand. Puls und Blutdruck können am Patienten überprüft werden.

- Der Patient wird in Rückenlage gebracht. Ein Helfer führt die Herz-Lungen-Wiederbelebung am Brustkorb aus.
- ACE prüft den Erfolg nach jeweils etwa 22 Sekunden. Die Erfolgschance hängt vom verbleibenden Blutvolumen ab und liegt pro Versuch zwischen 0 und 40 Prozent. Bei geringem Blutvolumen ist vorher eine Behandlung mit Kochsalzlösung nötig.
- Nach erfolgreicher Wiederbelebung des Kreislaufs benötigt der Patient weiterhin die Behandlung mit dem MedicalKit und Epinephrin durch einen Sanitäter. Epinephrin ist erst bei wiederhergestelltem Herzschlag, gestoppter Blutung und mindestens 33 Prozent Gesundheit möglich (Standardwert).
- Bei gewöhnlichen Verletzungen und Ohnmacht gelten die KDK-Medical-Werte für Blutung, Blutvolumen, Resilienz und Morphin. Ein Herzstillstand dauert höchstens bis zum kritischen Timeout. Verbluten und Sauerstoffmangel im Gehirn können zum Tod führen.
- Die zusätzlichen Kreislaufmedikamente sind im regulären Arsenal und MedicalKit deaktiviert. Die vier bisherigen MedicalKit-Inhalte bleiben erhalten.
- Aufgeben ist wie gewohnt über die Feuertaste oder das Pausemenü möglich. Die drei Sekunden Haltezeit und die Sperre von 15 Sekunden bei kritischer Verletzung bzw. 30 Sekunden bei gewöhnlicher Ohnmacht mit Sanitäter in der Nähe bleiben bestehen.

Technisch wird der Herzstillstand nur durch die von ACE Medical Core gewährte Zweite Chance ausgelöst. Die Kreislaufzustände können gewöhnliche Verletzungen nicht in eine zusätzliche Ohnmacht versetzen. Nach erfolgreicher Herz-Lungen-Wiederbelebung führt der Zustandsautomat zurück zu einem stabilen Kreislauf. Bis Epinephrin verabreicht wird, bleibt die Resilienz-Regeneration entsprechend KDK Medical gesperrt. Die ursprünglichen ACE-Core-Präparate für Morphin und Epinephrin sowie die ursprünglichen Blutungswerte werden in den bestehenden Prefabs wiederhergestellt.
