// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "esphome/core/log.h"

namespace esphome {
namespace truma_inetbox {

enum class TRUMA_BINARY_SENSOR_TYPE {
  UNKNOWN,

  HEATER_ROOM,
  HEATER_WATER,
  HEATER_GAS,
  HEATER_DIESEL,
  HEATER_MIX_1,
  HEATER_MIX_2,
  HEATER_ELECTRICITY,
  HEATER_HAS_ERROR,
  HEATING_DEMAND,
  HEATER_MAINS_POWER,

  TIMER_ACTIVE,
  TIMER_ROOM,
  TIMER_WATER,

  AIRCON_AUTO_ACTIVE,
};

#ifdef ESPHOME_LOG_HAS_CONFIG
inline const char *enum_to_c_str(const TRUMA_BINARY_SENSOR_TYPE val) {
  switch (val) {
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_ROOM:
      return "HEATER_ROOM";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_WATER:
      return "HEATER_WATER";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_GAS:
      return "HEATER_GAS";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_DIESEL:
      return "HEATER_DIESEL";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_MIX_1:
      return "HEATER_MIX_1";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_MIX_2:
      return "HEATER_MIX_2";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_ELECTRICITY:
      return "HEATER_ELECTRICITY";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_HAS_ERROR:
      return "HEATER_HAS_ERROR";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATING_DEMAND:
      return "HEATING_DEMAND";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::HEATER_MAINS_POWER:
      return "HEATER_MAINS_POWER";
      break;

    case TRUMA_BINARY_SENSOR_TYPE::TIMER_ACTIVE:
      return "TIMER_ACTIVE";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::TIMER_ROOM:
      return "TIMER_ROOM";
      break;
    case TRUMA_BINARY_SENSOR_TYPE::TIMER_WATER:
      return "TIMER_WATER";
      break;

    case TRUMA_BINARY_SENSOR_TYPE::AIRCON_AUTO_ACTIVE:
      return "AIRCON_AUTO_ACTIVE";
      break;
    default:
      return "";
      break;
  }
}
#endif // ESPHOME_LOG_HAS_CONFIG

}  // namespace truma_inetbox
}  // namespace esphome