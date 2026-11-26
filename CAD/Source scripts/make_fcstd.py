# Run inside FreeCAD 1.0 (GUI offscreen, so the colours get saved): builds Mavrik_Pocket_Assembly.FCStd
import FreeCAD as App, Part, json, os
D = '/tmp/claude-0/-home-claude/cd9607f4-2f44-59d5-9cc7-56b09035f2ae/scratchpad/cad/'
OUT = D + 'asm/Mavrik_Pocket_Assembly.FCStd'
col = json.load(open(D + 'asm/colours.json'))
doc = App.newDocument('Mavrik_Pocket_Assembly')
doc.Comment = 'Mavrik Pocket: Halo case (filament print set) + Rev A main board, screen, battery, speaker, microSD, magnet ring. 68.4 x 98 x 8.4 mm. z = 0 is the front face.'
groups = {'Case': doc.addObject('App::DocumentObjectGroup', 'Case_print_these'),
          'Elec': doc.addObject('App::DocumentObjectGroup', 'Electronics')}
case = [('band', 'halo_fdm/band.step'), ('back_cover', 'halo_fdm/back_cover.step'),
        ('front_plate', 'halo_fdm/fallback_front_plate.step'), ('wheel_disc', 'halo_fdm/fallback_wheel_disc.step'),
        ('button_action', 'halo_fdm/button_action.step'), ('button_back', 'halo_fdm/button_back.step')]
elec = [(n, f'asm/{n}.step') for n in ['pcb_rev_a', 'pcb_parts_metal', 'pcb_parts_chips', 'pcb_parts_passives',
                                       'ref_screen_st7789_2in4', 'ref_battery_403450', 'ref_speaker_15x11x3',
                                       'ref_microsd_card', 'ref_magnet_ring']]
for g, lst in (('Case', case), ('Elec', elec)):
    for name, f in lst:
        s = Part.Shape(); s.read(D + f)
        o = doc.addObject('Part::Feature', name); o.Shape = s
        groups[g].addObject(o)
        if App.GuiUp:
            import FreeCADGui as Gui
            c = tuple(col[name])
            o.ViewObject.ShapeColor = c
            if name == 'ref_magnet_ring': o.ViewObject.Transparency = 0
doc.recompute()
if App.GuiUp:
    import FreeCADGui as Gui
    v = Gui.activeDocument().activeView()
    v.viewIsometric(); v.fitAll()
doc.saveAs(OUT)
print('SAVED', OUT, len(doc.Objects), 'gui', App.GuiUp)
os._exit(0)
