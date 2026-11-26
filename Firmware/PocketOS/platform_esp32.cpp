// ESP32-S3 implementation of os::Platform, plus input, display and the main loop.
// Builds for the Mavrik Pocket Rev A board or the breadboard prototype: see BOARD_REV_A in config.h.
#ifdef ARDUINO

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <SD_MMC.h>
#include <Wire.h>
#include <Preferences.h>
#include <esp_heap_caps.h>
#include <Adafruit_DRV2605.h>
#include <Audio.h>
#include <ESP_I2S.h>

#include <math.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>

#include "art.h"
#include "config.h"

#if BOARD_REV_A
#define CARD_FS SD_MMC   // Rev A: microSD in 1-bit SD mode on its own pins
#else
#define CARD_FS SD       // breadboard: microSD on the screen's SPI bus
#endif
#ifndef MIC_COUNT
#define MIC_COUNT 1
#endif
#include "data.h"
#include "gfx.h"
#include "hw.h"
#include "os.h"
#include "ui.h"

// ---------------------------------------------------------------------------
// display: ST7789 on the SPI bus it shares with the microSD slot
// ---------------------------------------------------------------------------
static SemaphoreHandle_t busMx;  // screen, SD card and audio decoder take turns
struct BusLock {
  BusLock() { xSemaphoreTakeRecursive(busMx, portMAX_DELAY); }
  ~BusLock() { xSemaphoreGiveRecursive(busMx); }
};
static SPISettings tftSpi(TFT_SPI_HZ, MSBFIRST, SPI_MODE0);
static uint16_t *fbuf = nullptr;

static void tftCmd(uint8_t c, const uint8_t *data, uint8_t n) {
  digitalWrite(PIN_TFT_DC, LOW);
  SPI.write(c);
  digitalWrite(PIN_TFT_DC, HIGH);
  for (uint8_t i = 0; i < n; i++) SPI.write(data[i]);
}

static void tftBegin() {
  pinMode(PIN_TFT_CS, OUTPUT); digitalWrite(PIN_TFT_CS, HIGH);
  pinMode(PIN_TFT_DC, OUTPUT); digitalWrite(PIN_TFT_DC, HIGH);
  BusLock l;
  SPI.beginTransaction(tftSpi);
  digitalWrite(PIN_TFT_CS, LOW);
  tftCmd(0x01, nullptr, 0);  // software reset (RESET is tied to 3V3)
  digitalWrite(PIN_TFT_CS, HIGH);
  SPI.endTransaction();
  delay(150);
  uint8_t mad = LCD_ROTATION == 3 ? 0xA0 : 0x60;  // landscape
  if (TFT_MIRROR) mad ^= 0x40;
  if (TFT_BGR) mad |= 0x08;
  const uint8_t init[] = {
    0x3A, 1, 0x55,                          // 16 bits per pixel
    0x36, 1, mad,                           // orientation + colour order
    0xB2, 5, 0x0C, 0x0C, 0x00, 0x33, 0x33,  // porch
    0xB7, 1, 0x35, 0xBB, 1, 0x20, 0xC0, 1, 0x2C, 0xC2, 1, 0x01,
    0xC3, 1, 0x0B, 0xC4, 1, 0x20, 0xC6, 1, 0x0F, 0xD0, 2, 0xA4, 0xA1,
    0x00};
  SPI.beginTransaction(tftSpi);
  digitalWrite(PIN_TFT_CS, LOW);
  const uint8_t *q = init;
  while (*q) { uint8_t c = *q++, n = *q++; tftCmd(c, q, n); q += n; }
  tftCmd(TFT_INVERT ? 0x21 : 0x20, nullptr, 0);
  tftCmd(0x13, nullptr, 0);
  tftCmd(0x11, nullptr, 0);  // sleep out
  digitalWrite(PIN_TFT_CS, HIGH);
  SPI.endTransaction();
  delay(120);
  SPI.beginTransaction(tftSpi);
  digitalWrite(PIN_TFT_CS, LOW);
  tftCmd(0x29, nullptr, 0);  // display on
  digitalWrite(PIN_TFT_CS, HIGH);
  SPI.endTransaction();
}

