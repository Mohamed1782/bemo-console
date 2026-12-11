"""
BEMO handheld enclosure v2  -  CadQuery (parametric, prints without supports)
Run:  python3 case.py      -> writes STL / STEP + prints a collision & dimension report.
All numbers are millimetres.  Board coordinates: u from board LEFT edge, v from board TOP (display end).
Case coordinates: x to the right, y up, z up from the OUTER FACE OF THE BACK SHELL.
Every value marked [MEASURE] must be checked with a caliper; everything else is derived or a tolerance choice.
"""
import cadquery as cq, math, os, json

# ============================================================ 1. MEASURED / GIVEN
BOARD_W, BOARD_H, BOARD_T = 70.0, 90.0, 1.6
CAP_D        = 13.0     # [MEASURE] diameter of the round button caps
CAP_TOP      = 13.8     # [MEASURE] top of caps above the TOP face of the board
DISPLAY_TOP  = 21.5     # [PHOTO ±1.5] top of the display glass above the TOP face of the board (display sits on headers over the DIP-40)
UNDER_BOARD  = 2.5      # [MEASURE] how far solder tails / wires stick out under the board
USB_W, USB_H = 15.5, 8.0   # [PHOTO ±0.7] snap-in Type-C holder body w x h (flange outside is ~17.5 x 8)
SW_W,  SW_H  = 8.0, 3.6    # [MEASURE] on/off switch slider window
SW_V         = 50.0     # position of the switch along the left wall (v from the top)
USB_U        = 44.0     # position of the USB socket along the bottom wall (u from the left)

CAPS = [(9.43,70.00),(37.37,70.00),(23.40,59.85),(23.40,80.15),(53.00,62.30),(63.20,75.00)]  # L,R,U,D,Blue1,Blue2
DPAD_C = (23.40,70.00)
DISP_C = (38.65,25.80)          # centre of the display window
DISP_PCB = (22.0,41.0)          # [MEASURE] display module PCB w x h (used for the collision check only)
WIN_W, WIN_H = 20.4, 35.0       # window in the bezel (glass active area is about 17.6 x 32.8)
BUZZ = [(4.7,84.5),(66.0,83.4)]  # buzzer centres (dia 12)
BATT = dict(u0=1.0,v0=1.0,w=30.0,h=20.0,t=4.5)    # 402030 cell lying on the board, top-left
CHG  = dict(u0=42.0,v0=1.0,w=27.0,h=19.0,t=5.0)   # charge/boost module, top-right

# ============================================================ 2. DESIGN CHOICES
CLR   = 0.30    # gap between board edge and the inner wall, per side (on top of M)
M     = 4.0     # free margin board -> inner wall
WALL  = 2.6
TONG  = 1.2     # lap-joint tongue thickness
JCLR  = 0.20    # lap-joint clearance
CH    = 1.6     # 45 deg chamfer on the two outer edges that touch the print bed
T_BACK= 2.4
FACE_T= 2.4
PROTR = 1.0     # caps stick out of the face by this much
R_IN  = 5.5
CAP_HOLE = CAP_D + 1.4
BEZEL_T, GLASS_CLR, WALL_BZ = 2.0, 1.0, 2.0
SCREW_CLR, SCREW_PILOT, HEAD_D, HEAD_H = 2.7, 2.1, 5.6, 2.4     # M2.5 pan-head self-tapping
DECOR = 0.6     # depth of the decorative pockets (print bridges are < 16 mm)

