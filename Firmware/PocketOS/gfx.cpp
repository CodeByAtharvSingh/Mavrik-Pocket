#include "gfx.h"
#include "fonts_data.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifdef ARDUINO
#include <esp_heap_caps.h>
static void *bigAlloc(size_t n) {
  void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  return p ? p : malloc(n);
}
#else
static void *bigAlloc(size_t n) { return malloc(n); }
#endif

namespace gfx {

static uint16_t *g_fb = nullptr;
static bool g_swap = true;
static int cx0 = 0, cy0 = 0, cx1 = W, cy1 = H;

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }

static inline uint16_t to565(RGB c) { return uint16_t(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3)); }
static inline RGB from565(uint16_t v) {
  RGB c;
  c.r = uint8_t((v >> 8) & 0xF8); c.r |= c.r >> 5;
  c.g = uint8_t((v >> 3) & 0xFC); c.g |= c.g >> 6;
  c.b = uint8_t((v << 3) & 0xF8); c.b |= c.b >> 5;
  return c;
}
static inline uint16_t swp(uint16_t v) { return uint16_t((v >> 8) | (v << 8)); }
static inline uint16_t packFb(RGB c) { uint16_t v = to565(c); return g_swap ? swp(v) : v; }
static inline RGB unpackFb(uint16_t v) { return from565(g_swap ? swp(v) : v); }

RGB mix(RGB a, RGB b, int t) {
  return RGB{uint8_t(a.r + ((int(b.r) - a.r) * t) / 255), uint8_t(a.g + ((int(b.g) - a.g) * t) / 255),
             uint8_t(a.b + ((int(b.b) - a.b) * t) / 255)};
}

void begin(uint16_t *buffer, bool swapBytes) {
  g_fb = buffer;
  g_swap = swapBytes;
  noClip();
}
uint16_t *buffer() { return g_fb; }

void clip(int x, int y, int w, int h) {
  cx0 = clampi(x, 0, W); cy0 = clampi(y, 0, H);
  cx1 = clampi(x + w, 0, W); cy1 = clampi(y + h, 0, H);
}
void noClip() { cx0 = 0; cy0 = 0; cx1 = W; cy1 = H; }

