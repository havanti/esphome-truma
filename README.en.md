# <img src="img/logo.svg" width="48" align="top" alt=""> esphome-truma

<p>
  <a href="https://github.com/havanti/esphome-truma/releases"><img src="https://img.shields.io/github/v/release/havanti/esphome-truma?style=for-the-badge&color=blue" height="36" alt="Release"></a>
  <a href="https://github.com/havanti/esphome-truma"><img src="https://img.shields.io/github/stars/havanti/esphome-truma?style=for-the-badge&color=yellow" height="36" alt="Stars"></a>
  <a href="https://esphome.io"><img src="https://img.shields.io/badge/ESPHome-%E2%89%A52026.12.2-blue?style=for-the-badge" height="36" alt="ESPHome ≥ 2026.12.2"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg?style=for-the-badge" height="36" alt="License: GPL v3"></a>
</p>

**Control the Truma heater, Aventa, cooler and more from your phone**<br>
with an ESP32 in your campervan, via Home Assistant or MQTT.

> [!TIP]
> ### ☕ Support
> If the ongoing maintenance of this fork helps you (new features, fixes, docs and support all happen in my spare time), feel free to buy me a coffee: **[paypal.me/rzaenger](https://paypal.me/rzaenger)**. No obligation, a star ⭐ makes me just as happy.

[🇩🇪 Deutsch](README.md) | 🇬🇧 English

> 🔴 **Note**
>
> **New in 1.1.2:** LIN processing now runs on core 1 with the UART interrupt, apart from Wi-Fi and Bluetooth, which
> keep running on core 0. LIN messages are evaluated faster, especially at boot.
>
> **New in 1.1.1:** Guide [Remote access via VPN](REMOTE_ACCESS.en.md). Home Assistant at home reaches the ESP in the
> vehicle, with API and MQTT.

<p align="center">
  <img src="img/havanti_en.webp" width="1000" alt="Home Assistant via the native API or an MQTT broker (Node-RED, ioBroker, openHAB) connected to an ESP32 or ESP32-S3, which talks LIN to the CP Plus (Combi, Aventa) and Bluetooth LE to the Cooler (C44, C69 DZ, C96 DZ) and tire pressure sensors">
</p>

## Supported devices

| Device | Link | What works | Example<br>ESP32 | Example<br>ESP32-S3 |
|:---|:---:|:---|:---:|:---:|
| **Combi 4/6 Gas** | LIN | room, water, energy mix, timer, clock | [API](ESP32_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_4-6_Gas_MQTT_example.yaml) | [API](ESP32-S3_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_4-6_Gas_MQTT_example.yaml) |
| **Combi 6 DE Diesel** | LIN | as gas, plus shore power (de-coking S3 only) | [API](ESP32_truma_6DE_Diesel_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_6DE_Diesel_MQTT_example.yaml) | [API](ESP32-S3_truma_6DE_Diesel_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_6DE_Diesel_MQTT_example.yaml) |
| **Aventa Gen 2** | LIN | all modes, fan, light, CP Plus AUTO | – | [API](ESP32-S3_truma_Aventa_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32-S3_truma_Aventa_MQTT_example.yaml) |
| **Cooler C44** | BLE | on/off, setpoint, turbo, compressor | [API](ESP32_truma_cooler_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_cooler_MQTT_example.yaml) | – |
| **Cooler C69&nbsp;/&nbsp;C96&nbsp;DZ** | BLE | two zones, setpoint and temperature each | [API](ESP32_truma_cooler_C69_example.yaml)&nbsp;·&nbsp;[MQTT](ESP32_truma_cooler_C69_MQTT_example.yaml) | – |
| **TPMS sensors** | BLE | four tires: pressure, temperature, battery | – | [gas](ESP32-S3_truma_4-6_Gas_example.yaml)&nbsp;·&nbsp;[diesel](ESP32-S3_truma_6DE_Diesel_example.yaml) |

The cooler examples are meant for a separate ESP32 such as the M5Stack Atom Lite.

API for Home Assistant, MQTT for Node-RED, ioBroker, openHAB or an existing broker.

## Quick start

1. **Hardware** → [wiring & parts list](hardware/README.en.md)
2. **Pick an example** → choose the right YAML from the [table above](#supported-devices)
3. **Create `secrets.yaml`** → [template](#prerequisites)
4. **Flash** → `esphome run your-config.yaml`

Minimal example for the fastest path → [jump there](#minimal-example)

Commissioning problems? → [Troubleshooting guide (TROUBLESHOOTING.en.md)](TROUBLESHOOTING.en.md)

## What this fork adds

This fork extends the original component with several features developed during daily use in a motorhome with a Truma Combi 6DE and an ESP32-S3 board. The full working configuration is provided in [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml).

<details>
<summary><b>Diesel de-coking</b> · 45-minute cycle, buttons in Home Assistant, remaining time</summary>

When a Truma Combi is operated on diesel for extended periods, carbon deposits can build up on and in the burner fleece (sintered stainless steel) and on the glow plug screen. Recommended maintenance:

- Run a monthly de-coking cycle (automated by this configuration, see below).
- Use the highest quality diesel fuel available, or add a cetane-boosting additive to the tank — a higher cetane number leads to cleaner combustion and reduces deposit buildup.

The built-in `script_diesel_decoking` automates this procedure:

1. Switches the energy mix to Diesel
2. Sets the room heater to 30 °C / HIGH mode for 45 minutes
3. Shuts the heater off afterwards
4. After shutdown, the Truma Combi automatically initiates a post-glow cycle of the glow plug to burn off any residues on the glow plug screen — this is handled internally by the Truma Combi itself and is unrelated to the de-coking script
5. (open doors and windows ;-) )

Two buttons are exposed in Home Assistant:

| Button | Function |
|---|---|
| Start Diesel De-coking | Starts the 45-minute de-coking cycle |
| Abort Diesel De-coking | Aborts the cycle and turns off the heater |

A template sensor (Diesel De-coking Remaining Time, unit: min) counts down the remaining time and is visible in the Home Assistant dashboard and, if enabled, in the web UI.

</details>

<details>
<summary><b>Aventa Gen 2</b> · modes, fan, CP Plus AUTO, light</summary>

<img src="img/Aventa.png" width="500" alt="Truma Aventa Gen 2 air conditioner">

The ESP32 controls the Truma Aventa Gen 2 air conditioner over the same LIN bus as the heater — no second device required. A full climate entity with all operating modes appears in Home Assistant. According to user feedback this also works with the first generation Aventa (issue #26, #28).

Supported modes:

| HA mode | Aventa function |
|---|---|
| Off | Air conditioning off |
| Cool | Cooling |
| Heat | Heating |
| Heat/Cool | Aventa AUTO (heating + cooling), "AUTO" in the Truma app |
| Fan only | Fan only |

Fan speeds: Auto / Low / Medium / High, Night only via the `AIRCON_VENT_MODE` select

Temperature range: 16–31 °C, step 1 °C

The CP Plus also has its own automatic climate mode (AUTO with ACC = ON in the service menu), separate from the Aventa modes. The CP Plus reports it in a frame of its own (0x37). The Aventa frame stays off meanwhile, so the climate entity and the selects keep showing "Off". The binary sensor `AIRCON_AUTO_ACTIVE` shows whether AUTO is running on the CP Plus, the sensor `AIRCON_AUTO_TARGET_TEMPERATURE` shows its target. This is based on logs of an Aventa Compact Plus 2nd Gen (issue #28): after switching on, the frame holds the target; after switching off it holds 0 and the sensor shows "unknown". The display has since been confirmed on this Aventa. Since 1.0.46 AUTO can be set from HA again, with the climate entity `AIRCON_AUTO` (off/auto, target 18–25 °C) or the number `AIRCON_AUTO_TEMPERATURE` (below 18 = AUTO off). The format is taken from captures of an original iNet Box (issue #32). The version from 1.0.40 used a wrong format and was rejected by the CP Plus. Setting AUTO is confirmed on the same Aventa (issue #32). Both entities are commented out in the Aventa example.

Light: The number `AIRCON_LIGHT` shows the light level of the Aventa (0 = off, 1–5) and sets it, using bytes 6–7 of the Aventa frame. Every write command to the Aventa sends the last reported light level along, up to 1.0.37 it sent 0. According to feedback in issue #28 the light works on a first generation Aventa.

Example configuration: [`ESP32-S3_truma_Aventa_example.yaml`](ESP32-S3_truma_Aventa_example.yaml), via MQTT: [`ESP32-S3_truma_Aventa_MQTT_example.yaml`](ESP32-S3_truma_Aventa_MQTT_example.yaml)

</details>

<details>
<summary><b>Cooler C series</b> · models, setup, features</summary>

The Truma Cooler C(XX) is controlled directly via BLE — no separate gateway needed. The `truma_cooler` component sits alongside the other components in `components/`:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma
      ref: main
    components: [truma_cooler]
    refresh: always
```

The model is selected in the YAML:

```yaml
truma_cooler:
  model: c44   # default: single-zone C44
  # model: c69 # dual-zone C69
```

**Truma Cooler models:**

| Model  | Usable volume      | Zones | `model:` | Status        |
| ------ | ------------------ | ----- | -------- | ------------- |
| C30    | 30 l               | 1     | –        | untested      |
| C36    | 35 l               | 1     | –        | untested      |
| C44    | 43 l               | 1     | `c44`    | ✅ tested      |
| C60    | 59 l               | 1     | –        | untested      |
| C73    | 72 l               | 1     | –        | untested      |
| C105   | 104 l              | 1     | –        | untested      |
| C69 DZ | 69 l (24 l + 45 l) | 2     | `c69`    | ✅ tested      |
| C96 DZ | 95 l (40 l + 55 l) | 2     | `c69`    | ✅ tested      |

> **Models:** The **C44** (single zone) is fully supported. The dual-zone **C69** is included since v1.0.21 (`model: c69`) — both zones with their own setpoint and interior temperature, verified on real hardware (including compressor status). The dual-zone **C96 DZ** has been tested and works with `model: c69` ([#48](https://github.com/havanti/esphome-truma/issues/48)). On the C69 **power is global** (there is no per-zone on/off): a single **master `power` switch** turns the whole box on/off, and the zone climates are **cool-only**, setting just each zone's target temperature. **Turbo is not implemented on the C69.** On the C44, turbo has been checked on real hardware since v1.0.34. For the other single-zone models `model: c44` is worth a try, but this is not confirmed. More models: see [**SNIFFING.en.md**](SNIFFING.en.md) and report your model via an [issue](https://github.com/havanti/esphome-truma/issues/new/choose).

#### Features

- **Climate control** — On/Off and setpoint (−22 °C to +10 °C) directly from Home Assistant or the optional web portal
- **Turbo switch** — toggle turbo mode (device must be on); automatically resets on power-up
- **Interior temperature** — measured inside the cooling box (with smoothing filter)
- **Ambient temperature (C44 only)** — value from byte 11 of the status message, meaning unclear: on
  a C44 that was off with the lid open at 19 °C room temperature it read about 4 °C. Do not use it
  as outside temperature.
- **Compressor status** — indicates whether the compressor is currently running
- **Device status** — indicates whether the cooler is powered on
- **BLE connection status** — current BLE connection state to the ESP
- **OTA update** — wireless firmware updates over Wi-Fi
- **Web portal (optional)** — local UI on port 80 (ESPHome Web Server v3), no Home Assistant required; off in the examples, see [Web server (optional)](#web-server-optional)
- **ESP restart** — button to restart the ESP from Home Assistant

#### Requirements

- **Microcontroller**: ESP32 with BLE, e.g. M5Stack Atom Lite (as in the examples)
- **Framework**: ESP-IDF (mandatory for BLE Secure Connections / Bonding — Arduino is not supported)
- **ESPHome** ≥ 2026.12.2
- **MAC address** of the cooler — look up once via nRF Connect or the Truma app (unpair from app afterwards: only one BT connection allowed)

> **Recommendation:** If you only have the Truma Cooler without a heater or air conditioner, consider running it on a dedicated **M5Stack Atom Lite**. It's compact, affordable, and supports ESP-IDF — a standalone BLE node just for the cooler. The M5Stack Atom also works excellently as an [ESPHome Bluetooth Proxy](https://esphome.io/components/bluetooth_proxy/), making additional BLE devices accessible via Home Assistant — no extra hardware needed. The proxy needs the API; with the MQTT examples it is not available.

Complete example configurations: [`ESP32_truma_cooler_example.yaml`](ESP32_truma_cooler_example.yaml) (C44) and [`ESP32_truma_cooler_C69_example.yaml`](ESP32_truma_cooler_C69_example.yaml) (C69), via MQTT: [`ESP32_truma_cooler_MQTT_example.yaml`](ESP32_truma_cooler_MQTT_example.yaml) and [`ESP32_truma_cooler_C69_MQTT_example.yaml`](ESP32_truma_cooler_C69_MQTT_example.yaml).

</details>

<details>
<summary><b>Tire pressure (TPMS)</b> · four sensors via BLE</summary>

The ESP32 doubles as a Bluetooth Low Energy (BLE) receiver for aftermarket TPMS sensors, eliminating the need for a separate gateway. Four sensors are monitored simultaneously (FL, FR, RR, RL), each reporting:

- Tire pressure in bar
- Tire temperature in °C
- Sensor battery voltage in V

The integration uses `esp32_ble_tracker` with passive scanning and parses the manufacturer-specific advertisement payload directly in a C++ lambda. All twelve sensor entities appear automatically in Home Assistant.

To adapt this for your own sensors, replace the four MAC addresses in the `on_ble_advertise` blocks with those of your TPMS sensors. The payload decoding logic (pressure offset, scaling) may need adjustment depending on your sensor brand.

> Note: BLE scanning and the Truma LIN bus operate in parallel on the same chip. On an ESP32-S3 with OctalSPI PSRAM the BLE stack can be offloaded to PSRAM, which significantly reduces the risk of memory conflicts. The provided PSRAM `sdkconfig_options` in `ESP32-S3_truma_6DE_Diesel_example.yaml` are already configured for this.

> **Modular TPMS variant:** [@kamahat](https://github.com/kamahat) has extracted the TPMS logic into a standalone `tpms.yaml` package and a C++ helper function. If you prefer a cleanly separated package structure, check out his [fork](https://github.com/kamahat/esphome-truma).

Example configuration: [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml)

</details>

<details>
<summary><b>Status LED (ESP32-S3)</b> · CP Plus link and sent commands on the onboard LED</summary>

The [Waveshare ESP32-S3-DEV-KIT-N8R8](https://www.waveshare.com/wiki/ESP32-S3-DEV-KIT-N8R8) and many other ESP32-S3 development boards include an onboard WS2812 RGB LED (GPIO38) that can be used as a visual status indicator for the LIN bus without any additional hardware.

The example configuration drives this LED with two signals:

| Signal | Meaning |
|---|---|
| Green blink (every 2 s, 500 ms) | CP Plus connected — LIN bus active |
| Blue flash (300 ms) | TX command sent to heater |
| Off | CP Plus not connected |

**Advantages over a Home Assistant-only indicator:**

- Immediate visual feedback directly on the device, without any app or dashboard
- Shows whether the ESP is communicating at all, before Wi-Fi or HA is available
- Useful during initial setup and on-site troubleshooting

**Note on the 90-second timeout:** The `CP_PLUS_CONNECTED` sensor reports `false` only 90 seconds after the last received LIN packet. If the CP Plus is physically disconnected, the LED therefore stays green for up to 90 seconds — the sensor is designed this way so that brief interruptions do not count as a disconnect.

The implementation uses two ESPHome globals (`led_color`, `led_ticks`) and a 100 ms interval as LED driver, so that other intervals (alive indication) and switch actions (TX commands) can control the LED simply by setting these variables.

</details>

<details>
<summary><b>Fine-tuning, monitoring, stability</b> · Wi-Fi, diagnostic sensors, bus capture</summary>

The example configuration includes a number of settings proven in daily use that are not part of the basic example:

Wi-Fi resilience — A 5-minute interval checks for lost connectivity and performs a soft reconnect (`wifi.disable` → delay → `wifi.enable`) without rebooting the ESP. `reboot_timeout` is set to `0s` to prevent unexpected reboots during heating cycles.

Wi-Fi RF tuning — Output power is fixed at `17 dB` and power-save mode is set to `light` (ESP32-S3) or `none` (ESP32, cooler) for a reliable connection in a metal vehicle body.

System diagnostics — The following sensors are always available in Home Assistant:

| Sensor | Description |
|---|---|
| ESP32 Internal Temperature | Internal chip temperature |
| WiFi Signal dB | Raw RSSI in dBm (updated every 60 s) |
| WiFi Signal | RSSI mapped to 0–100 % for easy dashboarding |
| Uptime | Time since last boot |

Home Assistant time sync — The ESP clock is kept in sync via the Home Assistant time platform, which is required for the timer actions to work correctly. The MQTT examples use SNTP instead.

Optional web UI — A local web server on port 80 (ESPHome Web Server v3) with `include_internal: true` shows all entities including internal diagnostics directly in the browser, without Home Assistant. It is off in the examples, for the risks see [Web server (optional)](#web-server-optional).

Template switches — Ready-to-use on/off switches for the room heater, water heater, and the built-in timer are included, making automation and dashboard integration straightforward.

Timer in the dashboard — In the heater examples, start, stop, room temperature, heating mode and hot water of the timer can be set. While the timer is active, changes are sent to the CP Plus right away. The values come from Home Assistant, timer values changed on the CP Plus are not read back.

Restart button — A one-click ESP restart button is exposed in Home Assistant for remote maintenance.

Capturing bus traffic — esphome-truma listens to the whole LIN bus, not just its own frames. To see what the CP Plus sends, for example when the recirculation fan is switched, raise the log level:

```yaml
logger:
  level: VERBOSE          # every received frame as "PID xx  <bytes>"
  # level: VERY_VERBOSE   # also the 0x3C/0x3D transport frames to the heater

truma_inetbox:
  observer_mode: true     # listen only, never transmit on the bus
```

Use `observer_mode: true` when a real iNet box is already on the bus and the ESP must not interfere. The fan stage is in `PID 07`, byte 0: `01` is Eco, `02` is High (captured on a Combi D6E; the CP Plus emits nothing beyond Eco/High there). VERBOSE is very chatty, so turn it on only while measuring.

</details>

<details>
<summary><b>Without Home Assistant in the vehicle</b> · MQTT broker in the vehicle, at home or on the internet</summary>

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

</details>

### Home Assistant API or MQTT — choose the connection

> **New:** The components `truma_inetbox` and `truma_cooler` run either over the native ESPHome API or over MQTT. The code stays the same, the choice is made in the YAML only. Tested on the bench (ESP32-S3, ESPHome 2026.11.3, Mosquitto), not yet confirmed with a CP Plus attached.

The examples without `_MQTT_` in the file name use the API. If you want to connect other systems such as Node-RED, ioBroker or openHAB, instead of Home Assistant or in addition to it, switch to MQTT. Via MQTT discovery Home Assistant creates the same entities as via the API, 56 of 56 in the test, with the same limits and steps. Commands from Home Assistant (targets, fan mode, selects) arrive over MQTT just the same.

If Home Assistant or the MQTT broker are at home and the ESP is in the vehicle, a VPN tunnel connects the two. The guide is in [Remote access via VPN](REMOTE_ACCESS.en.md).

#### Which one fits?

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

<details>
<summary><b>Switching to MQTT</b></summary>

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

Add to `secrets.yaml`:

```yaml
mqtt_broker: "192.168.1.10"
mqtt_username: "MqttUser"
mqtt_password: "MqttPassword"
ota_encryption_key: "32-byte base64 key"
```

> **Notes:** Without `reboot_timeout: 0s` the ESP32 restarts every 15 minutes while no broker is reachable. Without Home Assistant (Node-RED, ioBroker) set `discovery: false`. With the heater off the target is `nan` unless `publish_nan_as_none: true` is set, and Home Assistant cannot handle `nan`.

</details>

<details>
<summary><b>MQTT topics</b></summary>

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

</details>

## Example configurations

This repository provides four ready-to-use example configurations for the Truma Combi heater family, each also available as an MQTT variant.
All use the ESP-IDF framework and pull the component directly from this repository.
Requires ESPHome >= 2026.12.2.

**Supported models:**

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

> **Compatibility note:** Developed and tested with a Truma Combi 6DE (2018 model year, Eberspächer burner). Whether other models — in particular newer diesel generations with a burner developed by Truma themselves (without Eberspächer) — are also compatible has not been verified. Feedback on this is very welcome — please open an [issue](https://github.com/havanti/esphome-truma/issues).

> **CP Plus:** Tested on the bench with a CP Plus 4.04.01. Since 1.0.42 the older CP Plus C3 works as well, tested by Marco on a C3.00.00 with Combi 6 Gas (issue #29), including the fan mode select Eco/High. On a C3 the component does not set the clock, the C3 does not accept it.

### Hardware Setup

For the complete hardware setup — parts list, wiring diagram, step-by-step guide and troubleshooting:

➜ **[hardware/README.en.md](hardware/README.en.md)**

### Step 1: Choose the energy mix variant

Choose the variant that matches your vehicle. The **E variants** (4E / 6E / DE) additionally support electric operation — the relevant entities (`HEATER_ELECTRICITY`, `ELECTRIC_POWER_LEVEL`) are already included in all heater examples.

| Variant | ESP32 | ESP32-S3 |
|---|---|---|
| **Gas** | [`ESP32_truma_4-6_Gas_example.yaml`](ESP32_truma_4-6_Gas_example.yaml) | [`ESP32-S3_truma_4-6_Gas_example.yaml`](ESP32-S3_truma_4-6_Gas_example.yaml) |
| **Diesel** | [`ESP32_truma_6DE_Diesel_example.yaml`](ESP32_truma_6DE_Diesel_example.yaml) | [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml) |

> **MQTT:** Every file is also available as an MQTT variant (`…_MQTT_example.yaml`), see [Home Assistant API or MQTT](#home-assistant-api-or-mqtt--choose-the-connection).

The variant determines which ESPHome entities are enabled:

| | Gas variant | Diesel variant |
|---|---|---|
| Binary sensor (fuel) | `HEATER_GAS` | `HEATER_DIESEL` |
| Energy mix select | `HEATER_ENERGY_MIX_GAS` | `HEATER_ENERGY_MIX_DIESEL` |
| Diesel "de-coking" / residue combustion (ESP32-S3 only) | not included | included |

> Note: Use only **one** energy mix select entity per configuration — either gas or diesel, not both at the same time.

### Step 2: Choose the hardware variant

| Feature | ESP32 | ESP32-S3 |
|---|---|---|
| Target chip | ESP32 (classic) | ESP32-S3 |
| Board | `esp32dev` | `esp32-s3-devkitc-1` |
| PSRAM | not used | OctalSPI PSRAM enabled (e.g. N8R8, 8 MB) |
| BLE stack | in internal RAM | offloaded to PSRAM |
| LIN UART TX pin | GPIO17 | GPIO18 (avoids PSRAM pin conflict) |
| LIN UART RX pin | GPIO16 | GPIO8 (avoids PSRAM pin conflict) |
| Minimum chip revision | optional (`CONFIG_ESP32_REV_MIN`, commented out) | no restriction |
| Onboard RGB LED | not available | WS2812, GPIO38, LIN bus status indicator |
| Diesel "de-coking" / residue combustion | not included | included (diesel variant only) |
| Log level | `DEBUG` | `DEBUG` |

Use the ESP32 variant if you have a standard ESP32 (WROOM-32, DevKit etc.) without PSRAM.
Uncommenting `CONFIG_ESP32_REV_MIN: "3"` and `version: recommended` can reduce binary size on older toolchains.

Use the ESP32-S3 variant if you have an ESP32-S3 module with OctalSPI PSRAM (e.g. N16R8).
The PSRAM configuration (OCT mode, 80 MHz) is required for this module variant.
The UART pins have been moved away from GPIO16/17, which are reserved for PSRAM on S3 boards.

### Prerequisites

All configurations use `secrets.yaml` for Wi-Fi credentials and the `api` key. Create a
`secrets.yaml` in the same directory with:

```yaml
wifi_Mobile_ssid: "YourMobileSSID"
wifi_Mobile_password: "YourMobilePassword"
wifi_Home_ssid: "YourHomeSSID"
wifi_Home_password: "YourHomePassword"
api_encryption_key: "32-byte base64 key"
```

The `api` key must be a 32-byte base64 key, for example generated with `openssl rand -base64 32`.
An empty key is rejected since ESPHome 2026.9.0.

The MQTT variants need `mqtt_broker`, `mqtt_username`, `mqtt_password` and `ota_encryption_key`
instead of `api_encryption_key`, see [Home Assistant API or MQTT](#home-assistant-api-or-mqtt--choose-the-connection).

### OTA (Over-the-Air Update)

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

### Web server (optional)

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

### Minimal example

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

### ESPHome's `uart` (optional, since 1.0.56)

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

### Using a fixed version

The examples load the latest state of `main` on every compile. If you prefer to stay on a specific version, add it as
`ref` under `source`:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma
      ref: v1.1.2
```

All versions are listed under [Releases](https://github.com/havanti/esphome-truma/releases). Fixes then only arrive when
you change the version in your YAML. After an ESPHome update you may need a newer version.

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

Requires ESPHome 2026.12.2 or higher.

<details>
<summary><b>Binary sensor</b></summary>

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

</details>

<details>
<summary><b>Climate</b></summary>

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

</details>

<details>
<summary><b>Number</b></summary>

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

</details>

<details>
<summary><b>Select</b></summary>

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

</details>

<details>
<summary><b>Sensor</b></summary>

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

</details>

<details>
<summary><b>Text Sensor</b></summary>

Exposes the installed component version in the ESPHome web interface and Home Assistant.

```yaml
text_sensor:
  - platform: truma_inetbox
    name: "ESPHome Truma Version"
```

Defaults: `entity_category: diagnostic`, `icon: mdi:tag`. No further parameters required.

</details>

<details>
<summary><b>Actions</b></summary>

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

</details>

## Acknowledgements

A heartfelt thank you goes to **[Fabian Schmidt](https://github.com/Fabian-Schmidt)**, whose outstanding work on the original [esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) repository made all of this possible in the first place. This project is a fork of his work, and without his dedication and expertise none of this would exist. Thank you, Fabian!

This project also builds on the groundwork laid by the [WomoLIN project](https://github.com/muccc/WomoLIN) and [Daniel Fett's inetbox.py](https://github.com/danielfett/inetbox.py), as well as [mc0110's inetbox2mqtt](https://github.com/mc0110/inetbox2mqtt) — their protocol research, log files and documentation have been invaluable.

Thanks also to **[Marco (@magior)](https://github.com/magior)**, who contributed the support for the CP Plus C3 and tested it on his own setup (PR #30).

## Feedback & Testing

If you give this component a try, your feedback is very welcome!

Please test it with your setup and let us know how it goes — whether everything works smoothly
or you run into any issues. Feel free to open an [issue](https://github.com/havanti/esphome-truma/issues) with your findings,
bug reports, or suggestions for improvement. Every report helps make this project better for everyone.

Contributions are welcome. Please [open an issue](https://github.com/havanti/esphome-truma/issues) before submitting a PR, see [CONTRIBUTING.en.md](CONTRIBUTING.en.md).

---

## License

This project is licensed under GPL-3.0, see [LICENSE](LICENSE). It is a fork of [esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) by Fabian Schmidt (also GPL-3.0) and has been modified by havanti since March 2026. The changes are listed in the [CHANGELOG](CHANGELOG.en.md).

The `uart` component is a modified copy of the ESPHome component of the same name. Its C++ files are licensed under GPL-3.0, its Python files under the MIT license of ESPHome, see [NOTICE](components/uart/NOTICE).

## Trademark Notice

TRUMA is a registered trademark owned by Truma Gerätetechnik GmbH & Co. KG, a Putzbrunn-based entity. This project is an independent, community-driven open-source effort and is neither affiliated with, endorsed by, nor supported by Truma Gerätetechnik GmbH & Co. KG. The use of the name "Truma" in this repository is solely for the purpose of technical identification and compatibility description.

"WireGuard" and the "WireGuard" logo are registered trademarks of Jason A. Donenfeld. This project is not affiliated with the WireGuard project. The name only refers to the ESPHome component `wireguard` in the guide [Remote access via VPN](REMOTE_ACCESS.en.md), more at [wireguard.com](https://www.wireguard.com/).

## Disclaimer

Use of this project is entirely voluntary and at your own risk.

This software is provided "as is", without warranty of any kind, express or implied. The author(s) accept no liability whatsoever for any damage to persons, property, vehicles, heating appliances, or any other assets arising from the use, misuse, or inability to use this software or the configurations provided herein. This includes, but is not limited to, damage resulting from incorrect configuration, unexpected device behaviour, software bugs, or hardware failure.

Before using any automation that controls a gas or diesel heater, ensure you understand the operation of your specific device and comply with all applicable safety regulations. Always test new configurations under supervised conditions.
