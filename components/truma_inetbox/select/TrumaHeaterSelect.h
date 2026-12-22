// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "enum.h"
#include "esphome/components/select/select.h"
#include "esphome/components/truma_inetbox/TrumaiNetBoxApp.h"

namespace esphome {
namespace truma_inetbox {


class TrumaHeaterSelect : public Component, public select::Select, public Parented<TrumaiNetBoxApp> {
 public:
  void setup() override;
  void dump_config() override;

  void set_type(TRUMA_SELECT_TYPE val) { this->type_ = val; }

 protected:
  TRUMA_SELECT_TYPE type_;

  void control(const std::string &value) override;

 private:
};
}  // namespace truma_inetbox
}  // namespace esphome