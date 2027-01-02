// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaiNetBoxApp.h"
#include "TrumaStatusFrameBuilder.h"
#include "esphome/core/log.h"
#include "esphome/core/helpers.h"
#include "helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.TrumaiNetBoxApp";

static constexpr uint32_t CLOCK_SYNC_DELAY_US = 30 * 1000 * 1000;   // 30 seconds after init before syncing time
// A failed automatic clock sync (time not valid yet, CP Plus software unknown) is tried again every 60 s, at
// most 5 times in total.
static constexpr uint32_t CLOCK_SYNC_RETRY_US = 60 * 1000 * 1000;
static constexpr uint8_t CLOCK_SYNC_MAX_ATTEMPTS = 5;
// Read-by-Identifier (SID B2) answers of the original iNet Box.
static constexpr uint8_t RBI_PRODUCT_IDENTIFICATION = 0x00;  // supplier, function, variant
static constexpr uint8_t RBI_PRODUCT_VARIANT = 0x00;
static constexpr uint8_t RBI_SOFTWARE_VERSION = 0x20;        // shown in the CP Plus device list as T2.02.00
static constexpr std::array<uint8_t, 3> RBI_SOFTWARE_VERSION_ANSWER = {0x02, 0x02, 0x00};
static constexpr uint8_t RBI_IDENTIFIER_22 = 0x22;           // unknown usage, asked by C4 panels; init fails if missing
static constexpr std::array<uint8_t, 3> RBI_IDENTIFIER_22_ANSWER = {0x03, 0x07, 0x00};
// 20 seconds before retrying the init request: on a CP Plus C3 the device lists and status buffers it triggers take
// ~13 s.
static constexpr uint32_t INIT_RETRY_DELAY_US = 20 * 1000 * 1000;
static constexpr uint8_t STATUS_2_MIN_LENGTH = 2;                   // PID 0x22: only bytes 0 and 1 are exposed
static constexpr uint8_t COMMAND_STATUS_VENT_BYTE = 5;              // PID 0x20: vent mode in the high nibble
static constexpr uint8_t VENT_MODE_SHIFT = 4;
// PID 0x16 (Combi D legacy protocol): byte 1 flags, bytes 2-3 room temperature (LE, Kelvin x10).
static constexpr uint8_t HEATER_STATUS_LEGACY_LENGTH = 8;
static constexpr uint8_t HEATER_STATUS_LEGACY_FLAGS_BYTE = 1;
static constexpr uint8_t HEATER_STATUS_LEGACY_ROOM_LOW = 2;
static constexpr uint8_t HEATER_STATUS_LEGACY_ROOM_HIGH = 3;
static constexpr uint8_t HEATER_STATUS_LEGACY_WATER_LOW = 4;
static constexpr uint8_t HEATER_STATUS_LEGACY_WATER_HIGH = 5;
// Room and water a Combi 6 H5.00.00 sends in its first frames after a bus wake-up (31.1/46.2 °C), whatever it measures.
// Room is TEMP_CODE_WAKE_UP_ROOM.
static constexpr uint16_t HEATER_STATUS_LEGACY_WAKE_UP_WATER = 0x0C78;
// The heater status with the wake-up pair follows 0.6-7.2 s after the PID 0x16 wake-up values.
static constexpr uint32_t HEATER_WAKE_UP_WINDOW_MS = 10 * 1000;
// Idle frames carry these (and TEMP_CODE_NO_DATA) instead of a room temperature; their flags say nothing about the
// supply.
static constexpr uint16_t HEATER_STATUS_LEGACY_IDLE_AAAA = 0xAAAA;
static constexpr uint16_t HEATER_STATUS_LEGACY_IDLE_ZERO = 0x0000;
// The original box always transfers the full 40-byte buffer (first frame 03 10 29 FA); CP-Plus C3.00.00
// accepted every upload in that form. Shorter Truma frames are padded with zeros (checksum unchanged).
static constexpr uint8_t TRUMA_TRANSFER_LEN = 41;  // SID + 40-byte buffer

TrumaiNetBoxApp::TrumaiNetBoxApp() {
  this->airconAuto_.set_parent(this);
  this->airconManual_.set_parent(this);
  this->clock_.set_parent(this);
  // this->config_.set_parent(this);
  this->heater_.set_parent(this);
  this->timer_.set_parent(this);
}

