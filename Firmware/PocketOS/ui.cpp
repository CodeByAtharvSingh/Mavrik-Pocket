#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "art.h"
#include "config.h"
#include "data.h"
#include "gfx.h"
#include "os.h"

using namespace gfx;
using data::M;

namespace ui {

// ---------------------------------------------------------------------------
// theme, as in the prototype (TD / TL)
// ---------------------------------------------------------------------------
struct Theme {
  bool light;
  RGB bg, fg, fg2;
  int fg2A;
  RGB panel; int panelA, panelTop, panelRing, panelSh;
  RGB pill; int pillA, pillTop, pillRing, pillSh;
  int amb;
  RGB sheet; int sheetA;
  RGB sbc; int sbcA;
};
static const Theme TD = {false, hex(0x0b0b0e), WHITE, WHITE, 140, hex(0x18181e), 92, 71, 56, 71,
                         WHITE, 51, 102, 56, 64, 128, hex(0x222228), 148, WHITE, 89};
static const Theme TL = {true, hex(0xeef0f4), hex(0x111114), BLACK, 128, WHITE, 128, 230, 179, 46,
                         WHITE, 209, 255, 15, 36, 82, hex(0xfafafc), 179, BLACK, 64};
static const Theme &T() { return os::st().theme == "Light" ? TL : TD; }

static const float PI_F = 3.14159265f;
static uint32_t NOW = 0;
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline int A(float f) { return int(clampf(f, 0, 1) * 255 + 0.5f); }
static float ease(float x1, float y1, float x2, float y2, float t) { return cubicBezier(x1, y1, x2, y2, clampf(t, 0, 1)); }

// ---------------------------------------------------------------------------
// caches: album art thumbnails, blurred backdrops, home previews
// ---------------------------------------------------------------------------
struct CacheEnt { int key; Img img; uint32_t used; };
static std::vector<CacheEnt> thumbs, backs;

static Img *findCache(std::vector<CacheEnt> &c, int key, size_t maxN) {
  for (CacheEnt &e : c) if (e.key == key) { e.used = NOW; return &e.img; }
  if (c.size() >= maxN) {
    size_t old = 0;
    for (size_t i = 1; i < c.size(); i++) if (c[i].used < c[old].used) old = i;
    imgFree(c[old].img);
    c.erase(c.begin() + old);
  }
  c.push_back(CacheEnt{key, Img(), NOW});
  return nullptr;
}

static const Img &thumb(int id, int size) {
  int key = id * 1000 + size;
  if (Img *im = findCache(thumbs, key, 48)) return *im;
  Img &im = thumbs.back().img;
  renderPaint(art::paint(id), im, size, size, float(size), float(size));
  return im;
}

static void drawArt(int id, float x, float y, float size, float r, int a = 255, float bright = 1) {
  int s = int(size + 0.5f);
  if (s <= 0) return;
  const Img &im = thumb(id, s);
  blit(im, 0, 0, int(x + 0.5f), int(y + 0.5f), s, s, a, r);
  if (bright < 0.999f) rrect(x, y, s, s, r, BLACK, A(1 - bright));
}

// Full-screen background paints, cached so animated screens stay fast.
static std::vector<CacheEnt> fulls;
static void drawFullPaint(int id) {
  if (Img *im = findCache(fulls, id, 3)) { blit(*im, 0, 0, 0, 0, W, H); return; }
  Img &im = fulls.back().img;
  renderPaint(art::paint(id), im, W, H, float(W), float(H));
  blit(im, 0, 0, 0, 0, W, H);
}

// Art drawn at any size from one 110 px rendering (smooth when it animates).
static void drawArtScaled(int id, float x, float y, float size, float r, int a = 255) {
  blitScaled(thumb(id, 110), x, y, size, size, a, r);
}

enum BackVariant { BV_LIST, BV_NOW, BV_NOW_DIM, BV_CLOCK };

// A blurred, colour-boosted copy of an art paint that fills the screen, like the
// prototype's oversized "filter: blur()" backgrounds.
static const Img &backdrop(int id, BackVariant v) {
  const Theme &t = T();
  int key = id * 16 + v * 2 + (t.light ? 1 : 0);
  if (Img *im = findCache(backs, key, 4)) return *im;
  Img &out = backs.back().img;
  float m = v == BV_LIST ? 50 : 60;
  Img small;
  renderPaint(art::paint(id), small, 64, 48, W + 2 * m, H + 2 * m, m, m, m + W, m + H);
  imgBlur(small, 3);
  if (!imgAlloc(out, W, H)) { imgFree(small); return out; }
  // Upscale into the full-size image.
  float sat = v == BV_LIST ? 1.4f : (v == BV_CLOCK ? 1.3f : 1.5f);
  float br = v == BV_NOW ? 0.72f : (v == BV_NOW_DIM ? 0.68f : 1.0f);
  imgAdjust(small, sat, br);
  RGB base = v == BV_LIST ? t.bg : (v == BV_CLOCK ? hex(0x060608) : BLACK);
  float op = v == BV_LIST ? t.amb / 255.f : (v == BV_CLOCK ? 0.35f : 1.0f);
  for (int j = 0; j < H; j++) {
    for (int i = 0; i < W; i++) {
      float u = (i + 0.5f) * small.w / W - 0.5f, w = (j + 0.5f) * small.h / H - 0.5f;
      int u0 = int(floorf(u)), w0 = int(floorf(w));
      float fu = u - u0, fw = w - w0;
      auto px = [&](int a, int b) {
        a = a < 0 ? 0 : (a >= small.w ? small.w - 1 : a);
        b = b < 0 ? 0 : (b >= small.h ? small.h - 1 : b);
        uint16_t p = small.px[b * small.w + a];
        return RGB{uint8_t(((p >> 8) & 0xF8) | ((p >> 13) & 7)), uint8_t(((p >> 3) & 0xFC) | ((p >> 9) & 3)),
                   uint8_t(((p << 3) & 0xF8) | ((p >> 2) & 7))};
      };
      RGB c00 = px(u0, w0), c10 = px(u0 + 1, w0), c01 = px(u0, w0 + 1), c11 = px(u0 + 1, w0 + 1);
      auto L = [&](float p, float q, float r, float s) { float a = p + (q - p) * fu, b = r + (s - r) * fu; return a + (b - a) * fw; };
      float r = L(c00.r, c10.r, c01.r, c11.r), g = L(c00.g, c10.g, c01.g, c11.g), b = L(c00.b, c10.b, c01.b, c11.b);
      r = base.r + (r - base.r) * op; g = base.g + (g - base.g) * op; b = base.b + (b - base.b) * op;
      if (v == BV_NOW || v == BV_NOW_DIM) {
        float k = 0.12f + (0.42f - 0.12f) * j / float(H);  // dark gradient overlay
        r *= 1 - k; g *= 1 - k; b *= 1 - k;
      }
      RGB c{uint8_t(clampf(r, 0, 255)), uint8_t(clampf(g, 0, 255)), uint8_t(clampf(b, 0, 255))};
      out.px[j * W + i] = uint16_t(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3));
    }
  }
  imgFree(small);
  return out;
}
static void drawBackdrop(int id, BackVariant v) { blit(backdrop(id, v), 0, 0, 0, 0, W, H); }

// Frosted glass: blur what is underneath, then tint it.
static void frost(float x, float y, float w, float h, float r, int radius, RGB tint, int tintA, float sat = 1) {
  static Img tmp;
  int ix = int(x), iy = int(y), iw = int(w + 0.5f), ih = int(h + 0.5f);
  imgFromScreen(tmp, ix, iy, iw, ih);
  if (radius > 0) imgBlur(tmp, radius);
  if (sat != 1) imgAdjust(tmp, sat, 1);
  blit(tmp, 0, 0, ix, iy, iw, ih, 255, r);
  rrect(x, y, w, h, r, tint, tintA);
}

// ---------------------------------------------------------------------------
// small drawing helpers
// ---------------------------------------------------------------------------
static void txtSh(const std::string &s, float x, float cy, Font f, RGB c, int a, Align al = LEFT, float maxW = 0,
                  float track = 0, bool up = false) {
  text(s.c_str(), x, cy + 1, f, BLACK, a * 90 / 255, al, maxW, track, up);
  text(s.c_str(), x, cy, f, c, a, al, maxW, track, up);
}
static void txt(const std::string &s, float x, float cy, Font f, RGB c, int a = 255, Align al = LEFT, float maxW = 0,
                float track = 0, bool up = false) {
  text(s.c_str(), x, cy, f, c, a, al, maxW, track, up);
}
// Uppercase kicker: 9.5px bold with letter spacing.
static void kicker(const std::string &s, float x, float cy, RGB c, int a, Align al = LEFT, float maxW = 0) {
  txt(s, x, cy, K9, c, a, al, maxW, 0.65f, true);
}

static void pillShape(float x, float y, float w, float h, float r) {
  const Theme &t = T();
  shadow(x, y, w, h, r, 2, 10, t.pillSh);
  rrect(x, y, w, h, r, t.pill, t.pillA);
  glassEdge(x, y, w, h, r, t.pillTop, t.pillRing);
  if (!t.light) {
    // faint bottom inner line
    blend(int(x + r), int(y + h - 1), int(w - 2 * r), 1, WHITE, 20);
  }
}

static void glassPanel(float x, float y, float w, float h, float r, int fillA, int topA, int ringA, int shA,
                       float shDy = 6, float shBlur = 18) {
  if (shA) shadow(x, y, w, h, r, shDy, shBlur, shA);
  rrect(x, y, w, h, r, WHITE, fillA);
  glassEdge(x, y, w, h, r, topA, ringA);
}

static void bar(float x, float y, float w, float h, float frac, RGB track, int trackA, RGB fillC, int fillA = 255) {
  rrect(x, y, w, h, h / 2, track, trackA);
  float fw = w * clampf(frac, 0, 1);
  if (fw > 0.5f) {
    clip(int(x), int(y) - 1, int(fw + 0.999f), int(h) + 2);
    rrect(x, y, w, h, h / 2, fillC, fillA);
    noClip();
  }
}

static std::string hm(int h, int m) { char b[12]; snprintf(b, sizeof b, "%d:%02d", (h % 12) ? h % 12 : 12, m); return b; }
static std::string hmA(int h, int m) {
  char b[16]; snprintf(b, sizeof b, "%d:%02d %s", (h % 12) ? h % 12 : 12, m, h < 12 ? "AM" : "PM"); return b;
}
static std::string localHm() {
  int h, m, s, wd, md, mo, yr;
  os::pf().localTime(h, m, s, wd, md, mo, yr);
  return hm(h, m);
}

// ---------------------------------------------------------------------------
// per-screen animation state
// ---------------------------------------------------------------------------
struct ListAnim { int uid = -1; Tween pill, scroll; };
static ListAnim LA;
static Tween homePill, todayPill, sheetPill, coverPos, flipPill, lyrY, readY, artScale;
static int coverUid = -1, readUid = -1, nowUid = -1, homeUid = -1, todayUid = -1;
static int lastLyric = -1;

static bool fresh() { return NOW - os::st().navT < 350; }