INNER_W, INNER_H = BOARD_W+2*M, BOARD_H+2*M
OUT_W, OUT_H = INNER_W+2*WALL, INNER_H+2*WALL
R_OUT = R_IN+WALL
SO   = UNDER_BOARD + 1.5                       # standoff under the board
Z_BB = T_BACK+SO; Z_BT = Z_BB+BOARD_T
Z_S  = Z_BT+2.0                                # split plane
Z_FACE = Z_BT+CAP_TOP-PROTR; Z_FU = Z_FACE-FACE_T
Z_BEZ_BOT = Z_BT+DISPLAY_TOP+GLASS_CLR         # underside of the bezel plate
Z_BEZ_TOP = Z_BEZ_BOT+BEZEL_T
OPEN_W, OPEN_H = WIN_W+2*3.0+0, WIN_H+2*6.5    # opening in the face for the display module (26.4 x 48)
OPEN_W, OPEN_H = 26.0, 48.0
BEZ_OUT = (OPEN_W+2*WALL_BZ, OPEN_H+2*WALL_BZ)
SPIGOT_H = 1.2
BOSS_D = 6.0
BOSS = [(-(BOARD_W/2+3.6), 22.0),(-(BOARD_W/2+3.6),-30.0),((BOARD_W/2+3.6), 8.0),((BOARD_W/2+3.6),-30.0)]
ENG = 6.0
SCREW_LEN = (Z_S-(HEAD_H-0.4)) + ENG

def P(u,v): return (u-BOARD_W/2, BOARD_H/2-v)
def rbox(w,h,z0,z1,r,c=(0,0)):
    return (cq.Workplane("XY").workplane(offset=z0).center(*c).rect(w,h).extrude(z1-z0).edges("|Z").fillet(r))
def cyl(d,z0,z1,c): return cq.Workplane("XY").workplane(offset=z0).center(*c).circle(d/2).extrude(z1-z0)
def box(w,h,z0,z1,c): return cq.Workplane("XY").workplane(offset=z0).center(*c).rect(w,h).extrude(z1-z0)

# ---------------------------------------------------------------- wall openings (straddle the split plane)
def openings():
    zc_usb = Z_BT+0.4+USB_H/2
    usb  = box(USB_W,WALL+6,zc_usb-USB_H/2,zc_usb+USB_H/2,(USB_U-BOARD_W/2,-OUT_H/2+WALL/2-1))
    usb_t= box(USB_W+3.4,0.9,zc_usb-USB_H/2-1.7,zc_usb+USB_H/2+1.7,(USB_U-BOARD_W/2,-INNER_H/2-0.45+0.01))  # thin the wall for the snap fingers
    zc_sw = Z_BT+SW_H/2+0.8
    sw   = box(WALL+6,SW_W,zc_sw-SW_H/2,zc_sw+SW_H/2,(-OUT_W/2+WALL/2-1,BOARD_H/2-SW_V))
    return usb.union(usb_t).union(sw)

# ============================================================ BACK SHELL
def back_shell():
    outer = rbox(OUT_W,OUT_H,0,Z_S,R_OUT).faces("<Z").chamfer(CH)
    s = outer.cut(rbox(INNER_W,INNER_H,T_BACK,Z_S+1,R_IN))
    tongue = rbox(INNER_W+2*TONG,INNER_H+2*TONG,Z_S,Z_S+2.0,R_IN+TONG).cut(rbox(INNER_W,INNER_H,Z_S-1,Z_S+3,R_IN))
    for b in BOSS: tongue = tongue.cut(cyl(BOSS_D+0.6,Z_S-1,Z_S+3,b))
    s = s.union(tongue)
    for b in BOSS: s = s.union(cyl(BOSS_D,T_BACK-0.01,Z_S,b))
    # board supports: four corner pads that run from the wall to 3 mm under the board
    for sx in (-1,1):
        for sy in (-1,1):
            w = M+3.0; cx = sx*(BOARD_W/2-3.0+w/2); cy = sy*(BOARD_H/2-4.0)
            s = s.union(box(w,8,T_BACK-0.01,Z_BB,(cx,cy)))
    for b in BOSS:
        s = s.cut(cyl(SCREW_CLR,-1,Z_S+1,b)).cut(cyl(HEAD_D,-1,HEAD_H,b))
    return s.cut(openings())

# ============================================================ FRONT SHELL
def dpad_shape(z0,z1):
    hx,hy,aw = 27.94/2+6.6, 20.32/2+6.6, 17.0
    c = P(*DPAD_C)
    return box(2*hx,aw,z0,z1,c).union(box(aw,2*hy,z0,z1,c))
