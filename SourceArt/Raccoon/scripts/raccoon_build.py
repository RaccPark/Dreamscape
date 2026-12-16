# 너구리 캐릭터 (페이퍼크래프트 로우폴리) 빌드 스크립트
# 좌표는 참조 이미지(1024px)의 픽셀 단위로 적고 S를 곱해 미터로 바꾼다.
#   x = 정면 이미지 px - 512 (+X = 캐릭터의 왼쪽), z = 962 - py, y = 깊이 (정면이 -Y)
# 다시 실행하면 "Raccoon" 컬렉션만 지우고 새로 만든다.
import bpy
import bmesh
import math
import random
from mathutils import Vector, Matrix
from mathutils.bvhtree import BVHTree

S = 0.002
COL = "Raccoon"
PREFIX = "Raccoon_"
rng = random.Random(7)

# 표면 처리 방식
#   "lowpoly" 각진 면 그대로 / "soft" 세분화 + 부드러운 셰이딩
#   "bevel"   면은 평평하게 두고 모서리만 둥글림 / "facet" 한 번 세분화한 뒤 평평한 셰이딩
STYLE = "facet"
# 종이 질감 세기 (1 = 처음의 페이퍼크래프트, 0 = 단색)와 구겨진 주름 선의 세기
PAPER, CREASE = 0.25, 0.0
EDGE = 5        # "bevel" 모서리 폭 (px)
# "bevel"·"facet"에서도 매끈하게 둘 작은 부품
ROUND = {"Eyes", "Nose", "Clasp", "PouchButton"}
# 이름: (세분화 단계, 모든 모서리의 기본 크리스, 날카로운 모서리로 볼 각도, 그 모서리의 크리스)
#   크리스 0 = 완전히 둥글게, 1 = 각을 그대로 유지
SOFT_DEFAULT = (1, 0.2, 60, 0.7)
SOFT = {
    "Head": (2, 0.42, 180, 0), "Ears": (2, 0.42, 55, 0.65), "Tail": (2, 0.4, 180, 0),
    "Torso": (2, 0.3, 60, 0.75), "Hands": (2, 0.3, 180, 0), "Boots": (2, 0.3, 65, 0.7),
    "Cape": (2, 0.5, 180, 0), "Collar": (2, 0.4, 180, 0), "Belt": (2, 0.3, 60, 1.0), "Strap": (1, 0.0, 60, 1.0),
    "Mouth": None, "Eyes": (1, 0.0, 180, 0), "BeltBuckle": None, "StrapBuckle": None,
    "Pouch": None, "PouchFlap": (2, 0.0, 50, 0.6), "PouchTab": None, "Undershirt": None,
}


# ---------------------------------------------------------------- 정리
def reset():
    col = bpy.data.collections.get(COL)
    if col:
        for o in list(col.objects):
            data = o.data
            bpy.data.objects.remove(o, do_unlink=True)
            if data and data.users == 0:
                bpy.data.meshes.remove(data)
    else:
        col = bpy.data.collections.new(COL)
        bpy.context.scene.collection.children.link(col)
    for m in [m for m in bpy.data.materials if m.name.startswith("M_" + PREFIX)]:
        bpy.data.materials.remove(m)
    return col


