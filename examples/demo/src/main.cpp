// SPDX-License-Identifier: AGPL-3.0-or-later
/** Plays the menu, a QR code and a whole scan on the screen, again and again. Good for trying a new screen, or for
 * filming one. */

#include <Arduino.h>
#include <OrbitScanScreens.h>
#include <qrcode.h>  // Comes with the ESP32

#ifndef SCREEN
#define SCREEN "auto"  // Or the id of a screen, for one that cannot be found by itself
#endif

using namespace orbitscan;

static Screens screens;
static ScreenPage page;
static ScreenCode code;

// What someone at the knob does: which page they see, what is highlighted on it, and for how long
enum Scene : uint8_t { READY, SCAN, DONE, DETAILS, WAIT, STOPPED, MENU, SETTINGS, BRIGHTNESS, CODE };
struct Step {
  Scene scene;
  int chosen;  // A line of the menu, or a ScreenChoice. For BRIGHTNESS the percentage
  uint32_t ms;
};
static constexpr Step STEPS[] = {
    {READY, SCREEN_CHOICE_BUTTON1, 2500}, {READY, SCREEN_CHOICE_BUTTON2, 1000},
    {MENU, 1, 800}, {MENU, 2, 400}, {MENU, 3, 400}, {MENU, 4, 1000}, {CODE, SCREEN_CHOICE_BUTTON1, 7000},
    {MENU, 4, 800}, {MENU, 5, 1000}, {SETTINGS, 1, 1000},
    {BRIGHTNESS, 100, 800}, {BRIGHTNESS, 80, 400}, {BRIGHTNESS, 60, 400}, {BRIGHTNESS, 40, 800}, {BRIGHTNESS, 100, 1000},
    {SETTINGS, 1, 600}, {SETTINGS, 0, 800}, {MENU, 5, 500}, {MENU, 3, 300}, {MENU, 0, 800},
    {READY, SCREEN_CHOICE_BUTTON2, 800}, {READY, SCREEN_CHOICE_BUTTON1, 1200},
    {SCAN, SCREEN_CHOICE_BUTTON1, 40000},
    {DONE, SCREEN_CHOICE_BUTTON1, 2500}, {DONE, SCREEN_CHOICE_NETWORK, 1200}, {DETAILS, SCREEN_CHOICE_NETWORK, 8000},
    {WAIT, SCREEN_CHOICE_BUTTON1, 5000}, {STOPPED, SCREEN_CHOICE_NONE, 5000},
};

static void showButtons(const char* first, const char* second, bool stop) {
  screenCopyText(page.buttons[0].label, sizeof(page.buttons[0].label), first);
  screenCopyText(page.buttons[1].label, sizeof(page.buttons[1].label), second);
  page.buttons[0].stop = stop;
}

static void showLine(const char* label, const char* value, ScreenIcon icon = SCREEN_ICON_NONE, bool more = false) {
  ScreenMenuLine& line = page.menu.lines[page.menu.count++];
  screenCopyText(line.label, sizeof(line.label), label);
  screenCopyText(line.value, sizeof(line.value), value);
  line.icon = icon;
  line.more = more;
}

static void showMenu(const Step& step) {
  ScreenMenu& menu = page.menu;
  menu.setting = step.scene == BRIGHTNESS;
  menu.chosen = menu.setting ? 1 : step.chosen;
  menu.level = page.light * 10;
  menu.count = 0;
  screenCopyText(menu.title, sizeof(menu.title), step.scene == MENU ? "Menu" : "Screen");
  if (step.scene == MENU) {
    showLine("Close", "", SCREEN_ICON_BACK);
    showLine("Photos", "96", SCREEN_ICON_CAMERA);
    showLine("Move", "", SCREEN_ICON_MOVE, true);
    showLine("Light", "off", SCREEN_ICON_LIGHT);
    showLine("Pair phone", "", SCREEN_ICON_PHONE, true);
    showLine("Screen", "", SCREEN_ICON_SCREEN, true);
    showLine("Rig", "", SCREEN_ICON_RIG, true);
  } else {
    char percent[8];
    snprintf(percent, sizeof(percent), "%d%%", page.light);
    showLine("Back", "", SCREEN_ICON_BACK);
    showLine("Brightness", percent);
    showLine("Dark after", "15 min");
    showLine("Privacy", "on");
    showLine("Reverse knob", "off");
  }
  screenCopyText(page.hint1, sizeof(page.hint1), menu.setting ? "Turn: change" : "Turn: choose");
  screenCopyText(page.hint2, sizeof(page.hint2), menu.setting ? "Press: done" : "Press: select");
}

