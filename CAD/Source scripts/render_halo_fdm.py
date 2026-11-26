import vtk, os
from PIL import Image, ImageDraw, ImageFont

BLACK = (0.10, 0.10, 0.11)
GREY = (0.80, 0.81, 0.82)
ORANGE = (1.0, 0.45, 0.08)
S = {  # file, colour, opacity, specular, specular power
 'band':    ('halo_fdm/band.stl', BLACK, 1.0, 0.30, 18),
 'cover':   ('halo_fdm/back_cover.stl', BLACK, 1.0, 0.25, 15),
 'plate':   ('halo_fdm/fallback_front_plate.stl', BLACK, 1.0, 0.30, 18),
 'disc':    ('halo_fdm/fallback_wheel_disc.stl', GREY, 1.0, 0.25, 15),
 'dhalo':   ('fit_halo_fdm/fb_disc_halo.stl', (1.0, 0.50, 0.12), 1.0, 0.2, 10),
 'dmarks':  ('fit_halo_fdm/fb_disc_marks.stl', (0.42, 0.43, 0.46), 1.0, 0.1, 10),
 'cmarks':  ('fit_halo_fdm/cover_marks.stl', (0.70, 0.71, 0.74), 1.0, 0.3, 20),
 'action':  ('halo_fdm/button_action.stl', ORANGE, 1.0, 0.35, 25),
 'backbtn': ('halo_fdm/button_back.stl', BLACK, 1.0, 0.30, 18),
 'board':   ('fit_halo_fdm/board.stl', (0.06, 0.06, 0.07), 1.0, 0.2, 20),
 'parts':   ('fit_halo_fdm/parts.stl', (0.78, 0.66, 0.35), 1.0, 0.3, 20),
 'screen':  ('fit_halo_fdm/screen.stl', (0.03, 0.03, 0.04), 1.0, 0.2, 20),
 'battery': ('fit_halo_fdm/battery.stl', (0.62, 0.66, 0.70), 1.0, 0.3, 20),
 'speaker': ('fit_halo_fdm/speaker.stl', (0.75, 0.30, 0.25), 1.0, 0.3, 20),
}
SCREEN_Z = 0.999
os.makedirs('halo_fdm_pics', exist_ok=True)

def actor(f, col, op=1.0, spec=0.3, sp=18, offset=(0, 0, 0), xf=None):
    r = vtk.vtkSTLReader(); r.SetFileName(f); r.Update()
    src = r
    if xf is not None:
        t = vtk.vtkTransformPolyDataFilter(); t.SetTransform(xf); t.SetInputConnection(r.GetOutputPort()); t.Update(); src = t
    n = vtk.vtkPolyDataNormals(); n.SetInputConnection(src.GetOutputPort()); n.SetFeatureAngle(30); n.SplittingOn()
    m = vtk.vtkPolyDataMapper(); m.SetInputConnection(n.GetOutputPort())
    a = vtk.vtkActor(); a.SetMapper(m); p = a.GetProperty()
    p.SetColor(*col); p.SetOpacity(op); p.SetSpecular(spec); p.SetSpecularPower(sp); p.SetAmbient(0.20); p.SetDiffuse(0.85)
    a.SetPosition(*offset)
    return a

def screen_actor(offset=(0, 0, 0), z=SCREEN_Z):
    pl = vtk.vtkPlaneSource()   # front-view bottom-left, bottom-right, top-left (model x is mirrored)
    cy, hw, hh = 25.1, 49.66 / 2, 37.42 / 2
    pl.SetOrigin(hw, cy - hh, z); pl.SetPoint1(-hw, cy - hh, z); pl.SetPoint2(hw, cy + hh, z)
    rd = vtk.vtkPNGReader(); rd.SetFileName('halo_pics/screen_ui.png')
    tx = vtk.vtkTexture(); tx.SetInputConnection(rd.GetOutputPort()); tx.InterpolateOn()
    m = vtk.vtkPolyDataMapper(); m.SetInputConnection(pl.GetOutputPort())
    a = vtk.vtkActor(); a.SetMapper(m); a.SetTexture(tx); a.GetProperty().SetLighting(False); a.SetPosition(*offset)
    return a

