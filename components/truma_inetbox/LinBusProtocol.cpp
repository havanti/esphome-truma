// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#include "LinBusProtocol.h"
#include <array>
#include "esphome/core/alloc_helpers.h"
#include "esphome/core/log.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace truma_inetbox {

static const char *const TAG = "truma_inetbox.LinBusProtocol";

// LIN Transport Protocol multi-frame split (ISO 17987-2 PCI bytes).
// First frame carries the first 5 payload bytes after the PCI header,
// every consecutive frame carries up to 6 payload bytes.
static constexpr uint8_t LIN_TP_FIRST_FRAME_DATA_LEN = 5;
static constexpr uint8_t LIN_TP_CONSECUTIVE_FRAME_DATA_LEN = 6;

static constexpr uint8_t LIN_NAD_BROADCAST = 0x7F;
static constexpr uint8_t LIN_SID_RESPONSE = 0x40;
static constexpr uint8_t LIN_SID_ASSIGN_NAD = 0xB0;
static constexpr uint8_t LIN_SID_ASSIGN_NAD_RESPONSE = LIN_SID_ASSIGN_NAD | LIN_SID_RESPONSE;
static constexpr uint8_t LIN_SID_READ_BY_IDENTIFIER = 0xB2;
static constexpr uint8_t LIN_SID_READ_BY_IDENTIFIER_RESPONSE = LIN_SID_READ_BY_IDENTIFIER | LIN_SID_RESPONSE;
static constexpr uint8_t LIN_SID_HEARTBEAT = 0xB9;
static constexpr uint8_t LIN_SID_HEARTBEAT_RESPONSE = LIN_SID_HEARTBEAT | LIN_SID_RESPONSE;

// Negative response: PCI 3, SID 0x7F, requested SID, error code (see 4.2.6.1 Read by identifier).
static constexpr uint8_t LIN_SID_NEGATIVE_RESPONSE = 0x7F;
static constexpr uint8_t LIN_NEGATIVE_RESPONSE_LEN = 3;
static constexpr uint8_t LIN_NRC_SUBFUNCTION_NOT_SUPPORTED = 0x12;

// PCI byte: upper nibble is the frame type.
static constexpr uint8_t LIN_PCI_TYPE_MASK = 0xF0;
static constexpr uint8_t LIN_PCI_SINGLE_FRAME = 0x00;
static constexpr uint8_t LIN_PCI_FIRST_FRAME = 0x10;
static constexpr uint8_t LIN_PCI_CONSECUTIVE_FRAME = 0x20;

void LinBusProtocol::lin_reset_device(){
    // clear any messages in send queue of LinBus Protocol handler.
  xQueueReset(this->updates_to_send_);
}

void LinBusProtocol::prepare_update_msg_(const std::array<uint8_t, 8> &message) {
  if (xQueueSend(this->updates_to_send_, message.data(), 0) != pdPASS) {
    ESP_LOGE(TAG, "LIN answer queue full - answer dropped.");
  }
}

bool LinBusProtocol::answer_lin_order_(const uint8_t pid) {
  // Send requested answer
  if (pid == DIAGNOSTIC_FRAME_SLAVE) {
    std::array<uint8_t, 8> update_to_send_;
    if (xQueueReceive(this->updates_to_send_, update_to_send_.data(), 0) == pdPASS) {
      this->write_lin_answer_(update_to_send_.data(), (uint8_t) update_to_send_.size());
      return true;
    }
  }
  return false;
}

void LinBusProtocol::lin_message_received_(const uint8_t pid, const uint8_t *message, uint8_t length) {
  if (pid == DIAGNOSTIC_FRAME_MASTER) {
    {
      bool my_node_address = message[0] == this->lin_node_address_;
      bool broadcast_address = message[0] == LIN_NAD_BROADCAST;
      if (!my_node_address && !broadcast_address) {
        // A master request to another node ends any answer still pending for us: the master will not
        // poll 0x3D for us any more, and a late answer would collide with the other node's response.
        if (this->has_update_to_send_()) {
          xQueueReset(this->updates_to_send_);
          ESP_LOGW(TAG, "Pending LIN answer dropped: master addressed NAD %02X.", message[0]);
        }
        return;
      }
    }
    if (length < 3) {
      ESP_LOGE(TAG, "LIN Protocol issue: Diagnostic frame too short (%u bytes).", length);
      return;
    }
    uint8_t protocol_control_information = message[1];
    if ((protocol_control_information & LIN_PCI_TYPE_MASK) == LIN_PCI_SINGLE_FRAME) {
      // Single Frame mode
      {
        // End any open Multi frame mode message
        this->multi_pdu_message_expected_size_ = 0;
        this->multi_pdu_message_len_ = 0;
        this->multi_pdu_message_frame_counter_ = 0;
      }
      this->lin_msg_diag_single_(message, length);
    } else if ((protocol_control_information & LIN_PCI_TYPE_MASK) == LIN_PCI_FIRST_FRAME) {
      // First Frame of multi PDU message
      this->lin_msg_diag_first_(message, length);
    } else if ((protocol_control_information & LIN_PCI_TYPE_MASK) == LIN_PCI_CONSECUTIVE_FRAME) {
      // Consecutive Frames
      if (this->lin_msg_diag_consecutive_(message, length)) {
        this->lin_msg_diag_multi_();
      }
    }
  }
}

