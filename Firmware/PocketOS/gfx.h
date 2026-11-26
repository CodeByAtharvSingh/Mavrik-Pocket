#pragma once
// Small drawing engine for PocketOS. It draws straight into a 320x240 RGB565
// frame buffer with alpha blending, anti-aliased shapes, text, icons and
// CSS-style gradients, so the screens can follow the browser design closely.
#include <stdint.h>
#include <stddef.h>

namespace gfx {

constexpr int W = 320, H = 240;

struct RGB { uint8_t r, g, b; };
constexpr RGB hex(uint32_t v) { return RGB{uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v)}; }
constexpr RGB WHITE = {255, 255, 255};
constexpr RGB BLACK = {0, 0, 0};

RGB mix(RGB a, RGB b, int t255);  // t=0 -> a, t=255 -> b

// ---- frame buffer ----
// swapBytes: the buffer is sent to the panel as-is, and most SPI panels want
// big-endian RGB565 (LovyanGFX sprites store it that way).
void begin(uint16_t *buffer, bool swapBytes);
uint16_t *buffer();
void clip(int x, int y, int w, int h);
void noClip();
RGB get(int x, int y);
void put(int x, int y, RGB c);
void blendPx(int x, int y, RGB c, int a);

// ---- shapes (a = opacity 0..255) ----
void fill(int x, int y, int w, int h, RGB c);
void blend(int x, int y, int w, int h, RGB c, int a);
void rrect(float x, float y, float w, float h, float r, RGB c, int a);
void rrectV(float x, float y, float w, float h, float r, RGB top, RGB bottom, int a);
void rrectLine(float x, float y, float w, float h, float r, float lw, RGB c, int a);
// Liquid-glass edge: bright top inner line plus a hairline ring.
void glassEdge(float x, float y, float w, float h, float r, int topA, int ringA);
void shadow(float x, float y, float w, float h, float r, float dy, float blur, int a);
void disc(float cx, float cy, float r, RGB c, int a);
void ring(float cx, float cy, float r, float lw, RGB c, int a);
// Arc from a0 (degrees, 0 = 12 o'clock, clockwise) sweeping 'sweep' degrees.
void arc(float cx, float cy, float r, float lw, float a0, float sweep, RGB c, int a, bool roundCaps);
void line(float x0, float y0, float x1, float y1, float lw, RGB c, int a);
void vgrad(int x, int y, int w, int h, RGB top, int topA, RGB bottom, int bottomA);

// ---- whole-region effects ----
void blurRect(int x, int y, int w, int h, int radius);
void adjust(int x, int y, int w, int h, float saturate, float bright);
void shiftFade(int dx, int a);  // move the frame sideways and fade it toward black

// ---- images (native RGB565, any size, usually in PSRAM) ----
struct Img {
  int w = 0, h = 0;
  uint16_t *px = nullptr;
};
bool imgAlloc(Img &im, int w, int h);
void imgFree(Img &im);
void imgFromScreen(Img &im, int x, int y, int w, int h);
void imgBlur(Img &im, int radius);
void imgAdjust(Img &im, float saturate, float bright);
// Draws part of an image 1:1 at dx,dy with opacity and optional rounded corners.
void blit(const Img &im, int sx, int sy, int dx, int dy, int w, int h, int a = 255, float r = 0);
// Scales the whole image into a rectangle (bilinear), with rounded corners.
void blitScaled(const Img &im, float dx, float dy, float dw, float dh, int a = 255, float r = 0);

// ---- text ----
enum Font : uint8_t {
  T8, K9, S10, S11, B11, S12, B12, S13, B13, B16, R13, RI11, W30, W38, L44, L64, FONT_COUNT
};
enum Align : uint8_t { LEFT, CENTER, RIGHT };
struct Glyph { uint32_t off; uint16_t cp; uint16_t adv16; uint8_t w, h; int8_t ox, oy; };
struct FontData { const Glyph *g; uint16_t n; const uint8_t *bits; uint8_t asc, desc; float size; };

float textWidth(const char *s, Font f, float track = 0);
// Draws one line of text vertically centred on cy. maxW > 0 cuts it with an
// ellipsis. track adds letter spacing in pixels. upper draws it in capitals.
// Returns the drawn width.
float text(const char *s, float x, float cy, Font f, RGB c, int a = 255, Align al = LEFT, float maxW = 0,
           float track = 0, bool upper = false);
// Word-wraps into up to maxLines lines of lineH, returns lines used.
int textWrap(const char *s, float x, float top, float w, float lineH, int maxLines, Font f, RGB c, int a = 255,
             Align al = LEFT);
float fontSize(Font f);

// ---- icons: SVG path data on a 16x16 (or vb x vb) grid ----
void icon(const char *path, float x, float y, float size, float strokeW, RGB c, int a = 255, float vb = 16,
          bool filled = false);

// ---- CSS-like paints (linear/radial gradients, stripes, grids) ----
struct Stop { RGB c; uint8_t a; float p; };
enum LayerKind : uint8_t { L_LINEAR, L_RADIAL, L_GRID, L_STRIPES_BOTTOM };
struct Layer {
  LayerKind kind;
  float ang;          // linear: degrees, CSS convention
  float cx, cy;       // radial centre, fraction of the box
  float rx, ry;       // radial size as a fraction of w/h; rx < 0 = circle to the farthest corner
  bool rep;           // repeating gradient
  uint8_t n;
  Stop s[5];
};
struct Paint {
  uint8_t n = 0;
  Layer L[5];         // CSS order: first layer is on top
  RGB base = {0, 0, 0};
};
RGB paintAt(const Paint &p, float x, float y, float w, float h);
// Renders a paint into an image of w x h. The paint box is bw x bh and the image
// shows box coordinates x0..x1, y0..y1 (by default the whole box).
void renderPaint(const Paint &p, Img &out, int w, int h, float bw, float bh, float x0 = 0, float y0 = 0,
                 float x1 = -1, float y1 = -1);
void fillPaint(const Paint &p, int x, int y, int w, int h, float r = 0, int a = 255);

// ---- animation helpers ----
float cubicBezier(float x1, float y1, float x2, float y2, float t);
struct Tween {
  float from = 0, to = 0;
  uint32_t t0 = 0;
  uint16_t dur = 260;
  float b[4] = {0.3f, 1.35f, 0.5f, 1.0f};
  void set(float target, uint32_t now, uint16_t d, float x1, float y1, float x2, float y2);
  void jump(float v);
  float at(uint32_t now) const;
  bool busy(uint32_t now) const { return now - t0 < dur && from != to; }
};

}  // namespace gfx
