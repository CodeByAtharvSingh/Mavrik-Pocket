#pragma once
// Album art and screen backgrounds, rebuilt from the browser prototype's CSS
// gradients as gfx::Paint descriptions.
#include "gfx.h"

namespace art {

enum Id : uint8_t {
  ALB0 = 0,          // 12 albums: 0..11
  POD0 = 12,         // 3 podcasts: 12..14
  BOOK0 = 15,        // 2 audiobooks: 15..16
  ST0 = 17,          // 8 radio stations: 17..24
  PH0 = 25,          // 5 phone tracks: 25..29
  IDEA = 30,
  TODO = 31,
  READING = 32,
  EXTRAS = 33,
  SETTINGS = 34,
  TODAY_PV = 35,
  WEEK0 = 36,        // 5 week cards: 36..40
  COVER_BG = 41,
  BRICK_BG = 42,
  TODAY_BG = 43,
  COUNT = 44
};

void init();
const gfx::Paint &paint(int id);

}  // namespace art
