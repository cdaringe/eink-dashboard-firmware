#pragma once

#include <Arduino.h>

struct MenuItem {
  char title[64];
  char uri[128];
};

extern MenuItem* menu_items;
extern int menu_item_count;

bool load_menu_items_from_api();
void cleanup_menu_items();
const char* get_current_dashboard_kind();
const char* get_or_advance_dashboard_kind();
void write_dashboard_uri_string(double voltage, const char* dashboard_uri, char* uri512buff);
void msg_debug(String text, int delay_ms = 0);
