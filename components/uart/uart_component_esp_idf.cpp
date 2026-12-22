// SPDX-License-Identifier: GPL-3.0-only
// Modified copy of the uart component of ESPHome - https://github.com/esphome/esphome
// Taken over from esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#ifdef USE_ESP32_FRAMEWORK_ESP_IDF

#include "uart_component_esp_idf.h"
#include "esphome/core/application.h"
#include "esphome/core/defines.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#ifdef USE_LOGGER
#include "esphome/components/logger/logger.h"
#endif

namespace esphome {
namespace uart {
static const char *const TAG = "uart.idf";
// RX flow-control threshold (IDF default UART_FIFO_LEN - 6); hardware flow control itself is off.
static constexpr uint8_t UART_RX_FLOW_CTRL_THRESH = 122;
// Depth of the driver event queue handed to uart_driver_install().
static constexpr int UART_EVENT_QUEUE_SIZE = 20;
// Blocking read timeout; LIN bytes arrive within a few ms or not at all.
static constexpr uint32_t UART_READ_TIMEOUT_MS = 20;

uart_config_t IDFUARTComponent::get_config_() {
  uart_parity_t parity = UART_PARITY_DISABLE;
  if (this->parity_ == UART_CONFIG_PARITY_EVEN) {
    parity = UART_PARITY_EVEN;
  } else if (this->parity_ == UART_CONFIG_PARITY_ODD) {
    parity = UART_PARITY_ODD;
  }

  uart_word_length_t data_bits;
  switch (this->data_bits_) {
    case 5:
      data_bits = UART_DATA_5_BITS;
      break;
    case 6:
      data_bits = UART_DATA_6_BITS;
      break;
    case 7:
      data_bits = UART_DATA_7_BITS;
      break;
    case 8:
      data_bits = UART_DATA_8_BITS;
      break;
    default:
      data_bits = UART_DATA_BITS_MAX;
      break;
  }

  // Zero-init: newer ESP-IDF versions added fields (e.g. sleep-retention flags) to
  // uart_config_t — leaving them uninitialized makes uart_param_config() fail with
  // ESP_ERR_NOT_SUPPORTED ("not able to power down in light sleep") depending on stack garbage.
  uart_config_t uart_config{};
  uart_config.baud_rate = this->baud_rate_;
  uart_config.data_bits = data_bits;
  uart_config.parity = parity;
  uart_config.stop_bits = this->stop_bits_ == 1 ? UART_STOP_BITS_1 : UART_STOP_BITS_2;
  uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  uart_config.source_clk = UART_SCLK_DEFAULT;
  uart_config.rx_flow_ctrl_thresh = UART_RX_FLOW_CTRL_THRESH;

  return uart_config;
}

void IDFUARTComponent::setup() {
  static uart_port_t next_uart_num = UART_NUM_0;
#ifdef USE_LOGGER
  if (logger::global_logger->get_uart_num() == next_uart_num)
    next_uart_num = (uart_port_t)(next_uart_num + 1);
#endif
  if (next_uart_num >= UART_NUM_MAX) {
    ESP_LOGW(TAG, "Maximum number of UART components created already.");
    this->mark_failed();
    return;
  }
  this->uart_num_ = next_uart_num;
  next_uart_num = (uart_port_t)(next_uart_num + 1);
  ESP_LOGCONFIG(TAG, "Setting up UART %u...", this->uart_num_);

  uart_config_t uart_config = this->get_config_();
  esp_err_t err = uart_param_config(this->uart_num_, &uart_config);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "uart_param_config failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }

  err = uart_driver_install(this->uart_num_, this->rx_buffer_size_,
                            0,  // UART TX ring buffer size.
                                // If set to zero, driver will not use TX buffer, TX function will block task until all
                                // data have been sent out.
                            UART_EVENT_QUEUE_SIZE, const_cast<QueueHandle_t *>(&this->uart_event_queue_), 0);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "uart_driver_install failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }

  int8_t tx = this->tx_pin_ != nullptr ? this->tx_pin_->get_pin() : -1;
  int8_t rx = this->rx_pin_ != nullptr ? this->rx_pin_->get_pin() : -1;

  err = uart_set_pin(this->uart_num_, tx, rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "uart_set_pin failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }

  uint32_t invert = 0;
  if (this->tx_pin_ != nullptr && this->tx_pin_->is_inverted())
    invert |= UART_SIGNAL_TXD_INV;
  if (this->rx_pin_ != nullptr && this->rx_pin_->is_inverted())
    invert |= UART_SIGNAL_RXD_INV;

  err = uart_set_line_inverse(this->uart_num_, invert);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "uart_set_line_inverse failed: %s", esp_err_to_name(err));
    this->mark_failed();
    return;
  }
}

void IDFUARTComponent::load_settings(bool dump_config) {
  uart_config_t uart_config = this->get_config_();
  esp_err_t err = uart_param_config(this->uart_num_, &uart_config);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "uart_param_config failed: %s", esp_err_to_name(err));
  }
  if (dump_config) {
    this->dump_config();
  }
}

