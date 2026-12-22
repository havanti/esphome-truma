// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include <atomic>

#include "TrumaStausFrameResponseStorage.h"
#include "TrumaStructs.h"

namespace esphome {
namespace truma_inetbox {

class TrumaiNetBoxApp;

class TrumaiNetBoxAppClock : public TrumaStausFrameStorage<StatusFrameClock>, public Parented<TrumaiNetBoxApp> {
 public:
  void dump_data() const override;
#ifdef USE_TIME
  bool can_update() { return this->data_valid_.load(); }
  void update_submit() { this->update_status_unsubmitted_.store(true); }
  bool has_update() const { return this->update_status_unsubmitted_.load(); }
  bool action_write_time();
  void create_update_data(StatusFrame *response, uint8_t *response_len, uint8_t command_counter);

 protected:
  // The behaviour of `update_status_clock_unsubmitted_` is special.
  // Just an update is marked. The actual package is prepared when CP Plus asks for the data in the
  // `lin_multiframe_received` method.
  std::atomic<bool> update_status_unsubmitted_{false};
#else
  constexpr bool has_update() const { return false; }
#endif  // USE_TIME
};

}  // namespace truma_inetbox
}  // namespace esphome