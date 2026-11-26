# Mavrik Pocket main board — Rev A

Made 26 Nov 2026. KiCad 7 project: open `KiCad project/mavrik_pocket.kicad_pro` (KiCad 7 or newer).

**Status:** complete and checked. Every part, wire and track is in. KiCad's design check (DRC) finds **0 errors and 0 unconnected wires** (see `DRC_report.txt`; the only notes left are explained at the bottom). Before you pay for the order, do the 6 quick checks in "Before ordering".

## The board in one look

- **Size:** fits inside the case: 65.2 × 94.8 mm with a tall "tongue" on the right (seen from the front). The battery sits in the cut-out at the top-left, behind the screen.
- **Thickness:** 0.8 mm board, 4 copper layers. Front side has only the touch wheel copper. Every part is on the back side, and the tallest part is 3.2 mm.
- **Holes:** 4 × Ø5.6 for the case's screw posts at (±27.8, −42.6) and (±29.3, 0) mm.

| Block | Parts | Notes |
|---|---|---|
| Brain | ESP32-S3-WROOM-1-N16R8 | Antenna sticks out to the **left edge** (front view). Nothing made of copper is under the antenna on any layer. |
| USB-C + charging | HRO TYPE-C-31-M-12, USBLC6-2SC6 (static protection), MCP73831 (500 mA charger), SS14 + AO3401A (switches between USB power and battery), AP2112K-3.3 | USB-C in the middle of the bottom edge. Green LED = charging. Battery level read on GPIO1. |
| Battery | BAT+ / BAT− solder pads | Use a cell **with its own protection board** (the small PCB inside the wrapper; your 523450 and the 403450 both have one). |
| Display | 10-pin 1.0 mm FPC socket + backlight switch (dimming on GPIO13) | On the back of the tongue. The screen's ribbon wraps around the tongue's right edge into it. |
| microSD | Molex 104031-0811 (push-pull, 1.42 mm, with card-detect) | Slot on the bottom edge, left of USB-C (centre x = −12.2 mm). Card-detect on GPIO48. |
| Mics | 4 × ICS-52000 (digital, chained) | At (±24, −8) and (±24, −34) mm. The sound hole goes through the board to the front. |
| Speaker | MAX98357A amp + SPK+ / SPK− pads | Top of the tongue. 9 dB gain, about 1.4 W into 8 Ω at 5 V. |
| Headphones | PCM5102A DAC + L / R / G / D pads | Wire a small 3.5 mm jack to these pads. Good for earbuds (same output as the common PCM5102A boards); not strong enough for big headphones. D = plug detect. |
| Haptics | DRV2605L + LRA+ / LRA− pads | Glue the LRA motor on the back of the board near its pads. |
| Controls | 36 mm touch wheel (3 pads + centre pad) on the front copper, ACTION (right side) and BACK (left side) buttons, RESET and BOOT buttons on the back | Wheel pattern from todbot's touchwheel0 (MIT licence), made bigger. |

## GPIO map (also in `board_mavrik_revA.h`)

| GPIO | Use | GPIO | Use |
|---|---|---|---|
| 0 | BOOT button | 15 / 16 / 17 | Mic SCK / WS / SD (TDM, SCK = 128 × sample rate) |
| 1 | Battery level (half the battery voltage) | 18 / 21 / 38 | Sound out BCLK / LRCK / DOUT (amp + DAC share them) |
| 2 | Amp on/off | 19 / 20 | USB D− / D+ |
| 3 | Haptics on/off | 39 / 40 | I2C SDA / SCL (DRV2605L) |
| 4 / 5 / 6 / 7 | Touch wheel A / B / C / centre | 41 / 42 / 47 | microSD CLK / CMD / D0 (1-bit SD mode) |
| 8 | ACTION button | 48 | microSD card-detect |
| 9 / 10 / 11 / 12 | Screen DC / CS / MOSI / SCK | 43 (TXD0) | Headphone plug detect (through 1 kΩ) |
| 13 | Screen backlight dimming | 44 (RXD0) | BACK button |
| 14 | Headphone DAC unmute | | |

Free for later: GPIO 45 and 46 (strapping pins: only use them as outputs after boot). GPIO 35–37 are used by the PSRAM inside the module: never use them.

## What was checked (26 Nov, overnight)

1. **Every chip's pins against its datasheet:** ESP32-S3 module (boot pins, reset delay, USB), USB-C (CC resistors 5.1 kΩ), USBLC6, MCP73831 (500 mA set by 2 kΩ), AO3401A power switch (direction of its built-in diode), SS14, AP2112K, MAX98357A, PCM5102A (I2S format, mute, filter caps), DRV2605L, ICS-52000 (CONFIG pin to 3.3 V, 100 kΩ on the data line, the chain order), microSD (pull-ups on CMD and D0–D3), the screen's 10 pins, all four MOSFET/diode pinouts.
2. **Every pad on the board against the circuit:** 91 parts, 0 differences.
3. **Design check (DRC):** 0 errors, 0 unconnected.
4. **LCSC part numbers:** every chip and connector code was looked up and matches the right part and package.
5. **Fixes made during the check:**
   - The old microSD socket (Würth 693072010801) turned out to be a **hinged** socket that is loaded from the top, so it could never take a card through the case edge. It is replaced by the Molex 104031-0811, which slides in from the edge, is in stock at LCSC, is lower (1.42 mm), and adds card-detect.
   - The inner ground layer was running under the Wi-Fi antenna (the library keep-out skips inner layers). It is cleared now, so Wi-Fi range is not cut.
   - The board was re-routed for the new socket (the autorouter routed every signal), then three spots were finished by hand: the DAC's charge-pump capacitor C21 had its ground pad boxed in, so the right headphone signal now hops over it on the front layer; the ESP32 module's big centre ground pad got two vias down to the ground plane (placed just outside the touch wheel); and the USB-C shell pads are now fully joined to ground.
   - Labels cleaned up: no text on pads or off the edge, and the wire pads are labelled (BAT+/−, SPK+/−, LRA+/−, headphone L/R/G/D).

