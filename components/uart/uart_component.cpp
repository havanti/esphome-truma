// SPDX-License-Identifier: GPL-3.0-only
// Modified copy of the uart component of ESPHome - https://github.com/esphome/esphome
// Taken over from esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "uart_component.h"

namespace esphome {
namespace uart {

static const char *const TAG = "uart";
// How long a blocking read waits for the requested bytes.
static constexpr uint32_t UART_READ_WAIT_MS = 100;

bool UARTComponent::check_read_timeout_(size_t len) {
  if (this->available() >= len)
    return true;

  uint32_t start_time = millis();
  while (this->available() < len) {
    if (millis() - start_time > UART_READ_WAIT_MS) {
      ESP_LOGE(TAG, "Reading from UART timed out at byte %u!", (unsigned) this->available());
      return false;
    }
    yield();
  }
  return true;
}

}  // namespace uart
}  // namespace esphome