// ---------------------------------------------------------------------------
// HOME
// ---------------------------------------------------------------------------
struct HomeLayer { std::string key; Img sharp, soft; uint32_t used = 0; };
static std::vector<HomeLayer> HL;
static std::string homeCur, homePrev;
static uint32_t homeSwitchT = 0;

static void buildMosaic(Img &out) {
  if (!imgAlloc(out, 344, 258)) return;
  const float ang = -12 * PI_F / 180, ca = cosf(-ang), sa = sinf(-ang);
  const float tile = (470 - 4 * 6) / 5.0f, step = tile + 6;
  RGB bg = hex(0x0b0b0e);
  // grid centre in this image's coordinates (image origin = screen -12,-9)
  float gx = 165 + 12, gy = 125 + 9;
  for (int j = 0; j < out.h; j++)
    for (int i = 0; i < out.w; i++) {
      float dx = i + 0.5f - gx, dy = j + 0.5f - gy;
      float qx = dx * ca - dy * sa + 235, qy = dx * sa + dy * ca + 235;
      RGB c = bg;
      if (qx >= 0 && qy >= 0 && qx < 470 && qy < 470) {
        int col = int(qx / step), rowi = int(qy / step);
        float lx = qx - col * step, ly = qy - rowi * step;
        if (lx < tile && ly < tile && col < 5 && rowi < 5) {
          int q = rowi * 5 + col;
          const Img &t = thumb(art::ALB0 + (q * 5) % data::NALB, 96);
          int u = std::min(95, int(lx / tile * 96)), v = std::min(95, int(ly / tile * 96));
          uint16_t p = t.px[v * 96 + u];
          c = RGB{uint8_t((p >> 8) & 0xF8), uint8_t((p >> 3) & 0xFC), uint8_t((p << 3) & 0xF8)};
          // rounded corners (7 px)
          float rx = fminf(lx, tile - lx), ry = fminf(ly, tile - ly);
          if (rx < 7 && ry < 7) {
            float d = sqrtf((7 - rx) * (7 - rx) + (7 - ry) * (7 - ry));
            if (d > 7) c = bg;
          }
        }
      }
      out.px[j * out.w + i] = uint16_t(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3));
    }
}

static int previewArt(const std::string &pv) {
  const os::State &S = os::st();
  if (pv == "today") return art::TODAY_PV;
  if (pv == "now") { const data::Media *m = os::curM(); return m ? m->art : art::ALB0; }
  if (pv == "phone") return art::PH0 + S.ph.i;
  if (pv == "todo") return art::TODO;
  if (pv == "ideas") return art::IDEA;
  if (pv == "reading") return art::READING;
  if (pv == "extras") return art::EXTRAS;
  return art::SETTINGS;
}

static HomeLayer &homeLayer(const std::string &pv) {
  int artId = pv == "music" ? -1 : previewArt(pv);
  std::string key = pv + ":" + std::to_string(artId);
  for (HomeLayer &l : HL) if (l.key == key) { l.used = NOW; return l; }
  if (HL.size() >= 11) {
    size_t old = 0;
    for (size_t i = 1; i < HL.size(); i++) if (HL[i].used < HL[old].used) old = i;
    imgFree(HL[old].sharp); imgFree(HL[old].soft);
    HL.erase(HL.begin() + old);
  }
  HL.push_back(HomeLayer());
  HomeLayer &l = HL.back();
  l.key = key; l.used = NOW;
  if (artId < 0) buildMosaic(l.sharp);
  else renderPaint(art::paint(artId), l.sharp, 344, 258, 352, 272, 4, 7, 348, 265);
  imgAlloc(l.soft, l.sharp.w, l.sharp.h);
  memcpy(l.soft.px, l.sharp.px, size_t(l.sharp.w) * l.sharp.h * 2);
  imgBlur(l.soft, 12);
  imgAdjust(l.soft, 1.8f, 1);
  return l;
}

static void panOffset(const std::string &pv, int &ox, int &oy) {
  float ph = sinf(NOW / 8000.0f * PI_F);
  if (pv == "music") { ox = 12 + int(ph * 11); oy = 9 + int(-ph * 6); }
  else { ox = 12 + int(ph * 10); oy = 9; }
}

static void drawPreviewText(const std::string &pv, int a) {
  const os::State &S = os::st();
  std::string kk, t, sub, big;
  const data::Media *cur = os::curM();
  if (pv == "today") {
    int nc = int(S.closed[0]) + int(S.closed[1]) + int(S.closed[2]);
    kk = "Today"; t = std::to_string(S.streak) + "-day streak"; sub = std::to_string(nc) + " of 3 rings closed";
  } else if (pv == "music") {
    kk = "Music"; t = std::to_string(data::NALB) + " albums";
    sub = std::to_string(data::SONGS.size()) + " songs · lossless";
  } else if (pv == "now" && cur) {
    kk = S.playing ? "Now Playing" : "Paused";
    t = cur->kind == data::IDEA ? os::ideaTitle(*cur) : cur->t; sub = cur->ar;
  } else if (pv == "phone") {
    const data::PhoneTrack &tr = data::PHONE_TR[S.ph.i];
    kk = S.phLink ? "Phone · Connected" : "Phone · Off";
    t = S.phLink ? tr.t : "Not connected"; sub = S.phLink ? tr.ar : "Turn on in Control Centre";
  } else if (pv == "todo") {
    int lf = 0, pd = 0;
    for (const os::Todo &td : S.todos) { if (!td.done && td.due == "Today") lf++; if (!td.synced) pd++; }
    kk = "To-do"; t = lf ? std::to_string(lf) + " left today" : "All done today";
    sub = pd ? std::to_string(pd) + " waiting to sync" : "Synced with your account";
  } else if (pv == "ideas") {
    int u = 0;
    for (int id : S.ideas) if (!S.synced[id]) u++;
    kk = "Ideas"; t = std::to_string(S.ideas.size()) + " voice notes"; sub = u ? std::to_string(u) + " waiting to sync" : "All synced";
  } else if (pv == "reading") {
    const data::Doc &D = data::DOCS[S.rd.doc];
    int pct = int(roundf(100.f * S.rpos[S.rd.doc] / std::max(1, int(D.lines.size()) - 1)));
    kk = "Reading"; t = D.t; sub = std::string(D.kind) + " · " + std::to_string(pct) + "%";
  } else if (pv == "extras") {
    kk = "Extras"; t = "Clock · Stopwatch"; sub = "Brick · Sleep Timer"; big = localHm();
  } else {
    kk = "Settings"; t = "Pocket OS 1.3"; sub = "Action · " + S.act;
  }
  const char *glyph = pv == "todo" ? os::ic::todo : (pv == "ideas" ? os::ic::mic : (pv == "reading" ? os::ic::book
                      : (pv == "settings" ? os::ic::set : nullptr)));
  if (glyph) icon(glyph, 210, 50, 80, 0.9f, WHITE, a * 217 / 255);
  if (pv == "today") {
    const float off[3] = {44, 32, 20};
    for (int r = 0; r < 3; r++) {
      float fr = std::min(1.f, (r == 0 ? S.todayListen : (r == 1 ? S.todayRead : float(S.todayIdeas))) / os::GOAL[r]);
      ring(250, 84, off[r], 9, os::RING_C[r], a * 56 / 255);
      arc(250, 84, off[r], 9, 0, 360 * fr, os::RING_C[r], a, true);
    }
  }
  if (!big.empty()) txt(big, 247, 87, L44, WHITE, a, CENTER);
  float x = 184, maxW = 320 - 10 - 184;
  txtSh(sub, x, 240 - 12 - 7, S11, WHITE, a * 204 / 255, LEFT, maxW);
  txtSh(t, x, 240 - 12 - 14 - 9, B13, WHITE, a, LEFT, maxW);
  txtSh(kk, x, 240 - 12 - 14 - 16 - 2 - 6, K9, WHITE, a * 204 / 255, LEFT, maxW);
}

static void drawHome() {
  const os::Entry &e = os::topE();
  os::ListData L = os::listFor(e);
  int sel = e.sel;
  std::string pv = (sel < int(L.items.size()) && L.items[sel].pv) ? L.items[sel].pv : "music";
  if (pv != homeCur) {
    homePrev = homeCur; homeCur = pv; homeSwitchT = NOW;
  }
  fill(0, 0, W, H, hex(0x0b0b0e));
  float fade = clampf((NOW - homeSwitchT) / 450.0f, 0, 1);
  HomeLayer &cur = homeLayer(homeCur);
  HomeLayer *prev = nullptr;
  if (fade < 1 && !homePrev.empty()) {
    for (HomeLayer &l : HL) if (l.key.compare(0, homePrev.size() + 1, homePrev + ":") == 0) prev = &l;
  }
  int ox, oy;
  if (prev) {
    panOffset(homePrev, ox, oy);
    blit(prev->sharp, ox, oy, 0, 0, W, H);
  }
  panOffset(homeCur, ox, oy);
  blit(cur.sharp, ox, oy, 0, 0, W, H, prev ? A(fade) : 255);
  if (prev) drawPreviewText(homePrev, A(1 - fade));
  drawPreviewText(homeCur, prev ? A(fade) : 255);
  vgrad(0, 0, W, 56, BLACK, 107, BLACK, 0);

  // Glass menu panel over the blurred preview.
  const Theme &t = T();
  int n = int(L.items.size());
  float px = 8, py = 26, pw = 164, ph = n * 22 + 10;
  shadow(px, py, pw, ph, 16, 8, 24, t.panelSh);
  {
    // blurred preview window under the panel
    clip(int(px), int(py), int(pw), int(ph + 1));
    blit(cur.soft, ox + int(px), oy + int(py), int(px), int(py), int(pw), int(ph), 255, 16);
    noClip();
  }
  rrect(px, py, pw, ph, 16, t.panel, t.panelA);
  glassEdge(px, py, pw, ph, 16, t.panelTop, t.panelRing);

  if (homeUid != e.uid) { homeUid = e.uid; homePill.jump(sel * 22.f); }
  homePill.set(sel * 22.f, NOW, 260, 0.3f, 1.4f, 0.5f, 1);
  float pillY = py + 5 + homePill.at(NOW);
  pillShape(px + 5, pillY, pw - 10, 22, 11);
  for (int i = 0; i < n; i++) {
    const os::Item &it = L.items[i];
    float cy = py + 5 + i * 22 + 11;
    bool s = i == sel;
    icon(it.ic, 22, cy - 6.5f, 13, 1.5f, t.fg);
    float right = 159;
    icon(os::ic::chev, right - 8, cy - 4, 8, 2.2f, t.fg, 115);
    float labelMax = right - 8 - 8 - 43;
    if (it.dot) { disc(right - 8 - 8 - 3, cy, 3, it.dotC, 255); labelMax -= 14; }
    txt(it.label, 43, cy, s ? B12 : S12, t.fg, 255, LEFT, labelMax);
  }
}

