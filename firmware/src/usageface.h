#pragma once
#include "ultra_fonts.h"

namespace usageface {
constexpr uint16_t bg = 0x0042, muted = 0xB65C, track = 0x2988;
constexpr uint16_t blue = 0x441F, amber = 0xFDA4, red = 0xFA69;

static String resetLabel(uint32_t seconds) {
    unsigned minutes = (seconds + 59) / 60;
    if (minutes >= 1440) {
        unsigned hours = (minutes + 59) / 60;
        return String(hours / 24) + "d " + hours % 24 + "h";
    }
    if (minutes >= 60) return String(minutes / 60) + "h " + minutes % 60 + "m";
    return String(minutes) + "m";
}

static void row(int index, const Limit &limit, bool fresh, uint32_t epoch, bool force) {
    static int previous[2] = {-2, -2};
    static String timers[2];
    int y = 4 + index * 112;
    bool timed = epoch && limit.resetsAt;
    bool expired = timed && epoch >= limit.resetsAt;
    int remaining = fresh && !expired ? 100 - limit.pct : -1;
    String timer = !fresh ? "Offline" : expired ? "Updating" :
                   timed ? resetLabel(limit.resetsAt - epoch) : "Syncing";
    if (force) {
        text(U_LABEL, index ? "Weekly" : "5-hour", 226, y + 43, TFT_WHITE, bg, R_BASELINE, false);
    }
    if (force || previous[index] != remaining) {
        previous[index] = remaining;
        tft.fillRect(5, y + 9, 132, 77, bg);
        String number = remaining < 0 ? String("--") : String(remaining);
        const uint8_t *face = remaining == 100 ? U_FULL : U_DIGITS;
        text(face, number, 10, y + 77, TFT_WHITE, bg, L_BASELINE, false);
        if (remaining >= 0)
            text(U_PERCENT, "%", 11 + textWidth(face, number), y + 74, TFT_WHITE, bg, L_BASELINE, false);
        tft.fillSmoothRoundRect(13, y + 93, 214, 9, 4, track, bg);
        if (remaining > 0) {
            int width = (214 * remaining + 50) / 100;
            uint16_t ink = remaining < 20 ? red : remaining < 50 ? amber : blue;
            if (width < 9) tft.fillRect(13, y + 94, width, 7, ink);
            else tft.fillSmoothRoundRect(13, y + 93, width, 9, 4, ink, track);
        }
    }
    if (force || timers[index] != timer) {
        timers[index] = timer;
        tft.fillRect(138, y + 51, 100, 33, bg);
        bool countdown = fresh && timed && !expired;
        const uint8_t *face = countdown ? U_TIMER : F_S;
        text(face, timer, 226, y + 71, muted, bg, R_BASELINE, false);
        int x = 214 - textWidth(face, timer);
        if (countdown && x >= 145) {
            tft.drawCircle(x, y + 65, 6, muted);
            tft.drawLine(x, y + 65, x + 2, y + 62, muted);
            tft.fillRect(x - 2, y + 56, 5, 2, muted);
        }
    }
}

static void draw(const Model &m, uint32_t now, time_t epoch, bool online, bool force) {
    static uint32_t last;
    if (!force && now - last < 500) return;
    last = now;
    if (force) tft.fillScreen(bg);
    uint32_t clockTime = epoch > 1600000000 ? uint32_t(epoch) : 0;
    bool fresh = online && !m.limitsStale(now);
    row(0, m.limit5h(), fresh, clockTime, force);
    row(1, m.limit7d(), fresh, clockTime, force);
}
}