def window(ren, size):
    rw = vtk.vtkRenderWindow(); rw.SetOffScreenRendering(1); rw.SetAlphaBitPlanes(1); rw.SetMultiSamples(0)
    rw.AddRenderer(ren); rw.SetSize(*size); rw.Render()
    return rw

def save(rw, out):
    w = vtk.vtkWindowToImageFilter(); w.SetInput(rw); w.Update()
    wr = vtk.vtkPNGWriter(); wr.SetFileName(out); wr.SetInputConnection(w.GetOutputPort()); wr.Write(); print(out)

def lights(ren, cam, focal):
    ren.RemoveAllLights()
    for pos, inten in [((cam[0] - 120, cam[1] + 160, cam[2] * 0.6), 0.80), ((cam[0] + 140, cam[1] - 40, cam[2]), 0.40)]:
        l = vtk.vtkLight(); l.SetPosition(*pos); l.SetFocalPoint(*focal); l.SetIntensity(inten); ren.AddLight(l)
    h = vtk.vtkLight(); h.SetLightTypeToHeadlight(); h.SetIntensity(0.40); ren.AddLight(h)

def new_renderer():
    ren = vtk.vtkRenderer(); ren.GradientBackgroundOn(); ren.SetBackground(0.84, 0.85, 0.88); ren.SetBackground2(0.97, 0.97, 0.98)
    ren.SetUseDepthPeeling(1); ren.SetMaximumNumberOfPeels(8); ren.SetUseFXAA(True)
    return ren

def render(names, cam, out, focal=(0, 0, 4.2), up=(0, 1, 0), zoom=1.0, explode=None, screen=True, parallel=False, size=(1600, 1600)):
    ren = new_renderer()
    explode = explode or {}
    nudge = {'dmarks': -0.02, 'dhalo': -0.02, 'cmarks': 0.01}
    owner = {'dmarks': 'disc', 'dhalo': 'disc', 'cmarks': 'cover'}
    for n in names:
        f, col, op, spec, sp = S[n]
        ren.AddActor(actor(f, col, op, spec, sp, (0, 0, explode.get(owner.get(n, n), 0) + nudge.get(n, 0))))
    if screen:
        ren.AddActor(screen_actor((0, 0, explode.get('screen', 0))))
    c = ren.GetActiveCamera(); c.SetFocalPoint(*focal); c.SetPosition(*cam); c.SetViewUp(*up); c.SetViewAngle(22)
    if parallel: c.ParallelProjectionOn()
    ren.ResetCamera(); c.Zoom(zoom)
    lights(ren, cam, focal)
    save(window(ren, size), out)

FRONT = ['band', 'plate', 'disc', 'dhalo', 'dmarks', 'action', 'backbtn', 'cover', 'cmarks', 'board', 'parts', 'screen', 'battery']
BACK = ['band', 'cover', 'cmarks', 'action', 'backbtn']
render(FRONT, (-95, 55, -175), 'halo_fdm_pics/hero_front.png', zoom=1.18)
render(FRONT, (0, 0, -300), 'halo_fdm_pics/front_flat.png', parallel=True)
render(BACK, (95, 60, 185), 'halo_fdm_pics/hero_back.png', zoom=1.18, screen=False)
render(BACK, (0, 0, 300), 'halo_fdm_pics/back_flat.png', parallel=True, screen=False)
render(['plate', 'disc', 'dhalo', 'dmarks', 'band', 'action', 'backbtn', 'screen', 'board', 'parts', 'battery', 'speaker', 'cover', 'cmarks'],
       (-200, 70, -130), 'halo_fdm_pics/exploded.png',
       explode={'plate': -30, 'disc': -18, 'screen': -8, 'board': 14, 'parts': 14, 'battery': 14, 'speaker': 14, 'cover': 34})