void IDFUARTComponent::set_rx_full_threshold(size_t rx_full_threshold) {
  uart_set_rx_full_threshold(this->uart_num_, (int) rx_full_threshold);
}

void IDFUARTComponent::set_rx_timeout(size_t rx_timeout) {
  uart_set_rx_timeout(this->uart_num_, (uint8_t) rx_timeout);
}

void IDFUARTComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "UART Bus:");
  ESP_LOGCONFIG(TAG, "  Number: %u", this->uart_num_);
  LOG_PIN("  TX Pin: ", tx_pin_);
  LOG_PIN("  RX Pin: ", rx_pin_);
  if (this->rx_pin_ != nullptr) {
    ESP_LOGCONFIG(TAG, "  RX Buffer Size: %u", this->rx_buffer_size_);
  }
  ESP_LOGCONFIG(TAG, "  Baud Rate: %" PRIu32 " baud", this->baud_rate_);
  ESP_LOGCONFIG(TAG, "  Data Bits: %u", this->data_bits_);
  ESP_LOGCONFIG(TAG, "  Parity: %s", LOG_STR_ARG(parity_to_str(this->parity_)));
  ESP_LOGCONFIG(TAG, "  Stop bits: %u", this->stop_bits_);
  this->check_logger_conflict();
}

void IDFUARTComponent::write_array(const uint8_t *data, size_t len) {
  uart_write_bytes(this->uart_num_, data, len);
}

bool IDFUARTComponent::peek_byte(uint8_t *data) {
  if (!this->check_read_timeout_())
    return false;
  if (this->has_peek_) {
    *data = this->peek_byte_;
  } else {
    int len = uart_read_bytes(this->uart_num_, data, 1, pdMS_TO_TICKS(UART_READ_TIMEOUT_MS));
    if (len == 0) {
      *data = 0;
    } else {
      this->has_peek_ = true;
      this->peek_byte_ = *data;
    }
  }
  return true;
}

bool IDFUARTComponent::read_array(uint8_t *data, size_t len) {
  size_t length_to_read = len;
  if (!this->check_read_timeout_(len))
    return false;
  if (this->has_peek_) {
    length_to_read--;
    *data = this->peek_byte_;
    data++;
    this->has_peek_ = false;
  }
  if (length_to_read > 0)
    uart_read_bytes(this->uart_num_, data, length_to_read, pdMS_TO_TICKS(UART_READ_TIMEOUT_MS));
  return true;
}

size_t IDFUARTComponent::available() {
  size_t available = 0;
  if (uart_get_buffered_data_len(this->uart_num_, &available) != ESP_OK) {
    return 0;
  }
  if (this->has_peek_)
    available++;

  return available;
}

void IDFUARTComponent::flush() {
  ESP_LOGVV(TAG, "    Flushing...");
  uart_wait_tx_done(this->uart_num_, portMAX_DELAY);
}

void IDFUARTComponent::check_logger_conflict() {}

}  // namespace uart
}  // namespace esphome

#endif  // USE_ESP32_FRAMEWORK_ESP_IDF
