#include <Arduino.h>
#include <Preferences.h>
#include <time.h>
#include "battery.h"

// A bounded flash history survives deep sleep and a fully discharged battery.
void log_battery(double voltage, bool print_history)
{
  constexpr uint32_t capacity = 256;
  Preferences history;
  if (!history.begin("battery", false)) {
    Serial.println("Cannot open battery history");
    return;
  }

  uint32_t count = history.getUInt("count", 0);
  char key[12];
  snprintf(key, sizeof(key), "v%u", count % capacity);
  // Store seconds since power-up and millivolts in one NVS integer.
  uint32_t mv = voltage > 0 && voltage < 10 ? uint32_t(voltage * 1000 + 0.5) : 0;
  uint64_t sample = (uint64_t(time(nullptr)) << 32) | mv;
  if (history.putULong64(key, sample) && history.putUInt("count", count + 1)) {
    ++count;
  } else {
    Serial.println("Cannot save battery reading");
  }

  if (print_history) {
    Serial.println("sample,seconds,millivolts,percent");
    for (uint32_t i = count > capacity ? count - capacity : 0; i < count; ++i) {
      snprintf(key, sizeof(key), "v%u", i % capacity);
      uint64_t reading = history.getULong64(key);
      uint32_t millivolts = uint32_t(reading);
      Serial.printf("%u,%u,%u,%d\n", i, uint32_t(reading >> 32), millivolts,
                    get_estimated_remaining_battery_percentage(millivolts / 1000.0));
    }
    Serial.flush();
  }
  history.end();
}
