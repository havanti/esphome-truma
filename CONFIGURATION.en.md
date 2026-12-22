# Configuration

[🇩🇪 Deutsch](CONFIGURATION.md) | 🇬🇧 English

This repository provides four ready-to-use [example configurations](README.en.md#supported-devices) for the Truma Combi heater family, each also available as an MQTT variant.
All use the ESP-IDF framework and pull the component directly from this repository.

## Supported models

| Model           | Output          | Fuel                 | Electric (230 V) |
| --------------- | --------------- | -------------------- | ---------------- |
| Combi 4         | ~4 kW           | Gas (propane/butane) | ❌               |
| Combi 6         | ~6 kW           | Gas (propane/butane) | ❌               |
| Combi 4E        | ~4 kW (+Hybrid) | Gas                  | ✅               |
| Combi 6E        | ~6 kW (+Hybrid) | Gas                  | ✅               |
| Combi Diesel 4  | ~4 kW           | Diesel               | ❌               |
| Combi Diesel 6  | ~6 kW           | Diesel               | ❌               |
| Combi Diesel 4E | ~4 kW (+Hybrid) | Diesel               | ✅               |
| Combi Diesel 6E | ~6 kW (+Hybrid) | Diesel               | ✅               |

Developed and tested with a Combi 6DE from 2018, other models are not guaranteed to work. Details and the minimum
ESPHome version are listed under [Compatibility](README.en.md#compatibility).

## Choose the energy mix variant

Choose the variant that matches your vehicle. The **E variants** (4E / 6E / DE) additionally support electric operation — the relevant entities (`HEATER_ELECTRICITY`, `ELECTRIC_POWER_LEVEL`) are already included in all heater examples.

The matching file is in the [device table](README.en.md#supported-devices). For all gas models use the row
"Combi 4/6 Gas", for all diesel models "Combi 6 DE Diesel".

The variant determines which ESPHome entities are enabled:

| | Gas variant | Diesel variant |
|---|---|---|
| Binary sensor (fuel) | `HEATER_GAS` | `HEATER_DIESEL` |
| Energy mix select | `HEATER_ENERGY_MIX_GAS` | `HEATER_ENERGY_MIX_DIESEL` |
| Diesel "de-coking" / residue combustion (ESP32-S3 only) | not included | included |

> Note: Use only **one** energy mix select entity per configuration — either gas or diesel, not both at the same time.

## Choose the hardware variant

**For heater and air conditioner the ESP32-S3 with octal PSRAM (N8R8 or N16R8) is strongly recommended:**

- Development and testing are done on the S3.
- In the gas and diesel examples the BLE stack allocates its memory from PSRAM first. This leaves more internal memory free when LIN and Bluetooth run at the same time.
- Aventa, de-coking and tire pressure are only available as S3 examples.
- ESPHome's `uart` has so far only been tested with the CP Plus on the S3.

An existing classic ESP32 can still be used for the Combi. For the cooler alone it is sufficient.

| Feature | ESP32 | ESP32-S3 |
|---|---|---|
| Target chip | ESP32 (classic) | ESP32-S3 |
| Board | `esp32dev` | `esp32-s3-devkitc-1` |
| PSRAM | not used | OctalSPI PSRAM enabled (e.g. N8R8, 8 MB) |
| BLE stack | in internal RAM | offloaded to PSRAM |
| LIN UART TX pin | GPIO17 | GPIO18 |
| LIN UART RX pin | GPIO16 | GPIO8 |
| Minimum chip revision | optional (`CONFIG_ESP32_REV_MIN`, commented out) | no restriction |
| Onboard RGB LED | not available | WS2812, GPIO38, LIN bus status indicator |
| Diesel "de-coking" / residue combustion | not included | included (diesel variant only) |
| Log level | `DEBUG` | `DEBUG` |

Use the ESP32 variant if you have a standard ESP32 (WROOM-32, DevKit etc.) without PSRAM.
Uncommenting `CONFIG_ESP32_REV_MIN: "3"` and `version: recommended` can reduce binary size on older toolchains.

Use the ESP32-S3 variant if you have an ESP32-S3 module with OctalSPI PSRAM (e.g. N16R8).
The PSRAM configuration (OCT mode, 80 MHz) is required for this module variant. Without octal PSRAM
the S3 examples do not boot.
On the ESP32-S3, OctalSPI PSRAM uses GPIO33 to GPIO37, do not use these pins for the LIN bus.

On the classic ESP32 with PSRAM (e.g. WROVER), GPIO16 and GPIO17 are used by the PSRAM, choose other pins for the LIN bus
there.

## Minimal example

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

> **Other serial devices on the same ESP:** The `uart` component from this repo replaces the one from ESPHome for all
> serial ports of the ESP, not only for the LIN bus. It is tailored to the heater and can do less than the original. If
> you run another serial device on the same ESP next to the heater, you can therefore run into build problems. `gps`
> builds since 1.0.53 (issue #43), `modbus` does not work. Other devices may fail to build. This only applies with
> `components: [truma_inetbox, uart]`; since 1.0.56 it also works without, see the next section.

## ESPHome's `uart` (optional, since 1.0.56)

So far this repo ships its own, adapted `uart`. It has to be updated whenever ESPHome changes, and it can do less than
the original (see the note above). To keep the component compatible with ESPHome, `truma_inetbox` also runs with the
unchanged `uart` from ESPHome since 1.0.56.

To switch, load only `truma_inetbox` in `external_components`. The `uart:` block stays as it is:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma
    components: [truma_inetbox]   # without uart: ESPHome's uart is used
    refresh: always

uart:
  - id: lin_uart_bus
    tx_pin: GPIO18   # ESP32-S3 (classic ESP32: 17)
    rx_pin: GPIO8    # ESP32-S3 (classic ESP32: 16)
    baud_rate: 9600
    data_bits: 8
    parity: NONE
    stop_bits: 2
```

Other serial devices on the same ESP then also use ESPHome's regular `uart`. This is tested with an ESP32-S3 and a
CP Plus, not yet on the classic ESP32. Since 1.1.0 the S3 examples use ESPHome's `uart`, the examples for the classic
ESP32 still use the bundled one. If you keep `components: [truma_inetbox, uart]`, nothing changes for you. If you run
into problems with ESPHome's `uart`, add `uart` back to the list and everything is as before. Please report your
results in an issue.

## Home Assistant API or MQTT

> **New:** The components `truma_inetbox` and `truma_cooler` run either over the native ESPHome API or over MQTT. The code stays the same, the choice is made in the YAML only. Tested on the bench (ESP32-S3, ESPHome 2026.11.3, Mosquitto), not yet confirmed with a CP Plus attached.

The examples without `_MQTT_` in the file name use the API. If you want to connect other systems such as Node-RED, ioBroker or openHAB, instead of Home Assistant or in addition to it, switch to MQTT. Via MQTT discovery Home Assistant creates the same entities as via the API, 56 of 56 in the test, with the same limits and steps. Commands from Home Assistant (targets, fan mode, selects) arrive over MQTT just the same.

If Home Assistant or the MQTT broker are at home and the ESP is in the vehicle, a VPN tunnel connects the two. The guide is in [Remote access via VPN](REMOTE_ACCESS.en.md).

### Which one fits?

| | Native API | MQTT |
|---|---|---|
| Setup in Home Assistant | device is discovered, enter the key | needs a broker (e.g. the Mosquitto add-on), then discovery creates everything |
| Other systems (Node-RED, ioBroker, openHAB, own scripts) | no | yes |
| Several receivers | one connection per receiver | one broker serves all |
| Encryption | built in (`api` key) | none in the example (port 1883), TLS possible |
| Setting the CP Plus clock | time comes from Home Assistant | needs SNTP; in a van without internet use the router as time server |
| Bluetooth proxy | yes | no, it requires the API |
| Missing current temperature | Home Assistant shows "Unknown" | last value stays |
| Logs | ESPHome dashboard | USB or topic `<name>/debug` |
| Access on the road | via Home Assistant remote access | also via a broker bridge without Home Assistant |
| Memory (example S3 Gas) | RAM 40.5 %, flash 67.6 % | RAM 41.9 %, flash 73.4 % |

If you only use Home Assistant, stay with the API. MQTT pays off when several systems read or switch, or a broker is running anyway. `api:` and `mqtt:` can also be used together; `ota` then goes back to `encryption: {}` or uses the same key as `api`.

### Switching to MQTT

Every example comes with a ready MQTT variant with `_MQTT_` in its file name, e.g. [`ESP32-S3_truma_6DE_Diesel_MQTT_example.yaml`](ESP32-S3_truma_6DE_Diesel_MQTT_example.yaml). To convert your own configuration, change four places:

1. Remove **`api:`** and replace it with **`mqtt:`**.
2. **`ota:`** gets its own key. `encryption: {}` otherwise takes the `api` key, and without `api:` validation fails.
3. Change **`time:`** from `homeassistant` to `sntp`, the Home Assistant time is only available via the API.
4. Remove **`bluetooth_proxy:`**. The TPMS sensors keep working, they only need `esp32_ble_tracker`.

```yaml
mqtt:
  broker: !secret mqtt_broker
  username: !secret mqtt_username
  password: !secret mqtt_password
  discovery: true
  publish_nan_as_none: true   # target of a switched-off heater
  reboot_timeout: 0s          # no reboot every 15 minutes without a broker

ota:
  platform: esphome
  encryption:
    key: !secret ota_encryption_key

time:
  - platform: sntp
    id: sntp_time
    timezone: Europe/Berlin
    # servers:                # no internet in the van: use the router as time server
    #   - 192.168.1.1
    on_time_sync:
      then:
        - truma_inetbox.clock.set:

truma_inetbox:
  time_id: sntp_time
```

Add the entries below to `secrets.yaml` ([template](README.en.md#quick-start)). Generate the key for example
with `openssl rand -base64 32`.

```yaml
mqtt_broker: "192.168.1.10"
mqtt_username: "MqttUser"
mqtt_password: "MqttPassword"
ota_encryption_key: "32-byte base64 key"
```

> **Notes:** Without `reboot_timeout: 0s` the ESP32 restarts every 15 minutes while no broker is reachable. Without Home Assistant (Node-RED, ioBroker) set `discovery: false`. With the heater off the target is `nan` unless `publish_nan_as_none: true` is set, and Home Assistant cannot handle `nan`.

### MQTT topics

All topics start with the device name from `esphome: name:`, in the examples `truma` (heater,
air conditioner) or `truma-cooler` (cooler). A different prefix is set with `topic_prefix:` under
`mqtt:`. The topic contains the entity name from the YAML in lower case, spaces become `_`.

| Topic | Content |
|---|---|
| `truma/status` | `online` or `offline` |
| `truma/debug` | log output |
| `truma/<type>/<entity>/state` | current value, kept on the broker (retained) |
| `truma/<type>/<entity>/command` | command to the ESP32 (number, select, switch, button, datetime) |
| `truma/climate/<name>/<field>/state` or `/command` | climate with the fields `mode`, `target_temperature` and `current_temperature` (`state` only), for `Room` and the air conditioner also `fan_mode` |
| `homeassistant/<type>/truma/<entity>/config` | discovery for Home Assistant, dropped with `discovery: false` |

`<type>` is the entity type, such as `sensor`, `binary_sensor`, `number` or `select`. From the Diesel example:

```text
truma/sensor/current_room_temperature/state
truma/number/target_room_temperature/command
truma/climate/room/mode/command
```

Watch all topics live: `mosquitto_sub -h <broker> -u <user> -P <password> -v -t 'truma/#'`

### Without Home Assistant in the vehicle

The vehicle needs neither Home Assistant nor ESPHome. ESPHome only builds the firmware, which works
on any computer. After that the ESP32 only needs a Wi-Fi network and a broker it can reach. It opens
the connection itself, so no port has to be open in the vehicle.

If the connection drops, the heater keeps running with the last values set, but new commands do not
get through. The ESP32 does not buffer readings. Whatever happens during a dead spot is missing from
the analysis, the broker only keeps the last value.

| Broker | Note |
|---|---|
| in the vehicle (e.g. Raspberry Pi) | everything stays local, even without internet |
| at home, reachable via VPN (e.g. WireGuard on the router) | no open ports, OTA works too. Tunnel straight from the ESP: [Remote access via VPN](REMOTE_ACCESS.en.md) |
| on the internet | only with TLS, otherwise password and values travel in plain text |

## OTA (Over-the-Air Update)

All example configurations include an `ota` block that allows firmware updates directly over Wi-Fi — without physically connecting the ESP32:

```yaml
ota:
  platform: esphome
  encryption: {}
```

`encryption: {}` encrypts the upload with the `api` key, no separate OTA password is needed. Keep
the key safe: if you lose it, you will need to flash the ESP32 via USB again. The MQTT variants have no
`api` key, they set their own `key: !secret ota_encryption_key` under `encryption`.

If the ESP32 still runs firmware built with an OTA password, the update aborts with
`the device did not offer encryption`. Install once with the previous `password` instead of
`encryption: {}`, with the `api` key already set. Then add the `encryption` block back. If the
`api` key is new, Home Assistant asks for it on the next connection.

For OTA the computer connects directly to the ESP32 (port 3232). That works on the same network or
through a VPN into the vehicle, there with a fixed IP (`esphome upload <file>.yaml --device <IP>`).
If the ESP32 is only on mobile data without a VPN, it is usually not reachable from outside. If new
firmware crashes on startup, the ESP32 boots the old one again. If it runs but cannot find the
network (wrong Wi-Fi, wrong broker), only USB is left.

## Web server (optional)

The `web_server` block is commented out in the example configurations. When enabled, the ESP32
serves its own web UI on port 80, where all entities can be viewed and switched without Home
Assistant. With `include_internal: true` the internal entities show up there as well.

Without `auth` this UI is not protected. Anyone on the same Wi-Fi can open it in a browser, switch
heater, air conditioning or cooler, change target temperatures, restart the ESP and read the logs.
In a motorhome this is mainly a risk on campsites or in other foreign Wi-Fi networks. The `api` key
does not help here, it only secures the connection to Home Assistant, the web UI runs next to it
unencrypted over HTTP. Firmware cannot be uploaded through the web server as long as there is no
`platform: web_server` entry under `ota`.

If you want to use the web server, protect it at least with username and password: uncomment the
`auth` lines in the example as well and add `web_username` and `web_password` to `secrets.yaml`.
`type: digest` does not send the password in plain text, but the pages themselves stay unencrypted.
So run the web server only in your own network and do not forward port 80 on the router. If you use
Home Assistant anyway, you do not need it.

## ESPHome components

This project contains the following ESPHome components:

- `truma_inetbox` has the following settings:
  - `uart_id` (required) the UART component of the LIN bus.
  - `time_id` (optional) time source for `truma_inetbox.clock.set`.
  - `lin_checksum` (optional, default `VERSION_2`) LIN checksum method.
  - `observer_mode` (optional) listen only, send nothing.
  - `cs_pin` (optional) if you connect the pin of your lin driver chip.
  - `fault_pin` (optional) if you connect the pin of your lin driver chip.
  - `on_heater_message` (optional) [ESPHome Trigger](https://esphome.io/automations/) when a message from CP Plus is received.

### Binary sensor

Binary sensors are read-only.

```yaml
binary_sensor:
  - platform: truma_inetbox
    name: "CP Plus alive"
    type: CP_PLUS_CONNECTED
```

The following `type` values are available:

- `CP_PLUS_CONNECTED`
- `HEATER_ROOM`
- `HEATER_WATER`
- `HEATER_GAS`
- `HEATER_DIESEL`
- `HEATER_MIX_1`
- `HEATER_MIX_2`
- `HEATER_ELECTRICITY`
- `HEATER_HAS_ERROR` — error or warning of the heater, also W255 (since 1.0.42)
- `HEATING_DEMAND` (experimental, see Sensor)
- `HEATER_MAINS_POWER` — 230 V shore power at the heater (Combi D only, see Sensor)
- `TIMER_ACTIVE`
- `TIMER_ROOM`
- `TIMER_WATER`
- `AIRCON_AUTO_ACTIVE` — AUTO selected on the CP Plus (Aventa)

### Climate

Climate components support read and write.

```yaml
climate:
  - platform: truma_inetbox
    name: "Truma Room"
    type: ROOM
  - platform: truma_inetbox
    name: "Truma Water"
    type: WATER
```

The following `type` values are available:

- `ROOM`
- `WATER`
- `AIRCON` — Truma Aventa Gen 2
- `AIRCON_AUTO` — AUTO on the CP Plus, off/auto and target (Aventa)

Over MQTT: With the heater off the target is `nan`. For HA to handle that, set `publish_nan_as_none: true`
under `mqtt:`.

### Number

Number components support read and write.

```yaml
number:
  - platform: truma_inetbox
    name: "Target Room Temperature"
    type: TARGET_ROOM_TEMPERATURE
```

The following `type` values are available:

- `TARGET_ROOM_TEMPERATURE`
- `TARGET_WATER_TEMPERATURE`
- `ELECTRIC_POWER_LEVEL`
- `AIRCON_MANUAL_TEMPERATURE`
- `AIRCON_LIGHT` — Aventa light level, 0 = off, 1–5
- `AIRCON_AUTO_TEMPERATURE` — AUTO target on the CP Plus 18–25 °C, below AUTO off (Aventa)

### Select

Select components support read and write.

```yaml
select:
  - platform: truma_inetbox
    name: "Fan Mode"
    type: HEATER_FAN_MODE_COMBI
```

The following `type` values are available:

- `HEATER_FAN_MODE_COMBI`
- `HEATER_FAN_MODE_VARIO_HEAT`
- `HEATER_ENERGY_MIX_GAS`
- `HEATER_ENERGY_MIX_DIESEL`
- `AIRCON_MODE` — Aventa operating mode (Off / Ventilation / Cooling / Heating / Auto)
- `AIRCON_VENT_MODE` — Aventa fan speed (Low / Mid / High / Night / Auto)

### Sensor

Sensors are read-only.

```yaml
sensor:
  - platform: truma_inetbox
    name: "Current Room Temperature"
    type: CURRENT_ROOM_TEMPERATURE
```

The following `type` values are available:

- `CURRENT_ROOM_TEMPERATURE`
- `CURRENT_WATER_TEMPERATURE`
- `TARGET_ROOM_TEMPERATURE`
- `TARGET_WATER_TEMPERATURE`
- `HEATING_MODE`
- `ELECTRIC_POWER_LEVEL`
- `ENERGY_MIX`
- `OPERATING_STATUS`
- `HEATER_ERROR_CODE`
- `PID22_BYTE0` (experimental)
- `PID22_BYTE1` (experimental)
- `VENT_MODE`
- `AIRCON_AUTO_TARGET_TEMPERATURE` — AUTO target from the CP Plus, "unknown" while AUTO is off (Aventa)

`OPERATING_STATUS` passes on the operating state the heater itself reports: 0 means off, 1 is a
warning, 4 shows up during start-up and cool-down. The values above that depend on the model: a
Combi 4 reports 5 as soon as heating or boiler are switched on, while captures from a Combi D6E
show 7 with heating set and 6 already at power-on without heating. On a Combi 6E (issue #44) the
values followed shore power: without 230 V it showed 0 with room heating off and 5 with it on,
with 230 V 2 and 7, and briefly 4 or 6 while switching on. The boiler changed nothing there. On
that unit shore power can therefore be recognised by the values 2, 6 and 7, for other models this
is not confirmed. They do not tell whether the
burner is currently working, and the component provides no signal for that so far. The binary
sensors `HEATER_ROOM` and `HEATER_WATER` are not suitable either, since they only indicate a
target temperature being set and stay active while the heater has reached its temperature and
pauses.

In the example configurations the sensor carries `id: operating_status` so it can be evaluated in
lambdas.

Experimental and for the Combi 4 only: the sensors `PID22_BYTE0` and `PID22_BYTE1` expose the
first two bytes of the LIN frame with PID 0x22 as raw values, and the binary sensor
`HEATING_DEMAND` reads bit 7 of byte 1. Captures from a Combi D6E do not contain this frame, so
the entities stay without a value there. In tests on a Combi 4 Gas (issue #25) byte 1 read 0xD0
(208) while the heater is supposed to heat, 0x50 (80) once the temperature is reached, and 0x00
with the heater switched off. This matches the blinking display on the CP Plus. In pure boiler
operation (Eco, Hot, Boost) bit 7 is not set, even while the burner briefly runs for the water. The
burner ignites a few seconds after the change to 0xD0 and goes out with the
change to 0x50, so `HEATING_DEMAND` shows the heat demand, not the flame. According to inetbox.py,
byte 0 is the supply voltage in 0.1 V (144 = 14.4 V); a comparison in a vehicle matched the battery
voltage (13.8 vs. 13.9 V), and so did a second measurement with a SmartShunt. Values are only
reported when one of the two bytes changes.

`VENT_MODE` shows the fan level, the upper digit of byte 5 in the LIN frame with PID 0x20: 0 off,
1 to 10 fan level in pure ventilation mode (Vent), 11 heating fan Eco, 13 heating fan High. This
matches inetbox.py and was checked on a Combi 4 (issue #25), levels 1 to 10 also on another Combi
(issue #32). The sensor is display only; the
ventilation cannot be set through it. If the frame does not appear on the bus, the sensor stays
without a value. Captures from a Combi D6 E contain no PIDs 0x20 to 0x22 at all. No further
analysis of these PIDs is planned.

For the Combi D only: the binary sensor `HEATER_MAINS_POWER` shows whether 230 V shore power is
present at the heater. It evaluates bit 1 of byte 1 in LIN frame 0x16, which the Combi D sends to
the CP Plus. On the bus of a Combi D6E the bit followed plugging in and unplugging shore power. The
value is only right while heater or boiler are running: a Combi that is switched off repeats its
last message, so the sensor then shows the old state. Whether the Combi also sets the bit when
running on diesel only has not been measured. Feedback from Combi D owners is welcome as an issue.

### Text Sensor

Exposes the installed component version in the ESPHome web interface and Home Assistant.

```yaml
text_sensor:
  - platform: truma_inetbox
    name: "ESPHome Truma Version"
```

Defaults: `entity_category: diagnostic`, `icon: mdi:tag`. No further parameters required.

### Actions

The following [ESPHome actions](https://esphome.io/automations/actions/) are available:

- `truma_inetbox.heater.set_target_room_temperature`
  - `temperature` - Temperature between 5 °C and 30 °C. Below 5 °C the heater is switched off.
  - `heating_mode` - Optional: Set heating mode: `"OFF"`, `ECO`, `HIGH`, `BOOST`, on a Vario Heat `NIGHT`, `AUTO`.
- `truma_inetbox.heater.set_target_water_temperature`
  - `temperature` - Set water temp as number: `0`, `40`, `60`, `80`.
- `truma_inetbox.heater.set_target_water_temperature_enum`
  - `temperature` - Set water temp as text: `"OFF"`, `ECO`, `HIGH`, `BOOST`.
- `truma_inetbox.heater.set_electric_power_level`
  - `watt` - Set electricity level to `0`, `900`, `1800`.
- `truma_inetbox.heater.set_energy_mix`
  - `energy_mix` - Set energy mix to: `GAS` (or `DIESEL`), `MIX`, `ELECTRICITY`.
  - `watt` - Optional: Set electricity level to `0`, `900`, `1800`.
- `truma_inetbox.aircon.manual.set_target_temperature`
  - `temperature` - Temperature between 16 °C and 31 °C. Below 16 °C the air conditioner is switched off.
- `truma_inetbox.timer.disable` - Disable the timer configuration.
- `truma_inetbox.timer.activate` - Set a new timer configuration.
  - `start` - Start time.
  - `stop` - Stop time.
  - `room_temperature` - Temperature between 5 °C and 30 °C.
  - `heating_mode` - Optional: Set heating mode: `"OFF"`, `ECO`, `HIGH`, `BOOST`, on a Vario Heat `NIGHT`, `AUTO`.
  - `water_temperature` - Optional: Set water temp as number: `0`, `40`, `60`, `80`.
  - `energy_mix` - Optional: Set energy mix to: `GAS` (or `DIESEL`), `MIX`, `ELECTRICITY`.
  - `watt` - Optional: Set electricity level to `0`, `900`, `1800`.
- `truma_inetbox.clock.set` - Update the CP Plus clock from ESPHome. You *must* have another [clock source](https://esphome.io/components/time/) configured like Home Assistant Time, SNTP, GPS or DS1307 RTC.

**Set the Truma clock automatically (e.g. after a power loss / blown fuse):** Wire a clock source as `time_id` into the `truma_inetbox` block and call `truma_inetbox.clock.set` via `on_time_sync` (right after boot/reconnect) and optionally hourly — the CP Plus clock then corrects itself without manual re-setting:

```yaml
time:
  - platform: homeassistant
    id: homeassistant_time
    on_time_sync:
      then:
        - truma_inetbox.clock.set:

truma_inetbox:
  uart_id: lin_uart_bus
  time_id: homeassistant_time   # clock source for clock.set

interval:
  - interval: 1h
    then:
      - truma_inetbox.clock.set:
```

SNTP (as in the MQTT examples), GPS or a DS1307 RTC also work as a clock source instead of Home Assistant Time. The example configurations already include the call via `on_time_sync`.
