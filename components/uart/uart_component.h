// SPDX-License-Identifier: GPL-3.0-only
// Modified copy of the uart component of ESPHome - https://github.com/esphome/esphome
// Taken over from esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include <vector>
#include <cstring>
#include "esphome/core/defines.h"
#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"

namespace esphome {
namespace uart {

enum UARTParityOptions {
  UART_CONFIG_PARITY_NONE,
  UART_CONFIG_PARITY_EVEN,
  UART_CONFIG_PARITY_ODD,
};


const LogString *parity_to_str(UARTParityOptions parity);

class UARTComponent {
 public:
  void write_array(const std::vector<uint8_t> &data) { this->write_array(&data[0], data.size()); }
  void write_byte(uint8_t data) { this->write_array(&data, 1); };
  void write_str(const char *str) {
    const auto *data = reinterpret_cast<const uint8_t *>(str);
    this->write_array(data, strlen(str));
  };

  virtual void write_array(const uint8_t *data, size_t len) = 0;

  bool read_byte(uint8_t *data) { return this->read_array(data, 1); };
  virtual bool peek_byte(uint8_t *data) = 0;
  virtual bool read_array(uint8_t *data, size_t len) = 0;

  /// Return available number of bytes.
  virtual size_t available() = 0;
  /// Block until all bytes have been written to the UART bus.
  virtual void flush() = 0;

  virtual void set_rx_full_threshold(size_t rx_full_threshold) {}
  virtual void set_rx_timeout(size_t rx_timeout) {}
  virtual void load_settings(bool dump_config) {}
  virtual void load_settings() { this->load_settings(true); }

  void set_tx_pin(InternalGPIOPin *tx_pin) { this->tx_pin_ = tx_pin; }
  void set_rx_pin(InternalGPIOPin *rx_pin) { this->rx_pin_ = rx_pin; }
  void set_rx_buffer_size(size_t rx_buffer_size) { this->rx_buffer_size_ = rx_buffer_size; }
  size_t get_rx_buffer_size() { return this->rx_buffer_size_; }

  void set_stop_bits(uint8_t stop_bits) { this->stop_bits_ = stop_bits; }
  uint8_t get_stop_bits() const { return this->stop_bits_; }
  void set_data_bits(uint8_t data_bits) { this->data_bits_ = data_bits; }
  uint8_t get_data_bits() const { return this->data_bits_; }
  void set_parity(UARTParityOptions parity) { this->parity_ = parity; }
  UARTParityOptions get_parity() const { return this->parity_; }
  void set_baud_rate(uint32_t baud_rate) { baud_rate_ = baud_rate; }
  uint32_t get_baud_rate() const { return baud_rate_; }


 protected:
  virtual void check_logger_conflict() = 0;
  bool check_read_timeout_(size_t len = 1);

  InternalGPIOPin *tx_pin_{nullptr};
  InternalGPIOPin *rx_pin_{nullptr};
  size_t rx_buffer_size_{0};
  uint32_t baud_rate_{0};
  uint8_t stop_bits_{0};
  uint8_t data_bits_{0};
  UARTParityOptions parity_{UART_CONFIG_PARITY_NONE};
};

}  // namespace uart
}  // namespace esphome
