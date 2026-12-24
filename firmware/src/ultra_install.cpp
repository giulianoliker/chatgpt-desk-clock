#ifdef ULTRA_INSTALLER
// Standalone migration from the stock SmallTV-Ultra updater. Never load home
// Wi-Fi credentials. Only stage the companion image built in this same job.
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <bearssl/bearssl.h>
#include "panel.h"
#include "ultra_image.h"

static TFT_eSPI lcd;
static ESP8266WebServer web(80);
static br_sha256_context digest;
static bool started = false, complete = false, failed = false;
static size_t received = 0;
static const char page[] PROGMEM = R"HTML(<!doctype html><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ChatGPT Clock</title><h2>SmallTV-Ultra setup</h2>
<p>Select ChatGPT-Ultra.bin from the same download. Leave power connected until the clock restarts.</p>
<form method="post" enctype="multipart/form-data" action="/install">
<input type="file" name="firmware" accept=".bin" required><button>Install firmware</button></form>)HTML";

static void upload() {
    HTTPUpload &part = web.upload();
    if (part.status == UPLOAD_FILE_START) {
        if (started || ESP.getFlashChipRealSize() != 4194304 ||
            IMAGE_LENGTH > ESP.getFreeSketchSpace()) { failed = true; return; }
        started = true;
        br_sha256_init(&digest);
        failed = !Update.begin(IMAGE_LENGTH, U_FLASH);
        lcd.setCursor(8, 195);
        lcd.println("Keep power on");
    } else if (part.status == UPLOAD_FILE_WRITE && started && !failed && !complete) {
        if (part.currentSize > IMAGE_LENGTH - received) { failed = true; return; }
        br_sha256_update(&digest, part.buf, part.currentSize);
        if (Update.write(part.buf, part.currentSize) != part.currentSize) failed = true;
        received += part.currentSize;
    } else if (part.status == UPLOAD_FILE_END && started && !failed) {
        uint8_t hash[32];
        br_sha256_out(&digest, hash);
        complete = received == IMAGE_LENGTH && memcmp(hash, IMAGE_HASH, sizeof(hash)) == 0;
    } else {
        failed = true;
    }
    yield();
}

void setup() {
    panelInit(lcd);
    lcd.fillScreen(TFT_BLACK);
    lcd.setTextColor(TFT_WHITE, TFT_BLACK);
    lcd.setTextSize(2);
    lcd.setCursor(8, 10);
    lcd.print("ChatGPT Clock");
    WiFi.persistent(false);
    WiFi.mode(WIFI_AP);
    char key[13];
    for (int i = 0; i < 12; ++i) key[i] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"[random(32)];
    key[12] = 0;
    if (!WiFi.softAP("ChatGPT-Install", key, 1, false, 1)) {
        lcd.setCursor(8, 60);
        lcd.print("Restart clock");
        return;
    }
    lcd.setCursor(8, 47); lcd.print("ChatGPT-Install");
    lcd.setCursor(8, 78); lcd.print(key);
    lcd.setCursor(8, 120); lcd.print("Open in browser");
    lcd.setCursor(8, 146); lcd.print(WiFi.softAPIP());
    web.on("/", HTTP_GET, [] { web.send_P(200, PSTR("text/html"), page); });
    web.on("/install", HTTP_POST, [] {
        // Only end() schedules a flash copy on the next boot.
        bool ok = started && !failed && complete && Update.end();
        web.send(ok ? 200 : 400, "text/plain", ok ?
            "Verified. Rebooting into ChatGPT-Clock." :
            "Install failed. Rejoin ChatGPT-Install using the new password and retry with the matching file.");
        delay(1000);
        ESP.restart();
    }, upload);
    web.begin();
}

void loop() {
    web.handleClient();
    delay(1);
}
#endif
