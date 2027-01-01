// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "LinBusListener.h"
#include "esphome/core/alloc_helpers.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"
#include "helpers.h"
#include "version.h"

namespace esphome {
namespace truma_inetbox {

/* LIN Packet Format:
    _________ __________ _________ ____________ __________
   |         |          |         |           |||         |
   |  Break  |Sync 0x55 |PID byte |Data Bytes |||Checksum |
   |_________|__________|_________|___________|||_________|

   Every byte has start bit and stop bit and it is send LSB first.
   Break - 13 bits of dominant state ("0"), followed by 1 bit recesive state ("1")
   Sync Byte - Byte for Bound rate syncronization, always 0x55
   ID Byte - consist of parity, length and address; parity is determined by LIN standard and depends from address and
   message length Data Bytes - user defined; depend on devices on LIN bus Checksum - inverted 256 checksum; data bytes
   are summed up and then inverted
*/

static const char *const TAG = "truma_inetbox.LinBusListener";

static constexpr uint8_t LIN_BREAK = 0x00;
static constexpr uint8_t LIN_SYNC = 0x55;
// Also used by the truma_log macros in LinBusLog.h.
static constexpr TickType_t QUEUE_WAIT_DONT_BLOCK = 0;

void LinBusListener::dump_config() {
  ESP_LOGCONFIG(TAG, "LinBusListener:");
  ESP_LOGCONFIG(TAG, "  Component version: %s", TRUMA_INETBOX_VERSION);
  LOG_PIN("  CS Pin: ", this->cs_pin_);
  LOG_PIN("  FAULT Pin: ", this->fault_pin_);
  LOG_UPDATE_INTERVAL(this);
  ESP_LOGCONFIG(TAG, "  LIN checksum Version: %d", this->lin_checksum_ == LIN_CHECKSUM::LIN_CHECKSUM_VERSION_1 ? 1 : 2);
  ESP_LOGCONFIG(TAG, "  Observer mode: %s", YESNO(this->observer_mode_));
}

void LinBusListener::setup() {
  ESP_LOGCONFIG(TAG, "Setting up LIN BUS...");
  this->time_per_baud_ = (1000.0f * 1000.0f / this->parent_->get_baud_rate());
  this->time_per_first_byte_ = this->time_per_baud_ * this->frame_length_ * FIRST_BYTE_TIMEOUT_FRAMES;

  if (this->cs_pin_ != nullptr) {
    this->cs_pin_->setup();
  }

  if (this->fault_pin_ != nullptr) {
    this->fault_pin_->setup();
  }

  // call device specific function
  this->setup_framework();

#if ESPHOME_LOG_LEVEL > ESPHOME_LOG_LEVEL_NONE
  assert(this->log_queue_ != 0);

  // Register interval to submit log messages
  this->set_interval("logmsg", 50, [this]() { this->process_log_queue(QUEUE_WAIT_DONT_BLOCK); });
#endif  // ESPHOME_LOG_LEVEL > ESPHOME_LOG_LEVEL_NONE

  if (this->cs_pin_ != nullptr) {
    // Keep the transceiver awake in observer mode too: sending is blocked in software
    // (write_lin_answer_), a sleeping transceiver would also stop receiving.
    this->cs_pin_->digital_write(true);
  }
}

void LinBusListener::update() { this->check_for_lin_fault_(); }

void LinBusListener::write_lin_answer_(const uint8_t *data, uint8_t len) {
  QUEUE_LOG_MSG log_msg = QUEUE_LOG_MSG();
  if (!this->can_write_lin_answer_) {
    log_msg.type = QUEUE_LOG_MSG_TYPE::ERROR_LIN_ANSWER_CAN_WRITE_LIN_ANSWER;
    TRUMA_LOGE(log_msg);
    return;
  }
  this->can_write_lin_answer_ = false;
  if (len > 8) {
    log_msg.type = QUEUE_LOG_MSG_TYPE::ERROR_LIN_ANSWER_TOO_LONG;
    TRUMA_LOGE(log_msg);
    return;
  }

  uint8_t data_CRC = 0;
  if (this->lin_checksum_ == LIN_CHECKSUM::LIN_CHECKSUM_VERSION_1 || this->current_PID_ == DIAGNOSTIC_FRAME_SLAVE) {
    // LIN checksum V1
    data_CRC = data_checksum(data, len, 0);
  } else {
    // LIN checksum V2
    data_CRC = data_checksum(data, len, this->current_PID_with_parity_);
  }

  // I am answering too quick ~50-60us after stop bit. Normal communication has a ~100us pause (second stop bits).
  // The heater is answering after ~500-600us.
  // If there is any issue I might have to add a delay here.
  // Check when last byte was read from buffer and wait at least one baud time.
  // It is working when I answer quicker.

  if (!this->observer_mode_) {
    this->current_PID_order_answered_ = true;
    this->write_array(data, len);
    this->write(data_CRC);
  }

  log_msg.type = QUEUE_LOG_MSG_TYPE::VERBOSE_LIN_ANSWER_RESPONSE;
  log_msg.current_PID = this->current_PID_;
  for (uint8_t i = 0; i < len; i++) {
    log_msg.data[i] = data[i];
  }
  log_msg.data[len] = data_CRC;
  log_msg.len = len + 1;  // include CRC byte written above
  TRUMA_LOGV(log_msg);
}

// Called from the main loop (update()) and from uartEventTask_ (onReceive_()) without a lock. The state reset
// below only runs while a fault is reported, which needs a configured fault_pin. Frames on a faulty bus are
// dropped anyway, so the unsynchronized access is accepted.
bool LinBusListener::check_for_lin_fault_() {
  // Check if Lin Bus is faulty.
  if (this->fault_pin_ != nullptr) {
    // Fault pin is inverted (HIGH = no fault)
    if (!this->fault_pin_->digital_read()) {
      if (this->fault_on_lin_bus_reported_ < 0xFF) {
        this->fault_on_lin_bus_reported_++;
      } else {
        this->fault_on_lin_bus_reported_ = LIN_FAULT_COUNTER_RESTART;
      }
      if (this->fault_on_lin_bus_reported_ % LIN_FAULT_LOG_EVERY == 0) {
        QUEUE_LOG_MSG log_msg = QUEUE_LOG_MSG();
        log_msg.type = QUEUE_LOG_MSG_TYPE::ERROR_CHECK_FOR_LIN_FAULT_DETECTED;
        TRUMA_LOGE(log_msg);
      }
    } else if (this->get_lin_bus_fault()) {
      this->fault_on_lin_bus_reported_ = 0;
      QUEUE_LOG_MSG log_msg = QUEUE_LOG_MSG();
      log_msg.type = QUEUE_LOG_MSG_TYPE::INFO_CHECK_FOR_LIN_FAULT_FIXED;
      TRUMA_LOGI(log_msg);
    } else {
      this->fault_on_lin_bus_reported_ = 0;
    }
  }

  if (this->get_lin_bus_fault()) {
    this->current_state_reset_();
    // Ignore any data present in buffer
    this->clear_uart_buffer_();
    return true;
  } else {
    return false;
  }
}

void LinBusListener::onReceive_() {
  if (!this->check_for_lin_fault_()) {
    while (this->available()) {
      this->read_lin_frame_();
      this->last_data_received_ = micros();
    }
  }
}

void LinBusListener::read_lin_frame_() {
  uint8_t buf;
  QUEUE_LOG_MSG log_msg = QUEUE_LOG_MSG();

  switch (this->current_state_) {
    case READ_STATE_BREAK:
      // Check if there was an unanswered message before break.
      if (this->current_PID_with_parity_ != 0x00 && this->current_PID_ != 0x00 && this->current_data_valid) {
        if (this->current_data_count_ < 8) {
          log_msg.current_PID = this->current_PID_;
          if (this->current_PID_order_answered_) {
            // Expectation is that I can see an echo of my data from the lin driver chip.
            log_msg.type = QUEUE_LOG_MSG_TYPE::ERROR_READ_LIN_FRAME_UNABLE_TO_ANSWER;
            TRUMA_LOGE_ISR(log_msg);
          } else {
            // Check if the received bytes form a valid complete shorter LIN frame.
            // LIN allows 1-8 data bytes; a frame shorter than 8 bytes is not necessarily an error.
            bool crc_valid = false;
            if (this->current_data_count_ > 1) {
              uint8_t data_length = this->current_data_count_ - 1;
              uint8_t recv_crc = this->current_data_[this->current_data_count_ - 1];
              if (this->lin_checksum_ == LIN_CHECKSUM::LIN_CHECKSUM_VERSION_1 ||
                  (this->current_PID_ == DIAGNOSTIC_FRAME_MASTER || this->current_PID_ == DIAGNOSTIC_FRAME_SLAVE)) {
                crc_valid = (recv_crc == data_checksum(this->current_data_, data_length, 0));
              } else {
                crc_valid = (recv_crc == data_checksum(this->current_data_, data_length, this->current_PID_) ||
                             recv_crc == data_checksum(this->current_data_, data_length, this->current_PID_with_parity_));
              }
            }
            if (crc_valid) {
              // Only noticed at the next byte or break, possibly much later: use the time of its last data byte.
              this->last_valid_frame_.store(this->last_frame_byte_, std::memory_order_relaxed);
              // Valid complete frame with a shorter-than-8-byte payload - log at verbose only.
#ifdef ESPHOME_LOG_HAS_VERBOSE
              log_msg.type = QUEUE_LOG_MSG_TYPE::VERBOSE_READ_LIN_FRAME_MSG;
              for (uint8_t i = 0; i < this->current_data_count_; i++) {
                log_msg.data[i] = this->current_data_[i];
              }
              log_msg.len = this->current_data_count_;
              log_msg.current_data_valid = true;
              log_msg.message_source_know = false;
              log_msg.message_from_master = false;
              TRUMA_LOGV_ISR(log_msg);
#endif  // ESPHOME_LOG_HAS_VERBOSE
            } else {
              // Truly partial frame - data was cut off before the frame completed.
              log_msg.type = QUEUE_LOG_MSG_TYPE::ERROR_READ_LIN_FRAME_LOST_MSG;
              for (uint8_t i = 0; i < this->current_data_count_; i++) {
                log_msg.data[i] = this->current_data_[i];
              }
              log_msg.len = this->current_data_count_;
              TRUMA_LOGE_ISR(log_msg);
            }
          }
        }
      }

      // Reset current state
      this->current_state_reset_();

      // First is Break expected. Arduino platform does not relay BREAK if send as special.
      if (!this->read_byte(&buf) || (buf != LIN_BREAK && buf != LIN_SYNC)) {
        log_msg.type = QUEUE_LOG_MSG_TYPE::VV_READ_LIN_FRAME_BREAK_EXPECTED;
        log_msg.current_PID = buf;
        TRUMA_LOGVV_ISR(log_msg);
      } else {
        if (buf == LIN_BREAK) {
          this->current_state_ = READ_STATE_SYNC;
        } else if (buf == LIN_SYNC) {
          this->current_state_ = READ_STATE_SID;
        }
      }
      break;
    case READ_STATE_SYNC:
      // Second is Sync expected
      if (!this->read_byte(&buf) || buf != LIN_SYNC) {
        log_msg.type = QUEUE_LOG_MSG_TYPE::VV_READ_LIN_FRAME_SYNC_EXPECTED;
        log_msg.current_PID = buf;
        TRUMA_LOGVV_ISR(log_msg);
        this->current_state_ = buf == LIN_BREAK ? READ_STATE_SYNC : READ_STATE_BREAK;
      } else {
        this->current_state_ = READ_STATE_SID;
      }
      break;
    case READ_STATE_SID:
      this->read_byte(&(this->current_PID_with_parity_));
      this->current_PID_ = this->current_PID_with_parity_ & 0x3F;
      if (this->lin_checksum_ == LIN_CHECKSUM::LIN_CHECKSUM_VERSION_2) {
        if (this->current_PID_with_parity_ != (this->current_PID_ | (addr_parity(this->current_PID_) << 6))) {
          log_msg.type = QUEUE_LOG_MSG_TYPE::WARN_READ_LIN_FRAME_SID_CRC;
          log_msg.current_PID = this->current_PID_with_parity_;
          TRUMA_LOGW_ISR(log_msg);
          this->current_data_valid = false;
        }
      }

      if (this->current_data_valid) {
        this->can_write_lin_answer_ = true;

        // Should I response to this PID order? Ask the handling class.
        this->answer_lin_order_(this->current_PID_);
        this->can_write_lin_answer_ = false;
      }

      // Even on error read data.
      this->current_state_ = READ_STATE_DATA;
      break;
    case READ_STATE_DATA: {
      auto current = micros();
      if ((current - this->last_data_received_) > this->time_per_first_byte_) {
        // timeout occurred.
        this->current_state_ = READ_STATE_BREAK;
        return;
      }
      this->read_byte(&buf);
      this->last_frame_byte_ = current;
      this->current_data_[this->current_data_count_] = buf;
      this->current_data_count_++;

      if (this->current_data_count_ >= sizeof(this->current_data_)) {
        // End of data reached. There cannot be more than 9 bytes in a LIN frame.
        this->current_state_ = READ_STATE_ACT;
      }
      break;
    }
    default:
      break;
  }

  if (this->current_state_ == READ_STATE_ACT && this->current_data_count_ > 1) {
    uint8_t data_length = this->current_data_count_ - 1;
    uint8_t data_CRC = this->current_data_[this->current_data_count_ - 1];
    bool message_source_know = false;
    bool message_from_master = true;

    if (this->lin_checksum_ == LIN_CHECKSUM::LIN_CHECKSUM_VERSION_1 ||
        (this->current_PID_ == DIAGNOSTIC_FRAME_MASTER || this->current_PID_ == DIAGNOSTIC_FRAME_SLAVE)) {
      if (data_CRC != data_checksum(this->current_data_, data_length, 0)) {
        log_msg.type = QUEUE_LOG_MSG_TYPE::WARN_READ_LIN_FRAME_LINv1_CRC;
        TRUMA_LOGW_ISR(log_msg);
        this->current_data_valid = false;
      }
      if (this->current_PID_ == DIAGNOSTIC_FRAME_MASTER) {
        message_source_know = true;
        message_from_master = true;
      } else if (this->current_PID_ == DIAGNOSTIC_FRAME_SLAVE) {
        message_source_know = true;
        message_from_master = false;
      }
    } else {
      uint8_t data_CRC_master = data_checksum(this->current_data_, data_length, this->current_PID_);
      uint8_t data_CRC_slave = data_checksum(this->current_data_, data_length, this->current_PID_with_parity_);
      if (data_CRC != data_CRC_master && data_CRC != data_CRC_slave) {
        log_msg.type = QUEUE_LOG_MSG_TYPE::WARN_READ_LIN_FRAME_LINv2_CRC;
        TRUMA_LOGW_ISR(log_msg);
        this->current_data_valid = false;
      }
      message_source_know = true;
      if (data_CRC == data_CRC_slave) {
        message_from_master = false;
      }
    }

#ifdef ESPHOME_LOG_HAS_VERBOSE
    log_msg.type = QUEUE_LOG_MSG_TYPE::VERBOSE_READ_LIN_FRAME_MSG;
    log_msg.current_PID = this->current_PID_;
    for (uint8_t i = 0; i < this->current_data_count_; i++) {
      log_msg.data[i] = this->current_data_[i];
    }
    log_msg.len = this->current_data_count_;
    log_msg.current_data_valid = this->current_data_valid;
    log_msg.message_source_know = message_source_know;
    log_msg.message_from_master = message_from_master;
    TRUMA_LOGV_ISR(log_msg);
#endif  // ESPHOME_LOG_HAS_VERBOSE

    if (this->current_data_valid) {
      this->last_valid_frame_.store(micros(), std::memory_order_relaxed);
    }
    if (this->current_data_valid && (message_from_master || this->current_PID_ == LIN_PID_STATUS_2 ||
                                     this->current_PID_ == LIN_PID_COMMAND_STATUS ||
                                     this->current_PID_ == LIN_PID_HEATER_STATUS_LEGACY)) {
      QUEUE_LIN_MSG lin_msg;
      lin_msg.current_PID = this->current_PID_;
      lin_msg.len = this->current_data_count_ - 1;
      for (uint8_t i = 0; i < lin_msg.len; i++) {
        lin_msg.data[i] = this->current_data_[i];
      }
      if (xQueueSendFromISR(this->lin_msg_queue_, (void *) &lin_msg, nullptr) != pdPASS) {
        // Through the log queue like every other message from this task, a direct log could block it.
        log_msg.type = QUEUE_LOG_MSG_TYPE::WARN_READ_LIN_FRAME_QUEUE_FULL;
        log_msg.current_PID = this->current_PID_;
        TRUMA_LOGW_ISR(log_msg);
      }
    }
    this->current_state_ = READ_STATE_BREAK;
  }
}

void LinBusListener::clear_uart_buffer_() {
  uint8_t buffer;
  while (this->available() && this->read_byte(&buffer)) {
  }
}

void LinBusListener::process_lin_msg_queue(TickType_t xTicksToWait) {
  QUEUE_LIN_MSG lin_msg;
  while (xQueueReceive(this->lin_msg_queue_, &lin_msg, xTicksToWait) == pdPASS) {
    this->lin_message_received_(lin_msg.current_PID, lin_msg.data, lin_msg.len);
  }
}

void LinBusListener::process_log_queue(TickType_t xTicksToWait) {
#if ESPHOME_LOG_LEVEL > ESPHOME_LOG_LEVEL_NONE
  QUEUE_LOG_MSG log_msg;
  while (xQueueReceive(this->log_queue_, &log_msg, xTicksToWait) == pdPASS) {
    auto current_PID = log_msg.current_PID;
    switch (log_msg.type) {
      case QUEUE_LOG_MSG_TYPE::ERROR_LIN_ANSWER_CAN_WRITE_LIN_ANSWER:
        ESP_LOGE(TAG, "Cannot answer LIN because there is no open order from master.");
        break;
      case QUEUE_LOG_MSG_TYPE::ERROR_LIN_ANSWER_TOO_LONG:
        ESP_LOGE(TAG, "LIN answer cannot be longer than 8 bytes.");
        break;
      case QUEUE_LOG_MSG_TYPE::VERBOSE_LIN_ANSWER_RESPONSE:
        if (!this->observer_mode_) {
          ESP_LOGV(TAG, "RESPONSE %02X %s", current_PID, format_hex_pretty(log_msg.data, log_msg.len).c_str());
        } else {
          ESP_LOGV(TAG, "RESPONSE %02X %s - NOT SEND (OBSERVER MODE)", current_PID,
                   format_hex_pretty(log_msg.data, log_msg.len).c_str());
        }
        break;
      case QUEUE_LOG_MSG_TYPE::ERROR_CHECK_FOR_LIN_FAULT_DETECTED:
        ESP_LOGE(TAG, "Fault on LIN BUS detected.");
        break;
      case QUEUE_LOG_MSG_TYPE::INFO_CHECK_FOR_LIN_FAULT_FIXED:
        ESP_LOGI(TAG, "Fault on LIN BUS fixed.");
        break;
      case QUEUE_LOG_MSG_TYPE::ERROR_READ_LIN_FRAME_UNABLE_TO_ANSWER:
        ESP_LOGE(TAG, "PID %02X      order - unable to send response", current_PID);
        break;
      case QUEUE_LOG_MSG_TYPE::ERROR_READ_LIN_FRAME_LOST_MSG:
        if (log_msg.len == 0) {
          ESP_LOGV(TAG, "PID %02X      order no answer", current_PID);
        } else if (log_msg.len < 8) {
          // Logged at VERBOSE: on ESP32-S3 the UART hardware clears the FIFO on break detection,
          // causing the last byte (CRC) of shorter LIN frames to be lost consistently.
          // These frames are typically from non-Truma devices and are not processed by the app.
          ESP_LOGV(TAG, "PID %02X      %s partial data received", current_PID,
                   format_hex_pretty(log_msg.data, log_msg.len).c_str());
        }
        break;
      case QUEUE_LOG_MSG_TYPE::VV_READ_LIN_FRAME_BREAK_EXPECTED:
        ESP_LOGVV(TAG, "0x%02X Expected BREAK not received.", current_PID);
        break;
      case QUEUE_LOG_MSG_TYPE::VV_READ_LIN_FRAME_SYNC_EXPECTED:
        ESP_LOGVV(TAG, "0x%02X Expected SYNC not found.", current_PID);
        break;
      case QUEUE_LOG_MSG_TYPE::WARN_READ_LIN_FRAME_SID_CRC:
        ESP_LOGV(TAG, "0x%02X LIN CRC error on SID.", current_PID);
        break;
      case QUEUE_LOG_MSG_TYPE::WARN_READ_LIN_FRAME_LINv1_CRC:
        ESP_LOGW(TAG, "LIN v1 CRC error");
        break;
      case QUEUE_LOG_MSG_TYPE::WARN_READ_LIN_FRAME_LINv2_CRC:
        ESP_LOGW(TAG, "LIN v2 CRC error");
        break;
      case QUEUE_LOG_MSG_TYPE::WARN_READ_LIN_FRAME_QUEUE_FULL:
        ESP_LOGW(TAG, "LIN message queue full — frame dropped (PID 0x%02X)", current_PID);
        break;
      case QUEUE_LOG_MSG_TYPE::VERBOSE_READ_LIN_FRAME_MSG:
        // Mark the PID of the TRUMA Combi heater as very verbose message.
        if (current_PID == LIN_PID_COMMAND_STATUS || current_PID == LIN_PID_STATUS_1 || current_PID == LIN_PID_STATUS_2 ||
            ((current_PID == DIAGNOSTIC_FRAME_MASTER || current_PID == DIAGNOSTIC_FRAME_SLAVE) &&
             log_msg.data[0] == LIN_NAD_HEATER)) {
          ESP_LOGVV(TAG, "PID %02X      %s %s %s", current_PID, format_hex_pretty(log_msg.data, log_msg.len).c_str(),
                    log_msg.message_source_know ? (log_msg.message_from_master ? " - MASTER" : " - SLAVE") : "",
                    log_msg.current_data_valid ? "" : "INVALID");
        } else {
          ESP_LOGV(TAG, "PID %02X      %s %s %s", current_PID, format_hex_pretty(log_msg.data, log_msg.len).c_str(),
                   log_msg.message_source_know ? (log_msg.message_from_master ? " - MASTER" : " - SLAVE") : "",
                   log_msg.current_data_valid ? "" : "INVALID");
        }
        break;
      default:
        break;
    }
  }
#endif  // ESPHOME_LOG_LEVEL > ESPHOME_LOG_LEVEL_NONE
}

}  // namespace truma_inetbox
}  // namespace esphome