// Sends the frame in bands of rows, letting the SD card and audio in between.
static void tftPush() {
  const int band = 12;
  for (int y = 0; y < gfx::H; y += band) {
    int y1 = std::min(gfx::H, y + band) - 1;
    BusLock l;
    SPI.beginTransaction(tftSpi);
    digitalWrite(PIN_TFT_CS, LOW);
    uint8_t ca[4] = {0, 0, uint8_t((gfx::W - 1) >> 8), uint8_t((gfx::W - 1) & 0xFF)};
    uint8_t ra[4] = {uint8_t(y >> 8), uint8_t(y & 0xFF), uint8_t(y1 >> 8), uint8_t(y1 & 0xFF)};
    tftCmd(0x2A, ca, 4);
    tftCmd(0x2B, ra, 4);
    tftCmd(0x2C, nullptr, 0);
    SPI.writeBytes((const uint8_t *)(fbuf + y * gfx::W), size_t(y1 - y + 1) * gfx::W * 2);
    digitalWrite(PIN_TFT_CS, HIGH);
    SPI.endTransaction();
  }
}

// ---------------------------------------------------------------------------
// peripherals
// ---------------------------------------------------------------------------
static Adafruit_DRV2605 drv;
static bool hapticOk = false;
static bool sdOk = false;
static Preferences prefs;

static Audio audio;  // speaker
static volatile bool audioPausedFlag = false;
static I2SClass mic;  // microphone on its own I2S receive channel
static bool micOk = false;

typedef BusLock AudioLock;

static void audioTask(void *) {
  for (;;) {
    {
      AudioLock l;
      audio.loop();
    }
    vTaskDelay(1);
  }
}

// ---------------------------------------------------------------------------
// recording (runs in its own task so drawing never drops audio)
// ---------------------------------------------------------------------------
static const uint32_t MIC_RATE = 16000;
static volatile bool recOn = false, recBusy = false;
static File recFile;
static uint32_t recBytes = 0;
static uint8_t recLv[64];
static volatile int recLvPos = 0;
static float dcX = 0, dcY = 0;

static void wavHeader(File &f, uint32_t dataBytes) {
  uint8_t h[44];
  uint32_t riff = dataBytes + 36, fmtSize = 16, rate = MIC_RATE, byteRate = MIC_RATE * 2;
  uint16_t format = 1, ch = 1, align = 2, bits = 16;
  memcpy(h, "RIFF", 4); memcpy(h + 4, &riff, 4); memcpy(h + 8, "WAVE", 4); memcpy(h + 12, "fmt ", 4);
  memcpy(h + 16, &fmtSize, 4); memcpy(h + 20, &format, 2); memcpy(h + 22, &ch, 2); memcpy(h + 24, &rate, 4);
  memcpy(h + 28, &byteRate, 4); memcpy(h + 32, &align, 2); memcpy(h + 34, &bits, 2); memcpy(h + 36, "data", 4);
  memcpy(h + 40, &dataBytes, 4);
  f.seek(0);
  f.write(h, 44);
}

static void recTask(void *) {
  static int32_t raw[256];
  static int16_t pcm[256];
  for (;;) {
    if (!recOn) { vTaskDelay(10); continue; }
    recBusy = true;
    size_t n = mic.readBytes((char *)raw, sizeof(raw)) / 4 / MIC_COUNT;  // frames (MIC_COUNT slots each)
    int32_t peak = 0;
    for (size_t i = 0; i < n; i++) {
      float x = 0;
      for (int m = 0; m < MIC_COUNT; m++) x += float(raw[i * MIC_COUNT + m] >> 8);
      x /= MIC_COUNT;
      float y = x - dcX + 0.995f * dcY;
      dcX = x; dcY = y;
      int32_t s = int32_t(y / 64.0f);
      if (s > 32767) s = 32767;
      if (s < -32768) s = -32768;
      pcm[i] = int16_t(s);
      int32_t m = s < 0 ? -s : s;
      if (m > peak) peak = m;
    }
    if (n && recOn) {
      BusLock l;
      recFile.write((uint8_t *)pcm, n * 2);
      recBytes += n * 2;
    }
    int lv = int(peak * 255L / 9000L);
    recLv[recLvPos] = uint8_t(lv > 255 ? 255 : lv);
    recLvPos = (recLvPos + 1) % 64;
    recBusy = false;
  }
}

