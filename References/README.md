# References and credits

## Main chips (each link has the datasheet)

| Part | Link |
|---|---|
| ESP32-S3-WROOM-1-N16R8 | https://www.lcsc.com/product-detail/C2913202.html |
| ICS-52000 TDM microphone | https://www.lcsc.com/product-detail/C3171737.html |
| MAX98357A speaker amp | https://www.lcsc.com/product-detail/C910544.html |
| PCM5102A headphone DAC | https://www.lcsc.com/product-detail/C107671.html |
| DRV2605L haptic driver | https://www.lcsc.com/product-detail/C527464.html |
| MCP73831 Li-Po charger | https://www.lcsc.com/product-detail/C424093.html |
| AP2112K-3.3 LDO | https://www.lcsc.com/product-detail/C51118.html |
| Molex 104031-0811 microSD socket | https://www.lcsc.com/product-detail/C585350.html |
| Molex 200528-0100 screen FPC socket | https://www.molex.com/en-us/products/part-detail/2005280100 |
| Screen: 2.4" ST7789V 240x320, 10-pin | https://robu.in/?p=2063175 |

## Software and libraries

- **Arduino core for ESP32** 3.1.1 by Espressif: https://github.com/espressif/arduino-esp32
- **ESP32-audioI2S** 3.0.12 by schreibfaul1 (GPL-3.0): https://github.com/schreibfaul1/ESP32-audioI2S
- **Adafruit DRV2605 Library** (MIT): https://github.com/adafruit/Adafruit_DRV2605_Library
- **Touch wheel layout:** based on todbot's touchwheels (MIT): https://github.com/todbot/touchwheels
- **Fonts:** DejaVu Sans / DejaVu Serif (free licence), converted by `Firmware/tools/gen_fonts.py`.

## Tools used

KiCad (PCB), CadQuery and FreeCAD 1.0 (case and assembly), Onshape (early concept), Arduino IDE 2 (firmware).
