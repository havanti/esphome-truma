// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaTimerBinarySensor.h"
#include "esphome/core/log.h"
#include "esphome/components/truma_inetbox/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.timer_binary_sensor";

void TrumaTimerBinarySensor::setup() {
  this->parent_->get_timer()->add_on_message_callback([this](const StatusFrameTimer *status_timer) {
    switch (this->type_) {
      case TRUMA_BINARY_SENSOR_TYPE::TIMER_ACTIVE:
        this->publish_state(status_timer->timer_active == TimerActive::TIMER_ACTIVE_ON);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::TIMER_ROOM:
        this->publish_state(status_timer->timer_target_temp_room != TargetTemp::TARGET_TEMP_OFF);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::TIMER_WATER:
        this->publish_state(status_timer->timer_target_temp_water != TargetTemp::TARGET_TEMP_OFF);
        break;
      default:
        break;
    }
  });
}

void TrumaTimerBinarySensor::dump_config() {
  LOG_BINARY_SENSOR("", "Truma Timer Binary Sensor", this);
  ESP_LOGCONFIG(TAG, "  Type %s", enum_to_c_str(this->type_));
}
}  // namespace truma_inetbox
}  // namespace esphome