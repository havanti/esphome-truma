// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaHeaterBinarySensor.h"
#include "esphome/core/log.h"
#include "esphome/components/truma_inetbox/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.heater_binary_sensor";

// Experimental: PID 0x22 byte 1 bit 7 (0xD0 heating requested, 0x50 target reached, 0x00 off) — issue #25.
static constexpr uint8_t STATUS_2_HEATING_DEMAND_MASK = 0x80;
// Experimental: PID 0x16 byte 1 bit 1, 230 V present (Combi D legacy protocol).
static constexpr uint8_t HEATER_FLAGS_MAINS_POWER_MASK = 0x02;

void TrumaHeaterBinarySensor::setup() {
  if (this->type_ == TRUMA_BINARY_SENSOR_TYPE::HEATING_DEMAND) {
    this->parent_->add_on_status_2_callback([this](uint8_t /*byte0*/, uint8_t byte1) {
      this->publish_state((byte1 & STATUS_2_HEATING_DEMAND_MASK) != 0);
    });
    return;
  }
  if (this->type_ == TRUMA_BINARY_SENSOR_TYPE::HEATER_MAINS_POWER) {
    this->parent_->add_on_heater_flags_callback(
        [this](uint8_t flags) { this->publish_state((flags & HEATER_FLAGS_MAINS_POWER_MASK) != 0); });
    return;
  }
  this->parent_->get_heater()->add_on_message_callback([this](const StatusFrameHeater *status_heater) {
    switch (this->type_) {
      case TRUMA_BINARY_SENSOR_TYPE::HEATER_ROOM:
        this->publish_state(status_heater->target_temp_room != TargetTemp::TARGET_TEMP_OFF);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::HEATER_WATER:
        this->publish_state(status_heater->target_temp_water != TargetTemp::TARGET_TEMP_OFF);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::HEATER_GAS:
        this->publish_state(status_heater->energy_mix_a == EnergyMix::ENERGY_MIX_GAS);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::HEATER_DIESEL:
        this->publish_state(status_heater->energy_mix_a == EnergyMix::ENERGY_MIX_DIESEL);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::HEATER_MIX_1:
        this->publish_state(status_heater->energy_mix_a == EnergyMix::ENERGY_MIX_MIX &&
                            status_heater->el_power_level_a == ElectricPowerLevel::ELECTRIC_POWER_LEVEL_900);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::HEATER_MIX_2:
        this->publish_state(status_heater->energy_mix_a == EnergyMix::ENERGY_MIX_MIX &&
                            status_heater->el_power_level_a == ElectricPowerLevel::ELECTRIC_POWER_LEVEL_1800);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::HEATER_ELECTRICITY:
        this->publish_state(status_heater->energy_mix_a == EnergyMix::ENERGY_MIX_ELECTRICITY);
        break;
      case TRUMA_BINARY_SENSOR_TYPE::HEATER_HAS_ERROR:
        this->publish_state(this->parent_->get_heater()->has_error());
        break;
      default:
        break;
    }
  });
}

void TrumaHeaterBinarySensor::dump_config() {
  LOG_BINARY_SENSOR("", "Truma Heater Binary Sensor", this);
  ESP_LOGCONFIG(TAG, "  Type '%s'", enum_to_c_str(this->type_));
}
}  // namespace truma_inetbox
}  // namespace esphome