void TrumaiNetBoxApp::update() {
  // Call listeners in after method 'lin_multiframe_received' call.
  // Because 'lin_multiframe_received' is time critical an all these sensors can take some time.

  // Run through callbacks
  this->airconAuto_.update();
  this->airconManual_.update();
  this->clock_.update();
  this->config_.update();
  this->heater_.update();
  this->timer_.update();
  this->publish_status_2_();
  this->publish_vent_mode_();
  this->publish_heater_flags_();

  LinBusProtocol::update();

#ifdef USE_TIME
  // Update time of CP Plus automatically when
  // - Time component configured
  // - Update was not done
  // - 30 seconds after init data received
  // - a failed attempt is retried after CLOCK_SYNC_RETRY_US, at most CLOCK_SYNC_MAX_ATTEMPTS times
  auto init_received_snapshot = this->init_received_.load(std::memory_order_relaxed);
  if (this->time_ != nullptr && !this->update_status_clock_done && init_received_snapshot > 0 &&
      this->clock_sync_attempts_ < CLOCK_SYNC_MAX_ATTEMPTS) {
    const uint32_t now = micros();
    // Unsigned subtraction is wraparound-safe after the micros() 71-minute rollover.
    const bool init_settled = (now - init_received_snapshot) > CLOCK_SYNC_DELAY_US;
    const bool retry_due =
        this->clock_sync_attempts_ == 0 || (now - this->clock_sync_last_attempt_) > CLOCK_SYNC_RETRY_US;
    if (init_settled && retry_due) {
      this->clock_sync_attempts_++;
      this->clock_sync_last_attempt_ = now;
      this->update_status_clock_done = this->clock_.action_write_time();
    }
  }
#endif  // USE_TIME
}

const std::array<uint8_t, 4> TrumaiNetBoxApp::lin_identifier() {
  // Supplier Id: 0x4617 - Truma (Phone: +49 (0)89 4617-0)
  // Heater (CP Plus 03.00.01 searches 0301 and 0310 for its heater slot):
  // 17.46.01.03 - old Combi model (Combi 6 in WomoLIN init captures)
  // 17.46.10.03 - Combi D (a Combi D 6 E answers requests for 0310)
  // 17.46.40.03 - H2.00.01 - 0340.xx Combi 4/6
  // Unknown:
  // 17.46.20.03 - Unknown more comms required for init.
  // Aircon (CP Plus 03.00.01 searches 0C00..0C05, newer firmware up to 0C07):
  // 17.46.00.0C - A23.70.0 - 0C00.xx (with light option: OFF/1..5)
  // 17.46.01.0C - A23.70.0 - 0C01.xx
  // 17.46.02.0C
  // 17.46.03.0C
  // 17.46.04.0C - A23.70.0 - 0C04.xx (with light option: OFF/1..5)
  // 17.46.05.0C - A23.70.0 - 0C05.xx
  // 17.46.06.0C - A23.70.0 - 0C06.xx (with light option: OFF/1..5)
  // 17.46.07.0C - A23.70.0 - 0C07.xx (with light option: OFF/1..5)
  // iNet Box (CP Plus assigns NAD 0x03, which is already our initial NAD):
  // 17.46.00.1F - T23.70.0 - 1F00.xx iNet Box
  return {0x17 /*Supplied Id*/, 0x46 /*Supplied Id*/, 0x00 /*Function Id*/, 0x1F /*Function Id*/};
}

void TrumaiNetBoxApp::lin_heartbeat() {
  this->device_registered_.store(micros(), std::memory_order_relaxed);
}

void TrumaiNetBoxApp::lin_reset_device() {
  LinBusProtocol::lin_reset_device();
  this->device_registered_.store(micros(), std::memory_order_relaxed);
  this->init_received_.store(0, std::memory_order_relaxed);
  this->init_request_sent_.store(0, std::memory_order_relaxed);

  this->airconAuto_.reset();
  this->airconManual_.reset();
  this->clock_.reset();
  this->config_.reset();
  this->heater_.reset();
  this->timer_.reset();
}

bool TrumaiNetBoxApp::answer_lin_order_(const uint8_t pid) {
  // Alive message
  if (pid == LIN_PID_TRUMA_INET_BOX) {
    std::array<uint8_t, 8> response = this->lin_empty_response_;

    if (!this->has_update_to_send_() && !this->has_update_to_submit_()) {
      response[0] = 0xFE;
    }
    this->write_lin_answer_(response.data(), (uint8_t) sizeof(response));
    return true;
  }
  return LinBusProtocol::answer_lin_order_(pid);
}

