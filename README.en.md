# <img src="img/logo.svg" width="48" align="top" alt=""> esphome-truma

<p>
  <a href="https://github.com/havanti/esphome-truma/releases"><img src="https://img.shields.io/github/v/release/havanti/esphome-truma?style=for-the-badge&color=blue" height="36" alt="Release"></a>
  <a href="https://github.com/havanti/esphome-truma"><img src="https://img.shields.io/github/stars/havanti/esphome-truma?style=for-the-badge&color=yellow" height="36" alt="Stars"></a>
  <a href="https://esphome.io"><img src="https://img.shields.io/badge/ESPHome-%E2%89%A52026.12.3-blue?style=for-the-badge" height="36" alt="ESPHome ≥ 2026.12.3"></a>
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
> **New in 1.1.7:** The clock is now set on a CP Plus C3 as well. A CP Plus 3.00.01 that was said not to be "iNet ready" was tested in full on the bench. It controls the heater like the 4.04.01.
>
> **New in 1.1.6:** If the CP Plus rejects a command, the next command is no longer lost.

<p align="center">
  <img src="img/havanti_en.webp" width="1000" alt="Home Assistant via the native API or an MQTT broker (Node-RED, ioBroker, openHAB) connected to an ESP32 or ESP32-S3, which talks LIN to the CP Plus (Combi, Aventa) and Bluetooth LE to the Cooler (C44, C69 DZ, C96 DZ) and tire pressure sensors">
</p>

## Create your configuration

Pick your devices and functions, download the finished YAML and a matching empty `secrets.yaml`. No YAML knowledge and
no sign-up needed. The page does not ask for MAC addresses, IP addresses or passwords.

<p align="center">
  <a href="https://havanti.github.io/esphome-truma/?lang=en"><img src="https://img.shields.io/badge/Open_configurator-0b5cad?style=for-the-badge" height="44" alt="Open configurator"></a>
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

