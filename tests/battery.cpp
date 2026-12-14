#include <cassert>
#include "battery.h"

int main()
{
  assert(get_estimated_remaining_battery_percentage(3.5) == 0);
  assert(get_estimated_remaining_battery_percentage(4.3) == 100);
  for (int percent = 0; percent <= 100; ++percent) {
    double voltage = 3.72 + 0.0048 * percent;
    assert(get_estimated_remaining_battery_percentage(voltage) == percent);
    int hours = percent >= 50 ? 3 : percent >= 25 ? 6 : percent >= 10 ? 12 : 24;
    assert(refresh_interval_seconds(percent) == hours * 3600ULL);
  }
  assert(refresh_interval_seconds(0) * 1000000ULL == 86400000000ULL);
}
