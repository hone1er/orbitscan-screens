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
  SCREEN_ICON_INFO = 7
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
  int timeLeft = -1;       // 1000 down to 0 while details are shown for a limited time, or -1
  char hint1[22] = "";     // What pressing and turning the knob does
  char hint2[22] = "";
  ScreenMenu menu;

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