RGB get(int x, int y) {
  if (x < 0 || y < 0 || x >= W || y >= H) return BLACK;
  return unpackFb(g_fb[y * W + x]);
}
void put(int x, int y, RGB c) {
  if (x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return;
  g_fb[y * W + x] = packFb(c);
}
void blendPx(int x, int y, RGB c, int a) {
  if (a <= 0 || x < cx0 || y < cy0 || x >= cx1 || y >= cy1) return;
  uint16_t &d = g_fb[y * W + x];
  if (a >= 255) { d = packFb(c); return; }
  d = packFb(mix(unpackFb(d), c, a));
}

// ---------------------------------------------------------------------------
// shapes
// ---------------------------------------------------------------------------
void fill(int x, int y, int w, int h, RGB c) {
  int xa = clampi(x, cx0, cx1), xb = clampi(x + w, cx0, cx1);
  int ya = clampi(y, cy0, cy1), yb = clampi(y + h, cy0, cy1);
  uint16_t v = packFb(c);
  for (int j = ya; j < yb; j++) {
    uint16_t *row = g_fb + j * W;
    for (int i = xa; i < xb; i++) row[i] = v;
  }
}

void blend(int x, int y, int w, int h, RGB c, int a) {
  if (a <= 0) return;
  if (a >= 255) { fill(x, y, w, h, c); return; }
  int xa = clampi(x, cx0, cx1), xb = clampi(x + w, cx0, cx1);
  int ya = clampi(y, cy0, cy1), yb = clampi(y + h, cy0, cy1);
  for (int j = ya; j < yb; j++) {
    uint16_t *row = g_fb + j * W;
    for (int i = xa; i < xb; i++) row[i] = packFb(mix(unpackFb(row[i]), c, a));
  }
}

// Signed distance from a point to a rounded box centred at the origin.
static inline float sdRound(float px, float py, float hw, float hh, float r) {
  float qx = fabsf(px) - (hw - r), qy = fabsf(py) - (hh - r);
  float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
  float inside = qx > qy ? qx : qy;
  if (inside > 0) inside = 0;
  return sqrtf(ox * ox + oy * oy) + inside - r;
}

// True when a pixel centre is at least ~1 px inside a rounded box (no anti-aliasing needed).
static inline bool deepIn(float px, float py, float x, float y, float w, float h, float r) {
  return (px > x + 1.5f && px < x + w - 1.5f && py > y + r + 1.5f && py < y + h - r - 1.5f) ||
         (px > x + r + 1.5f && px < x + w - r - 1.5f && py > y + 1.5f && py < y + h - 1.5f);
}

template <typename F>
static void shapeLoop(float x, float y, float w, float h, float grow, F fn) {
  int xa = clampi(int(floorf(x - grow)), cx0, cx1), xb = clampi(int(ceilf(x + w + grow)), cx0, cx1);
  int ya = clampi(int(floorf(y - grow)), cy0, cy1), yb = clampi(int(ceilf(y + h + grow)), cy0, cy1);
  for (int j = ya; j < yb; j++)
    for (int i = xa; i < xb; i++) fn(i, j, i + 0.5f, j + 0.5f);
}

void rrect(float x, float y, float w, float h, float r, RGB c, int a) {
  if (w <= 0 || h <= 0 || a <= 0) return;
  float hw = w / 2, hh = h / 2, mx = x + hw, my = y + hh;
  r = clampf(r, 0, hw < hh ? hw : hh);
  shapeLoop(x, y, w, h, 1, [&](int i, int j, float px, float py) {
    if (deepIn(px, py, x, y, w, h, r)) { blendPx(i, j, c, a); return; }
    float d = sdRound(px - mx, py - my, hw, hh, r);
    float cov = clampf(0.5f - d, 0, 1);
    if (cov > 0) blendPx(i, j, c, int(a * cov + 0.5f));
  });
}

void rrectV(float x, float y, float w, float h, float r, RGB top, RGB bottom, int a) {
  if (w <= 0 || h <= 0 || a <= 0) return;
  float hw = w / 2, hh = h / 2, mx = x + hw, my = y + hh;
  r = clampf(r, 0, hw < hh ? hw : hh);
  shapeLoop(x, y, w, h, 1, [&](int i, int j, float px, float py) {
    float d = sdRound(px - mx, py - my, hw, hh, r);
    float cov = clampf(0.5f - d, 0, 1);
    if (cov <= 0) return;
    RGB c = mix(top, bottom, clampi(int(255 * (py - y) / h), 0, 255));
    blendPx(i, j, c, int(a * cov + 0.5f));
  });
}

void rrectLine(float x, float y, float w, float h, float r, float lw, RGB c, int a) {
  if (w <= 0 || h <= 0 || a <= 0) return;
  float hw = w / 2, hh = h / 2, mx = x + hw, my = y + hh;
  r = clampf(r, 0, hw < hh ? hw : hh);
  shapeLoop(x, y, w, h, 1, [&](int i, int j, float px, float py) {
    if (deepIn(px, py, x + lw, y + lw, w - 2 * lw, h - 2 * lw, r)) return;
    float d = sdRound(px - mx, py - my, hw, hh, r);
    float cov = clampf(0.5f - d, 0, 1) - clampf(0.5f - (d + lw), 0, 1);
    if (cov > 0) blendPx(i, j, c, int(a * cov + 0.5f));
  });
}

void glassEdge(float x, float y, float w, float h, float r, int topA, int ringA) {
  if (w <= 0 || h <= 0) return;
  float hw = w / 2, hh = h / 2, mx = x + hw, my = y + hh;
  r = clampf(r, 0, hw < hh ? hw : hh);
  shapeLoop(x, y, w, h, 1, [&](int i, int j, float px, float py) {
    if (py > y + r + 3 && deepIn(px, py, x + 1, y + 1, w - 2, h - 2, r)) return;
    float d = sdRound(px - mx, py - my, hw, hh, r);
    float in = clampf(0.5f - d, 0, 1);
    if (in <= 0) return;
    float a = 0;
    if (ringA > 0) a += ringA * 0.6f * (in - clampf(0.5f - (d + 0.8f), 0, 1));
    if (topA > 0 && py < y + r + 3) {
      float above = clampf(0.5f - sdRound(px - mx, py - 1 - my, hw, hh, r), 0, 1);
      a += topA * in * (1 - above);
    }
    if (a > 0) blendPx(i, j, WHITE, clampi(int(a + 0.5f), 0, 255));
  });
}

void shadow(float x, float y, float w, float h, float r, float dy, float blur, int a) {
  if (a <= 0) return;
  float hw = w / 2, hh = h / 2, mx = x + hw, my = y + hh;
  r = clampf(r, 0, hw < hh ? hw : hh);
  float s = blur * 0.5f + 0.5f;
  shapeLoop(x, y + dy, w, h, blur + 1, [&](int i, int j, float px, float py) {
    if (deepIn(px, py, x, y, w, h, r)) return;
    float self = clampf(0.5f - sdRound(px - mx, py - my, hw, hh, r), 0, 1);
    if (self >= 1) return;
    float d = sdRound(px - mx, py - my - dy, hw, hh, r);
    float t = clampf((d + s) / (2 * s), 0, 1);
    float f = 1 - t * t * (3 - 2 * t);
    float av = a * f * (1 - self);
    if (av > 0.5f) blendPx(i, j, BLACK, int(av));
  });
}

void disc(float cx, float cy, float r, RGB c, int a) {
  if (r <= 0 || a <= 0) return;
  shapeLoop(cx - r, cy - r, 2 * r, 2 * r, 1, [&](int i, int j, float px, float py) {
    float d = sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy)) - r;
    float cov = clampf(0.5f - d, 0, 1);
    if (cov > 0) blendPx(i, j, c, int(a * cov + 0.5f));
  });
}

void ring(float cx, float cy, float r, float lw, RGB c, int a) {
  float ro = r + lw / 2;
  shapeLoop(cx - ro, cy - ro, 2 * ro, 2 * ro, 1, [&](int i, int j, float px, float py) {
    float d = fabsf(sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy)) - r) - lw / 2;
    float cov = clampf(0.5f - d, 0, 1);
    if (cov > 0) blendPx(i, j, c, int(a * cov + 0.5f));
  });
}

