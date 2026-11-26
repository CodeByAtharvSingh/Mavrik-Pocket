# Mavrik Pocket — "Halo" case for the Rev A board. FILAMENT-PRINTER (FDM, 0.4 mm nozzle) VERSION:
# nothing thinner than ~0.6 mm side to side, engraving lines 0.5 mm or wider.
# Concept (Mavrik Pocket canvas, Exterior board): one sheet of glass over screen AND wheel, a flat band
# with a thin chamfer at both edges, an orange Action button as the only colour on the side, and a calm
# back: magnet ring, a small centre mark, the MAVRIK wordmark and a dotted speaker grille.
#
# Coordinates as in the user's Onshape Part Studio: z = 0 is the FRONT face, z grows to the back.
# x, y as in Onshape's Top view (= looking from the BACK). Front-view x = -x here.
import cadquery as cq, math, os

T = 8.4
W, H, R = 68.4, 98.0, 4.0          # outline, every corner radius shares one centre
WALL = 1.0                          # band wall
GLASS_T = 1.0                       # front glass (1 mm smoked acrylic, laser cut)
GLASS_LIP = 0.8                     # band visible around the glass (0.8 so it prints with a 0.4 nozzle)
COVER = 1.0
GAP = 0.2
Z_BOARD_F, Z_BOARD_B = 3.3, 4.1
Z_COVER_IN = T - COVER              # 7.4
DISP_DY = -0.9                      # screen 0.9 mm lower (R4 corner clearance)
WHEEL = (0.0, -21.0)
OUT = 'halo_fdm'
os.makedirs(OUT, exist_ok=True)
FONT = '/usr/share/fonts/opentype/inter/Inter-Bold.otf'
if not os.path.exists(FONT):
    FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'

fx = lambda x_front: -x_front

def rrect(w, h, r, z0, z1, cx=0, cy=0):
    return cq.Workplane('XY').workplane(offset=z0).center(cx, cy).rect(w, h).extrude(z1 - z0).edges('|Z').fillet(r)

def ring(r_out, r_in, z0, z1, cx, cy):
    return cq.Workplane('XY').workplane(offset=z0).center(cx, cy).circle(r_out).circle(r_in).extrude(z1 - z0)

def bar(x0, y0, x1, y1, w, z0, z1):
    """a straight bar of width w from (x0,y0) to (x1,y1)"""
    L = math.hypot(x1 - x0, y1 - y0); a = math.degrees(math.atan2(y1 - y0, x1 - x0))
    return (cq.Workplane('XY').box(L, w, z1 - z0, centered=(True, True, False))
            .rotate((0, 0, 0), (0, 0, 1), a).translate(((x0 + x1) / 2, (y0 + y1) / 2, z0)))

# ================================================================== BAND (main body)
band = (cq.Workplane('XY').rect(W, H).extrude(T).edges('|Z').fillet(R)
        .faces('<Z').edges().chamfer(0.2).faces('>Z').edges().chamfer(0.3))
band = band.cut(rrect(W - 2*WALL, H - 2*WALL, R - WALL, -1, T + 1))                                   # open front and back
band = band.cut(rrect(W - 2*GLASS_LIP, H - 2*GLASS_LIP, R - GLASS_LIP, -1, GLASS_T))                   # glass rebate
band = band.cut(rrect(W - 2*WALL, H - 2*WALL, R - WALL, -1, T + 1))

# ---- screen holders (the screen is also taped to the glass)
band = band.union(cq.Workplane('XY').box(64.0, 1.0, Z_BOARD_F - GLASS_T, centered=(True, True, False)).translate((0, 3.9 + DISP_DY, GLASS_T)))
band = band.union(cq.Workplane('XY').box(1.0, H/2 - WALL - (11.0 + DISP_DY) + 0.3, 3.1 - GLASS_T, centered=(True, False, False))
                  .translate((28.2, 11.0 + DISP_DY, GLASS_T)))                                          # side stop, hangs from the top wall
