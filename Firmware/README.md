# Pocket OS 1.4 — firmware for the Mavrik Pocket

Pocket OS runs on the **Mavrik Pocket Rev A main board** (the KiCad project in `PCB/`). It also still runs on the breadboard prototype (Edgehax S3-PRO, ESP32-S3 N16R8). You pick the board with one line in `PocketOS/config.h`:

```cpp
#define BOARD_REV_A 1   // 1 = Rev A main board, 0 = breadboard
```

**Status:** both versions **compile** with the tools listed below (checked 26 Nov 2026, Rev A build: 1.78 MB of 3 MB). It **has not run on real hardware yet**, because the Rev A board hasn't been made. A ready-made Rev A image is in `prebuilt/`.

## What changed for the Rev A board

| Part on the board | What the firmware does |
|---|---|
| Screen ST7789V (SPI: SCK 12, MOSI 11, CS 10, DC 9) | Same drawing code. Backlight dimming on GPIO 13 (PWM), dark until the first frame |
| microSD, Molex socket (SD 1-bit: CLK 41, CMD 42, D0 47, detect 48) | `SD_MMC` instead of `SD`-over-SPI, so the card and screen no longer share a bus |
| 4 x ICS-52000 mics in a TDM chain (SCK 15, WS 16, SD 17) | I2S in TDM mode, 4 slots of 32 bits. Each recording is the average of the 4 mics, which gives less hiss |
| MAX98357A speaker amp + PCM5102A headphone DAC (BCLK 18, LRCK 21, DOUT 38) | One I2S output feeds both. The amp (EN on GPIO 2) turns on only while something plays and no headphones are plugged in (detect on GPIO 43). DAC un-muted on GPIO 14 |
| Touch wheel pads (4, 5, 6) + centre pad (7) | Touch wheel always on. The centre is a touch pad, not a switch |
| Side buttons Action (8) and Back (44) | Same behaviour as before |
| DRV2605L + LRA (I2C SDA 39, SCL 40, EN 3) | EN driven high at start, LRA auto-calibration as before |
| Battery sense on GPIO 1 (half the battery voltage) | Read at start-up and printed on the serial monitor |

Every Rev A pin is also in `board_mavrik_revA.h`, which matches the KiCad schematic.

## Build

1. Arduino IDE 2 with **esp32 by Espressif Systems 3.1.x** (checked with 3.1.1).
2. Libraries:
   - **Adafruit DRV2605 Library** (checked with 1.2.4), plus Adafruit BusIO when the IDE offers it.
   - **ESP32-audioI2S version 3.0.12** by schreibfaul1. Newer 3.4/4.x versions renamed some functions, so install this exact version: download the ZIP from GitHub (tag 3.0.12) and use Sketch > Include Library > Add .ZIP Library.
3. Tools settings:
   - Board: ESP32S3 Dev Module
   - Flash Size: 16MB
   - PSRAM: OPI PSRAM
   - USB CDC On Boot: **Enabled** (Rev A uses the UART0 RX pin for the Back button)
   - Partition Scheme: 16M Flash (3MB APP/9.9MB FATFS)
4. Put the `PocketOS` folder in Documents/Arduino and open `PocketOS.ino`. Keep all 15 files together in that folder.
5. Upload over the board's USB-C. If the first upload doesn't start, hold BOOT and tap RESET.

**Or flash the ready-made image:** `esptool.py --chip esp32s3 write_flash 0x0 prebuilt/PocketOS_RevA_merged.bin`

## Controls

| Action | Rev A board (touch wheel) | Breadboard with encoder |
|---|---|---|
| Move through lists, volume in Now Playing | Turn on the wheel | Turn the encoder |
| Select | Touch the centre | Press the encoder |
| Back | Back button, or tap the top | Back button |
| Control Centre | Hold Back, or hold the top | Hold Back |
| Options for a song or idea | Hold the centre | Hold the encoder |
| Play / pause | Tap the bottom | Up button (2) |
| Screen off | Hold the bottom | Hold Up |
| Next / previous song | Tap right / left | Down button (48) / hold Down |
| Record an idea (a task inside To-do) | Action | Action |
| Hold switch on / off | Hold Action for 1 s | Hold Action for 1 s |

On the breadboard, without the optional Up and Down buttons, you can still play songs by selecting them. To make Action play and pause, set Settings > Action Button > Play / Pause.

## Music on the card

Format the card as FAT32 (up to 64 GB).

- **Supported formats:** MP3, M4A/AAC, FLAC and WAV, in `/music`.
- **Your MavrikOS `library.txt` works too.** Each `Title|Artist|m:ss|/music/file.wav` line shows with its own title and artist.
- **Matching a library song:** a file named after a library song plays as that song, for example `/music/Low Tide Radio.mp3`.
- **Where other songs show up:** in Songs, and under Playlists > On This Card.

## What's real and what's simulated

**Real on your hardware:**
- **Your music:** everything on the card plays through the speaker.
- **Voice recordings:** ideas and voice tasks are recorded from the mic to `/ideas` and `/todo`. Ideas play back.
- **Feedback and sound:** haptics, volume, EQ and the Sleep Timer.
- **Saved between restarts:** settings, to-dos and ideas, stored in `/pocket` on the card.

**Simulated, as in the browser:**
- **Demo library.** The demo albums, podcasts and audiobooks play silently, with a moving progress bar, unless a matching file is on the card.
- **Phone, Radio and syncing.** Phone mode, Radio, and syncing with the phone and Mavrik Account are simulated.
- **Fixed figures.** The Today and Your Week numbers start from the demo values, and the battery figure is fixed.

**Not in the firmware yet:**
- **Snap to phone.** There's no magnet sensor.
- **Click sounds.** Feedback is haptic only.
- **Battery level on screen.** Rev A measures it (printed on the serial monitor at start-up); the screen still shows the demo figure.
- **Exact time.** Without Wi-Fi the time starts from when you compiled. It keeps the last saved time across restarts.

## If something's wrong

| Problem | Fix |
|---|---|
| Colours look like a negative | Set `TFT_INVERT` to 1 |
| Red and blue swapped | Set `TFT_BGR` to 1 |
| Picture upside down | Set `LCD_ROTATION` to 3 |
| Picture mirrored | Set `TFT_MIRROR` to 1 |
| Noise on the picture | Set `TFT_SPI_HZ` to 27000000 |
| Encoder scrolls the wrong way | Set `ENC_DIR` to -1 |
| Coin motor instead of the LRA | Set `HAPTIC_MOTOR_LRA` to 0 |
| Compile errors about Audio functions | Update ESP32-audioI2S to 3.x. Pocket OS uses `getAudioCurrentTime`, `setAudioPlayPosition` and `setTone` |

## Fonts

The text uses anti-aliased fonts made from DejaVu Sans and DejaVu Serif, which have a free licence. They're in `fonts_data.h`, and `tools/gen_fonts.py` rebuilds them.
