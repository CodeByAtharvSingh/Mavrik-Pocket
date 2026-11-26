#include "os.h"

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "art.h"

using data::M;
using gfx::RGB;
using gfx::hex;

namespace os {

namespace ic {
const char *flame = "M8 15c-3 0-5-2.1-5-4.8 0-2.9 2.2-4.3 2.9-7.4 1.5 1.1 2.2 2.5 2.2 3.8.7-.6 1.1-1.5 1.1-2.6 2 1.4 3.8 3.8 3.8 6.2C13 12.9 11 15 8 15z";
const char *magnet = "M3.5 2.5v6a4.5 4.5 0 0 0 9 0v-6 M3.5 2.5h3v6a1.5 1.5 0 0 0 3 0v-6h3 M3.5 5.2h3 M9.5 5.2h3";
const char *week = "M2.5 3.5h11v10h-11z M2.5 6.5h11 M5.5 2v3 M10.5 2v3";
const char *medal = "M5.5 9.5L4 14.5l4-2 4 2-1.5-5 M3.8 5.8a4.2 4.2 0 1 0 8.4 0a4.2 4.2 0 1 0-8.4 0";
const char *today = "M2.5 8a5.5 5.5 0 1 0 11 0a5.5 5.5 0 1 0-11 0 M5.3 8a2.7 2.7 0 1 0 5.4 0a2.7 2.7 0 1 0-5.4 0";
const char *update = "M8 2.5v8 M4.5 7L8 10.5 11.5 7 M3 13.5h10";
const char *music = "M6 12.5V3.6l7-1.6v9 M2.7 12.5a1.8 1.8 0 1 0 3.6 0a1.8 1.8 0 1 0-3.6 0 M9.7 11a1.8 1.8 0 1 0 3.6 0a1.8 1.8 0 1 0-3.6 0";
const char *pod = "M6.4 7a1.6 1.6 0 1 0 3.2 0a1.6 1.6 0 1 0-3.2 0 M5.2 10.2a4 4 0 1 1 5.6 0 M3.2 12.3a6.6 6.6 0 1 1 9.6 0 M8 9.4v4.8";
const char *book = "M2.5 3.5h3.8a1.7 1.7 0 0 1 1.7 1.2a1.7 1.7 0 0 1 1.7-1.2h3.8v9h-3.8a1.7 1.7 0 0 0-1.7 1a1.7 1.7 0 0 0-1.7-1h-3.8z M8 4.7v8.8";
const char *extras = "M3 3h4v4H3z M9 3h4v4H9z M3 9h4v4H3z M9 9h4v4H9z";
const char *set = "M5.8 8a2.2 2.2 0 1 0 4.4 0a2.2 2.2 0 1 0-4.4 0 M8 1.8v2 M8 12.2v2 M1.8 8h2 M12.2 8h2 M3.6 3.6l1.4 1.4 M11 11l1.4 1.4 M3.6 12.4L5 11 M11 5l1.4-1.4";
const char *shuf = "M2 4.5h2.4c3 0 4.2 7 7.2 7H14 M2 11.5h2.4c1.2 0 2-.9 2.7-2.2 M9.1 6.7c.7-1.3 1.5-2.2 2.5-2.2H14 M12.2 2.8L14 4.5l-1.8 1.7 M12.2 9.8L14 11.5l-1.8 1.7";
const char *now = "M3 6.5v3 M5.5 4.5v7 M8 2.5v11 M10.5 5v6 M13 7v2";
const char *phone = "M5 1.8h6a1 1 0 0 1 1 1v10.4a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V2.8a1 1 0 0 1 1-1z M7 12h2";
const char *mic = "M6 2.5h4v6.5a2 2 0 0 1-4 0z M3.5 8a4.5 4.5 0 0 0 9 0 M8 12.5v2";
const char *radio = "M2.5 6.5h11v7h-11z M5 6.5l6-4 M4.8 10a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0-3 0 M10 9h1.8 M10 11h1.8";
const char *hot = "M8 10.5v3 M6 8.5a2.8 2.8 0 0 1 4 0 M4 6.5a5.6 5.6 0 0 1 8 0 M2 4.5a8.5 8.5 0 0 1 12 0";
const char *rep = "M3 7.5V6.5a2 2 0 0 1 2-2h8 M11 2.5l2 2-2 2 M13 8.5v1a2 2 0 0 1-2 2H3 M5 13.5l-2-2 2-2";
const char *moon = "M13 9.6A5.5 5.5 0 1 1 6.4 3a4.4 4.4 0 0 0 6.6 6.6z";
const char *sun = "M5.5 8a2.5 2.5 0 1 0 5 0a2.5 2.5 0 1 0-5 0 M8 1.5v1.5 M8 13v1.5 M1.5 8H3 M13 8h1.5 M3.4 3.4l1.1 1.1 M11.5 11.5l1.1 1.1 M3.4 12.6l1.1-1.1 M11.5 4.5l1.1-1.1";
const char *hapt = "M5.5 2.5h5v11h-5z M3 5.5v5 M13 5.5v5 M1 7v2 M15 7v2";
const char *spk = "M2.5 6h2.4L8.5 3v10L4.9 10H2.5z M11 5.6a3.4 3.4 0 0 1 0 4.8 M12.8 3.7a6 6 0 0 1 0 8.6";
const char *lock = "M4.5 7.5h7v6h-7z M6 7.5V5.5a2 2 0 0 1 4 0v2";
const char *plus = "M8 3v10 M3 8h10";
const char *heart = "M8 13.2C8 13.2 2.6 10.1 2.6 6.4C2.6 4.8 3.8 3.6 5.3 3.6C6.5 3.6 7.5 4.3 8 5.3C8.5 4.3 9.5 3.6 10.7 3.6C12.2 3.6 13.4 4.8 13.4 6.4C13.4 10.1 8 13.2 8 13.2z";
const char *next = "M2.5 4h11 M2.5 8h7 M2.5 12h5 M11.5 9.5l2 2-2 2";
const char *album = "M2.5 8a5.5 5.5 0 1 0 11 0a5.5 5.5 0 1 0-11 0 M6.5 8a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0-3 0";
const char *person = "M5.5 5a2.5 2.5 0 1 0 5 0a2.5 2.5 0 1 0-5 0 M3 13.5c.6-2.4 2.6-3.8 5-3.8s4.4 1.4 5 3.8";
const char *check = "M3.5 8.5l3 3 6-7";
const char *spark = "M8 2l1.4 3.6L13 7l-3.6 1.4L8 12l-1.4-3.6L3 7l3.6-1.4z";
const char *trash = "M3 4.5h10 M6 4.5V3h4v1.5 M4.5 4.5l.7 9h5.6l.7-9";
const char *sync = "M13 6.5A5 5 0 0 0 4 4.5 M3 2.5v2.5h2.5 M3 9.5a5 5 0 0 0 9 2 M13 13.5V11h-2.5";
const char *fwd = "M13 8a5 5 0 1 1-1.5-3.6 M12 1.8v2.8H9.2";
const char *back = "M3 8a5 5 0 1 0 1.5-3.6 M4 1.8v2.8h2.8";
const char *todo = "M2.3 4.3l1.4 1.4 2.4-2.6 M8.2 4.5h5.5 M2.3 10.3l1.4 1.4 2.4-2.6 M8.2 10.5h5.5";
const char *circle = "M3 8a5 5 0 1 0 10 0a5 5 0 1 0-10 0";
const char *done = "M3 8a5 5 0 1 0 10 0a5 5 0 1 0-10 0 M5.7 8.1l1.6 1.6 3-3.4";
const char *chev = "M6 3.5L10.5 8L6 12.5";
const char *star = "M8 1.6l1.95 3.95 4.35.63-3.15 3.07.74 4.33L8 11.53l-3.89 2.05.74-4.33L1.7 6.18l4.35-.63z";
const char *headphones = "M3 10.5V8.5a5 5 0 0 1 10 0v2 M2.5 10h2.7v4H2.5z M10.8 10h2.7v4h-2.7z";
const char *speaker = "M2.5 6h2.4L8.5 3v10L4.9 10H2.5z";
const char *speakerLoud = "M2.5 6h2.4L8.5 3v10L4.9 10H2.5z M11 5.6a3.4 3.4 0 0 1 0 4.8 M12.8 3.7a6 6 0 0 1 0 8.6";
}  // namespace ic

const float GOAL[3] = {3600, 900, 3};
const RGB RING_C[3] = {hex(0xffb547), hex(0x79d1ff), hex(0xff6b81)};
const char *RING_T[3] = {"Listen", "Read", "Ideas"};
static const char *RING_DONE[3] = {"An hour of music today", "Fifteen minutes of reading today",
                                   "Three ideas captured today"};
static const int VIS = 8;

static Platform *P = nullptr;
static State S;
static int uidN = 1;
static int fast = 0;
static uint32_t lastTurn = 0, lastIn = 0, lastTick = 0, rsvpAt = 0, ringCheckAt = 0, settingsDirtyAt = 0;
static int loadedId = -1;           // media id loaded in the real audio player
static bool audioPaused = false, audioFailed = false, forceReload = false;
static uint32_t loadT = 0;

State &st() { return S; }
Platform &pf() { return *P; }
uint32_t now() { return P ? P->ms() : 0; }
static void touch() { lastIn = now(); }
const Entry &topE() { return S.stack.back(); }
static Entry &topRef() { return S.stack.back(); }
const data::Media *curM() { return S.queue.empty() ? nullptr : &M[S.queue[S.qi]]; }
static int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

static void ensureSizes() {
  size_t n = M.size();
  if (S.loved.size() < n) S.loved.resize(n, 0);
  if (S.rate.size() < n) S.rate.resize(n, 0);
  if (S.played.size() < n) S.played.resize(n, 0);
  if (S.synced.size() < n) S.synced.resize(n, 0);
}

// ---------------------------------------------------------------------------
// persistence
// ---------------------------------------------------------------------------
static std::vector<std::string> splitLines(const std::string &s, char sep) {
  std::vector<std::string> out;
  size_t a = 0;
  while (a <= s.size()) {
    size_t b = s.find(sep, a);
    if (b == std::string::npos) b = s.size();
    out.push_back(s.substr(a, b - a));
    a = b + 1;
  }
  return out;
}

static void saveSettings() {
  std::string v;
  auto kv = [&](const char *k, const std::string &x) { v += k; v += '='; v += x; v += '\n'; };
  auto b = [](bool x) { return std::string(x ? "1" : "0"); };
  kv("hapt", S.hapt); kv("theme", S.theme); kv("eq", S.eq); kv("vlim", S.vlim); kv("act", S.act);
  kv("tmo", S.tmo); kv("wpm", S.wpm); kv("clickPack", S.clickPack); kv("rep", S.rep);
  kv("click", b(S.click)); kv("sc", b(S.sc)); kv("lossless", b(S.lossless)); kv("shuf", b(S.shuf));
  kv("autoPhone", b(S.autoPhone)); kv("pocketCtl", b(S.pocketCtl)); kv("phLink", b(S.phLink)); kv("hot", b(S.hot));
  kv("vol", std::to_string(S.vol));
  P->save("settings", v);
}
static void settingsChanged() { settingsDirtyAt = now() | 1; }

static void loadSettings() {
  std::string v = P->load("settings");
  for (const std::string &line : splitLines(v, '\n')) {
    size_t e = line.find('=');
    if (e == std::string::npos) continue;
    std::string k = line.substr(0, e), x = line.substr(e + 1);
    bool on = x == "1";
    if (k == "hapt") S.hapt = x; else if (k == "theme") S.theme = x; else if (k == "eq") S.eq = x;
    else if (k == "vlim") S.vlim = x; else if (k == "act") S.act = x; else if (k == "tmo") S.tmo = x;
    else if (k == "wpm") S.wpm = x; else if (k == "clickPack") S.clickPack = x; else if (k == "rep") S.rep = x;
    else if (k == "click") S.click = on; else if (k == "sc") S.sc = on; else if (k == "lossless") S.lossless = on;
    else if (k == "shuf") S.shuf = on; else if (k == "autoPhone") S.autoPhone = on;
    else if (k == "pocketCtl") S.pocketCtl = on; else if (k == "phLink") S.phLink = on; else if (k == "hot") S.hot = on;
    else if (k == "vol") S.vol = clampi(atoi(x.c_str()), 0, 100);
  }
}

static void saveTodos() {
  std::string v;
  for (const Todo &t : S.todos) {
    v += t.done ? '1' : '0';
    v += '\t'; v += t.synced ? '1' : '0';
    v += '\t'; v += t.voice ? '1' : '0';
    v += '\t'; v += std::to_string(t.dur);
    v += '\t'; v += t.due; v += '\t'; v += t.from; v += '\t'; v += t.path; v += '\t'; v += t.t; v += '\n';
  }
  P->save("todos", v);
}

static void loadTodos() {
  S.todos.clear();
  std::string v = P->load("todos");
  if (v.empty()) {
    struct T { const char *t, *due, *from; bool done; };
    static const T seed[5] = {{"Order the PCB samples", "Today", "Pocket", false},
                              {"Call Dad back", "Today", "iPhone", false},
                              {"Pay the electricity bill", "Today", "Laptop", false},
                              {"Book the Friday sound check", "Fri", "iPhone", false},
                              {"Charge the camera batteries", "Today", "Pocket", true}};
    for (int i = 0; i < 5; i++) {
      Todo t; t.id = i + 1; t.t = seed[i].t; t.due = seed[i].due; t.from = seed[i].from; t.done = seed[i].done;
      S.todos.push_back(t);
    }
  } else {
    int id = 1;
    for (const std::string &line : splitLines(v, '\n')) {
      std::vector<std::string> f = splitLines(line, '\t');
      if (f.size() < 8) continue;
      Todo t; t.id = id++;
      t.done = f[0] == "1"; t.synced = f[1] == "1"; t.voice = f[2] == "1"; t.dur = atoi(f[3].c_str());
      t.due = f[4]; t.from = f[5]; t.path = f[6]; t.t = f[7];
      S.todos.push_back(t);
    }
  }
  S.todoN = int(S.todos.size());
}

static void saveIdeas() {
  std::string v;
  for (int id : S.ideas) {
    const data::Media &m = M[id];
    if (m.path.empty()) continue;
    v += m.path; v += '\t'; v += m.t; v += '\t'; v += m.al; v += '\t'; v += std::to_string(m.d);
    v += '\t'; v += S.synced[id] ? '1' : '0'; v += '\t'; v += std::to_string(m.num); v += '\t'; v += m.quote; v += '\n';
  }
  P->save("ideas", v);
}

static void loadIdeas() {
  std::vector<int> mine;
  for (const std::string &line : splitLines(P->load("ideas"), '\n')) {
    std::vector<std::string> f = splitLines(line, '\t');
    if (f.size() < 7) continue;
    data::Media m;
    m.kind = data::IDEA; m.path = f[0]; m.t = f[1]; m.al = f[2]; m.d = atoi(f[3].c_str()); m.ar = "Voice note";
    m.num = atoi(f[5].c_str()); m.quote = f[6]; m.art = art::IDEA;
    M.push_back(m);
    int id = int(M.size()) - 1;
    ensureSizes();
    S.synced[id] = f[4] == "1";
    mine.push_back(id);
  }
  S.ideas = mine;
  for (int id : data::SEED_IDEAS) S.ideas.push_back(id);
}

// ---------------------------------------------------------------------------
// feedback
// ---------------------------------------------------------------------------
static void haptic(const char *name) {
  int lvl = S.hapt == "Off" ? 0 : (S.hapt == "Light" ? 1 : (S.hapt == "Strong" ? 3 : 2));
  P->haptic(name, lvl);
}
static void toast(const std::string &t, const char *icon) {
  S.toast.on = true; S.toast.t = t; S.toast.ic = icon; S.toastT = now();
}
static void locked() { haptic("locked"); toast("Hold is on", ic::lock); }
static void wake() { S.sleep = false; haptic("press"); }

int volLimit() { return S.vlim == "85%" ? 85 : (S.vlim == "70%" ? 70 : 100); }

// ---------------------------------------------------------------------------
// real audio follows the OS state
// ---------------------------------------------------------------------------
static void syncAudio() {
  const data::Media *m = curM();
  bool want = S.playing && S.src == SRC_LOCAL && m && !m->path.empty() && !S.rec.on && !S.boot;
  if (want) {
    int id = S.queue[S.qi];
    if (loadedId != id || forceReload) {
      forceReload = false;
      if (loadedId >= 0) P->audioStop();
      audioFailed = !P->audioPlay(m->path);
      loadedId = id; audioPaused = false; loadT = now();
      if (S.pos > 1 && !audioFailed) P->audioSeek(uint32_t(S.pos));
    } else if (audioPaused) {
      P->audioPause(false); audioPaused = false;
    }
  } else if (loadedId >= 0) {
    bool same = m && S.queue[S.qi] == loadedId;
    if (!same) { P->audioStop(); loadedId = -1; audioPaused = false; }
    else if (!audioPaused) { P->audioPause(true); audioPaused = true; }
  }
}
static void seekTo(float pos) {
  S.pos = pos;
  if (loadedId >= 0 && curM() && S.queue[S.qi] == loadedId) P->audioSeek(uint32_t(pos));
}
static void applyVolume() { P->setVolume(S.vol); }

bool anyPlaying() {
  return (S.playing && !S.queue.empty()) || (S.rOn && S.hot) || (S.ph.playing && S.phLink);
}
int effectivePos() { return int(S.pos); }
uint32_t lastInput() { return lastIn; }
static uint32_t bootT0 = 0;
uint32_t bootStart() { return bootT0; }

// ---------------------------------------------------------------------------
// navigation
// ---------------------------------------------------------------------------
static void brickInit();

static void goTo(Entry e) {
  uidN += 1;
  e.uid = uidN;
  if (e.k == K_LIST && e.src == S_OPT) {
    const data::OptList &o = data::opt(e.key);
    std::string cv;
    switch (e.key) {
      case data::O_ACT: cv = S.act; break;
      case data::O_CLICK: cv = S.clickPack; break;
      case data::O_HAPT: cv = S.hapt; break;
      case data::O_THEME: cv = S.theme; break;
      case data::O_TMO: cv = S.tmo; break;
      case data::O_WPM: cv = S.wpm; break;
      case data::O_EQ: cv = S.eq; break;
      case data::O_VLIM: cv = S.vlim; break;
      case data::O_REP: cv = S.rep; break;
      case data::O_SLEEP: cv = S.sleepOpt; break;
      default: break;
    }
    e.sel = 0;
    for (size_t i = 0; i < o.vals.size(); i++) if (cv == o.vals[i]) e.sel = int(i);
  }
  if (e.k == K_LIST) e.top = std::max(0, e.sel - VIS + 1);
  S.navPop = false; S.navN++; S.navT = now(); S.npMode = NP_NORMAL; S.flip = false;
  if (e.k == K_COVER) {
    const data::Media *m = curM();
    S.ci = 0;
    if (m && m->kind == data::SONG && m->ai >= 0)
      for (size_t i = 0; i < data::COVER.size(); i++) if (data::COVER[i] == m->ai) S.ci = int(i);
  }
  if (e.k == K_BRICK && !S.bk.inited) brickInit();
  if (e.k == K_READ) { S.rd = State::Rd(); S.rd.doc = e.d; S.rd.line = S.rpos[e.d]; }
  if (e.k == K_TODAY) S.tsel = 0;
  if (e.k == K_WEEK) { int n = S.wk.n + 1; S.wk = State::Week(); S.wk.t0 = now(); S.wk.n = n; S.weekSeen = true; }
  S.stack.push_back(e);
}
static Entry entry(K k, Src src = S_NONE) { Entry e; e.k = k; e.src = src; return e; }

static void goBack() {
  if (S.stack.size() < 2) { haptic("boundary"); return; }
  S.stack.pop_back();
  S.navPop = true; S.navN++; S.navT = now(); S.npMode = NP_NORMAL; S.flip = false;
}

static void stopOthers(Source keep) {
  if (keep != SRC_LOCAL && S.playing) S.playing = false;
  if (keep != SRC_RADIO && S.rOn) S.rOn = false;
  if (keep != SRC_PHONE && S.ph.playing) S.ph.playing = false;
  S.src = keep;
}

static std::vector<int> shuffled(std::vector<int> a) {
  for (int i = int(a.size()) - 1; i > 0; i--) { int j = rand() % (i + 1); std::swap(a[i], a[j]); }
  return a;
}

static void playList(const std::vector<int> &ids, int i) {
  if (ids.empty()) return;
  std::vector<int> q = ids;
  int qi = clampi(i, 0, int(q.size()) - 1);
  if (S.shuf && M[q[qi]].kind == data::SONG) {
    int first = q[qi];
    std::vector<int> rest;
    for (int j = 0; j < int(q.size()); j++) if (j != qi) rest.push_back(q[j]);
    rest = shuffled(rest);
    q.clear(); q.push_back(first); q.insert(q.end(), rest.begin(), rest.end());
    qi = 0;
  }
  ensureSizes();
  const data::Media &m = M[q[qi]];
  if (m.kind != data::SONG) S.played[q[qi]] = 1;
  stopOthers(SRC_LOCAL);
  S.queue = q; S.qi = qi; S.pos = 0; S.playing = true; S.flip = false;
  forceReload = true;
  if (topE().k != K_NOW) goTo(entry(K_NOW));
}

static void setShuffle(bool v) {
  S.shuf = v;
  if (v && S.queue.size() > 1) {
    std::vector<int> head(S.queue.begin(), S.queue.begin() + S.qi + 1), tail(S.queue.begin() + S.qi + 1, S.queue.end());
    tail = shuffled(tail);
    head.insert(head.end(), tail.begin(), tail.end());
    S.queue = head;
  }
  settingsChanged();
}

static void setSleep(const std::string &v) {
  int mins = v == "15 Minutes" ? 15 : (v == "30 Minutes" ? 30 : (v == "1 Hour" ? 60 : 0));
  S.sleepOpt = v;
  S.sleepAt = mins ? now() + uint32_t(mins) * 60000 : 0;
}

static void phonePlay() {
  if (!S.phLink) { haptic("boundary"); toast("Phone not connected", ic::phone); return; }
  bool was = S.ph.playing;
  if (!was) stopOthers(SRC_PHONE);
  S.ph.playing = !was;
}
static void phoneSkip(int dir) {
  if (!S.phLink) { haptic("boundary"); return; }
  if (dir < 0 && S.ph.pos > 3) { S.ph.pos = 0; return; }
  S.ph.i = (S.ph.i + dir + data::NPH) % data::NPH;
  S.ph.pos = 0;
}
static void radioSkip(int dir) { S.ri = (S.ri + dir + data::NST) % data::NST; }

static void playPause() {
  K k = topE().k;
  if (k == K_READ && S.rd.speed) { S.rd.run = !S.rd.run; S.rd.done = false; rsvpAt = 0; return; }
  if (k == K_PHONE || (k != K_RADIO && k != K_NOW && S.src == SRC_PHONE)) { phonePlay(); return; }
  if (k == K_RADIO || (k != K_NOW && S.src == SRC_RADIO)) {
    if (!S.hot) { toast("Turn on Hotspot first", ic::hot); return; }
    if (!S.rOn) stopOthers(SRC_RADIO);
    S.rOn = !S.rOn;
    return;
  }
  if (S.queue.empty()) {
    stopOthers(SRC_LOCAL);
    S.queue = shuffled(data::SONGS); S.qi = 0; S.pos = 0; S.playing = true;
    return;
  }
  if (!S.playing) stopOthers(SRC_LOCAL);
  S.playing = !S.playing;
}

static void skip(int dir) {
  const data::Media *m = curM();
  if (!m) return;
  if (m->kind == data::POD || m->kind == data::BOOK) {
    seekTo(std::max(0.f, std::min(float(m->d - 1), S.pos + (dir > 0 ? 30 : -15))));
    toast(dir > 0 ? "Forward 30 s" : "Back 15 s", dir > 0 ? ic::fwd : ic::back);
    return;
  }
  if (dir < 0 && S.pos > 3) { seekTo(0); return; }
  int qi = S.qi + dir;
  if (qi < 0) { seekTo(0); return; }
  if (qi >= int(S.queue.size())) {
    if (S.rep == "All") qi = 0;
    else { S.pos = 0; S.playing = false; S.qi = 0; return; }
  }
  S.qi = qi; S.pos = 0;
}

static void pocketSkip(int dir) {
  if (S.src == SRC_PHONE && S.phLink) { phoneSkip(dir); return; }
  if (S.src == SRC_RADIO) { radioSkip(dir); return; }
  skip(dir);
}

// ---------------------------------------------------------------------------
// rings, streak, week
// ---------------------------------------------------------------------------
static float todayVal(int r) { return r == 0 ? S.todayListen : (r == 1 ? S.todayRead : float(S.todayIdeas)); }

static void celebrate(int r) {
  S.closed[r] = true;
  std::string sub;
  if (!S.streakSafe) {
    S.streak += 1; S.streakSafe = true;
    sub = "Day " + std::to_string(S.streak) + " of your streak is safe";
  }
  if (S.closed[0] && S.closed[1] && S.closed[2] && !S.badges[2]) {
    S.badges[2] = true;
    sub = "All three rings · Full Circle unlocked the Typewriter click";
  }
  if (sub.empty()) sub = RING_DONE[r];
  S.celeb.on = true; S.celeb.r = r; S.celeb.title = std::string(RING_T[r]) + " ring closed"; S.celeb.sub = sub;
  S.celebT = now();
  haptic("celebrate");
}

static void checkRings() {
  if (S.celeb.on) return;
  const int order[3] = {2, 0, 1};
  for (int k = 0; k < 3; k++) {
    int r = order[k];
    if (!S.closed[r] && todayVal(r) >= GOAL[r]) { celebrate(r); return; }
  }
}

static void weekNav(int dir, bool autoNav) {
  int i = S.wk.i + dir, n = S.wk.n + 1;
  if (i < 0) {
    S.wk = State::Week(); S.wk.t0 = now(); S.wk.n = n;
    if (!autoNav) haptic("boundary");
    return;
  }
  if (i >= 5) { S.weekSeen = true; goBack(); return; }
  S.wk = State::Week(); S.wk.i = i; S.wk.t0 = now(); S.wk.n = n;
  if (!autoNav) haptic("detent");
}

static void todaysMix() {
  int h, mi, se, wd, md, mo, yr;
  P->localTime(h, mi, se, wd, md, mo, yr);
  ensureSizes();
  std::vector<int> pool, rest;
  for (int id : data::SONGS) if (S.loved[id] || S.rate[id] >= 4) pool.push_back(id);
  for (size_t i = 0; i < data::SONGS.size(); i++) {
    int id = data::SONGS[i];
    if (std::find(pool.begin(), pool.end(), id) == pool.end() && (int(i) * 7 + md) % 5 == 0) rest.push_back(id);
  }
  pool.insert(pool.end(), rest.begin(), rest.end());
  std::vector<int> mix = shuffled(pool);
  if (mix.size() > 10) mix.resize(10);
  stopOthers(SRC_LOCAL);
  S.queue = mix; S.qi = 0; S.pos = 0; S.playing = true;
  toast("Today’s Mix · new every morning", ic::shuf);
  goTo(entry(K_NOW));
}

// ---------------------------------------------------------------------------
// recording
// ---------------------------------------------------------------------------
static std::string hmA() {
  int h, m, s, wd, md, mo, yr;
  P->localTime(h, m, s, wd, md, mo, yr);
  char b[16];
  snprintf(b, sizeof b, "%d:%02d %s", (h % 12) ? h % 12 : 12, m, h < 12 ? "AM" : "PM");
  return b;
}

static std::string freePath(const char *dir, const char *prefix) {
  static int counter = 0;
  for (int i = 0; i < 2000; i++) {
    counter++;
    char p[48];
    snprintf(p, sizeof p, "%s/%s-%03d.wav", dir, prefix, counter);
    bool used = false;
    for (const data::Media &m : M) if (m.path == p) used = true;
    for (const Todo &t : S.todos) if (t.path == p) used = true;
    if (!used) return p;
  }
  return std::string(dir) + "/" + prefix + "-x.wav";
}

static void recStart(bool forTodo) {
  if (!P->hasCard()) { haptic("boundary"); toast("Insert a microSD card to record", ic::mic); return; }
  const Entry &e = topE();
  std::string quote, doc;
  if (e.k == K_READ && !S.rd.speed) {
    const data::Doc &D = data::DOCS[S.rd.doc];
    quote = S.rd.line < int(D.lines.size()) ? D.lines[S.rd.line] : "";
    doc = D.shortName;
  }
  std::string path = forTodo ? freePath("/todo", "task") : freePath("/ideas", "idea");
  if (!P->recStart(path)) { haptic("boundary"); toast("Microphone not ready", ic::mic); return; }
  haptic("rec");
  S.rec.on = true; S.rec.t0 = now(); S.rec.quote = quote; S.rec.doc = doc; S.rec.todo = forTodo; S.rec.path = path;
  S.sleep = false; S.cc = false; S.sheet.on = false;
  syncAudio();
}

static void recStop(bool save) {
  if (!S.rec.on) return;
  uint32_t secs = P->recStop(save);
  int dur = std::max(1, int(secs ? secs : (now() - S.rec.t0 + 500) / 1000));
  State::Rec r = S.rec;
  S.rec = State::Rec();
  if (!save) {
    haptic("boundary");
    toast("Recording discarded", ic::trash);
    syncAudio();
    return;
  }
  if (r.todo) {
    Todo t;
    t.id = ++S.todoN; t.due = "Today"; t.from = "Pocket"; t.synced = false; t.voice = true; t.dur = dur;
    t.ts = now(); t.path = r.path;
    S.todos.push_back(t);
    saveTodos();
    haptic("save");
    toast(std::string("Voice task saved · ") + (S.phLink ? "syncing" : "syncs later"), ic::todo);
    syncAudio();
    return;
  }
  int num = 0;
  for (const data::Media &m : M) if (m.kind == data::IDEA) num++;
  data::Media m;
  m.kind = data::IDEA; m.t = r.doc.empty() ? "" : "Note on " + r.doc; m.d = dur; m.ar = "Voice note"; m.al = hmA();
  m.num = num + 1; m.quote = r.quote; m.art = art::IDEA; m.path = r.path;
  M.push_back(m);
  ensureSizes();
  S.ideas.insert(S.ideas.begin(), int(M.size()) - 1);
  S.todayIdeas += 1;
  saveIdeas();
  haptic("save");
  toast("Idea saved · " + data::fmt(dur), ic::check);
  ringCheckAt = now() + 900;
  syncAudio();
}

static void syncIdeas() {
  if (!S.phLink) { haptic("boundary"); toast("Connect your phone first", ic::phone); return; }
  ensureSizes();
  int n = 0;
  for (int id : S.ideas) if (!S.synced[id]) { S.synced[id] = 1; n++; }
  for (int id : S.ideas) {
    data::Media &m = M[id];
    if (m.t.empty()) m.t = !m.quote.empty() ? "Thought while reading" : "New idea · " + data::fmt(m.d);
  }
  saveIdeas();
  toast(n ? "Synced " + std::to_string(n) + (n == 1 ? " idea" : " ideas") + " to your phone" : "Everything is synced",
        ic::sync);
}

std::string ideaTitle(const data::Media &m) {
  int id = int(&m - &M[0]);
  bool synced = id >= 0 && id < int(S.synced.size()) && S.synced[id];
  if (!m.t.empty() && synced) return m.t;
  return "Idea " + std::to_string(m.num) + " · " + m.al;
}

static void todoToggle(int id) {
  Todo *tt = nullptr;
  for (Todo &t : S.todos) if (t.id == id) { t.done = !t.done; t.synced = false; t.ts = now(); tt = &t; }
  if (!tt) return;
  saveTodos();
  if (tt->done) {
    int left = 0;
    for (const Todo &t : S.todos) if (!t.done && t.due == "Today") left++;
    if (left == 0) { haptic("celebrate"); toast("All done for today", ic::check); }
    else {
      haptic("save");
      toast(std::string("Done · ") + (S.phLink ? "syncing to your devices" : "syncs when your phone is near"), ic::check);
    }
  } else { haptic("press"); toast("Back on your list", ic::todo); }
}

static void syncTodos() {
  if (!S.phLink) { haptic("boundary"); toast("Connect your phone first", ic::phone); return; }
  int n = 0;
  for (Todo &t : S.todos) if (!t.synced) { t.synced = true; n++; }
  saveTodos();
  toast(n ? "Synced " + std::to_string(n) + (n == 1 ? " change" : " changes") + " with your Mavrik Account"
          : "To-do is up to date", ic::sync);
}

// ---------------------------------------------------------------------------
// lists
// ---------------------------------------------------------------------------
static std::vector<int> plist(const std::string &p) {
  ensureSizes();
  std::vector<int> r;
  auto cat = [&](int ai, int n) {
    const auto &ids = data::ALB[ai].ids;
    for (int i = 0; i < int(ids.size()) && (n < 0 || i < n); i++) r.push_back(ids[i]);
  };
  if (p == "otg") return S.otg;
  if (p == "loved") { for (int id : data::SONGS) if (S.loved[id]) r.push_back(id); return r; }
  if (p == "top") { for (int id : data::SONGS) if (S.rate[id] >= 4) r.push_back(id); return r; }
  if (p == "recent") { cat(1, -1); cat(5, -1); cat(10, -1); return r; }
  if (p == "drive") { cat(5, -1); cat(11, 3); cat(3, 3); return r; }
  if (p == "sunday") { cat(2, 3); cat(9, -1); cat(6, 3); return r; }
  if (p == "card") return data::CARD;
  cat(3, -1); cat(2, -1);
  return r;
}

static Item row(const std::string &label, const std::string &detail = "", bool chev = false) {
  Item it; it.label = label; it.detail = detail; it.chev = chev; return it;
}
static Act go(Entry e) { Act a; a.kind = A_GO; a.go = e; return a; }
static Act act(ActKind k, int i = 0) { Act a; a.kind = k; a.i = i; return a; }
static Entry listE(Src s) { return entry(K_LIST, s); }
static std::string onoff(bool b) { return b ? "On" : "Off"; }

ListData listFor(const Entry &e) {
  ensureSizes();
  ListData L;
  const data::Media *cur = curM();
  Src src = e.k == K_HOME ? S_NONE : e.src;
  auto songRows = [&](const std::vector<int> &ids, bool withArtist) {
    L.playIds = ids;
    for (size_t i = 0; i < ids.size(); i++) {
      const data::Media &m = M[ids[i]];
      Item it = row(m.t, withArtist ? m.ar : (m.d ? data::fmt(m.d) : ""));
      it.mid = ids[i]; it.act = act(A_PLAY, int(i));
      L.items.push_back(it);
    }
  };
  if (e.k == K_HOME) {
    int unsynced = 0;
    for (int id : S.ideas) if (!S.synced[id]) unsynced++;
    bool todoPend = false;
    for (const Todo &t : S.todos) if (!t.synced) todoPend = true;
    auto home = [&](const char *label, const char *icon, const char *pv, Act a, bool dot = false, uint32_t dc = 0xffffff) {
      Item it; it.label = label; it.ic = icon; it.pv = pv; it.act = a; it.dot = dot; it.dotC = hex(dc);
      L.items.push_back(it);
    };
    home("Today", ic::today, "today", go(entry(K_TODAY)), !S.streakSafe, 0xffb547);
    home("Music", ic::music, "music", go(listE(S_MUSIC)));
    home("Phone", ic::phone, "phone", go(entry(K_PHONE)), S.phLink, 0x34c759);
    home("To-do", ic::todo, "todo", go(listE(S_TODO)), todoPend, 0xff9f0a);
    home("Ideas", ic::mic, "ideas", go(listE(S_IDEAS)), unsynced > 0, 0xff9f0a);
    home("Reading", ic::book, "reading", go(listE(S_READING)));
    home("Extras", ic::extras, "extras", go(listE(S_EXTRAS)));
    home("Settings", ic::set, "settings", go(listE(S_SETTINGS)));
    if (cur) home("Now Playing", ic::now, "now", act(A_NOW));
    L.title = "Pocket";
    return L;
  }
  switch (src) {
    case S_MUSIC: {
      L.title = "Music";
      Item a = row("Cover Flow", "", true); a.act = act(A_COVER); L.items.push_back(a);
      Item b = row("Playlists", "", true); b.act = go(listE(S_PLAYLISTS)); L.items.push_back(b);
      Item c = row("Artists", "", true); c.act = go(listE(S_ARTISTS)); L.items.push_back(c);
      Item d = row("Albums", "", true); d.act = go(listE(S_ALBUMS)); L.items.push_back(d);
      Item f = row("Songs", std::to_string(data::SONGS.size()), true); f.act = go(listE(S_SONGS)); L.items.push_back(f);
      Item g = row("Genres", "", true); g.act = go(listE(S_GENRES)); L.items.push_back(g);
      Item h = row("Podcasts", "", true); h.act = go(listE(S_PODS)); L.items.push_back(h);
      Item i = row("Radio", "", true); i.act = go(listE(S_RADIO)); L.items.push_back(i);
      Item j = row("Shuffle Songs"); j.act = act(A_SHUFFLE); L.items.push_back(j);
      return L;
    }
    case S_IDEAS: {
      int unsynced = 0;
      for (int id : S.ideas) if (!S.synced[id]) unsynced++;
      L.title = "Ideas"; L.amb = art::IDEA; L.playIds = S.ideas;
      Item r = row("Record New Idea"); r.ic = ic::mic; r.icThemed = false; r.icC = hex(0xff453a); r.act = act(A_REC);
      L.items.push_back(r);
      for (size_t i = 0; i < S.ideas.size(); i++) {
        int id = S.ideas[i];
        Item it = row(ideaTitle(M[id]), data::fmt(M[id].d));
        it.dot = !S.synced[id]; it.dotC = hex(0xff9f0a); it.mid = id; it.act = act(A_PLAY, int(i));
        L.items.push_back(it);
      }
      Item s = row(unsynced ? "Sync " + std::to_string(unsynced) + " with Phone" : "All Synced");
      s.ic = ic::sync; s.icThemed = false; s.icC = hex(0x64d2ff); s.act = act(A_SYNC);
      L.items.push_back(s);
      return L;
    }
    case S_TODO: {
      L.title = "To-do"; L.amb = art::TODO;
      Item r = row("New Voice Task"); r.ic = ic::mic; r.icThemed = false; r.icC = hex(0xff453a); r.act = act(A_TODOREC);
      L.items.push_back(r);
      int pend = 0;
      auto add = [&](const Todo &t) {
        Item it = row(!t.t.empty() ? t.t : "Voice task · " + data::fmt(t.dur),
                      t.done ? "Done" : (t.voice && t.t.empty() && !t.synced ? "On sync" : t.due));
        it.ic = t.done ? ic::done : ic::circle; it.icThemed = false;
        it.icC = t.done ? hex(0x34c759) : (S.theme == "Light" ? hex(0x111114) : gfx::WHITE);
        it.icA = t.done ? 255 : 191;
        it.dot = !t.synced; it.dotC = hex(0xff9f0a); it.dim = t.done; it.act = act(A_TODO, t.id);
        L.items.push_back(it);
      };
      for (const Todo &t : S.todos) if (!t.done) add(t);
      for (const Todo &t : S.todos) if (t.done) add(t);
      for (const Todo &t : S.todos) if (!t.synced) pend++;
      Item s = row(pend ? "Sync " + std::to_string(pend) + " with your phone" : "Synced · Mavrik Account");
      s.ic = ic::sync; s.icThemed = false; s.icC = hex(0x64d2ff); s.act = act(A_TODOSYNC);
      L.items.push_back(s);
      return L;
    }
    case S_READING: {
      L.title = "Reading";
      for (int i = 0; i < data::NDOC; i++) {
        const data::Doc &D = data::DOCS[i];
        int pct = int(roundf(100.f * S.rpos[i] / std::max(1, int(D.lines.size()) - 1)));
        Item it = row(D.t, std::string(D.kind) + (pct ? " · " + std::to_string(pct) + "%" : ""), true);
        Entry r = entry(K_READ); r.d = i; it.act = go(r);
        L.items.push_back(it);
      }
      Item a = row("Audiobooks", "", true); a.act = go(listE(S_BOOKS)); L.items.push_back(a);
      Entry o = listE(S_OPT); o.key = data::O_WPM;
      Item w = row("Reading Speed", S.wpm + " wpm", true); w.act = go(o); L.items.push_back(w);
      return L;
    }
    case S_RADIO: {
      L.title = "Radio";
      for (int i = 0; i < data::NST; i++) {
        std::string g = data::STATIONS[i].g;
        size_t dot = g.find(" · ");
        Item it = row(data::STATIONS[i].n, S.rFav[i] ? "Saved" : g.substr(0, dot));
        it.bg = art::ST0 + i; it.act = act(A_RADIO, i);
        L.items.push_back(it);
      }
      return L;
    }
    case S_ARTISTS: {
      L.title = "Artists";
      for (const std::string &a : data::ARTISTS) {
        Entry x = listE(S_ARTIST); x.ar = a;
        Item it = row(a, "", true); it.act = go(x); L.items.push_back(it);
      }
      return L;
    }
    case S_ARTIST: {
      L.title = e.ar;
      std::vector<int> ids, als;
      for (int i = 0; i < data::NALB; i++)
        if (e.ar == data::ALB[i].ar) { als.push_back(i); ids.insert(ids.end(), data::ALB[i].ids.begin(), data::ALB[i].ids.end()); }
      if (!als.empty()) L.amb = art::ALB0 + als[0];
      Entry all = listE(S_IDS); all.title = e.ar; all.ids = ids;
      Item a = row("All Songs", std::to_string(ids.size()), true); a.act = go(all); L.items.push_back(a);
      for (int ai : als) {
        Entry x = listE(S_ALBUM); x.ai = ai;
        Item it = row(data::ALB[ai].t, std::to_string(data::ALB[ai].yr), true); it.bg = art::ALB0 + ai; it.act = go(x);
        L.items.push_back(it);
      }
      return L;
    }
    case S_ALBUMS: {
      L.title = "Albums";
      std::vector<int> order;
      for (int i = 0; i < data::NALB; i++) order.push_back(i);
      std::stable_sort(order.begin(), order.end(),
                       [](int a, int b) { return data::sortKey(data::ALB[a].t) < data::sortKey(data::ALB[b].t); });
      for (int ai : order) {
        Entry x = listE(S_ALBUM); x.ai = ai;
        Item it = row(data::ALB[ai].t, "", true); it.bg = art::ALB0 + ai; it.act = go(x); L.items.push_back(it);
      }
      return L;
    }
    case S_ALBUM: {
      const data::Album &a = data::ALB[e.ai];
      L.title = a.t; L.amb = art::ALB0 + e.ai;
      songRows(a.ids, false);
      return L;
    }
    case S_SONGS: {
      L.title = "Songs"; L.playIds = data::SONGS;
      for (size_t i = 0; i < data::SONGS.size(); i++) {
        Item it = row(M[data::SONGS[i]].t); it.mid = data::SONGS[i]; it.act = act(A_PLAY, int(i)); L.items.push_back(it);
      }
      return L;
    }
    case S_IDS: L.title = e.title; songRows(e.ids, false); return L;
    case S_GENRES: {
      L.title = "Genres";
      for (const std::string &g : data::GENRES) {
        std::vector<int> ids;
        for (int id : data::SONGS) if (M[id].g == g) ids.push_back(id);
        Entry x = listE(S_IDS); x.title = g; x.ids = ids;
        Item it = row(g, std::to_string(ids.size()), true); it.act = go(x); L.items.push_back(it);
      }
      return L;
    }
    case S_PLAYLISTS: {
      L.title = "Playlists";
      for (int i = 0; i < data::NPL; i++) {
        const data::Playlist &p = data::PLAYLISTS[i];
        std::string det;
        if (std::string(p.k) == "otg" && !S.otg.empty()) det = std::to_string(S.otg.size());
        if (std::string(p.k) == "card") det = std::to_string(data::CARD.size());
        Entry x = listE(S_PL); x.p = i; x.title = p.t;
        Item it = row(p.t, det, true); it.act = go(x); L.items.push_back(it);
      }
      return L;
    }
    case S_PL: {
      std::string k = data::PLAYLISTS[e.p].k;
      std::vector<int> ids = plist(k);
      L.title = e.title;
      if (ids.empty()) {
        Item it = row(k == "otg" ? "Hold centre on any song to add it"
                                 : (k == "card" ? "Put songs in a music folder on the card" : "Nothing here yet"));
        it.dim = true; L.items.push_back(it);
        return L;
      }
      songRows(ids, true);
      return L;
    }
    case S_PODS: {
      L.title = "Podcasts";
      for (int pi = 0; pi < data::NPOD; pi++) {
        int nn = 0;
        for (int id : data::PODS[pi].ids) if (!S.played[id]) nn++;
        Entry x = listE(S_SHOW); x.pi = pi;
        Item it = row(data::PODS[pi].t, nn ? std::to_string(nn) + " new" : "", true);
        it.bg = art::POD0 + pi; it.act = go(x); L.items.push_back(it);
      }
      return L;
    }
    case S_SHOW: {
      const data::Show &p = data::PODS[e.pi];
      L.title = p.t; L.amb = art::POD0 + e.pi; L.playIds = p.ids;
      for (size_t i = 0; i < p.ids.size(); i++) {
        int id = p.ids[i];
        Item it = row(M[id].t, data::fmt(M[id].d));
        it.dot = !S.played[id]; it.dotC = hex(0x3d9bff); it.mid = id; it.act = act(A_PLAY, int(i));
        L.items.push_back(it);
      }
      return L;
    }
    case S_BOOKS: {
      L.title = "Audiobooks";
      for (int bi = 0; bi < data::NBOOK; bi++) {
        Entry x = listE(S_BOOK); x.bi = bi;
        Item it = row(data::BOOKS[bi].t, data::BOOKS[bi].by, true); it.bg = art::BOOK0 + bi; it.act = go(x);
        L.items.push_back(it);
      }
      return L;
    }
    case S_BOOK: {
      const data::Book &b = data::BOOKS[e.bi];
      L.title = b.t; L.amb = art::BOOK0 + e.bi; L.playIds = b.ids;
      for (size_t i = 0; i < b.ids.size(); i++) {
        Item it = row(M[b.ids[i]].t, data::fmt(M[b.ids[i]].d)); it.mid = b.ids[i]; it.act = act(A_PLAY, int(i));
        L.items.push_back(it);
      }
      return L;
    }
    case S_EXTRAS: {
      L.title = "Extras";
      Item a = row("Clock", "", true); a.act = go(entry(K_CLOCK)); L.items.push_back(a);
      Item b = row("Stopwatch", "", true); b.act = go(entry(K_SW)); L.items.push_back(b);
      Item c = row("Brick", "", true); c.act = go(entry(K_BRICK)); L.items.push_back(c);
      Entry o = listE(S_OPT); o.key = data::O_SLEEP;
      Item d = row("Sleep Timer", S.sleepOpt, true); d.act = go(o); L.items.push_back(d);
      return L;
    }
    case S_BADGES: {
      L.title = "Badges";
      for (int i = 0; i < data::NBADGE; i++) {
        bool got = S.badges[i];
        std::string det = got ? "Unlocked"
                              : (std::string(data::BADGES[i].k) == "two" ? std::to_string(std::max(0, 14 - S.streak)) + " days to go"
                                                                         : "Locked");
        Item it = row(data::BADGES[i].t, det);
        it.ic = got ? ic::medal : ic::lock; it.icThemed = false;
        it.icC = got ? hex(0xffd166) : gfx::WHITE; it.icA = got ? 255 : 115;
        it.act = act(A_BADGE, i);
        L.items.push_back(it);
      }
      return L;
    }
    case S_UPDATE: {
      L.title = "Software Update";
      L.items.push_back(row("Pocket OS 1.3", "Installed"));
      const char *notes[] = {"New: To-do, synced with your Mavrik Account", "New: Today rings and streaks",
                             "New: controls with the screen off", "New: snap-aware Phone mode",
                             "New: Typewriter and Soft clicks", "Updates arrive through the Mavrik app"};
      for (const char *n : notes) { Item it = row(n); it.dim = true; L.items.push_back(it); }
      return L;
    }
    case S_SETTINGS: {
      L.title = "Settings";
      auto optRow = [&](const char *label, const std::string &det, data::OptKey k) {
        Entry o = listE(S_OPT); o.key = k;
        Item it = row(label, det, true); it.act = go(o); L.items.push_back(it);
      };
      auto togRow = [&](const char *label, const std::string &det, Toggle t) {
        Item it = row(label, det); it.act = act(A_TOGGLE, t); L.items.push_back(it);
      };
      Item a = row("About", "", true); a.act = go(listE(S_ABOUT)); L.items.push_back(a);
      Item u = row("Software Update", "Up to date", true); u.act = go(listE(S_UPDATE)); L.items.push_back(u);
      optRow("Action Button", S.act, data::O_ACT);
      togRow("Phone", S.phLink ? "Connected" : "Off", T_PHLINK);
      togRow("Auto Phone Mode", onoff(S.autoPhone), T_AUTOPHONE);
      togRow("Pocket Controls", onoff(S.pocketCtl), T_POCKETCTL);
      Item f = row("Find My Pocket", "In the app"); f.act.kind = A_INFO;
      f.act.text = "Your phone app shows where Pocket was last seen"; L.items.push_back(f);
      optRow("Haptics", S.hapt, data::O_HAPT);
      optRow("Click Sound", S.click ? S.clickPack : "Off", data::O_CLICK);
      optRow("Appearance", S.theme, data::O_THEME);
      optRow("Screen Timeout", S.tmo, data::O_TMO);
      optRow("Reading Speed", S.wpm + " wpm", data::O_WPM);
      optRow("EQ", S.eq, data::O_EQ);
      togRow("Sound Check", onoff(S.sc), T_SC);
      optRow("Volume Limit", S.vlim, data::O_VLIM);
      togRow("Lossless Audio", onoff(S.lossless), T_LOSSLESS);
      togRow("Shuffle", onoff(S.shuf), T_SHUF);
      optRow("Repeat", S.rep, data::O_REP);
      return L;
    }
    case S_OPT: {
      const data::OptList &o = data::opt(e.key);
      std::string cv;
      switch (e.key) {
        case data::O_ACT: cv = S.act; break;
        case data::O_CLICK: cv = S.clickPack; break;
        case data::O_HAPT: cv = S.hapt; break;
        case data::O_THEME: cv = S.theme; break;
        case data::O_TMO: cv = S.tmo; break;
        case data::O_WPM: cv = S.wpm; break;
        case data::O_EQ: cv = S.eq; break;
        case data::O_VLIM: cv = S.vlim; break;
        case data::O_REP: cv = S.rep; break;
        case data::O_SLEEP: cv = S.sleepOpt; break;
        default: break;
      }
      L.title = o.title;
      for (const char *x : o.vals) {
        if (e.key == data::O_CLICK && std::string(x) == "Typewriter" && !S.badges[2]) {
          Item it = row("Typewriter", "Locked"); it.act.kind = A_LOCKED;
          it.act.text = "close all three rings in one day"; L.items.push_back(it);
          continue;
        }
        Item it = row(e.key == data::O_WPM ? std::string(x) + " words a minute" : std::string(x));
        it.check = cv == x; it.act.kind = A_PICK; it.act.key = e.key; it.act.text = x;
        L.items.push_back(it);
      }
      return L;
    }
    case S_ABOUT: {
      L.title = "About";
      int eps = 0;
      for (int pi = 0; pi < data::NPOD; pi++) eps += int(data::PODS[pi].ids.size());
      L.items.push_back(row("Name", "Mavrik Pocket"));
      L.items.push_back(row("Songs", std::to_string(data::SONGS.size())));
      L.items.push_back(row("Ideas", std::to_string(S.ideas.size())));
      L.items.push_back(row("Podcasts", std::to_string(eps) + " episodes"));
      L.items.push_back(row("Storage", P->hasCard() ? P->cardInfo(false) : "No microSD card"));
      L.items.push_back(row("Available", P->hasCard() ? P->cardInfo(true) : "–"));
      L.items.push_back(row("Battery", "82% · about 14 h"));
      L.items.push_back(row("Chip", "ESP32-S3"));
      L.items.push_back(row("Software", "Pocket OS 1.3"));
      return L;
    }
    default: break;
  }
  return L;
}

// ---------------------------------------------------------------------------
// sheet and Control Centre
// ---------------------------------------------------------------------------
static void openSheet() {
  const Entry &e = topE();
  int mid = -1;
  if (e.k == K_LIST) {
    ListData L = listFor(e);
    if (e.sel < int(L.items.size()) && L.items[e.sel].mid >= 0) mid = L.items[e.sel].mid;
  } else if (e.k == K_COVER && S.flip) {
    mid = data::ALB[data::COVER[S.ci]].ids[S.fsel];
  } else if ((e.k == K_NOW || e.k == K_COVER) && !S.queue.empty()) {
    mid = S.queue[S.qi];
  }
  if (mid < 0) { haptic("boundary"); return; }
  haptic("long");
  const data::Media &m = M[mid];
  S.sheet.on = true; S.sheet.mid = mid; S.sheet.sel = 0;
  if (m.kind == data::SONG) S.sheet.items = {SH_NEXT, SH_OTG, SH_LOVE, SH_ALBUM, SH_ARTIST};
  else if (m.kind == data::IDEA) S.sheet.items = {SH_AI, SH_SYNC, SH_DEL};
  else S.sheet.items = {SH_NEXT, SH_PLAYED};
  if (m.kind == data::SONG && m.ai < 0) S.sheet.items = {SH_NEXT, SH_OTG, SH_LOVE};
}

static void sheetSelect() {
  ensureSizes();
  SheetItem it = S.sheet.items[S.sheet.sel];
  int mid = S.sheet.mid;
  const data::Media &m = M[mid];
  S.sheet.on = false;
  switch (it) {
    case SH_NEXT:
      if (S.queue.empty()) { S.queue = {mid}; S.qi = 0; S.pos = 0; }
      else S.queue.insert(S.queue.begin() + S.qi + 1, mid);
      toast("Playing next", ic::next);
      break;
    case SH_OTG: S.otg.push_back(mid); toast("Added to On-The-Go", ic::plus); break;
    case SH_LOVE:
      S.loved[mid] = !S.loved[mid];
      toast(S.loved[mid] ? "Loved" : "Removed from Loved", ic::heart);
      break;
    case SH_ALBUM: { Entry x = listE(S_ALBUM); x.ai = m.ai; goTo(x); break; }
    case SH_ARTIST: { Entry x = listE(S_ARTIST); x.ar = m.ar; goTo(x); break; }
    case SH_PLAYED: S.played[mid] = 1; toast("Marked as played", ic::check); break;
    case SH_AI:
      toast(S.synced[mid] ? "Opening in your AI app on the phone" : "Will open in your AI app after sync", ic::spark);
      break;
    case SH_SYNC: syncIdeas(); break;
    case SH_DEL: {
      S.ideas.erase(std::remove(S.ideas.begin(), S.ideas.end(), mid), S.ideas.end());
      if (!m.path.empty()) P->removeFile(m.path);
      saveIdeas();
      toast("Idea deleted", ic::trash);
      break;
    }
  }
}

struct Tile { const char *k; std::string label, sub; bool on; const char *ic; };
static std::vector<Tile> ccTiles() {
  std::string rem = "Off";
  if (S.sleepAt) rem = std::to_string(std::max(1, int((S.sleepAt - now() + 59999) / 60000))) + " min";
  return {
    {"phone", "Phone", S.phLink ? "Connected" : "Off", S.phLink, ic::phone},
    {"hot", "Hotspot", S.hot ? "For radio" : "Off", S.hot, ic::hot},
    {"shuf", "Shuffle", S.shuf ? "On" : "Off", S.shuf, ic::shuf},
    {"rep", "Repeat", S.rep, S.rep != "Off", ic::rep},
    {"sleep", "Sleep", rem, S.sleepAt != 0, ic::moon},
    {"hapt", "Haptics", S.hapt, S.hapt != "Off", ic::hapt},
    {"click", "Click", S.click ? "On" : "Off", S.click, ic::spk},
    {"theme", S.theme, "Appearance", S.theme == "Light", S.theme == "Light" ? ic::sun : ic::moon},
  };
}

static std::string cycle(const std::vector<const char *> &v, const std::string &cur) {
  for (size_t i = 0; i < v.size(); i++) if (cur == v[i]) return v[(i + 1) % v.size()];
  return v[0];
}

static void ccSelect() {
  if (S.ccSel == 8) { S.ccAdj = !S.ccAdj; return; }
  std::string k = ccTiles()[S.ccSel].k;
  if (k == "phone") { S.phLink = !S.phLink; S.ph.playing = false; }
  else if (k == "hot") { S.rOn = S.hot ? false : S.rOn; S.hot = !S.hot; }
  else if (k == "shuf") setShuffle(!S.shuf);
  else if (k == "rep") S.rep = cycle({"Off", "All", "One"}, S.rep);
  else if (k == "sleep") setSleep(cycle(data::opt(data::O_SLEEP).vals, S.sleepOpt));
  else if (k == "hapt") S.hapt = cycle(data::opt(data::O_HAPT).vals, S.hapt);
  else if (k == "click") S.click = !S.click;
  else if (k == "theme") S.theme = S.theme == "Dark" ? "Light" : "Dark";
  settingsChanged();
}

// ---------------------------------------------------------------------------
// extras: stopwatch and Brick
// ---------------------------------------------------------------------------
static void swToggle() {
  uint32_t t = now();
  if (S.sw.run) { S.sw.acc += t - S.sw.t0; S.sw.run = false; }
  else { S.sw.run = true; S.sw.t0 = t; }
}
static void swLap() {
  uint32_t t = now();
  if (S.sw.run) {
    S.sw.laps.insert(S.sw.laps.begin(), S.sw.acc + t - S.sw.t0);
    if (S.sw.laps.size() > 20) S.sw.laps.resize(20);
  } else { S.sw.acc = 0; S.sw.laps.clear(); }
}

static void brickInit() {
  Brick &b = S.bk;
  int k = 0;
  for (int r = 0; r < 5; r++)
    for (int c = 0; c < 8; c++) b.bricks[k++] = Brick::B{float(6 + c * 39), float(34 + r * 13), r, true};
  b.px = 133; b.bx = 156.5f; b.by = 218; b.vx = 0; b.vy = 0; b.stuck = true; b.paused = false; b.lives = 3;
  b.score = 0; b.msg = "Press centre to launch"; b.over = false; b.won = false; b.inited = true; b.lastT = 0;
}
static void brickTurn(int n) { S.bk.px = std::max(0.f, std::min(266.f, S.bk.px + n * 16)); haptic("fine"); }
static void brickLaunch() {
  Brick &b = S.bk;
  if (!b.inited) brickInit();
  if (b.over || b.won) {
    bool keep = b.won;
    int sc = b.score, lv = b.lives;
    brickInit();
    if (keep) { b.score = sc; b.lives = lv; }
  }
  if (b.stuck) {
    b.stuck = false; b.paused = false;
    b.vx = (rand() % 2 ? -1 : 1) * (70 + float(rand() % 50));
    b.vy = -150; b.msg = "";
  } else { b.paused = !b.paused; b.msg = b.paused ? "Paused" : ""; }
}
static void brickStep(uint32_t t) {
  Brick &b = S.bk;
  float dt = b.lastT ? std::min(0.034f, (t - b.lastT) / 1000.0f) : 0.016f;
  b.lastT = t;
  if (!b.stuck && !b.paused && !S.rec.on) {
    b.bx += b.vx * dt; b.by += b.vy * dt;
    if (b.bx < 0) { b.bx = 0; b.vx = fabsf(b.vx); }
    if (b.bx > 313) { b.bx = 313; b.vx = -fabsf(b.vx); }
    if (b.by < 24) { b.by = 24; b.vy = fabsf(b.vy); }
    if (b.vy > 0 && b.by + 7 >= 226 && b.by + 7 <= 236 && b.bx + 7 >= b.px && b.bx <= b.px + 54) {
      float hit = std::max(-1.f, std::min(1.f, (b.bx + 3.5f - (b.px + 27)) / 27));
      float sp = std::min(260.f, sqrtf(b.vx * b.vx + b.vy * b.vy) * 1.02f), ang = hit * 1.05f;
      b.vx = sp * sinf(ang); b.vy = -sp * cosf(ang); b.by = 219;
      haptic("detent");
    }
    for (Brick::B &q : b.bricks) {
      if (!q.alive) continue;
      if (b.bx + 7 > q.x && b.bx < q.x + 36 && b.by + 7 > q.y && b.by < q.y + 10) {
        q.alive = false; b.score += (5 - q.r) * 10;
        float ox = std::min(b.bx + 7 - q.x, q.x + 36 - b.bx), oy = std::min(b.by + 7 - q.y, q.y + 10 - b.by);
        if (ox < oy) b.vx = -b.vx; else b.vy = -b.vy;
        haptic("press");
        break;
      }
    }
    if (b.by > 244) {
      b.lives -= 1; b.stuck = true;
      b.msg = b.lives <= 0 ? "Game over · press centre" : "Press centre to launch";
      if (b.lives <= 0) b.over = true;
      haptic("boundary");
    }
    bool all = true;
    for (const Brick::B &q : b.bricks) if (q.alive) all = false;
    if (!b.won && all) { b.won = true; b.stuck = true; b.msg = "Cleared! Press centre"; }
  }
  if (b.stuck) { b.bx = b.px + 23.5f; b.by = 218; }
}

// ---------------------------------------------------------------------------
// reading
// ---------------------------------------------------------------------------
static void enterSpeed() {
  const data::Doc &D = data::DOCS[S.rd.doc];
  int line = S.rd.line;
  while (line < int(D.lines.size()) - 1 && D.lines[line].empty()) line++;
  S.rd.speed = true; S.rd.w = D.lw[line]; S.rd.run = true; S.rd.done = false;
  rsvpAt = 0;
}
static void exitSpeed() {
  const data::Doc &D = data::DOCS[S.rd.doc];
  int line = data::lineOfWord(D, S.rd.w);
  S.rpos[S.rd.doc] = line;
  S.rd.speed = false; S.rd.run = false; S.rd.line = line;
}
static uint32_t wordDelay() {
  const data::Doc &D = data::DOCS[S.rd.doc];
  const std::string &w = S.rd.w < int(D.words.size()) ? D.words[S.rd.w] : std::string();
  float ms = 60000.f / std::max(100, atoi(S.wpm.c_str()) ? atoi(S.wpm.c_str()) : 300);
  std::string t = w;
  while (!t.empty() && (t.back() == '"' || (unsigned char)t.back() >= 0x80)) {
    // strip trailing quote marks (including UTF-8 curly quotes) before checking punctuation
    if ((unsigned char)t.back() >= 0x80) { while (!t.empty() && ((unsigned char)t.back() & 0xC0) == 0x80) t.pop_back(); if (!t.empty()) t.pop_back(); }
    else t.pop_back();
  }
  char last = t.empty() ? 0 : t.back();
  if (last == '.' || last == '!' || last == '?') ms *= 2.2f;
  else if (last == ',' || last == ';' || last == ':') ms *= 1.5f;
  if (w.size() > 8) ms *= 1.25f;
  return uint32_t(ms);
}

// ---------------------------------------------------------------------------
// turning
// ---------------------------------------------------------------------------
static void setTop(int sel, int top) { topRef().sel = sel; topRef().top = top; }

static void listTurn(int n) {
  const Entry &e = topE();
  ListData L = listFor(e);
  int len = int(L.items.size());
  if (!len) { haptic("boundary"); return; }
  int accel = (fast > 4 && len > 24) ? (len > 50 ? 3 : 2) : 1;
  int sel = clampi(e.sel + n * accel, 0, len - 1);
  if (sel == e.sel) { haptic("boundary"); return; }
  int vis = e.k == K_HOME ? 99 : VIS;
  int top = e.top;
  if (sel < top) top = sel;
  if (sel > top + vis - 1) top = sel - vis + 1;
  setTop(sel, top);
  haptic("detent");
  if (fast > 4 && len > 24) {
    std::string k = data::sortKey(L.items[sel].label);
    char c = k.empty() ? 0 : k[0];
    if (c >= 'a' && c <= 'z') c = char(c - 32);
    S.letter = c; S.letterT = now();
  }
}

static void volTurn(int n) {
  int lim = volLimit();
  int v = clampi(S.vol + n * 3, 0, lim);
  if (v == S.vol) { S.volT = now(); haptic("stop"); return; }
  S.vol = v; S.volT = now();
  applyVolume();
  settingsChanged();
  haptic((v == lim || v == 0) ? "stop" : "detent");
}

static void phoneVol(int n) {
  if (!S.phLink) { haptic("boundary"); return; }
  int v = clampi(S.ph.vol + n * 4, 0, 100);
  if (v == S.ph.vol) { S.ph.volT = now(); haptic("stop"); return; }
  S.ph.vol = v; S.ph.volT = now();
  haptic((v == 100 || v == 0) ? "stop" : "detent");
}

static void nowTurn(int n) {
  const data::Media *m = curM();
  if (!m) { haptic("boundary"); return; }
  if (S.npMode == NP_SCRUB) {
    int dur = m->d ? m->d : 1;
    float pos = std::max(0.f, std::min(float(dur - 1), S.pos + n * (fast > 4 ? 6 : 2)));
    if (pos == S.pos) { haptic("boundary"); return; }
    seekTo(pos);
    haptic("fine");
    return;
  }
  if (S.npMode == NP_RATE) {
    ensureSizes();
    int id = S.queue[S.qi];
    int r0 = S.rate[id], r = clampi(r0 + (n > 0 ? 1 : -1), 0, 5);
    if (r == r0) { haptic("boundary"); return; }
    S.rate[id] = uint8_t(r);
    haptic("detent");
    return;
  }
  volTurn(n);
}

static void coverTurn(int n) {
  if (S.flip) {
    int len = int(data::ALB[data::COVER[S.ci]].ids.size());
    int v = clampi(S.fsel + n, 0, len - 1);
    if (v == S.fsel) { haptic("boundary"); return; }
    S.fsel = v; haptic("detent");
    return;
  }
  int step = (n > 0 ? 1 : -1) * std::min(abs(n), 2);
  int v = clampi(S.ci + step, 0, int(data::COVER.size()) - 1);
  if (v == S.ci) { haptic("boundary"); return; }
  S.ci = v; haptic("detent");
}

static void readTurn(int n) {
  const data::Doc &D = data::DOCS[S.rd.doc];
  if (S.rd.speed) {
    int w = clampi(atoi(S.wpm.c_str()) + (n > 0 ? 25 : -25), 100, 800);
    if (std::to_string(w) == S.wpm) { haptic("stop"); return; }
    S.wpm = std::to_string(w); settingsChanged();
    haptic("detent");
    return;
  }
  int line = clampi(S.rd.line + n, 0, int(D.lines.size()) - 1);
  if (line == S.rd.line) { haptic("boundary"); return; }
  S.rd.line = line; S.rpos[S.rd.doc] = line;
  haptic(D.lines[line].empty() ? "fine" : "detent");
  if (line == int(D.lines.size()) - 1 && !S.badges[4]) { S.badges[4] = true; toast("Badge unlocked · Bookworm", ic::medal); }
}

void turn(int n) {
  touch();
  uint32_t t = now();
  uint32_t dt = t - lastTurn;
  lastTurn = t;
  fast = (dt < 60 || abs(n) > 1) ? std::min(fast + 1, 30) : 0;
  if (S.boot) return;
  if (S.sleep) {
    if (S.pocketCtl && !S.hold && !S.rec.on) {
      if (S.src == SRC_PHONE && S.phLink) phoneVol(n); else volTurn(n);
      return;
    }
    wake();
    return;
  }
  if (S.rec.on) return;
  if (S.celeb.on) { S.celeb.on = false; return; }
  if (S.hold) { locked(); return; }
  if (S.cc) {
    if (S.ccAdj) volTurn(n);
    else { int v = clampi(S.ccSel + n, 0, 8); if (v == S.ccSel) haptic("boundary"); else { S.ccSel = v; haptic("detent"); } }
    return;
  }
  if (S.sheet.on) {
    int v = clampi(S.sheet.sel + n, 0, int(S.sheet.items.size()) - 1);
    if (v == S.sheet.sel) haptic("boundary"); else { S.sheet.sel = v; haptic("detent"); }
    return;
  }
  switch (topE().k) {
    case K_HOME: case K_LIST: listTurn(n); return;
    case K_NOW: nowTurn(n); return;
    case K_COVER: coverTurn(n); return;
    case K_BRICK: brickTurn(n); return;
    case K_READ: readTurn(n); return;
    case K_PHONE: phoneVol(n); return;
    case K_RADIO: volTurn(n); return;
    case K_TODAY: {
      int v = clampi(S.tsel + n, 0, 4);
      if (v == S.tsel) haptic("boundary"); else { S.tsel = v; haptic("detent"); }
      return;
    }
    case K_WEEK: weekNav(n > 0 ? 1 : -1, false); return;
    default: haptic("boundary"); return;
  }
}

bool listLike() {
  if (S.cc || S.sheet.on) return true;
  switch (topE().k) {
    case K_HOME: case K_LIST: case K_COVER: case K_TODAY: case K_READ: case K_BRICK: return true;
    default: return false;
  }
}

// ---------------------------------------------------------------------------
// presses
// ---------------------------------------------------------------------------
static void runAct(const Act &a, const ListData &L) {
  switch (a.kind) {
    case A_GO: goTo(a.go); return;
    case A_PLAY: playList(L.playIds, a.i); return;
    case A_NOW: goTo(entry(K_NOW)); return;
    case A_COVER: goTo(entry(K_COVER)); return;
    case A_REC: recStart(false); return;
    case A_SYNC: syncIdeas(); return;
    case A_TODO: todoToggle(a.i); return;
    case A_TODOREC: recStart(true); return;
    case A_TODOSYNC: syncTodos(); return;
    case A_LOCKED: haptic("boundary"); toast("Locked · " + a.text, ic::lock); return;
    case A_BADGE: {
      const data::Badge &b = data::BADGES[a.i];
      toast(S.badges[a.i] ? (b.reward ? std::string(b.reward) : std::string("Unlocked · ") + b.d)
                          : std::string("To unlock: ") + b.d, ic::medal);
      return;
    }
    case A_INFO: toast(a.text, ic::phone); return;
    case A_RADIO: stopOthers(SRC_RADIO); S.ri = a.i; S.rOn = S.hot; goTo(entry(K_RADIO)); return;
    case A_SHUFFLE:
      stopOthers(SRC_LOCAL);
      S.queue = shuffled(data::SONGS); S.qi = 0; S.pos = 0; S.playing = true; S.shuf = true;
      settingsChanged();
      goTo(entry(K_NOW));
      return;
    case A_TOGGLE:
      switch (Toggle(a.i)) {
        case T_SHUF: setShuffle(!S.shuf); break;
        case T_PHLINK: S.phLink = !S.phLink; break;
        case T_AUTOPHONE: S.autoPhone = !S.autoPhone; break;
        case T_POCKETCTL: S.pocketCtl = !S.pocketCtl; break;
        case T_SC: S.sc = !S.sc; break;
        case T_LOSSLESS: S.lossless = !S.lossless; break;
      }
      settingsChanged();
      return;
    case A_PICK: {
      const std::string &v = a.text;
      switch (a.key) {
        case data::O_SLEEP: setSleep(v); break;
        case data::O_ACT: S.act = v; break;
        case data::O_CLICK: S.clickPack = v; S.click = true; break;
        case data::O_HAPT: S.hapt = v; break;
        case data::O_THEME: S.theme = v; break;
        case data::O_TMO: S.tmo = v; break;
        case data::O_WPM: S.wpm = v; break;
        case data::O_EQ: S.eq = v; P->setEq(v.c_str()); break;
        case data::O_VLIM: S.vlim = v; if (S.vol > volLimit()) { S.vol = volLimit(); applyVolume(); } break;
        case data::O_REP: S.rep = v; break;
        default: break;
      }
      settingsChanged();
      goBack();
      return;
    }
    default: return;
  }
}

static void doMenu() {
  if (S.cc) { if (S.ccAdj) S.ccAdj = false; else S.cc = false; return; }
  if (S.sheet.on) { S.sheet.on = false; return; }
  const Entry &e = topE();
  if (e.k == K_NOW && S.npMode != NP_NORMAL) { S.npMode = NP_NORMAL; return; }
  if (e.k == K_COVER && S.flip) { S.flip = false; return; }
  if (e.k == K_READ && S.rd.speed) { exitSpeed(); return; }
  if (e.k == K_BRICK && !S.bk.stuck) { S.bk.paused = true; S.bk.msg = "Paused"; }
  goBack();
}

static void doSelect() {
  if (S.cc) { ccSelect(); return; }
  if (S.sheet.on) { sheetSelect(); return; }
  const Entry &e = topE();
  switch (e.k) {
    case K_HOME: case K_LIST: {
      ListData L = listFor(e);
      if (e.sel < int(L.items.size()) && L.items[e.sel].act.kind != A_NONE) runAct(L.items[e.sel].act, L);
      else haptic("boundary");
      return;
    }
    case K_NOW: {
      const data::Media *m = curM();
      bool song = m && m->kind == data::SONG;
      int count = song ? 4 : 2;
      S.npMode = NpMode((S.npMode + 1) % count);
      return;
    }
    case K_COVER:
      if (!S.flip) { S.flip = true; S.fsel = 0; }
      else playList(data::ALB[data::COVER[S.ci]].ids, S.fsel);
      return;
    case K_READ: if (S.rd.speed) exitSpeed(); else enterSpeed(); return;
    case K_PHONE: phonePlay(); return;
    case K_RADIO:
      S.rFav[S.ri] = !S.rFav[S.ri];
      toast(S.rFav[S.ri] ? "Saved to favourites" : "Removed from favourites", ic::heart);
      return;
    case K_SW: swToggle(); return;
    case K_BRICK: brickLaunch(); return;
    case K_TODAY:
      if (S.tsel == 0) { playList({data::RESURF}, 0); return; }
      if (S.tsel == 1) { goTo(listE(S_TODO)); return; }
      if (S.tsel == 2) { todaysMix(); return; }
      if (S.tsel == 3) { goTo(entry(K_WEEK)); return; }
      goTo(listE(S_BADGES));
      return;
    case K_WEEK: {
      uint32_t t = now();
      if (S.wk.paused) { S.wk.paused = false; S.wk.t0 = t - S.wk.pt; }
      else { S.wk.paused = true; S.wk.pt = t - S.wk.t0; }
      return;
    }
    default: return;
  }
}

void pressZone(Zone z) {
  touch();
  if (S.boot) return;
  if (S.sleep) {
    if (S.pocketCtl && !S.hold && !S.rec.on && (z == Z_PLAY || z == Z_NEXT || z == Z_PREV)) {
      haptic("press");
      if (z == Z_PLAY) playPause(); else pocketSkip(z == Z_NEXT ? 1 : -1);
      return;
    }
    wake();
    return;
  }
  if (S.rec.on) { if (z == Z_MENU) recStop(false); else haptic("locked"); return; }
  if (S.celeb.on) { S.celeb.on = false; return; }
  if (S.hold) { locked(); return; }
  haptic("press");
  if (z == Z_MENU) { doMenu(); return; }
  if (z == Z_CENTER) { doSelect(); return; }
  if (z == Z_PLAY) { playPause(); return; }
  K k = topE().k;
  int dir = z == Z_NEXT ? 1 : -1;
  if (S.cc || S.sheet.on) { skip(dir); return; }
  if (k == K_SW && z == Z_NEXT) { swLap(); return; }
  if (k == K_PHONE) { phoneSkip(dir); return; }
  if (k == K_RADIO) { radioSkip(dir); return; }
  if (k == K_WEEK) { weekNav(dir, false); return; }
  skip(dir);
}

void longPress(Zone z) {
  touch();
  if (S.boot) return;
  if (S.sleep) { wake(); return; }
  if (S.rec.on) return;
  if (S.hold) { locked(); return; }
  if (z == Z_MENU) {
    haptic("long");
    S.cc = !S.cc; S.ccSel = 0; S.ccAdj = false; S.sheet.on = false;
    return;
  }
  if (z == Z_CENTER) { if (S.cc || S.sheet.on) return; openSheet(); return; }
  if (z == Z_PLAY) { haptic("long"); S.sleep = true; S.cc = false; S.sheet.on = false; return; }
  const data::Media *m = curM();
  if (!m) return;
  haptic("long");
  int dur = m->d ? m->d : 1;
  seekTo(std::max(0.f, std::min(float(dur - 1), S.pos + (z == Z_NEXT ? 15 : -15))));
  toast(z == Z_NEXT ? "Forward 15 s" : "Back 15 s", z == Z_NEXT ? ic::fwd : ic::back);
}

void actionPress() {
  if (S.boot) return;
  touch();
  if (S.rec.on) { recStop(true); return; }
  if (S.act == "Record Idea") {
    const Entry &te = topE();
    recStart(te.k == K_LIST && te.src == S_TODO);
    return;
  }
  if (S.sleep) { wake(); return; }
  if (S.hold) { locked(); return; }
  haptic("press");
  if (S.act == "Phone Mode") { if (topE().k != K_PHONE) goTo(entry(K_PHONE)); return; }
  playPause();
}

void toggleHold() {
  touch();
  S.hold = !S.hold;
  haptic("hold");
  toast(S.hold ? "Hold is on" : "Hold is off", ic::lock);
}

// ---------------------------------------------------------------------------
// the 250 ms tick, as in the prototype
// ---------------------------------------------------------------------------
static void onTick() {
  uint32_t t = now();
  if (S.playing && !S.queue.empty() && !S.boot) {
    int id = S.queue[S.qi];
    data::Media &m = M[id];
    bool ended = false;
    if (!m.path.empty() && loadedId == id && !S.rec.on) {
      if (audioFailed) ended = t - loadT > 1500;
      else if (!P->audioRunning() && t - loadT > 1500) ended = true;
      else {
        S.pos = float(P->audioPos());
        uint32_t dd = P->audioDur();
        if (dd && m.d == 0) m.d = int(dd);
      }
    } else if (m.path.empty()) {
      S.pos += 0.25f;
    }
    if (ended || (m.path.empty() && m.d > 0 && S.pos >= m.d)) {
      S.pos = 0;
      if (S.rep != "One") {
        int qi = S.qi + 1;
        if (qi >= int(S.queue.size())) { qi = 0; if (S.rep != "All") S.playing = false; }
        S.qi = qi;
      }
      if (loadedId >= 0) { P->audioStop(); loadedId = -1; }
    }
  }
  if (S.ph.playing && S.phLink) {
    const data::PhoneTrack &tr = data::PHONE_TR[S.ph.i];
    S.ph.pos += 0.25f;
    if (S.ph.pos >= tr.d) { S.ph.pos = 0; S.ph.i = (S.ph.i + 1) % data::NPH; }
  }
  if (S.sleepAt && t >= S.sleepAt) {
    S.playing = false; S.rOn = false; S.sleepAt = 0; S.sleepOpt = "Off";
    toast("Sleep timer ended", ic::moon);
  }
  uint32_t T = S.tmo == "30 s" ? 30000 : (S.tmo == "1 min" ? 60000 : (S.tmo == "5 min" ? 300000 : 0));
  K k = topE().k;
  bool busy = S.rec.on || (k == K_READ && S.rd.speed && S.rd.run) ||
              (k == K_BRICK && S.bk.inited && !S.bk.stuck && !S.bk.paused) || (k == K_SW && S.sw.run);
  if (T && !S.sleep && !S.boot && !busy && t - lastIn > T) { S.sleep = true; S.cc = false; S.sheet.on = false; }
  if (!S.boot) {
    bool play = anyPlaying();
    bool reading = k == K_READ && !S.sleep && ((S.rd.speed && S.rd.run) || t - lastIn < 20000);
    if (play) S.todayListen += 0.25f;
    if (reading) S.todayRead += 0.25f;
  }
  if (S.phLink && !S.boot) {
    bool ch = false;
    for (Todo &td : S.todos) if (!td.synced && t - td.ts >= 1200) { td.synced = true; ch = true; }
    if (ch) saveTodos();
  }
  if (S.celeb.on && t - S.celebT > 2800) S.celeb.on = false;
  if (k == K_WEEK && !S.wk.paused && t - S.wk.t0 >= 4000) weekNav(1, true);
  if (ringCheckAt && t >= ringCheckAt) ringCheckAt = 0;
  checkRings();
  if (settingsDirtyAt && t - settingsDirtyAt > 1500) { settingsDirtyAt = 0; saveSettings(); }
}

void init(Platform *p) {
  P = p;
  S = State();
  Entry home; home.k = K_HOME; home.uid = 1;
  S.stack.push_back(home);
  ensureSizes();
  const int rated[12] = {0, 2, 6, 9, 13, 18, 24, 29, 36, 41, 48, 55};
  for (int i = 0; i < 12; i++) if (rated[i] < int(S.rate.size())) S.rate[rated[i]] = uint8_t(3 + (i % 3));
  for (int id : {0, 6, 33}) if (id < int(S.loved.size())) S.loved[id] = 1;
  loadIdeas();
  ensureSizes();
  for (int id : data::SEED_IDEAS) if (M[id].num != 3) S.synced[id] = 1;
  S.queue = data::ALB[0].ids;
  S.qi = 0;
  loadSettings();
  loadTodos();
  applyVolume();
  P->setEq(S.eq.c_str());
  uint32_t t = now();
  lastIn = t; lastTick = t; bootT0 = t;
}

void tick() {
  uint32_t t = now();
  if (S.boot && t - bootT0 > 1900) S.boot = false;
  syncAudio();
  int guard = 0;
  while (t - lastTick >= 250 && guard++ < 8) { lastTick += 250; onTick(); }
  if (t - lastTick >= 250) lastTick = t;
  // Speed reading
  bool rsvpOn = topE().k == K_READ && S.rd.speed && S.rd.run && !S.sleep && !S.rec.on;
  if (rsvpOn) {
    if (!rsvpAt) rsvpAt = t + wordDelay();
    else if (t >= rsvpAt) {
      const data::Doc &D = data::DOCS[S.rd.doc];
      int nw = S.rd.w + 1;
      if (nw >= int(D.words.size())) { S.rd.run = false; S.rd.done = true; haptic("stop"); rsvpAt = 0; }
      else { touch(); S.rd.w = nw; rsvpAt = t + wordDelay(); }
    }
  } else rsvpAt = 0;
  if (topE().k == K_BRICK && !S.sleep && S.bk.inited) brickStep(t);
  else S.bk.lastT = 0;
  if (S.toast.on && t - S.toastT > 1800) S.toast.on = false;
  syncAudio();
}

}  // namespace os