// ---------------------------------------------------------------------------
// clock: build time or the last saved time, plus uptime
// ---------------------------------------------------------------------------
static uint64_t clockBase = 0;  // local seconds since 1970 at millis() == 0
static uint32_t lastClockSave = 0;

static long daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = unsigned(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + long(doe) - 719468;
}
static uint64_t buildTime() {
  static const char *mons = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char m[4] = {__DATE__[0], __DATE__[1], __DATE__[2], 0};
  int mon = int(strstr(mons, m) - mons) / 3 + 1;
  int day = atoi(__DATE__ + 4), year = atoi(__DATE__ + 7);
  int hh = atoi(__TIME__), mm = atoi(__TIME__ + 3), ss = atoi(__TIME__ + 6);
  return uint64_t(daysFromCivil(year, unsigned(mon), unsigned(day))) * 86400ULL + hh * 3600 + mm * 60 + ss;
}
static uint64_t nowLocal() { return clockBase + millis() / 1000; }

// ---------------------------------------------------------------------------
// os::Platform
// ---------------------------------------------------------------------------
struct EspPlatform : os::Platform {
  uint32_t ms() override { return millis(); }

  void haptic(const char *name, int level) override {
    if (!hapticOk || level <= 0) return;
    auto pick = [&](uint8_t strong, uint8_t med, uint8_t light) { return level >= 3 ? strong : (level == 2 ? med : light); };
    uint8_t seq[8] = {0};
    int n = 0;
    auto add = [&](uint8_t v) { if (n < 7) seq[n++] = v; };
    std::string k = name;
    if (k == "detent") add(pick(24, 25, 26));
    else if (k == "fine") add(26);
    else if (k == "boundary") { add(pick(7, 8, 9)); add(0x80 | 4); add(pick(7, 8, 9)); }
    else if (k == "press") add(pick(17, 18, 19));
    else if (k == "long") add(pick(47, 48, 49));
    else if (k == "stop") add(pick(1, 2, 3));
    else if (k == "locked") add(pick(7, 8, 9));
    else if (k == "hold") { add(pick(1, 2, 3)); add(0x80 | 6); add(pick(1, 2, 3)); }
    else if (k == "rec") add(pick(27, 28, 29));
    else if (k == "save") add(pick(49, 50, 51));
    else if (k == "celebrate") { add(pick(19, 20, 20)); add(0x80 | 4); add(pick(18, 19, 20)); add(0x80 | 4); add(pick(17, 18, 19)); }
    else if (k == "snap") add(pick(1, 2, 3));
    else add(pick(24, 25, 26));
    for (int i = 0; i < n; i++) drv.setWaveform(i, seq[i]);
    drv.setWaveform(n, 0);
    drv.go();
  }

