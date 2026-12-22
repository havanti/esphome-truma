# Konfiguration

🇩🇪 Deutsch | [🇬🇧 English](CONFIGURATION.en.md)

Dieses Repository stellt vier gebrauchsfertige [Beispielkonfigurationen](README.md#unterstützte-geräte) für die Truma Combi-Heizgerätefamilie bereit, jede zusätzlich als MQTT-Variante.
Alle verwenden das ESP-IDF-Framework und beziehen die Komponente direkt aus diesem Repository.

## Unterstützte Modelle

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

Entwickelt und getestet mit einer Combi 6DE von 2018, ob andere Modelle laufen, ist nicht sichergestellt.
Einzelheiten und die Mindestversion von ESPHome stehen unter [Kompatibilität](README.md#kompatibilität).

## Energiemix-Variante wählen

Je nach Fahrzeugausstattung die passende Variante wählen. Die **E-Varianten** (4E / 6E / DE) unterstützen zusätzlich Elektrobetrieb — die entsprechenden Entitäten (`HEATER_ELECTRICITY`, `ELECTRIC_POWER_LEVEL`) sind in allen Heizungsbeispielen bereits enthalten.

Die passende Datei steht in der [Gerätetabelle](README.md#unterstützte-geräte). Für alle Gas-Modelle gilt die Zeile
„Combi 4/6 Gas“, für alle Diesel-Modelle „Combi 6 DE Diesel“.

Die Variante bestimmt, welche ESPHome-Entitäten aktiviert werden:

| | Gas-Variante | Diesel-Variante |
|---|---|---|
| Binary Sensor (Brennstoff) | `HEATER_GAS` | `HEATER_DIESEL` |
| Energy-Mix-Select | `HEATER_ENERGY_MIX_GAS` | `HEATER_ENERGY_MIX_DIESEL` |
| Diesel-„Entkokung“ bzw. Rückstandsverbrennung (nur ESP32-S3) | nicht enthalten | enthalten |

> Hinweis: Nur **eine** Energy-Mix-Select-Entität pro Konfiguration verwenden — entweder Gas oder Diesel, nicht beide gleichzeitig.

## Hardware-Variante wählen

**Für Heizung und Klima wird der ESP32-S3 mit Octal-PSRAM (N8R8 oder N16R8) dringend empfohlen:**

- Entwickelt und getestet wird auf dem S3.
- Bei Gas und Diesel holt sich der BLE-Stack seinen Speicher zuerst aus dem PSRAM. Das lässt mehr internen Speicher frei, wenn LIN und Bluetooth gleichzeitig laufen.
- Aventa, Entkokung und Reifendruck gibt es nur als S3-Beispiel.
- Die `uart` von ESPHome ist mit der CP Plus bisher nur am S3 getestet.

Ein vorhandener klassischer ESP32 lässt sich für die Combi weiter nutzen. Für die Kühlbox allein reicht er aus.

| Merkmal | ESP32 | ESP32-S3 |
|---|---|---|
| Ziel-Chip | ESP32 (klassisch) | ESP32-S3 |
| Board | `esp32dev` | `esp32-s3-devkitc-1` |
| PSRAM | nicht verwendet | OctalSPI-PSRAM aktiviert (z. B. N8R8, 8 MB) |
| BLE-Stack | im internen RAM | in PSRAM ausgelagert |
| LIN UART TX-Pin | GPIO17 | GPIO18 |
| LIN UART RX-Pin | GPIO16 | GPIO8 |
| Mindest-Chip-Revision | optional (`CONFIG_ESP32_REV_MIN`, auskommentiert) | keine Einschränkung |
| Onboard RGB-LED | nicht vorhanden | WS2812, GPIO38, LIN-Bus-Statusanzeige |
| Diesel-„Entkokung“ bzw. Rückstandsverbrennung | nicht enthalten | enthalten (nur Diesel-Variante) |
| Log-Level | `DEBUG` | `DEBUG` |

ESP32-Variante verwenden, wenn ein Standard-ESP32 (WROOM-32, DevKit usw.) ohne PSRAM vorhanden ist.
Das Einkommentieren von `CONFIG_ESP32_REV_MIN: "3"` und `version: recommended` kann die Binärgröße bei älteren Toolchains reduzieren.

ESP32-S3-Variante verwenden, wenn ein ESP32-S3-Modul mit OctalSPI-PSRAM (z.B. N16R8) vorhanden ist.
Die PSRAM-Konfiguration (OCT-Modus, 80 MHz) ist für diese Modulvariante erforderlich. Ohne Octal-PSRAM
starten die S3-Beispiele nicht.
OctalSPI-PSRAM belegt am ESP32-S3 GPIO33 bis GPIO37, diese Pins nicht für den LIN-Bus verwenden.

Beim klassischen ESP32 mit PSRAM (z. B. WROVER) sind GPIO16 und GPIO17 vom PSRAM belegt, dort für den LIN-Bus andere Pins
wählen.

## Minimalbeispiel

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

## `uart` von ESPHome (optional, ab 1.0.56)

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

## Home Assistant API oder MQTT

> **Neu:** Die Komponenten `truma_inetbox` und `truma_cooler` laufen wahlweise über die native ESPHome-API oder über MQTT. Am Code ändert sich dabei nichts, die Wahl steckt allein in der YAML. Am Prüfaufbau getestet (ESP32-S3, ESPHome 2026.11.3, Mosquitto), mit angeschlossener CP Plus noch nicht bestätigt.

Die Beispiele ohne `_MQTT_` im Dateinamen nutzen die API. Wer andere Systeme wie Node-RED, ioBroker oder openHAB anbinden will, statt Home Assistant oder zusätzlich, stellt auf MQTT um. Home Assistant legt über MQTT-Discovery dieselben Entitäten an wie über die API, im Test 56 von 56, mit denselben Grenzen und Schrittweiten. Befehle aus Home Assistant (Sollwerte, Lüfterstufe, Auswahlfelder) kommen über MQTT genauso an.

Stehen Home Assistant oder der MQTT-Broker zu Hause und der ESP im Fahrzeug, verbindet ein VPN-Tunnel die beiden. Die Anleitung steht in [Fernzugriff per VPN](REMOTE_ACCESS.md).

### Was passt zu wem?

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

### Umstellen auf MQTT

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

In der `secrets.yaml` ([Vorlage](README.md#schnellstart)) kommen diese Einträge dazu. Den Schlüssel
erzeugt zum Beispiel `openssl rand -base64 32`.

```yaml
mqtt_broker: "192.168.1.10"
mqtt_username: "MqttBenutzer"
mqtt_password: "MqttPasswort"
ota_encryption_key: "32-Byte-Base64-Schlüssel"
```

> **Hinweise:** Ohne `reboot_timeout: 0s` startet der ESP32 alle 15 Minuten neu, solange kein Broker erreichbar ist. Ohne Home Assistant (Node-RED, ioBroker) `discovery: false` setzen. Bei ausgeschalteter Heizung ist der Sollwert ohne `publish_nan_as_none: true` ein `nan`, mit dem Home Assistant nichts anfangen kann.

### MQTT-Topics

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

### Ohne Home Assistant im Fahrzeug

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

## OTA (Over-the-Air Update)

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

## Webserver (optional)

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

### Binary Sensor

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

### Climate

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

### Number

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

### Select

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

### Sensor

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

### Text Sensor

Zeigt die installierte Komponentenversion im ESPHome-Webinterface und Home Assistant an.

```yaml
text_sensor:
  - platform: truma_inetbox
    name: "ESPHome Truma Version"
```

Standardwerte: `entity_category: diagnostic`, `icon: mdi:tag`. Keine weiteren Parameter erforderlich.

### Aktionen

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