for x in (-12.0, 12.0):                                                                                 # top stops
    band = band.union(cq.Workplane('XY').box(4.0, 1.7, 3.1 - GLASS_T, centered=(True, False, False)).translate((x, 46.6, GLASS_T)))

# ---- screw posts, each tied to the band by webs (above and below the board)
POSTS = [(27.8, -42.6), (-27.8, -42.6), (29.3, 0.0), (-29.3, 0.0)]
for (x, y) in POSTS:
    band = band.union(cq.Workplane('XY').workplane(offset=GLASS_T).center(x, y).circle(3.3).extrude(Z_BOARD_F - GLASS_T))
    band = band.union(cq.Workplane('XY').workplane(offset=GLASS_T).center(x, y).circle(2.5).extrude(Z_BOARD_B - GLASS_T))      # through the board hole
    band = band.union(cq.Workplane('XY').workplane(offset=Z_BOARD_B - 0.01).center(x, y).circle(2.2).extrude(Z_COVER_IN - Z_BOARD_B + 0.01))   # slimmer above the board, so the cover ring can be thicker
    if abs(y) < 1:   # middle posts: straight to the side wall
        x1, y1 = math.copysign(W/2 - 0.6, x), y
    else:            # bottom posts: diagonally into the corner
        x1, y1 = math.copysign(W/2 - 1.5, x), -H/2 + 1.5
    for (z0, z1) in ((GLASS_T, Z_BOARD_F), (Z_BOARD_B + 0.05, Z_COVER_IN)):
        band = band.union(bar(x, y, x1, y1, 1.6, z0, z1))
    band = band.cut(cq.Workplane('XY').workplane(offset=GLASS_T + 0.6).center(x, y).circle(1.1).extrude(T))
# keep the webs out of the board's holes' ring: the board sits on the shoulders only
# (webs above the board start 0.05 above its back face)

# ---- wheel collar (holds the wheel disc centred under the glass) with spokes to the band,
#      and arms that carry the four mic tubes
cx, cy = WHEEL
band = band.union(ring(20.0, 19.2, GLASS_T, Z_BOARD_F - 0.05, cx, cy))
SP_Z = (GLASS_T, GLASS_T + 1.0)
band = band.union(bar(19.6, cy, W/2 - 0.6, cy, 1.2, *SP_Z)).union(bar(-19.6, cy, -(W/2 - 0.6), cy, 1.2, *SP_Z))
band = band.union(bar(0, cy - 19.6, 0, -H/2 + 0.6, 1.2, *SP_Z))
MICS = [(24, -8), (-24, -8), (24, -34), (-24, -34)]
for sx in (24, -24):
    band = band.union(bar(sx, -34, sx, -8, 1.0, *SP_Z))
for (x, y) in MICS:
    band = band.union(cq.Workplane('XY').workplane(offset=GLASS_T).center(x, y).circle(1.3).extrude(Z_BOARD_F - 0.05 - GLASS_T))
    band = band.cut(cq.Workplane('XY').workplane(offset=GLASS_T - 0.1).center(x, y).circle(0.6).extrude(3))

# ---- bottom edge: USB-C and microSD
usb_z = Z_BOARD_B + 3.16/2
band = band.cut(cq.Workplane('XY').box(9.2, 4.0, 3.4).edges('|Y').fillet(1.6).translate((fx(10.0), -48.5, usb_z)))
band = band.cut(cq.Workplane('XY').box(10.4, 0.4, T, centered=(True, True, False)).translate((fx(10.0), -H/2 + WALL, usb_z - 1.8)))      # 0.2 deep: leaves 0.8 of wall
sd_z = Z_BOARD_B + 0.75
band = band.cut(cq.Workplane('XY').box(12.0, 3.2, 1.5).translate((fx(-12.2), -48.5, sd_z)))
scoop = cq.Workplane('YZ').workplane(offset=fx(-12.2) - 6.0).center(-H/2, T).circle(3.0).extrude(12.0)   # same width as the card slot
band = band.cut(scoop)

