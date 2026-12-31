// SPDX-License-Identifier: AGPL-3.0-or-later
/**
 * What the rig wants its screen to show (pure C++, zero Arduino dependencies).
 *
 * The rig fills in one ScreenPage and hands it to whatever screen is connected. It knows nothing about the screen,
 * and the screen knows nothing about the rig. All texts are printable ASCII and end with a zero.
 */

#pragma once

#include <stddef.h>
#include <stdint.h>

namespace orbitscan {

// What the rig is doing, for the color of the page
enum ScreenTone : uint8_t {
  SCREEN_TONE_IDLE = 0,
  SCREEN_TONE_BUSY = 1,
  SCREEN_TONE_DONE = 2,
  SCREEN_TONE_WAIT = 3,  // Waits for someone to do something
  SCREEN_TONE_STOP = 4   // Emergency stop
};

// A small picture in front of a line of the menu, for screens that can draw one
enum ScreenIcon : uint8_t {
  SCREEN_ICON_NONE = 0,
  SCREEN_ICON_BACK = 1,
  SCREEN_ICON_CAMERA = 2,
  SCREEN_ICON_MOVE = 3,
  SCREEN_ICON_LIGHT = 4,
  SCREEN_ICON_SCREEN = 5,
  SCREEN_ICON_RIG = 6,
  SCREEN_ICON_PHONE = 7
};

struct ScreenMenuLine {
  char label[16] = "";                 // What it is, for example "Brightness"
  char value[16] = "";                 // What it is set to, or empty. "on" and "off" can be drawn as a switch
  ScreenIcon icon = SCREEN_ICON_NONE;
  bool more = false;                   // Pressing opens another list
};

// A menu for a screen with a knob. The rig decides what is in it and where the user is, the screen only shows it.
struct ScreenMenu {
  static constexpr int LINES = 7;

  bool open = false;     // Show the menu in place of the status
  bool setting = false;  // The knob is changing the value of the chosen line, so show only that one, and big
  char title[16] = "";
  ScreenMenuLine lines[LINES];
  int count = 0;
  int chosen = 0;
  int level = -1;        // While setting: 0..1000 from the lowest value to the highest, or -1
};

// A button on the page. Without a label it is not there.
struct ScreenButton {
  char label[14] = "";
  bool stop = false;  // Ends what the rig is doing, so it can be red
};

// What a press of the knob would select on the page. Turning the knob moves it. The rig decides, the screen makes it
// stand out from everything else.
enum ScreenChoice : uint8_t {
  SCREEN_CHOICE_NONE = 0,
  SCREEN_CHOICE_NETWORK = 1,  // The box with the network details
  SCREEN_CHOICE_BUTTON1 = 2,
  SCREEN_CHOICE_BUTTON2 = 3
};

// A QR code for a phone, in place of the status
struct ScreenCode {
  static constexpr int LARGEST = 57;  // Dots on each side

  char title[19] = "";
  char text1[22] = "";     // What to do with it, or why there is none
  char text2[22] = "";
  int size = 0;            // Dots on each side, or 0 while there is no code
  uint8_t number = 0;      // Changes with every new code, because comparing all the dots would take long
  uint8_t dots[(LARGEST * LARGEST + 7) / 8] = {};

  bool dark(int x, int y) const { return (dots[(y * size + x) / 8] >> ((y * size + x) % 8) & 1) != 0; }
  void setDark(int x, int y) { dots[(y * size + x) / 8] |= static_cast<uint8_t>(1U << ((y * size + x) % 8)); }
};

struct ScreenPage {
  char name[19] = "";      // Name of the rig
  char line1[17] = "";     // What is happening, for example "Ring 1/4  12/96"
  char line2[17] = "";     // A little more about it
  ScreenTone tone = SCREEN_TONE_IDLE;
  int progress = -1;       // 0..1000, or -1 for none
  int signal = 0;          // Wi-Fi bars, 0..4
  char arm[6] = "";        // Degrees, or "--" while the angle is not known
  char table[6] = "";      // Degrees
  char network[24] = "";
  char address[20] = "";
  bool locked = false;     // The two lines above only say that details are hidden. Show a lock next to them if you can
  char networkAction[6] = "";  // What selecting them does, "Show" or "Hide". Empty when they cannot be selected
  int timeLeft = -1;       // 1000 down to 0 while the details or the code are shown for a limited time, or -1
  ScreenButton buttons[2];     // The second one only next to the first
  ScreenChoice chosen = SCREEN_CHOICE_NONE;
  const ScreenCode* code = nullptr;  // Show this code in place of the status, with the first button below it
  ScreenMenu menu;
  char hint1[22] = "";     // What turning and pressing the knob does in the menu
  char hint2[22] = "";

  int light = 100;         // Brightness in percent, 0 is dark
  bool starting = false;   // The rig is still connecting. A start animation can go on until this turns false
  bool urgent = false;     // There is a message that must be seen now, so cut a start animation short
  char note[33] = "";      // One line for the start animation, for example "Connecting to Wi-Fi"
  char version[12] = "";   // Version of the rig software, for example "v0.3.0"
};

// Copies printable ASCII only, cut to the size of dst, without spaces at the end
void screenCopyText(char* dst, size_t dstSize, const char* src);

// Picks the tone from the first status line that OrbitScan Studio and the rig send
ScreenTone screenToneFor(const char* line1);

// Reads the last "12/96" in the line as 0..1000; -1 when there is none
int screenProgressFor(const char* line1);

// Sets both status lines, and the tone and progress that go with them
void screenSetStatus(ScreenPage& page, const char* line1, const char* line2);

// Writes degrees with one decimal; wrap keeps a turning table within 0..359.9
void screenFormatDegrees(char out[6], float degrees, bool wrap);

// Wi-Fi strength in dBm as 0..4 bars
int screenSignalBars(int rssi);

// Colors are RGB565, the usual format of small color screens
constexpr uint16_t screenRgb(uint8_t r, uint8_t g, uint8_t b) {
  return static_cast<uint16_t>(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

}  // namespace orbitscan