  bool audioPlay(const std::string &path) override {
    AudioLock l;
    audioPausedFlag = false;
    return audio.connecttoFS(CARD_FS, path.c_str());
  }
  void audioPause(bool p) override {
    AudioLock l;
    if (p != audioPausedFlag) { audio.pauseResume(); audioPausedFlag = p; }
  }
  void audioStop() override {
    AudioLock l;
    audio.stopSong();
    audioPausedFlag = false;
  }
  bool audioRunning() override {
    AudioLock l;
    return audioPausedFlag || audio.isRunning();
  }
  uint32_t audioPos() override { AudioLock l; return audio.getAudioCurrentTime(); }
  uint32_t audioDur() override { AudioLock l; return audio.getAudioFileDuration(); }
  void audioSeek(uint32_t sec) override { AudioLock l; audio.setAudioPlayPosition(uint16_t(sec)); }
  void setVolume(int pct) override {
    AudioLock l;
    audio.setVolume(uint8_t((pct * SPEAKER_MAX_VOLUME + 50) / 100));
  }
  void setEq(const char *p) override {
    struct E { const char *n; int8_t lo, mid, hi; };
    static const E eq[] = {{"Off", 0, 0, 0},          {"Warm", 3, 0, -3},        {"Bass Boost", 6, 0, 0},
                           {"Vocal Clarity", -3, 4, 2}, {"Late Night", 3, -2, -6}, {"Treble Boost", 0, 0, 6},
                           {"Acoustic", 2, 2, 3},     {"Electronic", 4, -2, 3},  {"Spoken Word", -6, 4, 0}};
    for (const E &e : eq)
      if (strcmp(e.n, p) == 0) { AudioLock l; audio.setTone(e.lo, e.mid, e.hi); }
  }

  bool recStart(const std::string &path) override {
    if (!sdOk || !micOk) return false;
    BusLock l;
    std::string dir = path.substr(0, path.find_last_of('/'));
    if (!dir.empty()) CARD_FS.mkdir(dir.c_str());
    recFile = CARD_FS.open(path.c_str(), FILE_WRITE);
    if (!recFile) return false;
    wavHeader(recFile, 0);
    recBytes = 0; dcX = dcY = 0;
    memset(recLv, 0, sizeof recLv);
    recPath = path;
    recOn = true;
    return true;
  }
  uint32_t recStop(bool keep) override {
    if (!recOn) return 0;
    recOn = false;
    uint32_t t0 = millis();
    while (recBusy && millis() - t0 < 200) delay(1);
    BusLock l;
    wavHeader(recFile, recBytes);
    recFile.close();
    uint32_t secs = recBytes / (MIC_RATE * 2);
    if (!keep) CARD_FS.remove(recPath.c_str());
    return secs;
  }
  void recLevels(uint8_t *out, int n) override {
    int p = recLvPos;
    for (int i = 0; i < n; i++) out[i] = recLv[(p - n + i + 64) % 64];
  }
  void removeFile(const std::string &path) override { if (sdOk) { BusLock l; CARD_FS.remove(path.c_str()); } }

  std::string load(const char *key) override {
    if (sdOk) {
      BusLock l;
      std::string p = std::string("/pocket/") + key + ".txt";
      File f = CARD_FS.open(p.c_str());
      if (f) {
        std::string s;
        while (f.available()) s += char(f.read());
        f.close();
        return s;
      }
    }
    return std::string(prefs.getString(key, "").c_str());
  }
  void save(const char *key, const std::string &value) override {
    if (sdOk) {
      BusLock l;
      CARD_FS.mkdir("/pocket");
      std::string p = std::string("/pocket/") + key + ".txt";
      File f = CARD_FS.open(p.c_str(), FILE_WRITE);
      if (f) { f.write((const uint8_t *)value.data(), value.size()); f.close(); return; }
    }
    if (value.size() < 3800) prefs.putString(key, value.c_str());
  }

