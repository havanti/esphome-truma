// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaCpPlusBinarySensor.h"
#include "esphome/core/log.h"
#include "esphome/components/truma_inetbox/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.cpplus_binary_sensor";

// 90 seconds without a valid frame on the bus = disconnected. Requests to the box alone are not enough: with the panel
// asleep a C3.00.00 addresses it only to push a status, often over 90 s apart, while the bus stays active.
static constexpr uint32_t CP_PLUS_TIMEOUT_US = 90 * 1000 * 1000;

void TrumaCpPlusBinarySensor::update() {
  const uint32_t last_frame = this->parent_->get_last_valid_frame();
  // A frame that already timed out keeps the sensor off until a newer one arrives; otherwise the
  // subtraction below would report "connected" for 90 s every time micros() wraps around (~71 min).
  // Receiving alone is not a connection: the CP Plus must have addressed the box at least once.
  if (this->parent_->get_lin_bus_fault() || this->parent_->get_last_cp_plus_request() == 0 || last_frame == 0 ||
      last_frame == this->timed_out_frame_) {
    this->publish_state(false);
    return;
  }
  // Subtraction idiom is wraparound-safe for the 32-bit micros() counter.
  const uint32_t since_last_frame = micros() - last_frame;
  if (since_last_frame >= CP_PLUS_TIMEOUT_US) {
    this->timed_out_frame_ = last_frame;
  }
  this->publish_state(since_last_frame < CP_PLUS_TIMEOUT_US);
}

void TrumaCpPlusBinarySensor::dump_config() { LOG_BINARY_SENSOR("", "Truma CP Plus Binary Sensor", this); }
}  // namespace truma_inetbox
}  // namespace esphome