// ---------------------------------------------------------------------------
// LISTS
// ---------------------------------------------------------------------------
static void drawList() {
  const os::State &S = os::st();
  const os::Entry &e = os::topE();
  os::ListData L = os::listFor(e);
  const Theme &t = T();
  const data::Media *cur = os::curM();
  int amb = L.amb >= 0 ? L.amb : (cur ? cur->art : art::ALB0);
  drawBackdrop(amb, BV_LIST);
  int n = int(L.items.size()), sel = e.sel, top = e.top;
  bool hasBar = n > 8;
  float pr = hasBar ? 11 : 6;
  if (LA.uid != e.uid || fresh()) {
    LA.uid = e.uid;
    LA.pill.jump(float(sel - top) * 26);
    LA.scroll.jump(float(-top) * 26);
  }
  LA.pill.set(float(sel - top) * 26, NOW, 260, 0.3f, 1.35f, 0.5f, 1);
  LA.scroll.set(float(-top) * 26, NOW, 200, 0.25f, 0.8f, 0.25f, 1);
  clip(0, 24, W, H - 24);
  bool selDim = sel < n && L.items[sel].dim;
  if (!selDim && n) pillShape(6, 24 + LA.pill.at(NOW), W - 6 - pr, 26, 13);
  float ly = LA.scroll.at(NOW);
  float padR = hasBar ? 16 : 12;
  for (int i = 0; i < n; i++) {
    float y = 24 + ly + i * 26;
    if (y > H || y + 26 < 24) continue;
    const os::Item &it = L.items[i];
    float cy = y + 13, x = 14, right = W - padR;
    RGB fg = it.dim ? t.fg2 : t.fg;
    int fgA = it.dim ? t.fg2A : 255;
    if (it.ic) {
      RGB c = it.icThemed ? t.fg : it.icC;
      icon(it.ic, x, cy - 7, 14, 1.6f, c, it.icThemed ? 255 : it.icA);
      x += 14 + 8;
    }
    if (it.bg >= 0) {
      drawArt(it.bg, x, cy - 10, 20, 4);
      rrectLine(x, cy - 10, 20, 20, 4, 0.5f, hex(0x7f7f7f), 89);
      x += 20 + 8;
    }
    if (it.dot) { disc(x + 3, cy, 3, it.dotC, 255); x += 6 + 8; }
    // right side, from the edge inwards
    if (it.check) { icon(os::ic::check, right - 13, cy - 6.5f, 13, 2, fg, fgA); right -= 13 + 8; }
    if (it.chev) { icon(os::ic::chev, right - 9, cy - 4.5f, 9, 2.2f, fg, fgA * 115 / 255); right -= 9 + 8; }
    if (!it.detail.empty()) {
      float dw = std::min(120.f, textWidth(it.detail.c_str(), S11));
      txt(it.detail, right, cy, S11, t.fg2, t.fg2A, RIGHT, 120);
      right -= dw + 8;
    }
    if (cur && it.mid >= 0 && it.mid == S.queue[S.qi]) {
      icon(os::ic::now, right - 12, cy - 6, 12, 1.7f, fg, fgA * 204 / 255);
      right -= 12 + 8;
    }
    bool bold = i == sel && !it.dim;
    txt(it.label, x, cy, bold ? B13 : S13, fg, fgA, LEFT, right - x);
  }
  if (hasBar) {
    float sbH = std::max(16.f, roundf(208.f * 8 / n));
    float sbY = roundf((208 - sbH) * top / float(n - 8));
    rrect(W - 6, 26 + sbY, 3, sbH, 1.5f, t.sbc, t.sbcA);
  }
  noClip();
}

// ---------------------------------------------------------------------------
// NOW PLAYING
// ---------------------------------------------------------------------------
static void drawNow() {
  const os::State &S = os::st();
  const data::Media *mp = os::curM();
  if (!mp) { fill(0, 0, W, H, BLACK); return; }
  const data::Media &m = *mp;
  int id = S.queue[S.qi];
  drawBackdrop(m.art, BV_NOW);
  bool isIdea = m.kind == data::IDEA;
  int dur = m.d;
  float pos = S.pos, fr = dur ? clampf(pos / dur, 0, 1) : 0;
  bool volShow = NOW - S.volT < 1500;
  if (nowUid != os::topE().uid) { nowUid = os::topE().uid; artScale.jump(S.playing ? 1 : 0.9f); }
  artScale.set(S.playing ? 1 : 0.9f, NOW, 450, 0.3f, 1.3f, 0.5f, 1);

  if (S.npMode != os::NP_LYRICS) {
    float sc = artScale.at(NOW), sz = 110 * sc, ax = 14 + (110 - sz) / 2, ay = 30 + (110 - sz) / 2;
    shadow(ax, ay, sz, sz, 9, 10, 24, 115);
    drawArtScaled(m.art, ax, ay, sz, 9);
    rrectLine(ax, ay, sz, sz, 9, 0.5f, WHITE, 36);
    if (isIdea) {
      unsigned seed = unsigned(id * 7 + 3);
      float bw = (86 - 13 * 3) / 14.0f;
      for (int i = 0; i < 14; i++) {
        seed = (seed * 9301 + 49297) % 233280;
        float h = roundf(6 + 30.f * seed / 233280) * sc;
        rrect(ax + 12 * sc + i * (bw + 3) * sc, ay + 55 * sc - h / 2, bw * sc, h, 1, WHITE, 217);
      }
    }
    // text column
    float x = 136, w = 320 - 12 - 136, y = 31;
    std::string qp = std::to_string(S.qi + 1) + " of " + std::to_string(S.queue.size());
    kicker(qp, x, y + 6, WHITE, 166);
    y += 12 + 5;
    std::string title = isIdea ? os::ideaTitle(m) : m.t;
    int lines = textWrap(title.c_str(), x, y, w, 19, 2, B16, WHITE);
    y += lines * 19 + 3;
    txt(m.ar, x, y + 8, S12, WHITE, 224, LEFT, w);
    y += 16 + 1;
    txt(isIdea ? "Recorded " + m.al : m.al, x, y + 7, S11, WHITE, 153, LEFT, w);
    y += 14 + 7;
    float bx = x;
    float cy = y + 6;
    if (S.lossless && m.kind == data::SONG) {
      float tw = textWidth("LOSSLESS", T8, 0.6f) + 10;
      rrect(bx, cy - 6, tw, 12, 4, WHITE, 41);
      rrectLine(bx, cy - 6, tw, 12, 4, 0.5f, WHITE, 77);
      txt("LOSSLESS", bx + 5, cy, T8, WHITE, 255, LEFT, 0, 0.6f);
      bx += tw + 6;
    }
    if (isIdea) {
      bool sy = S.synced[id];
      const char *lab = sy ? "SYNCED" : "NOT SYNCED";
      float tw = textWidth(lab, T8, 0.6f) + 10;
      rrect(bx, cy - 6, tw, 12, 4, sy ? hex(0x64d2ff) : hex(0xff9f0a), sy ? 77 : 89);
      txt(lab, bx + 5, cy, T8, WHITE, 255, LEFT, 0, 0.6f);
      bx += tw + 6;
    }
    if (S.loved[id]) { icon(os::ic::heart, bx, cy - 6, 12, 1.2f, hex(0xff5d73), 255, 16, true); bx += 18; }
    int r = S.rate[id];
    if (r > 0 && m.kind == data::SONG)
      for (int i = 1; i <= 5; i++) {
        icon(os::ic::star, bx, cy - 4.5f, 9, 1.4f, WHITE, i <= r ? 255 : 128, 16, i <= r);
        bx += 10;
      }

    // controls panel
    float px = 10, py = 240 - 10 - 78, pw = 300, ph = 78;
    glassPanel(px, py, pw, ph, 18, 31, 77, 46, 64);
    float lx = px + 14, lw = pw - 28;
    if (S.npMode == os::NP_NORMAL && !volShow) {
      bar(lx, py + 14, lw, 4, fr, WHITE, 56, WHITE);
      txt(data::fmt(int(pos)), lx, py + 14 + 4 + 5 + 6, B11, WHITE, 179);
      txt(dur ? "-" + data::fmt(dur - int(pos)) : "--:--", lx + lw, py + 14 + 4 + 5 + 6, B11, WHITE, 179, RIGHT);
      float ry = py + 14 + 4 + 5 + 12 + 9 + 7;
      icon(os::ic::headphones, lx, ry - 6.5f, 13, 1.5f, WHITE, 217);
      std::string out = isIdea ? "voice note" : (S.lossless ? "lossless FLAC" : "standard quality");
      if (!m.path.empty()) out = isIdea ? "voice note" : "from your card";
      txt("Speaker · " + out, lx + 19, ry, S10, WHITE, 217, LEFT, lw - 19 - 40);
      icon(os::ic::shuf, lx + lw - 32, ry - 6.5f, 13, 1.5f, WHITE, S.shuf ? 255 : 89);
      icon(os::ic::rep, lx + lw - 13, ry - 6.5f, 13, 1.5f, WHITE, S.rep != "Off" ? 255 : 89);
    } else if (S.npMode == os::NP_NORMAL) {
      int lim = os::volLimit();
      kicker(lim < 100 ? "Volume · limit " + std::to_string(lim) + "%" : "Volume", lx, py + 14 + 6, WHITE, 179);
      txt(std::to_string(S.vol), lx + lw, py + 14 + 6, K9, WHITE, 179, RIGHT);
      float ry = py + 14 + 12 + 10 + 7;
      icon(os::ic::speaker, lx, ry - 6.5f, 13, 1.5f, WHITE, 204);
      bar(lx + 21, ry - 3, lw - 21 - 23, 6, S.vol / 100.f, WHITE, 56, WHITE);
      icon(os::ic::speakerLoud, lx + lw - 15, ry - 7.5f, 15, 1.5f, WHITE, 204);
      txt("Press centre to scrub, rate or read lyrics", lx, ry + 7 + 9 + 6, S10, WHITE, 140, LEFT, lw);
    } else if (S.npMode == os::NP_SCRUB) {
      kicker("Scrub", lx, py + 13 + 6, WHITE, 179);
      txt(data::fmt(int(pos)) + "  /  " + (dur ? "-" + data::fmt(dur - int(pos)) : "--:--"), lx + lw, py + 13 + 6, K9,
          WHITE, 179, RIGHT);
      float by = py + 13 + 12 + 8;
      bar(lx, by + 4, lw, 8, fr, WHITE, 56, WHITE);
      shadow(lx + lw * fr - 8, by, 16, 16, 8, 1, 4, 102);
      disc(lx + lw * fr, by + 8, 8, WHITE, 255);
      txt("Turn to scrub · press to move on", lx, by + 16 + 8 + 6, S10, WHITE, 140, LEFT, lw);
    } else if (S.npMode == os::NP_RATE) {
      kicker("Rate this song", 160, py + 11 + 6, WHITE, 179, CENTER);
      int r2 = S.rate[id];
      float sx = 160 - (5 * 22 + 4 * 8) / 2.0f;
      for (int i = 1; i <= 5; i++)
        icon(os::ic::star, sx + (i - 1) * 30, py + 11 + 12 + 7, 22, 1.1f, WHITE, i <= r2 ? 255 : 140, 16, i <= r2);
      txt("Turn to rate · press for lyrics", 160, py + 11 + 12 + 7 + 22 + 6 + 6, S10, WHITE, 140, CENTER);
    }
  } else {
    const std::vector<data::Lyric> *ly = data::lyricsFor(m.t);
    if (ly) {
      int ci = 0;
      for (size_t i = 0; i < ly->size(); i++) if (pos >= (*ly)[i].t) ci = int(i);
      if (lastLyric < 0) lyrY.jump(74.f - ci * 40);
      lastLyric = ci;
      lyrY.set(74.f - ci * 40, NOW, 600, 0.2f, 0.8f, 0.2f, 1);
      float base = 24 + lyrY.at(NOW);
      clip(0, 24, W, H - 24);
      for (size_t i = 0; i < ly->size(); i++) {
        float cy = base + i * 40 + 20;
        if (cy < 0 || cy > H + 20) continue;
        float d = fabsf(float(int(i) - ci));
        float o = i == size_t(ci) ? 1 : (d == 1 ? 0.42f : 0.24f);
        // mask: fade in over the top 16 %, out over the bottom 26 %
        float ry = (cy - 24) / 216.f, mk = 1;
        if (ry < 0.16f) mk = clampf(ry / 0.16f, 0, 1);
        else if (ry > 0.74f) mk = clampf((1 - ry) / 0.26f, 0, 1);
        textWrap((*ly)[i].s, 18, cy - 19, 284, 19, 2, B16, WHITE, A(o * mk));
      }
      noClip();
    } else {
      lastLyric = -1;
      glassPanel(30, 92, 260, 64, 16, 31, 77, 51, 0);
      txt("No lyrics for this one yet.", 160, 92 + 12 + 8, S12, WHITE, 255, CENTER);
      txt("Try Low Tide Radio, Night Drive", 160, 92 + 12 + 8 + 16, S12, WHITE, 255, CENTER);
      txt("or Golden Hour Club.", 160, 92 + 12 + 8 + 32, S12, WHITE, 255, CENTER);
    }
  }
  if (S.npMode != os::NP_LYRICS) lastLyric = -1;
}