  void localTime(int &h, int &m, int &s, int &wday, int &mday, int &mon, int &year) override {
    uint64_t t = nowLocal();
    long days = long(t / 86400);
    uint32_t sec = uint32_t(t % 86400);
    h = int(sec / 3600); m = int((sec / 60) % 60); s = int(sec % 60);
    wday = int((days + 4) % 7);
    long z = days + 719468, era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = unsigned(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    mday = int(doy - (153 * mp + 2) / 5 + 1);
    mon = int(mp < 10 ? mp + 3 : mp - 9);
    year = int(yoe + era * 400 + (mon <= 2));
  }
  bool hasCard() override { return sdOk; }
  std::string cardInfo(bool freeSpace) override {
    if (!sdOk) return "";
    BusLock l;
    char b[32];
    if (freeSpace) {
      double gb = double(CARD_FS.totalBytes() - CARD_FS.usedBytes()) / 1e9;
      snprintf(b, sizeof b, "%.1f GB", gb);
    } else {
      double gb = double(CARD_FS.cardSize()) / 1e9;
      snprintf(b, sizeof b, "%.0f GB microSD", gb);
    }
    return b;
  }

  std::string recPath;
};

static EspPlatform platform;

// ---------------------------------------------------------------------------
// input: encoder or 3-pad touch wheel, plus buttons
// ---------------------------------------------------------------------------
struct Btn {
  int pin;
  os::Zone shortZone, longZone;
  bool longIsPress;  // long press sends pressZone(longZone) instead of longPress
  bool down = false, longFired = false;
  uint32_t changed = 0, t0 = 0;
};

#if BOARD_REV_A
static Btn buttons[] = {
  {PIN_TOUCH_CENTRE, os::Z_CENTER, os::Z_CENTER, false},  // touch pad in the middle of the wheel
  {PIN_BACK, os::Z_MENU, os::Z_MENU, false},
};
#else
static Btn buttons[] = {
  {PIN_ENC_SW, os::Z_CENTER, os::Z_CENTER, false},
  {PIN_BACK, os::Z_MENU, os::Z_MENU, false},
  {PIN_UP, os::Z_PLAY, os::Z_PLAY, false},
  {PIN_DOWN, os::Z_NEXT, os::Z_PREV, true},
};
#endif
static const int NBTN = sizeof(buttons) / sizeof(buttons[0]);
static Btn action{PIN_ACTION, os::Z_NONE, os::Z_NONE, false};

#if BOARD_REV_A
static float centreBase = 0;
static bool centreTouched() {
  float raw = touchRead(PIN_TOUCH_CENTRE);
  float pct = (raw - centreBase) / centreBase;
  if (pct < CENTRE_THRESHOLD * 0.3f) centreBase += (raw - centreBase) * 0.002f;  // follow slow drift
  return pct > CENTRE_THRESHOLD;
}
static bool btnPressed(const Btn &b) { return b.pin == PIN_TOUCH_CENTRE ? centreTouched() : digitalRead(b.pin) == LOW; }
#else
static bool btnPressed(const Btn &b) { return digitalRead(b.pin) == LOW; }
#endif

static void pollButtons() {
  uint32_t now = millis();
  for (int i = 0; i < NBTN; i++) {
    Btn &b = buttons[i];
    bool pressed = btnPressed(b);
    if (pressed != b.down && now - b.changed > 25) {
      b.down = pressed;
      b.changed = now;
      if (pressed) { b.t0 = now; b.longFired = false; }
      else if (!b.longFired) os::pressZone(b.shortZone);
    } else if (pressed && b.down && !b.longFired && now - b.t0 >= 520) {
      b.longFired = true;
      if (b.longIsPress) os::pressZone(b.longZone); else os::longPress(b.longZone);
    }
  }
  bool ap = digitalRead(action.pin) == LOW;
  if (ap != action.down && now - action.changed > 25) {
    action.down = ap;
    action.changed = now;
    if (ap) { action.t0 = now; action.longFired = false; }
    else if (!action.longFired) os::actionPress();
  } else if (ap && action.down && !action.longFired && now - action.t0 >= 1000) {
    action.longFired = true;
    os::toggleHold();
  }
}

#if !USE_TOUCH_WHEEL
static volatile int encSteps = 0;
static volatile uint32_t encLastUs = 0;
static void IRAM_ATTR onEncoder() {
  uint32_t t = micros();
  if (t - encLastUs < 1500) return;  // contact bounce
  encLastUs = t;
  if (digitalRead(PIN_ENC_DT) == HIGH) encSteps = encSteps + 1; else encSteps = encSteps - 1;
}
static void pollWheel() {
  noInterrupts();
  int n = encSteps;
  encSteps = 0;
  interrupts();
  if (n) os::turn(n * ENC_DIR);
}
static void wheelBegin() {
  pinMode(PIN_ENC_CLK, INPUT_PULLUP);
  pinMode(PIN_ENC_DT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_CLK), onEncoder, FALLING);
}
#else
// Three interleaved copper pads (todbot's touchwheel0 layout, MIT licence).
static const uint8_t TW_PINS[3] = {PIN_ENC_CLK, PIN_ENC_DT, PIN_TOUCH_C};
static float twBase[3];

