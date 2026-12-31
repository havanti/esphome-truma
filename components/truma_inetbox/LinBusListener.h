// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include <atomic>

#include "LinBusLog.h"
#include "esphome/core/component.h"
#include "esphome/components/uart/uart.h"

#ifdef USE_ESP32
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#endif  // USE_ESP32

namespace esphome {
namespace truma_inetbox {

static constexpr size_t TRUMA_MSG_QUEUE_LENGTH = 6;
static constexpr size_t TRUMA_LOG_QUEUE_LENGTH = 6;

static constexpr uint8_t DIAGNOSTIC_FRAME_MASTER = 0x3c;
static constexpr uint8_t DIAGNOSTIC_FRAME_SLAVE = 0x3d;
// Experimental: seen on the Combi 4 bus only (issue #25). Forwarded regardless of master/slave classification.
static constexpr uint8_t LIN_PID_STATUS_2 = 0x22;
// Read-only: vent mode in byte 5 (issue #25). Forwarded regardless of master/slave classification.
static constexpr uint8_t LIN_PID_COMMAND_STATUS = 0x20;
// Combi 4 heater status (issue #25), only used to tag very verbose log lines.
static constexpr uint8_t LIN_PID_STATUS_1 = 0x21;
// LIN node address of the heater in diagnostic frames.
static constexpr uint8_t LIN_NAD_HEATER = 0x01;
// Experimental, Combi D legacy protocol only: heater status, flag byte 1 bit 1 = 230 V present.
// Sent by the heater (slave checksum), so forwarded regardless of master/slave classification.
static constexpr uint8_t LIN_PID_HEATER_STATUS_LEGACY = 0x16;

enum class LIN_CHECKSUM { LIN_CHECKSUM_VERSION_1, LIN_CHECKSUM_VERSION_2 };

struct QUEUE_LIN_MSG {
  uint8_t current_PID;
  uint8_t data[8];
  uint8_t len;
};

class LinBusListener : public PollingComponent, public uart::UARTDevice {
 public:
  float get_setup_priority() const override { return setup_priority::DATA; }

  void dump_config() override;
  void setup() override;
  void update() override;
#ifdef USE_ESP32_FRAMEWORK_ESP_IDF
  // Stops the UART task before the uart component deletes the driver (and with it the event queue) on shutdown.
  void on_shutdown() override;
#endif  // USE_ESP32_FRAMEWORK_ESP_IDF

  void set_lin_checksum(LIN_CHECKSUM val) { this->lin_checksum_ = val; }
  void set_cs_pin(GPIOPin *pin) { this->cs_pin_ = pin; }
  void set_fault_pin(GPIOPin *pin) { this->fault_pin_ = pin; }
  void set_observer_mode(bool val) { this->observer_mode_ = val; }
  bool get_lin_bus_fault() { return fault_on_lin_bus_reported_ > LIN_FAULT_REPORT_TICKS; }
  // micros() of the last frame with a valid checksum, 0 before the first. Every frame starts with a header from the
  // CP Plus, so this shows it is alive even when it does not address us.
  uint32_t get_last_valid_frame() const { return this->last_valid_frame_.load(std::memory_order_relaxed); }

  void process_lin_msg_queue(TickType_t xTicksToWait);
  void process_log_queue(TickType_t xTicksToWait);

 protected:
  LIN_CHECKSUM lin_checksum_ = LIN_CHECKSUM::LIN_CHECKSUM_VERSION_2;
  GPIOPin *cs_pin_ = nullptr;
  GPIOPin *fault_pin_ = nullptr;
  bool observer_mode_ = false;
  // Written by the UART task, read by the main loop.
  std::atomic<uint32_t> last_valid_frame_{0};

  // Must only be called from uartEventTask_ — not ISR-safe, not main-loop-safe.
  void write_lin_answer_(const uint8_t *data, uint8_t len);
  bool check_for_lin_fault_();
  virtual bool answer_lin_order_(const uint8_t pid) = 0;
  virtual void lin_message_received_(const uint8_t pid, const uint8_t *message, uint8_t length) = 0;
  // Reads every available UART byte through the LIN state machine. Called by uartEventTask_ and by
  // host-side test harnesses that feed bytes without an ESP32 UART.
  void onReceive_();

