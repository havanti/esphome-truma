// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaAirconAutoNumber.h"
#include "esphome/core/log.h"
#include "esphome/components/truma_inetbox/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.aircon_auto_number";
// Shown while AUTO is off: the number's minimum.
static constexpr float AIRCON_AUTO_TEMPERATURE_OFF = 0;

void TrumaAirconAutoNumber::setup() {
  this->parent_->get_aircon_auto()->add_on_message_callback([this](const StatusFrameAirconAuto *status) {
    switch (this->type_) {
      case TRUMA_NUMBER_TYPE::AIRCON_AUTO_TEMPERATURE:
        this->publish_state(temp_code_to_decimal(status->target_temp_aircon_auto, AIRCON_AUTO_TEMPERATURE_OFF));
        break;
      default:
        break;
    }
  });
}

void TrumaAirconAutoNumber::control(float value) {
  switch (this->type_) {
    case TRUMA_NUMBER_TYPE::AIRCON_AUTO_TEMPERATURE:
      this->parent_->get_aircon_auto()->action_set_temp(value);
      break;
    default:
      break;
  }
}

void TrumaAirconAutoNumber::dump_config() {
  LOG_NUMBER("", "Truma Aircon Auto Number", this);
  ESP_LOGCONFIG(TAG, "  Type '%s'", enum_to_c_str(this->type_));
}
}  // namespace truma_inetbox
}  // namespace esphome