bool LinBusProtocol::is_matching_identifier_(const uint8_t *message) {
  auto lin_identifier = this->lin_identifier();
  return message[0] == lin_identifier[0] && message[1] == lin_identifier[1] && message[2] == lin_identifier[2] &&
         message[3] == lin_identifier[3];
}

void LinBusProtocol::lin_msg_diag_single_(const uint8_t *message, uint8_t length) {
  bool my_node_address = message[0] == this->lin_node_address_;
  bool broadcast_address = message[0] == LIN_NAD_BROADCAST;

  uint8_t message_length = message[1];
  uint8_t service_identifier = message[2];
  if (message_length > 6) {
    ESP_LOGE(TAG, "LIN Protocol issue: Single frame message too long.");
    // ignore invalid message
    return;
  }

  if (service_identifier == LIN_SID_READ_BY_IDENTIFIER && message_length == 6) {
    if (this->is_matching_identifier_(&message[4])) {
      // I have observed the following identifiers:
      // broadcast_address:
      // - 0x00 - response lin_identifier[0:4] + 0x00 /* Hardware revision*/
      // my_node_address:
      // - 0x20 - displayed version
      // - 0x22 - unknown, read by newer CP Plus firmware only (03.00.01 reads 0x00 and 0x20)
      auto identifier = message[3];
      std::array<uint8_t, 8> response = this->lin_empty_response_;
      response[0] = this->lin_node_address_;

      std::array<uint8_t, 5> identifier_response = {};
      const uint8_t identifier_len = this->lin_read_field_by_identifier_(identifier, &identifier_response);
      if (identifier_len > 0) {
        response[1] = identifier_len + 1; /* PCI: SID + data bytes */
        response[2] = LIN_SID_READ_BY_IDENTIFIER_RESPONSE;
        std::copy(identifier_response.begin(), identifier_response.begin() + identifier_len, response.begin() + 3);
      } else {
        // Not supported - Negative response (see 4.2.6.1 Read by identifier)
        response[1] = LIN_NEGATIVE_RESPONSE_LEN;
        response[2] = LIN_SID_NEGATIVE_RESPONSE;
        response[3] = LIN_SID_READ_BY_IDENTIFIER;
        response[4] = LIN_NRC_SUBFUNCTION_NOT_SUPPORTED;
      }
      this->prepare_update_msg_(response);
    }
  } else if (my_node_address && service_identifier == LIN_SID_HEARTBEAT && message_length >= 5) {
    // if (message[3] == 0x00 && message[4] == 0x1F && message[5] == 0x00 && message[6] == 0x00) {
    std::array<uint8_t, 8> response = this->lin_empty_response_;
    response[0] = this->lin_node_address_;
    response[1] = 2; /* bytes length*/
    response[2] = LIN_SID_HEARTBEAT_RESPONSE;
    response[3] = 0x00;
    this->prepare_update_msg_(response);

    this->lin_heartbeat();
    //}
  } else if (broadcast_address && service_identifier == LIN_SID_ASSIGN_NAD && message_length == 6) {
    if (this->is_matching_identifier_(&message[3])) {
      ESP_LOGI(TAG, "Assigned new SID %02X", message[7]);

      // send response with old node address.
      std::array<uint8_t, 8> response = this->lin_empty_response_;
      response[0] = this->lin_node_address_;
      response[1] = 1; /* bytes length*/
      response[2] = LIN_SID_ASSIGN_NAD_RESPONSE;

      this->prepare_update_msg_(response);
      this->lin_node_address_ = message[7];
    }
  } else {
    if (my_node_address) {
      ESP_LOGD(TAG, "SID %02X  MY  - %s - Unhandled", service_identifier, format_hex_pretty(message, length).c_str());
    } else if (broadcast_address) {
      ESP_LOGD(TAG, "SID %02X  BC  - %s - Unhandled", service_identifier, format_hex_pretty(message, length).c_str());
    }
  }
}

