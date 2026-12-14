#pragma once

#include <atomic>
#include "Inkplate.h"
#include "dashboard.h"

class MenuView {
public:
  MenuView(Inkplate& display, const MenuItem* items, int count)
    : display_(display), items_(items), count_(count) {}

  void show();
  void show_loading(int row);
  void follow(int row);
  void wait_until_idle() const;

private:
  static constexpr int text_size = 2;
  static constexpr int row_height = 8 * text_size;
  static constexpr int char_width = 6 * text_size;
  static constexpr int text_x = 60;
  static constexpr int guide_y = 68;
  static constexpr int first_row_y = guide_y + 2 * row_height;
  static constexpr int pointer_x = 20;

  void move_pointer(int row);
  enum class Refresh { Full, Partial };
  void refresh(Refresh mode);
  void present();
  static void refresh_task(void* context);

  Inkplate& display_;
  const MenuItem* items_;
  const int count_;
  Refresh mode_ = Refresh::Full;
  int rendered_row_ = -1;
  std::atomic<bool> busy_{false};
};
