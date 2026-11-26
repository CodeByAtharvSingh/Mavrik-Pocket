// Mavrik Pocket main board Rev A: ESP32-S3 pin map.
// Matches the KiCad schematic mavrik_pocket.kicad_sch (26 Nov 2026).
// Pocket OS 1.4 uses these pins when BOARD_REV_A is 1 in PocketOS/config.h.
#pragma once

// ---- Power
#define PIN_VBAT_SENSE   1    // ADC1_CH0, battery through a 100k/100k divider (reads half the battery voltage)

// ---- Display, ST7789V 240x320 over SPI
#define PIN_LCD_SCK     12
#define PIN_LCD_MOSI    11
#define PIN_LCD_CS      10
#define PIN_LCD_DC       9
#define PIN_LCD_RST     -1    // RC power-on reset on the board
#define PIN_LCD_BL      13    // backlight PWM through an AO3400A (high = on)

// ---- microSD, 1-bit SD mode (SD_MMC.setPins(CLK, CMD, D0))
#define PIN_SD_CLK      41
#define PIN_SD_CMD      42
#define PIN_SD_D0       47
#define PIN_SD_DET      48    // card-detect switch to GND: use INPUT_PULLUP; the level changes when a card goes in

// ---- Microphones: 4x ICS-52000 TDM daisy chain (I2S0, TDM 4 slots, SCK = 128 x fs)
#define PIN_MIC_SCK     15
#define PIN_MIC_WS      16
#define PIN_MIC_SD      17

// ---- Audio out (I2S1): MAX98357A speaker amp and PCM5102A headphone DAC share these
#define PIN_I2S_BCLK    18
#define PIN_I2S_LRCK    21
#define PIN_I2S_DOUT    38
#define PIN_AMP_EN       2    // MAX98357A SD_MODE: high = on (left channel), low = shutdown
#define PIN_DAC_XSMT    14    // PCM5102A soft mute: high = play
#define PIN_HP_DET      43    // headphone detect (TXD0 pin, through 1k): low when a plug is in (depends on jack)

// ---- Haptics: DRV2605L on I2C
#define PIN_I2C_SDA     39
#define PIN_I2C_SCL     40
#define PIN_HAPTIC_EN    3

// ---- Controls
#define PIN_TOUCH_A      4    // touch wheel pads (3 interleaved spirals)
#define PIN_TOUCH_B      5
#define PIN_TOUCH_C      6
#define PIN_TOUCH_CENTRE 7    // centre pad
#define PIN_BTN_ACTION   8    // side button, to GND (10k pull-up on board)
#define PIN_BTN_BACK    44    // side button on RXD0, to GND (10k pull-up on board)
#define PIN_BTN_BOOT     0