void arc(float cx, float cy, float r, float lw, float a0, float sweep, RGB c, int a, bool roundCaps) {
  if (sweep <= 0.01f || a <= 0) return;
  if (sweep >= 360) { ring(cx, cy, r, lw, c, a); return; }
  const float DEG = 3.14159265f / 180.f;
  float s0 = a0 * DEG, s1 = (a0 + sweep) * DEG;
  float e0x = cx + r * sinf(s0), e0y = cy - r * cosf(s0);
  float e1x = cx + r * sinf(s1), e1y = cy - r * cosf(s1);
  float ro = r + lw / 2, hl = lw / 2;
  float sw = sweep * DEG;
  shapeLoop(cx - ro, cy - ro, 2 * ro, 2 * ro, 1, [&](int i, int j, float px, float py) {
    float dx = px - cx, dy = py - cy;
    float dist = sqrtf(dx * dx + dy * dy);
    float band = clampf(0.5f - (fabsf(dist - r) - hl), 0, 1);
    float cov = 0;
    if (band > 0) {
      float ang = atan2f(dx, -dy) - s0;
      while (ang < 0) ang += 2 * 3.14159265f;
      while (ang >= 2 * 3.14159265f) ang -= 2 * 3.14159265f;
      if (ang <= sw) {
        float edge = fminf(ang, sw - ang) * dist;
        cov = band * (roundCaps ? 1 : clampf(edge + 0.5f, 0, 1));
      }
    }
    if (roundCaps) {
      float d0 = sqrtf((px - e0x) * (px - e0x) + (py - e0y) * (py - e0y)) - hl;
      float d1 = sqrtf((px - e1x) * (px - e1x) + (py - e1y) * (py - e1y)) - hl;
      cov = fmaxf(cov, fmaxf(clampf(0.5f - d0, 0, 1), clampf(0.5f - d1, 0, 1)));
    }
    if (cov > 0) blendPx(i, j, c, int(a * cov + 0.5f));
  });
}

static inline float segDist(float px, float py, float x0, float y0, float x1, float y1) {
  float vx = x1 - x0, vy = y1 - y0, wx = px - x0, wy = py - y0;
  float l2 = vx * vx + vy * vy;
  float t = l2 > 0 ? clampf((wx * vx + wy * vy) / l2, 0, 1) : 0;
  float dx = wx - t * vx, dy = wy - t * vy;
  return sqrtf(dx * dx + dy * dy);
}

void line(float x0, float y0, float x1, float y1, float lw, RGB c, int a) {
  float hl = lw / 2;
  float xa = fminf(x0, x1), ya = fminf(y0, y1);
  shapeLoop(xa, ya, fabsf(x1 - x0), fabsf(y1 - y0), hl + 1, [&](int i, int j, float px, float py) {
    float cov = clampf(0.5f - (segDist(px, py, x0, y0, x1, y1) - hl), 0, 1);
    if (cov > 0) blendPx(i, j, c, int(a * cov + 0.5f));
  });
}

void vgrad(int x, int y, int w, int h, RGB top, int topA, RGB bottom, int bottomA) {
  for (int j = 0; j < h; j++) {
    int t = h > 1 ? j * 255 / (h - 1) : 0;
    RGB c = mix(top, bottom, t);
    int a = topA + ((bottomA - topA) * t) / 255;
    blend(x, y + j, w, 1, c, a);
  }
}

// ---------------------------------------------------------------------------
// blur and colour adjustments
// ---------------------------------------------------------------------------
static void boxLine(uint8_t *r, uint8_t *g, uint8_t *b, int n, int rad, uint8_t *tr, uint8_t *tg, uint8_t *tb) {
  int sr = 0, sg = 0, sb = 0, cnt = 0;
  for (int k = -rad; k <= rad; k++) {
    int q = clampi(k, 0, n - 1);
    sr += r[q]; sg += g[q]; sb += b[q]; cnt++;
  }
  for (int i = 0; i < n; i++) {
    tr[i] = uint8_t(sr / cnt); tg[i] = uint8_t(sg / cnt); tb[i] = uint8_t(sb / cnt);
    int out = clampi(i - rad, 0, n - 1), in = clampi(i + rad + 1, 0, n - 1);
    sr += r[in] - r[out]; sg += g[in] - g[out]; sb += b[in] - b[out];
  }
}

template <typename RD, typename WR>
static void blurGeneric(int w, int h, int rad, RD rd, WR wr) {
  if (rad < 1 || w < 2 || h < 2) return;
  int n = w > h ? w : h;
  uint8_t *buf = (uint8_t *)malloc(n * 6);
  if (!buf) return;
  uint8_t *r = buf, *g = buf + n, *b = buf + 2 * n, *tr = buf + 3 * n, *tg = buf + 4 * n, *tb = buf + 5 * n;
  for (int pass = 0; pass < 2; pass++) {
    for (int j = 0; j < h; j++) {
      for (int i = 0; i < w; i++) { RGB c = rd(i, j); r[i] = c.r; g[i] = c.g; b[i] = c.b; }
      boxLine(r, g, b, w, rad, tr, tg, tb);
      for (int i = 0; i < w; i++) wr(i, j, RGB{tr[i], tg[i], tb[i]});
    }
    for (int i = 0; i < w; i++) {
      for (int j = 0; j < h; j++) { RGB c = rd(i, j); r[j] = c.r; g[j] = c.g; b[j] = c.b; }
      boxLine(r, g, b, h, rad, tr, tg, tb);
      for (int j = 0; j < h; j++) wr(i, j, RGB{tr[j], tg[j], tb[j]});
    }
  }
  free(buf);
}

void blurRect(int x, int y, int w, int h, int radius) {
  int xa = clampi(x, 0, W), xb = clampi(x + w, 0, W), ya = clampi(y, 0, H), yb = clampi(y + h, 0, H);
  blurGeneric(xb - xa, yb - ya, radius, [&](int i, int j) { return unpackFb(g_fb[(ya + j) * W + xa + i]); },
              [&](int i, int j, RGB c) { g_fb[(ya + j) * W + xa + i] = packFb(c); });
}

static inline RGB adjustPx(RGB c, float s, float br) {
  float L = 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b;
  float r = (L + (c.r - L) * s) * br, g = (L + (c.g - L) * s) * br, b = (L + (c.b - L) * s) * br;
  return RGB{uint8_t(clampf(r, 0, 255)), uint8_t(clampf(g, 0, 255)), uint8_t(clampf(b, 0, 255))};
}

