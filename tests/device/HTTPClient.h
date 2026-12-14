#pragma once
#include "WiFi.h"

struct HTTPClient {
  String url;
  void begin(String uri) { url = uri; }
  int GET() { return WiFi.status() == WL_CONNECTED ? 200 : -1; }
  std::string getString() { return R"(["a","b","c"])"; }
  String getLocation() { return ""; }
  int getSize() { return 1; }
  void* getStreamPtr() {
    device.requested_image = url.substr(0, url.find('?'));
    return nullptr;
  }
  void end() {}
};