# ---- side buttons: separate pill buttons (Action = orange, front-view right; Back = left)
BTN_Y, BTN_Z = 6.8, Z_BOARD_B + 0.68
PILL_L, PILL_H = 9.0, 4.0
FL_L, FL_H, FL_T = 10.6, 5.2, 0.3
for s in (-1, 1):
    xin = s * (W/2 - WALL)
    band = band.cut(cq.Workplane('XY').box(0.35 + 0.01, FL_L + 0.3, FL_H + 0.3).translate((xin + s*0.175, BTN_Y, BTN_Z)))      # pocket for the flange
    band = band.cut(cq.Workplane('YZ').workplane(offset=-W/2 - 1).center(BTN_Y, BTN_Z).slot2D(PILL_L + 0.2, PILL_H + 0.2, 0).extrude(W + 2)
                    .intersect(cq.Workplane('XY').box(1.2, 30, 30).translate((s * (W/2 - 0.3), BTN_Y, BTN_Z))))

def pill_button(s):
    xin = s * (W/2 - WALL)
    flange = cq.Workplane('XY').box(FL_T, FL_L, FL_H).edges('|X').fillet(1.0).translate((xin + s*(0.02 + FL_T/2), BTN_Y, BTN_Z))
    cap = (cq.Workplane('YZ').workplane(offset=0).slot2D(PILL_L, PILL_H, 0).extrude(1.03)
           .faces('>X').edges().fillet(0.35))
    if s < 0: cap = cap.mirror('YZ')
    cap = cap.translate((s * (W/2 - WALL + 0.32), BTN_Y, BTN_Z))
    nub = cq.Workplane('YZ').circle(0.6).extrude(0.21).translate((0, BTN_Y, BTN_Z))
    nub = nub.mirror('YZ').translate((xin + s*0.02, 0, 0)) if s > 0 else nub.translate((xin + s*0.02, 0, 0))
    return flange.union(cap).union(nub)
action_btn = pill_button(-1)   # front-view right
back_btn = pill_button(+1)     # front-view left

# ---- screen ribbon relief (front-view right wall)
band = band.cut(cq.Workplane('XY').box(0.31, 16.0, 4.0, centered=(True, True, False)).translate((fx(W/2 - WALL + 0.15), 25.0 + DISP_DY, GLASS_T + 0.2)))

# ---- lip that holds the cover's top edge
band = band.union(cq.Workplane('XY').box(59.0, 1.4, 0.4, centered=(True, True, False)).translate((0, H/2 - WALL - 0.7, T - 0.4)))

# ================================================================== FRONT GLASS
GW, GH, GR = W - 2*GLASS_LIP - 0.2, H - 2*GLASS_LIP - 0.2, R - GLASS_LIP - 0.1
glass = rrect(GW, GH, GR, 0, GLASS_T)
for (x, y) in MICS:
    glass = glass.cut(cq.Workplane('XY').workplane(offset=-1).center(x, y).circle(0.5).extrude(3))

# ================================================================== WHEEL DISC (sits under the glass)
disc = cq.Workplane('XY').workplane(offset=GLASS_T).center(*WHEEL).circle(19.0).extrude(Z_BOARD_F - 0.05 - GLASS_T)
DEPTH = 0.3
fp = cq.Plane(origin=(WHEEL[0], WHEEL[1], GLASS_T), xDir=(-1, 0, 0), normal=(0, 0, -1))   # local x,y = front view
def front(): return cq.Workplane(fp)
cuts = [front().circle(18.2).circle(17.6).extrude(-DEPTH),                       # the halo hairline
        front().circle(6.05).circle(5.55).extrude(-DEPTH)]                          # centre ring
