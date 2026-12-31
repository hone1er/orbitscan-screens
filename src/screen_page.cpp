// SPDX-License-Identifier: AGPL-3.0-or-later
#include "screen_page.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace orbitscan {

namespace {

bool isDigit(char c) { return c >= '0' && c <= '9'; }

}  // namespace

void screenCopyText(char* dst, size_t dstSize, const char* src) {
  if (dst == nullptr || dstSize == 0) return;
  size_t len = 0;
  if (src != nullptr) {
    for (; src[len] != '\0' && len + 1 < dstSize; len++) {
      const char c = src[len];
      dst[len] = (c >= 0x20 && c <= 0x7E) ? c : ' ';
    }
  }
  while (len > 0 && dst[len - 1] == ' ') len--;
  dst[len] = '\0';
}

ScreenTone screenToneFor(const char* line1) {
  struct Rule {
    const char* word;
    ScreenTone tone;
  };
  // The first match wins, so the most urgent words come first
  static constexpr Rule RULES[] = {
      {"STOPPED", SCREEN_TONE_STOP},    {"Reconnect", SCREEN_TONE_WAIT}, {"Move Arm", SCREEN_TONE_WAIT},
      {"Wi-Fi", SCREEN_TONE_WAIT},      {"Complete", SCREEN_TONE_DONE},  {"Done", SCREEN_TONE_DONE},
      {"Verified", SCREEN_TONE_DONE},   {"Paired", SCREEN_TONE_DONE},    {"Ring ", SCREEN_TONE_BUSY},
      {"4LED ", SCREEN_TONE_BUSY},      {"CleanUp", SCREEN_TONE_BUSY},   {"Homing", SCREEN_TONE_BUSY},
      {"Probe", SCREEN_TONE_BUSY},      {" Move", SCREEN_TONE_BUSY},     {"Pressed", SCREEN_TONE_BUSY},
      {"Connecting", SCREEN_TONE_BUSY}, {"OTA", SCREEN_TONE_BUSY},
  };
  for (const Rule& rule : RULES) {
    if (line1 != nullptr && strstr(line1, rule.word) != nullptr) return rule.tone;
  }
  return SCREEN_TONE_IDLE;
}

int screenProgressFor(const char* line1) {
  if (line1 == nullptr) return -1;
  int best = -1;
  for (size_t i = 1; line1[i - 1] != '\0' && line1[i] != '\0'; i++) {
    if (line1[i] != '/' || !isDigit(line1[i - 1]) || !isDigit(line1[i + 1])) continue;
    size_t start = i - 1;
    while (start > 0 && isDigit(line1[start - 1])) start--;
    long done = 0;
    for (size_t k = start; k < i; k++) done = done * 10 + (line1[k] - '0');
    long total = 0;
    for (size_t k = i + 1; isDigit(line1[k]); k++) total = total * 10 + (line1[k] - '0');
    // A cut-off "100/24" would be nonsense, so it shows no bar
    best = (total >= 1 && done <= total) ? static_cast<int>(done * 1000L / total) : -1;
  }
  return best;
}

void screenSetStatus(ScreenPage& page, const char* line1, const char* line2) {
  screenCopyText(page.line1, sizeof(page.line1), line1);
  screenCopyText(page.line2, sizeof(page.line2), line2);
  page.tone = screenToneFor(page.line1);
  page.progress = (page.tone == SCREEN_TONE_DONE) ? 1000 : screenProgressFor(page.line1);
}

void screenFormatDegrees(char out[6], float degrees, bool wrap) {
  if (!isfinite(degrees) || fabsf(degrees) > 1.0e6f) {
    screenCopyText(out, 6, "--");
    return;
  }
  long tenths = lroundf(degrees * 10.0f);
  if (wrap) {
    tenths %= 3600L;
    if (tenths < 0) tenths += 3600L;
  }
  char number[24];
  snprintf(number, sizeof(number), "%s%ld.%ld", tenths < 0 ? "-" : "", labs(tenths) / 10L, labs(tenths) % 10L);
  screenCopyText(out, 6, number);
}

int screenSignalBars(int rssi) {
  if (rssi >= 0) return 0;  // Not connected
  if (rssi >= -55) return 4;
  if (rssi >= -65) return 3;
  if (rssi >= -75) return 2;
  return 1;
}

}  // namespace orbitscan
