// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include <atomic>

#include "TrumaStausFrameStorage.h"
#include "TrumaStructs.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace truma_inetbox {

class TrumaiNetBoxApp;

// Cross-task flags: `update_submit` is called from the main loop (user actions),
// `update_submitted` and the set_status override run on the LIN eventTask_.
// std::atomic<bool> guarantees safe transitions; the `update_status_` struct
// itself is briefly accessed from both tasks (see comment in TrumaStausFrameStorage).
template<typename T, typename TResponse>
class TrumaStausFrameResponseStorage : public TrumaStausFrameStorage<T>, public Parented<TrumaiNetBoxApp> {
 public:
  void reset() override {
    TrumaStausFrameStorage<T>::reset();
    this->update_status_prepared_.store(false);
    this->update_status_unsubmitted_.store(false);
    this->update_status_stale_.store(false);
  }
  virtual bool can_update() { return this->data_valid_.load(); }
  virtual TResponse *update_prepare() = 0;
  // Also marks the buffer prepared: after a status frame clears `stale`, update_prepare() must keep the buffer
  // with this change instead of copying `data_` again.
  void update_submit() {
    this->update_status_prepared_.store(true);
    this->update_status_unsubmitted_.store(true);
  }
  bool has_update() const { return this->update_status_unsubmitted_.load(); }
  void set_status(T val) override {
    TrumaStausFrameStorage<T>::set_status(val);
    this->update_status_stale_.store(false);
  };
  virtual void create_update_data(StatusFrame *response, uint8_t *response_len, uint8_t command_counter) = 0;

 protected:
  // Called by create_update_data() before it reads `update_status_`: an update_submit() from the main loop during
  // the copy stays pending and goes out with the next request. `stale` is set first, so update_prepare() never sees
  // both flags clear in between and copies `data_` over the buffer.
  inline void update_submitted() {
    this->update_status_stale_.store(true);
    this->update_status_prepared_.store(false);
    this->update_status_unsubmitted_.store(false);
  }

  // Prepared means `update_status_` holds a change not yet sent, on top of a copy of `data_`.
  std::atomic<bool> update_status_prepared_{false};
  // Prepared means an update is already awaiting fetch from CP plus.
  std::atomic<bool> update_status_unsubmitted_{false};
  // I have submitted my update request to CP plus, but I have not received an update with new heater values from CP
  // plus.
  std::atomic<bool> update_status_stale_{false};
  TResponse update_status_;
};

}  // namespace truma_inetbox
}  // namespace esphome