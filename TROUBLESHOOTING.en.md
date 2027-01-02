# Troubleshooting — Truma iNet Box (LIN bus)

[🇩🇪 Deutsch](TROUBLESHOOTING.md) | 🇬🇧 English

This guide covers the most common problems when commissioning the heater component (`truma_inetbox`). For the physical wiring see the [troubleshooting section in the hardware guide](hardware/README.en.md#troubleshooting); for the cooler see the [sniffing guide](SNIFFING.en.md).

---

## Golden rule: always start with a serial DEBUG log

Almost every diagnosis depends on a **serial** boot log:

```yaml
logger:
  level: DEBUG
```

Connect the ESP via USB and capture ~30 seconds from power-on:

```bash
esphome logs <config>.yaml
```

**Important:** Errors that happen in `setup()` (e.g. UART initialization) only show up **in the serial log**. Logs over the API (Home Assistant add-on, `esphome logs` over the network) start after Wi-Fi is up and will only show `Component ... marked FAILED` — without the reason.

---

## Symptom overview

| Symptom | Likely cause | Section |
|---|---|---|
| CP Plus never shows the iNet Box as "green" / does not connect | Checksum, missing slave slot, or wiring | [1](#1-cp-plus-does-not-connect-never-green) |
| Log full of `Cannot update Truma` warnings | UART/LIN bus dead | [2](#2-cannot-update-truma--uart-marked-failed) |
| `Component uart marked FAILED` at startup | Bug in versions < 1.0.23 | [2](#2-cannot-update-truma--uart-marked-failed) |
| `reinstall with event queue failed` at startup | ESPHome's `uart`: UART driver not reinstalled | [2](#2-cannot-update-truma--uart-marked-failed) |
| Boot loop with `flash read err, 1000` | Warm-reset artifact, not a hardware defect | [3](#3-boot-loop-with-flash-read-err-1000) |
| Crash loop at startup (esp32dev config) | ESP32-PICO-D4: GPIO16/17 are flash pins | [4](#4-esp32-pico-d4-gpio1617-not-usable) |
| Home Assistant loses the connection / `aioesphomeapi` errors | Entity name collision | [5](#5-entity-name-collision-api-crash) |
| VPN: `Waiting for endpoint IP address to be available` without end | DDNS address with a short TTL | [6](#6-remote-access-via-vpn) |
| VPN: `Remote peer is offline`, no tunnel | Keys, port, DDNS or DS-Lite | [6](#6-remote-access-via-vpn) |
| VPN: API works, MQTT reports `esp-tls error: 0x8006` | `netmask` does not cover the home network | [6](#6-remote-access-via-vpn) |

---

## 1. CP Plus does not connect (never "green")

The three most common causes, check in this order:

### 1a. `lin_checksum` must be `VERSION_2`

`VERSION_2` (LIN 2.x enhanced) is the component default and set in all example YAMLs. With `VERSION_1` the CP Plus **discards every frame the ESP sends** — a connection will never be established. If you changed the value: change it back.

### 1b. CP Plus needs a free slave slot (re-pairing)

The CP Plus registers LIN slaves **only during its initialization**. If no working iNet Box was on the bus during the last pairing, no slot is reserved — the ESP then cannot register, no matter how correctly it transmits.

**Solution — clear the slots and re-pair** (applies especially to the **first commissioning** of the ESP32 as a LIN slave):

1. **Disconnect all devices from the CP Plus** (heater, iNet Box/ESP, …)
2. Run the CP Plus initialization → the slots are now empty
3. **Reconnect everything** (incl. the ESP with a correct `VERSION_2` configuration)
4. Run the initialization **again**

Afterwards all devices should be visible on the CP Plus — provided everything is wired correctly. Initialization only takes a few seconds and must not hang.

### 1c. Check the wiring

- A LIN transceiver (TJA1020 module, FST T151, WomoLIN v2, …) is mandatory — the ESP cannot speak LIN directly.
- The transceiver needs **12 V directly from the vehicle's electrical system** (not the ESP's 5 V).
- RJ12: LIN → **pin 3**, GND → **pin 5**. Details in the [hardware guide](hardware/README.en.md).
- UART pins: ESP32 (`esp32dev`) `tx: 17` / `rx: 16`, ESP32-**S3** `tx: 18` / `rx: 8`. Do **not** cross TX/RX between ESP and transceiver. This applies to modules that label TX/RX from the ESP's point of view. Some modules sold as T151 label them from the transceiver's point of view, there it is the other way round. How to check and a note on the 5V level in the [hardware guide](hardware/README.en.md) under step 3.

**Diagnosis via DEBUG log:** If **no LIN frames at all** arrive → wiring/pins/12 V. If frames arrive but no connection is established → checksum (1a) or slot (1b).

### 1d. If everything is correct and it still fails: CP Plus firmware

Older CP Plus firmware revisions do not support the iNet Box. A CP Plus 3.00.01 that was said not to be "iNet ready" works on the bench all the same and controls the heater like the 4.04.01. If wiring, `VERSION_2` and re-pairing are verifiably correct and initialization still never assigns a slot, the control panel firmware may be the cause. Firmware updates are only available through Truma service partners.

---

## 2. `Cannot update Truma` / UART `marked FAILED`

Persistent `Cannot update Truma` warnings mean: the app logic is running, but the LIN bus delivers nothing — usually because the UART component failed at startup.

- **Versions before 1.0.23:** bug — the UART configuration struct was created uninitialized; depending on the build, `uart_param_config()` failed and the UART component was `marked FAILED` at startup. The behavior was build-dependent (identical code could work in one build and fail in the next). **Fix: update to ≥ 1.0.23.**
- The actual error reason (`uart_param_config failed: ...`) appears **only in the serial boot log** — see the [golden rule](#golden-rule-always-start-with-a-serial-debug-log).
- **With ESPHome's `uart`** (`components: [truma_inetbox]`, default in the S3 examples since 1.1.0): if `truma_inetbox` cannot reinstall the UART driver with an event queue, the serial log shows `UART… reinstall with event queue failed` and `truma_inetbox` is `marked FAILED`. Fix: add `uart` back to the list (`components: [truma_inetbox, uart]`) and open an issue with the serial log.
- `setup() finished successfully!` in the log does **not** rule out a dead UART.

---

## 3. Boot loop with `flash read err, 1000`

Looks dramatic, but is usually **not a defective flash** and not a power problem: the message is an artifact of rapid warm resets (e.g. watchdog resets after a crash in `setup()`).

**Procedure:** Power-cycle the ESP and capture a **cold power-on** over serial — that shows the real error. Read the complete raw log, don't just grep for keywords. If `esphome upload`/esptool flashes and verifies without errors, the flash is healthy — then the error is in setup (e.g. a pin conflict, see below).

---

## 4. ESP32-PICO-D4: GPIO16/17 not usable

On the **ESP32-PICO-D4**, GPIO16/17 are internally wired to the embedded flash. The default UART pins of the `esp32dev` examples (`tx: 17` / `rx: 16`) cause a crash loop in `setup()` on this chip.

**Solution:** Use a board with a **WROOM-32 module without PSRAM** (GPIO16/17 free). On the WROVER the PSRAM uses GPIO16/17, choose other pins for the LIN bus there. Alternatively switch to an ESP32-S3 (`tx: 18` / `rx: 8`).

---

## 5. Entity name collision (API crash)

A `sensor:` and a `number:`/`select:` with an **identical name** produce the same hash key — `aioesphomeapi` (Home Assistant) crashes on connect.

**Solution:** Name sensor readbacks with the suffix `Status` (e.g. `Target Room Temperature Status`), as done in the example YAMLs since version 1.0.11.

---

## 6. Remote access via VPN

Applies to the ESPHome component `wireguard`, see [Remote access via VPN](REMOTE_ACCESS.en.md). Most messages only appear in the log with `logger: level: DEBUG`. With `logs: wireguard: INFO` set they are missing.

| Message in the log | Cause | Fix |
|---|---|---|
| `Waiting for system time to be synchronized` | The time is still missing. The tunnel only starts with a valid time. | Add an `sntp` source under `time:` and set it as `time_id` under `wireguard:`. The first 60 seconds or so after start-up are normal. |
| `Waiting for endpoint IP address to be available`, every few seconds without end | The DDNS address has a short TTL and has already expired by the next attempt. | Add `update_interval: 2s` under `wireguard:`. |
| `Remote peer is offline` although the time is there | The router at home does not answer. | Compare the keys, `peer_endpoint` and `peer_port` with the `.conf`. Check that the line at home has a public IPv4. With DS-Lite it usually does not work. |
| `Remote peer is online`, but Home Assistant cannot reach the ESP | The vehicle and home use the same network, or Home Assistant does not know the tunnel IP. | Use different networks. Enter the tunnel IP as host in Home Assistant. If the tunnel IP is in the home network, some routers need proxy ARP. |
| MQTT: `Error transport connect`, `esp-tls error: 0x8006`, but the API works | The connection to the broker bypasses the tunnel. | Choose the `netmask` so that it includes the home network, see [The right netmask](REMOTE_ACCESS.en.md#the-right-netmask). |

---

## Checklist before opening an issue

If nothing helps: [report a bug](https://github.com/havanti/esphome-truma/issues/new/choose) — with this information it goes fastest:

- [ ] Component version (release tag, e.g. `v1.0.23`) and ESPHome version
- [ ] Board (exact module: WROOM / WROVER / PICO-D4 / S3)
- [ ] CP Plus model and software version (printed on the CP Plus circuit board, usually on a sticker)
- [ ] The YAML you use (secrets removed) — ideally an unmodified example
- [ ] **Serial** DEBUG boot log from power-on (~30 s)