# ---------------------------------------------------------------- the 6 files laid out, nice face up, with labels
P = 'halo_fdm/print_ready/'
LAYOUT = [  # file, colour, label, colour name, position (x, y)
    ('1_band_BLACK.stl', BLACK, '1  Band', 'BLACK', (-78, 28)),
    ('2_back_cover_BLACK.stl', BLACK, '2  Back cover', 'BLACK', (0, 28)),
    ('3_front_plate_BLACK.stl', BLACK, '3  Front plate', 'BLACK', (78, 28)),
    ('4_wheel_disc_LIGHT-GREY.stl', GREY, '4  Wheel', 'LIGHT GREY', (-62, -62)),
    ('5_button_action_ORANGE.stl', ORANGE, '5  Action button', 'ORANGE', (4, -62)),
    ('6_button_back_BLACK.stl', BLACK, '6  Back button', 'BLACK', (62, -62)),
]
ren = new_renderer()
anchors = []
for f, col, lab, cname, (x, y) in LAYOUT:
    r = vtk.vtkSTLReader(); r.SetFileName(P + f); r.Update()
    zmax = r.GetOutput().GetBounds()[5]
    xf = vtk.vtkTransform(); xf.PostMultiply()
    if 'cover' in f: xf.RotateX(180)      # back to the outside view
    else: xf.RotateY(180)                 # front view, wheel at the bottom
    xf.Translate(x, y, zmax)              # flip: nice face up
    ren.AddActor(actor(P + f, col, 1.0, 0.3, 18, xf=xf))
    b = r.GetOutput().GetBounds(); half_h = (b[3] - b[2]) / 2
    anchors.append((lab, cname, col, (x, y - half_h - 4.0, 0)))
cam = (0, -150, 300); focal = (0, -12, 0)
c = ren.GetActiveCamera(); c.SetFocalPoint(*focal); c.SetPosition(*cam); c.SetViewUp(0, 1, 0); c.SetViewAngle(30)
ren.ResetCamera(); c.Zoom(1.25)
lights(ren, cam, focal)
SIZE = (2400, 1800)
rw = window(ren, SIZE)
save(rw, 'halo_fdm_pics/_parts_raw.png')
img = Image.open('halo_fdm_pics/_parts_raw.png').convert('RGB'); d = ImageDraw.Draw(img)
FB = ImageFont.truetype('/usr/share/fonts/opentype/inter/Inter-Bold.otf', 44)
FS = ImageFont.truetype('/usr/share/fonts/opentype/inter/Inter-Bold.otf', 34)
FT = ImageFont.truetype('/usr/share/fonts/opentype/inter/Inter-Bold.otf', 54)
FN = ImageFont.truetype('/usr/share/fonts/opentype/inter/Inter-Light.otf', 36) if os.path.exists('/usr/share/fonts/opentype/inter/Inter-Light.otf') else FS
for lab, cname, col, w in anchors:
    co = vtk.vtkCoordinate(); co.SetCoordinateSystemToWorld(); co.SetValue(*w)
    px, py = co.GetComputedDoubleDisplayValue(ren); py = SIZE[1] - py
    tw = d.textlength(lab, font=FB)
    d.text((px - tw / 2, py + 6), lab, font=FB, fill=(28, 29, 32))
    rgb = tuple(int(255 * v) for v in col)
    cw = d.textlength(cname, font=FS) + 34
    x0 = px - cw / 2
    d.rounded_rectangle((x0, py + 64, x0 + 24, py + 88), 6, fill=rgb, outline=(120, 120, 125), width=2)
    d.text((x0 + 34, py + 58), cname, font=FS, fill=(70, 72, 78))
title = 'Mavrik Pocket  ·  Halo case  ·  6 files = 6 uploads'
d.text(((SIZE[0] - d.textlength(title, font=FT)) / 2, 60), title, font=FT, fill=(28, 29, 32))
sub = 'PLA  ·  0.1 mm layers  ·  one colour per file'
d.text(((SIZE[0] - d.textlength(sub, font=FN)) / 2, 136), sub, font=FN, fill=(90, 92, 98))
img.save('halo_fdm_pics/parts_to_print.png'); print('halo_fdm_pics/parts_to_print.png')
