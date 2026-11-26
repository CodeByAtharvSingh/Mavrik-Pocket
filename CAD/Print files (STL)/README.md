# Mavrik Pocket — Halo case, filament-printer version (26 Nov 2026)

This is the Halo design, made for a normal filament (FDM) printer. Each part is its own file, so you can pick a colour for each one. No acrylic glass needed: a printed black front plate takes its place.

Same size as before: 68.4 × 98 × 8.4 mm, R4 corners. Board, screen, battery, speaker and microSD were all checked inside it: **0 overlaps**. Nothing is thinner than 0.6 mm side to side, so it prints with a normal 0.4 mm nozzle.

## What to upload (the 6 STL files in this folder)

Upload each file on its own, one colour each:

| # | File | Colour | What it is |
|---|---|---|---|
| 1 | `1_band_BLACK.stl` | **Black** | The frame, sides, posts and wheel ring |
| 2 | `2_back_cover_BLACK.stl` | **Black** | The back, with MAVRIK and the magnet ring circle |
| 3 | `3_front_plate_BLACK.stl` | **Black** | The front, with the screen window and wheel hole |
| 4 | `4_wheel_disc_LIGHT-GREY.stl` | **Light grey** (or white) | The touch wheel |
| 5 | `5_button_action_ORANGE.stl` | **Orange** | Action button (right side) |
| 6 | `6_button_back_BLACK.stl` | **Black** | Back button (left side) |

Parts 1, 2, 3 and 6 should be the **same black**, so they match.

**Settings for every file:** PLA · 0.1 mm layers (High Quality) · 50% infill · supports ON if they ask (the band needs them inside).

**Wheel disc only:** if they let you write a note, ask for **100% infill**. Solid plastic makes the touch wheel more sensitive. 50% still works.

The files are already lying on their best face. If the service asks, keep them as they are.

## After printing

1. Poke the 4 tiny mic holes in the front plate and band clear with a pin.
2. **Optional paint:** an orange paint marker in the wheel's outer ring and a silver one in the back's MAVRIK, circle and centre mark. Wipe off the extra with a cloth. This gives the look in the pictures.

## Putting it together

1. Glue the front plate into the front of the band, front face down on the table. Use B-7000 or a few tiny drops of super glue (Fevikwik) on the inside edge.
2. Drop the wheel disc into its ring from the inside, engraved side to the front. Put a piece of **thin double-sided tape** on its back. When the board goes in, the tape sticks the disc to the board so it can't fall out the front. The disc is made 0.1 mm shorter to leave room for the tape.
3. Put the buttons into their pockets from the inside. Orange goes on the right side as you look at the front.
4. Place the screen face down onto the plate, between its holders. Fold the ribbon around the board edge into the connector.
5. Put the board onto the post ledges. The battery goes in the top-left space, and the speaker is glued at its spot.
6. Put the magnet ring sticker (54 mm outside, 46 mm inside, 0.6 mm thick) into the pocket inside the back cover.
7. Slide the cover's top edge under the band's lip, then press it down. Fix it with 4 × **M2.5 × 6 mm flat-head screws**. They cut their own thread in the plastic, so don't overtighten.

## Good to know

- PLA goes soft at about 55 °C. Don't leave it in a hot car or in direct Jaipur sun. For a tougher version later, print the same files in PETG.
- If the cover's top edge is tight under the lip, lightly sand the outside of that thin edge.

## Later: the real glass version (folder `CAD/Laser cut (optional)`)

- `front_glass_lasercut.dxf`: send this to a laser-cutting shop and ask for 1 mm smoked (dark tint) acrylic. It replaces the front plate.
- `glass_back_mask_sticker.dxf`: a black vinyl sticker for the back of the glass.
- `wheel_disc_under_glass_GREY.stl`: the thinner wheel disc that sits under the glass. Print it instead of part 4.

You will need a fresh band for that (part 1), because the plate is glued in.
