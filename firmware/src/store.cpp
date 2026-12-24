#include "store.h"
#include "rawstore.h"
#include <algorithm>
#include <cstring>
#include "wifisetup.h"

#ifdef CHATGPT_ULTRA
// The stock data area begins at 0x200000. On the user's Ultra, the first two sectors are erased,
// while the last four sectors contain stock data. Keep one combined Wi-Fi/settings record in an A/B
// pair at the start of the data area. The Ultra firmware does not use the stock filesystem.
extern "C" uint32_t _FS_start, _FS_end;
static const uint32_t SEC_SIZE = 0x1000;
static const char COMBINED_MAGIC[5] = "CCX1";

struct Pair {
    uint32_t a, b;
    size_t recMax;
    bool usable = false;
    int newest = -1;
    uint32_t seq = 0;
};
static Pair dataPair{0x200000, 0x201000, 1024};
static bool readOnly = false;
static bool haveRecord = false;
static Settings currentSettings;
static StoreRec currentWifi{0, "", ""};

static bool readBlob(uint32_t addr, uint8_t *buf) {
    return ESP.flashRead(addr, reinterpret_cast<uint32_t *>(buf), dataPair.recMax);
}

static bool sectorOk(uint32_t addr) {  // erased or ours; reject any foreign data before erasing
    uint32_t buf[64];
    for (uint32_t off = 0; off < SEC_SIZE; off += sizeof buf) {
        if (!ESP.flashRead(addr + off, buf, sizeof buf)) return false;
        const uint8_t *b = reinterpret_cast<const uint8_t *>(buf);
        if (off == 0) {
            if (sectorForeign(b, sizeof buf, COMBINED_MAGIC)) return false;
            if (std::equal(COMBINED_MAGIC, COMBINED_MAGIC + 4, reinterpret_cast<const char *>(b))) return true;
        } else {
            for (size_t i = 0; i < sizeof buf; i++) if (b[i] != 0xFF) return false;
        }
    }
    return true;
}

static bool decodeCombined(const uint8_t *buf, size_t n, uint32_t &seq, StoreRec &wifi, Settings &settings) {
    std::string payload;
    if (!decodeBlob(COMBINED_MAGIC, buf, n, n - 14, seq, payload) || payload.size() < 6) return false;
    size_t ssidLen = uint8_t(payload[0]) | size_t(uint8_t(payload[1])) << 8;
    size_t passLen = uint8_t(payload[2]) | size_t(uint8_t(payload[3])) << 8;
    size_t settingsLen = uint8_t(payload[4]) | size_t(uint8_t(payload[5])) << 8;
    if (ssidLen > 32 || passLen > 63 || 6 + ssidLen + passLen + settingsLen != payload.size()) return false;
    StoreRec w{seq, payload.substr(6, ssidLen), payload.substr(6 + ssidLen, passLen)};
    if ((!w.ssid.empty() || !w.pass.empty()) && !validCreds(w.ssid, w.pass)) return false;
    const uint8_t *settingsBytes = reinterpret_cast<const uint8_t *>(payload.data() + 6 + ssidLen + passLen);
    uint32_t settingsSeq;
    Settings s;
    if (!decodeSettingsRec(settingsBytes, settingsLen, settingsSeq, s) || settingsSeq != seq) return false;
    wifi = w;
    settings = s;
    return true;
}

static bool seqOf(uint32_t addr, uint32_t &seq) {
    alignas(4) uint8_t buf[1024];
    StoreRec wifi;
    Settings settings;
    return readBlob(addr, buf) && decodeCombined(buf, dataPair.recMax, seq, wifi, settings);
}

static void loadCurrent() {
    haveRecord = false;
    currentSettings = Settings{};
    currentWifi = StoreRec{dataPair.seq, "", ""};
    if (!dataPair.usable || dataPair.newest < 0) return;
    alignas(4) uint8_t buf[1024];
    uint32_t seq;
    StoreRec wifi;
    Settings settings;
    uint32_t addr = dataPair.newest == 0 ? dataPair.a : dataPair.b;
    if (!readBlob(addr, buf) || !decodeCombined(buf, dataPair.recMax, seq, wifi, settings)) return;
    haveRecord = true;
    currentWifi = wifi;
    currentSettings = settings;
}