for i in range(20):                                                               # 20 detent marks
    w = 0.7 if i % 5 == 0 else 0.5
    cuts.append(front().center(0, 16.35).rect(w, 1.1).extrude(-DEPTH)
                .rotate((WHEEL[0], WHEEL[1], 0), (WHEEL[0], WHEEL[1], 1), i * 18))
for dy in (-1.3, 0.0, 1.3):      # menu: three bars (cleaner than letters at this size, and printable)
    cuts.append(front().center(0, 12.0 + dy).rect(2.8, 0.6).extrude(-DEPTH))
def tri(cx, cy, size, pointing):   # filled triangle in front-view coords
    s = size
    pts = [(cx - s/2, cy + s/2), (cx - s/2, cy - s/2), (cx + s/2, cy)] if pointing > 0 else [(cx + s/2, cy + s/2), (cx + s/2, cy - s/2), (cx - s/2, cy)]
    return front().polyline(pts).close().extrude(-DEPTH)
cuts += [tri(-13.0, 0, 2.2, -1), tri(-11.0, 0, 2.2, -1)]          # previous (front-view left)
cuts += [tri(11.0, 0, 2.2, 1), tri(13.0, 0, 2.2, 1)]              # next
cuts += [tri(-1.3, -12.0, 2.2, 1),
         front().center(1.1, -12.0).rect(0.6, 2.2).extrude(-DEPTH), front().center(2.4, -12.0).rect(0.6, 2.2).extrude(-DEPTH)]   # play/pause
disc_blank = disc
for c in cuts:
    disc = disc.cut(c)

# ================================================================== BACK COVER
cw, ch, cr = W - 2*WALL - 2*GAP, H - 2*WALL - 2*GAP, R - WALL - GAP
cover = rrect(cw, ch, cr, Z_COVER_IN, T)
cover = cover.faces('>Z').edges().chamfer(0.2)
cover = cover.cut(cq.Workplane('XY').box(59.8, 1.6, 1.2, centered=(True, True, False)).translate((0, ch/2 - 0.8, T - 0.6)))   # step under the lip (0.2 clearance for FDM)
for (x, y) in POSTS:
    cover = cover.cut(cq.Workplane('XY').workplane(offset=Z_COVER_IN - 1).center(x, y).circle(1.45).extrude(3))
    cover = cover.cut(cq.Workplane('XY').workplane(offset=T).center(x, y).circle(2.4).workplane(offset=-0.95).circle(1.45).loft(combine=True))
    cover = cover.union(ring(3.3, 2.4, Z_BOARD_B + 0.05, Z_COVER_IN + 0.01, x, y))
    # notch in the ring where the band's web passes above the board
    x1, y1 = ((math.copysign(W/2 - 0.6, x), y) if abs(y) < 1 else (math.copysign(W/2 - 1.5, x), -H/2 + 1.5))
    cover = cover.cut(bar(x, y, x1, y1, 2.0, Z_BOARD_B, Z_COVER_IN))
cover = cover.cut(scoop)

# magnet ring: a MagSafe-type steel/magnet ring sits in a pocket on the INSIDE, so the back stays one smooth surface
MAG = (0.0, 10.0); MAG_OD, MAG_ID, MAG_T = 54.0, 46.0, 0.6   # 2 mm higher than the resin version: keeps the ring line clear of the screw countersinks
cover = cover.cut(ring(MAG_OD/2, MAG_ID/2, Z_COVER_IN - 0.1, Z_COVER_IN + MAG_T, *MAG))

# outside face: hairline around the ring, the centre mark, the wordmark and the speaker dots
ENG = 0.3
bp = cq.Plane(origin=(0, 0, T), xDir=(1, 0, 0), normal=(0, 0, 1))    # back view, reads correctly from behind
def back(): return cq.Workplane(bp)
cover_blank = cover
eng_tools = [back().center(*MAG).circle(MAG_OD/2 + 0.95).circle(MAG_OD/2 + 0.4).extrude(-ENG),
             back().center(*MAG).circle(2.5).circle(1.95).extrude(-ENG),
             back().center(*MAG).circle(0.8).extrude(-ENG)]
