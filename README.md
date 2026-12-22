# <img src="img/logo.svg" width="48" align="top" alt=""> esphome-truma

<p>
  <a href="https://github.com/havanti/esphome-truma/releases"><img src="https://img.shields.io/github/v/release/havanti/esphome-truma?style=for-the-badge&color=blue" height="36" alt="Release"></a>
  <a href="https://github.com/havanti/esphome-truma"><img src="https://img.shields.io/github/stars/havanti/esphome-truma?style=for-the-badge&color=yellow" height="36" alt="Stars"></a>
  <a href="https://esphome.io"><img src="https://img.shields.io/badge/ESPHome-%E2%89%A52026.12.2-blue?style=for-the-badge" height="36" alt="ESPHome ≥ 2026.12.2"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg?style=for-the-badge" height="36" alt="License: GPL v3"></a>
</p>

**Truma-Heizung, Aventa, Kühlbox und mehr vom Handy aus steuern**<br>
mit einem ESP32 im Wohnmobil, über Home Assistant oder MQTT.

> [!TIP]
> ### ☕ Unterstützung
> Wem die Weiterpflege dieses Forks hilft (neue Funktionen, Fehlerbehebungen, Doku und Support laufen in meiner Freizeit), der darf mir gern einen Kaffee ausgeben: **[paypal.me/rzaenger](https://paypal.me/rzaenger)**. Kein Muss, ein Stern ⭐ erfreut mich genauso.

🇩🇪 Deutsch | [🇬🇧 English](README.en.md)

> 🔴 **Hinweis**
>
> **Neu in 1.1.2:** Die LIN-Verarbeitung läuft ab jetzt auf dem Kern 1 beim UART-Interrupt, getrennt von WLAN und
> Bluetooth, die weiterhin auf dem Kern 0 laufen. LIN-Nachrichten werden schneller ausgewertet, besonders beim Start.
>
> **Neu in 1.1.1:** Anleitung [Fernzugriff per VPN](REMOTE_ACCESS.md). Home Assistant zu Hause erreicht den ESP im
> Fahrzeug, mit API und MQTT.

<p align="center">
  <img src="img/havanti.webp" width="1000" alt="Home Assistant über die native API oder ein MQTT-Broker (Node-RED, ioBroker, openHAB) am ESP32 bzw. ESP32-S3, der per LIN mit der CP Plus (Combi, Aventa) und per Bluetooth LE mit Kühlbox (C44, C69 DZ, C96 DZ) und Reifendrucksensoren spricht">
</p>

## Unterstützte Geräte

| Gerät | Weg | Was geht | Beispiel<br>ESP32 | Beispiel<br>ESP32-S3 |
|:---|:---:|:---|:---:|:---:|
| **Combi 4/6 Gas** | LIN | Raum, Boiler, Energiemix, Timer, Uhr | [API](ESP32_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_4-6_Gas_MQTT_example.yaml) | [API](ESP32-S3_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_4-6_Gas_MQTT_example.yaml) |
| **Combi 6 DE Diesel** | LIN | wie Gas, dazu Landstrom (Entkokung nur S3) | [API](ESP32_truma_6DE_Diesel_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_6DE_Diesel_MQTT_example.yaml) | [API](ESP32-S3_truma_6DE_Diesel_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_6DE_Diesel_MQTT_example.yaml) |
| **Aventa Gen 2** | LIN | alle Modi, Lüfter, Licht, AUTO der CP Plus | – | [API](ESP32-S3_truma_Aventa_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_Aventa_MQTT_example.yaml) |
| **Kühlbox C44** | BLE | Ein/Aus, Sollwert, Turbo, Kompressor | [API](ESP32_truma_cooler_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_cooler_MQTT_example.yaml) | – |
| **Kühlbox C69&nbsp;/&nbsp;C96&nbsp;DZ** | BLE | zwei Zonen, je Soll- und Ist-Temperatur | [API](ESP32_truma_cooler_C69_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_cooler_C69_MQTT_example.yaml) | – |
| **Reifendrucksensoren** | BLE | vier Reifen: Druck, Temperatur, Batterie | – | [Gas](ESP32-S3_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[Diesel](ESP32-S3_truma_6DE_Diesel_example.yaml) |

Die Kühlbox-Beispiele sind für einen eigenen ESP32 wie den M5Stack Atom Lite gedacht.

API für Home Assistant, MQTT für Node-RED, ioBroker, openHAB oder einen vorhandenen Broker.

## Schnellstart

1. **Hardware** → [Verdrahtung & Teileliste](hardware/README.md)
2. **Beispiel wählen** → passende YAML aus der [Tabelle oben](#unterstützte-geräte)
3. **`secrets.yaml` anlegen** → [Vorlage](#voraussetzungen-1)
4. **Flashen** → `esphome run <config>.yaml`

Minimalbeispiel für den schnellen Einstieg → [direkt hier](#minimalbeispiel)

Probleme bei der Inbetriebnahme? → [Fehlersuche (TROUBLESHOOTING.md)](TROUBLESHOOTING.md)

## Was dieser Fork ergänzt

Dieser Fork erweitert die ursprüngliche Komponente um mehrere Funktionen, die im täglichen Betrieb in einem Wohnmobil mit einer Truma Combi 6DE und einem ESP32-S3-Board entwickelt wurden. Die vollständige, funktionsfähige Konfiguration findet sich in [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml).

<details>
<summary><b>Diesel-Entkokung</b> · 45-Minuten-Zyklus, Knöpfe in Home Assistant, Restzeit</summary>

Wenn eine Truma Combi längere Zeit mit Diesel betrieben wird, können sich Rußablagerungen am bzw. im Brennervlies (Edelstahlsintermaterial) und am Glühstiftsieb ansammeln. Empfohlene Pflegemaßnahmen:

- Monatlichen Entkokungszyklus durchführen (durch diese Konfiguration automatisiert, siehe unten).
- Möglichst hochwertigen Dieselkraftstoff verwenden oder einen cetanzahlerhöhenden Kraftstoffzusatz in den Tank geben — eine höhere Cetanzahl führt zu saubererer Verbrennung und reduziert Ablagerungen.

Das integrierte `script_diesel_decoking` automatisiert diesen Vorgang:

1. Schaltet den Energiemix auf Diesel
2. Stellt die Raumheizung für 45 Minuten auf 30 °C / HIGH-Modus ein
3. Schaltet das Heizgerät anschließend ab
4. Nach dem Abschalten startet die Truma Combi automatisch einen Nachglühvorgang des Glühstifts, um eventuelle Rückstände am Glühstiftsieb zu verglühen — dies geschieht unabhängig von der Entkokungsfunktion und ist ein normaler Bestandteil des internen Truma-Abschaltvorgangs
5. (Türen und Fenster öffnen ;-) )

In Home Assistant werden zwei Schaltflächen bereitgestellt:

| Schaltfläche | Funktion |
|---|---|
| Start Diesel De-coking | Startet den 45-minütigen Entkokungszyklus |
| Abort Diesel De-coking | Bricht den Zyklus ab und schaltet das Heizgerät aus |

Ein Template-Sensor (Diesel De-coking Remaining Time, Einheit: min) zeigt die verbleibende Zeit an und ist im Home-Assistant-Dashboard sowie, falls eingeschaltet, in der Web-UI sichtbar.

</details>

<details>
<summary><b>Aventa Gen 2</b> · Modi, Lüfter, AUTO der CP Plus, Licht</summary>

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

Davon getrennt ist die Klimaautomatik der CP Plus (AUTO bei ACC = ON im Servicemenü). Sie meldet die CP Plus in einem eigenen Frame (0x37). Der Aventa-Frame bleibt dabei auf Aus, deshalb zeigen die Klima-Entität und die Selects weiter „Off“. Ob AUTO an der CP Plus läuft und mit welchem Soll, zeigen der Binärsensor `AIRCON_AUTO_ACTIVE` und der Sensor `AIRCON_AUTO_TARGET_TEMPERATURE`. Ausgewertet ist das anhand von Logs einer Aventa Compact Plus 2. Generation (Issue #28), nach dem Einschalten steht im Frame das Soll, nach dem Ausschalten 0, der Sensor zeigt dann „Unbekannt“. An dieser Aventa ist die Anzeige inzwischen bestätigt. Seit 1.0.46 lässt sich AUTO wieder aus HA setzen, über die Klima-Entität `AIRCON_AUTO` (Aus/Auto, Soll 18–25 °C) oder die Number `AIRCON_AUTO_TEMPERATURE` (unter 18 = AUTO aus). Das Format stammt aus Mitschnitten einer originalen iNet Box (Issue #32). Die Fassung aus 1.0.40 hatte ein falsches Format, der CP Plus hat sie abgelehnt. Das Setzen ist an derselben Aventa bestätigt (Issue #32). Im Aventa-Beispiel sind beide Entitäten auskommentiert.

Licht: Die Number `AIRCON_LIGHT` zeigt die Lichtstufe der Aventa (0 = aus, 1–5) und stellt sie ein, ausgewertet wird dafür Byte 6–7 des Aventa-Frames. Jeder Schreibbefehl an die Aventa schickt die zuletzt gemeldete Lichtstufe mit, bis 1.0.37 stand dort 0. Laut Rückmeldung aus Issue #28 funktioniert das Licht an einer Aventa der ersten Generation.

Beispielkonfiguration: [`ESP32-S3_truma_Aventa_example.yaml`](ESP32-S3_truma_Aventa_example.yaml), über MQTT: [`ESP32-S3_truma_Aventa_MQTT_example.yaml`](ESP32-S3_truma_Aventa_MQTT_example.yaml)

</details>

<details>
<summary><b>Kühlbox C-Serie</b> · Modelle, Einrichtung, Funktionen</summary>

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

#### Funktionen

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
- **Web-Portal (optional)** — lokale Oberfläche auf Port 80 (ESPHome Web Server v3), kein Home Assistant erforderlich; in den Beispielen ausgeschaltet, siehe [Webserver (optional)](#webserver-optional)
- **ESP-Neustart** — Schaltfläche zum Neustarten des ESP aus Home Assistant

#### Voraussetzungen

- **Mikrocontroller**: ESP32 mit BLE, z. B. M5Stack Atom Lite (wie in den Beispielen)
- **Framework**: ESP-IDF (zwingend für BLE Secure Connections / Bonding — Arduino nicht unterstützt)
- **ESPHome** ≥ 2026.12.2
- **MAC-Adresse** der Kühlbox — einmalig via nRF Connect oder Truma App (aus App danach entfernen: nur eine BT-Verbindung möglich)

> **Empfehlung:** Wer ausschließlich den Truma Cooler ohne Heizung oder Klimaanlage betreibt, kann einen **M5Stack Atom Lite** als dedizierten ESP32 nutzen. Das Gerät ist kompakt, günstig und unterstützt ESP-IDF — ideal als eigenständiger BLE-Knoten nur für die Kühlbox. Der M5Stack Atom eignet sich gleichzeitig hervorragend als [ESPHome Bluetooth Proxy](https://esphome.io/components/bluetooth_proxy/), sodass weitere BLE-Geräte über Home Assistant erreichbar werden — ohne zusätzliche Hardware. Der Proxy braucht die API, mit den MQTT-Beispielen entfällt er.

Vollständige Beispielkonfigurationen: [`ESP32_truma_cooler_example.yaml`](ESP32_truma_cooler_example.yaml) (C44) und [`ESP32_truma_cooler_C69_example.yaml`](ESP32_truma_cooler_C69_example.yaml) (C69), über MQTT: [`ESP32_truma_cooler_MQTT_example.yaml`](ESP32_truma_cooler_MQTT_example.yaml) und [`ESP32_truma_cooler_C69_MQTT_example.yaml`](ESP32_truma_cooler_C69_MQTT_example.yaml).

</details>

<details>
<summary><b>Reifendruck (TPMS)</b> · vier Sensoren über BLE</summary>

Der ESP32 ist zugleich Bluetooth-Low-Energy-Empfänger (BLE) für handelsübliche TPMS-Sensoren und macht ein separates Gateway überflüssig. Vier Sensoren werden gleichzeitig überwacht (FL, FR, RR, RL), jeder meldet:

- Reifendruck in bar
- Reifentemperatur in °C
- Sensorakku-Spannung in V

Die Integration nutzt `esp32_ble_tracker` mit passivem Scanning und wertet die herstellerspezifischen BLE-Advertisement-Nutzdaten direkt in einem C++-Lambda aus. Alle zwölf Sensor-Entitäten erscheinen automatisch in Home Assistant.

Um dies für eigene Sensoren anzupassen, sind die vier MAC-Adressen in den `on_ble_advertise`-Blöcken durch die eigenen TPMS-Sensor-Adressen zu ersetzen. Die Dekodierungslogik (Druckoffset, Skalierung) muss je nach Sensormarke gegebenenfalls angepasst werden.

> Hinweis: BLE-Scanning und der Truma-LIN-Bus laufen parallel auf demselben Chip. Auf einem ESP32-S3 mit OctalSPI-PSRAM kann der BLE-Stack in den PSRAM ausgelagert werden, was das Risiko von Speicherkonflikten erheblich reduziert. Die mitgelieferten PSRAM-`sdkconfig_options` in `ESP32-S3_truma_6DE_Diesel_example.yaml` sind bereits entsprechend konfiguriert.

> **Modulare TPMS-Variante:** [@kamahat](https://github.com/kamahat) hat die TPMS-Logik in eine eigenständige `tpms.yaml` + C++-Hilfsfunktion ausgelagert. Wer eine sauber getrennte Paketstruktur bevorzugt, findet diese Variante in seinem [Fork](https://github.com/kamahat/esphome-truma).

Beispielkonfiguration: [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml)

</details>

<details>
<summary><b>Status-LED (ESP32-S3)</b> · CP-Plus-Verbindung und gesendete Befehle auf der Onboard-LED</summary>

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

**Hinweis zum 90-Sekunden-Timeout:** Der `CP_PLUS_CONNECTED`-Sensor meldet `false` erst 90 Sekunden nach dem letzten empfangenen LIN-Paket. Wird die CP Plus physisch getrennt, bleibt die LED daher noch bis zu 90 Sekunden grün — so ist der Sensor ausgelegt, damit kurze Unterbrechungen nicht gleich als Trennung gelten.

Die Implementierung verwendet zwei ESPHome-Globals (`led_color`, `led_ticks`) und ein 100-ms-Intervall als LED-Treiber, sodass andere Intervalle (Alive-Anzeige) und Switch-Aktionen (TX-Kommandos) die LED durch einfaches Setzen dieser Variablen ansteuern können.

</details>

<details>
<summary><b>Feinabstimmung, Überwachung, Stabilität</b> · WLAN, Diagnose-Sensoren, Busverkehr mitschneiden</summary>

Die Beispielkonfiguration enthält eine Reihe im Alltag bewährter Einstellungen, die im Basisbeispiel nicht enthalten sind:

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

Optionale Web-UI — Ein lokaler Webserver auf Port 80 (ESPHome Web Server v3) mit `include_internal: true` zeigt alle Entitäten einschließlich interner Diagnosedaten direkt im Browser, ohne Home Assistant. In den Beispielen ist er ausgeschaltet, zu den Risiken siehe [Webserver (optional)](#webserver-optional).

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

</details>

<details>
<summary><b>Ohne Home Assistant im Fahrzeug</b> · MQTT-Broker im Fahrzeug, zu Hause oder im Internet</summary>

Im Fahrzeug braucht es weder Home Assistant noch ESPHome. ESPHome baut nur die Firmware, das geht
auf jedem Rechner. Der ESP32 braucht danach nur ein WLAN und einen Broker, den er erreicht. Die
Verbindung baut er selbst auf, im Fahrzeug muss dafür kein Port offen sein.

Fehlt die Verbindung, läuft die Heizung mit den zuletzt gesetzten Werten weiter, neue Befehle kommen
aber nicht an. Der ESP32 puffert keine Messwerte. Was während eines Funklochs anfällt, fehlt in der
Auswertung, am Broker bleibt nur der letzte Wert stehen.

| Broker | Hinweis |
|---|---|
| im Fahrzeug (z. B. Raspberry Pi) | alles bleibt lokal, auch ohne Internet |
| zu Hause, per VPN erreichbar (z. B. WireGuard am Router) | ohne offene Ports, OTA funktioniert mit. Tunnel direkt vom ESP: [Fernzugriff per VPN](REMOTE_ACCESS.md) |
| im Internet | nur mit TLS, sonst gehen Passwort und Werte im Klartext durchs Netz |

</details>

### Home Assistant API oder MQTT — Anbindung wählen

> **Neu:** Die Komponenten `truma_inetbox` und `truma_cooler` laufen wahlweise über die native ESPHome-API oder über MQTT. Am Code ändert sich dabei nichts, die Wahl steckt allein in der YAML. Am Prüfaufbau getestet (ESP32-S3, ESPHome 2026.11.3, Mosquitto), mit angeschlossener CP Plus noch nicht bestätigt.

Die Beispiele ohne `_MQTT_` im Dateinamen nutzen die API. Wer andere Systeme wie Node-RED, ioBroker oder openHAB anbinden will, statt Home Assistant oder zusätzlich, stellt auf MQTT um. Home Assistant legt über MQTT-Discovery dieselben Entitäten an wie über die API, im Test 56 von 56, mit denselben Grenzen und Schrittweiten. Befehle aus Home Assistant (Sollwerte, Lüfterstufe, Auswahlfelder) kommen über MQTT genauso an.

Stehen Home Assistant oder der MQTT-Broker zu Hause und der ESP im Fahrzeug, verbindet ein VPN-Tunnel die beiden. Die Anleitung steht in [Fernzugriff per VPN](REMOTE_ACCESS.md).

#### Was passt zu wem?

| | Native API | MQTT |
|---|---|---|
| Einrichtung in Home Assistant | Gerät wird gefunden, Schlüssel eingeben | Broker nötig (z. B. Mosquitto-Add-on), danach legt die Discovery alles an |
| Andere Systeme (Node-RED, ioBroker, openHAB, eigene Skripte) | nein | ja |
| Mehrere Empfänger | je Empfänger eine eigene Verbindung | ein Broker verteilt an alle |
| Verschlüsselung | eingebaut (`api`-Schlüssel) | im Beispiel keine (Port 1883), TLS möglich |
| Uhr der CP Plus stellen | Zeit kommt aus Home Assistant | SNTP nötig, im Fahrzeug ohne Internet den Router als Zeitserver eintragen |
| Bluetooth-Proxy | ja | nein, braucht die API |
| Fehlende Ist-Temperatur | Home Assistant zeigt „Unbekannt“ | letzter Wert bleibt stehen |
| Logs | ESPHome-Dashboard | USB oder Topic `<name>/debug` |
| Zugriff von unterwegs | über den Fernzugriff von Home Assistant | auch über eine Broker-Bridge ohne Home Assistant |
| Speicher (Beispiel S3 Gas) | RAM 40,5 %, Flash 67,6 % | RAM 41,9 %, Flash 73,4 % |

Wer nur Home Assistant nutzt, bleibt bei der API. MQTT lohnt sich, wenn mehrere Systeme mitlesen oder schalten sollen oder ohnehin ein Broker läuft. `api:` und `mqtt:` lassen sich auch gleichzeitig verwenden, `ota` nimmt dann wieder `encryption: {}` oder denselben Schlüssel wie `api`.

<details>
<summary><b>Umstellen auf MQTT</b></summary>

Zu jedem Beispiel gibt es eine fertige MQTT-Variante mit `_MQTT_` im Dateinamen, etwa [`ESP32-S3_truma_6DE_Diesel_MQTT_example.yaml`](ESP32-S3_truma_6DE_Diesel_MQTT_example.yaml). Wer eine eigene Konfiguration umstellt, ändert vier Stellen:

1. **`api:`** entfernen und durch **`mqtt:`** ersetzen.
2. **`ota:`** bekommt einen eigenen Schlüssel. `encryption: {}` übernimmt sonst den `api`-Schlüssel, ohne `api:` bricht die Validierung ab.
3. **`time:`** von `homeassistant` auf `sntp` umstellen, die Zeit aus Home Assistant gibt es nur über die API.
4. **`bluetooth_proxy:`** entfernen. Die TPMS-Sensoren laufen weiter, sie brauchen nur `esp32_ble_tracker`.

```yaml
mqtt:
  broker: !secret mqtt_broker
  username: !secret mqtt_username
  password: !secret mqtt_password
  discovery: true
  publish_nan_as_none: true   # Sollwert der ausgeschalteten Heizung
  reboot_timeout: 0s          # ohne Broker nicht alle 15 Minuten neu starten

ota:
  platform: esphome
  encryption:
    key: !secret ota_encryption_key

time:
  - platform: sntp
    id: sntp_time
    timezone: Europe/Berlin
    # servers:                # ohne Internet im Fahrzeug: Router als Zeitserver
    #   - 192.168.1.1
    on_time_sync:
      then:
        - truma_inetbox.clock.set:

truma_inetbox:
  time_id: sntp_time
```

In der `secrets.yaml` kommen dazu:

```yaml
mqtt_broker: "192.168.1.10"
mqtt_username: "MqttBenutzer"
mqtt_password: "MqttPasswort"
ota_encryption_key: "32-Byte-Base64-Schlüssel"
```

> **Hinweise:** Ohne `reboot_timeout: 0s` startet der ESP32 alle 15 Minuten neu, solange kein Broker erreichbar ist. Ohne Home Assistant (Node-RED, ioBroker) `discovery: false` setzen. Bei ausgeschalteter Heizung ist der Sollwert ohne `publish_nan_as_none: true` ein `nan`, mit dem Home Assistant nichts anfangen kann.

</details>

<details>
<summary><b>MQTT-Topics</b></summary>

Alle Topics beginnen mit dem Gerätenamen aus `esphome: name:`, in den Beispielen `truma` (Heizung,
Klimaanlage) bzw. `truma-cooler` (Kühlbox). Ein anderes Präfix setzt `topic_prefix:` unter `mqtt:`.
Im Topic steht der Name der Entität aus der YAML in Kleinbuchstaben, Leerzeichen werden zu `_`.

| Topic | Inhalt |
|---|---|
| `truma/status` | `online` oder `offline` |
| `truma/debug` | Log-Ausgabe |
| `truma/<typ>/<entität>/state` | aktueller Wert, bleibt am Broker gespeichert (retained) |
| `truma/<typ>/<entität>/command` | Befehl an den ESP32 (number, select, switch, button, datetime) |
| `truma/climate/<name>/<feld>/state` bzw. `/command` | Climate mit den Feldern `mode`, `target_temperature` und `current_temperature` (nur `state`), bei `Room` und der Klimaanlage zusätzlich `fan_mode` |
| `homeassistant/<typ>/truma/<entität>/config` | Discovery für Home Assistant, entfällt mit `discovery: false` |

`<typ>` ist der Entitätstyp, etwa `sensor`, `binary_sensor`, `number` oder `select`. Aus dem Diesel-Beispiel:

```text
truma/sensor/current_room_temperature/state
truma/number/target_room_temperature/command
truma/climate/room/mode/command
```

Alle Topics live mitlesen: `mosquitto_sub -h <broker> -u <benutzer> -P <passwort> -v -t 'truma/#'`

</details>

## Beispielkonfigurationen

Dieses Repository stellt vier gebrauchsfertige Beispielkonfigurationen für die Truma Combi-Heizgerätefamilie bereit, jede zusätzlich als MQTT-Variante.
Alle verwenden das ESP-IDF-Framework und beziehen die Komponente direkt aus diesem Repository.
Erfordert ESPHome >= 2026.12.2.

**Unterstützte Modelle:**

| Modell          | Leistung        | Brennstoff         | Elektro (230 V) |
| --------------- | --------------- | ------------------ | --------------- |
| Combi 4         | ~4 kW           | Gas (Propan/Butan) | ❌              |
| Combi 6         | ~6 kW           | Gas (Propan/Butan) | ❌              |
| Combi 4E        | ~4 kW (+Hybrid) | Gas                | ✅              |
| Combi 6E        | ~6 kW (+Hybrid) | Gas                | ✅              |
| Combi Diesel 4  | ~4 kW           | Diesel             | ❌              |
| Combi Diesel 6  | ~6 kW           | Diesel             | ❌              |
| Combi Diesel 4E | ~4 kW (+Hybrid) | Diesel             | ✅              |
| Combi Diesel 6E | ~6 kW (+Hybrid) | Diesel             | ✅              |

> **Hinweis zur Kompatibilität:** Entwickelt und getestet mit einer Truma Combi 6DE (Baujahr 2018, Eberspächer-Brenner). Ob andere Modelle und insbesondere neuere Diesel-Generationen mit einem von Truma selbst entwickelten Brenner (ohne Eberspächer) ebenfalls kompatibel sind, ist nicht sichergestellt. Rückmeldungen dazu sind sehr willkommen — bitte ein [Issue](https://github.com/havanti/esphome-truma/issues) öffnen.

> **CP Plus:** Am Prüfaufbau getestet mit einer CP Plus 4.04.01. Seit 1.0.42 läuft auch die ältere CP Plus C3, getestet von Marco an einer C3.00.00 mit Combi 6 Gas (Issue #29), dort auch die Lüfterauswahl Eco/High. An einer C3 setzt die Komponente die Uhrzeit nicht, die C3 nimmt das nicht an.

### Hardware-Aufbau

Für den vollständigen Hardware-Aufbau — Teileliste, Verdrahtungsplan, Schritt-für-Schritt-Anleitung und Fehlersuche:

➜ **[hardware/README.md](hardware/README.md)**

### Schritt 1: Energiemix-Variante wählen

Je nach Fahrzeugausstattung die passende Variante wählen. Die **E-Varianten** (4E / 6E / DE) unterstützen zusätzlich Elektrobetrieb — die entsprechenden Entitäten (`HEATER_ELECTRICITY`, `ELECTRIC_POWER_LEVEL`) sind in allen Heizungsbeispielen bereits enthalten.

| Variante | ESP32 | ESP32-S3 |
|---|---|---|
| **Gas** | [`ESP32_truma_4-6_Gas_example.yaml`](ESP32_truma_4-6_Gas_example.yaml) | [`ESP32-S3_truma_4-6_Gas_example.yaml`](ESP32-S3_truma_4-6_Gas_example.yaml) |
| **Diesel** | [`ESP32_truma_6DE_Diesel_example.yaml`](ESP32_truma_6DE_Diesel_example.yaml) | [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml) |

> **MQTT:** Jede Datei gibt es auch als MQTT-Variante (`…_MQTT_example.yaml`), siehe [Home Assistant API oder MQTT](#home-assistant-api-oder-mqtt--anbindung-wählen).

Die Variante bestimmt, welche ESPHome-Entitäten aktiviert werden:

| | Gas-Variante | Diesel-Variante |
|---|---|---|
| Binary Sensor (Brennstoff) | `HEATER_GAS` | `HEATER_DIESEL` |
| Energy-Mix-Select | `HEATER_ENERGY_MIX_GAS` | `HEATER_ENERGY_MIX_DIESEL` |
| Diesel-„Entkokung“ bzw. Rückstandsverbrennung (nur ESP32-S3) | nicht enthalten | enthalten |

> Hinweis: Nur **eine** Energy-Mix-Select-Entität pro Konfiguration verwenden — entweder Gas oder Diesel, nicht beide gleichzeitig.

### Schritt 2: Hardware-Variante wählen

| Merkmal | ESP32 | ESP32-S3 |
|---|---|---|
| Ziel-Chip | ESP32 (klassisch) | ESP32-S3 |
| Board | `esp32dev` | `esp32-s3-devkitc-1` |
| PSRAM | nicht verwendet | OctalSPI-PSRAM aktiviert (z. B. N8R8, 8 MB) |
| BLE-Stack | im internen RAM | in PSRAM ausgelagert |
| LIN UART TX-Pin | GPIO17 | GPIO18 (vermeidet PSRAM-Pin-Konflikt) |
| LIN UART RX-Pin | GPIO16 | GPIO8 (vermeidet PSRAM-Pin-Konflikt) |
| Mindest-Chip-Revision | optional (`CONFIG_ESP32_REV_MIN`, auskommentiert) | keine Einschränkung |
| Onboard RGB-LED | nicht vorhanden | WS2812, GPIO38, LIN-Bus-Statusanzeige |
| Diesel-„Entkokung“ bzw. Rückstandsverbrennung | nicht enthalten | enthalten (nur Diesel-Variante) |
| Log-Level | `DEBUG` | `DEBUG` |

ESP32-Variante verwenden, wenn ein Standard-ESP32 (WROOM-32, DevKit usw.) ohne PSRAM vorhanden ist.
Das Einkommentieren von `CONFIG_ESP32_REV_MIN: "3"` und `version: recommended` kann die Binärgröße bei älteren Toolchains reduzieren.

ESP32-S3-Variante verwenden, wenn ein ESP32-S3-Modul mit OctalSPI-PSRAM (z.B. N16R8) vorhanden ist.
Die PSRAM-Konfiguration (OCT-Modus, 80 MHz) ist für diese Modulvariante erforderlich.
Die UART-Pins wurden von GPIO16/17 wegverlegt, die auf S3-Boards für PSRAM reserviert sind.

### Voraussetzungen

Alle Konfigurationen verwenden `secrets.yaml` für WLAN-Zugangsdaten und den `api`-Schlüssel. Eine `secrets.yaml` im gleichen Verzeichnis erstellen mit:

```yaml
wifi_Mobile_ssid: "MobileSSID"
wifi_Mobile_password: "MobilePasswort"
wifi_Home_ssid: "HeimSSID"
wifi_Home_password: "HeimPasswort"
api_encryption_key: "32-Byte-Base64-Schlüssel"
```

Der `api`-Schlüssel muss ein 32-Byte-Base64-Schlüssel sein, zum Beispiel erzeugt mit
`openssl rand -base64 32`. Ein leerer Schlüssel wird seit ESPHome 2026.9.0 abgelehnt.

Die MQTT-Varianten brauchen statt `api_encryption_key` die Einträge `mqtt_broker`, `mqtt_username`,
`mqtt_password` und `ota_encryption_key`, siehe [Home Assistant API oder MQTT](#home-assistant-api-oder-mqtt--anbindung-wählen).

### OTA (Over-the-Air Update)

Alle Beispielkonfigurationen enthalten einen `ota`-Block, der Firmware-Updates direkt über WLAN ermöglicht — ohne den ESP32 physisch anschließen zu müssen:

```yaml
ota:
  platform: esphome
  encryption: {}
```

`encryption: {}` verschlüsselt die Übertragung mit dem `api`-Schlüssel, ein eigenes OTA-Passwort
ist nicht nötig. Den Schlüssel sicher aufbewahren: Wer ihn verliert, muss den ESP32 wieder per USB
flashen. Die MQTT-Varianten haben keinen `api`-Schlüssel, dort steht unter `encryption` ein eigener
`key: !secret ota_encryption_key`.

Läuft auf dem ESP32 noch eine Firmware, die mit OTA-Passwort gebaut wurde, bricht das Update mit
`the device did not offer encryption` ab. Dann einmal mit dem bisherigen `password` statt
`encryption: {}` installieren, der `api`-Schlüssel ist dabei schon gesetzt. Danach den
`encryption`-Block wieder einfügen. Ist der `api`-Schlüssel neu, fragt Home Assistant ihn beim
nächsten Verbinden ab.

Für OTA verbindet sich der Rechner direkt mit dem ESP32 (Port 3232). Das geht im selben Netz oder
über ein VPN ins Fahrzeug, dort mit fester IP (`esphome upload <datei>.yaml --device <IP>`). Hängt
der ESP32 nur am Mobilfunk ohne VPN, ist er von außen meist nicht erreichbar. Stürzt eine neue
Firmware beim Start ab, startet der ESP32 wieder die alte. Läuft sie, findet aber das Netz nicht
(falsches WLAN, falscher Broker), bleibt nur USB.

### Webserver (optional)

In den Beispielkonfigurationen ist der `web_server`-Block auskommentiert. Eingeschaltet stellt der
ESP32 auf Port 80 eine eigene Weboberfläche bereit, über die sich alle Entitäten ohne Home Assistant
anzeigen und schalten lassen. Mit `include_internal: true` erscheinen dort auch die internen
Entitäten.

Ohne `auth` ist diese Oberfläche nicht geschützt. Jeder im selben WLAN kann sie im Browser öffnen,
Heizung, Klima oder Kühlbox schalten, Solltemperaturen ändern, den ESP neu starten und die Logs
mitlesen. Im Wohnmobil ist das vor allem auf Campingplätzen oder in fremden WLANs ein Risiko. Der
`api`-Schlüssel hilft dabei nicht, er sichert nur die Verbindung zu Home Assistant, die
Weboberfläche läuft daneben unverschlüsselt über HTTP. Eine Firmware lässt sich über den Webserver
nicht aufspielen, solange unter `ota` kein Eintrag `platform: web_server` steht.

Wer den Webserver nutzen will, sollte ihn mindestens mit Benutzername und Passwort absichern, dafür
im Beispiel die `auth`-Zeilen mit einkommentieren und `web_username` und `web_password` in
`secrets.yaml` eintragen. `type: digest` schickt das Passwort nicht im Klartext, die Seiten selbst
bleiben aber unverschlüsselt. Den Webserver deshalb nur im eigenen Netz betreiben und Port 80 nicht
über den Router nach außen freigeben. Wer ohnehin Home Assistant nutzt, braucht ihn nicht.

### Minimalbeispiel

```yaml
esphome:
  name: "esphome-truma"

external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma.git
    components: [truma_inetbox, uart]
    refresh: always

esp32:
  board: esp32dev
  framework:
    type: esp-idf
    version: recommended

uart:
  - id: lin_uart_bus
    tx_pin: 17
    rx_pin: 16
    baud_rate: 9600
    stop_bits: 2

truma_inetbox:
  uart_id: lin_uart_bus
  lin_checksum: VERSION_2

binary_sensor:
  - platform: truma_inetbox
    name: "CP Plus alive"
    type: CP_PLUS_CONNECTED

sensor:
  - platform: truma_inetbox
    name: "Current Room Temperature"
    type: CURRENT_ROOM_TEMPERATURE
  - platform: truma_inetbox
    name: "Current Water Temperature"
    type: CURRENT_WATER_TEMPERATURE
```

> **Weitere serielle Geräte am selben ESP:** Die Komponente `uart` aus diesem Repo ersetzt die von ESPHome für alle
> seriellen Anschlüsse des ESP, nicht nur für den LIN-Bus. Sie ist auf die Heizung zugeschnitten und kann weniger als das
> Original. Wer neben der Heizung ein weiteres serielles Gerät am selben ESP betreibt, kann deshalb Probleme beim Bauen
> bekommen. `gps` lässt sich ab 1.0.53 bauen (Issue #43), `modbus` funktioniert nicht. Bei anderen Geräten kann das
> Bauen scheitern. Das gilt nur mit `components: [truma_inetbox, uart]`, ab 1.0.56 geht es auch ohne, siehe nächster
> Abschnitt.

### `uart` von ESPHome (optional, ab 1.0.56)

Bisher bringt dieses Repo eine eigene, angepasste `uart` mit. Sie muss bei Änderungen in ESPHome jedes Mal nachgezogen
werden und kann weniger als das Original (siehe Hinweis oben). Damit die Komponente mit ESPHome kompatibel bleibt,
läuft `truma_inetbox` ab 1.0.56 auch mit der unveränderten `uart` von ESPHome.

Zum Umstellen in `external_components` nur noch `truma_inetbox` laden. Der Block `uart:` bleibt, wie er ist:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma
    components: [truma_inetbox]   # ohne uart: es gilt die uart von ESPHome
    refresh: always

uart:
  - id: lin_uart_bus
    tx_pin: GPIO18   # ESP32-S3 (klassischer ESP32: 17)
    rx_pin: GPIO8    # ESP32-S3 (klassischer ESP32: 16)
    baud_rate: 9600
    data_bits: 8
    parity: NONE
    stop_bits: 2
```

Weitere serielle Geräte am selben ESP nutzen dann ebenfalls die normale `uart` von ESPHome. Getestet ist das mit
ESP32-S3 und CP Plus, am klassischen ESP32 noch nicht. Seit 1.1.0 nutzen die S3-Beispiele die `uart` von ESPHome,
die Beispiele für den klassischen ESP32 weiter die eigene. Wer weiter `components: [truma_inetbox, uart]` einträgt,
merkt keinen Unterschied. Gibt es mit der `uart` von ESPHome Probleme, `uart` wieder in die Liste aufnehmen, dann ist
alles wie vorher. Rückmeldungen bitte als Issue.

### Feste Version verwenden

Die Beispiele laden bei jedem Kompilieren den neuesten Stand aus `main`. Wer lieber bei einer bestimmten Version bleibt,
trägt sie unter `source` als `ref` ein:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma
      ref: v1.1.2
```

Alle Versionen stehen unter [Releases](https://github.com/havanti/esphome-truma/releases). Fehlerbehebungen kommen dann
erst an, wenn die Version in der YAML geändert wird. Nach einem ESPHome-Update kann eine neuere Version nötig sein.

## ESPHome-Komponenten

Dieses Projekt enthält die folgenden ESPHome-Komponenten:

- `truma_inetbox` hat folgende Einstellungen:
  - `uart_id` (erforderlich) die UART-Komponente des LIN-Busses.
  - `time_id` (optional) Zeitquelle für `truma_inetbox.clock.set`.
  - `lin_checksum` (optional, Standard `VERSION_2`) LIN-Prüfsummenverfahren.
  - `observer_mode` (optional) nur mitlesen, nichts senden.
  - `cs_pin` (optional) wenn der Pin des LIN-Treiber-Chips verbunden ist.
  - `fault_pin` (optional) wenn der Pin des LIN-Treiber-Chips verbunden ist.
  - `on_heater_message` (optional) [ESPHome-Trigger](https://esphome.io/automations/) wenn eine Nachricht von der CP Plus empfangen wird.

Erfordert ESPHome 2026.12.2 oder höher.

<details>
<summary><b>Binary Sensor</b></summary>

Binary Sensors sind schreibgeschützt.

```yaml
binary_sensor:
  - platform: truma_inetbox
    name: "CP Plus alive"
    type: CP_PLUS_CONNECTED
```

Folgende `type`-Werte sind verfügbar:

- `CP_PLUS_CONNECTED`
- `HEATER_ROOM`
- `HEATER_WATER`
- `HEATER_GAS`
- `HEATER_DIESEL`
- `HEATER_MIX_1`
- `HEATER_MIX_2`
- `HEATER_ELECTRICITY`
- `HEATER_HAS_ERROR` — Fehler oder Warnung der Heizung, auch W255 (seit 1.0.42)
- `HEATING_DEMAND` (experimentell, siehe Sensor)
- `HEATER_MAINS_POWER` — 230 V Landstrom an der Heizung (nur Combi D, siehe Sensor)
- `TIMER_ACTIVE`
- `TIMER_ROOM`
- `TIMER_WATER`
- `AIRCON_AUTO_ACTIVE` — AUTO an der CP Plus gewählt (Aventa)

</details>

<details>
<summary><b>Climate</b></summary>

Climate-Komponenten unterstützen Lesen und Schreiben.

```yaml
climate:
  - platform: truma_inetbox
    name: "Truma Room"
    type: ROOM
  - platform: truma_inetbox
    name: "Truma Water"
    type: WATER
```

Folgende `type`-Werte sind verfügbar:

- `ROOM`
- `WATER`
- `AIRCON` — Truma Aventa Gen 2
- `AIRCON_AUTO` — AUTO an der CP Plus, Aus/Auto und Soll (Aventa)

Über MQTT: Bei ausgeschalteter Heizung ist der Sollwert `nan`. Damit HA das versteht, unter `mqtt:` die Option
`publish_nan_as_none: true` setzen.

</details>

<details>
<summary><b>Number</b></summary>

Number-Komponenten unterstützen Lesen und Schreiben.

```yaml
number:
  - platform: truma_inetbox
    name: "Target Room Temperature"
    type: TARGET_ROOM_TEMPERATURE
```

Folgende `type`-Werte sind verfügbar:

- `TARGET_ROOM_TEMPERATURE`
- `TARGET_WATER_TEMPERATURE`
- `ELECTRIC_POWER_LEVEL`
- `AIRCON_MANUAL_TEMPERATURE`
- `AIRCON_LIGHT` — Lichtstufe Aventa, 0 = aus, 1–5
- `AIRCON_AUTO_TEMPERATURE` — AUTO-Soll an der CP Plus 18–25 °C, darunter AUTO aus (Aventa)

</details>

<details>
<summary><b>Select</b></summary>

Select-Komponenten unterstützen Lesen und Schreiben.

```yaml
select:
  - platform: truma_inetbox
    name: "Fan Mode"
    type: HEATER_FAN_MODE_COMBI
```

Folgende `type`-Werte sind verfügbar:

- `HEATER_FAN_MODE_COMBI`
- `HEATER_FAN_MODE_VARIO_HEAT`
- `HEATER_ENERGY_MIX_GAS`
- `HEATER_ENERGY_MIX_DIESEL`
- `AIRCON_MODE` — Betriebsmodus Aventa (Off / Ventilation / Cooling / Heating / Auto)
- `AIRCON_VENT_MODE` — Lüftergeschwindigkeit Aventa (Low / Mid / High / Night / Auto)

</details>

<details>
<summary><b>Sensor</b></summary>

Sensoren sind schreibgeschützt.

```yaml
sensor:
  - platform: truma_inetbox
    name: "Current Room Temperature"
    type: CURRENT_ROOM_TEMPERATURE
```

Folgende `type`-Werte sind verfügbar:

- `CURRENT_ROOM_TEMPERATURE`
- `CURRENT_WATER_TEMPERATURE`
- `TARGET_ROOM_TEMPERATURE`
- `TARGET_WATER_TEMPERATURE`
- `HEATING_MODE`
- `ELECTRIC_POWER_LEVEL`
- `ENERGY_MIX`
- `OPERATING_STATUS`
- `HEATER_ERROR_CODE`
- `PID22_BYTE0` (experimentell)
- `PID22_BYTE1` (experimentell)
- `VENT_MODE`
- `AIRCON_AUTO_TARGET_TEMPERATURE` — AUTO-Soll von der CP Plus, „Unbekannt“ bei AUTO aus (Aventa)

`OPERATING_STATUS` gibt den Betriebszustand weiter, den die Heizung selbst meldet: 0 heißt aus,
1 ist eine Warnung, 4 kommt beim Anlauf und beim Nachlauf. Die Werte darüber hängen vom Modell ab:
Bei einer Combi 4 steht 5, sobald Heizung oder Boiler eingeschaltet sind, in Mitschnitten einer
Combi D6E steht 7 bei eingestellter Heizung und 6 schon beim Einschalten ohne Heizung. An einer
Combi 6E (Issue #44) folgten die Werte dem Landstrom: ohne 230 V stand 0 bei ausgeschalteter und 5
bei eingeschalteter Raumheizung, mit 230 V 2 und 7, beim Einschalten kurz 4 beziehungsweise 6. Der
Boiler änderte dort nichts. Bei dieser Anlage lässt sich der Landstrom also an den Werten 2, 6 und
7 erkennen, für andere Modelle ist das nicht bestätigt. Ob der
Brenner gerade arbeitet, lässt sich daran nicht erkennen, die Komponente liefert dafür bisher kein
Signal. Die Binärsensoren `HEATER_ROOM` und `HEATER_WATER` taugen dafür ebenfalls nicht, denn sie
zeigen nur eine gesetzte Solltemperatur an und bleiben auch dann aktiv, wenn die Heizung ihre
Temperatur erreicht hat und pausiert.

In den Beispielkonfigurationen hat der Sensor die `id: operating_status`, damit er sich in Lambdas
auswerten lässt.

Experimentell und nur für die Combi 4: Die Sensoren `PID22_BYTE0` und `PID22_BYTE1` geben die
ersten beiden Bytes des LIN-Frames mit der PID 0x22 als Rohwert aus, der Binärsensor
`HEATING_DEMAND` wertet Bit 7 von Byte 1 aus. In Mitschnitten einer Combi D6E kommt dieser Frame
nicht vor, dort bleiben die Entitäten ohne Wert. Bei Tests an einer Combi 4 Gas (Issue #25) stand
Byte 1 auf 0xD0 (208), solange die Heizung heizen soll. Mit erreichter Temperatur
stand es auf 0x50 (80), bei ausgeschalteter Heizung auf 0x00. Das passt zum Blinken der Anzeige an der
CP Plus. Der Brenner zündet erst einige Sekunden nach dem Wechsel auf 0xD0 und geht mit dem
Wechsel auf 0x50 aus. Im reinen Boilerbetrieb (Eco, Hot, Boost) wird Bit 7 nicht gesetzt, auch wenn
der Brenner kurz für das Wasser läuft. `HEATING_DEMAND` zeigt also die Heizanforderung,
nicht die Flamme. Byte 0 ist nach inetbox.py die Versorgungsspannung in 0,1 V (144 = 14,4 V), bei
einem Vergleich im Fahrzeug stimmte das mit der Batteriespannung überein (13,8 zu 13,9 V), eine
zweite Messung mit einem SmartShunt ebenfalls. Die Werte werden nur gemeldet, wenn sich eines der
beiden Bytes ändert.

`VENT_MODE` zeigt die Lüfterstufe an, die obere Ziffer von Byte 5 im LIN-Frame mit der PID 0x20:
0 aus, 1 bis 10 Lüfterstufe im reinen Lüftungsbetrieb (Vent), 11 Heizlüfter Eco, 13 Heizlüfter
High. Das deckt sich mit inetbox.py und wurde an einer Combi 4 nachgeprüft (Issue #25), die Stufen
1 bis 10 auch an einer weiteren Combi (Issue #32). Der Sensor
ist eine reine Anzeige, die Lüftung lässt sich darüber nicht einstellen. Kommt der Frame auf dem
Bus nicht vor, bleibt der Sensor ohne Wert. In den Mitschnitten einer Combi D6 E fehlen die PIDs
0x20 bis 0x22 ganz. Eine weitere Auswertung dieser PIDs ist nicht geplant.

Nur für die Combi D: Der Binärsensor `HEATER_MAINS_POWER` zeigt, ob an der Heizung 230 V Landstrom
anliegen. Ausgewertet wird Bit 1 von Byte 1 im LIN-Frame 0x16, den die Combi D an die CP Plus
schickt. Am Bus einer Combi D6E folgte das Bit dem Einstecken und Abziehen des Landstroms. Der Wert
stimmt nur, solange Heizung oder Boiler laufen: Eine ausgeschaltete Combi wiederholt ihre letzte
Meldung, der Sensor zeigt dann den alten Stand. Ob die Combi das Bit auch im reinen Dieselbetrieb
setzt, ist nicht gemessen. Rückmeldungen mit einer Combi D gern als Issue.

</details>

<details>
<summary><b>Text Sensor</b></summary>

Zeigt die installierte Komponentenversion im ESPHome-Webinterface und Home Assistant an.

```yaml
text_sensor:
  - platform: truma_inetbox
    name: "ESPHome Truma Version"
```

Standardwerte: `entity_category: diagnostic`, `icon: mdi:tag`. Keine weiteren Parameter erforderlich.

</details>

<details>
<summary><b>Aktionen</b></summary>

Folgende [ESPHome-Aktionen](https://esphome.io/automations/actions/) sind verfügbar:

- `truma_inetbox.heater.set_target_room_temperature`
  - `temperature` - Temperatur zwischen 5 °C und 30 °C. Unter 5 °C wird das Heizgerät deaktiviert.
  - `heating_mode` - Optional: Heizmodus setzen: `"OFF"`, `ECO`, `HIGH`, `BOOST`, an einer Vario Heat `NIGHT`, `AUTO`.
- `truma_inetbox.heater.set_target_water_temperature`
  - `temperature` - Wassertemperatur als Zahl: `0`, `40`, `60`, `80`.
- `truma_inetbox.heater.set_target_water_temperature_enum`
  - `temperature` - Wassertemperatur als Text: `"OFF"`, `ECO`, `HIGH`, `BOOST`.
- `truma_inetbox.heater.set_electric_power_level`
  - `watt` - Stromstufe setzen: `0`, `900`, `1800`.
- `truma_inetbox.heater.set_energy_mix`
  - `energy_mix` - Energiemix setzen: `GAS` (bzw. `DIESEL`), `MIX`, `ELECTRICITY`.
  - `watt` - Optional: Stromstufe setzen: `0`, `900`, `1800`.
- `truma_inetbox.aircon.manual.set_target_temperature`
  - `temperature` - Temperatur zwischen 16 °C und 31 °C. Unter 16 °C wird die Klimaanlage deaktiviert.
- `truma_inetbox.timer.disable` - Timer-Konfiguration deaktivieren.
- `truma_inetbox.timer.activate` - Neue Timer-Konfiguration setzen.
  - `start` - Startzeit.
  - `stop` - Stoppzeit.
  - `room_temperature` - Temperatur zwischen 5 °C und 30 °C.
  - `heating_mode` - Optional: Heizmodus: `"OFF"`, `ECO`, `HIGH`, `BOOST`, an einer Vario Heat `NIGHT`, `AUTO`.
  - `water_temperature` - Optional: Wassertemperatur als Zahl: `0`, `40`, `60`, `80`.
  - `energy_mix` - Optional: Energiemix: `GAS` (bzw. `DIESEL`), `MIX`, `ELECTRICITY`.
  - `watt` - Optional: Stromstufe: `0`, `900`, `1800`.
- `truma_inetbox.clock.set` - CP Plus vom ESP aus aktualisieren. Es muss eine weitere [Zeitquelle](https://esphome.io/components/time/) konfiguriert sein, z.B. Home Assistant Time, SNTP, GPS oder DS1307 RTC.

**Truma-Uhr automatisch stellen (z. B. nach Stromausfall / herausgeflogener Sicherung):** Eine Zeitquelle als `time_id` im `truma_inetbox`-Block einhängen und `truma_inetbox.clock.set` per `on_time_sync` (direkt nach Boot/Reconnect) sowie optional stündlich aufrufen — so korrigiert sich die CP-Plus-Uhr von selbst, ohne manuelles Nachstellen:

```yaml
time:
  - platform: homeassistant
    id: homeassistant_time
    on_time_sync:
      then:
        - truma_inetbox.clock.set:

truma_inetbox:
  uart_id: lin_uart_bus
  time_id: homeassistant_time   # Zeitquelle für clock.set

interval:
  - interval: 1h
    then:
      - truma_inetbox.clock.set:
```

Statt Home Assistant Time funktioniert auch SNTP (so in den MQTT-Beispielen), GPS oder eine DS1307-RTC als Zeitquelle. Die Beispiel-Konfigurationen enthalten den Aufruf per `on_time_sync` bereits.

</details>

## Danksagungen

Ein herzliches Dankeschön gilt **[Fabian Schmidt](https://github.com/Fabian-Schmidt)**, dessen herausragende Arbeit am originalen [esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox)-Repository überhaupt erst alles möglich gemacht hat. Dieses Projekt ist ein Fork seiner Arbeit. Ohne sein Engagement und seine Fachkenntnis wäre nichts davon entstanden. Danke, Fabian!

Dieses Projekt baut außerdem auf der Vorarbeit des [WomoLIN-Projekts](https://github.com/muccc/WomoLIN) und [Daniel Fetts inetbox.py](https://github.com/danielfett/inetbox.py) sowie [mc0110s inetbox2mqtt](https://github.com/mc0110/inetbox2mqtt) auf — ihre Protokollforschung, Log-Dateien und Dokumentation waren von unschätzbarem Wert.

Danke auch an **[Marco (@magior)](https://github.com/magior)**, der die Unterstützung der CP Plus C3 beigesteuert und an seiner eigenen Anlage getestet hat (PR #30).

## Rückmeldungen & Tests

Rückmeldungen von allen, die diese Komponente ausprobieren, sind sehr willkommen.

Bitte mit dem eigenen Aufbau testen und mitteilen, wie es läuft — ob alles reibungslos funktioniert oder Probleme auftreten. Einfach ein [Issue](https://github.com/havanti/esphome-truma/issues) mit den Ergebnissen, Fehlerberichten oder Verbesserungsvorschlägen öffnen. Jeder Bericht hilft, dieses Projekt für alle besser zu machen.

Beiträge sind willkommen. Vor einem PR bitte zuerst ein [Issue öffnen](https://github.com/havanti/esphome-truma/issues), siehe [CONTRIBUTING.md](CONTRIBUTING.md).

---

## Lizenz

Dieses Projekt steht unter der GPL-3.0, siehe [LICENSE](LICENSE). Es ist ein Fork von [esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) von Fabian Schmidt (ebenfalls GPL-3.0) und wird seit März 2026 von havanti verändert. Die Änderungen stehen im [CHANGELOG](CHANGELOG.md).

Die Komponente `uart` ist eine angepasste Kopie der gleichnamigen ESPHome-Komponente. Ihre C++-Dateien stehen unter der GPL-3.0, ihre Python-Dateien unter der MIT-Lizenz von ESPHome, siehe [NOTICE](components/uart/NOTICE).

## Markenhinweis

TRUMA ist eine eingetragene Marke der Truma Gerätetechnik GmbH & Co. KG mit Sitz in Putzbrunn. Dieses Projekt ist eine unabhängige, von der Community getriebene Open-Source-Initiative und steht in keiner Verbindung zur Truma Gerätetechnik GmbH & Co. KG, wird von ihr weder empfohlen noch unterstützt. Die Verwendung des Namens „Truma“ in diesem Repository dient ausschließlich der technischen Identifikation und Kompatibilitätsbeschreibung.

„WireGuard“ und das „WireGuard“-Logo sind eingetragene Marken von Jason A. Donenfeld. Dieses Projekt steht in keiner Verbindung zum WireGuard-Projekt. Der Name bezeichnet nur den ESPHome-Baustein `wireguard` in der Anleitung [Fernzugriff per VPN](REMOTE_ACCESS.md), mehr unter [wireguard.com](https://www.wireguard.com/).

## Haftungsausschluss

Die Nutzung dieses Projekts erfolgt vollständig freiwillig und auf eigene Gefahr.

Diese Software wird „wie besehen“ ohne jegliche ausdrückliche oder stillschweigende Gewährleistung bereitgestellt. Die Autor(en) übernehmen keinerlei Haftung für Schäden an Personen, Eigentum, Fahrzeugen, Heizgeräten oder sonstigen Vermögenswerten, die durch die Nutzung, missbräuchliche Verwendung oder Nichtnutzbarkeit dieser Software oder der hierin enthaltenen Konfigurationen entstehen. Dies schließt unter anderem Schäden ein, die auf fehlerhafte Konfiguration, unerwartetes Geräteverhalten, Software-Fehler oder Hardware-Ausfälle zurückzuführen sind.

Vor der Nutzung einer Automatisierung, die ein Gas- oder Dieselheizgerät steuert, ist sicherzustellen, dass das betreffende Gerät vollständig verstanden wird und alle geltenden Sicherheitsvorschriften eingehalten werden. Neue Konfigurationen immer unter Aufsicht testen.