void adjust(int x, int y, int w, int h, float saturate, float bright) {
  int xa = clampi(x, cx0, cx1), xb = clampi(x + w, cx0, cx1), ya = clampi(y, cy0, cy1), yb = clampi(y + h, cy0, cy1);
  for (int j = ya; j < yb; j++)
    for (int i = xa; i < xb; i++) {
      uint16_t &d = g_fb[j * W + i];
      d = packFb(adjustPx(unpackFb(d), saturate, bright));
    }
}

void shiftFade(int dx, int a) {
  if (dx > 0) {
    for (int j = 0; j < H; j++) {
      uint16_t *row = g_fb + j * W;
      memmove(row + dx, row, (W - dx) * 2);
      for (int i = 0; i < dx; i++) row[i] = 0;
    }
  } else if (dx < 0) {
    int k = -dx;
    for (int j = 0; j < H; j++) {
      uint16_t *row = g_fb + j * W;
      memmove(row, row + k, (W - k) * 2);
      for (int i = W - k; i < W; i++) row[i] = 0;
    }
  }
  if (a < 255) {
    for (int i = 0; i < W * H; i++) {
      RGB c = unpackFb(g_fb[i]);
      g_fb[i] = packFb(RGB{uint8_t(c.r * a / 255), uint8_t(c.g * a / 255), uint8_t(c.b * a / 255)});
    }
  }
}

// ---------------------------------------------------------------------------
// images
// ---------------------------------------------------------------------------
bool imgAlloc(Img &im, int w, int h) {
  if (im.px && im.w == w && im.h == h) return true;
  imgFree(im);
  im.px = (uint16_t *)bigAlloc(size_t(w) * h * 2);
  if (!im.px) return false;
  im.w = w; im.h = h;
  return true;
}
void imgFree(Img &im) {
  if (im.px) free(im.px);
  im.px = nullptr; im.w = im.h = 0;
}
void imgFromScreen(Img &im, int x, int y, int w, int h) {
  if (!imgAlloc(im, w, h)) return;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) im.px[j * w + i] = to565(get(x + i, y + j));
}
void imgBlur(Img &im, int radius) {
  if (!im.px) return;
  blurGeneric(im.w, im.h, radius, [&](int i, int j) { return from565(im.px[j * im.w + i]); },
              [&](int i, int j, RGB c) { im.px[j * im.w + i] = to565(c); });
}
void imgAdjust(Img &im, float saturate, float bright) {
  if (!im.px) return;
  for (int i = 0; i < im.w * im.h; i++) im.px[i] = to565(adjustPx(from565(im.px[i]), saturate, bright));
}

static inline float cornerCov(float px, float py, float x, float y, float w, float h, float r) {
  if (r <= 0) return 1;
  return clampf(0.5f - sdRound(px - x - w / 2, py - y - h / 2, w / 2, h / 2, r), 0, 1);
}

void blit(const Img &im, int sx, int sy, int dx, int dy, int w, int h, int a, float r) {
  if (!im.px || a <= 0) return;
  for (int j = 0; j < h; j++) {
    int y = dy + j, iy = sy + j;
    if (y < cy0 || y >= cy1 || iy < 0 || iy >= im.h) continue;
    for (int i = 0; i < w; i++) {
      int x = dx + i, ix = sx + i;
      if (x < cx0 || x >= cx1 || ix < 0 || ix >= im.w) continue;
      float cov = (r > 0 && !deepIn(x + 0.5f, y + 0.5f, dx, dy, w, h, r)) ? cornerCov(x + 0.5f, y + 0.5f, dx, dy, w, h, r) : 1;
      if (cov <= 0) continue;
      int aa = int(a * cov + 0.5f);
      RGB c = from565(im.px[iy * im.w + ix]);
      if (aa >= 255) g_fb[y * W + x] = packFb(c);
      else blendPx(x, y, c, aa);
    }
  }
}

void blitScaled(const Img &im, float dx, float dy, float dw, float dh, int a, float r) {
  if (!im.px || a <= 0 || dw <= 0 || dh <= 0) return;
  float sx = im.w / dw, sy = im.h / dh;
  shapeLoop(dx, dy, dw, dh, 0, [&](int i, int j, float px, float py) {
    float cov = cornerCov(px, py, dx, dy, dw, dh, r);
    if (px < dx || py < dy || px > dx + dw || py > dy + dh) cov = 0;
    if (cov <= 0) return;
    float u = (px - dx) * sx - 0.5f, v = (py - dy) * sy - 0.5f;
    int u0 = int(floorf(u)), v0 = int(floorf(v));
    float fu = u - u0, fv = v - v0;
    int ua = clampi(u0, 0, im.w - 1), ub = clampi(u0 + 1, 0, im.w - 1);
    int va = clampi(v0, 0, im.h - 1), vb = clampi(v0 + 1, 0, im.h - 1);
    RGB c00 = from565(im.px[va * im.w + ua]), c10 = from565(im.px[va * im.w + ub]);
    RGB c01 = from565(im.px[vb * im.w + ua]), c11 = from565(im.px[vb * im.w + ub]);
    auto lerp = [&](uint8_t p, uint8_t q, uint8_t s, uint8_t t) {
      float top = p + (q - p) * fu, bot = s + (t - s) * fu;
      return uint8_t(clampf(top + (bot - top) * fv, 0, 255));
    };
    RGB c{lerp(c00.r, c10.r, c01.r, c11.r), lerp(c00.g, c10.g, c01.g, c11.g), lerp(c00.b, c10.b, c01.b, c11.b)};
    blendPx(i, j, c, int(a * cov + 0.5f));
  });
}