for t in eng_tools:
    cover = cover.cut(t)
# MAVRIK, wide letter spacing, cap height about 2.4 mm
letters = 'MAVRIK'; size = 4.0; track = 1.7
glyphs = [back().text(ch_, size, -ENG, font='Inter', fontPath=FONT, halign='left', valign='bottom') for ch_ in letters]
widths = [g.val().BoundingBox().xlen for g in glyphs]
total = sum(widths) + track * (len(letters) - 1)
xpos = -total / 2
WORD_Y = MAG[1] - MAG_OD/2 - 5.2
for g, wdt in zip(glyphs, widths):
    bb = g.val().BoundingBox()
    t = g.translate((xpos - bb.xmin, WORD_Y - (bb.ymin + bb.ymax)/2, 0)); eng_tools.append(t)
    cover = cover.cut(t)
    xpos += wdt + track
# speaker dots (speaker 15 x 11 x 3 glued on the board at front-view (2.2, -29.5), facing the cover)
GRILLE_Y = -29.5
for row in (-0.9, 0.9):
    for i in range(5):
        cover = cover.cut(cq.Workplane('XY').workplane(offset=Z_COVER_IN - 1).center(-3.6 + i*1.8, GRILLE_Y + row).circle(0.5).extrude(3))
cover = cover.union(cq.Workplane('XY').workplane(offset=Z_COVER_IN - 0.3).center(0, GRILLE_Y).rect(10.4, 5.6).rect(9.0, 4.2).extrude(0.31))

# ================================================================== FALLBACK (no acrylic): printed front plate
plate = rrect(GW, GH, GR, 0, GLASS_T)
plate = plate.cut(rrect(50.7, 38.4, 2.0, -1, 2, 0, 26.0 + DISP_DY))
plate = plate.cut(cq.Workplane('XY').workplane(offset=-1).center(*WHEEL).circle(19.2).extrude(3))
for (x, y) in MICS:
    plate = plate.cut(cq.Workplane('XY').workplane(offset=-1).center(x, y).circle(0.6).extrude(3))
# 0.1 mm shorter than the gap: room for a thin double-sided tape that sticks the disc to the board,
# so it can't drop out of the front (the plate's hole is bigger than the disc)
TALL = Z_BOARD_F - 0.15
disc_tall = cq.Workplane('XY').center(*WHEEL).circle(19.0).extrude(TALL)
for c in cuts:
    disc_tall = disc_tall.cut(c.translate((0, 0, -GLASS_T)))

# ================================================================== black mask for the back of the glass (vinyl sticker or paint)
mask = rrect(GW, GH, GR, GLASS_T, GLASS_T + 0.1)
mask = mask.cut(rrect(50.7, 38.4, 2.0, 0, 2, 0, 26.0 + DISP_DY))
mask = mask.cut(cq.Workplane('XY').center(*WHEEL).circle(19.0).extrude(3))
for (x, y) in MICS:
    mask = mask.cut(cq.Workplane('XY').center(x, y).circle(0.8).extrude(3))
cq.exporters.export(mask.section(GLASS_T + 0.05), f'{OUT}/glass_back_mask_sticker.dxf')

# inlays, only for the pictures (engraving filled with colour)
def inlay(blank, tools):
    out = None
    for t in tools:
        i = blank.intersect(t)
        out = i if out is None else out.union(i)
    return out
