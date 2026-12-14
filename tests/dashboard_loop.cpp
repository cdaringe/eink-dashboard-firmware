#include <cassert>
#include "inkconfig.cpp"

#include "eink-dashboard-firmware.ino.cpp"

void log_battery(double, bool) {}
void MenuView::show() {}
void MenuView::follow(int) {}
void MenuView::wait_until_idle() const {}
void MenuView::show_loading(int row) { assert(row == 1); }

int digitalRead(int)
{
  // Move to Resume Loop, then double-tap.
  const auto t = millis();
  const bool pressed = (100 <= t && t < 160) || (500 <= t && t < 560) ||
                       (650 <= t && t < 710);
  return device.manual_resume && pressed ? LOW : 1;
}

void wake(int cause, const char* expected, bool manual_resume = false)
{
  // Rebuild the menu on every wake. Only the RTC rotation index survives.
  cleanup_menu_items();
  device = {cause, 0, 0, manual_resume, ""};
  try {
    setup();
    assert(false && "wake must end in deep sleep");
  } catch (DeepSleep&) {
    assert(device.requested_image == std::string(DASHBOARD_BASE_URL) + expected);
    assert(device.timer_us == EINK_REFRESH_INTERVAL_S * 1000000ULL);
    if (cause == ESP_SLEEP_WAKEUP_EXT0) {
      assert(device.now == (manual_resume ? 710u : 30000u));
    }
  }
}

int main()
{
  wake(ESP_SLEEP_WAKEUP_UNDEFINED, "/b");
  for (bool manual : {false, true}) {
    wake(ESP_SLEEP_WAKEUP_EXT0, "/b", manual);
    wake(ESP_SLEEP_WAKEUP_TIMER, "/c");
    wake(ESP_SLEEP_WAKEUP_TIMER, "/a");
    wake(ESP_SLEEP_WAKEUP_TIMER, "/b");
  }
  cleanup_menu_items();
}
