// SPDX-License-Identifier: GPL-3.0-only
// Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#ifdef USE_ESP32_FRAMEWORK_ESP_IDF

#include <atomic>

#include "esphome/core/component.h"
#include "esphome/core/helpers.h"
#include "esphome/components/ble_client/ble_client.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/climate/climate.h"
#include "esphome/components/switch/switch.h"

namespace esphome {
namespace truma_cooler {

// ===========================================================================
// Shared protocol constants (identical across all Truma Cooler models)
// ===========================================================================
// Service UUID: 0xFFF0. Write characteristic Handle 0x0012, Notify Handle 0x0015.
// All frames are 16 bytes, header 0xAA 0xC1, checksum = (sum(byte[0..14]) + 1) % 256.
//
// Command frame (host -> device), 0xAA 0xC1 0xF1 ...:
//   [3]  0x01 = power ON (global; no per-zone power exists)
//   [4]  0x01 = turbo (C44 only, device must already be ON)
//   [7]  Zone 1 setpoint (signed int8, °C)
//   [8]  Zone 2 setpoint (signed int8, °C) — C69 only
//   [9]  Zone selector for setpoint writes: 0x01 = zone 1, 0x02 = zone 2
//
// Status notify (device -> host), 0xAA 0xC1 0xF2 ...:
//   Byte-level meaning differs per model — decoded in the model subclass.

// GATT handles — hardcoded from HCI snoop / GATT attribute table.
// The CCCD (0x0016) is written by BLEClientBase after register_for_notify().
static constexpr uint16_t WRITE_HANDLE = 0x0012;
static constexpr uint16_t NOTIFY_HANDLE = 0x0015;

// Setpoint range supported by the device (also exposed via climate traits).
static constexpr float SETPOINT_MIN_C = -22.0f;
static constexpr float SETPOINT_MAX_C = 10.0f;
static constexpr float SETPOINT_STEP_C = 1.0f;
// C44 and C69 report the interior temperature in whole degrees.
static constexpr float CURRENT_TEMPERATURE_STEP_C = 1.0f;

// Protocol frame layout.
static constexpr uint8_t FRAME_LEN = 16;
static constexpr uint8_t HEADER_B0 = 0xAA;
static constexpr uint8_t HEADER_B1 = 0xC1;
static constexpr uint8_t RESPONSE_TYPE = 0xF2;
static constexpr uint8_t COMMAND_TYPE = 0xF1;
// Status notify byte offsets; what each byte means is model-specific, see truma_cooler_c44.h / _c69.h.
static constexpr uint8_t STATUS_DEVICE_STATE = 4;
static constexpr uint8_t STATUS_COMPRESSOR_STATE = 5;
static constexpr uint8_t STATUS_ZONE1_TEMPERATURE = 6;
static constexpr uint8_t STATUS_ZONE1_SETPOINT = 7;
static constexpr uint8_t STATUS_ZONE2_TEMPERATURE = 8;
static constexpr uint8_t STATUS_ZONE2_SETPOINT = 9;
static constexpr uint8_t STATUS_C44_AMBIENT = 11;

// Setpoint-write zone selector (command byte [9]).
static constexpr uint8_t ZONE1_SELECT = 0x01;
static constexpr uint8_t ZONE2_SELECT = 0x02;

// Polling cadence. The device only sends a status notification in reply to a poll
// (seen on a C44: no unsolicited notifications), so this sets the update rate.
static constexpr uint32_t POLL_INTERVAL_MS = 10000;
// Delay of the extra poll after a command or connect, so HA sees the result quickly.
static constexpr uint32_t POLL_FOLLOWUP_MS = 1000;

class TrumaCoolerClimate;

// ===========================================================================
// TrumaCooler — shared base: BLE plumbing, framing, power control.
// Model-specific status decoding and entity wiring live in the C44/C69
// subclasses (truma_cooler_c44.*, truma_cooler_c69.*).
// ===========================================================================
class TrumaCooler : public Component, public ble_client::BLEClientNode {
 public:
  void setup() override;
  void loop() override;
  void dump_config() override;

  void gattc_event_handler(esp_gattc_cb_event_t event, esp_gatt_if_t gattc_if,
                           esp_ble_gattc_cb_param_t *param) override;