## Before ordering (quick checks, about 15 minutes)

1. **Screen ribbon contact side.** The FPC socket (Molex 200528-0100) touches the ribbon from below. Look at the screen's ribbon end: after it wraps 180° around the tongue edge, the gold contacts must face the board. If they would face away, swap J4 for a top-contact 1.0 mm 10-pin FPC socket with the same footprint.
2. **Pin 1 of the mics.** Open the 3D/assembly preview on JLCPCB after uploading and check the ICS-52000 dot matches the footprint's pin 1 mark (footprint drawn from the datasheet).
3. **Parts with no LCSC stock code:** only J4 (screen FPC socket). Order it through JLC's global sourcing, or solder it by hand.
4. **Upload:** `mavrik_pocket_gerbers.zip` → 4 layers, 0.8 mm thick, any colour, "Specify layer sequence: no". Then assembly: `mavrik_pocket_BOM_JLC.csv` + `mavrik_pocket_CPL_JLC.csv`, **assemble the bottom side**.
5. **Rotations:** in JLC's placement preview, check the ESP32 module, USB-C, microSD and the two side buttons face the board edges as in `board_back.png`.
6. **Touch wheel:** after the board arrives, re-tune `TOUCH_WHEEL_OFFSET_DEG` and `TOUCH_THRESHOLD` in the firmware (the pattern is larger and under a 3.3 mm cap).

## Case (Onshape) changes for this board

Target thickness **T = 8.4 mm**:

| Layer (front → back) | mm |
|---|---|
| Front wall | 1.0 |
| Screen | 2.1 |
| Gap | 0.2 |
| Board (its front face is 3.3 mm behind the case front) | 0.8 |
| Back-side parts (tallest 3.2) | 3.2 |
| Back cover | 1.0 |
| **Total** | **8.3 → set T = 8.4** |

Behind the screen the battery takes the board's place: 1.0 + 2.1 + 0.2 + 4.0 (403450 battery) + 1.0 = 8.3 mm. The 523450 (5.0 mm) is too thick for 8.4; with it, T = 9.4.

Changes:
- **Battery:** 403450 (34 × 50 × 4.0 mm, ~1000 mAh, with protection board) in the board's top-left cut-out.
- **Walls:** front wall and back cover 1.0 mm.
- **Screw posts:** move the top-right post to the right-middle (29.3, 0). The Ø5 posts pass through the board's Ø5.6 holes and run from the front wall to the back cover: height = T − 2.0 = **6.4 mm** at T = 8.4. Give each post a **Ø6.6 shoulder 2.3 mm tall** at its base, so the board sits on it with its front face 3.3 mm behind the case front. On the inside of the back cover, add a **ring (Ø6.6 outside, Ø5.4 inside, 3.2 mm tall)** around each screw hole: it presses the board down onto the shoulders when you screw the cover on. Hole Ø2.2 in the posts, Ø2.9 + countersink in the cover.
- **Wheel cap:** a plastic disc filling the Ø38 hole, 3.3 mm thick, so it rests on the board's front copper.
- **Openings on the bottom edge** (centre heights measured from the case front): USB-C at x = +10, 9.2 × 3.4 pill, centre 5.7 mm deep; microSD at x = −12.2, 12 × 1.8 slot, centre 4.8 mm deep, with a small fingernail notch (the card stands out about 0.5 mm when fully in).
- **Side buttons** at y = +6.8: ACTION on the right, BACK on the left, plunger centre 4.8 mm deep. Add a small plastic button in the wall for each.
- **Mic holes:** Ø1.0 in the front at (±24, −8) and (±24, −34). Add a short tube (Ø2.6 outside) from the front wall down to the board around each one (or a foam ring) so sound goes into the mic, not into the case.
- **Speaker:** the Ø40 speaker does not fit at 8.4 mm. Use a small rectangular one, ≤ 3.0 mm thick (for example 15 × 11 × 3 mm), glued on the back of the board in the empty area under the wheel, with a side grille near it. Two thin wires to SPK+/SPK−.
- **LRA motor:** needs ≤ 3.2 mm. The 0832 type (8 × 3.2) fits; if yours measures 4 mm with its foam, peel the foam or use an 0825 type.
- **Screen ribbon:** keep about 1 mm free inside the right wall where the ribbon wraps around.

## Files

| File | What |
|---|---|
| `KiCad project/` | Board, schematic, project, and the custom library (touch wheel, mic). Open the `.kicad_pro`. |
| `mavrik_pocket_gerbers.zip` | Upload this to JLCPCB. |
| `mavrik_pocket_BOM_JLC.csv`, `mavrik_pocket_CPL_JLC.csv` | Parts list and positions for JLC assembly. |
| `mavrik_pocket_schematic.pdf` | The circuit. |
| `mavrik_pocket_board.step` | 3D board for Onshape (import it into the case). |
| `board_front.png`, `board_back.png` | Pictures of both sides. |
| `board_mavrik_revA.h` | Pin map for the firmware. |
| `DRC_report.txt` | KiCad's design-check report. |

## Notes left in the DRC report (all harmless)

- **"Library not in configuration" (many):** only because this computer had no global KiCad library list. On your Mac they go away.
- **One "copper sliver":** the pointed tips of the touch-wheel spirals. That is the pattern's design (same as todbot's boards); JLC makes it fine.