# ---------------------------------------------------------------- 머티리얼
def srgb(h):
    c = [int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    return tuple(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in c) + (1,)


PALETTE = {
    # 이름: (색, 거칠기, 금속, 종이 주름 세기)
    "Fur": ("8F7069", 0.95, 0, 1.0),
    "FurDark": ("705650", 0.95, 0, 1.0),
    "Cream": ("EBC9B2", 0.95, 0, 0.8),
    "Dark": ("4C3B40", 0.95, 0, 1.0),
    "Boot": ("513C3E", 0.95, 0, 1.0),
    "EarRed": ("8E2329", 0.95, 0, 0.8),
    "Cape": ("CF2222", 0.9, 0, 0.8),
    "Cloth": ("857D73", 0.95, 0, 1.0),
    "Shorts": ("8A8174", 0.95, 0, 1.0),
    "Leather": ("74432F", 0.8, 0, 0.8),
    "Strap": ("94592B", 0.8, 0, 0.8),
    "Gold": ("C0853A", 0.5, 0.2, 0.2),
    "Black": ("171113", 0.5, 0, 0.0),
}


def make_materials():
    mats = {}
    for name, (hexc, rough, metal, paper) in PALETTE.items():
        paper *= PAPER
        m = bpy.data.materials.new("M_" + PREFIX + name)
        if not m.node_tree:
            m.use_nodes = True
        nt = m.node_tree
        N, L = nt.nodes, nt.links
        bsdf = next(n for n in N if n.type == "BSDF_PRINCIPLED")
        col = srgb(hexc)
        m.diffuse_color = col
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
        bsdf.inputs["Specular IOR Level"].default_value = 0.2
        # 면마다 다른 명암 (색 속성 Tint)
        tint = N.new("ShaderNodeVertexColor")
        tint.layer_name = "Tint"
        mul = N.new("ShaderNodeVectorMath")
        mul.operation = "MULTIPLY"
        mul.inputs[0].default_value = col[:3]
        L.new(tint.outputs["Color"], mul.inputs[1])
        out = mul.outputs[0]
        if paper > 0:
            tc = N.new("ShaderNodeTexCoord")
            # 종이 섬유 얼룩
            noise = N.new("ShaderNodeTexNoise")
            noise.inputs["Scale"].default_value = 45
            noise.inputs["Detail"].default_value = 6
            L.new(tc.outputs["Object"], noise.inputs["Vector"])
            # 구겨진 주름 선
            vor = N.new("ShaderNodeTexVoronoi")
            vor.feature = "DISTANCE_TO_EDGE"
            vor.inputs["Scale"].default_value = 34
            L.new(tc.outputs["Object"], vor.inputs["Vector"])
            crease = N.new("ShaderNodeMapRange")
            crease.inputs["From Max"].default_value = 0.07
            crease.inputs["To Min"].default_value = 1 - 0.14 * paper * CREASE
            crease.inputs["To Max"].default_value = 1
            L.new(vor.outputs["Distance"], crease.inputs["Value"])
            blot = N.new("ShaderNodeMapRange")
            blot.inputs["From Min"].default_value = 0.3
            blot.inputs["From Max"].default_value = 0.7
            blot.inputs["To Min"].default_value = 1 - 0.13 * paper
            blot.inputs["To Max"].default_value = 1 + 0.10 * paper
            L.new(noise.outputs[0], blot.inputs["Value"])
            f = N.new("ShaderNodeMath")
            f.operation = "MULTIPLY"
            L.new(crease.outputs[0], f.inputs[0])
            L.new(blot.outputs[0], f.inputs[1])
            sc = N.new("ShaderNodeVectorMath")
            sc.operation = "SCALE"
            L.new(out, sc.inputs[0])
            L.new(f.outputs[0], sc.inputs["Scale"])
            out = sc.outputs[0]
            bump = N.new("ShaderNodeBump")
            bump.inputs["Strength"].default_value = 0.5 * paper
            bump.inputs["Distance"].default_value = 0.003
            L.new(f.outputs[0], bump.inputs["Height"])
            L.new(bump.outputs[0], bsdf.inputs["Normal"])
        L.new(out, bsdf.inputs["Base Color"])
        mats[name] = m
    return mats


# ---------------------------------------------------------------- 메시 도구
class Builder:
    def __init__(self, col, mats, root):
        self.col, self.mats, self.root = col, mats, root
        self.objs = {}

    def mesh(self, name, verts, faces, fmats, tri=True, tint=0.08, solid=0, offset=-1, bevel=0, sharp=()):
        """verts는 px 단위. fmats는 면마다의 머티리얼 이름(또는 하나)."""
        if isinstance(fmats, str):
            fmats = [fmats] * len(faces)
        me = bpy.data.meshes.new(PREFIX + name)
        me.from_pydata([Vector(v) * S for v in verts], [], faces)
        used = list(dict.fromkeys(fmats))
        for u in used:
            me.materials.append(self.mats[u])
        for p, m in zip(me.polygons, fmats):
            p.material_index = used.index(m)
        me.validate()
        soft = SOFT.get(name, SOFT_DEFAULT) if STYLE != "lowpoly" else None
        if name in ROUND and STYLE in ("bevel", "facet"):
            soft = (1, 0.0, 60, 0.6)
        elif STYLE == "bevel":
            soft = None
        elif STYLE == "facet" and soft:
            soft = (1, max(soft[1], 0.35), *soft[2:])
        if STYLE != "lowpoly":
            tri, tint = tri and soft is None and STYLE != "bevel", tint * 0.2
        bm = bmesh.new()
        bm.from_mesh(me)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=1e-5)
        bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
        if tri:
            bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
        bm.to_mesh(me)
        bm.free()
        o = bpy.data.objects.new(PREFIX + name, me)
        self.col.objects.link(o)
        o.parent = self.root
        if soft:
            soften(o, *soft, sharp)
            if STYLE == "facet" and name not in ROUND:
                me.shade_flat()
        elif STYLE == "bevel" and not bevel:
            me.shade_smooth()
            md = o.modifiers.new("SoftEdge", "BEVEL")
            md.limit_method, md.angle_limit = "ANGLE", math.radians(8)
            md.width, md.segments = EDGE * S, 2
            md.harden_normals = True
        if solid:
            md = o.modifiers.new("Paper", "SOLIDIFY")
            md.thickness, md.offset = solid * S, offset
        if bevel:
            md = o.modifiers.new("Edge", "BEVEL")
            md.width, md.segments = bevel * S * (2 if STYLE != "lowpoly" else 1), (2 if STYLE != "lowpoly" else 1)
        attr = me.color_attributes.new("Tint", "FLOAT_COLOR", "CORNER")
        for p in me.polygons:
            t = 1 + rng.uniform(-tint, tint)
            for li in p.loop_indices:
                attr.data[li].color = (t, t, t, 1)
        self.objs[name] = o
        return o

    def mirror(self, name, verts, faces, fmats, **kw):
        """x>=0 반쪽을 좌우로 복제해 한 메시로."""
        n = len(verts)
        if isinstance(fmats, str):
            fmats = [fmats] * len(faces)
        v2 = list(verts) + [(-x, y, z) for x, y, z in verts]
        f2 = list(faces) + [tuple(i + n for i in reversed(f)) for f in faces]
        return self.mesh(name, v2, f2, list(fmats) * 2, **kw)