// ---------------------------------------------------------------------------
// text
// ---------------------------------------------------------------------------
static const FontData &FD(Font f) { return FONT_TABLE[f < FONT_COUNT ? f : S13]; }
float fontSize(Font f) { return FD(f).size; }

static uint32_t nextCp(const char *&s) {
  const uint8_t *p = (const uint8_t *)s;
  uint32_t c = *p;
  if (c < 0x80) { s += 1; return c; }
  if ((c & 0xE0) == 0xC0 && p[1]) { s += 2; return ((c & 0x1F) << 6) | (p[1] & 0x3F); }
  if ((c & 0xF0) == 0xE0 && p[1] && p[2]) {
    s += 3;
    return ((c & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F);
  }
  s += 1;
  return '?';
}

static const Glyph *findGlyph(const FontData &fd, uint32_t cp) {
  if (cp >= 32 && cp < 127 && fd.n > cp - 32 && fd.g[cp - 32].cp == cp) return &fd.g[cp - 32];
  int lo = 0, hi = fd.n - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    if (fd.g[m].cp == cp) return &fd.g[m];
    if (fd.g[m].cp < cp) lo = m + 1; else hi = m - 1;
  }
  return nullptr;
}

static uint32_t mapCp(const FontData &fd, uint32_t cp, bool upper) {
  if (upper && cp >= 'a' && cp <= 'z') cp -= 32;
  if (findGlyph(fd, cp)) return cp;
  if (cp >= 'a' && cp <= 'z' && findGlyph(fd, cp - 32)) return cp - 32;
  switch (cp) {
    case 0x2019: case 0x2018: return '\'';
    case 0x201C: case 0x201D: return '"';
    case 0x2014: case 0x2013: case 0x2212: return '-';
    case 0x00B7: case 0x2022: return '.';
    case 0x00E1: return 'a';
    case 0x00E9: return 'e';
    default: return '?';
  }
}

static float advanceOf(const FontData &fd, uint32_t cp) {
  const Glyph *g = findGlyph(fd, cp);
  return g ? g->adv16 / 16.0f : fd.size * 0.5f;
}

float textWidth(const char *s, Font f, float track) {
  const FontData &fd = FD(f);
  float w = 0;
  int n = 0;
  while (*s) { w += advanceOf(fd, mapCp(fd, nextCp(s), false)); n++; }
  if (n > 1) w += track * (n - 1);
  return w;
}

static void drawGlyph(const FontData &fd, const Glyph *g, int x, int y, RGB c, int a) {
  const uint8_t *bits = fd.bits + g->off;
  int idx = 0;
  for (int j = 0; j < g->h; j++) {
    int py = y + g->oy + j;
    for (int i = 0; i < g->w; i++, idx++) {
      uint8_t b = bits[idx >> 1];
      int v = (idx & 1) ? (b & 15) : (b >> 4);
      if (!v) continue;
      int px = x + g->ox + i;
      if (px < cx0 || px >= cx1 || py < cy0 || py >= cy1) continue;
      blendPx(px, py, c, (v * 17 * a) / 255);
    }
  }
}

float text(const char *s, float x, float cy, Font f, RGB c, int a, Align al, float maxW, float track, bool upper) {
  if (!s || !*s || a <= 0) return 0;
  const FontData &fd = FD(f);
  // Collect code points, with an ellipsis if it doesn't fit.
  uint32_t cps[160];
  int n = 0;
  const char *p = s;
  while (*p && n < 159) cps[n++] = mapCp(fd, nextCp(p), upper);
  float w = 0;
  for (int i = 0; i < n; i++) w += advanceOf(fd, cps[i]) + (i ? track : 0);
  if (maxW > 0 && w > maxW) {
    uint32_t ell = findGlyph(fd, 0x2026) ? 0x2026 : '.';
    float ew = advanceOf(fd, ell) * (ell == '.' ? 3 : 1);
    while (n > 0 && w + ew > maxW) {
      w -= advanceOf(fd, cps[n - 1]) + (n > 1 ? track : 0);
      n--;
    }
    while (n > 0 && cps[n - 1] == ' ') { w -= advanceOf(fd, ' ') + track; n--; }
    if (ell == '.') { cps[n++] = '.'; cps[n++] = '.'; cps[n++] = '.'; }
    else cps[n++] = ell;
    w += ew;
  }
  float pen = al == CENTER ? x - w / 2 : (al == RIGHT ? x - w : x);
  float top = cy - (fd.asc + fd.desc) / 2.0f;
  int ty = int(floorf(top + 0.5f));
  for (int i = 0; i < n; i++) {
    const Glyph *g = findGlyph(fd, cps[i]);
    if (g) drawGlyph(fd, g, int(floorf(pen + 0.5f)), ty, c, a);
    pen += (g ? g->adv16 / 16.0f : fd.size * 0.5f) + track;
  }
  return w;
}

