// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include <atomic>

#include "LinBusProtocol.h"
#include "TrumaStructs.h"
#include "TrumaiNetBoxAppAirconAuto.h"
#include "TrumaiNetBoxAppAirconManual.h"
#include "TrumaiNetBoxAppClock.h"
#include "TrumaiNetBoxAppConfig.h"
#include "TrumaiNetBoxAppHeater.h"
#include "TrumaiNetBoxAppTimer.h"

#ifdef USE_TIME
#include "esphome/components/time/real_time_clock.h"
#endif  // USE_TIME

namespace esphome {
namespace truma_inetbox {

static constexpr uint8_t LIN_PID_TRUMA_INET_BOX = 0x18;

class TrumaiNetBoxApp : public LinBusProtocol {
 public:
  TrumaiNetBoxApp();
  void update() override;

  const std::array<uint8_t, 4> lin_identifier() override;
  void lin_heartbeat() override;
  void lin_reset_device() override;

  TRUMA_DEVICE get_heater_device() const { return this->heater_device_.load(std::memory_order_relaxed); }
  TRUMA_DEVICE get_aircon_device() const { return this->aircon_device_.load(std::memory_order_relaxed); }
  // Software major of the CP-Plus (device 0 of the device list), 0 until known. C3.00.00 reports 0x03.
  uint8_t get_cpplus_software_major() const { return this->cpplus_software_major_.load(std::memory_order_relaxed); }

  TrumaiNetBoxAppAirconAuto *get_aircon_auto() { return &this->airconAuto_; }
  TrumaiNetBoxAppAirconManual *get_aircon_manual() { return &this->airconManual_; }
  TrumaiNetBoxAppClock *get_clock() { return &this->clock_; }
  TrumaiNetBoxAppConfig *get_config() { return &this->config_; }
  TrumaiNetBoxAppHeater *get_heater() { return &this->heater_; }
  TrumaiNetBoxAppTimer *get_timer() { return &this->timer_; }

  uint32_t get_last_cp_plus_request() { return this->device_registered_.load(std::memory_order_relaxed); }

  // Experimental: raw bytes 0 and 1 of LIN PID 0x22 (Combi 4 bus only, issue #25).
  // Callback runs in the main loop and only when one of the two bytes changed.
  void add_on_status_2_callback(std::function<void(uint8_t byte0, uint8_t byte1)> callback) {
    this->status_2_callback_.add(std::move(callback));
  }

  // Read-only: high nibble of LIN PID 0x20 byte 5 (0 off, 1-10 vent level, 11 Eco, 13 High; issue #25).
  // Callback runs in the main loop and only when the value changed.
  void add_on_vent_mode_callback(std::function<void(uint8_t vent_mode)> callback) {
    this->vent_mode_callback_.add(std::move(callback));
  }

  // Experimental: flag byte 1 of LIN PID 0x16 (Combi D legacy protocol only), bit 1 = 230 V present.
  // Frames with the idle temperature sentinel are skipped. Callback runs in the main loop on change.
  void add_on_heater_flags_callback(std::function<void(uint8_t flags)> callback) {
    this->heater_flags_callback_.add(std::move(callback));
  }

  // LIN event task: the heater sent its wake-up values in PID 0x16 (Combi 6 H5.00.00, 31.1/46.2 °C) within the last
  // seconds.
  bool heater_wake_up_values_recent() const;

#ifdef USE_TIME
  void set_time(time::RealTimeClock *time) { time_ = time; }
  time::RealTimeClock *get_time() const { return time_; }
#endif  // USE_TIME

 protected:
  // Truma CP Plus needs init (reset). This device is not registered.
  // Accessed from both the UART ISR/task and the main loop — must be atomic.
  std::atomic<uint32_t> device_registered_{0};
  // micros() when BA last carried the init request; 0 = not sent since the last reset.
  std::atomic<uint32_t> init_request_sent_{0};
  std::atomic<uint32_t> init_received_{0};
  uint8_t message_counter = 1;

  // Truma heater connected to CP Plus.
  // Written from lin_event_task, read from main loop — must be atomic.
  std::atomic<TRUMA_DEVICE> heater_device_{TRUMA_DEVICE::UNKNOWN};
  std::atomic<TRUMA_DEVICE> aircon_device_{TRUMA_DEVICE::UNKNOWN};
  std::atomic<uint8_t> cpplus_software_major_{0};

  TrumaiNetBoxAppAirconAuto airconAuto_;
  TrumaiNetBoxAppAirconManual airconManual_;
  TrumaiNetBoxAppClock clock_;
  TrumaiNetBoxAppConfig config_;
  TrumaiNetBoxAppHeater heater_;
  TrumaiNetBoxAppTimer timer_;

  // PID 0x22 bytes 0 (low) and 1 (high). Written from lin_event_task, read from main loop.
  std::atomic<uint16_t> status_2_raw_{0};
  std::atomic<bool> status_2_updated_{false};
  // Main loop only.
  bool status_2_published_{false};
  uint16_t status_2_last_published_{0};
  CallbackManager<void(uint8_t, uint8_t)> status_2_callback_{};

  // PID 0x20 vent mode. Written from lin_event_task, read from main loop.
  std::atomic<uint8_t> vent_mode_raw_{0};
  std::atomic<bool> vent_mode_updated_{false};
  // Main loop only.
  bool vent_mode_published_{false};
  uint8_t vent_mode_last_published_{0};
  CallbackManager<void(uint8_t)> vent_mode_callback_{};

  // PID 0x16 flag byte. Written from lin_event_task, read from main loop.
  std::atomic<uint8_t> heater_flags_raw_{0};
  std::atomic<bool> heater_flags_updated_{false};
  // Main loop only.
  bool heater_flags_published_{false};
  uint8_t heater_flags_last_published_{0};
  CallbackManager<void(uint8_t)> heater_flags_callback_{};
  // millis() of the last PID 0x16 with the heater wake-up values. LIN event task only.
  uint32_t heater_wake_up_values_ms_{0};
  bool heater_wake_up_values_seen_{false};

#ifdef USE_TIME
  time::RealTimeClock *time_ = nullptr;

  // Mark if the initial clock sync was done.
  bool update_status_clock_done = false;
  // Automatic clock sync attempts and the time of the last one (main loop only).
  uint8_t clock_sync_attempts_{0};
  uint32_t clock_sync_last_attempt_{0};
#endif  // USE_TIME

  bool answer_lin_order_(const uint8_t pid) override;
  void lin_message_received_(const uint8_t pid, const uint8_t *message, uint8_t length) override;
  void publish_status_2_();
  void publish_vent_mode_();
  void publish_heater_flags_();

  uint8_t lin_read_field_by_identifier_(uint8_t identifier, std::array<uint8_t, 5> *response) override;
  const uint8_t *lin_multiframe_received(const uint8_t *message, const uint8_t message_len,
                                          uint8_t *return_len) override;

  bool has_update_to_submit_();
};

}  // namespace truma_inetbox
}  // namespace esphome