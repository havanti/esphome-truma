// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "esphome/core/component.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/truma_inetbox/version.h"

namespace esphome {
namespace truma_inetbox {

class TrumaVersionTextSensor : public Component, public text_sensor::TextSensor {
 public:
  void setup() override { this->publish_state(TRUMA_INETBOX_VERSION); }
  void dump_config() override;
};

}  // namespace truma_inetbox
}  // namespace esphome
