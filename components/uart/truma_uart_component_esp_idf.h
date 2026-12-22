// SPDX-License-Identifier: GPL-3.0-only
// Modified copy of the uart component of ESPHome - https://github.com/esphome/esphome
// Taken over from esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#ifdef USE_ESP32_FRAMEWORK_ESP_IDF

#include "uart_component_esp_idf.h"

namespace esphome {
namespace uart {

class truma_IDFUARTComponent : public IDFUARTComponent {
 public:
  // `uart_event_queue_` is always available in IDFUARTComponent (not conditional).
  volatile QueueHandle_t *get_uart_event_queue() { return &this->uart_event_queue_; }
};

}  // namespace uart
}  // namespace esphome

#endif  // USE_ESP32_FRAMEWORK_ESP_IDF
