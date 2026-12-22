// SPDX-License-Identifier: GPL-3.0-only
// Modified copy of the uart component of ESPHome - https://github.com/esphome/esphome
// Taken over from esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"
#include "esphome/components/switch/switch.h"

#include <vector>

namespace esphome {
namespace uart {

class UARTSwitch : public switch_::Switch, public UARTDevice, public Component {
 public:
  void loop() override;

  void set_data(const std::vector<uint8_t> &data) { data_ = data; }
  void set_send_every(uint32_t send_every) { this->send_every_ = send_every; }

  void dump_config() override;

 protected:
  void write_command_();
  void write_state(bool state) override;
  std::vector<uint8_t> data_;
  uint32_t send_every_;
  uint32_t last_transmission_;
};

}  // namespace uart
}  // namespace esphome
