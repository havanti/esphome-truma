// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "esphome/core/log.h"

namespace esphome {
namespace truma_inetbox {

enum class TRUMA_NUMBER_TYPE {
  UNKNOWN,

  TARGET_ROOM_TEMPERATURE,
  TARGET_WATER_TEMPERATURE,
  ELECTRIC_POWER_LEVEL,
  
  AIRCON_MANUAL_TEMPERATURE,
  AIRCON_LIGHT,
  AIRCON_AUTO_TEMPERATURE,
};

#ifdef ESPHOME_LOG_HAS_CONFIG
inline const char *enum_to_c_str(const TRUMA_NUMBER_TYPE val) {
  switch (val) {
    case TRUMA_NUMBER_TYPE::TARGET_ROOM_TEMPERATURE:
      return "TARGET_ROOM_TEMPERATURE";
      break;
    case TRUMA_NUMBER_TYPE::TARGET_WATER_TEMPERATURE:
      return "TARGET_WATER_TEMPERATURE";
      break;
    case TRUMA_NUMBER_TYPE::ELECTRIC_POWER_LEVEL:
      return "ELECTRIC_POWER_LEVEL";
      break;

    case TRUMA_NUMBER_TYPE::AIRCON_MANUAL_TEMPERATURE:
      return "AIRCON_MANUAL_TEMPERATURE";
      break;
    case TRUMA_NUMBER_TYPE::AIRCON_LIGHT:
      return "AIRCON_LIGHT";
      break;
    case TRUMA_NUMBER_TYPE::AIRCON_AUTO_TEMPERATURE:
      return "AIRCON_AUTO_TEMPERATURE";
      break;

    default:
      return "";
      break;
  }
}
#endif // ESPHOME_LOG_HAS_CONFIG

}  // namespace truma_inetbox
}  // namespace esphome