#include <stdint.h>
#include "dashboard.h"
#include "battery.h"

#if !defined(ARDUINO_INKPLATE10) && !defined(ARDUINO_INKPLATE10V2)
#error "Wrong board selection for this example, please select e-radionica Inkplate10 or Soldered Inkplate10 in the boards menu."
#endif

#include "HTTPClient.h"
#include "menu_navigation.h"
#include "menu_view.h"
#include "WiFi.h"

Inkplate display(INKPLATE_3BIT); // grayscale

double battery_voltage;


typedef enum {
  GET_CURRENT,
  GET_FORCED_REFRESH
} RefreshStrategy;

char msgbuff[256];
char uribuff[512];

void clear_buffer(char *buffer, size_t size)
{
  memset(buffer, 0, size); // Clear the buffer by setting all elements to '\0'
}

String resolve_redirect_url(const char* original_uri, const String& location)
{
  // Check if location is absolute URL (contains ://)
  if (location.indexOf("://") > 0) {
    return location; // Already absolute
  }

  // Handle relative URL - need to extract base from original URI
  String original_url = String(original_uri);

  // Find the base URL (protocol + host)
  int protocol_end = original_url.indexOf("://");
  if (protocol_end < 0) {
    return location; // Can't resolve, return as-is
  }

  int path_start = original_url.indexOf("/", protocol_end + 3);
  String base_url;

  if (path_start > 0) {
    base_url = original_url.substring(0, path_start);
  } else {
    base_url = original_url; // No path in original URL
  }

  // Handle different types of relative URLs
  if (location.startsWith("/")) {
    // Absolute path: http://example.com + /new/path
    return base_url + location;
  } else {
    // Relative path: http://example.com/old/ + new/path
    // For simplicity, treat as absolute path
    return base_url + "/" + location;
  }
}

bool is_button_currently_pressed()
{
  return digitalRead(GPIO_NUM_36) == LOW;
}

void browse_menu()
{
  MenuView view(display, menu_items, menu_item_count);
  view.show();
  MenuNavigation menu(menu_item_count, millis());
  using Action = MenuNavigation::Action;

  while (true) {
    const Action action = menu.poll(is_button_currently_pressed(), millis());
    if (action == Action::Select) {
      view.show_loading(menu.row());
      select_menu_item(menu.row());
      return;
    }
    if (action == Action::Sleep) {
      view.wait_until_idle();
      deep_sleep();
      return;
    }
    view.follow(menu.row());
    delay(10);
  }
}

void initialize_fallback_menu()
{
  cleanup_menu_items();

  menu_item_count = 3;
  menu_items = new MenuItem[menu_item_count];

  strlcpy(menu_items[0].title, "Play Next", sizeof(menu_items[0].title));
  strlcpy(menu_items[0].uri, "PLAY_NEXT", sizeof(menu_items[0].uri));

  strlcpy(menu_items[1].title, "Resume Loop", sizeof(menu_items[1].title));
  menu_items[1].uri[0] = '\0';

  strlcpy(menu_items[2].title, "Dashboard Unavailable", sizeof(menu_items[2].title));
  menu_items[2].uri[0] = '\0';
}

void show_dashboard(const char* dashboard_kind)
{
  if (WiFi.status() != WL_CONNECTED) {
    init_wifi();
  }
  write_dashboard_uri_string(battery_voltage, dashboard_kind, uribuff);
  bool decoded = download_png(uribuff) || download_png(EINK_FALLBACK_IMAGE);
  WiFi.mode(WIFI_OFF);
  if (decoded) {
    display.display();
  } else {
    display.selectDisplayMode(INKPLATE_1BIT);
    msg("Dashboard and fallback unavailable");
  }
  deep_sleep();
}

void select_menu_item(int index)
{
  const char* uri = menu_items[index].uri;
  if (strcmp(uri, "PLAY_NEXT") == 0) {
    uri = get_or_advance_dashboard_kind();
  } else if (uri[0] == '\0') {
    uri = get_current_dashboard_kind();
  }
  show_dashboard(uri);
}