def soften(o, level, base, angle, hard, sharp=()):
    """크리스를 준 세분화 + 부드러운 셰이딩. 세분화로 줄어드는 만큼 조절점을 바깥으로 밀어 비율을 지킨다."""
    me = o.data
    bm = bmesh.new()
    bm.from_mesh(me)
    lay = bm.edges.layers.float.new("crease_edge")
    for e in bm.edges:
        big = len(e.link_faces) == 2 and e.calc_face_angle(0) > math.radians(angle)
        e[lay] = hard if big else base
    bm.to_mesh(me)
    bm.free()
    md = o.modifiers.new("Soften", "SUBSURF")
    md.levels = md.render_levels = level
    md.boundary_smooth = "PRESERVE_CORNERS"
    me.shade_smooth()
    if sharp:
        vc = me.attributes.new("crease_vert", "FLOAT", "POINT")
        for i, v in enumerate(me.vertices):
            if any((v.co / S - Vector((sx * x, y, z))).length < 0.5 for x, y, z in sharp for sx in (1, -1)):
                vc.data[i].value = 0.75
    orig = [v.co.copy() for v in me.vertices]
    for _ in range(3):
        bpy.context.view_layer.update()
        ev = o.evaluated_get(bpy.context.evaluated_depsgraph_get())
        now = [ev.data.vertices[i].co.copy() for i in range(len(orig))]
        for v, a, c in zip(me.vertices, orig, now):
            v.co += (a - c) * 0.45
        me.update()


def ring(c, u, v, ru, rv, n, phase=0.0, jit=0.0):
    """중심 c, 축 u·v 평면의 n각형."""
    c, u, v = Vector(c), Vector(u), Vector(v)
    out = []
    for i in range(n):
        a = 2 * math.pi * (i + phase) / n
        k = 1 + rng.uniform(-jit, jit) * {"lowpoly": 1, "soft": 0.7}.get(STYLE, 0.5)
        out.append(tuple(c + u * math.cos(a) * ru * k + v * math.sin(a) * rv * k))
    return out