static void showStep(const Step& step, uint32_t ms) {
  const int left = static_cast<int>((step.ms - ms) * 1000UL / step.ms);
  const bool details = step.scene == DETAILS;
  page.menu.open = step.scene >= MENU && step.scene <= BRIGHTNESS;
  page.code = step.scene == CODE ? &code : nullptr;
  page.chosen = page.menu.open ? SCREEN_CHOICE_NONE : static_cast<ScreenChoice>(step.chosen);
  page.light = step.scene == BRIGHTNESS ? step.chosen : 100;
  page.timeLeft = details || step.scene == CODE ? left : -1;
  page.locked = !details;
  screenCopyText(page.network, sizeof(page.network), details ? "Workshop" : "Wi-Fi connected");
  screenCopyText(page.address, sizeof(page.address), details ? "172.16.0.10" : "Details hidden");
  const bool resting = step.scene == READY || step.scene == DONE || details;
  screenCopyText(page.networkAction, sizeof(page.networkAction), resting ? (details ? "Hide" : "Show") : "");
  showButtons(resting ? "Start scan" : "Stop", resting ? "Menu" : "", !resting);
  float table = 0.0f;
  switch (step.scene) {
    case SCAN: {
      const int photo = 96 - left * 96 / 1000;
      table = photo * 15.0f;
      char line[17];
      snprintf(line, sizeof(line), "Ring %d/4  %d/96", (photo - 1) / 24 + 1, photo);
      screenSetStatus(page, line, "Taking photos");
      break;
    }
    case DONE: case DETAILS: screenSetStatus(page, "Scan Complete!", "96 photos saved"); break;
    case WAIT: screenSetStatus(page, "Phone Reconnect", "Waiting..."); break;
    case STOPPED:
      screenSetStatus(page, "*** STOPPED! ***", "Motors Halted");
      showButtons("", "", false);
      break;
    case CODE: showButtons("Close", "", false); break;
    default: screenSetStatus(page, "Ready", ""); break;
  }
  screenFormatDegrees(page.table, table, true);
  if (page.menu.open) showMenu(step);
}

// What the rig would say this many milliseconds after it was turned on
static void play(uint32_t ms) {
  static constexpr uint32_t CONNECTED = 3000;
  page.starting = ms < CONNECTED;
  screenCopyText(page.note, sizeof(page.note), page.starting ? "Connecting to Wi-Fi" : "Connected");
  uint32_t all = 0;
  for (const Step& step : STEPS) all += step.ms;
  ms = page.starting ? 0 : (ms - CONNECTED) % all;
  for (const Step& step : STEPS) {
    if (ms < step.ms) return showStep(step, ms);
    ms -= step.ms;
  }
}

static void keepCode(esp_qrcode_handle_t made) {
  code.size = esp_qrcode_get_size(made);
  for (int y = 0; y < code.size; y++) {
    for (int x = 0; x < code.size; x++) {
      if (esp_qrcode_get_module(made, x, y)) code.setDark(x, y);
    }
  }
}

void setup() {
  Serial.begin(115200);
  ScreenPins pins;  // The same pins as on the rig
  pins.tx = 33;
  pins.rx = 32;
  pins.sda = 4;
  pins.scl = 5;
  screens.begin(pins, SCREEN);
  screenCopyText(page.name, sizeof(page.name), "OrbitScan Rig");
  screenCopyText(page.version, sizeof(page.version), "demo");
  screenFormatDegrees(page.arm, 30.0f, false);
  page.signal = 3;

  screenCopyText(code.title, sizeof(code.title), "Pair phone");
  esp_qrcode_config_t config = ESP_QRCODE_CONFIG_DEFAULT();
  config.display_func = keepCode;
  esp_qrcode_generate(&config, "https://github.com/hone1er/orbitscan-screens");
}

void loop() {
  static bool found = false;
  play(millis());
  const bool fits = screens.codeRoom() >= code.size;
  screenCopyText(code.text1, sizeof(code.text1), fits ? "Point your phone's" : "Too small for a code");
  screenCopyText(code.text2, sizeof(code.text2), fits ? "camera at the code." : "");
  screens.service(page);
  if (screens.ready() != found) {
    found = screens.ready();
    Serial.println(found ? screens.current()->title : "No screen");
  }
  delay(5);
}
