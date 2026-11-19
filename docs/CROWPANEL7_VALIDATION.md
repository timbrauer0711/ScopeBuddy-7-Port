# CrowPanel 7 Port: Prüfstand

Stand: 19. November 2026, Firmware `0.5.1-7port.1`.

## Bestätigt

- Windows-Build mit Espressif Platform 6.12.0 und dem festgelegten
  ESP-IDF-5.4.0-Paket erfolgreich.
- Anwendung, Board-Treiber und Bootloader kompiliert und gelinkt.
- Firmware-Image: 722.048 Bytes; esptool bestätigt Prüfsumme und Image-Hash.
- Statischer RAM-Bedarf: 117.088 Bytes; Programmgröße: 721.652 Bytes.
- Installations-Image mit Bootloader, Partitionstabelle und Anwendung
  erzeugt; Flash-Offset `0x0`, DIO, 80 MHz, 4 MB.
- Angeschlossenes Gerät über USB identifiziert: ESP32-S3 Revision 0.2,
  8 MB eingebettetes PSRAM, 4 MB Quad-Flash, 40-MHz-Quarz.
- Vorherigen Flash vollständig lokal gesichert (4.194.304 Bytes, SHA-256).
- Installations-Image über USB geschrieben; Geräte-Hash erfolgreich geprüft,
  anschließend automatischer Neustart.
- YAML-Dateien für Abhängigkeiten und GitHub-Workflows geprüft.

## Noch am Gerät zu prüfen

- Stabile RGB-Darstellung bei Kaltstart und Neustart.
- Touch-Orientierung und Navigation, einschließlich aller vier Ecken.
- Einkanal-Diagnose an GPIO38: 1 kHz, 50 %.
- Zweikanal-Diagnose an GPIO38/GPIO43: 1 kHz, 50 %, 100 µs Versatz.
- Beide Ausgänge nach Stoppen LOW.
- Alle 15 Lektionen, insbesondere Wechsel zwischen LEDC und RMT.

Die Diagnose-Sollwerte sind noch keine am Oszilloskop bestätigten Messwerte.
Die automatischen GitHub-Builds für ESP-IDF 5.4.2 und das ursprüngliche
P4-Profil müssen nach der Veröffentlichung separat erfolgreich durchlaufen.