void deep_sleep() {
  WiFi.mode(WIFI_OFF);
  log_battery(battery_voltage, esp_sleep_get_wakeup_cause() == ESP_SLEEP_WAKEUP_UNDEFINED);
  const int percent = get_estimated_remaining_battery_percentage(battery_voltage);
  esp_sleep_enable_timer_wakeup(refresh_interval_seconds(percent) * 1000000ULL);
  // EXT0 is level-triggered. A stuck button must not cause a wake loop.
  if (!is_button_currently_pressed()) {
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_36, LOW);
  }
  esp_deep_sleep_start();
}

void msg(String text)
{
  display.clearDisplay();
  display.setCursor(20, 20);
  display.setTextSize(2);
  display.println(text);
  display.display();
  clear_buffer(msgbuff, sizeof(msgbuff));
}

void msg_debug(String text, int delay_ms) {
  if (LOG_LEVEL_DEBUG) {
    Serial.println(text);
    if (delay_ms > 0) {
      delay(delay_ms);
    }
  }
}

void setup()
{
  display.begin();
  display.selectDisplayMode(INKPLATE_1BIT); // Default to 1BIT for fast updates
  display.setRotation(3);
  display.setTextColor(1, 0); // 1BIT colors: black text on white background

  pinMode(GPIO_NUM_36, INPUT_PULLUP);

  Serial.begin(115200);
  RefreshStrategy refresh_strategy = get_refresh_strategy_from_wakeup();
  init_wifi();
  const bool menu_loaded = load_menu_items_from_api();
  battery_voltage = display.readBattery();
  if (refresh_strategy == GET_FORCED_REFRESH) {
    WiFi.mode(WIFI_OFF);
    if (!menu_loaded) initialize_fallback_menu();
    browse_menu();
  } else {
    show_dashboard(get_or_advance_dashboard_kind());
  }
}

void init_wifi()
{
  WiFi.mode(WIFI_MODE_STA);
  WiFi.begin(EINK_WIFI_SSID, EINK_WIFI_PASSWORD);
  snprintf(msgbuff, sizeof(msgbuff), "WiFi connecting to: %s", EINK_WIFI_SSID);
  msg_debug(msgbuff);

  unsigned long wifi_start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wifi_start < 30000)
  {
    delay(100);
  }

  if (WiFi.status() != WL_CONNECTED) {
    battery_voltage = display.readBattery();
    WiFi.mode(WIFI_OFF);
    msg("WiFi connection timeout");
    deep_sleep();
  }
}

RefreshStrategy get_refresh_strategy_from_wakeup()
{
  esp_sleep_wakeup_cause_t wakeup_reason;
  wakeup_reason = esp_sleep_get_wakeup_cause();
  switch (wakeup_reason)
  {
  case ESP_SLEEP_WAKEUP_EXT0:
    msg_debug("[wakeup] manual");
    return GET_FORCED_REFRESH;
  case ESP_SLEEP_WAKEUP_TIMER:
    msg_debug("[wakeup] timer");
    return GET_CURRENT;
  default:
    msg_debug("[wakep] boot");
    return GET_CURRENT;
  }
}

bool download_png(String uri)
{
  for (int redirects = 0; redirects <= 5; ++redirects) {
    HTTPClient http;
    http.begin(uri);
    int status = http.GET();
    if (status > 300 && status < 400) {
      String location = http.getLocation();
      http.end();
      if (location.isEmpty()) return false;
      uri = resolve_redirect_url(uri.c_str(), location);
      continue;
    }

    int32_t length = http.getSize();
    bool decoded = false;
    if (status == 200 && length > 0) {
      display.selectDisplayMode(INKPLATE_3BIT);
      decoded = display.image.drawPngFromWeb(http.getStreamPtr(), 0, 0, length);
    }
    http.end();
    return decoded;
  }
  return false;
}

void loop()
{
  // Loop is not used since everything happens in setup() and then deep sleep
}
