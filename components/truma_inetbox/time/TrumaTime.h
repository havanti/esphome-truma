// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "esphome/components/time/real_time_clock.h"
#include "esphome/components/truma_inetbox/TrumaiNetBoxApp.h"

namespace esphome {
namespace truma_inetbox {

class TrumaTime : public time::RealTimeClock, public Parented<TrumaiNetBoxApp> {
 public:
  void setup() override;
  void update() override;
  void dump_config() override;

  bool read_time();

  void set_auto_disable(bool val) { this->auto_disable_ = val; }

 protected:
  bool auto_disable_ = false;
  uint8_t auto_disable_count_ = 3;

 private:
};
}  // namespace truma_inetbox
}  // namespace esphome