def loft(rings, mats, cap0=True, cap1=True, tip=None):
    """링들을 이어 붙인다. mats는 구간마다 하나."""
    n = len(rings[0])
    verts = [p for r in rings for p in r]
    faces, fm = [], []
    for k in range(len(rings) - 1):
        for i in range(n):
            j = (i + 1) % n
            faces.append((k * n + i, k * n + j, (k + 1) * n + j, (k + 1) * n + i))
            fm.append(mats if isinstance(mats, str) else mats[k])
    if cap0:
        faces.append(tuple(range(n)))
        fm.append(fm[0])
    last = (len(rings) - 1) * n
    if tip is not None:
        verts.append(tuple(tip))
        for i in range(n):
            faces.append((last + i, last + (i + 1) % n, len(verts) - 1))
            fm.append(fm[last - 1] if isinstance(mats, str) else mats[-1])
    elif cap1:
        faces.append(tuple(range(last, last + n)))
        fm.append(mats if isinstance(mats, str) else mats[-1])
    return verts, faces, fm


X, Y, Z = Vector((1, 0, 0)), Vector((0, 1, 0)), Vector((0, 0, 1))


def bvh(o):
    bpy.context.view_layer.update()
    me = o.evaluated_get(bpy.context.evaluated_depsgraph_get()).data
    return BVHTree.FromPolygons([v.co.copy() for v in me.vertices], [tuple(p.vertices) for p in me.polygons])


def oriented(c, right, up, pts):
    """중심 c에서 (right, up, normal) 좌표계의 점들을 px 월드로."""
    c, right, up = Vector(c), Vector(right).normalized(), Vector(up).normalized()
    nrm = right.cross(up)
    return [tuple(c + right * a + up * b + nrm * d) for a, b, d in pts]


def box_pts(w, h, d0, d1, taper=1.0):
    w, h = w / 2, h / 2
    return [(-w, -h, d0), (w, -h, d0), (w, h, d0), (-w, h, d0),
            (-w * taper, -h * taper, d1), (w * taper, -h * taper, d1),
            (w * taper, h * taper, d1), (-w * taper, h * taper, d1)]


BOX = [(0, 3, 2, 1), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]


def frame(w, h, t, d):
    """사각 버클 테두리: (right, up, normal) 로컬."""
    pts = []
    for dd in (0, d):
        for ww, hh in ((w / 2, h / 2), (w / 2 - t, h / 2 - t)):
            pts += [(-ww, -hh, dd), (ww, -hh, dd), (ww, hh, dd), (-ww, hh, dd)]
    f = []
    for i in range(4):
        j = (i + 1) % 4
        f += [(8 + i, 8 + j, 12 + j, 12 + i), (i, 4 + i, 4 + j, j),
              (i, j, 8 + j, 8 + i), (4 + i, 12 + i, 12 + j, 4 + j)]
    return pts, f


