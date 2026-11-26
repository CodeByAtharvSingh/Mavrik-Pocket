#pragma once
// Pocket OS 1.3: the state and behaviour of the browser prototype, ported to C++.
// Everything here is hardware-free; the Platform interface does the real work.
#include <stdint.h>
#include <string>
#include <vector>

#include "data.h"
#include "gfx.h"

namespace os {

// ---- what the OS needs from the device ----
struct Platform {
  virtual ~Platform() {}
  virtual uint32_t ms() = 0;
  virtual void haptic(const char *name, int level) = 0;   // level 0 off .. 3 strong
  // Real audio files (songs on the card, recorded ideas)
  virtual bool audioPlay(const std::string &path) = 0;
  virtual void audioPause(bool paused) = 0;
  virtual void audioStop() = 0;
  virtual bool audioRunning() = 0;
  virtual uint32_t audioPos() = 0;
  virtual uint32_t audioDur() = 0;
  virtual void audioSeek(uint32_t sec) = 0;
  virtual void setVolume(int pct) = 0;
  virtual void setEq(const char *preset) = 0;
  // Microphone
  virtual bool recStart(const std::string &path) = 0;
  virtual uint32_t recStop(bool keep) = 0;                // returns length in seconds
  virtual void recLevels(uint8_t *out, int n) = 0;        // recent levels 0..255, oldest first
  virtual void removeFile(const std::string &path) = 0;
  // Small key/value store for settings and the to-do list
  virtual std::string load(const char *key) = 0;
  virtual void save(const char *key, const std::string &value) = 0;
  // Local time (from the build time or the last saved time)
  virtual void localTime(int &h, int &m, int &s, int &wday, int &mday, int &mon, int &year) = 0;
  virtual bool hasCard() = 0;
  virtual std::string cardInfo(bool freeSpace) = 0;
};

enum Zone : uint8_t { Z_MENU, Z_PREV, Z_NEXT, Z_PLAY, Z_CENTER, Z_NONE };
enum K : uint8_t { K_HOME, K_LIST, K_NOW, K_COVER, K_CLOCK, K_SW, K_BRICK, K_PHONE, K_RADIO, K_READ, K_TODAY, K_WEEK };
enum Src : uint8_t {
  S_NONE, S_MUSIC, S_IDEAS, S_TODO, S_READING, S_RADIO, S_ARTISTS, S_ARTIST, S_ALBUMS, S_ALBUM, S_SONGS, S_IDS,
  S_GENRES, S_PLAYLISTS, S_PL, S_PODS, S_SHOW, S_BOOKS, S_BOOK, S_EXTRAS, S_BADGES, S_UPDATE, S_SETTINGS, S_OPT,
  S_ABOUT
};

struct Entry {
  K k = K_HOME;
  Src src = S_NONE;
  int sel = 0, top = 0, uid = 0;
  int ai = -1, pi = -1, bi = -1, d = 0, p = 0;
  data::OptKey key = data::O_ACT;
  std::string ar, title;
  std::vector<int> ids;
};

enum ActKind : uint8_t {
  A_NONE, A_GO, A_PLAY, A_NOW, A_COVER, A_REC, A_SYNC, A_TODO, A_TODOREC, A_TODOSYNC, A_LOCKED, A_BADGE, A_INFO,
  A_RADIO, A_SHUFFLE, A_TOGGLE, A_PICK
};
enum Toggle : uint8_t { T_SHUF, T_PHLINK, T_AUTOPHONE, T_POCKETCTL, T_SC, T_LOSSLESS };

struct Act {
  ActKind kind = A_NONE;
  int i = 0;             // play index, todo id, radio index, badge index, toggle
  Entry go;
  std::string text;      // locked / info text, pick value
  data::OptKey key = data::O_ACT;
};

struct Item {
  std::string label, detail;
  const char *ic = nullptr;
  gfx::RGB icC = {255, 255, 255};
  int icA = 255;
  bool icThemed = true;  // icon uses the text colour
  int bg = -1;           // art id for a thumbnail
  bool chev = false, check = false, dot = false, dim = false;
  gfx::RGB dotC = {61, 155, 255};
  int mid = -1;
  const char *pv = nullptr;  // home preview key
  Act act;
};

struct ListData {
  std::string title;
  int amb = -1;          // art id for the blurred background (-1: current song)
  std::vector<Item> items;
  std::vector<int> playIds;
};

struct Todo {
  int id = 0;
  std::string t, due, from, path;
  bool done = false, synced = true, voice = false;
  int dur = 0;
  uint32_t ts = 0;
};

enum NpMode : uint8_t { NP_NORMAL, NP_SCRUB, NP_RATE, NP_LYRICS };
enum Source : uint8_t { SRC_LOCAL, SRC_RADIO, SRC_PHONE };
enum SheetItem : uint8_t { SH_NEXT, SH_OTG, SH_LOVE, SH_ALBUM, SH_ARTIST, SH_PLAYED, SH_AI, SH_SYNC, SH_DEL };

struct Brick {
  struct B { float x, y; int r; bool alive; };
  B bricks[40];
  float px = 133, bx = 156.5f, by = 218, vx = 0, vy = 0;
  bool stuck = true, paused = false, over = false, won = false, inited = false;
  int lives = 3, score = 0;
  std::string msg;
  uint32_t lastT = 0;
};

struct State {
  bool boot = true;
  std::vector<Entry> stack;
  bool navPop = false;
  int navN = 0;
  uint32_t navT = 0;
  std::vector<int> queue;
  int qi = 0;
  float pos = 82;
  bool playing = false;
  int vol = 56;
  NpMode npMode = NP_NORMAL;
  uint32_t volT = 0;
  Source src = SRC_LOCAL;
  bool shuf = false;
  std::string rep = "Off", hapt = "Medium", theme = "Dark", eq = "Off", vlim = "Off", act = "Record Idea";
  std::string tmo = "1 min", wpm = "300", sleepOpt = "Off", clickPack = "Classic";
  bool click = true, sc = true, lossless = true;
  uint32_t sleepAt = 0;
  std::vector<int> otg;
  std::vector<uint8_t> loved, rate, played, synced;
  std::vector<int> ideas;
  struct Rec { bool on = false; uint32_t t0 = 0; std::string quote, doc, path; bool todo = false; } rec;
  float todayListen = 3510, todayRead = 840;
  int todayIdeas = 2;
  bool closed[3] = {false, false, false};  // listen, read, ideas
  int streak = 12;
  bool streakSafe = false;
  bool badges[data::NBADGE] = {true, true, false, false, false, false};
  struct Celeb { bool on = false; int r = 0; std::string title, sub; } celeb;
  uint32_t celebT = 0;
  int tsel = 0;
  bool weekSeen = false;
  struct Week { int i = 0; uint32_t t0 = 0; bool paused = false; uint32_t pt = 0; int n = 0; } wk;
  bool autoPhone = true, pocketCtl = true;
  std::vector<Todo> todos;
  int todoN = 0;
  bool phLink = true, hot = true;
  struct Ph { int i = 0; float pos = 63; bool playing = false; int vol = 62; uint32_t volT = 0; } ph;
  int ri = 1;
  bool rOn = false;
  bool rFav[data::NST] = {};
  struct Rd { int doc = 0, line = 0; bool speed = false; int w = 0; bool run = false, done = false; } rd;
  int rpos[data::NDOC] = {};
  bool hold = false, sleep = false, cc = false, ccAdj = false;
  int ccSel = 0;
  struct Sheet { bool on = false; int mid = 0, sel = 0; std::vector<SheetItem> items; } sheet;
  int ci = 0;
  bool flip = false;
  int fsel = 0;
  struct Toast { bool on = false; std::string t; const char *ic = nullptr; } toast;
  uint32_t toastT = 0;
  char letter = 0;
  uint32_t letterT = 0;
  struct Sw { bool run = false; uint32_t t0 = 0, acc = 0; std::vector<uint32_t> laps; } sw;
  Brick bk;
};

// Icons (16x16 SVG paths) shared with the screens.
namespace ic {
extern const char *flame, *magnet, *week, *medal, *today, *update, *music, *pod, *book, *extras, *set, *shuf, *now,
    *phone, *mic, *radio, *hot, *rep, *moon, *sun, *hapt, *spk, *lock, *plus, *heart, *next, *album, *person, *check,
    *spark, *trash, *sync, *fwd, *back, *todo, *circle, *done, *chev, *star, *headphones, *speaker, *speakerLoud;
}

extern const float GOAL[3];
extern const gfx::RGB RING_C[3];
extern const char *RING_T[3];

void init(Platform *p);
void tick();                   // call often from the main loop
State &st();
Platform &pf();
const Entry &topE();
const data::Media *curM();
ListData listFor(const Entry &e);
std::string ideaTitle(const data::Media &m);
int volLimit();
uint32_t now();
bool anyPlaying();
int effectivePos();             // playback position in whole seconds
uint32_t lastInput();
uint32_t bootStart();

// input
void turn(int n);
void pressZone(Zone z);
void longPress(Zone z);
void actionPress();
void toggleHold();
bool listLike();               // true when Previous/Next should scroll rather than skip

}  // namespace os
