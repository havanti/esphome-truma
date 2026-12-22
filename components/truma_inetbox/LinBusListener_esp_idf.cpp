// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#ifdef USE_ESP32_FRAMEWORK_ESP_IDF
#include "LinBusListener.h"
#include "esphome/core/log.h"
#include "soc/uart_reg.h"
#ifdef CUSTOM_ESPHOME_UART
#include "esphome/components/uart/truma_uart_component_esp_idf.h"
#endif  // CUSTOM_ESPHOME_UART
#include "esphome/components/uart/uart_component_esp_idf.h"

namespace esphome {
namespace truma_inetbox {

#ifdef CUSTOM_ESPHOME_UART
// The uart component of this repository installs the driver with an event queue and hands it out.
using EsphomeUart = uart::truma_IDFUARTComponent;
#else
using EsphomeUart = uart::IDFUARTComponent;
#endif  // CUSTOM_ESPHOME_UART

#ifndef CUSTOM_ESPHOME_UART
// The stock uart keeps its pins in protected members. Reading them needs this accessor; if ESPHome renames them the build fails.
struct StockUartPins : public uart::UARTComponent {
  static int tx(uart::UARTComponent *c) { auto p = c->*(&StockUartPins::tx_pin_); return p != nullptr ? p->get_pin() : -1; }
  static int rx(uart::UARTComponent *c) { auto p = c->*(&StockUartPins::rx_pin_); return p != nullptr ? p->get_pin() : -1; }
  static bool tx_inverted(uart::UARTComponent *c) { auto p = c->*(&StockUartPins::tx_pin_); return p != nullptr && p->is_inverted(); }
  static bool rx_inverted(uart::UARTComponent *c) { auto p = c->*(&StockUartPins::rx_pin_); return p != nullptr && p->is_inverted(); }
};
#endif  // CUSTOM_ESPHOME_UART

static const char *const TAG = "truma_inetbox.LinBusListener";

// Priority 24: above Wi-Fi (23) so LIN BREAK detection is not delayed by network traffic.
static constexpr UBaseType_t UART_EVENT_TASK_PRIORITY = 24;
// Priority 2: low — LIN message processing runs after time-critical UART task.
static constexpr UBaseType_t LIN_EVENT_TASK_PRIORITY = 2;

static constexpr TickType_t QUEUE_WAIT_BLOCKING = portMAX_DELAY;

// Default stack size of 2048 is not enough for the LIN processing.
static constexpr uint32_t LIN_TASK_STACK_SIZE = 4096;
// RX interrupt tuning: fire on the first byte instead of the driver default (120) and after a short
// idle, so the LIN state machine sees every byte without delay.
static constexpr uint8_t UART_RXFIFO_FULL_THRESH = 1;
static constexpr uint8_t UART_RX_TIMEOUT_THRESH = 10;
static constexpr uint8_t UART_TXFIFO_EMPTY_THRESH = 10;  // UART_EMPTY_THRESH_DEFAULT
// How long uartEventTask_ waits for the UART driver's event queue before giving up.
static constexpr uint32_t UART_QUEUE_WAIT_MAX_MS = 5000;
static constexpr int UART_EVENT_QUEUE_SIZE = 20;

void LinBusListener::setup_framework() {
  // uartSetFastReading
  auto uartComp = static_cast<EsphomeUart *>(this->parent_);

  auto uart_num = uartComp->get_hw_serial_number();

  esp_err_t err = ESP_OK;
#ifndef CUSTOM_ESPHOME_UART
  // The stock ESPHome uart installs the driver without an event queue, but BREAK detection needs one. Install the driver
  // again with a queue. The reinstall resets the UART peripheral and drops the pin routing, so the line settings and the
  // pins are applied again from the uart component's configuration.
  err = uart_driver_delete((uart_port_t) uart_num);
  if (err == ESP_OK) {
    err = uart_driver_install((uart_port_t) uart_num, uartComp->get_rx_buffer_size(), 0, UART_EVENT_QUEUE_SIZE,
                              &this->uart_event_queue_, 0);
  }
  if (err == ESP_OK) {
    uart_config_t line = {};
    line.baud_rate = uartComp->get_baud_rate();
    line.data_bits = (uart_word_length_t) (uartComp->get_data_bits() - 5);  // UART_DATA_5_BITS = 0
    line.parity = uartComp->get_parity() == uart::UART_CONFIG_PARITY_NONE   ? UART_PARITY_DISABLE
                  : uartComp->get_parity() == uart::UART_CONFIG_PARITY_EVEN ? UART_PARITY_EVEN
                                                                            : UART_PARITY_ODD;
    line.stop_bits = uartComp->get_stop_bits() == 2 ? UART_STOP_BITS_2 : UART_STOP_BITS_1;
    line.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    line.source_clk = UART_SCLK_DEFAULT;
    err = uart_param_config((uart_port_t) uart_num, &line);
  }
  if (err == ESP_OK) {
    err = uart_set_pin((uart_port_t) uart_num, StockUartPins::tx(uartComp), StockUartPins::rx(uartComp),
                       UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
  }
  if (err == ESP_OK) {
    uint32_t invert = UART_SIGNAL_INV_DISABLE;
    if (StockUartPins::tx_inverted(uartComp))
      invert |= UART_SIGNAL_TXD_INV;
    if (StockUartPins::rx_inverted(uartComp))
      invert |= UART_SIGNAL_RXD_INV;
    if (invert != UART_SIGNAL_INV_DISABLE)
      err = uart_set_line_inverse((uart_port_t) uart_num, invert);
  }
  if (err != ESP_OK) {
    ESP_LOGE(TAG, " -- UART%d reinstall with event queue failed: %s", uart_num, esp_err_to_name(err));
    this->mark_failed();
    return;
  }

#endif  // CUSTOM_ESPHOME_UART

  // Tweak the fifo settings so data is available as soon as the first byte is received.
  // If not it will wait either until fifo is filled or a certain time has passed.
  uart_intr_config_t uart_intr{};
  // uart_intr_config() ORs this into the driver's mask, so BREAK (feeds the UART_BREAK events),
  // PARITY and OVERFLOW from uart_driver_install() stay enabled.
  uart_intr.intr_enable_mask = UART_RXFIFO_FULL_INT_ENA_M | UART_RXFIFO_TOUT_INT_ENA_M;
  uart_intr.rxfifo_full_thresh = UART_RXFIFO_FULL_THRESH;
  uart_intr.rx_timeout_thresh = UART_RX_TIMEOUT_THRESH;
  uart_intr.txfifo_empty_intr_thresh = UART_TXFIFO_EMPTY_THRESH;
  err = uart_intr_config((uart_port_t) uart_num, &uart_intr);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, " -- UART%d interrupt config failed: %s", uart_num, esp_err_to_name(err));
  }

