#pragma once
#include "ultra_fonts.h"
#include "ultra_logo.h"
#include "arcade.h"

namespace usageface {
constexpr uint16_t bg = 0x0042, muted = 0xB65C, track = 0x2988;
constexpr uint16_t teal = rgb565(0x38, 0xE5, 0xC2), yellow = rgb565(0xFF, 0xD0, 0x35);
constexpr uint16_t amber = 0xFDA4, red = 0xFA69;
static uint16_t palette[3];
static void loadPalette(bool game) {
    const char *p = devicePalette();
    if (!*p) {
        palette[0] = game ? rgb565(82,230,205) : teal;
        palette[1] = game ? rgb565(185,154,255) : yellow;
        palette[2] = game ? rgb565(255,104,131) : red;
        return;
    }
    for (int i=0; i<3; ++i) {
        char hex[7] = {};
        memcpy(hex,p+6*i,6);
        uint32_t c=strtoul(hex,nullptr,16);
        palette[i]=rgb565((c>>16)&255,(c>>8)&255,c&255);
    }
}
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

static void column(int index, const Limit &limit, bool hasLimits, bool fresh, uint32_t epoch, bool force, bool game, uint32_t now) {
    static int previous[2] = {-2, -2};
    static String timers[2];
    const int edge = index ? 219 : 21;
    const int left = index ? 123 : 20;
    const int bar = index ? 225 : 5;
    const uint8_t align = index ? R_BASELINE : L_BASELINE;
    bool timed = epoch && limit.resetsAt;
    bool expired = timed && epoch >= limit.resetsAt;
    int remaining = hasLimits ? 100 - limit.pct : -1;
    String timer = !fresh ? "--" : expired ? "Resetting" : timed ? resetLabel(limit.resetsAt - epoch) : "Syncing";
    uint16_t colour = remaining < 0 ? track : palette[remaining < 20 ? 2 : remaining < 50 ? 1 : 0];
    if (game) {
        arcade::panel(index, remaining, timer, colour, now, force, fresh);
        return;
    }
    if (force) text(U_LABEL, index ? "Weekly" : "5-hour", edge, 103, TFT_WHITE, bg, align, false);
    if (force || previous[index] != remaining) {
        previous[index] = remaining;
        tft.fillRect(left, 148, 97, 78, bg);
        String number = remaining < 0 ? String("--") : String(remaining);
        const uint8_t *face = remaining == 100 ? U_FULL : U_DIGITS;
        text(face, number, edge, 206, TFT_WHITE, bg, align, false);
        tft.fillSmoothRoundRect(bar, 10, 10, 220, 5, track, bg);
        if (remaining > 0) {
            int height = (220 * remaining + 50) / 100;
            uint16_t ink = colour;
            if (height < 10) tft.fillRect(bar + 2, 230 - height, 6, height, ink);
            else tft.fillSmoothRoundRect(bar, 230 - height, 10, height, 5, ink, track);
        }
    }
    if (force || timers[index] != timer) {
        timers[index] = timer;
        // Keep the spaced label in the cache. Only compact the Classic rendering.
        if (fresh && timed && !expired && textWidth(U_TIMER, timer) > 96)
            timer.replace(" ", "");
        tft.fillRect(left, 110, 97, 36, bg);
        text(fresh && timed && !expired ? U_TIMER : U_STATUS, timer, edge, 136, TFT_WHITE, bg, align, false);
    }
}

static void draw(const Model &m, uint32_t now, time_t epoch, bool online, bool force) {
    static uint32_t last;
    static String lastStatus;
    static int lastFace = -1;
    static String lastPalette;
    bool game = deviceFace() == 1;
    if (!force && now - last < (game ? 65u : 500u)) return;
    if (lastFace != int(game) || lastPalette != devicePalette()) force=true;
    lastFace=game;
    lastPalette=devicePalette();
    if (force) loadPalette(game);
    last = now;
    bool fresh = online && !m.limitsStale(now);
    String status;
    if (!m.hasLimits()) status = "Updating...";
    else if (!fresh) {
        uint32_t minutes = m.limitsAgeMs(now) / 60000;
        status = minutes < 1 ? String("Last updated <1 min ago") : String("Last updated ") + minutes + " min ago";
    }
    if (status.length() > 22)
        status=String("Updated ")+m.limitsAgeMs(now)/60000+"m ago";
    if (game && bool(status.length()) != bool(lastStatus.length())) force=true;
    if (game && force) tft.fillScreen(TFT_BLACK);
    if (!game && force) {
        tft.fillScreen(bg);
        int brandWidth = textWidth(U_BRAND, "ChatGPT");
        int logoX = (240 - (32 + 5 + brandWidth)) / 2;
        text(U_BRAND, "ChatGPT", logoX + 37, 26 + topOffset, TFT_WHITE, bg, L_BASELINE, false);
        tft.drawFastVLine(120, 85, 127, track);
    }
    if (!game && force) {
        int logoX = (240 - (32 + 5 + textWidth(U_BRAND, "ChatGPT"))) / 2;
        tft.fillRect(logoX, topOffset, 32, 32, bg);
        for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) {
            uint8_t bits = pgm_read_byte(&ULTRA_LOGO[0][y * 4 + x / 8]);
            if (bits & (0x80 >> (x % 8))) tft.drawPixel(logoX + x, y + topOffset, TFT_WHITE);
        }
    }
    if (!game && (force || status != lastStatus)) {
        lastStatus = status;
        tft.fillRect(16, 32 + topOffset, 208, 24, bg);
        if (status.length()) text(U_STATUS, status, 120, 50 + topOffset, TFT_YELLOW, bg, C_BASELINE, false);
    }
    uint32_t clockTime = epoch > 1600000000 ? uint32_t(epoch) : 0;
    column(0, m.limit5h(), m.hasLimits(), fresh, clockTime, force, game, now);
    column(1, m.limit7d(), m.hasLimits(), fresh, clockTime, force, game, now);
    if (game && status.length()) {
        if (force || status != lastStatus) {
            tft.fillRect(0,108,240,24,TFT_BLACK);
            text(U_STATUS,status,120,125,TFT_YELLOW,TFT_BLACK,C_BASELINE,false);
        }
    }
    lastStatus=status;
}
}
