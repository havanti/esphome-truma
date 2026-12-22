// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaSensor.h"
#include "esphome/core/log.h"
#include "esphome/components/truma_inetbox/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.sensor";
// Error code as shown on the CP Plus: class * 100 + number.
static constexpr float ERROR_CODE_CLASS_FACTOR = 100.0f;

void TrumaSensor::setup() {
  if (this->type_ == TRUMA_SENSOR_TYPE::PID22_BYTE0 || this->type_ == TRUMA_SENSOR_TYPE::PID22_BYTE1) {
    this->parent_->add_on_status_2_callback([this](uint8_t byte0, uint8_t byte1) {
      this->publish_state(static_cast<float>(this->type_ == TRUMA_SENSOR_TYPE::PID22_BYTE0 ? byte0 : byte1));
    });
    return;
  }
  if (this->type_ == TRUMA_SENSOR_TYPE::VENT_MODE) {
    this->parent_->add_on_vent_mode_callback(
        [this](uint8_t vent_mode) { this->publish_state(static_cast<float>(vent_mode)); });
    return;
  }
  if (this->type_ == TRUMA_SENSOR_TYPE::AIRCON_AUTO_TARGET_TEMPERATURE) {
    this->parent_->get_aircon_auto()->add_on_message_callback([this](const StatusFrameAirconAuto *status) {
      this->publish_state(temp_code_to_decimal(status->target_temp_aircon_auto));
    });
    return;
  }
  this->parent_->get_heater()->add_on_message_callback([this](const StatusFrameHeater *status_heater) {
    switch (this->type_) {
      case TRUMA_SENSOR_TYPE::CURRENT_ROOM_TEMPERATURE:
        this->publish_state(temp_code_to_decimal(status_heater->current_temp_room));
        break;
      case TRUMA_SENSOR_TYPE::CURRENT_WATER_TEMPERATURE:
        this->publish_state(temp_code_to_decimal(status_heater->current_temp_water));
        break;
      case TRUMA_SENSOR_TYPE::TARGET_ROOM_TEMPERATURE:
        this->publish_state(temp_code_to_decimal(status_heater->target_temp_room));
        break;
      case TRUMA_SENSOR_TYPE::TARGET_WATER_TEMPERATURE:
        this->publish_state(temp_code_to_decimal(status_heater->target_temp_water));
        break;
      case TRUMA_SENSOR_TYPE::HEATING_MODE:
        this->publish_state(static_cast<float>(status_heater->heating_mode));
        break;
      case TRUMA_SENSOR_TYPE::ELECTRIC_POWER_LEVEL:
        this->publish_state(static_cast<float>(status_heater->el_power_level_a));
        break;
      case TRUMA_SENSOR_TYPE::ENERGY_MIX:
        this->publish_state(static_cast<float>(status_heater->energy_mix_a));
        break;
      case TRUMA_SENSOR_TYPE::OPERATING_STATUS:
        this->publish_state(static_cast<float>(status_heater->operating_status));
        break;
      case TRUMA_SENSOR_TYPE::HEATER_ERROR_CODE: {
        float errorcode = status_heater->error_code_high * ERROR_CODE_CLASS_FACTOR + status_heater->error_code_low;
        this->publish_state(errorcode);
        break;
      }
      default:
        break;
    }
  });
}

void TrumaSensor::dump_config() {
  LOG_SENSOR("", "Truma Sensor", this);
  ESP_LOGCONFIG(TAG, "  Type '%s'", enum_to_c_str(this->type_));
}
}  // namespace truma_inetbox
}  // namespace esphome