# ---------------------------------------------------------------- 머리
def build_head(b):
    P = {
        "C0": (0, -5, 822), "C1": (0, -92, 738), "C2": (0, -140, 634), "C3": (0, -170, 604),
        "C4": (0, -166, 588), "C5": (0, -132, 543), "C6": (0, -72, 527), "C7": (0, 0, 525),
        "C8": (0, 65, 535), "C9": (0, 108, 556), "C10": (0, 161, 640), "C11": (0, 108, 752),
        "S1": (60, -100, 712), "S2": (25, -139, 626), "B1": (130, -55, 684), "T": (208, 10, 608),
        "M1": (58, -113, 681), "M2": (112, -80, 671), "M3": (150, -50, 580), "M4": (86, -106, 568),
        "M5": (35, -137, 620), "L1": (150, -18, 558), "L2": (108, -52, 530),
        "N1": (38, -142, 584), "K1": (56, -116, 546),
        "U1": (95, -10, 786), "U2": (160, 8, 696), "V1": (118, 88, 742),
        "W": (135, 92, 576), "E": (78, 52, 531),
    }
    F = [
        ("Fur", "C0 U1 S1 C1"), ("Fur", "U1 B1 S1"), ("Fur", "U1 U2 B1"), ("Fur", "U2 T B1"),
        ("Fur", "C1 S1 S2 C2"),
        ("Cream", "S1 B1 M2 M1"), ("Cream", "B1 T M3 M2"), ("Cream", "S1 M1 M5 S2"),
        ("Cream", "T L1 M3"), ("Cream", "L1 L2 M4 M3"), ("Cream", "L2 K1 M4"),
        ("Cream", "K1 N1 M4"), ("Cream", "N1 M5 M4"), ("Cream", "S2 M5 N1"),
        ("Cream", "C2 S2 N1 C3"), ("Cream", "C3 N1 C4"), ("Cream", "C4 N1 K1 C5"),
        ("Cream", "C5 K1 L2 C6"),
        ("Dark", "M1 M2 M5"), ("Dark", "M2 M3 M4"), ("Dark", "M2 M4 M5"),
        ("Fur", "C0 C11 V1 U1"), ("Fur", "U1 V1 U2"), ("Fur", "V1 T U2"), ("Fur", "V1 C11 C10"),
        ("Fur", "V1 C10 T"), ("Fur", "T C10 W"), ("Fur", "C10 C9 W"), ("Fur", "C9 C8 E W"),
        ("Fur", "T W L1"), ("Fur", "W E L1"), ("Fur", "E L2 L1"), ("Fur", "C8 C7 E"),
        ("Fur", "C7 L2 E"), ("Fur", "C7 C6 L2"),
    ]
    keys = list(P)
    head = b.mirror("Head", [P[k] for k in keys],
                    [tuple(keys.index(k) for k in f.split()) for _, f in F], [m for m, _ in F])

    # 귀: 앞면(크림)에 붉은 안쪽을 파 넣은 뒤집힌 콘
    T, Fr, G, O = (Vector(v) for v in ((164, 16, 888), (76, -30, 788), (145, 24, 712), (181, 44, 770)))
    Bk1, Bk2, J, Pi = (Vector(v) for v in ((38, 46, 806), (112, 94, 802), (155, 64, 684), (85, 30, 680)))
    r1, r2, r3 = (Vector(v) for v in ((156, 4, 836), (95, -24, 780), (143, 18, 726)))
    rc = (r1 + r2 + r3) / 3 + Vector((-2, 24, -4))
    ev = [T, Fr, G, O, Bk1, Bk2, J, Pi, r1, r2, r3, rc]
    ef = [("Cream", (0, 1, 9, 8)), ("Cream", (1, 2, 10, 9)), ("Cream", (0, 8, 10, 3)), ("Cream", (3, 10, 2)),
          ("EarRed", (8, 9, 11)), ("EarRed", (9, 10, 11)), ("EarRed", (10, 8, 11)),
          ("FurDark", (3, 2, 6)), ("Fur", (0, 3, 6, 5)), ("FurDark", (0, 5, 4)), ("Fur", (0, 4, 1)),
          ("Fur", (1, 4, 7)), ("FurDark", (4, 5, 7)), ("FurDark", (5, 6, 7)), ("Fur", (6, 2, 7)), ("Fur", (2, 1, 7))]
    b.mirror("Ears", [tuple(v) for v in ev], [f for _, f in ef], [m for m, _ in ef])

    # 눈: 가면 면에 얹은 세로 캡슐
    tree = bvh(head)
    hit, nrm, _, _ = tree.ray_cast(Vector((70, -400, 629)) * S, Y)
    if nrm.y > 0:
        nrm = -nrm
    c = hit / S
    up = (Z - nrm * Z.dot(nrm)).normalized()
    right = up.cross(nrm)
    outline = []
    for i in range(12):
        a = 2 * math.pi * i / 12
        outline.append((9 * math.cos(a), 9 * math.sin(a) + (20 if math.sin(a) >= 0 else -20)))
    pts = [(x, y, -10) for x, y in outline] + [(x, y, 5) for x, y in outline] + \
          [(x * 0.6, y * 0.9, 7.5) for x, y in outline]
    ev = oriented(c, right, up, pts)
    ef = [(k * 12 + i, k * 12 + (i + 1) % 12, (k + 1) * 12 + (i + 1) % 12, (k + 1) * 12 + i)
          for k in range(2) for i in range(12)]
    ef += [tuple(range(24, 36)), tuple(range(11, -1, -1))]
    b.mirror("Eyes", ev, ef, "Black", tint=0)

    # 코와 입선
    rs = [ring((0, y, z), X, Z, rx, rz, 8, 0.5) for y, z, rx, rz in
          ((-156, 597, 10, 7), (-169, 598, 13, 9), (-178, 598, 9, 6))]
    v, f, m = loft(rs, "Black")
    b.mesh("Nose", v, f, m, tint=0)
    a, c5 = Vector((0, -166, 588)), Vector((0, -132, 543))
    d = (c5 - a).normalized()
    out = Vector((0, d.z, -d.y))
    out = out if out.y < 0 else -out
    p0, p1 = a + d * 2, a + d * 24
    mv = [tuple(p + X * s * 1.0 + out * o) for p in (p0, p1) for s in (-1, 1) for o in (-2, 1)]
    b.mesh("Mouth", mv, [(0, 1, 3, 2), (4, 6, 7, 5), (1, 5, 7, 3), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4)],
           "Dark", tint=0)