def blue_shape(z0,z1):
    a,b = P(*CAPS[4]),P(*CAPS[5])
    ang = math.degrees(math.atan2(b[1]-a[1],b[0]-a[0])); L = math.dist(a,b)
    mid = ((a[0]+b[0])/2,(a[1]+b[1])/2)
    return (cq.Workplane("XY").workplane(offset=z0).center(*mid).slot2D(L+16.4,16.4,ang).extrude(z1-z0))
def tri_shape(z0,z1):
    c = P(48.5,84.0)
    return cq.Workplane("XY").workplane(offset=z0).polyline([(c[0]-4.5,c[1]-3.6),(c[0]+4.5,c[1]-3.6),(c[0],c[1]+4.2)]).close().extrude(z1-z0)
def dot_shape(z0,z1): return cyl(5.0,z0,z1,P(57.0,87.6))
def slots_shape(z0,z1):
    r = None
    for v in (37,42):
        k = cq.Workplane("XY").workplane(offset=z0).center(*P(13,v)).slot2D(15,2.2).extrude(z1-z0)
        r = k if r is None else r.union(k)
    return r

def front_shell():
    outer = rbox(OUT_W,OUT_H,Z_S,Z_FACE,R_OUT).faces(">Z").chamfer(CH)
    s = outer.cut(rbox(INNER_W,INNER_H,Z_S-1,Z_FU,R_IN))
    s = s.cut(rbox(INNER_W+2*(TONG+JCLR),INNER_H+2*(TONG+JCLR),Z_S-1,Z_S+2.0+JCLR,R_IN+TONG+JCLR))
    # bosses with pilot holes
    for b in BOSS:
        s = s.union(cyl(BOSS_D,Z_S,Z_FU+0.5,b)).cut(cyl(SCREW_PILOT,Z_S-1,Z_S+ENG+1,b))
    # hold-down ribs (they press the free edge strip of the board; nothing is mounted there)
    rib_z0 = Z_BT+0.25
    for v in (38.0,53.0):    # left edge
        s = s.union(box(M+2.0,4.0,rib_z0,Z_FU+0.5,(-(INNER_W/2)+(M+2.0)/2, BOARD_H/2-v)))
        s = s.union(box(1.0,4.0,Z_S+2.6,Z_FU+0.5,(-(INNER_W/2)-0.5+0.0, BOARD_H/2-v)))   # key into the wall above the rebate
    for u in (14.0,32.0):    # bottom edge
        s = s.union(box(4.0,M+2.0,rib_z0,Z_FU+0.5,(u-BOARD_W/2, -(INNER_H/2)+(M+2.0)/2)))
        s = s.union(box(4.0,1.0,Z_S+2.6,Z_FU+0.5,(u-BOARD_W/2, -(INNER_H/2)-0.5)))
    # through-holes
    for c in CAPS: s = s.cut(cyl(CAP_HOLE,Z_FU-1,Z_FACE+1,P(*c)))
    for b in BUZZ:
        p = P(*b); s = s.cut(cyl(1.9,Z_FU-1,Z_FACE+1,p))
        for a in range(0,360,60): s = s.cut(cyl(1.9,Z_FU-1,Z_FACE+1,(p[0]+3.6*math.cos(math.radians(a)),p[1]+3.6*math.sin(math.radians(a)))))
    s = s.cut(rbox(OPEN_W,OPEN_H,Z_FU-1,Z_FACE+1,4.0,P(*DISP_C)))
    # decorative pockets in the outer face (bed side), keep clear of the button holes (inlays are flat plates)
    dec = dpad_shape(Z_FACE-DECOR,Z_FACE+1).union(blue_shape(Z_FACE-DECOR,Z_FACE+1)).union(tri_shape(Z_FACE-DECOR,Z_FACE+1)).union(dot_shape(Z_FACE-DECOR,Z_FACE+1)).union(slots_shape(Z_FACE-DECOR,Z_FACE+1))
    s = s.cut(dec)
    return s.cut(openings())

