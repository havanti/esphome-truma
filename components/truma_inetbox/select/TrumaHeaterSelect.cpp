// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaHeaterSelect.h"
#include "esphome/core/log.h"
#include "esphome/components/truma_inetbox/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.heater_select";

void TrumaHeaterSelect::setup() {
  this->parent_->get_heater()->add_on_message_callback([this](const StatusFrameHeater *status) {
    switch (this->type_) {
      case TRUMA_SELECT_TYPE::HEATER_FAN_MODE:
        switch (status->heating_mode) {
          case HeatingMode::HEATING_MODE_ECO:
            this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_FAN_MODE::ECO);
            break;
          case HeatingMode::HEATING_MODE_VARIO_HEAT_NIGHT:
            this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_FAN_MODE::VARIO_HEAT_NIGHT);
            break;
          case HeatingMode::HEATING_MODE_HIGH:
            this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_FAN_MODE::COMBI_HIGH);
            break;
          case HeatingMode::HEATING_MODE_VARIO_HEAT_AUTO:
            this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_FAN_MODE::VARIO_HEAT_AUTO);
            break;
          case HeatingMode::HEATING_MODE_BOOST:
            this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_FAN_MODE::BOOST);
            break;
          default:
            this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_FAN_MODE::OFF);
            break;
        }
        break;

      case TRUMA_SELECT_TYPE::HEATER_ENERGY_MIX:
        switch (status->energy_mix_a) {
          case EnergyMix::ENERGY_MIX_GAS:
            this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::GAS);
            break;
          case EnergyMix::ENERGY_MIX_MIX:
            switch (status->el_power_level_a) {
              case ElectricPowerLevel::ELECTRIC_POWER_LEVEL_900:
                this->publish_state(this->at((size_t) TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::MIX_1).value());
                break;
              case ElectricPowerLevel::ELECTRIC_POWER_LEVEL_1800:
                this->publish_state(this->at((size_t) TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::MIX_2).value());
                break;
              default:
                this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::GAS);
                break;
            }
            break;
          case EnergyMix::ENERGY_MIX_ELECTRICITY:
            switch (status->el_power_level_a) {
              case ElectricPowerLevel::ELECTRIC_POWER_LEVEL_900:
                this->publish_state(this->at((size_t) TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::ELECTRIC_1).value());
                break;
              case ElectricPowerLevel::ELECTRIC_POWER_LEVEL_1800:
                this->publish_state(this->at((size_t) TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::ELECTRIC_2).value());
                break;
              default:
                this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::GAS);
                break;
            }
            break;
          default:
            this->publish_state((size_t) TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::GAS);
            break;
        }
        break;

      default:
        break;
    }
  });
}

void TrumaHeaterSelect::control(const std::string &value) {
  auto index = this->index_of(value);
  if (!index.has_value()) {
    return;
  }
  // Start from the pending target, so a temperature sent just before is not overwritten.
  float temp = temp_code_to_decimal(this->parent_->get_heater()->pending_target_temp_room(), 0);
  if (index.value() > 0 && temp < ROOM_SWITCH_ON_TEMPERATURE) {
    temp = ROOM_SWITCH_ON_TEMPERATURE;
  }

  switch (this->type_) {
    case TRUMA_SELECT_TYPE::HEATER_FAN_MODE:
      switch ((TRUMA_SELECT_TYPE_HEATER_FAN_MODE) index.value()) {
        case TRUMA_SELECT_TYPE_HEATER_FAN_MODE::ECO:
          // case TRUMA_SELECT_TYPE_HEATER_FAN_MODE::VARIO_HEAT_NIGHT:
          this->parent_->get_heater()->action_heater_room(static_cast<uint8_t>(temp),
                                                       this->parent_->get_heater()->fan_mode_heating_mode(false));
          break;
        case TRUMA_SELECT_TYPE_HEATER_FAN_MODE::COMBI_HIGH:
          // case TRUMA_SELECT_TYPE_HEATER_FAN_MODE::VARIO_HEAT_AUTO:
          this->parent_->get_heater()->action_heater_room(static_cast<uint8_t>(temp),
                                                       this->parent_->get_heater()->fan_mode_heating_mode(true));
          break;
        case TRUMA_SELECT_TYPE_HEATER_FAN_MODE::BOOST:
          this->parent_->get_heater()->action_heater_room(static_cast<uint8_t>(temp), HeatingMode::HEATING_MODE_BOOST);
          break;
        default:
          this->parent_->get_heater()->action_heater_room(0, HeatingMode::HEATING_MODE_OFF);
          break;
      }
      break;

    case TRUMA_SELECT_TYPE::HEATER_ENERGY_MIX:
      switch ((TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX) index.value()) {
        case TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::GAS:
          this->parent_->get_heater()->action_heater_energy_mix(EnergyMix::ENERGY_MIX_GAS);
          break;
        case TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::MIX_1:
          this->parent_->get_heater()->action_heater_energy_mix(EnergyMix::ENERGY_MIX_MIX,
                                                                ElectricPowerLevel::ELECTRIC_POWER_LEVEL_900);
          break;
        case TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::MIX_2:
          this->parent_->get_heater()->action_heater_energy_mix(EnergyMix::ENERGY_MIX_MIX,
                                                                ElectricPowerLevel::ELECTRIC_POWER_LEVEL_1800);
          break;
        case TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::ELECTRIC_1:
          this->parent_->get_heater()->action_heater_energy_mix(EnergyMix::ENERGY_MIX_ELECTRICITY,
                                                                ElectricPowerLevel::ELECTRIC_POWER_LEVEL_900);
          break;
        case TRUMA_SELECT_TYPE_HEATER_ENERGY_MIX::ELECTRIC_2:
          this->parent_->get_heater()->action_heater_energy_mix(EnergyMix::ENERGY_MIX_ELECTRICITY,
                                                                ElectricPowerLevel::ELECTRIC_POWER_LEVEL_1800);
          break;
        default:
          break;
      }
      break;

    default:
      break;
  }
}

void TrumaHeaterSelect::dump_config() {
  LOG_SELECT("", "Truma Heater Select", this);
  ESP_LOGCONFIG(TAG, "  Type '%s'", enum_to_c_str(this->type_));
}
}  // namespace truma_inetbox
}  // namespace esphome