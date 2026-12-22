// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "esphome/components/climate/climate.h"
#include "esphome/core/component.h"
#include "esphome/components/truma_inetbox/TrumaiNetBoxApp.h"

namespace esphome {
namespace truma_inetbox {

// AUTO on the CP Plus (climate automatic, heater and aircon together). Experimental, writing is not
// confirmed on hardware.
class TrumaAirconAutoClimate : public Component, public climate::Climate, public Parented<TrumaiNetBoxApp> {
 public:
  void setup() override;
  void dump_config() override;
  void control(const climate::ClimateCall &call) override;
  climate::ClimateTraits traits() override;
};

}  // namespace truma_inetbox
}  // namespace esphome