# ---------------------------------------------------------------- 몸
def build_body(b):
    n = 12
    prof = [(528, 58, 48), (500, 92, 66), (462, 106, 78), (405, 113, 85), (338, 112, 86), (300, 114, 87)]
    rs = [ring((0, 0, z), X, Y, rx, ry, n, 0.5, 0.012) for z, rx, ry in prof]
    hem = [(x, y, 215 + rng.choice((-5, 0, 6))) for x, y, _ in ring((0, 0, 0), X, Y, 142, 106, n, 0.5, 0.02)]
    under = [(x * 0.92, y * 0.92, 222) for x, y, _ in hem]
    v, f, m = loft(rs + [hem, under], "Cloth")
    torso = b.mesh("Torso", v, f, m)
    b.mesh("Neck", *loft([ring((0, 0, z), X, Y, 50, 44, 10) for z in (490, 545)], "Dark"))
    # 망토 아래로 보이는 어두운 속옷 깃
    vt = [(-34, -84, 500), (-26, -64, 531), (26, -64, 531), (34, -84, 500), (20, -87, 462), (0, -88, 444), (-20, -87, 462)]
    b.mesh("Undershirt", vt + [(x, y + 18, z) for x, y, z in vt],
           [(0, 1, 2, 3), (0, 3, 4, 5, 6), (10, 9, 8, 7), (13, 12, 11, 10, 7)] +
           [(i, i + 7, (i + 1) % 7 + 7, (i + 1) % 7) for i in range(7)], "Dark")

    # 팔 (T포즈). 안쪽에서 바깥쪽으로
    def xr(x, r, jit=0.03, cy=8, cz=471, ph=0.5):
        return ring((x, cy, cz), Y, Z, r, r, 10, ph, jit)
    b.mirror("Arms", *loft([xr(90, 38), xr(150, 38), xr(205, 39), xr(255, 35)], "Cream"))
    b.mirror("Cuffs", *loft([xr(245, 34, 0), xr(244, 42), xr(302, 41), xr(301, 33, 0)], "Dark"))
    b.mirror("Hands", *loft([xr(296, 30, 0), xr(318, 36), xr(358, 36), xr(388, 31), xr(404, 18)], "Dark",
                            tip=(408, 8, 471)))

    # 반바지: 다리 두 개 + 골반
    def leg(z, cx, rx, cy, ry, jit=0.02):
        return ring((cx, cy, z), X, Y, rx, ry, 8, 0.5, jit)
    k = 1 / math.cos(math.pi / 8)
    b.mirror("Shorts", *loft([leg(250, 60, 58 * k, 0, 66 * k), leg(212, 65, 61 * k, 4, 66 * k),
                              leg(154, 71, 57 * k, 6, 57 * k), leg(160, 71, 48 * k, 6, 48 * k)], "Shorts"))

    # 부츠: 접힌 목 + 몸통 + 발
    cuff_b = [(x, y, 110 + (-7 if i % 2 else 5)) for i, (x, y, _) in enumerate(leg(0, 72, 54 * k, 8, 56 * k))]
    b.mirror("BootCuffs", *loft([leg(140, 72, 40 * k, 8, 42 * k), leg(157, 72, 47 * k, 8, 50 * k), cuff_b,
                                 leg(118, 72, 38 * k, 8, 40 * k)], "Boot"))
    b.mirror("Boots", *loft([leg(130, 73, 41 * k, 8, 45 * k), leg(95, 73, 38 * k, 9, 43 * k),
                             leg(52, 76, 33 * k, 10, 38 * k), leg(30, 81, 41 * k, -1, 54 * k),
                             leg(0, 84, 45 * k, -1, 63 * k, 0)], "Boot"))
    return torso