// ---------------------------------------------------------------------------
// PHONE and RADIO (simulated, as in the prototype)
// ---------------------------------------------------------------------------
static void noteBox(const char *bold, const char *line1, const char *line2, const char *line3) {
  glassPanel(26, 70, 268, 84, 16, 31, 77, 51, 0);
  txt(bold, 160, 70 + 14 + 8, B12, WHITE, 255, CENTER);
  txt(line1, 160, 70 + 14 + 8 + 17, S12, WHITE, 255, CENTER, 240);
  txt(line2, 160, 70 + 14 + 8 + 34, S12, WHITE, 255, CENTER, 240);
  if (line3) txt(line3, 160, 70 + 14 + 8 + 51, S12, WHITE, 255, CENTER, 240);
}

static void drawPhone() {
  const os::State &S = os::st();
  const data::PhoneTrack &tr = data::PHONE_TR[S.ph.i];
  drawBackdrop(art::PH0 + S.ph.i, BV_NOW_DIM);
  if (!S.phLink) {
    noteBox("Phone not connected", "Turn Phone on in Control Centre", "(hold MENU) and keep the Mavrik app", "open once to pair.");
    return;
  }
  const char *src = "iPhone · Apple Music";
  float cw = textWidth(src, B11) + 8 + 6 + 10 + 6;
  rrect(12, 28, cw, 22, 11, WHITE, 36);
  glassEdge(12, 28, cw, 22, 11, 77, 51);
  disc(12 + 8 + 3, 39, 3, hex(0x34c759), 255);
  txt(src, 12 + 8 + 6 + 6, 39, B11, WHITE);
  float sc = S.ph.playing ? 1 : 0.9f, sz = 88 * sc;
  float ax = 14 + (88 - sz) / 2, ay = 58 + (88 - sz) / 2;
  shadow(ax, ay, sz, sz, 9, 10, 24, 115);
  drawArtScaled(art::PH0 + S.ph.i, ax, ay, sz, 9);
  float x = 114, w = 320 - 12 - 114, y = 60;
  kicker(S.ph.playing ? "Playing on your phone" : "Paused on your phone", x, y + 6, WHITE, 166, LEFT, w);
  y += 12 + 4;
  int lines = textWrap(tr.t, x, y, w, 18, 2, B16, WHITE);
  y += lines * 18 + 3;
  txt(tr.ar, x, y + 8, S12, WHITE, 224, LEFT, w);
  txt(tr.al, x, y + 8 + 17, S11, WHITE, 153, LEFT, w);
  float px = 10, py = 240 - 10 - 76, pw = 300;
  glassPanel(px, py, pw, 76, 18, 31, 77, 46, 0);
  float lx = px + 14, lw = pw - 28;
  if (NOW - S.ph.volT >= 1500) {
    bar(lx, py + 14, lw, 4, clampf(S.ph.pos / tr.d, 0, 1), WHITE, 56, WHITE);
    txt(data::fmt(int(S.ph.pos)), lx, py + 29, B11, WHITE, 179);
    txt("-" + data::fmt(tr.d - int(S.ph.pos)), lx + lw, py + 29, B11, WHITE, 179, RIGHT);
    icon(os::ic::phone, lx, py + 44, 13, 1.5f, WHITE, 217);
    txt("Remote · sound plays from your phone", lx + 19, py + 50, S10, WHITE, 217);
  } else {
    kicker("Phone volume", lx, py + 20, WHITE, 179);
    txt(std::to_string(S.ph.vol), lx + lw, py + 20, K9, WHITE, 179, RIGHT);
    bar(lx, py + 36, lw, 6, S.ph.vol / 100.f, WHITE, 56, WHITE);
    txt("Back, next and play control your phone", lx, py + 57, S10, WHITE, 140);
  }
}

static void drawRadio() {
  const os::State &S = os::st();
  const data::Station &r = data::STATIONS[S.ri];
  drawBackdrop(art::ST0 + S.ri, BV_NOW_DIM);
  if (!S.hot) {
    noteBox("Radio needs the internet", "Turn on Hotspot in Control Centre", "(hold MENU). It uses your phone’s",
            "connection.");
    return;
  }
  bool live = S.rOn && S.hot;
  shadow(14, 30, 110, 110, 9, 10, 24, 115);
  drawArt(art::ST0 + S.ri, 14, 30, 110, 9);
  const char *lv = live ? "LIVE" : "PAUSED";
  float tw = textWidth(lv, T8, 0.7f) + 10;
  rrect(21, 140 - 7 - 13, tw, 13, 4, live ? hex(0xff3b30) : BLACK, live ? 255 : 128);
  txt(lv, 26, 140 - 7 - 6.5f, T8, WHITE, 255, LEFT, 0, 0.7f);
  float x = 136, w = 172, y = 31;
  kicker("Station " + std::to_string(S.ri + 1) + " of " + std::to_string(data::NST), x, y + 6, WHITE, 166, LEFT, w);
  y += 12 + 5;
  int lines = textWrap(r.n, x, y, w, 19, 2, B16, WHITE);
  y += lines * 19 + 3;
  lines = textWrap(r.g, x, y, w, 16, 2, S12, WHITE, 224);
  y += lines * 16 + 6;
  std::string show = std::string("Now: ") + r.s[(NOW / 9000) % 3];
  lines = textWrap(show.c_str(), x, y, w, 15, 2, S11, WHITE, 179);
  y += lines * 15;
  if (S.rFav[S.ri]) icon(os::ic::heart, x, y + 6, 12, 1.2f, hex(0xff5d73), 255, 16, true);
  float px = 10, py = 240 - 10 - 78, pw = 300;
  glassPanel(px, py, pw, 78, 18, 31, 77, 46, 0);
  float lx = px + 14, lw = pw - 28;
  if (NOW - S.volT >= 1500) {
    float bw = (lw - 27 * 3) / 28.0f;
    unsigned seed = NOW / 220;
    for (int i = 0; i < 28; i++) {
      seed = seed * 1103515245u + 12345u + i;
      float h = live ? float(4 + (seed >> 16) % 22) : 3;
      rrect(lx + i * (bw + 3), py + 12 + 26 - h, bw, h, 1.5f, WHITE, 204);
    }
    icon(os::ic::hot, lx, py + 48 - 1, 13, 1.5f, WHITE, 217);
    txt("Via phone hotspot · 128 kbps", lx + 19, py + 54, S10, WHITE, 217);
    txt(live ? "Live" : "Paused", lx + lw, py + 54, S10, WHITE, 152, RIGHT);
  } else {
    kicker("Volume", lx, py + 20, WHITE, 179);
    txt(std::to_string(S.vol), lx + lw, py + 20, K9, WHITE, 179, RIGHT);
    bar(lx, py + 36, lw, 6, S.vol / 100.f, WHITE, 56, WHITE);
    txt("Back and next change station · centre saves it", lx, py + 57, S10, WHITE, 140);
  }
}

