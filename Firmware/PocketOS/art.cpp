#include "art.h"

#include <initializer_list>

using namespace gfx;

namespace art {

static Paint P[COUNT];

static Stop st(uint32_t c, uint8_t a, float p) { return Stop{hex(c), a, p}; }

static Layer lin(float ang, std::initializer_list<Stop> s, bool rep = false) {
  Layer L{};
  L.kind = L_LINEAR; L.ang = ang; L.rep = rep; L.n = 0;
  for (const Stop &x : s) if (L.n < 5) L.s[L.n++] = x;
  return L;
}
static Layer rad(float cx, float cy, float rx, float ry, std::initializer_list<Stop> s, bool rep = false) {
  Layer L{};
  L.kind = L_RADIAL; L.cx = cx; L.cy = cy; L.rx = rx; L.ry = ry; L.rep = rep; L.n = 0;
  for (const Stop &x : s) if (L.n < 5) L.s[L.n++] = x;
  return L;
}
// A hard-edged disc: "radial-gradient(circle at X Y, d 0 R%, transparent R+.5%)".
static Layer dot(float cx, float cy, uint32_t d, float r) {
  return rad(cx, cy, -1, -1, {st(d, 255, 0), st(d, 255, r), st(d, 0, r + 0.005f)});
}

static void set(int id, std::initializer_list<Layer> layers, uint32_t base = 0) {
  Paint &p = P[id];
  p.n = 0;
  for (const Layer &l : layers) if (p.n < 5) p.L[p.n++] = l;
  p.base = hex(base);
}

// The seven album-art styles from the prototype's art() function.
enum Style { SUN, ORB, RINGS, GRID, SPLIT, STRIPES, ARC };

static void style(int id, uint32_t a, uint32_t b, uint32_t d, Style m) {
  switch (m) {
    case SUN:
      set(id, {dot(0.5f, 0.64f, d, 0.20f), lin(180, {st(a, 255, 0), st(b, 255, 1)})});
      break;
    case ORB:
      set(id, {rad(0.32f, 0.30f, -1, -1, {st(d, 255, 0), st(d, 0, 0.42f)}),
               rad(0.70f, 0.72f, -1, -1, {st(b, 255, 0), st(b, 0, 0.60f)})}, a);
      break;
    case RINGS:
      set(id, {dot(0.72f, 0.26f, d, 0.09f),
               rad(0.28f, 0.76f, -1, -1, {st(a, 255, 0), st(a, 255, 0.06f), st(b, 255, 0.06f), st(b, 255, 0.076f)},
                   true)});
      break;
    case GRID: {
      Layer g{};
      g.kind = L_GRID; g.rx = 0.1666f; g.ry = 0.1666f; g.n = 1; g.s[0] = st(b, 0x66, 0);
      set(id, {dot(0.68f, 0.34f, d, 0.16f), g}, a);
      break;
    }
    case SPLIT:
      set(id, {dot(0.62f, 0.40f, d, 0.15f),
               lin(160, {st(a, 255, 0), st(a, 255, 0.54f), st(b, 255, 0.54f), st(b, 255, 1)})});
      break;
    case STRIPES:
      set(id, {dot(0.5f, 0.5f, d, 0.17f),
               lin(135, {st(a, 255, 0), st(a, 255, 0.09f), st(b, 255, 0.09f), st(b, 255, 0.18f)}, true)});
      break;
    case ARC: {
      Layer s{};
      s.kind = L_STRIPES_BOTTOM; s.rx = 0.07f; s.ry = 0.38f; s.n = 1; s.s[0] = st(a, 255, 0.04f);
      set(id, {s, dot(0.5f, 0.62f, d, 0.23f), lin(180, {st(a, 255, 0), st(b, 255, 1)})});
      break;
    }
  }
}

// Soft glow in one corner over a dark diagonal, used by many screens.
static void glow(int id, float cx, float cy, float rx, float ry, uint32_t gc, uint8_t ga, float end, uint32_t top,
                 uint32_t bottom) {
  set(id, {rad(cx, cy, rx, ry, {st(gc, ga, 0), st(gc, 0, end)}), lin(160, {st(top, 255, 0), st(bottom, 255, 1)})});
}

void init() {
  struct A { uint32_t a, b, d; Style m; };
  static const A albums[12] = {
    {0x0f3b57, 0x2b7a9b, 0xf2c14e, SUN},   {0x2a0b4a, 0xff4f8b, 0xffd166, ORB},
    {0x52616b, 0xc9d6df, 0xf0f5f9, RINGS}, {0x0b0b2b, 0x3a86ff, 0xffbe0b, GRID},
    {0xe9ece6, 0x2d6a4f, 0x9ad0c2, SPLIT}, {0x1a0b2e, 0xff2e88, 0x24d4ff, ARC},
    {0xff9f1c, 0xc2410c, 0xfff1c1, SUN},   {0x04293a, 0x0a5c6b, 0xb8f2e6, RINGS},
    {0xfb6f92, 0xffc2d1, 0xffffff, STRIPES}, {0x606c38, 0xd4a373, 0xfefae0, SPLIT},
    {0xa0c4ff, 0xff99c8, 0xfff3b0, ORB},   {0x0d1b2a, 0x274060, 0xe0a458, ARC},
  };
  static const A pods[3] = {
    {0x1d3557, 0x457b9d, 0xf1faee, RINGS}, {0x023047, 0xfb8500, 0xffb703, ORB}, {0x6d597a, 0xb56576, 0xeaac8b, SPLIT}};
  static const A books[2] = {{0x14213d, 0xfca311, 0xe5e5e5, SUN}, {0x7f5539, 0xccd5ae, 0xfefae0, SPLIT}};
  static const A stations[8] = {
    {0x3d2c8d, 0x916bbf, 0xc996cc, ORB},   {0x0b525b, 0x1b998b, 0xf2e863, RINGS},
    {0x7f4f24, 0xd4a373, 0xfefae0, SUN},   {0x6a040f, 0xe85d04, 0xffba08, STRIPES},
    {0x0d1b2a, 0x415a77, 0xe0a458, ARC},   {0x023e8a, 0x48cae4, 0xcaf0f8, RINGS},
    {0x10002b, 0x7b2cbf, 0xe0aaff, GRID},  {0x2b2d42, 0x8d99ae, 0xedf2f4, SPLIT}};
  static const A phone[5] = {
    {0x4361ee, 0x4cc9f0, 0xf72585, ORB},   {0x2d6a4f, 0x95d5b2, 0xffe066, SUN},
    {0x22223b, 0x9a8c98, 0xf2e9e4, SPLIT}, {0x03045e, 0x0077b6, 0x90e0ef, GRID},
    {0xff9f1c, 0xffbf69, 0x2ec4b6, STRIPES}};
  for (int i = 0; i < 12; i++) style(ALB0 + i, albums[i].a, albums[i].b, albums[i].d, albums[i].m);
  for (int i = 0; i < 3; i++) style(POD0 + i, pods[i].a, pods[i].b, pods[i].d, pods[i].m);
  for (int i = 0; i < 2; i++) style(BOOK0 + i, books[i].a, books[i].b, books[i].d, books[i].m);
  for (int i = 0; i < 8; i++) style(ST0 + i, stations[i].a, stations[i].b, stations[i].d, stations[i].m);
  for (int i = 0; i < 5; i++) style(PH0 + i, phone[i].a, phone[i].b, phone[i].d, phone[i].m);

  glow(IDEA, 0.70f, 0.30f, -1, -1, 0xff5a5a, 140, 0.55f, 0x3a1419, 0x12080a);
  glow(TODO, 0.70f, 0.30f, -1, -1, 0x34c759, 115, 0.55f, 0x18382a, 0x0b120e);
  glow(READING, 0.70f, 0.30f, -1, -1, 0xffd696, 89, 0.55f, 0x3a3224, 0x13110d);
  set(EXTRAS, {lin(160, {st(0x2f3440, 255, 0), st(0x0e1014, 255, 1)})});
  set(SETTINGS, {lin(160, {st(0x3b3f47, 255, 0), st(0x121317, 255, 1)})});
  glow(TODAY_PV, 0.70f, 0.40f, 0.90f, 0.80f, 0xffb547, 64, 0.60f, 0x1d1a22, 0x0b0b0e);
  glow(WEEK0 + 0, 0.80f, 0.10f, 0.90f, 0.80f, 0xffb547, 89, 0.60f, 0x2a1d0c, 0x0d0905);
  glow(WEEK0 + 1, 0.80f, 0.10f, 0.90f, 0.80f, 0x2b7a9b, 115, 0.60f, 0x0f2c3f, 0x060f16);
  glow(WEEK0 + 2, 0.80f, 0.10f, 0.90f, 0.80f, 0xff6b81, 89, 0.60f, 0x2e1016, 0x0e0608);
  glow(WEEK0 + 3, 0.80f, 0.10f, 0.90f, 0.80f, 0x79d1ff, 77, 0.60f, 0x0f2433, 0x050c11);
  glow(WEEK0 + 4, 0.80f, 0.10f, 0.90f, 0.80f, 0xffd166, 77, 0.60f, 0x2b2210, 0x0d0a05);
  set(COVER_BG, {rad(0.5f, 1.0f, 1.30f, 0.75f, {st(0x20232b, 255, 0), st(0x060607, 255, 0.62f)})});
  set(BRICK_BG, {rad(0.5f, 0.0f, 1.20f, 0.80f, {st(0x161a24, 255, 0), st(0x07080b, 255, 0.70f)})});
  set(TODAY_BG, {rad(0.20f, 0.30f, 0.90f, 0.70f, {st(0xffb547, 41, 0), st(0xffb547, 0, 0.60f)}),
                 rad(0.90f, 0.10f, 0.80f, 0.70f, {st(0x79d1ff, 36, 0), st(0x79d1ff, 0, 0.60f)})},
      0x0b0b0e);
}

const Paint &paint(int id) { return P[(id >= 0 && id < COUNT) ? id : 0]; }

}  // namespace art