def build_tail(b):
    h = Vector((-0.66, 0.75, 0)).normalized()
    side = h.cross(Z)
    # (중심, 반지름, 기울기 각도) — 끝으로 갈수록 위를 본다
    data = [((-20, 78, 302), 22, 5), ((-62, 118, 288), 62, 14), ((-122, 178, 268), 108, 22),
            ((-170, 222, 264), 127, 27), ((-216, 262, 280), 120, 31), ((-252, 294, 306), 96, 35),
            ((-282, 320, 330), 54, 38)]
    rs = []
    for c, r, deg in data:
        a = math.radians(deg)
        up = Z * math.cos(a) - h * math.sin(a)
        rs.append(ring(c, side, up, r, r, 8, 0.3, 0.035))
    b.mesh("Tail", *loft(rs, ["Cream", "Dark", "Cream", "Cream", "Dark", "Dark"], tip=(-290, 328, 337)))


# ---------------------------------------------------------------- 옷과 장비
def build_gear(b, torso):
    top = [(10, -68), (36, -66), (64, -57), (88, -42), (102, -20), (106, 5), (100, 30), (84, 52), (45, 68), (0, 74)]
    hem = [(6, -92, 482), (40, -99, 446), (74, -102, 412), (148, -74, 396), (152, -42, 458), (158, 8, 519),
           (152, 56, 458), (148, 94, 396), (76, 100, 424), (0, 96, 448)]
    n = len(top)
    strip = [(i, i + 1, n + i + 1, n + i) for i in range(n - 1)]
    b.mirror("Cape", [(x, y, 530) for x, y in top] + hem, strip, "Cape", solid=4, offset=1, tint=0.09,
             sharp=(hem[3], hem[7]))
    roll = [(8, -92, 492), (42, -90, 498), (74, -78, 506), (102, -56, 513), (115, -24, 516), (119, 6, 517),
            (113, 40, 515), (96, 70, 505), (50, 98, 474), (0, 110, 440)]
    mid = [((x + r[0]) / 2 * 1.04, (y + r[1]) / 2 * 1.06, (534 + r[2]) / 2 + 5)
           for (x, y), r in zip(top, roll)]
    mid[0], mid[-1] = (8, mid[0][1], mid[0][2]), (0, mid[-1][1], mid[-1][2])
    strip2 = strip + [tuple(i + n for i in f) for f in strip]
    b.mirror("Collar", [(x, y, 534) for x, y in top] + mid + roll, strip2, "Cape", solid=4, offset=1, tint=0.09)

    def sl(x, r, jit=0.02):
        return ring((x, 8, 470), Y, Z, r, r, 10, 0.5, jit)
    end = [(183 + rng.uniform(-4, 4), y, z) for _, y, z in sl(0, 46)]
    b.mirror("Sleeves", *loft([sl(84, 44), sl(130, 47), end, sl(176, 39, 0)], "Cape"), tint=0.09)

    gold = [ring((0, -102 + dy, 499), X, Z, r, r, 8, 0.5) for dy, r in ((12, 8), (4, 14), (-6, 13), (-13, 6))]
    b.mesh("Clasp", *loft(gold, "Gold"), tint=0.03)

    # 허리띠와 버클
    belt = [ring((0, 0, z), X, Y, rx, ry, 12, 0.5) for z, rx, ry in
            ((300, 112, 85), (299, 120, 93), (337, 118, 92), (337, 110, 84))]
    b.mesh("Belt", *loft(belt, "Leather", cap0=False, cap1=False))
    p, f = frame(62, 50, 10, 8)
    b.mesh("BeltBuckle", oriented((0, -91, 316), X, Z, p), f, "Gold", tint=0.03, bevel=1)

    # 어깨끈: 몸통을 비스듬히 감는 띠 (z = 429 - 0.846x)
    tree = bvh(torso)

    def surf(a, dz, off):
        d = Vector((math.cos(a), math.sin(a), 0))
        z = 429.0
        for _ in range(25):
            h = tree.ray_cast(Vector((0, 0, z)) * S + d * 1.0, -d)[0]
            r = (h / S).xy.length if h else 60
            z = 0.5 * z + 0.5 * max(318, min(512, 429 - 0.846 * d.x * r))
        zz = max(322, min(522, z + dz))
        h = tree.ray_cast(Vector((0, 0, zz)) * S + d * 1.0, -d)[0]
        r = (h / S).xy.length + off
        return (d.x * r, d.y * r, zz)
    m = 28
    sv, sf = [], []
    for i in range(m):
        a = 2 * math.pi * i / m
        sv += [surf(a, -21, -2), surf(a, -21, 6), surf(a, 21, 6), surf(a, 21, -2)]
        j = (i + 1) % m
        sf += [(i * 4 + q, i * 4 + q + 1, j * 4 + q + 1, j * 4 + q) for q in range(3)]
    b.mesh("Strap", sv, sf, "Strap", tint=0.04)
    sb = bvh(b.objs["Strap"])
    hit, nrm, _, _ = sb.ray_cast(Vector((9, -400, 418)) * S, Y)
    c = hit / S
    r = Vector((1, 0, -0.85)).normalized()
    p, f = frame(38, 38, 7, 7)
    b.mesh("StrapBuckle", oriented(c + Vector((0, 2, 0)), r, r.cross(Vector((0, 1, 0))) * -1
                                   if r.cross(Vector((0, 1, 0))).z < 0 else r.cross(Vector((0, 1, 0))), p),
           f, "Gold", tint=0.03, bevel=0.8)

    # 가방 (캐릭터 왼쪽 앞 골반)
    a = math.radians(-24)
    nrm = Vector((math.cos(a), math.sin(a), 0))
    right = Z.cross(nrm)
    c = Vector((0, 0, 296)) + nrm * 127
    b.mesh("Pouch", oriented(c, right, Z, [(x * (1.06 if y < 0 else 0.94), y, d) for x, y, d in
                                           box_pts(80, 100, -14, 34, 0.94)]), BOX, "Leather", bevel=3)
    fl = [(-42, 49, -15), (42, 49, -15), (41, 49, 35), (-41, 49, 35),
          (41, 8, 38), (12, -2, 39), (-12, -2, 39), (-41, 8, 38)]
    b.mesh("PouchFlap", oriented(c, right, Z, fl), [(0, 1, 2, 3), (3, 2, 4, 5, 6, 7)], "Leather", solid=5, offset=1)
    btn = [oriented(c, right, Z, [(x, z + 10, d) for x, _, z in ring((0, 0, 0), X, Z, rr, rr, 8, 0.5)])
           for d, rr in ((42, 8), (50, 8), (53, 5))]
    b.mesh("PouchButton", *loft(btn, "Dark"), tint=0)
    b.mesh("PouchTab", oriented(c, right, Z, [(-5, 2, 40), (5, 2, 40), (7, -20, 36), (0, -30, 36), (-7, -20, 36)]),
           [(0, 1, 2, 3, 4)], "Leather", solid=4, offset=1)


def build():
    col = reset()
    root = bpy.data.objects.new(PREFIX + "Root", None)
    root.empty_display_size = 0.2
    col.objects.link(root)
    b = Builder(col, make_materials(), root)
    build_head(b)
    torso = build_body(b)
    build_tail(b)
    build_gear(b, torso)
    bpy.context.view_layer.update()
    return b