static void beginPair() {
    uint32_t fsStart = uint32_t(&_FS_start) - 0x40200000, fsEnd = uint32_t(&_FS_end) - 0x40200000;
    dataPair.usable = dataPair.a >= fsStart && dataPair.b + SEC_SIZE <= fsEnd && sectorOk(dataPair.a) && sectorOk(dataPair.b);
    if (!dataPair.usable) return;
    uint32_t sa = 0, sb = 0;
    bool va = seqOf(dataPair.a, sa), vb = seqOf(dataPair.b, sb);
    dataPair.newest = pickNewest(va, sa, vb, sb);
    dataPair.seq = dataPair.newest == 0 ? sa : dataPair.newest == 1 ? sb : 0;
    loadCurrent();
}

// Writes the other sector, verifies it, then makes it the newest. A power cut leaves one valid copy.
static bool writeCurrent() {
    if (!dataPair.usable || readOnly) return false;
    std::vector<uint8_t> settingBytes = encodeSettingsRec(dataPair.seq + 1, currentSettings);
    std::string payload;
    auto put16 = [&](size_t n) { payload.push_back(char(n)); payload.push_back(char(n >> 8)); };
    put16(currentWifi.ssid.size());
    put16(currentWifi.pass.size());
    put16(settingBytes.size());
    payload += currentWifi.ssid;
    payload += currentWifi.pass;
    payload.append(reinterpret_cast<const char *>(settingBytes.data()), settingBytes.size());
    std::vector<uint8_t> bytes = encodeBlob(COMBINED_MAGIC, dataPair.seq + 1, payload);
    if (bytes.size() > dataPair.recMax) return false;
    int target = writeTarget(dataPair.newest);
    uint32_t addr = target == 0 ? dataPair.a : dataPair.b;
    if (!ESP.flashEraseSector(addr / SEC_SIZE)) return false;
    if (!ESP.flashWrite(addr, reinterpret_cast<const uint32_t *>(bytes.data()), bytes.size())) return false;
    uint32_t back[16];
    for (size_t off = 0; off < bytes.size(); off += sizeof back) {
        size_t n = std::min(sizeof back, bytes.size() - off);
        if (!ESP.flashRead(addr + off, back, sizeof back) || memcmp(back, bytes.data() + off, n) != 0) return false;
    }
    dataPair.newest = target;
    dataPair.seq++;
    haveRecord = true;
    currentWifi.seq = dataPair.seq;
    return true;
}

bool storeBegin(bool ro) {
    readOnly = ro;
    beginPair();
    return dataPair.usable;
}

bool storeOk() { return dataPair.usable; }
bool storeSettingsOk() { return dataPair.usable; }

bool storeLoad(String &ssid, String &pass) {
    if (!haveRecord || currentWifi.ssid.empty()) return false;
    ssid = currentWifi.ssid.c_str();
    pass = currentWifi.pass.c_str();
    return true;
}

bool storeSave(const String &ssid, const String &pass) {
    std::string s = ssid.c_str(), p = pass.c_str();
    if (!validCreds(s, p)) return false;
    currentWifi.ssid = s;
    currentWifi.pass = p;
    return writeCurrent();
}

bool storeLoadSettings(Settings &s) {
    if (!haveRecord) return false;
    s = currentSettings;
    return true;
}

bool storeSaveSettings(const Settings &s) {
    currentSettings = s;
    return writeCurrent();
}
#else
// Preserve the original clock target's two independent A/B pairs and their existing record format.
extern "C" uint32_t _FS_start, _FS_end;
static const uint32_t SEC_SIZE = 0x1000;

struct Pair {
    uint32_t a, b;
    const char *magic;
    size_t recMax;
    bool usable = false;
    int newest = -1;
    uint32_t seq = 0;
};
static Pair wifi{0x3F8000, 0x3F9000, WIFI_MAGIC, 128};
static Pair conf{0x3F6000, 0x3F7000, SETTINGS_MAGIC, SETTINGS_REC_MAX};
static bool readOnly = false;

