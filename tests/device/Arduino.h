#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#define RTC_DATA_ATTR
constexpr int GPIO_NUM_36 = 36, LOW = 0, INPUT_PULLUP = 1;

struct String : std::string {
  using std::string::string;
  String(const std::string& s) : std::string(s) {}
  String(int n) : std::string(std::to_string(n)) {}
  bool startsWith(const char* prefix) const { return find(prefix) == 0; }
  int indexOf(const char* text, int start = 0) const { return int(find(text, start)); }
  String substring(int start, int end) const { return substr(start, end - start); }
  bool isEmpty() const { return empty(); }
};

struct {
  void begin(int) {}
  void println(String) {}
} Serial;

using esp_sleep_wakeup_cause_t = int;
enum { ESP_SLEEP_WAKEUP_UNDEFINED, ESP_SLEEP_WAKEUP_EXT0, ESP_SLEEP_WAKEUP_TIMER };
struct DeepSleep {};
struct {
  int wake;
  uint32_t now;
  uint64_t timer_us;
  bool manual_resume;
  std::string requested_image;
} device;

inline void pinMode(int, int) {}
int digitalRead(int);
inline uint32_t millis() { return device.now; }
inline void delay(int ms) { device.now += ms; }
inline int esp_sleep_get_wakeup_cause() { return device.wake; }
inline void esp_sleep_enable_timer_wakeup(uint64_t us) { device.timer_us = us; }
inline void esp_sleep_enable_ext0_wakeup(int, int) {}
inline void esp_deep_sleep_start() { throw DeepSleep{}; }