void LinBusProtocol::lin_msg_diag_first_(const uint8_t *message, uint8_t length) {
  uint8_t protocol_control_information = message[1];
  // LIN TP multi-frame length: lower nibble of PCI is upper 4 bits of length, message[2] is lower 8 bits.
  // NOTE: parentheses required — `<<` binds tighter than `&`.
  uint16_t message_length = ((protocol_control_information & 0x0F) << 8) + message[2];
  if (message_length < 7) {
    ESP_LOGE(TAG, "LIN Protocol issue: Multi frame message too short.");
    // ignore invalid message
    return;
  }
  if (message_length > sizeof(this->multi_pdu_message_)) {
    ESP_LOGE(TAG, "LIN Protocol issue: Multi frame message too long.");
    // ignore invalid message
    return;
  }
  this->multi_pdu_message_expected_size_ = message_length;
  this->multi_pdu_message_len_ = 0;
  this->multi_pdu_message_frame_counter_ = 1;

  // Copy received message over to `multi_pdu_message_` buffer.
  for (size_t i = 3; i < 8; i++) {
    this->multi_pdu_message_[this->multi_pdu_message_len_++] = message[i];
  }
}

bool LinBusProtocol::lin_msg_diag_consecutive_(const uint8_t *message, uint8_t length) {
  if (this->multi_pdu_message_len_ >= this->multi_pdu_message_expected_size_) {
    // ignore, because i don't await a consecutive frame
    return false;
  }
  uint8_t protocol_control_information = message[1];
  uint8_t frame_counter = protocol_control_information & 0x0F;
  if (frame_counter != this->multi_pdu_message_frame_counter_) {
    // ignore, because i don't await this consecutive frame
    return false;
  }
  this->multi_pdu_message_frame_counter_++;
  if (this->multi_pdu_message_frame_counter_ > 0x0F) {
    // Frame counter has only 4 bit and wraps around.
    this->multi_pdu_message_frame_counter_ = 0x00;
  }

  // Copy received message over to `multi_pdu_message_` buffer.
  for (uint8_t i = 2; i < 8; i++) {
    if (this->multi_pdu_message_len_ < this->multi_pdu_message_expected_size_) {
      this->multi_pdu_message_[this->multi_pdu_message_len_++] = message[i];
    }
  }

  // Check if this was the last consecutive message.
  return this->multi_pdu_message_len_ == this->multi_pdu_message_expected_size_;
}

void LinBusProtocol::lin_msg_diag_multi_() {
  ESP_LOGD(TAG, "Multi package request  %s",
           format_hex_pretty(this->multi_pdu_message_, this->multi_pdu_message_len_).c_str());

  uint8_t answer_len = 0;
  // Ask handling class what to answer to this request.
  auto answer = this->lin_multiframe_received(this->multi_pdu_message_, this->multi_pdu_message_len_, &answer_len);
  if (answer_len > 0) {
    ESP_LOGD(TAG, "Multi package response %s", format_hex_pretty(answer, answer_len).c_str());

    std::array<uint8_t, 8> response = this->lin_empty_response_;
    if (answer_len <= 6) {
      // Single Frame response - first frame
      response[0] = this->lin_node_address_;
      response[1] = answer_len; /* bytes length */
      response[2] = answer[0] | LIN_SID_RESPONSE;
      for (uint8_t i = 1; i < answer_len; i++) {
        response[i + 2] = answer[i];
      }
      this->prepare_update_msg_(response);
    } else {
      // Multi Frame response
      response[0] = this->lin_node_address_;
      // LIN TP first-frame: 12-bit length = (response[1] & 0x0F)<<8 | response[2].
      // answer_len is uint8_t so upper 4 bits are always 0.
      response[1] = 0x10;
      response[2] = answer_len;
      response[3] = answer[0] | LIN_SID_RESPONSE;
      for (uint8_t i = 1; i < LIN_TP_FIRST_FRAME_DATA_LEN; i++) {
        response[i + 3] = answer[i];
      }
      this->prepare_update_msg_(response);

      // Multi Frame response - consecutive frames carry the remaining payload.
      uint16_t answer_position = LIN_TP_FIRST_FRAME_DATA_LEN;
      uint8_t answer_frame_counter = 0;
      while (answer_position < answer_len) {
        response = this->lin_empty_response_;
        response[0] = this->lin_node_address_;
        response[1] = ((answer_frame_counter + 1) & 0x0F) | 0x20;
        for (uint8_t i = 0; i < LIN_TP_CONSECUTIVE_FRAME_DATA_LEN; i++) {
          if (answer_position < answer_len) {
            response[i + 2] = answer[answer_position++];
          }
        }
        this->prepare_update_msg_(response);
        answer_frame_counter++;
      }
    }
  }
}

}  // namespace truma_inetbox
}  // namespace esphome