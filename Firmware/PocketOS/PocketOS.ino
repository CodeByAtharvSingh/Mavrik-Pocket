// =====================================================================
//  Pocket OS 1.4 for the Mavrik Pocket: Rev A main board (default) or the breadboard prototype.
//
//  The browser prototype, rewritten in C++: Home with live previews, Music
//  (Cover Flow, playlists, artists, albums, songs, genres, podcasts, radio),
//  Now Playing (scrub, rate, lyrics), Phone mode, To-do, Ideas, Today rings
//  and Your Week, Reading with speed reading, Clock, Stopwatch, Brick,
//  Control Centre, action sheets, haptics for every move.
//
//  Board: ESP32S3 Dev Module · Flash 16MB · PSRAM: OPI PSRAM
//  Partition scheme: 16M Flash (3MB APP/9.9MB FATFS)
//  Libraries: Adafruit DRV2605 Library · ESP32-audioI2S (3.x)
//
//  Pick the board with BOARD_REV_A in config.h. Pins and options are there too.
// =====================================================================

#include "hw.h"

void setup() { hwSetup(); }

void loop() { hwLoop(); }
