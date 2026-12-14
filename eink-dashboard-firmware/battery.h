#pragma once

#include <stdint.h>
#include "inkconfig.h"

inline int get_estimated_remaining_battery_percentage(double voltage)
{
  const double min_voltage = 3.72;
  const double max_voltage = 4.2;
  if (!(voltage > min_voltage)) return 0;
  if (voltage >= max_voltage) return 100;
  return static_cast<int>((voltage - min_voltage) / (max_voltage - min_voltage) * 100 + 0.5);
}

inline uint64_t refresh_interval_seconds(int percent)
{
  uint64_t seconds = EINK_REFRESH_INTERVAL_S;
  if (percent < 50 && seconds < EINK_BELOW_50_INTERVAL_S) seconds = EINK_BELOW_50_INTERVAL_S;
  if (percent < 25 && seconds < EINK_BELOW_25_INTERVAL_S) seconds = EINK_BELOW_25_INTERVAL_S;
  if (percent < 10 && seconds < EINK_BELOW_10_INTERVAL_S) seconds = EINK_BELOW_10_INTERVAL_S;
  return seconds;
}

void log_battery(double voltage, bool print_history);