  // Shared entity setters (present on both models).
  void set_connected_sensor(binary_sensor::BinarySensor *s) { connected_sensor_ = s; }
  void set_device_on_sensor(binary_sensor::BinarySensor *s) { device_on_sensor_ = s; }
  void set_compressor_running_sensor(binary_sensor::BinarySensor *s) { compressor_running_sensor_ = s; }
  // Optional master power switch — mirrors the global device power state.
  void set_power_switch(switch_::Switch *s) { power_switch_ = s; }

  // Control API (called by the climate / switch entities).
  // Returns false when not connected; the power state is then left unchanged.
  bool set_mode(bool on);
  bool is_device_on() const { return device_is_on_.load(); }
  // False when nothing went out (not connected or write failed).
  virtual bool set_zone_setpoint(uint8_t zone, float temp_celsius) = 0;
  // Returns false when the command was not sent. No-op by default; C44 overrides.
  virtual bool set_turbo(bool state) { return false; }

  void send_poll();
  bool send_command(const uint8_t *cmd, size_t len);
  bool can_send() const { return connected_.load() && write_handle_.load() != 0; }

 protected:
  // Model hooks.
  virtual const char *model_name_() const = 0;
  virtual void handle_status_(const uint8_t *data) = 0;  // frame already validated
  virtual void reset_entities_() = 0;                    // baseline on (dis)connect
  virtual void apply_restored_states_() {}               // restore climate(s) from flash
  virtual void post_power_(bool on) {}                   // e.g. C44 turbo auto-reset
  virtual void on_disconnect_cleanup_() {}               // e.g. C44 cancel turbo timeout

  void parse_notification_(const uint8_t *data, uint16_t len);
  // Build and send an 0xF1 setpoint frame with the given payload bytes.
  bool send_setpoint_frame_(uint8_t byte7, uint8_t byte8, uint8_t zone_select);
  static uint8_t calculate_checksum_(const uint8_t *data, size_t len);

  binary_sensor::BinarySensor *connected_sensor_{nullptr};
  binary_sensor::BinarySensor *device_on_sensor_{nullptr};
  binary_sensor::BinarySensor *compressor_running_sensor_{nullptr};
  switch_::Switch *power_switch_{nullptr};

  // Written from BT task (gattc_event_handler), read from app task (loop/send_command).
  // std::atomic for cross-task safety — `volatile` does not guarantee atomicity.
  std::atomic<uint16_t> write_handle_{0};
  std::atomic<bool> connected_{false};
  std::atomic<bool> poll_enabled_{false};
  std::atomic<bool> device_is_on_{false};
  std::atomic<uint32_t> last_poll_{0};
  // Makes loop() send the next poll `delay_ms` from now.
  void schedule_poll_(uint32_t delay_ms) { last_poll_.store(millis() - POLL_INTERVAL_MS + delay_ms); }
};

// Zone-aware climate. zone_ = 0 for the single-zone C44, 1 / 2 for the C69 zones.
class TrumaCoolerClimate : public climate::Climate, public Parented<TrumaCooler> {
 public:
  void set_zone(uint8_t zone) { zone_ = zone; }
  // When false, power is owned by an external master switch: the climate exposes
  // COOL only (no OFF mode) and never toggles power — it only writes the setpoint.
  void set_manages_power(bool v) { manages_power_ = v; }
  climate::ClimateTraits traits() override;
  void control(const climate::ClimateCall &call) override;
  // Restore last persisted mode/setpoint from flash so HA sees a stable entity
  // before the first BLE notification arrives after reboot.
  void apply_restored_state();

 protected:
  uint8_t zone_{0};
  bool manages_power_{true};
};

// Turbo switch (C44 only) — write_state drives set_turbo.
class TrumaCoolerSwitch : public switch_::Switch, public Parented<TrumaCooler> {
 protected:
  void write_state(bool state) override;
};

// Master power switch (C69) — global on/off; write_state drives set_mode.
class TrumaCoolerPowerSwitch : public switch_::Switch, public Parented<TrumaCooler> {
 protected:
  void write_state(bool state) override;
};

}  // namespace truma_cooler
}  // namespace esphome

#endif  // USE_ESP32_FRAMEWORK_ESP_IDF
