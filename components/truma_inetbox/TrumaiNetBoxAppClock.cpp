// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaiNetBoxAppClock.h"
#include "TrumaStatusFrameBuilder.h"
#include "esphome/core/log.h"
#include "helpers.h"
#include "TrumaiNetBoxApp.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.TrumaiNetBoxAppClock";

// A CP Plus 3 (tested on 03.00.01) reads the clock write one byte later than a CP Plus 4: hour in payload
// byte 1, minute in byte 2. It sets the seconds to zero itself and never sends its own clock status.
// The write is only sent once the software of the CP Plus is known.
static constexpr uint8_t CPPLUS_C3_SOFTWARE_MAJOR = 0x03;

void TrumaiNetBoxAppClock::dump_data() const {
  ESP_LOGD(TAG, "StatusFrameClock %02d:%02d:%02d", this->data_.clock_hour, this->data_.clock_minute,
           this->data_.clock_second);
}

#ifdef USE_TIME
bool TrumaiNetBoxAppClock::action_write_time() {
  if (this->write_refused_.load()) {
    ESP_LOGD(TAG, "CP Plus refused the clock write, not syncing the clock.");
    return false;
  }

  const uint8_t cpplus_major = this->parent_->get_cpplus_software_major();
  // A CP Plus 3 never sends its clock status, so there is no received frame to wait for.
  if (cpplus_major != CPPLUS_C3_SOFTWARE_MAJOR && !this->can_update()) {
    ESP_LOGW(TAG, "Cannot update Truma.");
    return false;
  }

  if (cpplus_major == 0) {
    ESP_LOGW(TAG, "CP Plus software unknown, not syncing the clock.");
    return false;
  }

  if (this->parent_->get_time() == nullptr) {
    ESP_LOGW(TAG, "Missing system time component.");
    return false;
  }

  auto now = this->parent_->get_time()->now();
  if (!now.is_valid()) {
    ESP_LOGW(TAG, "Invalid system time, not syncing to CP Plus.");
    return false;
  }

  // The behaviour of this method is special.
  // Just an update is marked. The actual package is prepared when CP Plus asks for the data in the
  // `lin_multiframe_received` method.
  this->update_submit();
  return true;
}

void TrumaiNetBoxAppClock::create_update_data(StatusFrame *response, uint8_t *response_len, uint8_t command_counter) {
  // Cleared before the time is read, so a sync requested meanwhile stays pending.
  this->update_status_unsubmitted_.store(false);
  if (this->parent_->get_time() == nullptr) {
    *response_len = 0;
    return;
  }
  ESP_LOGD(TAG, "Requested read: Sending clock update");
  auto now = this->parent_->get_time()->now();

  status_frame_create_empty(response, STATUS_FRAME_CLOCK_RESPONSE, sizeof(StatusFrameClock), command_counter);
  this->write_counter_ = command_counter;
  this->write_sent_at_ = millis();
  this->write_open_ = true;

  if (this->parent_->get_cpplus_software_major() == CPPLUS_C3_SOFTWARE_MAJOR) {
    // Shifted by one byte, see CPPLUS_C3_SOFTWARE_MAJOR: the field names do not fit here.
    response->clock.clock_hour = 0;
    response->clock.clock_minute = now.hour;
    response->clock.clock_second = now.minute;
  } else {
    response->clock.clock_hour = now.hour;
    response->clock.clock_minute = now.minute;
    response->clock.clock_second = now.second;
  }
  response->clock.display_1 = 0x1;
  response->clock.display_2 = 0x1;
  response->clock.clock_mode = this->data_.clock_mode;

  status_frame_calculate_checksum(response);
  (*response_len) = sizeof(StatusFrameHeader) + sizeof(StatusFrameClock);
}

bool TrumaiNetBoxAppClock::update_acknowledged(uint8_t command_counter, bool okay) {
  if (!this->write_open_ || command_counter != this->write_counter_ ||
      millis() - this->write_sent_at_ >= UPDATE_ACK_TIMEOUT_MS) {
    return false;
  }
  this->write_open_ = false;
  if (!okay) {
    // A refusal nobody knows ends in a new registration, and the time sync would repeat that all day.
    ESP_LOGW(TAG, "CP Plus refused the clock write, not syncing the clock again until the next start.");
    this->update_status_unsubmitted_.store(false);
    this->write_refused_.store(true);
  }
  return true;
}

#endif  // USE_TIME

}  // namespace truma_inetbox
}  // namespace esphome