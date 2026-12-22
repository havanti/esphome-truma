// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaAirconManualNumber.h"
#include "esphome/core/log.h"
#include "esphome/components/truma_inetbox/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.aircon_manual_number";
// Shown while the aircon is off: the number's minimum, values below 16 °C mean off.
static constexpr float AIRCON_TEMPERATURE_OFF = 15;

void TrumaAirconManualNumber::setup() {
  this->parent_->get_aircon_manual()->add_on_message_callback([this](const StatusFrameAirconManual *status) {
    switch (this->type_) {
      case TRUMA_NUMBER_TYPE::AIRCON_MANUAL_TEMPERATURE:
        this->publish_state(temp_code_to_decimal(status->target_temp_aircon, AIRCON_TEMPERATURE_OFF));
        break;
      case TRUMA_NUMBER_TYPE::AIRCON_LIGHT:
        this->publish_state(static_cast<float>(status->light / AIRCON_LIGHT_STEP));
        break;
      default:
        break;
    }
  });
}

void TrumaAirconManualNumber::control(float value) {
  switch (this->type_) {
    case TRUMA_NUMBER_TYPE::AIRCON_MANUAL_TEMPERATURE:
      this->parent_->get_aircon_manual()->action_set_temp(value);
      break;
    case TRUMA_NUMBER_TYPE::AIRCON_LIGHT:
      this->parent_->get_aircon_manual()->action_set_light(static_cast<uint8_t>(value));
      break;
    default:
      break;
  }
}

void TrumaAirconManualNumber::dump_config() {
  LOG_NUMBER("", "Truma Aircon Manual Number", this);
  ESP_LOGCONFIG(TAG, "  Type '%s'", enum_to_c_str(this->type_));
}
}  // namespace truma_inetbox
}  // namespace esphome