// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "esphome/core/log.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/truma_inetbox/TrumaiNetBoxApp.h"

namespace esphome {
namespace truma_inetbox {
enum class TRUMA_SENSOR_TYPE {
  UNKNOWN,
  CURRENT_ROOM_TEMPERATURE,
  CURRENT_WATER_TEMPERATURE,
  TARGET_ROOM_TEMPERATURE,
  TARGET_WATER_TEMPERATURE,
  HEATING_MODE,
  ELECTRIC_POWER_LEVEL,
  ENERGY_MIX,
  OPERATING_STATUS,
  HEATER_ERROR_CODE,
  PID22_BYTE0,
  PID22_BYTE1,
  VENT_MODE,
  AIRCON_AUTO_TARGET_TEMPERATURE,
};

#ifdef ESPHOME_LOG_HAS_CONFIG
inline const char *enum_to_c_str(const TRUMA_SENSOR_TYPE val) {
  switch (val) {
    case TRUMA_SENSOR_TYPE::CURRENT_ROOM_TEMPERATURE:
      return "CURRENT_ROOM_TEMPERATURE";
      break;
    case TRUMA_SENSOR_TYPE::CURRENT_WATER_TEMPERATURE:
      return "CURRENT_WATER_TEMPERATURE";
      break;
    case TRUMA_SENSOR_TYPE::TARGET_ROOM_TEMPERATURE:
      return "TARGET_ROOM_TEMPERATURE";
      break;
    case TRUMA_SENSOR_TYPE::TARGET_WATER_TEMPERATURE:
      return "TARGET_WATER_TEMPERATURE";
      break;
    case TRUMA_SENSOR_TYPE::HEATING_MODE:
      return "HEATING_MODE";
      break;
    case TRUMA_SENSOR_TYPE::ELECTRIC_POWER_LEVEL:
      return "ELECTRIC_POWER_LEVEL";
      break;
    case TRUMA_SENSOR_TYPE::ENERGY_MIX:
      return "ENERGY_MIX";
      break;
    case TRUMA_SENSOR_TYPE::OPERATING_STATUS:
      return "OPERATING_STATUS";
      break;
    case TRUMA_SENSOR_TYPE::HEATER_ERROR_CODE:
      return "HEATER_ERROR_CODE";
      break;
    case TRUMA_SENSOR_TYPE::PID22_BYTE0:
      return "PID22_BYTE0";
      break;
    case TRUMA_SENSOR_TYPE::PID22_BYTE1:
      return "PID22_BYTE1";
      break;
    case TRUMA_SENSOR_TYPE::VENT_MODE:
      return "VENT_MODE";
      break;
    case TRUMA_SENSOR_TYPE::AIRCON_AUTO_TARGET_TEMPERATURE:
      return "AIRCON_AUTO_TARGET_TEMPERATURE";
      break;
    default:
      return "";
      break;
  }
}
#endif // ESPHOME_LOG_HAS_CONFIG

class TrumaSensor : public Component, public sensor::Sensor, public Parented<TrumaiNetBoxApp> {
 public:
  void setup() override;
  void dump_config() override;

  void set_type(TRUMA_SENSOR_TYPE val) { this->type_ = val; }

 protected:
  TRUMA_SENSOR_TYPE type_;

 private:
};
}  // namespace truma_inetbox
}  // namespace esphome