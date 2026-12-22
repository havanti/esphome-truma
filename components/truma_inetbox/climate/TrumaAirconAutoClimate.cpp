// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "TrumaAirconAutoClimate.h"
#include "esphome/components/truma_inetbox/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.aircon_auto_climate";
static constexpr uint8_t AIRCON_AUTO_OFF = 0;
static constexpr float AIRCON_AUTO_TEMPERATURE_STEP = 1;
// Home Assistant takes the current step as precision: the room temperature comes in tenths.
static constexpr float AIRCON_AUTO_CURRENT_TEMPERATURE_STEP = 0.1;

void TrumaAirconAutoClimate::setup() {
  this->parent_->get_aircon_auto()->add_on_message_callback([this](const StatusFrameAirconAuto *status) {
    // The CP Plus reports the AUTO target while AUTO is on and 0 after switching it off (issue #28 logs).
    this->target_temperature = temp_code_to_decimal(status->target_temp_aircon_auto);
    this->current_temperature = temp_code_to_decimal(status->current_temp_room);
    this->mode = (status->target_temp_aircon_auto == TargetTemp::TARGET_TEMP_OFF) ? climate::CLIMATE_MODE_OFF
                                                                                   : climate::CLIMATE_MODE_AUTO;
    this->publish_state();
  });
}

void TrumaAirconAutoClimate::dump_config() { LOG_CLIMATE(TAG, "Truma Aircon Auto Climate", this); }

void TrumaAirconAutoClimate::control(const climate::ClimateCall &call) {
  auto aircon_auto = this->parent_->get_aircon_auto();
  // Start from the pending target, so a temperature sent just before is not overwritten.
  float temp = temp_code_to_decimal(aircon_auto->pending_target_temp(), AIRCON_AUTO_TEMPERATURE_DEFAULT);

  if (call.get_target_temperature().has_value()) {
    temp = *call.get_target_temperature();
  }

  if (call.get_mode().has_value() && *call.get_mode() == climate::CLIMATE_MODE_OFF) {
    temp = AIRCON_AUTO_OFF;
  }

  aircon_auto->action_set_temp(temp);
}

climate::ClimateTraits TrumaAirconAutoClimate::traits() {
  auto traits = climate::ClimateTraits();
  traits.add_feature_flags(climate::CLIMATE_SUPPORTS_CURRENT_TEMPERATURE);
  traits.set_supported_modes({climate::CLIMATE_MODE_OFF, climate::CLIMATE_MODE_AUTO});
  traits.set_visual_min_temperature(AIRCON_AUTO_TEMPERATURE_MIN);
  traits.set_visual_max_temperature(AIRCON_AUTO_TEMPERATURE_MAX);
  traits.set_visual_target_temperature_step(AIRCON_AUTO_TEMPERATURE_STEP);
  traits.set_visual_current_temperature_step(AIRCON_AUTO_CURRENT_TEMPERATURE_STEP);
  return traits;
}

}  // namespace truma_inetbox
}  // namespace esphome