bool TrumaiNetBoxApp::heater_wake_up_values_recent() const {
  // Unsigned subtraction is wraparound-safe.
  return this->heater_wake_up_values_seen_ && millis() - this->heater_wake_up_values_ms_ <= HEATER_WAKE_UP_WINDOW_MS;
}

void TrumaiNetBoxApp::lin_message_received_(const uint8_t pid, const uint8_t *message, uint8_t length) {
  if (pid == LIN_PID_STATUS_2) {
    if (length >= STATUS_2_MIN_LENGTH) {
      this->status_2_raw_.store(static_cast<uint16_t>(message[0] | (message[1] << 8)), std::memory_order_relaxed);
      this->status_2_updated_.store(true, std::memory_order_release);
    }
    return;
  }
  if (pid == LIN_PID_COMMAND_STATUS) {
    if (length > COMMAND_STATUS_VENT_BYTE) {
      this->vent_mode_raw_.store(message[COMMAND_STATUS_VENT_BYTE] >> VENT_MODE_SHIFT, std::memory_order_relaxed);
      this->vent_mode_updated_.store(true, std::memory_order_release);
    }
    return;
  }
  if (pid == LIN_PID_HEATER_STATUS_LEGACY) {
    if (length >= HEATER_STATUS_LEGACY_LENGTH) {
      const uint16_t room = static_cast<uint16_t>(message[HEATER_STATUS_LEGACY_ROOM_LOW] |
                                                  (message[HEATER_STATUS_LEGACY_ROOM_HIGH] << 8));
      const uint16_t water = static_cast<uint16_t>(message[HEATER_STATUS_LEGACY_WATER_LOW] |
                                                   (message[HEATER_STATUS_LEGACY_WATER_HIGH] << 8));
      if (room == TEMP_CODE_WAKE_UP_ROOM && water == HEATER_STATUS_LEGACY_WAKE_UP_WATER) {
        this->heater_wake_up_values_ms_ = millis();
        this->heater_wake_up_values_seen_ = true;
      } else if (this->heater_wake_up_values_seen_ &&
                 millis() - this->heater_wake_up_values_ms_ > HEATER_WAKE_UP_WINDOW_MS) {
        // Forget old values, so a 49-day-old one cannot look recent after the millis() rollover.
        this->heater_wake_up_values_seen_ = false;
      }
      if (room != TEMP_CODE_NO_DATA && room != HEATER_STATUS_LEGACY_IDLE_AAAA &&
          room != HEATER_STATUS_LEGACY_IDLE_ZERO) {
        this->heater_flags_raw_.store(message[HEATER_STATUS_LEGACY_FLAGS_BYTE], std::memory_order_relaxed);
        this->heater_flags_updated_.store(true, std::memory_order_release);
      }
    }
    return;
  }
  LinBusProtocol::lin_message_received_(pid, message, length);
}

void TrumaiNetBoxApp::publish_status_2_() {
  if (!this->status_2_updated_.exchange(false, std::memory_order_acquire)) {
    return;
  }
  const uint16_t raw = this->status_2_raw_.load(std::memory_order_relaxed);
  if (this->status_2_published_ && raw == this->status_2_last_published_) {
    return;
  }
  this->status_2_published_ = true;
  this->status_2_last_published_ = raw;
  this->status_2_callback_.call(static_cast<uint8_t>(raw & 0xFF), static_cast<uint8_t>(raw >> 8));
}

void TrumaiNetBoxApp::publish_vent_mode_() {
  if (!this->vent_mode_updated_.exchange(false, std::memory_order_acquire)) {
    return;
  }
  const uint8_t vent_mode = this->vent_mode_raw_.load(std::memory_order_relaxed);
  if (this->vent_mode_published_ && vent_mode == this->vent_mode_last_published_) {
    return;
  }
  this->vent_mode_published_ = true;
  this->vent_mode_last_published_ = vent_mode;
  this->vent_mode_callback_.call(vent_mode);
}

