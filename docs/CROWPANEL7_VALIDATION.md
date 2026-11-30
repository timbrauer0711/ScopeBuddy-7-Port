# CrowPanel 7 Port: Prüfstand

Stand: 30. November 2026, Firmware `0.5.1-7port.1`.

## Bestätigt

- Windows-Build mit Espressif Platform 6.12.0 und dem festgelegten
  ESP-IDF-5.4.0-Paket erfolgreich.
- Anwendung, Board-Treiber und Bootloader kompiliert und gelinkt.
- esptool bestätigt Prüfsumme und Image-Hash der erzeugten Firmware.
- Installations-Image mit Bootloader, Partitionstabelle und Anwendung
  erzeugt; Flash-Offset `0x0`, DIO, 80 MHz, 4 MB.
- Angeschlossenes Gerät über USB identifiziert: ESP32-S3 Revision 0.2,
  8 MB eingebettetes PSRAM, 4 MB Quad-Flash, 40-MHz-Quarz.
- Vorherigen Flash vollständig lokal gesichert (4.194.304 Bytes, SHA-256).
- Installations-Image über USB geschrieben; Geräte-Hash erfolgreich geprüft,
  anschließend automatischer Neustart.
- YAML-Dateien für Abhängigkeiten und GitHub-Workflows geprüft.
- PSRAM-Speichertest auf dem Gerät erfolgreich; 8 MB erkannt.
- RGB-Ausgabe auf dem Gerät bestätigt: sichtbare, lesbare Diagnoseanzeige.

## Behobenes Touchproblem am Testgerät

Am 28. November 2026 bestätigte der Benutzer nach erneutem Einsetzen des
schmalen Touch-Flachbandkabels am Anschluss J4/P4, dass das ScopeBuddy-Menü
erscheint und die Schaltflächen auf Berührung reagieren. Die Nahaufnahmen
bestätigen `DIS08070H V3.0`. Damit ist das zuvor beobachtete Touchproblem am
Testgerät behoben. Die folgenden Diagnoseergebnisse stammen aus der Zeit
vor dem erneuten Einsetzen des Kabels.

- Der PCA9557 antwortet auf I2C-Adresse `0x18`.
- An `0x5d` und `0x14` antwortet kein GT911, auch nach V3-Resetsequenz,
  Wartezeit und vollständigem Stromneustart.
- Direkte Produktregister-Lesungen, mit Repeated START sowie mit getrennten
  Schreib-/Lesezugriffen, werden ebenfalls nicht bestätigt (NACK).
- Ein zusätzlicher Test des in älteren Treiberkommentaren genannten direkten
  Resets über GPIO38 brachte ebenfalls keine Touchantwort. Diese abweichende
  Pinbelegung wurde nicht in das normale Profil übernommen.
- Die serielle Fehlerausgabe wurde auch im normalen Profil ohne Standardkonsole
  geprüft; sie initialisiert UART0 nur bei fehlgeschlagenem Programmstart.
- Die vollständige Original-Firmware wurde für einen Vergleich wiederhergestellt
  und per Flash-Hash geprüft. Die ursprüngliche Demo ist sichtbar, laut
  Benutzer aber ebenfalls nicht per Touch bedienbar. Ihre serielle Ausgabe
  wiederholt die ungültigen Koordinaten `882 / 617`.
- Das erste Übersichtsbild zeigte `DIS08070H`; die Revision und der Sitz des
  Touchkabels waren darauf noch nicht sicher erkennbar.
- Neue Softwarekorrektur: Vor dem I2C-Start wird der native USB-D+-Pull-up auf
  GPIO20 explizit abgeschaltet. Ein [Hardwarebericht zum selben Board](https://github.com/esphome/devices.esphome.io/pull/1494/files)
  beschreibt, dass die sdkconfig-Einstellungen allein diesen Pull-up nicht
  zuverlässig abschalten. Der Bericht betrifft neuere IDF-Versionen; ob dies
  das Problem mit unserem IDF 5.4.0 behebt, wurde anschließend am Gerät geprüft:
  Der Build war erfolgreich, die Anwendung wurde über COM4 geschrieben und
  ihr Flash-Hash bestätigt. Nach Neustart bleibt während einer achtsekündigen
  seriellen Aufzeichnung `GT911 touch: ESP_ERR_NOT_FOUND` bestehen. Diese
  Korrektur hat das Touchproblem des Testgeräts nicht behoben.

Bei fehlendem Touch bleibt die Anzeige eingeschaltet und zeigt eine konkrete
Fehlermeldung. Messaufgaben werden in diesem Zustand nicht gestartet.

## Noch am Gerät zu prüfen

Am 30. November meldete der Benutzer mit einem FNIRSI 2C23T an GPIO38
bei Aufgabe 2 eine Abweichung: 25 % HIGH gemessen, 75 % als Lösung angezeigt.
Eine weitere Abweichung wurde bei Aufgabe 4 gemeldet, während Aufgabe 3
laut Benutzer passte. Die Verbindung blieb dabei unverändert.

Die Codeprüfung ergab einen Fehler im PWM-Lösungswert: `ledc_get_duty()`
liest den aktiven PWM-Zyklus, während neue Einstellungen erst mit dem
nächsten Zyklus wirksam werden (siehe ESP-IDF 5.4.0, `driver/ledc.h`).
Die unmittelbar nach dem Umschalten ausgeführte Abfrage konnte daher den
vorherigen Tastgrad als neue Lösung übernehmen. Die Rückgabe wird jetzt
aus der konfigurierten quantisierten Einstellung berechnet. Dies ist keine
Messung am Ausgang. Die Korrektur ist noch am Oszilloskop zu bestätigen.
Die angezeigte Aufgabennummer zählt neue Aufgaben innerhalb einer Lektion;
aus den gemeldeten Nummern 2, 3 und 4 lässt sich kein anderer Signalweg
ableiten. Wechselnde Abweichungen sind mit dem alten PWM-Rücklesewert
vereinbar, aber noch kein abgeschlossener Hardware-Nachweis der Ursache.
Der korrigierte CrowPanel7-Build war erfolgreich. Die Anwendung wurde über
COM4 auf das Testgerät geschrieben, ihr Flash-Hash bestätigt und das Gerät
neu gestartet. Der erneute Vergleich der angezeigten Lösung mit dem
Oszilloskop steht aus.

- Stabile RGB-Darstellung bei Kaltstart und Neustart.
- Touch-Orientierung und Navigation, einschließlich aller vier Ecken.
- Einkanal-Diagnose an GPIO38: 1 kHz, 50 %.
- Zweikanal-Diagnose an GPIO38/GPIO43: 1 kHz, 50 %, 100 µs Versatz.
- Beide Ausgänge nach Stoppen LOW.
- Alle 15 Lektionen, insbesondere Wechsel zwischen LEDC und RMT.

Die Diagnose-Sollwerte sind noch keine am Oszilloskop bestätigten Messwerte.
Die optionalen GitHub-Workflow-Vorlagen für ESP-IDF 5.4.2 und das ursprüngliche
P4-Profil sind noch nicht ausgeführt worden. Es liegt noch keine vollständige
Hardwarefreigabe als bedienbarer Trainer vor.
