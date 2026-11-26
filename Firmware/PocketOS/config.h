#pragma once
// Pocket OS settings.
//   BOARD_REV_A 1 = the Mavrik Pocket main board, Rev A (KiCad project mavrik_pocket, 26 Nov 2026)
//   BOARD_REV_A 0 = the breadboard prototype on the Edgehax S3-PRO (ESP32-S3 N16R8)
#define BOARD_REV_A 1

#if BOARD_REV_A
// =====================================================================
//  Mavrik Pocket main board, Rev A. Same pins as board_mavrik_revA.h.
// =====================================================================

// ---- Screen: ST7789V 240x320 on its own SPI bus (the SD card uses SD_MMC) ----
#define PIN_SCK        12
#define PIN_MOSI       11
#define PIN_MISO       -1
#define PIN_TFT_CS     10
#define PIN_TFT_DC      9
#define PIN_TFT_BL     13     // backlight through an AO3400A, PWM (high = on)
// RESET has an RC power-on reset on the board; the firmware also sends a software reset.
#define TFT_SPI_HZ     40000000
#define TFT_INVERT     0
#define TFT_BGR        0
#define LCD_ROTATION   1
#define TFT_MIRROR     0
#define TFT_BACKLIGHT  220    // 0..255

// ---- microSD: Molex 104031-0811 socket, 1-bit SD mode ----
#define PIN_SD_CLK     41
#define PIN_SD_CMD     42
#define PIN_SD_D0      47
#define PIN_SD_DET     48     // card-detect switch, INPUT_PULLUP

// ---- Controls: copper touch wheel on the board + 2 side buttons ----
#define USE_TOUCH_WHEEL 1
#define PIN_ENC_CLK     4     // touch wheel pad A
#define PIN_ENC_DT      5     // touch wheel pad B
#define PIN_TOUCH_C     6     // touch wheel pad C
#define PIN_TOUCH_CENTRE 7    // centre pad (touch, not a switch)
#define PIN_ACTION      8     // orange Action button, to GND, 10k pull-up on the board
#define PIN_BACK       44     // Back button on RXD0 (keep Tools > USB CDC On Boot: Enabled)
#define TOUCH_THRESHOLD 0.015f
#define CENTRE_THRESHOLD 0.04f
#define TOUCH_WHEEL_DIR  1
#define TOUCH_WHEEL_OFFSET_DEG -60.0f
#define ENC_DIR         1

// ---- Audio in: 4 x ICS-52000 in a TDM chain (I2S0) ----
#define PIN_MIC_SCK    15
#define PIN_MIC_WS     16
#define PIN_MIC_SD     17
#define MIC_COUNT       4     // the recording is the average of all 4 (quieter background hiss)

// ---- Audio out (I2S1): MAX98357A speaker amp + PCM5102A headphone DAC on the same pins ----
#define PIN_AMP_BCLK   18
#define PIN_AMP_LRC    21
#define PIN_AMP_DIN    38
#define PIN_AMP_EN      2     // high = speaker on
#define PIN_DAC_XSMT   14     // high = headphone DAC playing
#define PIN_HP_DET     43     // low when headphones are plugged in: the speaker turns off
#define SPEAKER_MAX_VOLUME 16

// ---- Haptics: DRV2605L + LRA ----
#define PIN_I2C_SDA    39
#define PIN_I2C_SCL    40
#define PIN_HAPTIC_EN   3
#define HAPTIC_MOTOR_LRA 1

// ---- Battery: half the battery voltage on GPIO1 ----
#define PIN_VBAT        1

#else
// =====================================================================
//  Breadboard prototype on the Edgehax S3-PRO (same wiring as MavrikOS 0.2)
// =====================================================================

// ---- Shared SPI bus: screen + the board's own microSD slot ----
#define PIN_SCK        12
#define PIN_MOSI       11
#define PIN_MISO       13
#define PIN_TFT_CS      8      // screen chip select (GPIO 10 belongs to the SD slot)
#define PIN_TFT_DC      9
#define PIN_SD_CS      10      // Edgehax S3-PRO on-board slot
// Screen RESET and backlight (through 22 ohm) go to 3V3.
#define TFT_SPI_HZ     40000000   // drop to 27000000 if the picture shows noise
#define TFT_INVERT     0          // set to 1 if colours look like a photo negative
#define TFT_BGR        0          // set to 1 if red and blue are swapped
#define LCD_ROTATION   1          // 1 or 3: landscape. Use 3 if the picture is upside down
#define TFT_MIRROR     0          // set to 1 if text reads back to front

// ---- Controls ----
// 0 = KY-040 rotary encoder, 1 = copper touch wheel (3 interleaved pads, as in MavrikOS)
#define USE_TOUCH_WHEEL 0
#define PIN_ENC_CLK     4      // encoder A    (touch wheel pad A)
#define PIN_ENC_DT      5      // encoder B    (touch wheel pad B)
#define PIN_TOUCH_C    14      // touch wheel pad C
#define PIN_ENC_SW      6      // centre select (encoder push, or the switch under the centre)
#define PIN_ACTION      7      // orange action button (hold 1 s for the Hold switch)
#define PIN_BACK        1      // Menu / back (hold for Control Centre)
#define PIN_UP          2      // optional: Play/pause (hold to turn the screen off)
#define PIN_DOWN       48      // optional: Next (hold for Previous)
#define ENC_DIR         1      // set to -1 if turning the encoder scrolls the wrong way
#define TOUCH_THRESHOLD 0.015f
#define TOUCH_WHEEL_DIR  1
#define TOUCH_WHEEL_OFFSET_DEG -60.0f

// ---- Audio ----
// INMP441 microphone (L/R pin to GND)
#define PIN_MIC_SCK    15
#define PIN_MIC_WS     16
#define PIN_MIC_SD     17
// MAX98357A amplifier (VIN to 5V, GAIN open = 9 dB)
#define PIN_AMP_BCLK   18
#define PIN_AMP_LRC    21
#define PIN_AMP_DIN    47
// Library volume (0..21) at 100 % in Pocket OS. 16 keeps a 0.5 W speaker safe.
#define SPEAKER_MAX_VOLUME 16

// ---- Haptics: DRV2605L (VIN to 3V3) ----
#define PIN_I2C_SDA    38
#define PIN_I2C_SCL    39
#define HAPTIC_MOTOR_LRA 1     // 1 = LRA linear motor, 0 = coin motor on the DRV2605L
#endif

// ---- Clock ----
// Your time zone as minutes from UTC (India is +330). The clock starts from the
// time the firmware was compiled and keeps the last time it saw across restarts.
#define LOCAL_UTC_OFFSET_MIN 330
