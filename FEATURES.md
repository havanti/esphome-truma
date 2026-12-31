# Funktionen

🇩🇪 Deutsch | [🇬🇧 English](FEATURES.en.md)

Dieser Fork erweitert die ursprüngliche Komponente um mehrere Funktionen, die im täglichen Betrieb in einem Wohnmobil mit einer Truma Combi 6DE und einem ESP32-S3-Board entwickelt wurden. Die vollständige, funktionsfähige Konfiguration findet sich in [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml).

## Diesel-Entkokung

Wenn eine Truma Combi längere Zeit mit Diesel betrieben wird, können sich Rußablagerungen am bzw. im Brennervlies (Edelstahlsintermaterial) und am Glühstiftsieb ansammeln. Empfohlene Pflegemaßnahmen:

- Monatlichen Entkokungszyklus durchführen (durch diese Konfiguration automatisiert, siehe unten).
- Möglichst hochwertigen Dieselkraftstoff verwenden oder einen cetanzahlerhöhenden Kraftstoffzusatz in den Tank geben — eine höhere Cetanzahl führt zu saubererer Verbrennung und reduziert Ablagerungen.

Das integrierte `script_diesel_decoking` automatisiert diesen Vorgang:

1. Schaltet den Energiemix auf Diesel
2. Stellt die Raumheizung für 45 Minuten auf 30 °C / HIGH-Modus ein
3. Schaltet das Heizgerät anschließend ab und wiederholt das, bis die CP Plus es bestätigt, auch nach einem Neustart des ESP32 während der 45 Minuten
4. Nach dem Abschalten startet die Truma Combi automatisch einen Nachglühvorgang des Glühstifts, um eventuelle Rückstände am Glühstiftsieb zu verglühen — dies geschieht unabhängig von der Entkokungsfunktion und ist ein normaler Bestandteil des internen Truma-Abschaltvorgangs
5. (Türen und Fenster öffnen ;-) )

In Home Assistant werden zwei Schaltflächen bereitgestellt:

| Schaltfläche | Funktion |
|---|---|
| Start Diesel De-coking | Startet den 45-minütigen Entkokungszyklus |
| Abort Diesel De-coking | Bricht den Zyklus ab und schaltet das Heizgerät aus |

Ein Template-Sensor (Diesel De-coking Remaining Time, Einheit: min) zeigt die verbleibende Zeit an und ist im Home-Assistant-Dashboard sowie, falls eingeschaltet, in der Web-UI sichtbar.

## Aventa Gen 2

<img src="img/Aventa.png" width="500" alt="Truma Aventa Gen 2 Klimaanlage">

