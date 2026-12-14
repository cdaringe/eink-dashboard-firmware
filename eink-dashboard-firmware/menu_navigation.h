#pragma once
#include <stdint.h>

class MenuNavigation {
public:
  enum class Action { Browse, Select, Sleep };

  MenuNavigation(int count, uint32_t now) : count_(count), last_activity_(now) {}

  int row() const { return row_; }

  Action poll(bool pressed, uint32_t now) {
    if (waiting_for_second_tap_ && !pressed_ && now - last_activity_ >= double_tap_ms) {
      row_ = (row_ + 1) % count_;
      waiting_for_second_tap_ = false;
    }

    if (pressed != pressed_ && now - last_activity_ >= debounce_ms) {
      pressed_ = pressed;
      last_activity_ = now;
      if (pressed) {
        press_time_ = now;
      } else {
        return release(now);
      }
    }

    if (now - last_activity_ >= idle_ms) return Action::Sleep;
    return Action::Browse;
  }

private:
  Action release(uint32_t now) {
    if (now - press_time_ >= long_press_ms) return Action::Sleep;
    if (waiting_for_second_tap_) return Action::Select;
    waiting_for_second_tap_ = true;
    return Action::Browse;
  }

  static constexpr uint32_t debounce_ms = 30;
  static constexpr uint32_t double_tap_ms = 200;
  static constexpr uint32_t long_press_ms = 1000;
  static constexpr uint32_t idle_ms = 30000;

  const int count_;
  int row_ = 0;
  uint32_t last_activity_;
  uint32_t press_time_ = 0;
  bool pressed_ = false;
  bool waiting_for_second_tap_ = false;
};