  // The UART interrupt runs on the core that installed the driver, which is the core running setup() (ESPHome's loop
  // task, core 1 on dual-core chips). Keeping both LIN tasks there saves the cross-core wake-up per byte and leaves
  // core 0 to Wi-Fi and Bluetooth, which ESPHome pins to core 0.
  const BaseType_t lin_task_core = xPortGetCoreID();

  // Creating UART event Task
  BaseType_t task_created = xTaskCreatePinnedToCore(LinBusListener::uartEventTask_,
                          "uart_event_task",                      // name
                          LIN_TASK_STACK_SIZE,                    // stack size (in bytes)
                          this,                                   // input params
                          UART_EVENT_TASK_PRIORITY,               // priority
                          &this->uartEventTaskHandle_,            // handle
                          lin_task_core                           // core
  );
  if (task_created != pdPASS) {
    ESP_LOGE(TAG, " -- UART%d Event Task not created!", uart_num);
  }

  // Creating LIN msg event Task
  task_created = xTaskCreatePinnedToCore(LinBusListener::eventTask_,
                          "lin_event_task",                       // name
                          LIN_TASK_STACK_SIZE,                    // stack size (in bytes)
                          this,                                   // input params
                          LIN_EVENT_TASK_PRIORITY,                // priority
                          &this->eventTaskHandle_,                // handle
                          lin_task_core                           // core
  );

  if (task_created != pdPASS) {
    ESP_LOGE(TAG, " -- LIN message Task not created!");
  }
}

void LinBusListener::on_shutdown() {
#ifndef CUSTOM_ESPHOME_UART
  // The stock uart's on_shutdown() runs after this one (reverse setup order) and deletes the driver with its queue.
  if (this->uartEventTaskHandle_ != nullptr) {
    vTaskDelete(this->uartEventTaskHandle_);
    this->uartEventTaskHandle_ = nullptr;
  }
#endif  // CUSTOM_ESPHOME_UART
}

void LinBusListener::uartEventTask_(void *args) {
  LinBusListener *instance = (LinBusListener *) args;
  auto uartComp = static_cast<EsphomeUart *>(instance->parent_);
  auto uart_num = uartComp->get_hw_serial_number();
#ifdef CUSTOM_ESPHOME_UART
  auto uartEventQueue = uartComp->get_uart_event_queue();
#else
  auto uartEventQueue = &instance->uart_event_queue_;
#endif  // CUSTOM_ESPHOME_UART
  // Wait for UART event queue to be initialized. Defensive: the driver is normally installed before this task
  // starts, a missing queue means the UART setup failed.
  uint32_t waited_ms = 0;
  while (*uartEventQueue == nullptr) {
    vTaskDelay(pdMS_TO_TICKS(1));
    if (++waited_ms > UART_QUEUE_WAIT_MAX_MS) {
      ESP_LOGE(TAG, "UART%d event queue not available after %u ms -- UART setup failed?", uart_num,
               (unsigned) UART_QUEUE_WAIT_MAX_MS);
      vTaskDelete(NULL);
      return;
    }
  }
  uart_event_t event;
  for (;;) {
    // Waiting for UART event.
    if (xQueueReceive(*uartEventQueue, (void *) &event, QUEUE_WAIT_BLOCKING)) {
      if (event.type == UART_DATA && instance->available() > 0) {
        instance->onReceive_();
      } else if (event.type == UART_BREAK) {
        // Drain any bytes still in the FIFO before processing the BREAK.
        // The CRC byte of the current frame may arrive in the FIFO at the same time as
        // the BREAK event is queued; without draining, it gets misread as the BREAK byte
        // of the next frame and the frame appears incomplete (partial data warning).
        if (instance->available() > 0) {
          instance->onReceive_();
        }
        // If break is valid, onReceive is called first and handled — state should be waiting for SYNC.
        if (instance->current_state_ != READ_STATE_SYNC) {
          instance->current_state_ = READ_STATE_BREAK;
        }
      }
    }
  }
  vTaskDelete(NULL);
}

void LinBusListener::eventTask_(void *args) {
  LinBusListener *instance = (LinBusListener *) args;
  for (;;) {
    instance->process_lin_msg_queue(QUEUE_WAIT_BLOCKING);
  }
}

}  // namespace truma_inetbox
}  // namespace esphome

#endif  // USE_ESP32_FRAMEWORK_ESP_IDF