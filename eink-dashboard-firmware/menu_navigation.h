#pragma once
#include <stdint.h>

class MenuNavigation {
public:
  enum class Action { Browse, Select, ResumeLoop };

  MenuNavigation(int count, uint32_t now) : count_(count), last_activity_(now) {}

  int row() const { return row_; }

  Action poll(bool pressed, uint32_t now) {
    if (waiting_for_second_tap_ && !pressed_ && now - last_activity_ >= double_tap_ms) {
      row_ = (row_ + 1) % count_;
      waiting_for_second_tap_ = false;
    }

    const uint32_t elapsed = now - last_activity_;
    if (pressed != pressed_ && elapsed >= debounce_ms) {
      pressed_ = pressed;
      last_activity_ = now;
      if (!pressed) return release(elapsed);
    }

    if (now - last_activity_ >= idle_ms) {
      return Action::ResumeLoop;
    }
    return Action::Browse;
  }

private:
  Action release(uint32_t duration) {
    if (duration >= tap_limit_ms) {
      waiting_for_second_tap_ = false;
      return Action::Browse;
    }
    if (waiting_for_second_tap_) return Action::Select;
    waiting_for_second_tap_ = true;
    return Action::Browse;
  }

  static constexpr uint32_t debounce_ms = 30;
  static constexpr uint32_t double_tap_ms = 200;
  static constexpr uint32_t tap_limit_ms = 1000;
  static constexpr uint32_t idle_ms = 30000;

  const int count_;
  int row_ = 0;
  uint32_t last_activity_;
  bool pressed_ = false;
  bool waiting_for_second_tap_ = false;
};