int textWrap(const char *s, float x, float top, float w, float lineH, int maxLines, Font f, RGB c, int a, Align al) {
  char line[160];
  const char *p = s;
  int lines = 0;
  while (*p && lines < maxLines) {
    while (*p == ' ') p++;
    int len = 0, lastSpace = -1;
    const char *q = p;
    while (*q && len < 158) {
      line[len] = *q;
      line[len + 1] = 0;
      if (*q == ' ') lastSpace = len;
      if (textWidth(line, f) > w && len > 0) {
        if (lastSpace > 0) { len = lastSpace; q = p + lastSpace; }
        break;
      }
      len++; q++;
    }
    line[len] = 0;
    bool last = (lines == maxLines - 1);
    const char *rest = q;
    if (last && *rest) {
      // Put the rest on this line and let text() add the ellipsis.
      int l2 = len;
      const char *r = rest;
      while (*r && l2 < 158) line[l2++] = *r++;
      line[l2] = 0;
    }
    float cy = top + lines * lineH + lineH / 2;
    float ax = al == CENTER ? x + w / 2 : (al == RIGHT ? x + w : x);
    text(line, ax, cy, f, c, a, al, w);
    lines++;
    p = rest;
  }
  return lines;
}

// ---------------------------------------------------------------------------
// icons: a small SVG path reader that strokes or fills into a coverage mask
// ---------------------------------------------------------------------------
namespace {
struct Pt { float x, y; };
struct PathBuf {
  Pt pts[400];
  uint16_t start[40];
  uint16_t count[40];
  bool closed[40];
  int np = 0, ns = 0;
  void move(float x, float y) {
    if (ns >= 40 || np >= 400) return;
    start[ns] = uint16_t(np); count[ns] = 0; closed[ns] = false; ns++;
    add(x, y);
  }
  void add(float x, float y) {
    if (!ns || np >= 400) return;
    pts[np++] = Pt{x, y};
    count[ns - 1]++;
  }
};

const char *skipSep(const char *p) {
  while (*p == ' ' || *p == ',' || *p == '\n' || *p == '\t') p++;
  return p;
}
bool isNumStart(char c) { return (c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.'; }
const char *num(const char *p, float &out) {
  p = skipSep(p);
  const char *q = p;
  if (*q == '-' || *q == '+') q++;
  bool dot = false;
  while ((*q >= '0' && *q <= '9') || (*q == '.' && !dot)) { if (*q == '.') dot = true; q++; }
  if (*q == 'e' || *q == 'E') { q++; if (*q == '-' || *q == '+') q++; while (*q >= '0' && *q <= '9') q++; }
  char tmp[24];
  int n = int(q - p);
  if (n > 23) n = 23;
  memcpy(tmp, p, n); tmp[n] = 0;
  out = float(atof(tmp));
  return q;
}

void arcTo(PathBuf &pb, float x1, float y1, float rx, float ry, float phi, int fa, int fs, float x2, float y2) {
  if (rx == 0 || ry == 0) { pb.add(x2, y2); return; }
  rx = fabsf(rx); ry = fabsf(ry);
  float cp = cosf(phi), sp = sinf(phi);
  float dx = (x1 - x2) / 2, dy = (y1 - y2) / 2;
  float x1p = cp * dx + sp * dy, y1p = -sp * dx + cp * dy;
  float lam = (x1p * x1p) / (rx * rx) + (y1p * y1p) / (ry * ry);
  if (lam > 1) { float s = sqrtf(lam); rx *= s; ry *= s; }
  float num0 = rx * rx * ry * ry - rx * rx * y1p * y1p - ry * ry * x1p * x1p;
  float den = rx * rx * y1p * y1p + ry * ry * x1p * x1p;
  float co = den > 0 ? sqrtf(fmaxf(0, num0 / den)) : 0;
  if (fa == fs) co = -co;
  float cxp = co * rx * y1p / ry, cyp = -co * ry * x1p / rx;
  float cx = cp * cxp - sp * cyp + (x1 + x2) / 2, cy = sp * cxp + cp * cyp + (y1 + y2) / 2;
  auto ang = [](float ux, float uy, float vx, float vy) {
    float d = (ux * vx + uy * vy) / (sqrtf(ux * ux + uy * uy) * sqrtf(vx * vx + vy * vy));
    float a = acosf(clampf(d, -1, 1));
    return (ux * vy - uy * vx < 0) ? -a : a;
  };
  float t1 = ang(1, 0, (x1p - cxp) / rx, (y1p - cyp) / ry);
  float dt = ang((x1p - cxp) / rx, (y1p - cyp) / ry, (-x1p - cxp) / rx, (-y1p - cyp) / ry);
  if (!fs && dt > 0) dt -= 2 * 3.14159265f;
  if (fs && dt < 0) dt += 2 * 3.14159265f;
  int steps = int(fabsf(dt) / 0.2f) + 2;
  for (int i = 1; i <= steps; i++) {
    float t = t1 + dt * i / steps;
    float x = rx * cosf(t), y = ry * sinf(t);
    pb.add(cp * x - sp * y + cx, sp * x + cp * y + cy);
  }
}

void parsePath(const char *d, PathBuf &pb) {
  float x = 0, y = 0, sx = 0, sy = 0, lcx = 0, lcy = 0;
  char cmd = 0;
  const char *p = d;
  while (true) {
    p = skipSep(p);
    if (!*p) break;
    if (!isNumStart(*p)) { cmd = *p++; }
    else if (cmd == 'M') cmd = 'L';
    else if (cmd == 'm') cmd = 'l';
    bool rel = cmd >= 'a' && cmd <= 'z';
    float ox = rel ? x : 0, oy = rel ? y : 0;
    switch (cmd) {
      case 'M': case 'm': {
        float a, b; p = num(p, a); p = num(p, b);
        x = ox + a; y = oy + b; sx = x; sy = y; pb.move(x, y); lcx = x; lcy = y; break;
      }
      case 'L': case 'l': {
        float a, b; p = num(p, a); p = num(p, b);
        x = ox + a; y = oy + b; pb.add(x, y); lcx = x; lcy = y; break;
      }
      case 'H': case 'h': { float a; p = num(p, a); x = (rel ? x : 0) + a; pb.add(x, y); lcx = x; lcy = y; break; }
      case 'V': case 'v': { float a; p = num(p, a); y = (rel ? y : 0) + a; pb.add(x, y); lcx = x; lcy = y; break; }
      case 'C': case 'c': case 'S': case 's': {
        float x1, y1, x2, y2, ex, ey;
        if (cmd == 'C' || cmd == 'c') { p = num(p, x1); p = num(p, y1); x1 += ox; y1 += oy; }
        else { x1 = 2 * x - lcx; y1 = 2 * y - lcy; }
        p = num(p, x2); p = num(p, y2); p = num(p, ex); p = num(p, ey);
        x2 += ox; y2 += oy; ex += ox; ey += oy;
        for (int i = 1; i <= 10; i++) {
          float t = i / 10.0f, u = 1 - t;
          pb.add(u * u * u * x + 3 * u * u * t * x1 + 3 * u * t * t * x2 + t * t * t * ex,
                 u * u * u * y + 3 * u * u * t * y1 + 3 * u * t * t * y2 + t * t * t * ey);
        }
        lcx = x2; lcy = y2; x = ex; y = ey; break;
      }
      case 'A': case 'a': {
        float rx, ry, rot, fa, fs, ex, ey;
        p = num(p, rx); p = num(p, ry); p = num(p, rot); p = num(p, fa); p = num(p, fs); p = num(p, ex); p = num(p, ey);
        ex += ox; ey += oy;
        arcTo(pb, x, y, rx, ry, rot * 3.14159265f / 180, int(fa), int(fs), ex, ey);
        x = ex; y = ey; lcx = x; lcy = y; break;
      }
      case 'Z': case 'z':
        if (pb.ns) pb.closed[pb.ns - 1] = true;
        x = sx; y = sy; lcx = x; lcy = y; break;
      default: p++; break;
    }
  }
}

uint8_t g_mask[100 * 100];
}  // namespace

void icon(const char *path, float x, float y, float size, float strokeW, RGB c, int a, float vb, bool filled) {
  if (!path || a <= 0) return;
  static PathBuf pb;
  pb.np = 0; pb.ns = 0;
  parsePath(path, pb);
  float s = size / vb;
  int M = int(ceilf(size)) + 4;
  if (M > 100) M = 100;
  memset(g_mask, 0, size_t(M) * M);
  float off = 2;  // mask margin
  if (filled) {
    for (int j = 0; j < M; j++)
      for (int i = 0; i < M; i++) {
        int hits = 0;
        for (int sj = 0; sj < 3; sj++)
          for (int si = 0; si < 3; si++) {
            float px = (i - off + (si + 0.5f) / 3) / s, py = (j - off + (sj + 0.5f) / 3) / s;
            bool in = false;
            for (int k = 0; k < pb.ns; k++) {
              int st = pb.start[k], cn = pb.count[k];
              for (int e = 0; e < cn; e++) {
                Pt A = pb.pts[st + e], B = pb.pts[st + (e + 1) % cn];
                if ((A.y > py) != (B.y > py) && px < (B.x - A.x) * (py - A.y) / (B.y - A.y) + A.x) in = !in;
              }
            }
            if (in) hits++;
          }
        g_mask[j * M + i] = uint8_t(hits * 255 / 9);
      }
  }
  if (strokeW > 0) {
    float hl = strokeW * s / 2;
    for (int k = 0; k < pb.ns; k++) {
      int st = pb.start[k], cn = pb.count[k];
      int segs = pb.closed[k] ? cn : cn - 1;
      if (cn == 1) segs = 1;
      for (int e = 0; e < segs; e++) {
        Pt A = pb.pts[st + e], B = pb.pts[st + (e + 1) % cn];
        float ax = A.x * s + off, ay = A.y * s + off, bx = B.x * s + off, by = B.y * s + off;
        int i0 = clampi(int(floorf(fminf(ax, bx) - hl - 1)), 0, M), i1 = clampi(int(ceilf(fmaxf(ax, bx) + hl + 1)), 0, M);
        int j0 = clampi(int(floorf(fminf(ay, by) - hl - 1)), 0, M), j1 = clampi(int(ceilf(fmaxf(ay, by) + hl + 1)), 0, M);
        for (int j = j0; j < j1; j++)
          for (int i = i0; i < i1; i++) {
            float cov = clampf(0.5f - (segDist(i + 0.5f, j + 0.5f, ax, ay, bx, by) - hl), 0, 1);
            uint8_t v = uint8_t(cov * 255);
            if (v > g_mask[j * M + i]) g_mask[j * M + i] = v;
          }
      }
    }
  }
  int ox = int(floorf(x - off + 0.5f)), oy = int(floorf(y - off + 0.5f));
  for (int j = 0; j < M; j++)
    for (int i = 0; i < M; i++) {
      uint8_t v = g_mask[j * M + i];
      if (v) blendPx(ox + i, oy + j, c, (v * a) / 255);
    }
}

// ---------------------------------------------------------------------------
// paints
// ---------------------------------------------------------------------------
static void stopColor(const Layer &L, float t, float &r, float &g, float &b, float &a) {
  const Stop *s = L.s;
  int n = L.n;
  if (L.rep && n > 1) {
    float p0 = s[0].p, per = s[n - 1].p - p0;
    if (per > 0) { t = fmodf(t - p0, per); if (t < 0) t += per; t += p0; }
  }
  auto pm = [&](const Stop &st, float &R, float &G, float &B, float &A) {
    A = st.a / 255.0f; R = st.c.r * A; G = st.c.g * A; B = st.c.b * A;
  };
  if (t <= s[0].p) { pm(s[0], r, g, b, a); return; }
  if (t >= s[n - 1].p) { pm(s[n - 1], r, g, b, a); return; }
  for (int i = 0; i < n - 1; i++) {
    if (t >= s[i].p && t <= s[i + 1].p) {
      float span = s[i + 1].p - s[i].p;
      float f = span > 0 ? (t - s[i].p) / span : 1;
      float r0, g0, b0, a0, r1, g1, b1, a1;
      pm(s[i], r0, g0, b0, a0); pm(s[i + 1], r1, g1, b1, a1);
      r = r0 + (r1 - r0) * f; g = g0 + (g1 - g0) * f; b = b0 + (b1 - b0) * f; a = a0 + (a1 - a0) * f;
      return;
    }
  }
  pm(s[n - 1], r, g, b, a);
}

RGB paintAt(const Paint &p, float x, float y, float w, float h) {
  float R = p.base.r, G = p.base.g, B = p.base.b;
  const float DEG = 3.14159265f / 180.f;
  for (int li = p.n - 1; li >= 0; li--) {
    const Layer &L = p.L[li];
    float r = 0, g = 0, b = 0, a = 0;
    if (L.kind == L_LINEAR) {
      float sa = sinf(L.ang * DEG), ca = cosf(L.ang * DEG);
      float len = fabsf(w * sa) + fabsf(h * ca);
      float t = ((x - w / 2) * sa - (y - h / 2) * ca) / len + 0.5f;
      stopColor(L, t, r, g, b, a);
    } else if (L.kind == L_RADIAL) {
      float cx = L.cx * w, cy = L.cy * h, dx = x - cx, dy = y - cy, t;
      if (L.rx < 0) {
        float fx = fmaxf(cx, w - cx), fy = fmaxf(cy, h - cy);
        t = sqrtf(dx * dx + dy * dy) / sqrtf(fx * fx + fy * fy);
      } else {
        float ex = dx / (L.rx * w), ey = dy / (L.ry * h);
        t = sqrtf(ex * ex + ey * ey);
      }
      stopColor(L, t, r, g, b, a);
    } else if (L.kind == L_GRID) {
      float tw = L.rx * w, th = L.ry * h;
      bool on = fmodf(x, tw) < 1.0f || fmodf(y, th) < 1.0f;
      if (on) { a = L.s[0].a / 255.0f; r = L.s[0].c.r * a; g = L.s[0].c.g * a; b = L.s[0].c.b * a; }
    } else if (L.kind == L_STRIPES_BOTTOM) {
      float top = h * (1 - L.ry);
      if (y >= top) {
        float t = (y - top) / (h * L.ry);
        float per = L.rx;
        float m = fmodf(t, per);
        if (m < L.s[0].p) { a = L.s[0].a / 255.0f; r = L.s[0].c.r * a; g = L.s[0].c.g * a; b = L.s[0].c.b * a; }
      }
    }
    R = r + R * (1 - a); G = g + G * (1 - a); B = b + B * (1 - a);
  }
  return RGB{uint8_t(clampf(R, 0, 255)), uint8_t(clampf(G, 0, 255)), uint8_t(clampf(B, 0, 255))};
}

void renderPaint(const Paint &p, Img &out, int w, int h, float bw, float bh, float x0, float y0, float x1, float y1) {
  if (!imgAlloc(out, w, h)) return;
  if (x1 < 0) x1 = bw;
  if (y1 < 0) y1 = bh;
  float sx = (x1 - x0) / w, sy = (y1 - y0) / h;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++)
      out.px[j * w + i] = to565(paintAt(p, x0 + (i + 0.5f) * sx, y0 + (j + 0.5f) * sy, bw, bh));
}

void fillPaint(const Paint &p, int x, int y, int w, int h, float r, int a) {
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      float cov = r > 0 ? cornerCov(x + i + 0.5f, y + j + 0.5f, x, y, w, h, r) : 1;
      if (cov <= 0) continue;
      blendPx(x + i, y + j, paintAt(p, i + 0.5f, j + 0.5f, w, h), int(a * cov + 0.5f));
    }
}