// ---------------------------------------------------------------------------
// READING
// ---------------------------------------------------------------------------
static void drawRead() {
  const os::State &S = os::st();
  const os::State::Rd &rd = S.rd;
  const data::Doc &D = data::DOCS[rd.doc];
  bool light = T().light;
  RGB bg = light ? hex(0xf6f2e8) : hex(0x0f0f12), fg = light ? hex(0x1c1a16) : hex(0xe9e7e2);
  RGB barC = light ? hex(0xa0752d) : hex(0xe0b46a);
  fill(0, 0, W, H, bg);
  int pw;
  std::string info, hint;
  if (!rd.speed) {
    rrect(8, 87, 304, 22, 8, light ? hex(0xa0752d) : WHITE, light ? 31 : 23);
    if (light) rrectLine(8, 87, 304, 22, 8, 0.5f, hex(0xa0752d), 64);
    else glassEdge(8, 87, 304, 22, 8, 31, 31);
    if (readUid != os::topE().uid || fresh()) { readUid = os::topE().uid; readY.jump(64.f - rd.line * 20); }
    readY.set(64.f - rd.line * 20, NOW, 220, 0.25f, 0.8f, 0.25f, 1);
    float ly = readY.at(NOW);
    clip(0, 24, W, H - 24 - 26);
    for (size_t i = 0; i < D.lines.size(); i++) {
      float cy = 24 + ly + i * 20 + 10;
      if (cy < 10 || cy > H) continue;
      float o = int(i) < rd.line ? 0.38f : (int(i) == rd.line ? 1 : 0.86f);
      if (!D.lines[i].empty()) txt(D.lines[i], 16, cy, R13, fg, A(o));
    }
    noClip();
    int pct = int(roundf(100.f * rd.line / std::max(1, int(D.lines.size()) - 1)));
    int left = std::max(0, int(D.words.size()) - D.lw[rd.line]);
    pw = pct;
    info = std::string(D.shortName) + " · " + std::to_string(pct) + "% · " +
           std::to_string(std::max(1, (left + 229) / 230)) + " min left";
    hint = "Centre: speed read";
  } else {
    std::string chip = S.wpm + " wpm";
    float cw = textWidth(chip.c_str(), B11) + 18;
    rrect(W - 12 - cw, 28, cw, 19, 10, light ? BLACK : WHITE, light ? 18 : 31);
    txt(chip, W - 12 - cw / 2, 37.5f, B11, fg, 255, CENTER);
    RGB gc = light ? BLACK : WHITE;
    blend(24, 92, 272, 1, gc, light ? 46 : 51);
    blend(159, 85, 2, 8, gc, light ? 115 : 140);
    blend(24, 148, 272, 1, gc, light ? 46 : 51);
    blend(159, 148, 2, 8, gc, light ? 115 : 140);
    const std::string &w = rd.w < int(D.words.size()) ? D.words[rd.w] : std::string();
    // split around the focus letter (counted in characters, UTF-8 aware)
    std::vector<std::string> ch;
    for (size_t i = 0; i < w.size();) {
      size_t n = 1;
      unsigned char c = w[i];
      if (c >= 0xF0) n = 4; else if (c >= 0xE0) n = 3; else if (c >= 0xC0) n = 2;
      ch.push_back(w.substr(i, n)); i += n;
    }
    int len = int(ch.size()), o = len <= 1 ? 0 : (len <= 5 ? 1 : (len <= 9 ? 2 : 3));
    std::string pre, mid, post;
    for (int i = 0; i < len; i++) (i < o ? pre : (i == o ? mid : post)) += ch[i];
    txt(pre, 160, 120, W30, fg, 255, RIGHT, 160);
    if (!mid.empty()) txt(mid, 160, 120, W30, hex(0xff5d5d));
    float mwid = textWidth(mid.c_str(), W30);
    txt(post, 160 + mwid, 120, W30, fg, 255, LEFT, 160 - mwid);
    std::string state = rd.done ? "Finished · centre returns to the page" : (rd.run ? "" : "Paused · press play");
    if (!state.empty()) txt(state, 160, 168 + 6.5f, B11, fg, 153, CENTER);
    pw = int(roundf(100.f * rd.w / std::max(1, int(D.words.size()) - 1)));
    info = std::string(D.shortName) + " · " + std::to_string(pw) + "%";
    hint = "Turn: speed · Play: pause";
  }
  blend(0, H - 26, W, 26, bg, 217);
  blend(0, H - 26, int(W * pw / 100.f), 2, barC, 255);
  txt(info, 12, H - 26 + 5 + 6, K9, fg, 166, LEFT, 180);
  txt(hint, W - 12, H - 26 + 5 + 6, K9, fg, 166, RIGHT, 110);
}

// ---------------------------------------------------------------------------
// COVER FLOW (a little 3D)
// ---------------------------------------------------------------------------
static void coverItem(int artId, float off) {
  float ab = fabsf(off), sg = off > 0 ? 1 : (off < 0 ? -1 : 0);
  float k = clampf(ab, 0, 1);
  float x = ab <= 1 ? sg * 70 * ab : sg * (70 + (ab - 1) * 26);
  float z = 36 + (-50 - 36) * k;
  float rdeg = -sg * 64 * k;
  float br = ab <= 1 ? 1 + (0.8f - 0.08f - 1) * ab : std::max(0.35f, 0.8f - ab * 0.08f);
  const float d = 460, ox = 160, oy = 103, yoff = -10;
  float rr = rdeg * PI_F / 180, cr = cosf(rr), sr = sinf(rr);
  const Img &im = thumb(artId, 110);
  // screen-space horizontal extent
  float xa = 1e9f, xb = -1e9f;
  for (float u : {-55.f, 55.f}) {
    float X = u * cr + x, Z = -u * sr + z, s = d / (d - Z);
    xa = fminf(xa, ox + X * s); xb = fmaxf(xb, ox + X * s);
  }
  int i0 = std::max(0, int(floorf(xa))), i1 = std::min(W - 1, int(ceilf(xb)));
  for (int i = i0; i <= i1; i++) {
    float Xs = i + 0.5f - ox;
    float den = Xs * sr - d * cr;
    if (fabsf(den) < 1e-3f) continue;
    float u = (x * d - Xs * (d - z)) / den;
    if (u < -55 || u > 55) continue;
    float Z = z - u * sr, s = d / (d - Z);
    float top = oy + (-55 + yoff) * s, bot = oy + (55 + yoff) * s, h = bot - top;
    int tu = std::min(109, std::max(0, int(u + 55)));
    int j0 = std::max(0, int(floorf(top))), j1 = std::min(H - 1, int(ceilf(bot)));
    for (int j = j0; j <= j1; j++) {
      float v = (j + 0.5f - top) / h;
      if (v < 0 || v > 1) continue;
      uint16_t p = im.px[std::min(109, int(v * 110)) * 110 + tu];
      RGB c{uint8_t(((p >> 8) & 0xF8) * br), uint8_t(((p >> 3) & 0xFC) * br), uint8_t(((p << 3) & 0xF8) * br)};
      put(i, j, c);
    }
    // reflection, 2 px below
    float rh = h * 0.42f;
    int r0 = int(bot + 2), r1 = std::min(H - 1, int(bot + 2 + rh));
    for (int j = r0; j <= r1; j++) {
      float q = (j - (bot + 2)) / h;
      float v = 1 - q;
      if (v < 0) continue;
      uint16_t p = im.px[std::min(109, int(v * 110)) * 110 + tu];
      RGB c{uint8_t(((p >> 8) & 0xF8) * br), uint8_t(((p >> 3) & 0xFC) * br), uint8_t(((p << 3) & 0xF8) * br)};
      float a = 0.3f * (1 - q / 0.42f);
      blendPx(i, j, c, A(a));
    }
  }
}

static void drawCover() {
  const os::State &S = os::st();
  drawFullPaint(art::COVER_BG);
  if (coverUid != os::topE().uid) { coverUid = os::topE().uid; coverPos.jump(float(S.ci)); }
  coverPos.set(float(S.ci), NOW, 420, 0.2f, 0.9f, 0.25f, 1);
  float c = coverPos.at(NOW);
  int n = int(data::COVER.size());
  // far ones first
  std::vector<int> order;
  for (int i = 0; i < n; i++) if (fabsf(i - c) < 4.5f) order.push_back(i);
  std::sort(order.begin(), order.end(), [&](int a, int b) { return fabsf(a - c) > fabsf(b - c); });
  for (int i : order) coverItem(art::ALB0 + data::COVER[i], i - c);
  const data::Album &a = data::ALB[data::COVER[S.ci]];
  txt(a.t, 160, H - 13 - 14 - 8, B13, WHITE, 255, CENTER, 288);
  txt(a.ar, 160, H - 13 - 7, S11, WHITE, 166, CENTER, 288);
  if (S.flip) {
    float px = 44, py = 28, pw = 232, ph = 182;
    static Img flipBg;
    static int flipKey = -1;
    shadow(px, py, pw, ph, 16, 14, 30, 128);
    if (flipKey != S.ci || coverPos.busy(NOW)) {
      frost(px, py, pw, ph, 16, 10, hex(0x1e1e24), 148, 1.6f);
      imgFromScreen(flipBg, int(px), int(py), int(pw), int(ph));
      flipKey = coverPos.busy(NOW) ? -1 : S.ci;
    } else {
      blit(flipBg, 0, 0, int(px), int(py), int(pw), int(ph), 255, 16);
    }
    glassEdge(px, py, pw, ph, 16, 77, 56);
    drawArt(art::ALB0 + data::COVER[S.ci], px + 11, py + 9, 30, 5);
    txt(a.t, px + 11 + 30 + 9, py + 9 + 8, B12, WHITE, 255, LEFT, pw - 61);
    txt(std::string(a.ar) + " · " + std::to_string(a.yr), px + 50, py + 9 + 22, S10, WHITE, 153, LEFT, pw - 61);
    flipPill.set(S.fsel * 22.f, NOW, 240, 0.3f, 1.35f, 0.5f, 1);
    float ry = py + 46;
    rrect(px + 6, ry + flipPill.at(NOW), pw - 12, 22, 11, WHITE, 51);
    glassEdge(px + 6, ry + flipPill.at(NOW), pw - 12, 22, 11, 89, 56);
    for (size_t i = 0; i < a.ids.size(); i++) {
      float cy = ry + i * 22 + 11;
      const data::Media &m = M[a.ids[i]];
      txt(std::to_string(i + 1), px + 6 + 9 + 12, cy, S10, WHITE, 128, RIGHT);
      txt(data::fmt(m.d), px + pw - 6 - 9, cy, S10, WHITE, 140, RIGHT);
      txt(m.t, px + 6 + 9 + 12 + 8, cy, int(i) == S.fsel ? B11 : S11, WHITE, 255, LEFT, pw - 12 - 18 - 20 - 40);
    }
  } else {
    flipPill.jump(S.fsel * 22.f);
  }
}

// ---------------------------------------------------------------------------
// CLOCK, STOPWATCH, BRICK
// ---------------------------------------------------------------------------
static long daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = unsigned(y - era * 400);
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + long(doe) - 719468;
}
static long nthSunday(int y, int m, int nth) {  // nth > 0 from the start, -1 = last
  if (nth > 0) {
    long first = daysFromCivil(y, m, 1);
    int wd = int((first + 4) % 7);  // 0 = Sunday
    if (wd < 0) wd += 7;
    return first + (7 - wd) % 7 + 7 * (nth - 1);
  }
  int dim = (m == 2) ? 28 : ((m == 4 || m == 6 || m == 9 || m == 11) ? 30 : 31);
  long last = daysFromCivil(y, m, dim);
  int wd = int((last + 4) % 7);
  if (wd < 0) wd += 7;
  return last - wd;
}

