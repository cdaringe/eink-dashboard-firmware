#pragma once
enum { WIFI_OFF, WIFI_MODE_STA, WL_CONNECTED };
struct {
  int state = WIFI_OFF;
  void mode(int mode) { state = mode; }
  void begin(const char*, const char*) { state = WL_CONNECTED; }
  int status() const { return state; }
} WiFi;