> **For heater and air conditioner an ESP32-S3 with octal PSRAM (N8R8 or N16R8) is strongly recommended.** Development
> and testing are done on it. Without octal PSRAM the S3 examples do not boot. Aventa, de-coking and tire pressure are only available as S3 examples. [Comparison](CONFIGURATION.en.md#choose-the-hardware-variant)

The cooler examples are meant for a separate ESP32 such as the M5Stack Atom Lite.

API for Home Assistant, MQTT for Node-RED, ioBroker, openHAB or an existing broker.

## Quick start

The [configurator](https://havanti.github.io/esphome-truma/?lang=en) replaces step 2 and creates the files for
3 and 4. Enter the key, credentials and MAC addresses in `secrets.yaml` yourself, then continue with step 5.
Without the configurator:

1. **Build the hardware** → [wiring & parts list](hardware/README.en.md)
2. **Pick an example** → choose the right YAML from the table above, for heater and air conditioner preferably the one
   for the ESP32-S3: [differences and pins](CONFIGURATION.en.md#choose-the-hardware-variant)
3. **Create `secrets.yaml`** in the same directory as the YAML:

   ```yaml
   wifi_Mobile_ssid: "YourMobileSSID"
   wifi_Mobile_password: "YourMobilePassword"
   wifi_Home_ssid: "YourHomeSSID"
   wifi_Home_password: "YourHomePassword"
   api_encryption_key: "32-byte base64 key"
   ```

   Generate the `api` key for example with `openssl rand -base64 32`. An empty key is rejected since ESPHome 2026.9.0.
   The MQTT variants need `mqtt_broker`, `mqtt_username`, `mqtt_password` and `ota_encryption_key` instead of
   `api_encryption_key`, see [Switching to MQTT](CONFIGURATION.en.md#switching-to-mqtt).
4. **Enter the MAC addresses**, otherwise ESPHome aborts at the placeholder `XX:XX:XX:XX:XX:XX`:
   - ESP32-S3 gas and diesel: the four tire pressure sensors. Without sensors delete the whole `on_ble_advertise:` block.
   - Cooler: the MAC address of the cooler
5. **Flash** → `esphome run your-config.yaml`, via USB the first time, over Wi-Fi after that
6. **Connect** → For heater and air conditioner
   [re-pair the CP Plus](TROUBLESHOOTING.en.md#1b-cp-plus-needs-a-free-slave-slot-re-pairing). Home Assistant finds the
   device and asks for the `api` key. Via MQTT, discovery creates the entities.

Commissioning problems? → [Troubleshooting guide (TROUBLESHOOTING.en.md)](TROUBLESHOOTING.en.md)

## Compatibility

Requires ESPHome >= 2026.12.3. All Combi models with output and fuel are listed in the
[model overview](CONFIGURATION.en.md#supported-models).

> **Compatibility note:** Developed and tested with a Truma Combi 6DE (2018 model year, Eberspächer burner). Whether other models — in particular newer diesel generations with a burner developed by Truma themselves (without Eberspächer) — are also compatible has not been verified. Feedback on this is very welcome — please open an [issue](https://github.com/havanti/esphome-truma/issues).

> **CP Plus:** Tested on the bench with a CP Plus 4.04.01 and a CP Plus 3.00.01. The 3.00.01 was said not to be "iNet ready". On the bench it ran all heater functions, checked via the API and a selection of them via MQTT: room temperature, hot water, energy mix, fan mode, timer and clock. Side by side with the 4.04.01 it accepted the same commands and passed the same values on to the heater. It reports less back: the timer state and the clock do not reach Home Assistant, so the timer switch stays "off". An energy mix changed while the heater is off only shows up once heating or hot water is running again. Since 1.0.42 the older CP Plus C3 works as well, tested by Marco on a C3.00.00 with Combi 6 Gas (issue #29), including the fan mode select Eco/High. Since 1.1.7 the component sets the clock on a C3 as well, confirmed on the bench with the 3.00.01, not yet on the C3.00.00.

## Home Assistant API or MQTT — choose the connection

If you only use Home Assistant, stay with the API. MQTT is worth it if Node-RED, ioBroker or openHAB should read or
switch as well, or if you already run a broker. Every example has an MQTT variant with `_MQTT_` in the file name.
MQTT has been tested on the bench with a CP Plus, not yet confirmed in a vehicle.

- [Comparison, switching and topics](CONFIGURATION.en.md#home-assistant-api-or-mqtt)
- [Without Home Assistant in the vehicle](CONFIGURATION.en.md#without-home-assistant-in-the-vehicle), broker in the vehicle,
  at home or on the internet
- [Remote access via VPN](REMOTE_ACCESS.en.md) if Home Assistant or the broker is at home

## Features

| Feature | Content |
|:---|:---|
| [Aventa Gen 2](FEATURES.en.md#aventa-gen-2) | modes, fan, CP Plus AUTO, light |
| [Cooler C series](FEATURES.en.md#cooler-c-series) | models, setup, features |
| [Diesel de-coking](FEATURES.en.md#diesel-de-coking) | 45-minute cycle, buttons in Home Assistant, remaining time (ESP32-S3 only) |
| [Fine-tuning, monitoring, stability](FEATURES.en.md#fine-tuning-monitoring-stability) | Wi-Fi, diagnostic sensors, bus capture |
| [Status LED (ESP32-S3)](FEATURES.en.md#status-led-esp32-s3) | CP Plus link and sent commands on the onboard LED |
| [Tire pressure (TPMS)](FEATURES.en.md#tire-pressure-tpms) | four sensors via BLE |

## Your own configuration

- [Minimal example](CONFIGURATION.en.md#minimal-example)
- [ESPHome components](CONFIGURATION.en.md#esphome-components), all entities and actions
- [ESPHome's `uart`](CONFIGURATION.en.md#esphomes-uart-optional-since-1056) or the bundled one
- [OTA](CONFIGURATION.en.md#ota-over-the-air-update), updates over Wi-Fi
- [Web server](CONFIGURATION.en.md#web-server-optional), switched off in the examples. Without a password anyone on the
  same Wi-Fi can switch the devices.

## Using a fixed version

The examples load the latest state of `main` on every compile. If you prefer to stay on a specific version, add it as
`ref` under `source`:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/havanti/esphome-truma
      ref: v1.1.2
    components: [truma_inetbox]   # keep as in your example
```

All versions are listed under [Releases](https://github.com/havanti/esphome-truma/releases). Fixes then only arrive when
you change the version in your YAML. After an ESPHome update you may need a newer version.
Before 1.0.56, heater and air conditioner need `components: [truma_inetbox, uart]`.

## Acknowledgements

A heartfelt thank you goes to **[Fabian Schmidt](https://github.com/Fabian-Schmidt)**, whose outstanding work on the original [esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) repository made all of this possible in the first place. This project is a fork of his work, and without his dedication and expertise none of this would exist. Thank you, Fabian!

This project also builds on the groundwork laid by the [WomoLIN project](https://github.com/muccc/WomoLIN) and [Daniel Fett's inetbox.py](https://github.com/danielfett/inetbox.py), as well as [mc0110's inetbox2mqtt](https://github.com/mc0110/inetbox2mqtt) — their protocol research, log files and documentation have been invaluable.

Thanks also to **[Marco (@magior)](https://github.com/magior)**, who contributed the support for the CP Plus C3 and tested it on his own setup (PR #30).

## Feedback & Testing

If you give this component a try, your feedback is very welcome!

Please test it with your setup and let us know how it goes — whether everything works smoothly
or you run into any issues. Feel free to open an [issue](https://github.com/havanti/esphome-truma/issues) with your findings,
bug reports, or suggestions for improvement. Every report helps make this project better for everyone.

Please ask questions about installation, compatibility or configuration in [Discussions](https://github.com/havanti/esphome-truma/discussions/categories/q-a).

Contributions are welcome. Please [open an issue](https://github.com/havanti/esphome-truma/issues) for them, see [CONTRIBUTING.en.md](CONTRIBUTING.en.md).

---

## License

This project is licensed under GPL-3.0, see [LICENSE](LICENSE). It is a fork of [esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) by Fabian Schmidt (also GPL-3.0) and has been modified by Havanti since March 2026. The changes are listed in the [CHANGELOG](CHANGELOG.en.md).

The `uart` component is a modified copy of the ESPHome component of the same name. Its C++ files are licensed under GPL-3.0, its Python files under the MIT license of ESPHome, see [NOTICE](components/uart/NOTICE).

An additional term under section 7(b) of the GPL-3.0 applies to the GPL parts written by Havanti: anyone who passes them on, modified or not, must preserve the notice "Based on esphome-truma by Havanti" with a link to this repository, see [NOTICE](NOTICE).

## Trademark Notice

TRUMA is a registered trademark owned by Truma Gerätetechnik GmbH & Co. KG, a Putzbrunn-based entity. This project is an independent, community-driven open-source effort and is neither affiliated with, endorsed by, nor supported by Truma Gerätetechnik GmbH & Co. KG. The use of the name "Truma" in this repository is solely for the purpose of technical identification and compatibility description.

"WireGuard" and the "WireGuard" logo are registered trademarks of Jason A. Donenfeld. This project is not affiliated with the WireGuard project. The name only refers to the ESPHome component `wireguard` in the guide [Remote access via VPN](REMOTE_ACCESS.en.md), more at [wireguard.com](https://www.wireguard.com/).

## Disclaimer

Use of this project is entirely voluntary and at your own risk.

This software is provided "as is", without warranty of any kind, express or implied. The author(s) accept no liability whatsoever for any damage to persons, property, vehicles, heating appliances, or any other assets arising from the use, misuse, or inability to use this software or the configurations provided herein. This includes, but is not limited to, damage resulting from incorrect configuration, unexpected device behaviour, software bugs, or hardware failure.

Before using any automation that controls a gas or diesel heater, ensure you understand the operation of your specific device and comply with all applicable safety regulations. Always test new configurations under supervised conditions.
