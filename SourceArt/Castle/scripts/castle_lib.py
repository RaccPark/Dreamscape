import bpy, bmesh, math, random
from mathutils import Vector, Matrix

COL_NAME = "CastleFacade"
STONE, DARK, ROOF, WOOD, MOSS = 0, 1, 2, 3, 4
MAT_DEFS = [
    ("M_Castle_Stone",     "#5a5752", 0.92),
    ("M_Castle_StoneDark", "#252321", 0.97),
    ("M_Castle_Roof",      "#3d5260", 0.80),
    ("M_Castle_Wood",      "#5b3e2b", 0.85),
    ("M_Castle_Moss",      "#5f8f3a", 0.95),
]

def _lin(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4

def _hex(h):
    h = h.lstrip('#')
    return tuple(_lin(int(h[i:i + 2], 16) / 255.0) for i in (0, 2, 4))

def get_col(name=COL_NAME):
    col = bpy.data.collections.get(name)
    if not col:
        col = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(col)
    return col

def clear_col(name=COL_NAME):
    col = bpy.data.collections.get(name)
    if col:
        for o in list(col.objects):
            me = o.data
            bpy.data.objects.remove(o, do_unlink=True)
            if me and me.users == 0 and isinstance(me, bpy.types.Mesh):
                bpy.data.meshes.remove(me)

def materials():
    out = []
    for name, hx, rough in MAT_DEFS:
        m = bpy.data.materials.get(name) or bpy.data.materials.new(name)
        try:
            m.use_nodes = True
        except Exception:
            pass
        rgb = _hex(hx)
        nt = m.node_tree
        b = nt.nodes.get("Principled BSDF")
        if b:
            b.inputs["Roughness"].default_value = rough
            # 미리보기: 베이스 컬러 × 버텍스 컬러(Col) — UE 머티리얼도 같은 곱을 쓰면 된다
            mix = nt.nodes.get("TintMul")
            if not mix:
                attr = nt.nodes.new("ShaderNodeAttribute"); attr.name = "TintAttr"
                attr.attribute_name = "Col"; attr.location = (-600, 300)
                mix = nt.nodes.new("ShaderNodeMix"); mix.name = "TintMul"
                mix.data_type = 'RGBA'; mix.blend_type = 'MULTIPLY'; mix.location = (-300, 300)
                mix.inputs["Factor"].default_value = 1.0
                nt.links.new(attr.outputs["Color"], mix.inputs[7])
                nt.links.new(mix.outputs[2], b.inputs["Base Color"])
            mix.inputs[6].default_value = (*rgb, 1)
        m.diffuse_color = (*rgb, 1)
        m.roughness = rough
        out.append(m)
    return out

MATS = None
TINT = (0.72, 0.9)   # 오브젝트별 밝기 변화 (버텍스 컬러). 벽돌은 더 넓게 쓴다

def _finish(name, bm, col=None):
    global MATS
    if MATS is None:
        MATS = materials()
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    t = random.uniform(*TINT)
    ca = me.color_attributes.new("Col", 'BYTE_COLOR', 'CORNER')
    ca.data.foreach_set("color", [t, t, t, 1.0] * len(me.loops))
    me.color_attributes.active_color = ca
    for m in MATS:
        me.materials.append(m)
    ob = bpy.data.objects.new(name, me)
    (col or get_col()).objects.link(ob)
    return ob

# ---------- primitives ----------
def box(name, x0, x1, y0, y1, z0, z1, mi, soft=0.06, seg=2):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    for v in bm.verts:
        v.co.x = x0 + (v.co.x + 0.5) * (x1 - x0)
        v.co.y = y0 + (v.co.y + 0.5) * (y1 - y0)
        v.co.z = z0 + (v.co.z + 0.5) * (z1 - z0)
    for f in bm.faces:
        f.material_index = mi
    ob = _finish(name, bm)
    if soft:
        soften(ob, soft, seg)
    return ob

def box_rot(name, center, size, rotz, pivot, mi, soft=0.04, seg=2):
    """size box centered at center, then rotated about vertical axis through pivot."""
    cx, cy, cz = center
    sx, sy, sz = size
    ob = box(name, cx - sx / 2, cx + sx / 2, cy - sy / 2, cy + sy / 2, cz - sz / 2, cz + sz / 2, mi, soft, seg)
    rot = Matrix.Translation((pivot[0], pivot[1], 0)) @ Matrix.Rotation(rotz, 4, 'Z') @ Matrix.Translation((-pivot[0], -pivot[1], 0))
    ob.data.transform(rot)
    return ob

def _area(pts):
    a = 0
    for i in range(len(pts)):
        y0, z0 = pts[i]
        y1, z1 = pts[(i + 1) % len(pts)]
        a += y0 * z1 - y1 * z0
    return a / 2

def prism_x(name, pts, x0, x1, cap_mi, edge_mi=None, soft=0.06, seg=2, angle=35):
    """Extrude a (y,z) profile along X from x0 to x1. edge_mi(p,q)->material index."""
    if _area(pts) < 0:
        pts = list(reversed(pts))
    bm = bmesh.new()
    f = [bm.verts.new((x0, y, z)) for y, z in pts]
    b = [bm.verts.new((x1, y, z)) for y, z in pts]
    n = len(pts)
    ff = bm.faces.new(list(reversed(f))); ff.material_index = cap_mi
    bf = bm.faces.new(b); bf.material_index = cap_mi
    for i in range(n):
        j = (i + 1) % n
        q = bm.faces.new((f[i], f[j], b[j], b[i]))
        q.material_index = edge_mi(pts[i], pts[j]) if edge_mi else cap_mi
    ob = _finish(name, bm)
    if soft:
        soften(ob, soft, seg, angle)
    return ob

def lathe(name, prof, cx, cy, n, mi, cap_top=True, cap_bottom=False, soft=0.05, seg=2, angle=35):
    bm = bmesh.new()
    rings = []
    for r, z in prof:
        if r <= 1e-6:
            rings.append([bm.verts.new((cx, cy, z))])
        else:
            rings.append([bm.verts.new((cx + r * math.cos((k + 0.5) * 2 * math.pi / n),
                                        cy + r * math.sin((k + 0.5) * 2 * math.pi / n), z)) for k in range(n)])
    for a, b in zip(rings, rings[1:]):
        if len(a) > 1 and len(b) > 1:
            for k in range(n):
                bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
        elif len(b) == 1:
            for k in range(n):
                bm.faces.new((a[k], a[(k + 1) % n], b[0]))
    if cap_top and len(rings[-1]) > 1:
        bm.faces.new(rings[-1])
    if cap_bottom and len(rings[0]) > 1:
        bm.faces.new(list(reversed(rings[0])))
    for f in bm.faces:
        f.material_index = mi
    ob = _finish(name, bm)
    if soft:
        soften(ob, soft, seg, angle)
    return ob

def soften(ob, width=0.06, seg=2, angle=35):
    for p in ob.data.polygons:
        p.use_smooth = True
    bv = ob.modifiers.new("Bevel", 'BEVEL')
    bv.width = width
    bv.segments = seg
    bv.limit_method = 'ANGLE'
    bv.angle_limit = math.radians(angle)
    bv.use_clamp_overlap = True
    bv.harden_normals = False
    wn = ob.modifiers.new("WeightedNormal", 'WEIGHTED_NORMAL')
    wn.keep_sharp = True
    wn.weight = 50

def arc(r, zc, t0, t1, steps, yc=0.0):
    return [(yc + r * math.cos(math.radians(t0 + (t1 - t0) * i / steps)),
             zc + r * math.sin(math.radians(t0 + (t1 - t0) * i / steps))) for i in range(steps + 1)]

# ---------- foliage ----------
_ico_counter = [0]
def blob(loc, scale, rotz=0.0, jitter=0.18, mi=MOSS, sub=1):
    _ico_counter[0] += 1
    bm = bmesh.new()
    bmesh.ops.create_icosphere(bm, subdivisions=sub, radius=1.0)
    for v in bm.verts:
        v.co *= 1.0 + random.uniform(-jitter, jitter)
    M = Matrix.Translation(loc) @ Matrix.Rotation(rotz, 4, 'Z') @ Matrix.Diagonal((*scale, 1))
    bmesh.ops.transform(bm, matrix=M, verts=bm.verts)
    for f in bm.faces:
        f.material_index = mi
        f.smooth = True
    return _finish("Moss_%03d" % _ico_counter[0], bm)

def moss_top(x, y, z, s=0.35, h=0.1):
    return blob((x, y, z + h * 0.3), (s, s * random.uniform(0.6, 0.9), h), random.uniform(0, math.pi))

def ivy_drip(pos_fn, z0, length, phase, size0=0.38, size1=0.18, step=0.24):
    """pos_fn(offset, z) -> (loc, rotz) on the wall surface; offset = sideways sway."""
    n = max(2, int(length / step))
    for i in range(n):
        t = i / (n - 1)
        z = z0 - i * step
        off = math.sin(i * 0.9 + phase) * 0.12
        s = size0 + (size1 - size0) * t
        loc, rz = pos_fn(off, z)
        blob(loc, (0.09, s, s * 0.8), rz, jitter=0.25)
        if i < n - 2 and random.random() < 0.6:
            loc2, rz2 = pos_fn(off + random.choice((-1, 1)) * s * 0.7, z - step * 0.5)
            blob(loc2, (0.08, s * 0.7, s * 0.6), rz2, jitter=0.25)

def flat_wall_pos(xf, y0):
    def fn(off, z):
        return (Vector((xf - 0.12, y0 + off, z)), 0.0)
    return fn

def tower_pos(cx, cy, r, ang_deg):
    def fn(off, z):
        a = math.radians(ang_deg) + off / r
        return (Vector((cx + (r + 0.13) * math.cos(a), cy + (r + 0.13) * math.sin(a), z)), a)
    return fn