 private:
  // Microseconds per UART Baud
  uint32_t time_per_baud_;
  static constexpr uint8_t frame_length_ = 8 /* bits */ + 1 /* Start bit */ + 2 /* Stop bits */;
  // A data byte more than this many UART frames after the previous one ends the frame (timeout).
  static constexpr float FIRST_BYTE_TIMEOUT_FRAMES = 5.0f;
  // Microseconds until the next data byte counts as timed out
  uint32_t time_per_first_byte_;

  // Fault pin: reported after this many consecutive faulty ticks, logged every LIN_FAULT_LOG_EVERY ticks.
  // On overflow the counter restarts at LIN_FAULT_COUNTER_RESTART instead of 0, so the fault stays reported.
  static constexpr uint8_t LIN_FAULT_REPORT_TICKS = 3;
  static constexpr uint8_t LIN_FAULT_LOG_EVERY = 3;
  static constexpr uint8_t LIN_FAULT_COUNTER_RESTART = 0x0F;
  static_assert(LIN_FAULT_COUNTER_RESTART > LIN_FAULT_REPORT_TICKS && LIN_FAULT_COUNTER_RESTART % LIN_FAULT_LOG_EVERY == 0,
                "restart value must keep the fault reported and the log cadence");
  uint8_t fault_on_lin_bus_reported_ = 0;
  bool can_write_lin_answer_ = false;

  enum read_state {
    READ_STATE_BREAK,
    READ_STATE_SYNC,
    READ_STATE_SID,
    READ_STATE_DATA,
    READ_STATE_ACT,
  };
  read_state current_state_ = READ_STATE_BREAK;
  uint8_t current_PID_with_parity_ = 0x00;
  uint8_t current_PID_ = 0x00;
  bool current_PID_order_answered_ = false;
  bool current_data_valid = true;
  uint8_t current_data_count_ = 0;
  // up to 8 byte data frame + CRC
  uint8_t current_data_[9] = {};
  uint32_t last_data_received_ = 0;
  // micros() of the last byte stored in current_data_. last_data_received_ also moves without reading a byte.
  uint32_t last_frame_byte_ = 0;

  void current_state_reset_() {
    this->current_state_ = READ_STATE_BREAK;
    this->current_PID_with_parity_ = 0x00;
    this->current_PID_ = 0x00;
    this->current_PID_order_answered_ = false;
    this->current_data_valid = true;
    this->current_data_count_ = 0;
    memset(this->current_data_, 0, sizeof(this->current_data_));
  };
  void read_lin_frame_();
  void clear_uart_buffer_();
  void setup_framework();

  // Declaration order matters: storage → static-queue-struct → handle.
  // xQueueCreateStatic initialises the storage internally; BSS zero-init is sufficient.
  uint8_t lin_msg_static_queue_storage[TRUMA_MSG_QUEUE_LENGTH * sizeof(QUEUE_LIN_MSG)];
  StaticQueue_t lin_msg_static_queue_;
  QueueHandle_t lin_msg_queue_ =
      xQueueCreateStatic(/* uxQueueLength */ TRUMA_MSG_QUEUE_LENGTH,
                         /* uxItemSize */ sizeof(QUEUE_LIN_MSG),
                         /* pucQueueStorageBuffer */ lin_msg_static_queue_storage, &lin_msg_static_queue_);

#if ESPHOME_LOG_LEVEL > ESPHOME_LOG_LEVEL_NONE
  uint8_t log_static_queue_storage[TRUMA_LOG_QUEUE_LENGTH * sizeof(QUEUE_LOG_MSG)];
  StaticQueue_t log_static_queue_;
  QueueHandle_t log_queue_ =
      xQueueCreateStatic(/* uxQueueLength */ TRUMA_LOG_QUEUE_LENGTH,
                         /* uxItemSize */ sizeof(QUEUE_LOG_MSG),
                         /* pucQueueStorageBuffer */ log_static_queue_storage, &log_static_queue_);
#endif

#ifdef USE_ESP32
  TaskHandle_t eventTaskHandle_{nullptr};
  static void eventTask_(void *args);
#endif  // USE_ESP32
#ifdef USE_ESP32_FRAMEWORK_ESP_IDF
  TaskHandle_t uartEventTaskHandle_{nullptr};
  QueueHandle_t uart_event_queue_{nullptr};  // own driver event queue, the stock uart installs the driver without one
  static void uartEventTask_(void *args);
#endif  // USE_ESP32_FRAMEWORK_ESP_IDF
};

}  // namespace truma_inetbox
}  // namespace esphome