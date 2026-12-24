#pragma once
#include "ultra_fonts.h"
#include "ultra_logo.h"

namespace usageface {
constexpr uint16_t bg = 0x0042, muted = 0xB65C, track = 0x2988;
constexpr uint16_t green = rgb565(0x30, 0xD8, 0x80), yellow = rgb565(0xFF, 0xD0, 0x35);
constexpr uint16_t amber = 0xFDA4, red = 0xFA69;
constexpr int topOffset = 24;

static String resetLabel(uint32_t seconds) {
    unsigned minutes = (seconds + 59) / 60;
    if (minutes >= 1440) {
        unsigned hours = (minutes + 59) / 60;
        return String(hours / 24) + "d " + hours % 24 + "h";
    }
    if (minutes >= 60) return String(minutes / 60) + "h " + minutes % 60 + "m";
    return String(minutes) + "m";
}

static void column(int index, const Limit &limit, bool hasLimits, bool fresh, uint32_t epoch, bool force) {
    static int previous[2] = {-2, -2};
    static String timers[2];
    const int x = index * 120;
    const int center = x + 60;
    bool timed = epoch && limit.resetsAt;
    bool expired = timed && epoch >= limit.resetsAt;
    int remaining = hasLimits ? 100 - limit.pct : -1;
    String timer = !fresh ? "--" : expired ? "Resetting" : timed ? resetLabel(limit.resetsAt - epoch) : "Syncing";
    if (force) text(U_LABEL, index ? "Weekly" : "5-hour", center, 78 + topOffset, TFT_WHITE, bg, C_BASELINE, false);
    if (force || previous[index] != remaining) {
        previous[index] = remaining;
        tft.fillRect(x + 2, 84 + topOffset, 116, 48, bg);
        String number = remaining < 0 ? String("--") : String(remaining);
        const uint8_t *face = remaining == 100 ? U_FULL : U_DIGITS;
        int numberWidth = textWidth(face, number);
        int percentWidth = remaining >= 0 ? textWidth(U_PERCENT, "%") : 0;
        int left = center - (numberWidth + (remaining >= 0 ? percentWidth + 1 : 0)) / 2;
        text(face, number, left, 124 + topOffset, TFT_WHITE, bg, L_BASELINE, false);
        if (remaining >= 0) text(U_PERCENT, "%", left + numberWidth + 1, 123 + topOffset, TFT_WHITE, bg, L_BASELINE, false);
        tft.fillSmoothRoundRect(x + 10, 139 + topOffset, 100, 8, 4, track, bg);
        if (remaining > 0) {
            int width = (100 * remaining + 50) / 100;
            uint16_t ink = remaining < 20 ? red : remaining < 50 ? yellow : green;
            if (width < 8) tft.fillRect(x + 10, 140 + topOffset, width, 6, ink);
            else tft.fillSmoothRoundRect(x + 10, 139 + topOffset, width, 8, 4, ink, track);
        }
    }
    if (force || timers[index] != timer) {
        timers[index] = timer;
        tft.fillRect(x + 2, 155 + topOffset, 116, 34, bg);
        text(fresh && timed && !expired ? U_TIMER : U_STATUS, timer, center, 180 + topOffset, TFT_WHITE, bg, C_BASELINE, false);
    }
}

static void draw(const Model &m, uint32_t now, time_t epoch, bool online, bool force) {
    static uint32_t last;
    static String lastStatus;
    if (!force && now - last < 500) return;
    last = now;
    bool fresh = online && !m.limitsStale(now);
    String status;
    if (!m.hasLimits()) status = "Updating...";
    else if (!fresh) {
        uint32_t minutes = m.limitsAgeMs(now) / 60000;
        status = minutes < 1 ? String("Last updated <1 min ago") : String("Last updated ") + minutes + " min ago";
    }
    if (force) {
        tft.fillScreen(bg);
        int brandWidth = textWidth(U_BRAND, "ChatGPT");
        int logoX = (240 - (32 + 5 + brandWidth)) / 2;
        text(U_BRAND, "ChatGPT", logoX + 37, 26 + topOffset, TFT_WHITE, bg, L_BASELINE, false);
        tft.drawFastVLine(120, 57 + topOffset, 140, track);
    }
    if (force) {
        int logoX = (240 - (32 + 5 + textWidth(U_BRAND, "ChatGPT"))) / 2;
        tft.fillRect(logoX, topOffset, 32, 32, bg);
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
            uint8_t bits = pgm_read_byte(&ULTRA_LOGO[0][y * 4 + x / 8]);
            if (bits & (0x80 >> (x % 8))) tft.drawPixel(logoX + x, y + topOffset, TFT_WHITE);
        }
    }
    if (force || status != lastStatus) {
        lastStatus = status;
        tft.fillRect(0, 32 + topOffset, 240, 15, bg);
        if (status.length()) text(U_STATUS, status, 120, 42 + topOffset, fresh || !m.hasLimits() ? muted : amber, bg, C_BASELINE, false);
    }
    uint32_t clockTime = epoch > 1600000000 ? uint32_t(epoch) : 0;
    column(0, m.limit5h(), m.hasLimits(), fresh, clockTime, force);
    column(1, m.limit7d(), m.hasLimits(), fresh, clockTime, force);
}
}