static void cityTime(int city, long utcMin, long localDay, std::string &time, std::string &day) {
  long off = 0;
  long d = utcMin / 1440;
  int y = 1970;
  // find the year from the day number
  {
    long z = d + 719468, era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = unsigned(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    unsigned mm = mp < 10 ? mp + 3 : mp - 9;
    y = int(yoe + era * 400 + (mm <= 2));
  }
  if (city == 0) {
    long a = nthSunday(y, 3, -1) * 1440 + 60, b = nthSunday(y, 10, -1) * 1440 + 60;
    off = (utcMin >= a && utcMin < b) ? 60 : 0;
  } else if (city == 1) {
    long a = nthSunday(y, 3, 2) * 1440 + 7 * 60, b = nthSunday(y, 11, 1) * 1440 + 6 * 60;
    off = (utcMin >= a && utcMin < b) ? -240 : -300;
  } else off = 540;
  long t = utcMin + off;
  long cd = (t >= 0 ? t : t - 1439) / 1440;
  int hh = int(((t % 1440) + 1440) % 1440) / 60, mi = int(((t % 1440) + 1440) % 1440) % 60;
  time = hmA(hh, mi);
  day = cd == localDay ? "Today" : (cd > localDay ? "Tomorrow" : "Yesterday");
}

static void drawClock() {
  const data::Media *cur = os::curM();
  drawBackdrop(cur ? cur->art : art::ALB0, BV_CLOCK);
  int h, m, s, wd, md, mo, yr;
  os::pf().localTime(h, m, s, wd, md, mo, yr);
  txt(hm(h, m), 160, 34 + 40, L64, WHITE, 255, CENTER);
  static const char *WD[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
  static const char *MO[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September",
                             "October", "November", "December"};
  std::string date = std::string(WD[wd % 7]) + " " + std::to_string(md) + " " + MO[(mo + 11) % 12];
  txt(date, 160, 114 + 8, S12, WHITE, 179, CENTER);
  glassPanel(10, 166, 300, 64, 16, 26, 64, 41, 0);
  long localDay = daysFromCivil(yr, unsigned(mo), unsigned(md));
  long utcMin = localDay * 1440 + h * 60 + m - LOCAL_UTC_OFFSET_MIN;
  const char *cities[3] = {"London", "New York", "Tokyo"};
  for (int i = 0; i < 3; i++) {
    std::string t, d;
    cityTime(i, utcMin, localDay, t, d);
    float cx = 10 + 50 + i * 100;
    kicker(cities[i], cx, 166 + 15, WHITE, 153, CENTER);
    txt(t, cx, 166 + 15 + 6 + 3 + 9, S13, WHITE, 255, CENTER);
    txt(d, cx, 166 + 15 + 6 + 3 + 18 + 7, S10, WHITE, 128, CENTER);
  }
}

static std::string fmtSW(uint32_t ms) {
  char b[20];
  snprintf(b, sizeof b, "%02u:%02u.%02u", unsigned(ms / 60000), unsigned((ms / 1000) % 60), unsigned((ms / 10) % 100));
  return b;
}

static void drawSW() {
  const os::State &S = os::st();
  fill(0, 0, W, H, hex(0x060608));
  uint32_t el = S.sw.acc + (S.sw.run ? NOW - S.sw.t0 : 0);
  txt(fmtSW(el), 160, 42 + 29, L44, WHITE, 255, CENTER);
  const char *state = S.sw.run ? "Running" : (el > 0 ? "Paused" : "Ready");
  txt(state, 160, 104 + 6, K9, S.sw.run ? hex(0x4cd4a0) : WHITE, S.sw.run ? 255 : 140, CENTER, 0, 0.9f, true);
  glassPanel(10, 128, 300, 74, 16, 26, 56, 36, 0);
  if (S.sw.laps.empty()) txt("Laps appear here", 160, 128 + 37, S11, WHITE, 128, CENTER);
  for (size_t i = 0; i < S.sw.laps.size() && i < 3; i++) {
    float cy = 128 + 7 + i * 20 + 10;
    txt("Lap " + std::to_string(S.sw.laps.size() - i), 24, cy, S12, WHITE, 153);
    txt(fmtSW(S.sw.laps[i]), 296, cy, S12, WHITE, 255, RIGHT);
  }
  txt("Centre starts and stops · Next marks a lap or resets", 160, H - 10 - 6, S10, WHITE, 128, CENTER);
}

static void drawBrick() {
  const os::Brick &b = os::st().bk;
  drawFullPaint(art::BRICK_BG);
  static const uint32_t cols[5] = {0xff5d73, 0xff9f43, 0xffd166, 0x4cd4a0, 0x4aa8ff};
  for (const os::Brick::B &q : b.bricks) {
    if (!q.alive) continue;
    rrect(q.x, q.y, 36, 10, 3, hex(cols[q.r]), 255);
    glassEdge(q.x, q.y, 36, 10, 3, 102, 0);
  }
  rrectV(b.px, 226, 54, 6, 3, WHITE, hex(0xc9ced6), 255);
  disc(b.bx + 3.5f, b.by + 3.5f, 7, WHITE, 40);
  disc(b.bx + 3.5f, b.by + 3.5f, 3.5f, WHITE, 255);
  if (!b.msg.empty()) {
    float tw = textWidth(b.msg.c_str(), B11) + 26;
    frost(160 - tw / 2, 138, tw, 25, 12.5f, 6, WHITE, 36);
    glassEdge(160 - tw / 2, 138, tw, 25, 12.5f, 77, 51);
    txt(b.msg, 160, 150.5f, B11, WHITE, 255, CENTER);
  }
}

// ---------------------------------------------------------------------------
// TODAY and YOUR WEEK
// ---------------------------------------------------------------------------
static void drawToday() {
  const os::State &S = os::st();
  drawFullPaint(art::TODAY_BG);
  const float rr[3] = {44, 31, 18};
  for (int r = 0; r < 3; r++) {
    float v = r == 0 ? S.todayListen : (r == 1 ? S.todayRead : float(S.todayIdeas));
    float fr = std::min(1.f, v / os::GOAL[r]);
    float cx = 12 + 52, cy = 27 + 52, rad = rr[r] * 1.04f;
    ring(cx, cy, rad, 10.4f, os::RING_C[r], 51);
    arc(cx, cy, rad, 10.4f, 0, 360 * fr, os::RING_C[r], 255, true);
  }
  float x = 128;
  std::string streak = S.streakSafe ? std::to_string(S.streak) + "-day streak" : std::to_string(S.streak) + " days · keep it going";
  float cw = textWidth(streak.c_str(), B11) + 7 + 11 + 5 + 9;
  RGB chipBg = S.streakSafe ? hex(0xffb547) : WHITE, chipFg = S.streakSafe ? hex(0x241600) : hex(0xffd08a);
  rrect(x, 28, cw, 20, 10, chipBg, S.streakSafe ? 242 : 31);
  glassEdge(x, 28, cw, 20, 10, 77, 51);
  icon(os::ic::flame, x + 7, 32.5f, 11, 0, chipFg, 255, 16, true);
  txt(streak, x + 7 + 11 + 5, 38, B11, chipFg);
  float y = 48;
  for (int r = 0; r < 3; r++) {
    y += 8;
    float cy = y + 7;
    disc(x + 4, cy, 4, os::RING_C[r], 255);
    txt(os::RING_T[r], x + 15, cy, B11, WHITE);
    char val[24];
    if (r == 0) snprintf(val, sizeof val, "%d / 60 min", int(S.todayListen / 60));
    else if (r == 1) snprintf(val, sizeof val, "%d / 15 min", int(S.todayRead / 60));
    else snprintf(val, sizeof val, "%d / 3", S.todayIdeas);
    float right = 310;
    if (S.closed[r]) { icon(os::ic::check, right - 11, cy - 5.5f, 11, 2.4f, os::RING_C[r]); right -= 11 + 7; }
    txt(val, right, cy, S11, WHITE, 191, RIGHT);
    y += 14;
  }
  // rows
  const data::Media &res = M[data::RESURF];
  int nb = 0;
  for (int i = 0; i < data::NBADGE; i++) if (S.badges[i]) nb++;
  int tdl = 0;
  for (const os::Todo &t : S.todos) if (!t.done && t.due == "Today") tdl++;
  struct R { std::string label, detail; const char *ic; uint32_t c; bool isNew; };
  R rows[5] = {
    {"Resurfaced: " + os::ideaTitle(res), res.al, os::ic::back, 0xff6b81, false},
    {"To-do", tdl ? std::to_string(tdl) + " left" : "All done", os::ic::todo, 0x34c759, false},
    {"Today’s Mix", "10 songs", os::ic::shuf, 0xffb547, false},
    {"Your Week", "", os::ic::week, 0x79d1ff, !S.weekSeen},
    {"Badges", std::to_string(nb) + " of " + std::to_string(data::NBADGE), os::ic::medal, 0xffd166, false},
  };
  if (todayUid != os::topE().uid) { todayUid = os::topE().uid; todayPill.jump(S.tsel * 20.f); }
  todayPill.set(S.tsel * 20.f, NOW, 260, 0.3f, 1.35f, 0.5f, 1);
  float py = 134 + todayPill.at(NOW);
  shadow(6, py, 308, 20, 10, 2, 10, 64);
  rrect(6, py, 308, 20, 10, WHITE, 46);
  glassEdge(6, py, 308, 20, 10, 102, 56);
  for (int i = 0; i < 5; i++) {
    float cy = 134 + i * 20 + 10;
    icon(rows[i].ic, 14, cy - 6.5f, 13, 1.6f, hex(rows[i].c));
    float right = 306;
    if (!rows[i].detail.empty()) {
      float dw = textWidth(rows[i].detail.c_str(), S11);
      txt(rows[i].detail, right, cy, S11, WHITE, 153, RIGHT);
      right -= dw + 8;
    }
    if (rows[i].isNew) {
      float tw = textWidth("NEW", T8, 0.5f) + 10;
      rrect(right - tw, cy - 6.5f, tw, 13, 4, hex(0xff6b81), 255);
      txt("NEW", right - tw + 5, cy, T8, WHITE, 255, LEFT, 0, 0.5f);
      right -= tw + 8;
    }
    txt(rows[i].label, 35, cy, i == S.tsel ? B11 : S11, WHITE, 255, LEFT, right - 35);
  }
}

static void drawWeek() {
  const os::State &S = os::st();
  const os::State::Week &w = S.wk;
  int nIdeas = int(S.ideas.size()) + 6;
  struct Card { const char *kicker; std::string big; Font bf; std::string title, sub; bool bars, art, prog; };
  Card cards[5] = {
    {"Your week in sound", "6h 12m", L44, "of music, mostly after 9 pm", "Up 40 minutes on last week", true, false, false},
    {"Your top song", "14", L44, "plays of Low Tide Radio", "Harbor Lights · Salt & Static", false, true, false},
    {"Ideas", std::to_string(nIdeas), L44, "ideas captured this week",
     "3 became tasks on your phone. One is still waiting to sync.", false, false, false},
    {"Reading", "41 min", L44, "of reading", "Walden is 38% done. Six minutes a day finishes it by Sunday.", false,
     false, false},
    {"Your streak", std::to_string(S.streak) + " days", L44, "in a row", "Two more days unlocks Two Weeks Strong.",
     false, false, true},
  };
  const Card &c = cards[w.i];
  drawFullPaint(art::WEEK0 + w.i);
  float segW = (300 - 4 * 4) / 5.0f;
  float prog = clampf((w.paused ? w.pt : NOW - w.t0) / 4000.0f, 0, 1);
  for (int j = 0; j < 5; j++) {
    float sx = 10 + j * (segW + 4);
    rrect(sx, 26, segW, 3, 1.5f, WHITE, 71);
    float f = j < w.i ? 1 : (j == w.i ? prog : 0);
    if (f > 0) rrect(sx, 26, segW * f, 3, 1.5f, WHITE, 255);
  }
  kicker(c.kicker, 16, 42 + 6, WHITE, 191, LEFT, 288);
  float tx = c.art ? 122 : 16;
  if (c.art) { shadow(16, 64, 92, 92, 10, 10, 24, 102); drawArt(art::ALB0, 16, 64, 92, 10); }
  float pop = clampf((NOW - w.t0) / 400.0f, 0, 1);
  int a = A(ease(0.3f, 1.3f, 0.5f, 1, pop));
  txt(c.big, tx, 62 + 20, c.bf, WHITE, a);
  float y = 62 + 44 + 6;
  int l = textWrap(c.title.c_str(), tx, y, 304 - tx, 16, 2, B13, WHITE, a);
  y += l * 16 + 4;
  textWrap(c.sub.c_str(), tx, y, 304 - tx, 15.5f, 3, S11, WHITE, a * 191 / 255);
  if (c.bars) {
    int hts[7] = {22, 30, 18, 40, 46, 34, 26};
    int h0, m0, s0, wd, md, mo, yr;
    os::pf().localTime(h0, m0, s0, wd, md, mo, yr);
    int dIdx = (wd + 6) % 7;
    const char *dl = "MTWTFSS";
    float bw = (288 - 6 * 6) / 7.0f;
    for (int i = 0; i < 7; i++) {
      float bx = 16 + i * (bw + 6), bb = H - 34 - 11;
      rrect(bx, bb - hts[i], bw, hts[i], 3, i == dIdx ? hex(0xffb547) : WHITE, i == dIdx ? 255 : 89);
      char d[2] = {dl[i], 0};
      txt(d, bx + bw / 2, H - 34 - 5, T8, WHITE, 153, CENTER);
    }
  }
  if (c.prog) {
    bar(16, H - 40 - 6 - 17, 288, 6, std::min(1.f, S.streak / 14.f), WHITE, 56, WHITE);
    txt("Day " + std::to_string(S.streak), 16, H - 40 - 6, K9, WHITE, 179);
    txt("Day 14", 304, H - 40 - 6, K9, WHITE, 179, RIGHT);
  }
  txt("Turn or press next to skip · centre pauses · MENU closes", 160, H - 10 - 6, K9, WHITE, 140, CENTER);
}

// ---------------------------------------------------------------------------
// OVERLAYS
// ---------------------------------------------------------------------------
static Img snap, snapBlur;
static bool snapValid = false;
static uint32_t snapT = 0, ccOpenT = 0, sheetOpenT = 0, recOpenT = 0, celebOpenT = 0, toastShownT = 0;

static void drawCC() {
  const os::State &S = os::st();
  float in = clampf((NOW - ccOpenT) / 200.0f, 0, 1);
  blit(snapBlur, 0, 0, 0, 0, W, H);
  blend(0, 0, W, H, hex(0x08080c), 102);
  blit(snap, 0, 0, 0, 0, W, H, A(1 - in));
  if (in < 1) { blend(0, 0, W, H, hex(0x08080c), A(0.4f * in)); }
  struct Tl { const char *label; std::string sub; bool on; const char *ic; };
  std::string rem = "Off";
  if (S.sleepAt) rem = std::to_string(std::max(1, int((S.sleepAt - NOW + 59999) / 60000))) + " min";
  Tl tiles[8] = {
    {"Phone", S.phLink ? "Connected" : "Off", S.phLink, os::ic::phone},
    {"Hotspot", S.hot ? "For radio" : "Off", S.hot, os::ic::hot},
    {"Shuffle", S.shuf ? "On" : "Off", S.shuf, os::ic::shuf},
    {"Repeat", S.rep, S.rep != "Off", os::ic::rep},
    {"Sleep", rem, S.sleepAt != 0, os::ic::moon},
    {"Haptics", S.hapt, S.hapt != "Off", os::ic::hapt},
    {"Click", S.click ? "On" : "Off", S.click, os::ic::spk},
    {S.theme.c_str(), "Appearance", S.theme == "Light", S.theme == "Light" ? os::ic::sun : os::ic::moon},
  };
  float tw = (298 - 18) / 4.0f;
  for (int i = 0; i < 8; i++) {
    float x = 11 + (i % 4) * (tw + 6), y = 27 + (i / 4) * (62 + 6), w = tw, h = 62;
    bool sel = i == S.ccSel;
    if (sel) { x -= tw * 0.025f; y -= 62 * 0.025f; w *= 1.05f; h *= 1.05f; }
    rrect(x, y, w, h, 16, WHITE, tiles[i].on ? 235 : 33);
    glassEdge(x, y, w, h, 16, 89, 51);
    if (sel) rrectLine(x - 2, y - 2, w + 4, h + 4, 18, 2, WHITE, 242);
    RGB fg = tiles[i].on ? hex(0x111114) : WHITE;
    icon(tiles[i].ic, x + 9, y + 9, 17, 1.5f, fg);
    txt(tiles[i].label, x + 9, y + h - 18 - 6.5f, B11, fg, 255, LEFT, w - 14);
    txt(tiles[i].sub, x + 9, y + h - 6 - 6, S10, fg, 166, LEFT, w - 14);
  }
  bool adj = S.ccAdj;
  RGB fg = adj ? hex(0x111114) : WHITE;
  rrect(11, 165, 298, 34, 17, WHITE, adj ? 235 : 33);
  glassEdge(11, 165, 298, 34, 17, 77, 0);
  if (S.ccSel == 8) rrectLine(9, 163, 302, 38, 19, 2, WHITE, 242);
  icon(os::ic::speaker, 23, 175, 14, 1.5f, fg);
  bar(23 + 14 + 8, 179, 298 - 24 - 14 - 8 - 8 - 22, 6, S.vol / 100.f, adj ? BLACK : WHITE, adj ? 38 : 64, fg);
  txt(std::to_string(S.vol), 309 - 12, 182, B11, fg, 255, RIGHT);
  txt(adj ? "Turn to set volume · press when done" : "Battery 82% · about 14 h of music left", 160, 212 + 6,
      K9, WHITE, 153, CENTER);
}

static void drawSheet() {
  const os::State &S = os::st();
  const Theme &t = T();
  const data::Media &m = M[S.sheet.mid];
  float in = clampf((NOW - sheetOpenT) / 320.0f, 0, 1), e = ease(0.2f, 0.9f, 0.25f, 1, in);
  blend(0, 0, W, H, BLACK, A(0.3f * clampf((NOW - sheetOpenT) / 180.0f, 0, 1)));
  int n = int(S.sheet.items.size());
  float h = n * 25 + 56, x = 8, w = 304, y = H - 8 - h + 46 * (1 - e);
  int a = A(e);
  shadow(x, y, w, h, 20, 10, 30, 102 * a / 255);
  // frosted: blurred snapshot under the sheet
  blit(snapBlur, int(x), int(y), int(x), int(y), int(w), int(h), a, 20);
  rrect(x, y, w, h, 20, t.sheet, t.sheetA * a / 255);
  glassEdge(x, y, w, h, 20, 77 * a / 255, 56 * a / 255);
  drawArt(m.art, x + 12, y + 9, 30, 6, a);
  std::string title = m.kind == data::IDEA ? os::ideaTitle(m) : m.t;
  txt(title, x + 12 + 30 + 9, y + 9 + 8, B12, t.fg, a, LEFT, w - 63);
  txt(m.ar, x + 51, y + 9 + 23, S10, t.fg, a * 153 / 255, LEFT, w - 63);
  sheetPill.set(S.sheet.sel * 25.f, NOW, 240, 0.3f, 1.35f, 0.5f, 1);
  float ry = y + 48;
  pillShape(x + 6, ry + sheetPill.at(NOW), w - 12, 25, 13);
  for (int i = 0; i < n; i++) {
    const char *label = "", *icn = os::ic::next;
    switch (S.sheet.items[i]) {
      case os::SH_NEXT: label = "Play Next"; icn = os::ic::next; break;
      case os::SH_OTG: label = "Add to On-The-Go"; icn = os::ic::plus; break;
      case os::SH_LOVE: label = S.loved[S.sheet.mid] ? "Unlove" : "Love"; icn = os::ic::heart; break;
      case os::SH_ALBUM: label = "Go to Album"; icn = os::ic::album; break;
      case os::SH_ARTIST: label = "Go to Artist"; icn = os::ic::person; break;
      case os::SH_PLAYED: label = "Mark as Played"; icn = os::ic::check; break;
      case os::SH_AI: label = "Send to AI Chatbot"; icn = os::ic::spark; break;
      case os::SH_SYNC: label = "Sync with Phone"; icn = os::ic::sync; break;
      case os::SH_DEL: label = "Delete Idea"; icn = os::ic::trash; break;
    }
    float cy = ry + i * 25 + 12.5f;
    icon(icn, x + 6 + 10, cy - 7, 14, 1.5f, t.fg, a);
    txt(label, x + 6 + 10 + 14 + 9, cy, i == S.sheet.sel ? B12 : S12, t.fg, a);
  }
}

static void drawRec() {
  const os::State &S = os::st();
  float in = clampf((NOW - recOpenT) / 160.0f, 0, 1);
  blit(snapBlur, 0, 0, 0, 0, W, H);
  blend(0, 0, W, H, hex(0x180609), 168);
  if (in < 1) blit(snap, 0, 0, 0, 0, W, H, A(1 - in));
  std::string title = S.rec.todo ? "Recording a task" : (!S.rec.doc.empty() ? "Recording a note on " + S.rec.doc : "Recording idea");
  float tw = textWidth(title.c_str(), B12);
  float x0 = 160 - (tw + 11 + 8) / 2;
  float pulse = 0.55f + 0.45f * (0.5f + 0.5f * cosf((NOW % 1200) / 1200.0f * 2 * PI_F));
  disc(x0 + 5.5f, 34 + 8, 5.5f, hex(0xff3b30), A(pulse));
  txt(title, x0 + 11 + 8, 34 + 8, B12, WHITE);
  int secs = int((NOW - S.rec.t0) / 1000);
  txt(data::fmt(secs), 160, 56 + 27, L44, WHITE, 255, CENTER);
  uint8_t lv[30];
  os::pf().recLevels(lv, 30);
  float bw = (268 - 29 * 3) / 30.0f;
  for (int i = 0; i < 30; i++) {
    float h = 4 + lv[i] * (i % 5 == 0 ? 40 : 28) / 255.0f;
    rrect(26 + i * (bw + 3), 116 + 23 - h / 2, bw, h, 1.5f, hex(0xff6b6b), 255);
  }
  if (!S.rec.quote.empty()) {
    std::string q = "“" + S.rec.quote + "”";
    textWrap(q.c_str(), 24, 170, 272, 15.5f, 2, RI11, WHITE, 191, CENTER);
  }
  txt("Press ACTION to save · MENU discards", 160, H - 12 - 6, B11, WHITE, 179, CENTER);
}

static void drawCeleb() {
  const os::State &S = os::st();
  float t = (NOW - celebOpenT) / 1000.0f;
  blit(snapBlur, 0, 0, 0, 0, W, H);
  blend(0, 0, W, H, BLACK, 89);
  RGB rc = os::RING_C[S.celeb.r];
  // confetti burst
  for (int i = 0; i < 12; i++) {
    float dl = (i % 3) * 0.05f, p = clampf((t - dl) / 0.9f, 0, 1), e = ease(0.2f, 0.8f, 0.3f, 1, p);
    float ang = i * 30 * PI_F / 180;
    float dist = 70 * e;
    RGB c = i % 3 == 0 ? rc : (i % 3 == 1 ? WHITE : hex(0xffd166));
    disc(160 + sinf(ang) * dist, 92 - cosf(ang) * dist, 3, c, A(1 - p));
  }
  float pin = ease(0.3f, 1.3f, 0.5f, 1, clampf(t / 0.55f, 0, 1));
  float cw = 240, ch = 150, cx = 40, cy = 44;
  float sc = 0.85f + 0.15f * pin;
  float w = cw * sc, h = ch * sc, x = 160 - w / 2, y = cy + (ch - h) / 2;
  shadow(x, y, w, h, 22, 14, 30, 115);
  rrect(x, y, w, h, 22, hex(0x282830), 140);
  glassEdge(x, y, w, h, 22, 89, 64);
  (void)cx;
  int a = A(clampf(t / 0.3f, 0, 1));
  float rp = ease(0.4f, 0, 0.2f, 1, clampf(t / 0.9f, 0, 1));
  ring(160, y + 16 + 32, 26, 9, rc, 64 * a / 255);
  arc(160, y + 16 + 32, 26, 9, 0, 360 * rp, rc, a, true);
  txt(S.celeb.title, 160, y + 16 + 64 + 9 + 9, B16, WHITE, a, CENTER, w - 28);
  textWrap(S.celeb.sub.c_str(), x + 14, y + 16 + 64 + 9 + 19 + 4, w - 28, 15.5f, 2, S11, WHITE, a * 204 / 255, CENTER);
}

static void drawStatusBar() {
  const os::State &S = os::st();
  const os::Entry &e = os::topE();
  bool darkText = !S.cc && !S.rec.on && S.theme == "Light" && (e.k == os::K_LIST || e.k == os::K_READ);
  RGB fg = darkText ? hex(0x111114) : WHITE;
  std::string title = "Pocket";
  switch (e.k) {
    case os::K_LIST: title = os::listFor(e).title; break;
    case os::K_NOW: {
      const data::Media *m = os::curM();
      title = S.npMode == os::NP_LYRICS ? "Lyrics" : (m && m->kind == data::IDEA ? "Idea" : "Now Playing");
      break;
    }
    case os::K_PHONE: title = "Phone"; break;
    case os::K_RADIO: title = "Radio"; break;
    case os::K_READ: title = data::DOCS[S.rd.doc].shortName; break;
    case os::K_COVER: title = "Cover Flow"; break;
    case os::K_CLOCK: title = "Clock"; break;
    case os::K_SW: title = "Stopwatch"; break;
    case os::K_BRICK: title = "Brick · " + std::to_string(S.bk.lives) + (S.bk.lives == 1 ? " life" : " lives"); break;
    case os::K_TODAY: title = "Today"; break;
    case os::K_WEEK: title = "Your Week"; break;
    default: break;
  }
  if (S.cc) title = "Control Centre";
  if (S.rec.on) title = "Recording";
  std::string right = S.rec.on ? data::fmt(int((NOW - S.rec.t0) / 1000))
                               : ((e.k == os::K_BRICK && !S.cc) ? std::to_string(S.bk.score) : localHm());
  auto sh = [&](const std::string &s, float x, Align al, float maxW) {
    if (!darkText) text(s.c_str(), x, 12, B11, BLACK, 89, al, maxW);
    text(s.c_str(), x, 11, B11, fg, 255, al, maxW);
  };
  float x = W - 9;
  // battery
  x -= 22;
  rrectLine(x + 0.5f, 5.5f, 18, 10, 3, 1, fg, 115);
  rrect(x + 2, 7, 12.6f, 7, 1.6f, fg, 255);
  line(x + 20, 8.8f, x + 20, 12.2f, 1.4f, fg, 115);
  x -= 5;
  float rw = textWidth(right.c_str(), B11);
  sh(right, x, RIGHT, 0);
  x -= rw + 5;
  bool anyPlay = os::anyPlaying();
  if (anyPlay) { x -= 8; icon("M1 .8v7.4L7.2 4.5z", x, 6.5f, 8, 0, fg, 255, 8, true); x -= 5; }
  else if (os::curM()) { x -= 8; icon("M1.2 1h1.8v7H1.2z M5 1h1.8v7H5z", x, 6.5f, 8, 0, fg, 255, 8, true); x -= 5; }
  if (S.phLink) { x -= 10; icon(os::ic::phone, x, 6, 10, 1.8f, fg, 217); x -= 5; }
  if (S.hold) { x -= 10; icon(os::ic::lock, x, 6, 10, 2, hex(0xff9f0a)); x -= 5; }
  if (S.rec.on) { x -= 7; disc(x + 3.5f, 11, 3.5f, hex(0xff3b30), 255); x -= 5; }
  sh(title, 11, LEFT, x - 11);
}

static void drawToast() {
  const os::State &S = os::st();
  if (!S.toast.on) return;
  if (S.toastT != toastShownT) toastShownT = S.toastT;
  float p = clampf((NOW - S.toastT) / 260.0f, 0, 1), e = ease(0.3f, 1.4f, 0.5f, 1, p);
  float tw = textWidth(S.toast.t.c_str(), B11);
  float w = tw + 12 + 6 + 24, h = 26;
  float sc = 0.86f + 0.14f * e;
  float ww = w * sc, hh = h * sc, x = 160 - ww / 2, y = 30 + (h - hh) / 2;
  if (x < 4) { x = 4; ww = 312; }
  shadow(x, y, ww, hh, 16, 6, 16, 77);
  frost(x, y, ww, hh, 13, 8, hex(0x28282e), 158, 1.6f);
  glassEdge(x, y, ww, hh, 13, 77, 56);
  int a = A(p * 1.5f);
  float cx = x + 12;
  if (S.toast.ic) { icon(S.toast.ic, cx, y + hh / 2 - 6, 12, 1.7f, WHITE, a); cx += 12 + 6; }
  txt(S.toast.t, cx, y + hh / 2, B11, WHITE, a, LEFT, x + ww - 12 - cx);
}

static void drawLetter() {
  const os::State &S = os::st();
  if (!S.letter || NOW - S.letterT >= 700 || os::topE().k != os::K_LIST) return;
  frost(125, 94, 70, 70, 20, 8, hex(0x282830), 128, 1.6f);
  glassEdge(125, 94, 70, 70, 20, 77, 64);
  char s[2] = {S.letter, 0};
  txt(s, 160, 129, W38, WHITE, 255, CENTER);
}

static void drawBoot(uint32_t t) {
  fill(0, 0, W, H, BLACK);
  float cy = 103.5f;
  ring(160, cy, 34, 3, WHITE, 36);
  float p = ease(0.4f, 0, 0.2f, 1, clampf((t - 150) / 1300.0f, 0, 1));
  if (t > 150) arc(160, cy, 34, 3, 0, 360 * p, WHITE, 255, true);
  disc(160, cy, 13, WHITE, 41);
  float f = clampf((t - 600) / 800.0f, 0, 1);
  txt("Mavrik Pocket", 160, 165, B16, WHITE, A(f), CENTER, 0, 0.3f);
}

// ---------------------------------------------------------------------------
// frame
// ---------------------------------------------------------------------------
static void drawContent() {
  switch (os::topE().k) {
    case os::K_HOME: drawHome(); break;
    case os::K_LIST: drawList(); break;
    case os::K_NOW: drawNow(); break;
    case os::K_PHONE: drawPhone(); break;
    case os::K_RADIO: drawRadio(); break;
    case os::K_READ: drawRead(); break;
    case os::K_COVER: drawCover(); break;
    case os::K_CLOCK: drawClock(); break;
    case os::K_SW: drawSW(); break;
    case os::K_BRICK: drawBrick(); break;
    case os::K_TODAY: drawToday(); break;
    case os::K_WEEK: drawWeek(); break;
  }
}

bool wantsFast(uint32_t now) {
  const os::State &S = os::st();
  if (S.boot || S.rec.on || S.sw.run) return true;
  if (S.celeb.on && now - S.celebT < 2800) return true;
  if (now - os::lastInput() < 1500 || now - S.navT < 400) return true;
  if (S.toast.on && now - S.toastT < 400) return true;
  os::K k = os::topE().k;
  if (k == os::K_BRICK && S.bk.inited && !S.bk.stuck && !S.bk.paused) return true;
  if (k == os::K_WEEK && !S.wk.paused) return true;
  if (k == os::K_READ && S.rd.speed && S.rd.run) return true;
  if (k == os::K_HOME && now - homeSwitchT < 500) return true;
  if (k == os::K_NOW && S.npMode == os::NP_LYRICS) return lyrY.busy(now);
  return false;
}

void begin() {
  thumbs.reserve(64);
  backs.reserve(8);
  fulls.reserve(8);
  HL.reserve(12);
}

// While the boot animation plays, build the Home previews one per frame.
static void warmUp() {
  static const char *pvs[] = {"today", "music", "phone", "todo", "ideas", "reading", "extras", "settings", "now"};
  for (const char *pv : pvs) {
    std::string k = std::string(pv) + ":" + std::to_string(std::string(pv) == "music" ? -1 : previewArt(pv));
    bool have = false;
    for (const HomeLayer &l : HL) if (l.key == k) have = true;
    if (!have) { homeLayer(pv); return; }
  }
}

bool render(uint32_t now) {
  NOW = now;
  const os::State &S = os::st();
  noClip();
  if (S.boot) { warmUp(); drawBoot(now - os::bootStart()); return true; }
  static bool wasSleep = false;
  if (S.sleep) {
    if (wasSleep) return false;
    wasSleep = true;
    fill(0, 0, W, H, BLACK);
    return true;
  }
  wasSleep = false;
  static bool ccOn = false, sheetOn = false, recOn = false, celebOn = false;
  bool celeb = S.celeb.on && now - S.celebT < 2800;
  if (S.cc && !ccOn) ccOpenT = now;
  if (S.sheet.on && !sheetOn) sheetOpenT = now;
  if (S.rec.on && !recOn) recOpenT = now;
  if (celeb && !celebOn) celebOpenT = now;
  ccOn = S.cc; sheetOn = S.sheet.on; recOn = S.rec.on; celebOn = celeb;
  bool overlay = S.cc || S.sheet.on || S.rec.on || celeb;
  if (overlay) {
    if (!snapValid || now - snapT > 1000) {
      drawContent();
      imgFromScreen(snap, 0, 0, W, H);
      imgAlloc(snapBlur, W, H);
      memcpy(snapBlur.px, snap.px, size_t(W) * H * 2);
      imgBlur(snapBlur, 9);
      imgAdjust(snapBlur, 1.5f, 1);
      snapValid = true; snapT = now;
    }
    blit(snap, 0, 0, 0, 0, W, H);
    if (S.rec.on) drawRec();
    else if (celeb) drawCeleb();
    else if (S.cc) drawCC();
    else if (S.sheet.on) drawSheet();
  } else {
    snapValid = false;
    drawContent();
    uint32_t el = now - S.navT;
    if (el < 320 && S.navN > 0) {
      float p = ease(0.2f, 0.8f, 0.2f, 1, el / 320.0f);
      int dx = int(roundf((S.navPop ? -26 : 26) * (1 - p)));
      shiftFade(dx, A(p));
    }
  }
  drawStatusBar();
  drawLetter();
  drawToast();
  return true;
}

}  // namespace ui