static void wheelBegin() {
  for (int p = 0; p < 3; p++) {
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) { sum += touchRead(TW_PINS[p]); delay(2); }
    twBase[p] = sum / 16.0f;
  }
#if BOARD_REV_A
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) { sum += touchRead(PIN_TOUCH_CENTRE); delay(2); }
  centreBase = sum / 16.0f;
#endif
}

// Finger angle in degrees, 0 = top and clockwise, or -1 with no finger.
static float wheelAngle() {
  float pct[3];
  for (int p = 0; p < 3; p++) {
    float raw = touchRead(TW_PINS[p]);
    pct[p] = (raw - twBase[p]) / twBase[p];
    if (pct[p] < TOUCH_THRESHOLD * 0.3f) twBase[p] += (raw - twBase[p]) * 0.002f;
  }
  int s0 = 0;
  for (int p = 1; p < 3; p++) if (pct[p] > pct[s0]) s0 = p;
  if (pct[s0] < TOUCH_THRESHOLD) return -1;
  int nxt = (s0 + 1) % 3, prv = (s0 + 2) % 3;
  float vs = pct[s0], vn = pct[nxt] > 0 ? pct[nxt] : 0, vp = pct[prv] > 0 ? pct[prv] : 0;
  float deg = s0 * 120.0f;
  if (vn >= vp) deg += 120.0f * vn / (vs + vn); else deg -= 120.0f * vp / (vs + vp);
  deg = deg * TOUCH_WHEEL_DIR + TOUCH_WHEEL_OFFSET_DEG;
  while (deg < 0) deg += 360.0f;
  while (deg >= 360.0f) deg -= 360.0f;
  return deg;
}

static os::Zone zoneOf(float a) {
  if (a >= 315 || a < 45) return os::Z_MENU;
  if (a < 135) return os::Z_NEXT;
  if (a < 225) return os::Z_PLAY;
  return os::Z_PREV;
}

static void pollWheel() {
  static bool touching = false, longDone = false;
  static float last = 0, acc = 0, moved = 0;
  static uint32_t t0 = 0;
  static os::Zone zone = os::Z_NONE;
  const float DETENT = 18.0f;
  float a = wheelAngle();
  uint32_t now = millis();
  if (a >= 0 && !touching) {
    touching = true; longDone = false; last = a; acc = 0; moved = 0; t0 = now; zone = zoneOf(a);
  } else if (a >= 0) {
    float d = a - last;
    if (d > 180) d -= 360;
    if (d < -180) d += 360;
    last = a; acc += d; moved += fabsf(d);
    int n = 0;
    while (acc >= DETENT) { acc -= DETENT; n++; }
    while (acc <= -DETENT) { acc += DETENT; n--; }
    if (n) os::turn(n);
    if (!longDone && moved < 11.5f && now - t0 >= 520) { longDone = true; os::longPress(zone); }
  } else if (touching) {
    touching = false;
    if (!longDone && moved < 11.5f) os::pressZone(zone);
  }
}
#endif

// ---------------------------------------------------------------------------
// setup and loop
// ---------------------------------------------------------------------------
static std::vector<std::string> cardPaths;

static bool isAudioName(const String &n0) {
  String n = n0;
  n.toLowerCase();
  return n.endsWith(".mp3") || n.endsWith(".m4a") || n.endsWith(".aac") || n.endsWith(".flac") ||
         n.endsWith(".wav") || n.endsWith(".ogg") || n.endsWith(".opus");
}

