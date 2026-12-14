#pragma once
enum { INKPLATE_1BIT, INKPLATE_3BIT };
struct Inkplate {
  explicit Inkplate(int) {}
  void begin() {}
  void selectDisplayMode(int) {}
  void setRotation(int) {}
  void setTextColor(int, int) {}
  void setTextSize(int) {}
  void setCursor(int, int) {}
  void clearDisplay() {}
  void println(String) {}
  void display() {}
  double readBattery() { return 4.2; }
  struct {
    bool drawPngFromWeb(void*, int, int, int) { return true; }
  } image;
};
