"""Pack the printable parts onto two build plates (run from this folder after case.py).
   PLATE1: back + front shell      PLATE2: bezel, fit coupon and the small inlays."""
import trimesh

def load(n): return trimesh.load(f"stl/{n}.stl")

def pack(names, max_w, gap=6.0):
    x = y = row_h = 0.0
    out = []
    for n in names:
        m = load(n); b = m.bounds
        w, h = b[1][0] - b[0][0], b[1][1] - b[0][1]
        if x + w > max_w: x, y, row_h = 0.0, y + row_h + gap, 0.0
        m.apply_translation([x - b[0][0], y - b[0][1], -b[0][2]])
        out.append(m); x += w + gap; row_h = max(row_h, h)
    return trimesh.util.concatenate(out)

if __name__ == "__main__":
    p1 = pack(["back_shell", "front_shell"], 200)
    p2 = pack(["bezel", "coupon", "inlay_dpad", "inlay_blue", "inlay_triangle", "inlay_dot", "inlay_slots"], 130)
    p1.export("stl/PLATE1_shells.stl"); p2.export("stl/PLATE2_small_parts.stl")
    print("plate 1", p1.extents.round(1), "watertight", p1.is_watertight)
    print("plate 2", p2.extents.round(1), "watertight", p2.is_watertight)
