// SPDX-License-Identifier: GPL-3.0-only
// Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
// Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
// Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

#pragma once

#include <array>
#include <atomic>
#include <cstring>

#include "TrumaStausFrameStorage.h"
#include "TrumaStructs.h"
#include "esphome/core/helpers.h"

namespace esphome {
namespace truma_inetbox {

class TrumaiNetBoxApp;

// Updates kept until the CP Plus acknowledges them. It reads several in a row and acknowledges each seconds later
// (CP Plus 4.04.01: 2 to 19 s, an original iNet Box had three open at once).
static constexpr uint8_t UPDATES_SENT_KEPT = 4;
// An acknowledge later than this no longer counts: the counter of its update may be in use again.
static constexpr uint32_t UPDATE_ACK_TIMEOUT_MS = 60 * 1000;

// Cross-task flags: `update_submit` is called from the main loop (user actions),
// `update_submitted`, `update_acknowledged` and the set_status override run on the LIN eventTask_.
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
    this->update_status_rejected_.store(false);
    for (auto &sent : this->updates_sent_) {
      sent.open = false;
    }
  }
  virtual bool can_update() { return this->data_valid_.load(); }
  virtual TResponse *update_prepare() = 0;
  // Also marks the buffer prepared: after a status frame clears `stale`, update_prepare() must keep the buffer
  // with this change instead of copying `data_` again.
  void update_submit() {
    this->update_status_prepared_.store(true);
    this->update_status_unsubmitted_.store(true);
  }
  // Nothing goes out while a refusal waits to be handled: a pending update may still carry the refused values.
  bool has_update() const { return this->update_status_unsubmitted_.load() && !this->update_status_rejected_.load(); }
  // LIN event task: the CP Plus acknowledged the frame with this counter. False: not an update sent from here.
  bool update_acknowledged(uint8_t command_counter, bool okay) {
    const uint32_t now = millis();
    UpdateSent *acknowledged = nullptr;
    bool others_open = false;
    for (auto &sent : this->updates_sent_) {
      // Overdue: its acknowledge got lost.
      sent.open = sent.open && now - sent.sent_at < UPDATE_ACK_TIMEOUT_MS;
      if (!sent.open) {
        continue;
      }
      if (acknowledged == nullptr && sent.command_counter == command_counter) {
        acknowledged = &sent;
      } else {
        others_open = true;
      }
    }
    if (acknowledged == nullptr) {
      return false;
    }
    acknowledged->open = false;
    if (!this->update_status_rejected_.load()) {
      if (!okay) {
        // The CP Plus changed nothing. Updates still open were built on this one: update() waits for their
        // acknowledges before it takes the refused values out again.
        this->update_rejected_ = *acknowledged;
        this->update_rejected_at_.store(now);
        this->update_rejected_waits_.store(others_open);
        this->update_status_rejected_.store(true);
      }
    } else if (okay && static_cast<int32_t>(acknowledged->sent_at - this->update_rejected_.sent_at) > 0) {
      // The CP Plus took an update built on the refused one, so it holds those values now: nothing to take out.
      this->update_status_rejected_.store(false);
    } else {
      this->update_rejected_waits_.store(others_open);
    }
    return true;
  }
  // Main loop, where the actions write `update_status_`.
  void update() {
    const bool waits = this->update_rejected_waits_.load() &&
                       millis() - this->update_rejected_at_.load() < UPDATE_ACK_TIMEOUT_MS;
    if (this->update_status_rejected_.load() && !waits) {
      const UpdateSent &rejected = this->update_rejected_;
      const TResponse before = this->update_status_;
      // Commands given since the refused update went out were built on its values, whether they are still pending
      // or went out themselves.
      bool resend = this->update_status_unsubmitted_.load();
      if (resend || memcmp(&before, &rejected.update, sizeof(TResponse)) != 0) {
        this->update_rebase_(rejected.update, rejected.origin);
        // What went out already was refused as it is: it goes out again only if that changed it.
        resend = resend || memcmp(&before, &this->update_status_, sizeof(TResponse)) != 0;
      }
      if (resend) {
        this->update_submit();
      } else {
        this->update_status_ = rejected.origin;
      }
      this->update_status_origin_ = rejected.origin;
      // Listeners get the last status again, in case they show what was asked for.
      this->data_updated_.store(true);
      this->update_status_rejected_.store(false);
    }
    TrumaStausFrameStorage<T>::update();
  }
  void set_status(T val) override {
    TrumaStausFrameStorage<T>::set_status(val);
    this->update_status_stale_.store(false);
  };
  virtual void create_update_data(StatusFrame *response, uint8_t *response_len, uint8_t command_counter) = 0;

 protected:
  // Called by create_update_data() before it reads `update_status_`: an update_submit() from the main loop during
  // the copy stays pending and goes out with the next request. `stale` is set first, so update_prepare() never sees
  // both flags clear in between and copies `data_` over the buffer.
  inline void update_submitted(uint8_t command_counter) {
    this->update_status_stale_.store(true);
    this->update_status_prepared_.store(false);
    this->update_status_unsubmitted_.store(false);
    UpdateSent &sent = this->updates_sent_[this->updates_sent_next_++ % UPDATES_SENT_KEPT];
    sent.update = this->update_status_;
    sent.origin = this->update_status_origin_;
    sent.command_counter = command_counter;
    sent.sent_at = millis();
    sent.open = true;
    this->update_status_origin_ = this->update_status_;
  }
  // Main loop: `update_status_` holds commands built on the refused update `rejected`, which was built on `origin`.
  // Take the refused values out of it. Default: it stays as it is, so a pending command gets its one try with them.
  virtual void update_rebase_(const TResponse &rejected, const TResponse &origin) {}

  struct UpdateSent {
    TResponse update;
    // What it was built on.
    TResponse origin;
    uint8_t command_counter;
    uint32_t sent_at;
    // Not acknowledged yet.
    bool open{false};
  };

  // Prepared means `update_status_` holds a change not yet sent, on top of a copy of `data_`.
  std::atomic<bool> update_status_prepared_{false};
  // Prepared means an update is already awaiting fetch from CP plus.
  std::atomic<bool> update_status_unsubmitted_{false};
  // I have submitted my update request to CP plus, but I have not received an update with new heater values from CP
  // plus.
  std::atomic<bool> update_status_stale_{false};
  // The CP Plus refused `update_rejected_`, update() has not handled it yet.
  std::atomic<bool> update_status_rejected_{false};
  // Updates sent after it are not acknowledged yet.
  std::atomic<bool> update_rejected_waits_{false};
  std::atomic<uint32_t> update_rejected_at_{0};
  TResponse update_status_;
  // What `update_status_` is built on: the copy of `data_` update_prepare() made or the update sent before. Not `data_`
  // itself, which may be older than an update the CP Plus has accepted.
  TResponse update_status_origin_;
  // LIN event task only.
  std::array<UpdateSent, UPDATES_SENT_KEPT> updates_sent_{};
  uint8_t updates_sent_next_{0};
  // Written on the LIN event task while `update_status_rejected_` is clear, read in update() while it is set.
  UpdateSent update_rejected_{};
};

}  // namespace truma_inetbox
}  // namespace esphome