static void scanMusic(const char *dirPath, int depth) {
  File dir = CARD_FS.open(dirPath);
  if (!dir || !dir.isDirectory()) return;
  File f = dir.openNextFile();
  int count = 0;
  while (f && count < 400) {
    String path = f.path();
    if (f.isDirectory()) { if (depth < 2) scanMusic(path.c_str(), depth + 1); }
    else if (isAudioName(String(f.name()))) {
      std::string sp(path.c_str());
      bool known = false;
      for (const std::string &k : cardPaths) if (k == sp) known = true;
      if (!known) { data::addCardTrack(sp); count++; }
    }
    f = dir.openNextFile();
  }
}

static uint32_t lastFrame = 0;

// MavrikOS-style /library.txt: Title|Artist|m:ss|/music/file.wav
static void readLibrary() {
  File f = CARD_FS.open("/library.txt");
  if (!f) return;
  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (!line.length() || line[0] == '#') continue;
    std::string L(line.c_str());
    std::vector<std::string> p;
    size_t a = 0;
    while (true) { size_t b = L.find('|', a); p.push_back(L.substr(a, b - a)); if (b == std::string::npos) break; a = b + 1; }
    if (p.size() < 4 || !CARD_FS.exists(p[3].c_str())) continue;
    int id = data::addCardTrack(p[3]);
    data::Media &m = data::M[id];
    if (m.ar == "On this card") {  // not matched to a library song: use the file's own details
      m.t = p[0]; m.ar = p[1];
      int mm = 0, ss = 0;
      if (sscanf(p[2].c_str(), "%d:%d", &mm, &ss) == 2) m.d = mm * 60 + ss;
    }
    cardPaths.push_back(p[3]);
  }
  f.close();
}