# ============================================================ BEZEL  (separate part, printed window-plate down)
def bezel():
    c = P(*DISP_C)
    z_bot = Z_FACE                                   # sits on the face
    body = rbox(BEZ_OUT[0],BEZ_OUT[1],z_bot,Z_BEZ_TOP,6.0,c)
    body = body.cut(rbox(OPEN_W,OPEN_H,z_bot-1,Z_BEZ_BOT,4.0,c))
    # spigot that locates it in the face opening
    sp = rbox(OPEN_W-0.4,OPEN_H-0.4,z_bot-SPIGOT_H,z_bot+0.01,3.8,c).cut(rbox(OPEN_W-0.4-2.4,OPEN_H-0.4-2.4,z_bot-SPIGOT_H-1,z_bot+1,2.2,c))
    body = body.union(sp)
    body = body.cut(rbox(WIN_W,WIN_H,Z_BEZ_BOT-1,Z_BEZ_TOP+1,2.0,c))
    body = body.faces(">Z").edges().chamfer(0.8) if False else body
    return body

# ============================================================ INLAYS
INL_T, INL_C = DECOR-0.15, 0.15
def shrink(solid,h,d=INL_C):
    """same outline as `solid`, smaller by d per side, extruded to h (inlay clearance)"""
    w = solid.faces("<Z").val().outerWire()
    return cq.Workplane("XY").add(w).toPending().offset2D(-d).extrude(h)
def inlay_parts():
    out = {}
    dp = shrink(dpad_shape(0,1),INL_T); bl = shrink(blue_shape(0,1),INL_T)
    for c in CAPS:
        dp = dp.cut(cyl(CAP_HOLE+0.3,-1,INL_T+1,P(*c))); bl = bl.cut(cyl(CAP_HOLE+0.3,-1,INL_T+1,P(*c)))
    out["inlay_dpad"]=dp; out["inlay_blue"]=bl
    out["inlay_triangle"]=shrink(tri_shape(0,1),INL_T); out["inlay_dot"]=shrink(dot_shape(0,1),INL_T)
    sl=None
    for v in (37,42):
        k = shrink(cq.Workplane("XY").center(*P(13,v)).slot2D(15,2.2).extrude(1),INL_T); sl = k if sl is None else sl.union(k)
    out["inlay_slots"]=sl
    return out

# ============================================================ FIT COUPON  (print first: 10 minutes)
def coupon():
    s = cq.Workplane("XY").rect(86,62).extrude(FACE_T).edges("|Z").fillet(3)
    for i,d in enumerate((CAP_D+0.8,CAP_D+1.4,CAP_D+2.0)): s = s.cut(cyl(d,-1,5,(-28+i*18,18)))
    for i,(w,h) in enumerate(((USB_W-0.4,USB_H-0.4),(USB_W,USB_H),(USB_W+0.4,USB_H+0.4))): s = s.cut(box(w,h,-1,5,(-28+i*28,0)))
    for i,(w,h) in enumerate(((SW_W-0.4,SW_H-0.3),(SW_W,SW_H),(SW_W+0.4,SW_H+0.3))): s = s.cut(box(w,h,-1,5,(-28+i*28,-16)))
    for i,d in enumerate((SCREW_CLR,SCREW_PILOT,HEAD_D)): s = s.cut(cyl(d,-1,5,(24+i*0,26-i*0))) if False else s
    s = s.cut(cyl(SCREW_CLR,-1,5,(30,22))).cut(cyl(SCREW_PILOT,-1,5,(38,22))).cut(cyl(1.9,-1,5,(34,12)))
    return s

# ============================================================ REPORT / VERIFY
def vol(s): return s.val().Volume()
def inter(a,b): return a.intersect(b).val().Volume() if True else 0

