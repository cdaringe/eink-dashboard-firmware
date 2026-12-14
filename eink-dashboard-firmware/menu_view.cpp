#include "menu_view.h"

void MenuView::show()
{
  display_.clearDisplay();
  display_.setTextColor(1, 0);
  display_.setTextSize(4);
  display_.setCursor(text_x, 20);
  display_.print("MENU");

  display_.setTextSize(text_size);
  display_.setCursor(text_x, guide_y);
  display_.print("Tap to move   Double-tap to select   Hold 1s to sleep");

  for (int row = 0; row < count_; ++row) {
    display_.setCursor(text_x, first_row_y + row * row_height);
    display_.print(items_[row].title);
  }
  move_pointer(0);
  refresh(Refresh::Full);
}

void MenuView::move_pointer(int row)
{
  if (rendered_row_ == row) return;
  if (rendered_row_ >= 0) {
    display_.fillRect(pointer_x, first_row_y + rendered_row_ * row_height,
                      char_width, row_height, 0);
  }
  display_.setCursor(pointer_x, first_row_y + row * row_height);
  display_.print(">");
  rendered_row_ = row;
}

void MenuView::follow(int row)
{
  // Only the newest selection matters when the panel finishes refreshing.
  if (busy_ || row == rendered_row_) return;

  move_pointer(row);
  refresh(Refresh::Partial);
}

void MenuView::show_loading(int row)
{
  wait_until_idle();
  // Include any pending pointer movement in the same update as the message.
  move_pointer(row);

  const char* title = items_[row].title;
  constexpr char prefix[] = "Loading selection: ";
  const int message_width = (strlen(prefix) + strlen(title) + 2) * char_width;
  const bool wrap = text_x + message_width > display_.width();
  int y = first_row_y + (count_ + 1) * row_height;
  if (y + (wrap ? 2 : 1) * row_height > display_.height()) {
    // A tall menu can reuse the instruction area without covering any items.
    y = guide_y;
    display_.fillRect(0, y, display_.width(), 2 * row_height, 0);
  }

  display_.setCursor(text_x, y);
  display_.print(prefix);
  if (wrap) display_.setCursor(pointer_x, y + row_height);
  display_.print("'");
  display_.print(title);
  display_.print("'");
  display_.partialUpdate();
}

void MenuView::refresh(Refresh mode)
{
  // The worker owns the framebuffer until the refresh completes.
  mode_ = mode;
  busy_ = true;
  if (xTaskCreatePinnedToCore(refresh_task, "menu refresh", 4096, this, 1, nullptr, 0) != pdPASS) {
    present();
  }
}

void MenuView::refresh_task(void* context)
{
  static_cast<MenuView*>(context)->present();
  vTaskDelete(nullptr);
}

void MenuView::present()
{
  if (mode_ == Refresh::Full) {
    display_.display();
  } else {
    // The Inkplate driver periodically performs a full refresh to clear ghosting.
    display_.partialUpdate();
  }
  busy_ = false;
}

void MenuView::wait_until_idle() const
{
  while (busy_) delay(10);
}