void hwSetup() {
  Serial.begin(115200);
  prefs.begin("pocketos", false);
  clockBase = buildTime();
  uint64_t saved = prefs.getULong64("clock", 0);
  if (saved > clockBase) clockBase = saved;

  busMx = xSemaphoreCreateRecursiveMutex();
#if BOARD_REV_A
  pinMode(PIN_AMP_EN, OUTPUT); digitalWrite(PIN_AMP_EN, LOW);       // speaker off until audio starts
  pinMode(PIN_DAC_XSMT, OUTPUT); digitalWrite(PIN_DAC_XSMT, HIGH);  // headphone DAC unmuted
  pinMode(PIN_HP_DET, INPUT_PULLUP);
  pinMode(PIN_SD_DET, INPUT_PULLUP);
  pinMode(PIN_HAPTIC_EN, OUTPUT); digitalWrite(PIN_HAPTIC_EN, HIGH);
  analogSetPinAttenuation(PIN_VBAT, ADC_11db);
  ledcAttach(PIN_TFT_BL, 20000, 8);
  ledcWrite(PIN_TFT_BL, 0);                                         // dark until the first frame
#else
  pinMode(PIN_SD_CS, OUTPUT); digitalWrite(PIN_SD_CS, HIGH);
#endif
  SPI.begin(PIN_SCK, PIN_MISO, PIN_MOSI, -1);
  tftBegin();
  fbuf = (uint16_t *)heap_caps_malloc(size_t(gfx::W) * gfx::H * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!fbuf) {
    Serial.println("No frame buffer: set Tools > PSRAM to OPI PSRAM");
    for (;;) delay(1000);
  }
  gfx::begin(fbuf, true);
  gfx::fill(0, 0, gfx::W, gfx::H, gfx::BLACK);
  tftPush();
#if BOARD_REV_A
  ledcWrite(PIN_TFT_BL, TFT_BACKLIGHT);
#endif

  for (int i = 0; i < NBTN; i++) pinMode(buttons[i].pin, INPUT_PULLUP);
  pinMode(action.pin, INPUT_PULLUP);
  wheelBegin();  // touch wheel: keep hands off it while it starts

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
  delay(2);                    // DRV2605L wakes up after EN goes high
  hapticOk = drv.begin(&Wire);
  if (hapticOk) {
#if HAPTIC_MOTOR_LRA
    drv.selectLibrary(6);
    drv.useLRA();
    drv.writeRegister8(DRV2605_REG_FEEDBACK, 0xB6);
    drv.writeRegister8(DRV2605_REG_MODE, 0x07);
    drv.writeRegister8(DRV2605_REG_GO, 0x01);
    uint32_t t0 = millis();
    while ((drv.readRegister8(DRV2605_REG_GO) & 0x01) && millis() - t0 < 2000) delay(10);
#else
    drv.selectLibrary(1);
    drv.useERM();
#endif
    drv.setMode(DRV2605_MODE_INTTRIG);
  }

  {
    BusLock l;
#if BOARD_REV_A
    SD_MMC.setPins(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_D0);
    sdOk = SD_MMC.begin("/sdcard", true, false, SDMMC_FREQ_DEFAULT);  // 1-bit mode
#else
    sdOk = SD.begin(PIN_SD_CS, SPI, 20000000);
#endif
  }

  data::init();
  art::init();
  if (sdOk) {
    BusLock l;
    CARD_FS.mkdir("/music");
    CARD_FS.mkdir("/ideas");
    CARD_FS.mkdir("/pocket");
    readLibrary();
    scanMusic("/music", 0);
  }

  audio.setPinout(PIN_AMP_BCLK, PIN_AMP_LRC, PIN_AMP_DIN);
  xTaskCreatePinnedToCore(audioTask, "audio", 12288, nullptr, 3, nullptr, 0);

  mic.setPins(PIN_MIC_SCK, PIN_MIC_WS, -1, PIN_MIC_SD);
#if BOARD_REV_A
  // 4 x ICS-52000 daisy-chained: one TDM frame = 4 slots of 32 bits (SCK = 128 x 16 kHz = 2.048 MHz)
  micOk = mic.begin(I2S_MODE_TDM, MIC_RATE, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_STEREO,
                    int8_t(I2S_TDM_SLOT0 | I2S_TDM_SLOT1 | I2S_TDM_SLOT2 | I2S_TDM_SLOT3));
#else
  micOk = mic.begin(I2S_MODE_STD, MIC_RATE, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT);
#endif
  xTaskCreatePinnedToCore(recTask, "rec", 6144, nullptr, 2, nullptr, 0);

  os::init(&platform);
  ui::begin();
#if BOARD_REV_A
  Serial.printf("Rev A board: battery %.2f V, card switch %s, headphones %s\n",
                analogReadMilliVolts(PIN_VBAT) * 2 / 1000.0f, digitalRead(PIN_SD_DET) ? "high" : "low",
                digitalRead(PIN_HP_DET) ? "out" : "in");
#endif
  Serial.printf("Pocket OS ready. SD %s, mic %s, haptics %s, %d card songs\n", sdOk ? "ok" : "missing",
                micOk ? "ok" : "missing", hapticOk ? "ok" : "missing", int(data::CARD.size()));
}

void hwLoop() {
  pollWheel();
  pollButtons();
#if BOARD_REV_A
  {  // speaker only while something plays and no headphones are in
    static uint32_t lastAmp = 0;
    if (millis() - lastAmp > 100) {
      lastAmp = millis();
      bool phones = digitalRead(PIN_HP_DET) == LOW;
      digitalWrite(PIN_AMP_EN, (!phones && platform.audioRunning()) ? HIGH : LOW);
    }
  }
#endif
  os::tick();
  uint32_t now = millis();
  uint32_t gap = ui::wantsFast(now) ? 33 : 250;
  if (now - lastFrame >= gap) {
    lastFrame = now;
    if (ui::render(now)) tftPush();
  }
  if (now - lastClockSave > 300000) {
    lastClockSave = now;
    prefs.putULong64("clock", nowLocal());
  }
  delay(1);
}

#endif  // ARDUINO
