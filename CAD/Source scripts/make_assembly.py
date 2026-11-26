# Mavrik Pocket: full assembly = Halo filament case + Rev A board with its parts + screen, battery,
# speaker, microSD card and magnet ring. Same coordinates as the case (z = 0 is the front face).
# Writes asm/*.step (one per item) and asm/00_full_assembly.step (everything, with colours).
import cadquery as cq, json, os
T = 8.4; ZF = 3.3; ZB = 4.1
fx = lambda x: -x
os.makedirs('asm', exist_ok=True)

# ---- the board: real outline and holes, 0.8 mm
bo = json.load(open('board_outline.json'))
board = cq.Workplane('XY').workplane(offset=ZF).polyline([(fx(x), y) for x, y in bo['outlines'][0]]).close().extrude(ZB - ZF)
for h in bo['holes']:
    board = board.cut(cq.Workplane('XY').workplane(offset=ZF - 1).polyline([(fx(x), y) for x, y in h]).close().extrude(3))

# ---- parts on the back of the board: every footprint as a block of its real height
parts = json.load(open('parts.json'))
H = {'U1': 3.15, 'J1': 3.26, 'J3': 1.45, 'J4': 2.0, 'SW1': 2.1, 'SW2': 2.1, 'SW3': 1.4, 'SW4': 1.4, 'D1': 2.3, 'U2': 1.45,
     'U3': 1.25, 'U4': 1.25, 'U5': 0.8, 'U6': 1.2, 'U7': 1.1, 'Q1': 1.2, 'Q2': 1.2, 'D2': 0.8}
metal, chips, passives = [], [], []
for r, p in parts.items():
    if p['side'] != 'B' or r.startswith('TP'): continue
    x0, x1, y0, y1 = p['x0'], p['x1'], p['y0'], p['y1']
    if r == 'U1': x0, x1, y0, y1 = -32.6, -7.1, -30.0, -12.0
    h = H.get(r, 1.0 if r.startswith(('C', 'R', 'MK', 'L')) else 1.2)
    b = cq.Workplane('XY').box(x1 - x0 - 0.5, y1 - y0 - 0.5, h, centered=False).translate((fx(x1) + 0.25, y0 + 0.25, ZB)).val()
    (metal if r in ('U1', 'J1', 'J3', 'MK1', 'MK2', 'MK3', 'MK4') else passives if r[0] in 'CR' else chips).append(b)

items = {   # name: (shape, colour)
    'pcb_rev_a': (board.val(), (0.05, 0.05, 0.06)),
    'pcb_parts_metal': (cq.Compound.makeCompound(metal), (0.75, 0.76, 0.78)),
    'pcb_parts_chips': (cq.Compound.makeCompound(chips), (0.12, 0.12, 0.13)),
    'pcb_parts_passives': (cq.Compound.makeCompound(passives), (0.62, 0.52, 0.38)),
    'ref_screen_st7789_2in4': (cq.Workplane('XY').box(60.26, 42.72, 2.1, centered=False).translate((fx(32.78), 4.65 - 0.9, 1.0)).val(), (0.03, 0.03, 0.04)),
    'ref_battery_403450': (cq.Workplane('XY').box(50, 34, 4.0, centered=False).translate((fx(17.1), 12.0, 3.3)).val(), (0.62, 0.66, 0.70)),
    'ref_speaker_15x11x3': (cq.Workplane('XY').box(15, 11, 3.0, centered=False).translate((fx(2.2 + 7.5), -29.5 - 5.5, ZB)).val(), (0.75, 0.30, 0.25)),
    'ref_microsd_card': (cq.Workplane('XY').box(11, 15, 0.8, centered=False).translate((fx(-12.2 + 5.5), -49.5, ZB + 0.35)).val(), (0.15, 0.25, 0.6)),
    'ref_magnet_ring': (cq.Workplane('XY').workplane(offset=T - 1.0).center(0, 10.0).circle(27.0 - 0.15).circle(23.0 + 0.15).extrude(0.6).val(), (0.55, 0.56, 0.6)),
}
case = {  # the filament (FDM) print set
    'band': ('halo_fdm/band.step', (0.10, 0.10, 0.11)),
    'back_cover': ('halo_fdm/back_cover.step', (0.10, 0.10, 0.11)),
    'front_plate': ('halo_fdm/fallback_front_plate.step', (0.10, 0.10, 0.11)),
    'wheel_disc': ('halo_fdm/fallback_wheel_disc.step', (0.80, 0.81, 0.82)),
    'button_action': ('halo_fdm/button_action.step', (1.0, 0.45, 0.08)),
    'button_back': ('halo_fdm/button_back.step', (0.10, 0.10, 0.11)),
}
asm = cq.Assembly(name='Mavrik_Pocket')
for n, (f, c) in case.items():
    asm.add(cq.importers.importStep(f), name=n, color=cq.Color(*c))
for n, (s, c) in items.items():
    cq.exporters.export(cq.Workplane('XY').add(s), f'asm/{n}.step')
    asm.add(cq.Workplane('XY').add(s), name=n, color=cq.Color(*c))
asm.save('asm/00_full_assembly.step')
json.dump({n: c for n, (s, c) in items.items()} | {n: c for n, (f, c) in case.items()}, open('asm/colours.json', 'w'))
print('ok', len(metal), len(chips), len(passives))