// ---------------------------------------------------------------------------
// easing
// ---------------------------------------------------------------------------
float cubicBezier(float x1, float y1, float x2, float y2, float t) {
  if (t <= 0) return 0;
  if (t >= 1) return 1;
  auto bx = [&](float u) { float v = 1 - u; return 3 * v * v * u * x1 + 3 * v * u * u * x2 + u * u * u; };
  auto by = [&](float u) { float v = 1 - u; return 3 * v * v * u * y1 + 3 * v * u * u * y2 + u * u * u; };
  float lo = 0, hi = 1, u = t;
  for (int i = 0; i < 18; i++) {
    float x = bx(u);
    if (fabsf(x - t) < 0.0005f) break;
    if (x < t) lo = u; else hi = u;
    u = (lo + hi) / 2;
  }
  return by(u);
}

void Tween::set(float target, uint32_t now, uint16_t d, float x1, float y1, float x2, float y2) {
  if (target == to && from == to) return;
  if (target == to) return;
  from = at(now);
  to = target;
  t0 = now;
  dur = d;
  b[0] = x1; b[1] = y1; b[2] = x2; b[3] = y2;
}
void Tween::jump(float v) { from = to = v; }
float Tween::at(uint32_t now) const {
  uint32_t el = now - t0;
  if (el >= dur || from == to) return to;
  float e = cubicBezier(b[0], b[1], b[2], b[3], float(el) / dur);
  return from + (to - from) * e;
}

}  // namespace gfx