os.makedirs('fit_halo_fdm', exist_ok=True)
cq.exporters.export(inlay(disc_blank, cuts[:1]), 'fit_halo_fdm/disc_halo.stl', tolerance=0.01)
cq.exporters.export(inlay(disc_blank, cuts[1:]), 'fit_halo_fdm/disc_marks.stl', tolerance=0.01)
cq.exporters.export(inlay(cover_blank, eng_tools), 'fit_halo_fdm/cover_marks.stl', tolerance=0.01)
cq.exporters.export(mask, 'fit_halo_fdm/mask.stl', tolerance=0.01)
disc_tall_blank = cq.Workplane('XY').center(*WHEEL).circle(19.0).extrude(TALL)
cq.exporters.export(inlay(disc_tall_blank, [c.translate((0, 0, -GLASS_T)) for c in cuts[:1]]), 'fit_halo_fdm/fb_disc_halo.stl', tolerance=0.01)
cq.exporters.export(inlay(disc_tall_blank, [c.translate((0, 0, -GLASS_T)) for c in cuts[1:]]), 'fit_halo_fdm/fb_disc_marks.stl', tolerance=0.01)

# ================================================================== export
parts = {'band': band, 'front_glass': glass, 'wheel_disc': disc, 'back_cover': cover,
         'button_action': action_btn, 'button_back': back_btn,
         'fallback_front_plate': plate, 'fallback_wheel_disc': disc_tall}
for n, p in parts.items():
    cq.exporters.export(p, f'{OUT}/{n}.step')
    cq.exporters.export(p, f'{OUT}/{n}.stl', tolerance=0.01, angularTolerance=0.08)
    s = p.val(); print(f'{n:22s} valid {s.isValid()} solids {len(p.solids().vals())} vol {s.Volume():.0f}')
cq.exporters.export(glass.section(GLASS_T/2), f'{OUT}/front_glass_lasercut.dxf')
asm = cq.Assembly()
for n, c in [('band', (0.2, 0.21, 0.23)), ('front_glass', (0.05, 0.05, 0.06)), ('wheel_disc', (0.86, 0.86, 0.88)),
             ('back_cover', (0.2, 0.21, 0.23)), ('button_action', (1.0, 0.48, 0.12)), ('button_back', (0.2, 0.21, 0.23))]:
    asm.add(parts[n], name=n, color=cq.Color(*c))
asm.save(f'{OUT}/mavrik_pocket_halo.step')

# ================================================================== print-ready STLs (one file per part, flat on its best face)
os.makedirs(f'{OUT}/print_ready', exist_ok=True)
def flat(p, rot=None):
    if rot: p = p.rotate((0, 0, 0), rot[0], rot[1])
    bb = p.val().BoundingBox()
    return p.translate((-(bb.xmin + bb.xmax) / 2, -(bb.ymin + bb.ymax) / 2, -bb.zmin))
PRINT = {   # name = what to choose at the print service. Each one is one upload, one colour.
    '1_band_BLACK': flat(band),                                             # front face down
    '2_back_cover_BLACK': flat(cover.rotate((0, 0, 0), (1, 0, 0), 180)),    # outside face down
    '3_front_plate_BLACK': flat(plate),                                     # front face down
    '4_wheel_disc_LIGHT-GREY': flat(disc_tall),                             # touch face down
    '5_button_action_ORANGE': flat(action_btn, ((0, 1, 0), -90)),           # cap face down
    '6_button_back_BLACK': flat(back_btn, ((0, 1, 0), 90)),                 # cap face down
    'later_with_acrylic_glass/wheel_disc_under_glass_GREY': flat(disc),
}
os.makedirs(f'{OUT}/print_ready/later_with_acrylic_glass', exist_ok=True)
for f in os.listdir(f'{OUT}/print_ready'):
    if f.endswith('.stl'): os.remove(f'{OUT}/print_ready/{f}')
for n, p in PRINT.items():
    cq.exporters.export(p, f'{OUT}/print_ready/{n}.stl', tolerance=0.01, angularTolerance=0.08)
    bb = p.val().BoundingBox()
    print(f'print_ready/{n}.stl  {bb.xlen:.1f} x {bb.ylen:.1f} x {bb.zlen:.1f} mm')