void TrumaiNetBoxApp::publish_heater_flags_() {
  if (!this->heater_flags_updated_.exchange(false, std::memory_order_acquire)) {
    return;
  }
  const uint8_t flags = this->heater_flags_raw_.load(std::memory_order_relaxed);
  if (this->heater_flags_published_ && flags == this->heater_flags_last_published_) {
    return;
  }
  this->heater_flags_published_ = true;
  this->heater_flags_last_published_ = flags;
  this->heater_flags_callback_.call(flags);
}

uint8_t TrumaiNetBoxApp::lin_read_field_by_identifier_(uint8_t identifier, std::array<uint8_t, 5> *response) {
  // Answers of the original iNet Box (WomoLIN C4.01.01 init logs). Verified on CP-Plus C3.00.00:
  // the panel registers the box without B0 and lists it as T2.02.00.
  if (identifier == RBI_PRODUCT_IDENTIFICATION) {
    const auto lin_identifier = this->lin_identifier();
    std::copy(lin_identifier.begin(), lin_identifier.end(), response->begin());
    (*response)[lin_identifier.size()] = RBI_PRODUCT_VARIANT;
    return lin_identifier.size() + 1;
  } else if (identifier == RBI_SOFTWARE_VERSION) {
    std::copy(RBI_SOFTWARE_VERSION_ANSWER.begin(), RBI_SOFTWARE_VERSION_ANSWER.end(), response->begin());
    return RBI_SOFTWARE_VERSION_ANSWER.size();
  } else if (identifier == RBI_IDENTIFIER_22) {
    std::copy(RBI_IDENTIFIER_22_ANSWER.begin(), RBI_IDENTIFIER_22_ANSWER.end(), response->begin());
    return RBI_IDENTIFIER_22_ANSWER.size();
  }
  return 0;
}

