// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/truma_inetbox/TrumaiNetBoxApp.h"

namespace esphome {
namespace truma_inetbox {

class TrumaCpPlusBinarySensor : public PollingComponent,
                                public binary_sensor::BinarySensor,
                                public Parented<TrumaiNetBoxApp> {
 public:
  void update() override;
  void dump_config() override;

 protected:
  // Last request timestamp that already timed out; stays "disconnected" until a newer one arrives.
  uint32_t timed_out_request_{0};
};
}  // namespace truma_inetbox
}  // namespace esphome