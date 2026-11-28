# ScopeBuddy 7 Port

Lokale Anpassung von [ScopeBuddy von Johannes Börnsen](https://github.com/johannesboernsen/ScopeBuddy)
für **Elecrow CrowPanel 7.0 HMI, ESP32-S3-WROOM-1-N4R8, 800×480 RGB,
GT911, 4 MB Flash / 8 MB Octal-PSRAM**. Das ist das klassische CrowPanel,
nicht das CrowPanel Advance/P4. Keine universelle CYD-Firmware.

## Credits und getestetes Display

**ScopeBuddy stammt von Johannes Börnsen.** Idee, ursprüngliche Firmware,
Oberfläche und Oszilloskop-Lektionen stammen aus seinem
[Originalprojekt](https://github.com/johannesboernsen/ScopeBuddy)
([Projektwebsite](https://johannesboernsen.github.io/ScopeBuddy/)). Vielen Dank
für die Bereitstellung! Die ursprünglichen Urheberhinweise und die
[Lizenz](LICENSE) bleiben erhalten. Die Anpassung an das 7-Zoll-Display wird
von [timbrauer0711](https://github.com/timbrauer0711) gepflegt.

Anlass für den Port war, dass das ursprünglich verwendete **Elecrow CrowPanel
Advanced 5 Zoll mit ESP32-P4 (DHE04005D)** laut Benutzer für dieses Projekt
nicht mehr erhältlich war. Als Ersatz funktioniert hier folgendes Display:

**CrowPanel 7,0" HMI ESP32 Display 800×480, 7 Zoll RGB TFT LCD Touchscreen,
kompatibel mit Arduino/LVGL/PlatformIO/MicroPython** —
[vom Benutzer verwendetes AliExpress-Angebot](https://a.aliexpress.com/_EGZVv7o).
Die tatsächlich getestete Platine ist **DIS08070H V3.0 mit ESP32-S3,
4 MB Flash, 8 MB PSRAM und GT911-Touch**. Der Benutzer bestätigt, dass
ScopeBuddy startet, das Menü angezeigt wird und die Touch-Schaltflächen
reagieren. Die Bestätigung bezieht sich auf diese Platine; die noch offenen
Signal- und Lektionstests sind unten dokumentiert.

## Stand der Anpassung

Die bestehende Oberfläche und alle 15 Lektionen bleiben erhalten. Der neue
Board-Treiber initialisiert RGB, GT911 und die Hintergrundbeleuchtung.
Bei V3 wird der PCA9557 für den Touch-Reset erkannt; bei V2 entfällt dieser
Schritt. Der optionale Drehgeber ist zunächst deaktiviert.

**Aktueller Gerätetest:** RGB-Anzeige und PSRAM funktionieren. Am DIS08070H V3.0
wurde das Touchproblem durch erneutes Einsetzen des schmalen Touch-Flachbandkabels
behoben. Der Benutzer bestätigt das ScopeBuddy-Menü und reagierende Schaltflächen.
Die Signaltimings und alle 15 Lektionen sind noch am Gerät zu prüfen; eine
vollständige Hardwarefreigabe als Trainer steht weiterhin aus.

## Anschlüsse

| Anschluss | CrowPanel 7 Port |
| --- | --- |
| Oszilloskop CH1 | GPIO38, herausgeführter GPIO-Anschluss |
| Oszilloskop CH2 | GPIO43 / TXD0 am UART-Anschluss J10 |
| Tastkopfmasse | Board-GND |

Vor dem Anschließen die GPIO-Beschriftung bzw. den Schaltplan der eigenen
Platinenrevision prüfen. Die Anschlussreihenfolge der Steckverbinder nicht
aus dieser Tabelle ableiten. GPIO43 ist zugleich UART0-TX. Deshalb ist die
serielle Anwendungskonsole in diesem Profil abgeschaltet. Der CH340C empfängt
dort nur; sein TX-Ausgang liegt auf GPIO44, das nicht als Signalausgang benutzt
werden darf. Während Boot/Flash können an GPIO43 UART-Pulse erscheinen;
die definierten Messsignale gelten nach dem Start der Anwendung.
Die Ausgangssignale haben 3,3 V und sind für hochohmige Oszilloskopeingänge
bestimmt. **GPIO47 und GPIO48 sind am 7-Zoll-Board Displayleitungen** und
dürfen nicht wie beim P4-Original als Signalausgänge verwendet werden.
Alle Anschlusshinweise in Lektionen und Diagnose verwenden die konfigurierten Pins.

## Mit PlatformIO bauen

```sh
python -m pip install -r requirements-build.txt
pio run -e crowpanel7
pio run -e crowpanel7 -t upload --upload-port COM5
```

`COM5` durch den tatsächlichen Port ersetzen. Das Firmware-Image liegt unter
`.pio/build/crowpanel7/firmware.bin`. Zum erstmaligen Installieren gehören auch
Bootloader und Partitionstabelle dazu; `upload` setzt die richtigen Offsets.
USB-Flashing funktioniert weiterhin, die laufende Anwendung gibt wegen der
Zweitnutzung von TXD0 aber keine seriellen Logs aus. Die Diagnose steht am Display bereit.
Bei einem Initialisierungsfehler zeigt das Display eine Fehlermeldung, und
TXD0 wird vorübergehend für einen seriellen Fehlertext bei 115200 Baud verwendet.
Es laufen dann keine Messaufgaben. Native USB-Serial/JTAG ist im Profil
ebenfalls abgeschaltet, da GPIO19/20 für Touch-I2C benötigt werden.
Der Web-Installer des Originals ist ausschließlich für den ESP32-P4 bestimmt.

Das Profil verwendet die Espressif-Plattform 6.12.0 mit einem explizit auf
ESP-IDF 5.4.0 festgelegten Framework-Paket. Die neuere Plattform bringt einen
Bibliotheksmanager mit, der das aktuelle Espressif-Verzeichnis lesen kann.
Der Build nutzt eine eigene
`sdkconfig.crowpanel7` und `sdkconfig.crowpanel7.defaults`; die originale
P4-Konfiguration bleibt erhalten. Das 4-MB-Partitionslayout hat eine große
Factory-Partition und keine OTA-Slots.

## Mit ESP-IDF 5.4.x bauen

In einer aktivierten ESP-IDF-Umgebung:

```sh
idf.py -B build-crowpanel7 -DIDF_TARGET=esp32s3 -DSDKCONFIG=sdkconfig.crowpanel7 -DSDKCONFIG_DEFAULTS=sdkconfig.crowpanel7.defaults build
idf.py -B build-crowpanel7 -DIDF_TARGET=esp32s3 -DSDKCONFIG=sdkconfig.crowpanel7 -DSDKCONFIG_DEFAULTS=sdkconfig.crowpanel7.defaults -p COM5 flash
```

Andere Ausgabe-Pins und Touch-Spiegelung lassen sich in `menuconfig` unter
**ScopeBuddy board** einstellen. Der Treiber lehnt doppelte GPIO-Zuweisungen
und Konflikte mit Display, Touch, Speicher, USB und UART0-RX ab. UART0-TX
ist nur bei abgeschalteter Konsole zulässig. SD-Pins dürfen nur ohne
eingesteckte SD-Karte für einen optionalen Encoder umgewidmet werden.
Nur den Takt zu ändern genügt nicht, um andere RGB-Displays zu unterstützen:
Pinbelegung, Timings, Speicher und Touch-Treiber müssen ebenfalls passen.
Kleine SPI-CYDs mit ILI9341/ST7789 oder XPT2046 sind hier nicht implementiert.

## Prüfung am Gerät

1. Display, Touch in allen vier Ecken und Navigation prüfen.
2. Einstellungen → Diagnose → 1-Kanal-Test: GPIO38, 1 kHz, 50 % Tastgrad.
3. 2-Kanal-Test: GPIO38/GPIO43, 1 kHz, 50 %, CH2 um 100 µs verzögert.
4. Stoppen/Seite verlassen: beide Ausgänge LOW prüfen.
5. Alle 15 Lektionen durchlaufen; auch den Wechsel zwischen PWM, RMT und
   alternierenden Signalen prüfen.

Ein erfolgreicher Build ersetzt diese Hardwareprüfung nicht. Insbesondere
Touch-Orientierung, RGB-Stabilität und Signaltiming sind am echten Gerät zu messen.
Der aktuelle Stand steht im [Prüfprotokoll](docs/CROWPANEL7_VALIDATION.md).

## Quellen und Lizenz

Optionale Vorlagen für automatische Builds und Vorab-Releases liegen unter
`tools/github-workflows/`. Zum Aktivieren nach `.github/workflows/` kopieren;
GitHub benötigt dafür zusätzlich Schreibrechte für Workflows. Der normale
Quellcode-Upload und manuell veröffentlichte Firmware benötigen diese
zusätzliche Freigabe nicht.

- [Hersteller: Boarddaten, RGB-Pins und Revisionen](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480)
- [Hersteller: V3-Beispiel mit PCA9557-Touch-Reset](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/blob/master/example/V3.0/ESPHome/basic-hmi-70inch.yaml)
- [Hersteller: verwendete PCA9557-Reset-Semantik](https://github.com/Elecrow-RD/CrowPanel-7.0-HMI-ESP32-Display-800x480/blob/master/example/V3.0/Arduino/libraries/PCA9557/src/PCA9557.cpp)
- [ScopeBuddy](https://github.com/johannesboernsen/ScopeBuddy), Version 0.5.1

Es gelten weiterhin [LICENSE.md](LICENSE.md) und
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Diese Anpassung wird unter
dem unterscheidbaren Namen **ScopeBuddy 7 Port** geführt; sie ist kein offizielles
Release des ursprünglichen Projekts. Der entsprechende Quellcode gehört bei
einer Weitergabe dazu.