static bool readBlob(const Pair &p, uint32_t addr, uint8_t *buf) {
    return ESP.flashRead(addr, reinterpret_cast<uint32_t *>(buf), p.recMax);
}

static bool sectorOk(uint32_t addr, const char *magic) {
    uint32_t buf[64];
    for (uint32_t off = 0; off < SEC_SIZE; off += sizeof buf) {
        if (!ESP.flashRead(addr + off, buf, sizeof buf)) return false;
        const uint8_t *b = reinterpret_cast<const uint8_t *>(buf);
        if (off == 0) {
            if (sectorForeign(b, sizeof buf, magic)) return false;
            if (b[0] == 'C') return true;
        } else {
            for (size_t i = 0; i < sizeof buf; i++) if (b[i] != 0xFF) return false;
        }
    }
    return true;
}

static bool seqOf(const Pair &p, uint32_t addr, uint32_t &seq) {
    alignas(4) uint8_t buf[SETTINGS_REC_MAX];
    std::string payload;
    return readBlob(p, addr, buf) && decodeBlob(p.magic, buf, p.recMax, p.recMax - 14, seq, payload);
}

static void beginPair(Pair &p, uint32_t fsStart, uint32_t fsEnd) {
    p.usable = p.a >= fsStart && p.b + SEC_SIZE <= fsEnd && sectorOk(p.a, p.magic) && sectorOk(p.b, p.magic);
    if (!p.usable) return;
    uint32_t sa = 0, sb = 0;
    bool va = seqOf(p, p.a, sa), vb = seqOf(p, p.b, sb);
    p.newest = pickNewest(va, sa, vb, sb);
    p.seq = p.newest == 0 ? sa : p.newest == 1 ? sb : 0;
}

static bool writePair(Pair &p, const std::vector<uint8_t> &bytes) {
    if (!p.usable || readOnly || bytes.empty() || bytes.size() > p.recMax) return false;
    int target = writeTarget(p.newest);
    uint32_t addr = target == 0 ? p.a : p.b;
    if (!ESP.flashEraseSector(addr / SEC_SIZE)) return false;
    if (!ESP.flashWrite(addr, reinterpret_cast<const uint32_t *>(bytes.data()), bytes.size())) return false;
    uint32_t back[16];
    for (size_t off = 0; off < bytes.size(); off += sizeof back) {
        size_t n = std::min(sizeof back, bytes.size() - off);
        if (!ESP.flashRead(addr + off, back, sizeof back) || memcmp(back, bytes.data() + off, n) != 0) return false;
    }
    p.newest = target;
    p.seq++;
    return true;
}

bool storeBegin(bool ro) {
    readOnly = ro;
    uint32_t fsStart = uint32_t(&_FS_start) - 0x40200000, fsEnd = uint32_t(&_FS_end) - 0x40200000;
    beginPair(wifi, fsStart, fsEnd);
    beginPair(conf, fsStart, fsEnd);
    return wifi.usable;
}

bool storeOk() { return wifi.usable; }
bool storeSettingsOk() { return conf.usable; }

bool storeLoad(String &ssid, String &pass) {
    if (!wifi.usable || wifi.newest < 0) return false;
    alignas(4) uint8_t buf[SETTINGS_REC_MAX];
    StoreRec r;
    if (!readBlob(wifi, wifi.newest == 0 ? wifi.a : wifi.b, buf) || !decodeRec(buf, wifi.recMax, r)) return false;
    ssid = r.ssid.c_str();
    pass = r.pass.c_str();
    return true;
}

bool storeSave(const String &ssid, const String &pass) {
    return writePair(wifi, encodeRec(StoreRec{wifi.seq + 1, ssid.c_str(), pass.c_str()}));
}

bool storeLoadSettings(Settings &s) {
    if (!conf.usable || conf.newest < 0) return false;
    alignas(4) uint8_t buf[SETTINGS_REC_MAX];
    uint32_t seq;
    return readBlob(conf, conf.newest == 0 ? conf.a : conf.b, buf) && decodeSettingsRec(buf, conf.recMax, seq, s);
}

bool storeSaveSettings(const Settings &s) { return writePair(conf, encodeSettingsRec(conf.seq + 1, s)); }
#endif
