// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include "TrumaStructs.h"
#include "helpers.h"

namespace esphome {
namespace truma_inetbox {

inline void status_frame_create_empty(StatusFrame *response, uint8_t message_type, uint8_t message_length,
                                      uint8_t command_counter) {
  response->genericHeader.service_identifier = LIN_SID_READ_STATE_BUFFER | LIN_SID_RESPONSE;
  // Copy header over for this message.
  for (size_t i = 1; i < truma_message_header.size(); i++) {
    response->raw[i] = truma_message_header[i];
  }
  response->genericHeader.header_2 = 'T';
  response->genericHeader.header_3 = 0x01;
  response->genericHeader.message_type = message_type;
  response->genericHeader.message_length = message_length;
  response->genericHeader.command_counter = command_counter;
}

inline void status_frame_calculate_checksum(StatusFrame *response) {
  response->genericHeader.checksum = 0x0;
  response->genericHeader.checksum = data_checksum(&response->raw[STATUS_FRAME_CHECKSUM_START],
                                                   sizeof(StatusFrame) - STATUS_FRAME_CHECKSUM_START, 0);
}

inline void status_frame_create_init(StatusFrame *response, uint8_t *response_len, uint8_t command_counter) {
  status_frame_create_empty(response, STATUS_FRAME_RESPONSE_INIT_REQUEST, 0, command_counter);

  // Init frame is empty.

  status_frame_calculate_checksum(response);
  (*response_len) = sizeof(StatusFrameHeader) + 0;
}

}  // namespace truma_inetbox
}  // namespace esphome