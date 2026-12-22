// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "helpers.h"
#include "esphome/core/alloc_helpers.h"

namespace esphome {
namespace truma_inetbox {

uint8_t addr_parity(const uint8_t PID) {
  uint8_t P0 = ((PID >> 0) + (PID >> 1) + (PID >> 2) + (PID >> 4)) & 1;
  uint8_t P1 = ~((PID >> 1) + (PID >> 3) + (PID >> 4) + (PID >> 5)) & 1;
  return (P0 | (P1 << 1));
}

// sum = 0 LIN 1.X CRC, sum = PID LIN 2.X CRC Enhanced
uint8_t data_checksum(const uint8_t *message, uint8_t length, uint16_t sum) {
  for (uint8_t i = 0; i < length; i++) {
    sum += message[i];

    if (sum >= 256)
      sum -= 255;
  }
  return (~sum);
}

float temp_code_to_decimal(uint16_t val, float zero) {
  if (val == 0) {
    return zero;
  }
  return ((float) val) / TEMP_CODE_SCALE - TEMP_CODE_KELVIN_OFFSET;
}

float water_temp_200_fix(float val) {
  if (val == WATER_TARGET_BOOST_CODE) {
    return WATER_TARGET_BOOST;
  }
  return val;
}

float temp_code_to_decimal(TargetTemp val, float zero) { return temp_code_to_decimal((uint16_t) val, zero); }

TargetTemp decimal_to_temp(uint8_t val) {
  return (TargetTemp) ((((uint16_t) val) + TEMP_CODE_KELVIN_OFFSET) * TEMP_CODE_SCALE);
}

TargetTemp decimal_to_temp(float val) { return (TargetTemp) ((val + TEMP_CODE_KELVIN_OFFSET) * TEMP_CODE_SCALE); }

TargetTemp decimal_to_room_temp(uint8_t val) {
  if (val == 0) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  if (val < ROOM_TARGET_MIN) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  if (val >= ROOM_TARGET_MAX) {
    return TargetTemp::TARGET_TEMP_ROOM_MAX;
  }
  return decimal_to_temp(val);
}

TargetTemp decimal_to_room_temp(float val) {
  if (std::isnan(val)) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  if (val < ROOM_TARGET_MIN) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  if (val >= ROOM_TARGET_MAX) {
    return TargetTemp::TARGET_TEMP_ROOM_MAX;
  }
  return decimal_to_temp(val);
}

TargetTemp decimal_to_aircon_manual_temp(uint8_t val) {
  if (val == 0) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  if (val < AIRCON_MANUAL_TARGET_MIN) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  if (val >= AIRCON_MANUAL_TARGET_MAX) {
    return TargetTemp::TARGET_TEMP_AIRCON_MAX;
  }
  return decimal_to_temp(val);
}

TargetTemp decimal_to_aircon_manual_temp(float val) {
  if (std::isnan(val) || val < 0) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  // Round to whole degrees, like AUTO: truncated, 23.7 °C would become 23.
  return decimal_to_aircon_manual_temp(static_cast<uint8_t>(std::min(std::round(val), static_cast<float>(UINT8_MAX))));
}

TargetTemp decimal_to_aircon_auto_temp(uint8_t val) {
  if (val < AIRCON_AUTO_TEMPERATURE_MIN) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  if (val >= AIRCON_AUTO_TEMPERATURE_MAX) {
    return TargetTemp::TARGET_TEMP_AIRCON_AUTO_MAX;
  }
  return decimal_to_temp(val);
}

TargetTemp decimal_to_aircon_auto_temp(float val) {
  if (std::isnan(val) || val < 0) {
    return TargetTemp::TARGET_TEMP_OFF;
  }
  // Round to whole degrees: the iNet range starts at 17.8 °C, truncated to 17 it would switch AUTO off.
  return decimal_to_aircon_auto_temp(
      static_cast<uint8_t>(std::min(std::round(val), static_cast<float>(AIRCON_AUTO_TEMPERATURE_MAX))));
}

TargetTemp decimal_to_water_temp(uint8_t val) {
  if (val < WATER_TARGET_ECO) {
    return TargetTemp::TARGET_TEMP_OFF;
  } else if (val >= WATER_TARGET_ECO && val < WATER_TARGET_HIGH) {
    return TargetTemp::TARGET_TEMP_WATER_ECO;
  } else if (val >= WATER_TARGET_HIGH && val < WATER_TARGET_BOOST) {
    return TargetTemp::TARGET_TEMP_WATER_HIGH;
  } else {
    return TargetTemp::TARGET_TEMP_WATER_BOOST;
  }
}

TargetTemp decimal_to_water_temp(float val) {
  if (std::isnan(val) || val < WATER_TARGET_ECO) {
    return TargetTemp::TARGET_TEMP_OFF;
  } else if (val >= WATER_TARGET_ECO && val < WATER_TARGET_HIGH) {
    return TargetTemp::TARGET_TEMP_WATER_ECO;
  } else if (val >= WATER_TARGET_HIGH && val < WATER_TARGET_BOOST) {
    return TargetTemp::TARGET_TEMP_WATER_HIGH;
  } else {
    return TargetTemp::TARGET_TEMP_WATER_BOOST;
  }
}

const std::string operating_status_to_str(OperatingStatus val) {
  if (val == OperatingStatus::OPERATING_STATUS_OFF) {
    return "OFF";
  } else if (val == OperatingStatus::OPERATING_STATUS_WARNING) {
    return "WARNING";
  } else if (val == OperatingStatus::OPERATING_STATUS_START_OR_COOL_DOWN) {
    return "START/COOL DOWN";
  } else if (val == OperatingStatus::OPERATING_STATUS_ON_5) {
    return "ON (5)";
  } else if (val == OperatingStatus::OPERATING_STATUS_ON_6) {
    return "ON (6)";
  } else if (val == OperatingStatus::OPERATING_STATUS_ON_7) {
    return "ON (7)";
  } else if (val == OperatingStatus::OPERATING_STATUS_ON_8) {
    return "ON (8)";
  } else if (val == OperatingStatus::OPERATING_STATUS_ON_9) {
    return "ON (9)";
  } else {
    return esphome::str_snprintf("ON %u", 7, (uint8_t) val);
  }
}

ElectricPowerLevel decimal_to_el_power_level(uint16_t val) {
  if (val >= 1800) {
    return ElectricPowerLevel::ELECTRIC_POWER_LEVEL_1800;
  } else if (val >= 900) {
    return ElectricPowerLevel::ELECTRIC_POWER_LEVEL_900;
  } else {
    return ElectricPowerLevel::ELECTRIC_POWER_LEVEL_0;
  }
}

}  // namespace truma_inetbox
}  // namespace esphome