const uint8_t *TrumaiNetBoxApp::lin_multiframe_received(const uint8_t *message, const uint8_t message_len,
                                                         uint8_t *return_len) {
  static uint8_t response[sizeof(StatusFrame) > TRUMA_TRANSFER_LEN ? sizeof(StatusFrame) : TRUMA_TRANSFER_LEN] = {};
  // Validate message prefix.
  if (message_len < truma_message_header.size()) {
    return nullptr;
  }
  for (uint8_t i = 1; i < truma_message_header.size() - 3; i++) {
    if (message[i] != truma_message_header[i]) {
      return nullptr;
    }
  }
  // A sleeping CP Plus may push a status without a heartbeat; that addresses the box as well.
  this->device_registered_.store(micros(), std::memory_order_relaxed);

  if (message[0] == LIN_SID_READ_STATE_BUFFER) {
    // Example: BA.00.1F.00.1E.00.00.22.FF.FF.FF (11)
    memset(response, 0, sizeof(response));
    auto response_frame = reinterpret_cast<StatusFrame *>(response);

    // The order must match with the method 'has_update_to_submit_'.
    if (this->init_received_.load(std::memory_order_relaxed) == 0) {
      ESP_LOGD(TAG, "Requested read: Sending init");
      status_frame_create_init(response_frame, return_len, this->message_counter++);
      this->init_request_sent_.store(micros(), std::memory_order_relaxed);
    } else if (this->heater_.has_update()) {
      ESP_LOGD(TAG, "Requested read: Sending heater update");
      this->heater_.create_update_data(response_frame, return_len, this->message_counter++);
    } else if (this->timer_.has_update()) {
      ESP_LOGD(TAG, "Requested read: Sending timer update");
      this->timer_.create_update_data(response_frame, return_len, this->message_counter++);
    } else if (this->airconManual_.has_update()) {
      ESP_LOGD(TAG, "Requested read: Sending aircon manual update");
      this->airconManual_.create_update_data(response_frame, return_len, this->message_counter++);
    } else if (this->airconAuto_.has_update()) {
      ESP_LOGD(TAG, "Requested read: Sending aircon auto update");
      this->airconAuto_.create_update_data(response_frame, return_len, this->message_counter++);
#ifdef USE_TIME
    } else if (this->clock_.has_update()) {
      ESP_LOGD(TAG, "Requested read: Sending clock update");
      this->clock_.create_update_data(response_frame, return_len, this->message_counter++);
#endif  // USE_TIME
    } else {
      ESP_LOGW(TAG, "Requested read: CP Plus asks for an update, but I have none.");
      return nullptr;
    }
    if (*return_len > 0 && *return_len < TRUMA_TRANSFER_LEN) {
      *return_len = TRUMA_TRANSFER_LEN;
    }
    return response;
  }

  if (message_len < sizeof(StatusFrame) && message[0] == LIN_SID_FIll_STATE_BUFFFER) {
    return nullptr;
  }

  // Guard: need at least a full header before reinterpret_cast and field access.
  if (message_len < sizeof(StatusFrameHeader)) {
    ESP_LOGW(TAG, "Truma frame too short (%u < %u).", message_len, (unsigned) sizeof(StatusFrameHeader));
    return nullptr;
  }

  auto statusFrame = reinterpret_cast<const StatusFrame *>(message);
  auto header = &statusFrame->genericHeader;
  // Validate Truma frame checksum
  if (header->checksum != data_checksum(&statusFrame->raw[STATUS_FRAME_CHECKSUM_START],
                                        sizeof(StatusFrame) - STATUS_FRAME_CHECKSUM_START, (0xFF - header->checksum)) ||
      header->header_2 != 'T' || header->header_3 != 0x01) {
    ESP_LOGE(TAG, "Truma checksum fail.");
    return nullptr;
  }

  // create acknowledge response.
  response[0] = (header->service_identifier | LIN_SID_RESPONSE);
  (*return_len) = 1;

  if (header->message_type == STATUS_FRAME_HEATER && header->message_length == sizeof(StatusFrameHeater)) {
    ESP_LOGI(TAG, "StatusFrameHeater");
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|tRoom|mo|  |elecA|tWate|elecB|mi|mi|cWate|cRoom|st|err  |  |
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.14.33.00.12.00.00.00.00.00.00.00.00.00.00.01.01.CC.0B.6C.0B.00.00.00.00
    this->heater_.set_status(statusFrame->heater);
    return response;
  } else if (header->message_type == STATUS_FRAME_AIRCON_MANUAL &&
             header->message_length == sizeof(StatusFrameAirconManual)) {
    ESP_LOGI(TAG, "StatusFrameAirconManual");
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|
    // - ac temps form 16 - 30 C in +2 steps
    // - activation and deactivation of the ac ventilating
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.AA.00.00.71.01.00.00.00.00.86.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.A5.00.00.71.01.00.00.00.00.8B.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.A5.00.00.71.01.00.00.00.00.8B.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.4B.05.00.71.01.4A.0B.00.00.8B.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.37.05.00.71.01.5E.0B.00.00.8B.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.24.05.00.71.01.72.0B.00.00.8A.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.13.05.00.71.01.86.0B.00.00.87.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.FC.05.00.71.01.9A.0B.00.00.89.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.E8.05.00.71.01.AE.0B.00.00.89.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.D5.05.00.71.01.C2.0B.00.00.88.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.C1.05.00.71.01.D6.0B.00.00.88.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.A7.00.00.71.01.00.00.00.00.89.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.C2.04.00.71.01.D6.0B.00.00.88.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.13.04.00.71.01.86.0B.00.00.88.0B.00.00.00.00.00.00.AA.0A
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.35.00.A8.00.00.71.01.00.00.00.00.88.0B.00.00.00.00.00.00.AA.0A
    this->airconManual_.set_status(statusFrame->airconManual);
    return response;
  } else if (header->message_type == STATUS_FRAME_AIRCON_MANUAL_INIT &&
             header->message_length == sizeof(StatusFrameAirconManualInit)) {
    ESP_LOGI(TAG, "StatusFrameAirconManualInit");
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.16.3F.00.E2.00.00.71.01.00.00.00.00.00.00.00.00.00.00.00.00.00.00.00.00.00.00
    return response;
  } else if (header->message_type == STATUS_FRAME_AIRCON_AUTO &&
             header->message_length == sizeof(StatusFrameAirconAuto)) {
    ESP_LOGI(TAG, "StatusFrameAirconAuto");
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.12.37.00.BF.01.00.01.00.00.00.00.00.00.00.00.00.00.00.49.0B.40.0B
    this->airconAuto_.set_status(statusFrame->airconAuto);
    return response;
  } else if (header->message_type == STATUS_FRAME_AIRCON_AUTO_INIT &&
             header->message_length == sizeof(StatusFrameAirconAutoInit)) {
    ESP_LOGI(TAG, "StatusFrameAirconAutoInit");
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.14.41.00.53.01.00.01.00.00.00.00.00.00.00.00.00.00.00.00.00.00.00.00.00
    return response;
  } else if (header->message_type == STATUS_FRAME_TIMER && header->message_length == sizeof(StatusFrameTimer)) {
    ESP_LOGI(TAG, "StatusFrameTimer");
    // EXAMPLE:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|tRoom|mo|??|elecA|tWate|elecB|mi|mi|<--response-->|??|??|on|start|stop-|
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.18.3D.00.1D.18.0B.01.00.00.00.00.00.00.00.01.01.00.00.00.00.00.00.00.01.00.08.00.09
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.18.3D.00.13.18.0B.0B.00.00.00.00.00.00.00.01.01.00.00.00.00.00.00.00.01.00.08.00.09
    this->timer_.set_status(statusFrame->timer);
    return response;

  } else if (header->message_type == STATUS_FRAME_CLOCK && header->message_length == sizeof(StatusFrameClock)) {
    ESP_LOGI(TAG, "StatusFrameClock");
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0A.15.00.5B.0D.20.00.01.01.00.00.01.00.00
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0A.15.00.71.16.00.00.01.01.00.00.02.00.00
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0A.15.00.2B.16.1F.28.01.01.00.00.01.00.00
    this->clock_.set_status(statusFrame->clock);
    return response;
  } else if (header->message_type == STATUS_FRAME_CONFIG && header->message_length == sizeof(StatusFrameConfig)) {
    ESP_LOGI(TAG, "StatusFrameConfig");
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0A.17.00.0F.06.01.B4.0A.AA.0A.00.00.00.00
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0A.17.00.41.06.01.B4.0A.78.0A.00.00.00.00
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0A.17.00.0F.06.01.B4.0A.AA.0A.00.00.00.00
    this->config_.set_status(statusFrame->config);
    return response;
  } else if (header->message_type == STATUS_FRAME_RESPONSE_ACK &&
             header->message_length == sizeof(StatusFrameResponseAck)) {
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.02.0D.01.98.02.00
    auto data = statusFrame->responseAck;

    if (data.error_code != ResponseAckResult::RESPONSE_ACK_RESULT_OKAY) {
      ESP_LOGW(TAG, "StatusFrameResponseAck");
    } else {
      ESP_LOGI(TAG, "StatusFrameResponseAck");
    }
    ESP_LOGD(TAG, "StatusFrameResponseAck %02X %s %02X", statusFrame->genericHeader.command_counter,
             data.error_code == ResponseAckResult::RESPONSE_ACK_RESULT_OKAY ? " OKAY " : " FAILED ",
             (uint8_t) data.error_code);

    // A refused update is dropped where it came from: the status, the other updates and commands given since stay.
    const bool okay = data.error_code == ResponseAckResult::RESPONSE_ACK_RESULT_OKAY;
    const uint8_t counter = statusFrame->genericHeader.command_counter;
    const bool known = this->heater_.update_acknowledged(counter, okay) ||
                       this->timer_.update_acknowledged(counter, okay) ||
                       this->airconManual_.update_acknowledged(counter, okay) ||
                       this->airconAuto_.update_acknowledged(counter, okay) ||
                       this->clock_.update_acknowledged(counter, okay);
    if (!okay && !known) {
      // Not an update I still know: read the current state again and hold any updates for now.
      this->lin_reset_device();
    }

    return response;
  } else if (header->message_type == STATUS_FRAME_DEVICES && header->message_length == sizeof(StatusFrameDevice)) {
    ESP_LOGI(TAG, "StatusFrameDevice");
    // This message is special. I receive one response per registered (at CP plus) device.
    // Example:
    // SID<---------PREAMBLE---------->|<---MSG_HEAD---->|count|st|??|Hardware|Software|??|??
    // Combi4
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0C.0B.00.79.02.00.01.00.50.00.00.04.03.02.AD.10 - C4.03.02 0050.00
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0C.0B.00.27.02.01.01.00.40.03.22.02.00.01.00.00 - H2.00.01 0340.22
    // VarioHeat Comfort w/o E-Kit
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0C.0B.00.C2.02.00.01.00.51.00.00.05.01.00.66.10 - P5.01.00 0051.00
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0C.0B.00.64.02.01.01.00.20.06.02.03.00.00.00.00 - H3.00.00 0620.02
    // Combi6DE + Saphir Compact AC
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0C.0B.00.C7.03.00.01.00.50.00.00.04.03.00.60.10
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0C.0B.00.71.03.01.01.00.10.03.02.06.00.02.00.00
    // BB.00.1F.00.1E.00.00.22.FF.FF.FF.54.01.0C.0B.00.7C.03.02.01.00.01.0C.00.01.02.01.00.00
    auto device = statusFrame->device;

    ESP_LOGD(TAG, "StatusFrameDevice %d/%d - %d.%02d.%02d %04X.%02X (%02X %02X)", device.device_id + 1,
             device.device_count, device.software_revision[0], device.software_revision[1], device.software_revision[2],
             device.hardware_revision_major, device.hardware_revision_minor, device.unknown_2, device.unknown_3);

    const auto truma_device = static_cast<TRUMA_DEVICE>(device.software_revision[0]);
    {
      bool found_unknown_value = false;
      if (device.unknown_1 != 0x00)
        found_unknown_value = true;
      if (truma_device != TRUMA_DEVICE::AIRCON_DEVICE && truma_device != TRUMA_DEVICE::HEATER_COMBI4 &&
          truma_device != TRUMA_DEVICE::HEATER_VARIO && truma_device != TRUMA_DEVICE::CPPLUS_COMBI &&
          truma_device != TRUMA_DEVICE::CPPLUS_VARIO && truma_device != TRUMA_DEVICE::HEATER_COMBI6D)
        found_unknown_value = true;

      if (found_unknown_value)
        ESP_LOGW(TAG, "Unknown information in StatusFrameDevice found. Please report.");
    }

    // first submitted device is CP Plus device
    const auto is_CPPLUSDevice = device.device_id == 0;

    if (is_CPPLUSDevice) {
      this->cpplus_software_major_.store(device.software_revision[0], std::memory_order_relaxed);
    } else {
      // Assumption first device is Heater
      if (device.device_id == 1) {
        this->heater_device_.store(truma_device, std::memory_order_relaxed);
      }
      // Assumption second device is Aircon
      if (device.device_id == 2) {
        this->aircon_device_.store(TRUMA_DEVICE::AIRCON_DEVICE, std::memory_order_relaxed);
      }
    }

    if (device.device_count == 2 && this->heater_device_.load(std::memory_order_relaxed) != TRUMA_DEVICE::UNKNOWN) {
      // Assumption 2 devices mean CP Plus and Heater.
      this->init_received_.store(micros(), std::memory_order_relaxed);
    } else if (device.device_count >= 3 &&
               this->heater_device_.load(std::memory_order_relaxed) != TRUMA_DEVICE::UNKNOWN &&
               this->aircon_device_.load(std::memory_order_relaxed) != TRUMA_DEVICE::UNKNOWN) {
      // Assumption 3 devices mean CP Plus, Heater and Aircon. More devices: the extra ones are not used, init anyway.
      this->init_received_.store(micros(), std::memory_order_relaxed);
    }

    return response;
  } else {
    ESP_LOGW(TAG, "Unknown message type %02X", header->message_type);
  }
  (*return_len) = 0;
  return nullptr;
}

bool TrumaiNetBoxApp::has_update_to_submit_() {
  // No logging in this message!
  // It is called by interrupt. Logging is a blocking operation (especially when Wifi Logging).
  // If logging is necessary use logging queue of LinBusListener class.
  // The flag stays on every 0x18 poll until the CP Plus reads BA: a CP Plus C3 with the panel asleep ignores a
  // single FF per idle burst.
  if (this->init_received_.load(std::memory_order_relaxed) == 0) {
    auto init_request_sent = this->init_request_sent_.load(std::memory_order_relaxed);
    // No device list INIT_RETRY_DELAY_US after the init request went out: ask again.
    // Unsigned subtraction is wraparound-safe after the micros() 71-minute rollover.
    return init_request_sent == 0 || micros() - init_request_sent > INIT_RETRY_DELAY_US;
  }
  bool update = this->heater_.has_update() || this->timer_.has_update() || this->airconManual_.has_update() ||
                this->airconAuto_.has_update();
#ifdef USE_TIME
  update = update || this->clock_.has_update();
#endif  // USE_TIME
  return update;
}

}  // namespace truma_inetbox
}  // namespace esphome