def keepouts():
    ko = {}
    c = lambda u,v: P(u,v)
    ko["board"] = box(BOARD_W,BOARD_H,Z_BB,Z_BT,(0,0))
    caps = None
    for q in CAPS:
        k = cyl(CAP_D,Z_BT,Z_BT+CAP_TOP,P(*q)); caps = k if caps is None else caps.union(k)
    ko["caps"] = caps
    ko["display"] = box(DISP_PCB[0],DISP_PCB[1],Z_BT+13.5,Z_BT+DISPLAY_TOP,P(*DISP_C))
    ko["battery"] = box(BATT["w"],BATT["h"],Z_BT,Z_BT+BATT["t"],P(BATT["u0"]+BATT["w"]/2,BATT["v0"]+BATT["h"]/2))
    ko["charger"] = box(CHG["w"],CHG["h"],Z_BT,Z_BT+CHG["t"],P(CHG["u0"]+CHG["w"]/2,CHG["v0"]+CHG["h"]/2))
    bz = None
    for q in BUZZ:
        k = cyl(12,Z_BT,Z_BT+8.5,P(*q)); bz = k if bz is None else bz.union(k)
    ko["buzzers"] = bz
    return ko

if __name__ == "__main__":
    os.makedirs("stl",exist_ok=True); os.makedirs("step",exist_ok=True)
    parts = {"back_shell":back_shell(),"front_shell":front_shell(),"bezel":bezel(),"coupon":coupon(),**inlay_parts()}
    # print orientation: everything printed with its bed-side face down
    prn = {}
    prn["back_shell"]  = parts["back_shell"]                                                    # outer face already at z=0
    prn["front_shell"] = parts["front_shell"].rotate((0,0,0),(1,0,0),180).translate((0,0,Z_FACE))  # face at z=0
    prn["bezel"]       = parts["bezel"].rotate((0,0,0),(1,0,0),180).translate((0,0,Z_BEZ_TOP))      # window plate at z=0
    for k in ("coupon","inlay_dpad","inlay_blue","inlay_triangle","inlay_dot","inlay_slots"): prn[k]=parts[k]
    for k,v in prn.items():
        cq.exporters.export(v,f"stl/{k}.stl",tolerance=0.01,angularTolerance=0.1)
    asm = cq.Assembly()
    asm.add(parts["back_shell"],name="back",color=cq.Color(0.9,0.9,0.9))
    asm.add(parts["front_shell"],name="front",color=cq.Color(0.2,0.75,0.65))
    asm.add(parts["bezel"],name="bezel",color=cq.Color(0.15,0.55,0.5))
    asm.save("step/bemo_case_assembly.step")
    # ---- report
    rep = {"outer_mm":[round(OUT_W,2),round(OUT_H,2)],"total_height_mm":round(Z_BEZ_TOP,2),
           "Z_levels":{"floor":T_BACK,"board_bottom":round(Z_BB,2),"board_top":round(Z_BT,2),"split":round(Z_S,2),"face":round(Z_FACE,2),"bezel_top":round(Z_BEZ_TOP,2)},
           "screw":f"M2.5 x {round(SCREW_LEN)} mm pan head, 4 pcs"}
    ko = keepouts()
    chk = {}
    bs,fs,bz = parts["back_shell"],parts["front_shell"],parts["bezel"]
    allcase = bs.union(fs).union(bz)
    for k,v in ko.items(): chk["case_vs_"+k] = round(inter(allcase,v),4)
    chk["back_vs_front"] = round(inter(bs,fs),4); chk["bezel_vs_front"]=round(inter(bz,fs),4); chk["bezel_vs_back"]=round(inter(bz,bs),4)
    rep["interference_mm3"]=chk
    rep["volumes_cm3"]={k:round(vol(v)/1000,2) for k,v in prn.items()}
    rep["bbox_print"]={k:[round(x,1) for x in (v.val().BoundingBox().xlen,v.val().BoundingBox().ylen,v.val().BoundingBox().zlen)] for k,v in prn.items()}
    json.dump(rep,open("report.json","w"),indent=1); print(json.dumps(rep,indent=1))