Der ESP32 steuert die Truma Aventa Gen 2 Klimaanlage über denselben LIN-Bus wie die Heizung — kein zweites Gerät nötig. In Home Assistant erscheint eine vollständige Climate-Entität mit allen Betriebsmodi. Laut Rückmeldungen funktioniert das auch mit der Aventa der ersten Generation (Issue #26, #28).

Unterstützte Modi:

| HA-Modus | Aventa-Funktion |
|---|---|
| Off | Klimaanlage aus |
| Cool | Kühlen |
| Heat | Heizen |
| Heat/Cool | AUTO der Aventa (Heizen + Kühlen), in der Truma App „AUTO“ |
| Fan only | Nur Lüfter |

Lüftergeschwindigkeiten: Auto / Low / Medium / High, Night nur über den Select `AIRCON_VENT_MODE`

Temperaturbereich: 16–31 °C, Schrittweite 1 °C

Davon getrennt ist die Klimaautomatik der CP Plus (AUTO bei ACC = ON im Servicemenü). Sie meldet die CP Plus in einem eigenen Frame (0x37). Der Aventa-Frame bleibt dabei auf Aus, deshalb zeigen die Klima-Entität und die Selects weiter „Off“. Ob AUTO an der CP Plus läuft und mit welchem Soll, zeigen der Binärsensor `AIRCON_AUTO_ACTIVE` und der Sensor `AIRCON_AUTO_TARGET_TEMPERATURE`. Ausgewertet ist das anhand von Logs einer Aventa Compact Plus 2. Generation (Issue #28), nach dem Einschalten steht im Frame das Soll, nach dem Ausschalten 0, der Sensor zeigt dann „Unbekannt“. An dieser Aventa ist die Anzeige inzwischen bestätigt. Seit 1.0.46 lässt sich AUTO wieder aus HA setzen, über die Klima-Entität `AIRCON_AUTO` (Aus/Auto, Soll 18–25 °C) oder die Number `AIRCON_AUTO_TEMPERATURE` (unter 18 = AUTO aus). Das Format stammt aus Mitschnitten einer originalen iNet Box (Issue #32). Die Fassung aus 1.0.40 hatte ein falsches Format, die CP Plus hat sie abgelehnt. Das Setzen ist an derselben Aventa bestätigt (Issue #32). Im Aventa-Beispiel sind beide Entitäten auskommentiert.

Licht: Die Number `AIRCON_LIGHT` zeigt die Lichtstufe der Aventa (0 = aus, 1–5) und stellt sie ein, ausgewertet wird dafür Byte 6–7 des Aventa-Frames. Jeder Schreibbefehl an die Aventa schickt die zuletzt gemeldete Lichtstufe mit, bis 1.0.37 stand dort 0. Laut Rückmeldung aus Issue #28 funktioniert das Licht an einer Aventa der ersten Generation.

Beispielkonfiguration: [`ESP32-S3_truma_Aventa_example.yaml`](ESP32-S3_truma_Aventa_example.yaml), über MQTT: [`ESP32-S3_truma_Aventa_MQTT_example.yaml`](ESP32-S3_truma_Aventa_MQTT_example.yaml)

## Kühlbox C-Serie

Der Truma Cooler C(XX) wird über BLE direkt gesteuert — kein separates Gateway nötig. Die Komponente `truma_cooler` liegt parallel zu den anderen Komponenten in `components/` dieses Repos:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma
      ref: main
    components: [truma_cooler]
    refresh: always
```

Das Modell wird in der YAML gewählt:

```yaml
truma_cooler:
  model: c44   # Standard: einzonige C44
  # model: c69 # zweizonige C69
```

**Truma Cooler Modelle:**

| Modell | Nutzvolumen        | Zonen | `model:` | Status          |
| ------ | ------------------ | ----- | -------- | --------------- |
| C30    | 30 l               | 1     | –        | ungetestet      |
| C36    | 35 l               | 1     | –        | ungetestet      |
| C44    | 43 l               | 1     | `c44`    | ✅ getestet      |
| C60    | 59 l               | 1     | –        | ungetestet      |
| C73    | 72 l               | 1     | –        | ungetestet      |
| C105   | 104 l              | 1     | –        | ungetestet      |
| C69 DZ | 69 l (24 l + 45 l) | 2     | `c69`    | ✅ getestet      |
| C96 DZ | 95 l (40 l + 55 l) | 2     | `c69`    | ✅ getestet      |

> **Modelle:** Die **C44** (einzonig) ist vollständig unterstützt. Die zweizonige **C69** ist seit v1.0.21 dabei (`model: c69`) — beide Zonen mit eigener Solltemperatur und Ist-Temperatur, auf echter Hardware verifiziert (inkl. Kompressor-Status). Die zweizonige **C96 DZ** ist getestet und läuft ebenfalls mit `model: c69` ([#48](https://github.com/havanti/esphome-truma/issues/48)). Bei der C69 ist die **Power global** (es gibt kein Ein/Aus je Zone): ein einzelner **Master-Schalter `power`** schaltet die ganze Box ein/aus, die Zonen-Climates sind **nur Kühlen** und setzen je Zone nur die Solltemperatur. **Turbo ist bei der C69 nicht implementiert.** An der C44 ist Turbo seit v1.0.34 an echter Hardware geprüft. Bei den übrigen Einzonen-Modellen ist `model: c44` einen Versuch wert, bestätigt ist das aber nicht. Weitere Modelle: siehe [**SNIFFING.md**](SNIFFING.md) und das eigene Modell bitte per [Issue](https://github.com/havanti/esphome-truma/issues/new/choose) melden.

### Funktionen

- **Klimasteuerung** — Ein/Aus und Solltemperatur (−22 °C bis +10 °C) direkt aus Home Assistant oder dem optionalen Web-Portal
- **Turbo-Schalter** — Turbo-Modus ein/ausschalten (Gerät muss eingeschaltet sein); wird beim Einschalten automatisch zurückgesetzt
- **Innentemperatur** — gemessene Temperatur im Inneren der Kühlbox (mit Glättungsfilter)
- **Umgebungstemperatur (nur C44)** — Wert aus Byte 11 der Statusmeldung, Bedeutung ungeklärt: An
  einer ausgeschalteten C44 mit offenem Deckel bei 19 °C Raumtemperatur lag er bei etwa 4 °C. Nicht
  als Außentemperatur verwenden.
- **Kompressor-Status** — Anzeige ob der Kompressor gerade läuft
- **Gerätestatus** — Anzeige ob die Kühlbox eingeschaltet ist
- **BLE-Verbindungsstatus** — Anzeige der aktuellen BLE-Verbindung zum ESP
- **OTA-Update** — kabellose Firmware-Updates direkt über WLAN
- **Web-Portal (optional)** — lokale Oberfläche auf Port 80 (ESPHome Web Server v3), kein Home Assistant erforderlich; in den Beispielen ausgeschaltet, siehe [Webserver (optional)](CONFIGURATION.md#webserver-optional)
- **ESP-Neustart** — Schaltfläche zum Neustarten des ESP aus Home Assistant

### Voraussetzungen

- **Mikrocontroller**: ESP32 mit BLE, z. B. M5Stack Atom Lite (wie in den Beispielen)
- **Framework**: ESP-IDF (zwingend für BLE Secure Connections / Bonding — Arduino nicht unterstützt)
- **ESPHome**: Mindestversion siehe [README](README.md#kompatibilität)
- **MAC-Adresse** der Kühlbox — einmalig via nRF Connect oder Truma App (aus App danach entfernen: nur eine BT-Verbindung möglich)

> **Empfehlung:** Wer ausschließlich den Truma Cooler ohne Heizung oder Klimaanlage betreibt, kann einen **M5Stack Atom Lite** als dedizierten ESP32 nutzen. Das Gerät ist kompakt, günstig und unterstützt ESP-IDF — ideal als eigenständiger BLE-Knoten nur für die Kühlbox. Der M5Stack Atom eignet sich gleichzeitig hervorragend als [ESPHome Bluetooth Proxy](https://esphome.io/components/bluetooth_proxy/), sodass weitere BLE-Geräte über Home Assistant erreichbar werden — ohne zusätzliche Hardware. Der Proxy braucht die API, mit den MQTT-Beispielen entfällt er.

Vollständige Beispielkonfigurationen: [`ESP32_truma_cooler_example.yaml`](ESP32_truma_cooler_example.yaml) (C44) und [`ESP32_truma_cooler_C69_example.yaml`](ESP32_truma_cooler_C69_example.yaml) (C69), über MQTT: [`ESP32_truma_cooler_MQTT_example.yaml`](ESP32_truma_cooler_MQTT_example.yaml) und [`ESP32_truma_cooler_C69_MQTT_example.yaml`](ESP32_truma_cooler_C69_MQTT_example.yaml).

## Reifendruck (TPMS)

Der ESP32 ist zugleich Bluetooth-Low-Energy-Empfänger (BLE) für handelsübliche TPMS-Sensoren und macht ein separates Gateway überflüssig. Vier Sensoren werden gleichzeitig überwacht (FL, FR, RR, RL), jeder meldet:

- Reifendruck in bar
- Reifentemperatur in °C
- Sensorakku-Spannung in V

Die Integration nutzt `esp32_ble_tracker` mit passivem Scanning und wertet die herstellerspezifischen BLE-Advertisement-Nutzdaten direkt in einem C++-Lambda aus. Alle zwölf Sensor-Entitäten erscheinen automatisch in Home Assistant.

Um dies für eigene Sensoren anzupassen, sind die vier MAC-Adressen in den `on_ble_advertise`-Blöcken durch die eigenen TPMS-Sensor-Adressen zu ersetzen. Die Dekodierungslogik (Druckoffset, Skalierung) muss je nach Sensormarke gegebenenfalls angepasst werden.

> Hinweis: BLE-Scanning und der Truma-LIN-Bus laufen parallel auf demselben Chip. Auf einem ESP32-S3 mit OctalSPI-PSRAM kann der BLE-Stack in den PSRAM ausgelagert werden, was das Risiko von Speicherkonflikten erheblich reduziert. Die mitgelieferten PSRAM-`sdkconfig_options` in `ESP32-S3_truma_6DE_Diesel_example.yaml` sind bereits entsprechend konfiguriert.

> **Modulare TPMS-Variante:** [@kamahat](https://github.com/kamahat) hat die TPMS-Logik in eine eigenständige `tpms.yaml` + C++-Hilfsfunktion ausgelagert. Wer eine sauber getrennte Paketstruktur bevorzugt, findet diese Variante in seinem [Fork](https://github.com/kamahat/esphome-truma).

Beispielkonfiguration: [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml)

## Status-LED (ESP32-S3)

Das [Waveshare ESP32-S3-DEV-KIT-N8R8](https://www.waveshare.com/wiki/ESP32-S3-DEV-KIT-N8R8) und viele weitere ESP32-S3-Entwicklerboards verfügen über eine integrierte WS2812-RGB-LED (GPIO38), die ohne zusätzliche Hardware als visuelle Statusanzeige für den LIN-Bus genutzt werden kann.

Die Beispielkonfiguration nutzt diese LED mit zwei Signalen:

| Signal | Bedeutung |
|---|---|
| Grün blinkt (alle 2 s, 500 ms) | CP Plus verbunden — LIN-Bus aktiv |
| Blau blitzt (300 ms) | TX-Kommando an Heizung gesendet |
| Aus | CP Plus nicht verbunden |

**Vorteile gegenüber einer reinen Home-Assistant-Anzeige:**

- Sofortige visuelle Rückmeldung direkt am Gerät, ohne App oder Dashboard
- Erkennbar ob der ESP überhaupt kommuniziert, bevor WLAN oder HA verfügbar ist
- Hilfreich bei der Erstinbetriebnahme und Fehlersuche vor Ort

**Hinweis zum 90-Sekunden-Timeout:** Der `CP_PLUS_CONNECTED`-Sensor geht an, sobald die CP Plus die Box nach dem Start des ESP zum ersten Mal angesprochen hat. Er meldet `false` erst 90 Sekunden nach dem letzten gültigen LIN-Paket, egal für welches Gerät es war. Er zeigt also, dass die CP Plus am Bus aktiv ist. Ob die Box dort noch angemeldet ist, zeigt er nicht. Wird die CP Plus physisch getrennt, bleibt die LED daher noch bis zu 90 Sekunden grün — so ist der Sensor ausgelegt, damit kurze Unterbrechungen nicht gleich als Trennung gelten.

Die Implementierung verwendet zwei ESPHome-Globals (`led_color`, `led_ticks`) und ein 100-ms-Intervall als LED-Treiber, sodass andere Intervalle (Alive-Anzeige) und Switch-Aktionen (TX-Kommandos) die LED durch einfaches Setzen dieser Variablen ansteuern können.

## Feinabstimmung, Überwachung, Stabilität

Die Beispielkonfiguration enthält eine Reihe im Alltag bewährter Einstellungen, die im [Minimalbeispiel](CONFIGURATION.md#minimalbeispiel) nicht enthalten sind:

WLAN-Ausfallsicherheit — Ein 5-Minuten-Intervall prüft auf unterbrochene Verbindung und führt einen Soft-Reconnect durch (`wifi.disable` → Verzögerung → `wifi.enable`), ohne den ESP neu zu starten. `reboot_timeout` ist auf `0s` gesetzt, um unerwartete Neustarts während Heizzyklen zu verhindern.

WLAN-HF-Optimierung — Die Sendeleistung ist auf `17 dB` festgelegt und der Energiesparmodus auf `light` (ESP32-S3) bzw. `none` (ESP32, Kühlbox) gesetzt, für eine zuverlässige Verbindung in einem Metallfahrzeugkörper.

Systemdiagnose — Folgende Sensoren sind in Home Assistant immer verfügbar:

| Sensor | Beschreibung |
|---|---|
| ESP32 Internal Temperature | Interne Chip-Temperatur |
| WiFi Signal dB | Roh-RSSI in dBm (alle 60 s aktualisiert) |
| WiFi Signal | RSSI auf 0–100 % abgebildet für Dashboards |
| Uptime | Zeit seit dem letzten Neustart |

Home-Assistant-Zeitsynchronisation — Die ESP-Uhr wird über die Home-Assistant-Zeitplattform synchron gehalten, was für das korrekte Funktionieren der Timer-Aktionen erforderlich ist. Die MQTT-Beispiele nutzen stattdessen SNTP.

Optionale Web-UI — Ein lokaler Webserver auf Port 80 (ESPHome Web Server v3) mit `include_internal: true` zeigt alle Entitäten einschließlich interner Diagnosedaten direkt im Browser, ohne Home Assistant. In den Beispielen ist er ausgeschaltet, zu den Risiken siehe [Webserver (optional)](CONFIGURATION.md#webserver-optional).

Template-Schalter — Fertige Ein/Aus-Schalter für die Raumheizung, den Wasserboiler und den integrierten Timer sind enthalten, was die Automatisierung und Dashboard-Integration vereinfacht.

Timer im Dashboard — In den Heizungs-Beispielen lassen sich Start, Stopp, Raumtemperatur, Heizmodus und Warmwasser des Timers einstellen. Ist der Timer aktiv, gehen Änderungen sofort an die CP Plus. Die Werte kommen aus Home Assistant, an der CP Plus geänderte Timer-Werte werden nicht zurückgelesen.

Neustart-Schaltfläche — Eine Ein-Klick-ESP-Neustart-Schaltfläche ist in Home Assistant für die Fernwartung verfügbar.

Busverkehr mitschneiden — esphome-truma liest den gesamten LIN-Bus mit, nicht nur die eigenen Frames. Wer sehen will, was die CP Plus sendet, etwa beim Umschalten der Umluft, hebt das Log-Level an:

```yaml
logger:
  level: VERBOSE          # jeder empfangene Frame als "PID xx  <bytes>"
  # level: VERY_VERBOSE   # zusätzlich die Transportframes 0x3C/0x3D zur Heizung

truma_inetbox:
  observer_mode: true     # nur mithören, nichts auf den Bus senden
```

`observer_mode: true` passt, wenn schon eine echte iNet Box am Bus hängt und der ESP nicht dazwischenfunken soll. Die Lüfterstufe steht in `PID 07`, Byte 0: `01` ist Eco, `02` ist High (an einer Combi D6E mitgeschnitten; mehr als Eco/High gibt die CP Plus dort nicht aus). VERBOSE ist sehr gesprächig, also nur zum Messen einschalten.
