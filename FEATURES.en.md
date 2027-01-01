# Features

[🇩🇪 Deutsch](FEATURES.md) | 🇬🇧 English

This fork extends the original component with several features developed during daily use in a motorhome with a Truma Combi 6DE and an ESP32-S3 board. The full working configuration is provided in [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml).

## Diesel de-coking

When a Truma Combi is operated on diesel for extended periods, carbon deposits can build up on and in the burner fleece (sintered stainless steel) and on the glow plug screen. Recommended maintenance:

- Run a monthly de-coking cycle (automated by this configuration, see below).
- Use the highest quality diesel fuel available, or add a cetane-boosting additive to the tank — a higher cetane number leads to cleaner combustion and reduces deposit buildup.

The built-in `script_diesel_decoking` automates this procedure:

1. Switches the energy mix to Diesel
2. Sets the room heater to 30 °C / HIGH mode for 45 minutes
3. Shuts the heater off afterwards, repeating this until the CP Plus confirms it, even if the ESP32 restarts during the 45 minutes
4. After shutdown, the Truma Combi automatically initiates a post-glow cycle of the glow plug to burn off any residues on the glow plug screen — this is handled internally by the Truma Combi itself and is unrelated to the de-coking script
5. (open doors and windows ;-) )

Two buttons are exposed in Home Assistant:

| Button | Function |
|---|---|
| Start Diesel De-coking | Starts the 45-minute de-coking cycle |
| Abort Diesel De-coking | Aborts the cycle and turns off the heater |

A template sensor (Diesel De-coking Remaining Time, unit: min) counts down the remaining time and is visible in the Home Assistant dashboard and, if enabled, in the web UI.

## Aventa Gen 2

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

## Cooler C series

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

### Features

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
- **Web portal (optional)** — local UI on port 80 (ESPHome Web Server v3), no Home Assistant required; off in the examples, see [Web server (optional)](CONFIGURATION.en.md#web-server-optional)
- **ESP restart** — button to restart the ESP from Home Assistant

### Requirements

- **Microcontroller**: ESP32 with BLE, e.g. M5Stack Atom Lite (as in the examples)
- **Framework**: ESP-IDF (mandatory for BLE Secure Connections / Bonding — Arduino is not supported)
- **ESPHome**: for the minimum version see the [README](README.en.md#compatibility)
- **MAC address** of the cooler — look up once via nRF Connect or the Truma app (unpair from app afterwards: only one BT connection allowed)

> **Recommendation:** If you only have the Truma Cooler without a heater or air conditioner, consider running it on a dedicated **M5Stack Atom Lite**. It's compact, affordable, and supports ESP-IDF — a standalone BLE node just for the cooler. The M5Stack Atom also works excellently as an [ESPHome Bluetooth Proxy](https://esphome.io/components/bluetooth_proxy/), making additional BLE devices accessible via Home Assistant — no extra hardware needed. The proxy needs the API; with the MQTT examples it is not available.

Complete example configurations: [`ESP32_truma_cooler_example.yaml`](ESP32_truma_cooler_example.yaml) (C44) and [`ESP32_truma_cooler_C69_example.yaml`](ESP32_truma_cooler_C69_example.yaml) (C69), via MQTT: [`ESP32_truma_cooler_MQTT_example.yaml`](ESP32_truma_cooler_MQTT_example.yaml) and [`ESP32_truma_cooler_C69_MQTT_example.yaml`](ESP32_truma_cooler_C69_MQTT_example.yaml).

## Tire pressure (TPMS)

The ESP32 doubles as a Bluetooth Low Energy (BLE) receiver for aftermarket TPMS sensors, eliminating the need for a separate gateway. Four sensors are monitored simultaneously (FL, FR, RR, RL), each reporting:

- Tire pressure in bar
- Tire temperature in °C
- Sensor battery voltage in V

The integration uses `esp32_ble_tracker` with passive scanning and parses the manufacturer-specific advertisement payload directly in a C++ lambda. All twelve sensor entities appear automatically in Home Assistant.

To adapt this for your own sensors, replace the four MAC addresses in the `on_ble_advertise` blocks with those of your TPMS sensors. The payload decoding logic (pressure offset, scaling) may need adjustment depending on your sensor brand.

> Note: BLE scanning and the Truma LIN bus operate in parallel on the same chip. On an ESP32-S3 with OctalSPI PSRAM the BLE stack can be offloaded to PSRAM, which significantly reduces the risk of memory conflicts. The provided PSRAM `sdkconfig_options` in `ESP32-S3_truma_6DE_Diesel_example.yaml` are already configured for this.

> **Modular TPMS variant:** [@kamahat](https://github.com/kamahat) has extracted the TPMS logic into a standalone `tpms.yaml` package and a C++ helper function. If you prefer a cleanly separated package structure, check out his [fork](https://github.com/kamahat/esphome-truma).

Example configuration: [`ESP32-S3_truma_6DE_Diesel_example.yaml`](ESP32-S3_truma_6DE_Diesel_example.yaml)

## Status LED (ESP32-S3)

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

**Note on the 90-second timeout:** The `CP_PLUS_CONNECTED` sensor turns on once the CP Plus has addressed the box for the first time after the ESP started. It reports `false` only 90 seconds after the last valid LIN packet, whichever device it was for. So it shows that the CP Plus is active on the bus, not whether the box is still registered there. If the CP Plus is physically disconnected, the LED therefore stays green for up to 90 seconds — the sensor is designed this way so that brief interruptions do not count as a disconnect.

The implementation uses two ESPHome globals (`led_color`, `led_ticks`) and a 100 ms interval as LED driver, so that other intervals (alive indication) and switch actions (TX commands) can control the LED simply by setting these variables.

## Fine-tuning, monitoring, stability

The example configuration includes a number of settings proven in daily use that are not part of the [minimal example](CONFIGURATION.en.md#minimal-example):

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

Optional web UI — A local web server on port 80 (ESPHome Web Server v3) with `include_internal: true` shows all entities including internal diagnostics directly in the browser, without Home Assistant. It is off in the examples, for the risks see [Web server (optional)](CONFIGURATION.en.md#web-server-optional).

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
