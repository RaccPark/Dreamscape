"""성 내부 모듈 키트 (SM_CK_*). 400cm 그리드.

규약
- 벽: 방 안쪽 면 = 로컬 x=0, 면은 -X를 향한다(두께는 +X 쪽 0.6m). 폭은 y -2..2, 바닥 z=0. 피벗 = 안쪽 면 바닥 중앙
- 바닥·플랫폼·기둥·코너: 피벗 = 바닥 중앙
- 계단: 피벗 = 첫 단 앞쪽 바닥 중앙, +X로 올라간다
"""
import math, random, os
import bpy, bmesh
from mathutils import Vector
exec(open(LIB, encoding='utf-8').read(), globals())

MAT_DEFS = [
    ("M_Castle_Stone",     "#7c7280", 0.90),
    ("M_Castle_StoneDark", "#3f3744", 0.95),
    ("M_Castle_Roof",      "#8a8090", 0.85),
    ("M_Castle_Wood",      "#4b3a33", 0.85),
    ("M_Castle_Moss",      "#7d9046", 0.95),
]
PARTS = "CastleKit_Parts"
def get_col(name=PARTS):
    col = bpy.data.collections.get(name)
    if not col:
        col = bpy.data.collections.new(name)
        bpy.context.scene.collection.children.link(col)
    return col

def wipe(name):
    c = bpy.data.collections.get(name)
    if c:
        for o in list(c.objects):
            me = o.data
            bpy.data.objects.remove(o, do_unlink=True)
            if me and me.users == 0:
                bpy.data.meshes.remove(me)
    return get_col(name)

random.seed(21)
MATS = materials()
TINT = (0.9, 1.0)
SOFT = 0.04
H = 6.0      # 높은 벽 높이
T = 0.6      # 벽 두께

def B(name, x0, x1, y0, y1, z0, z1, mi=STONE, soft=SOFT):
    if y0 > y1: y0, y1 = y1, y0
    if x0 > x1: x0, x1 = x1, x0
    return box(name, x0, x1, y0, y1, z0, z1, mi, soft=soft, seg=2)

def frustum(name, xc, yc, z0, z1, hx0, hy0, hx1, hy1, mi=STONE, soft=SOFT):
    bm = bmesh.new()
    for hx, hy, z in ((hx0, hy0, z0), (hx1, hy1, z1)):
        for sx in (-1, 1):
            for sy in (-1, 1):
                bm.verts.new((xc + sx * hx, yc + sy * hy, z))
    bmesh.ops.convex_hull(bm, input=bm.verts)
    for f in bm.faces:
        f.material_index = mi
    ob = _finish(name, bm)
    if soft:
        soften(ob, soft, 2, 30)
    return ob

# --- 첨두 아치 (반폭 hw, 시작 높이 sp, 반지름 r0) ---
def pointed(hw, sp, r0, o=0.0, steps=3):
    c = r0 - hw
    R = r0 + o
    ta = math.acos(c / R)
    right = [(-c + R * math.cos(ta * i / steps), sp + R * math.sin(ta * i / steps)) for i in range(steps + 1)]
    return right + [(-y, z) for y, z in reversed(right)][1:]

def apex(hw, sp, r0, o=0.0):
    c = r0 - hw
    return sp + math.sqrt((r0 + o) ** 2 - c * c)

def u_frame(hw, sp, r0, o_in, o_out):
    return ([(-(hw + o_out), 0), (-(hw + o_in), 0)] + list(reversed(pointed(hw, sp, r0, o_in)))
            + [(hw + o_in, 0), (hw + o_out, 0)] + pointed(hw, sp, r0, o_out))

def glyph(xf, yc, zc, s=0.5):
    B("Glyph", xf - 0.14, xf + 0.02, yc - s / 2, yc + s / 2, zc + s * 0.25, zc + s * 0.45, soft=0.02)
    for k in (-1, 1):
        B("Glyph", xf - 0.1, xf + 0.02, yc + k * s * 0.32 - 0.07, yc + k * s * 0.32 + 0.07, zc - s * 0.45, zc + s * 0.25, soft=0.02)
    B("Glyph", xf - 0.18, xf + 0.02, yc - 0.06, yc + 0.06, zc - s * 0.2, zc + s * 0.25, soft=0.02)
    B("Glyph", xf - 0.14, xf + 0.02, yc - s * 0.42, yc + s * 0.42, zc - s * 0.6, zc - s * 0.45, soft=0.02)

def corbels(x0, x1, ya, yb, ztop, h=0.3, w=0.22, step=0.5):
    n = max(1, int(round((yb - ya) / step)))
    for i in range(n + 1):
        y = ya + (yb - ya) * i / n
        B("Corbel", x0, x1, y - w / 2, y + w / 2, ztop - h, ztop, soft=0.02)
        B("Corbel", x0 + (x1 - x0) * 0.45, x1, y - w / 2, y + w / 2, ztop - h * 1.7, ztop - h, soft=0.02)

# ---------- 공통: 높은 벽 바탕 (본체·기단·모서리 반기둥·처마) ----------
def tall_wall_base(band=True, band_skip=0.0):
    B("Body", 0, T, -2, 2, 0, H)
    B("Plinth", -0.25, 0.05, -2, 2, 0, 0.4)
    B("Plinth2", -0.12, 0.05, -2, 2, 0.4, 0.65)
    for s in (-1, 1):   # 모서리 반기둥: 이웃 벽과 붙으면 기둥 하나가 된다
        y0, y1 = sorted((s * 1.68, s * 2.0))
        B("HalfPier", -0.45, 0.05, y0, y1, 0, 5.5)
        B("HalfPierFoot", -0.55, 0.05, y0 - (0.06 if s < 0 else 0), y1 + (0.06 if s > 0 else 0), 0, 0.5)
        B("HalfPierCap", -0.58, 0.05, y0 - (0.06 if s < 0 else 0), y1 + (0.06 if s > 0 else 0), 5.5, 5.72)
    B("Cornice", -0.38, T + 0.1, -2, 2, 5.72, 6.0)
    B("TopCap", -0.1, T - 0.1, -2, 2, 6.0, 6.18)
    corbels(-0.3, 0.02, -1.4, 1.4, 5.72)
    if band:
        if band_skip <= 0:
            B("Band", -0.12, 0.05, -1.68, 1.68, 3.05, 3.27)
        else:
            for s in (-1, 1):
                y0, y1 = sorted((s * band_skip, s * 1.68))
                B("Band", -0.12, 0.05, y0, y1, 3.05, 3.27)

def niche(xf, yc, w, z0, z1, deep=0.26, frame=0.18):
    B("NichePanel", xf - 0.02, xf + 0.05, yc - w / 2, yc + w / 2, z0, z1, DARK, soft=0)
    for s in (-1, 1):
        y0, y1 = sorted((yc + s * w / 2, yc + s * (w / 2 + frame)))
        B("NicheJamb", xf - deep, xf + 0.05, y0, y1, z0, z1 + frame)
    B("NicheSill", xf - deep - 0.08, xf + 0.05, yc - w / 2 - frame - 0.08, yc + w / 2 + frame + 0.08, z0 - 0.2, z0)
    prism_x("NicheHood", [(yc - w / 2 - frame, z1), (yc + w / 2 + frame, z1), (yc, z1 + w * 0.75)], xf - deep, xf + 0.05, STONE, None, soft=SOFT)

# ================= 조각 정의 =================
def k_wall_tall():
    tall_wall_base()
    for s in (-1, 1):
        B("Rib", -0.2, 0.05, s * 0.75 - 0.12, s * 0.75 + 0.12, 0.65, 5.42)

def k_wall_tall_niche():
    tall_wall_base(band_skip=0.85)
    niche(0.0, 0.0, 1.1, 1.0, 4.3)
    glyph(0.0, 0.0, 5.05, 0.55)

def k_wall_door():
    HW, SP, R0 = 1.3, 2.4, 2.1
    prof = [(-2, 0), (-HW, 0)] + list(reversed(pointed(HW, SP, R0))) + [(HW, 0), (2, 0), (2, H), (-2, H)]
    prism_x("DoorBody", prof, 0, T, STONE, None, soft=SOFT)
    B("Plinth", -0.25, 0.05, -2, -HW - 0.6, 0, 0.4); B("Plinth", -0.25, 0.05, HW + 0.6, 2, 0, 0.4)
    for s in (-1, 1):
        y0, y1 = sorted((s * 1.68, s * 2.0))
        B("HalfPier", -0.45, 0.05, y0, y1, 0, 5.5)
        B("HalfPierCap", -0.58, 0.05, y0 - (0.06 if s < 0 else 0), y1 + (0.06 if s > 0 else 0), 5.5, 5.72)
    B("Cornice", -0.38, T + 0.1, -2, 2, 5.72, 6.0)
    B("TopCap", -0.1, T - 0.1, -2, 2, 6.0, 6.18)
    corbels(-0.3, 0.02, -1.4, 1.4, 5.72)
    for o_in, o_out, xf in ((0.0, 0.3, -0.2), (0.3, 0.6, -0.42)):
        prism_x("DoorFrame", u_frame(HW, SP, R0, o_in, o_out), xf, 0.02, STONE, None, soft=SOFT)
    a = apex(HW, SP, R0, 0.6)
    B("DoorKey", -0.6, 0.02, -0.26, 0.26, a - 0.3, a + 0.3)
    B("DoorKeyTop", -0.35, 0.02, -0.15, 0.15, a + 0.3, 5.42)
    # 통로 안쪽면을 어둡게 (얇은 라이닝)
    prism_x("DoorLining", u_frame(HW, SP, R0, -0.02, 0.0), 0.0, T, DARK, None, soft=0)

def k_wall_low():
    B("Body", 0, T, -2, 2, 0, 1.0)
    B("Plinth", -0.15, T + 0.15, -2, 2, 0, 0.3)
    B("Cap", -0.14, T + 0.14, -2, 2, 1.0, 1.22)
    for s in (-1, 1):
        y0, y1 = sorted((s * 1.72, s * 2.0))
        B("Post", -0.2, T + 0.2, y0, y1, 0, 1.45)
    B("Post", -0.2, T + 0.2, -0.16, 0.16, 0, 1.38)

def k_pillar():
    B("Base", -0.62, 0.62, -0.62, 0.62, 0, 0.35)
    B("Base2", -0.5, 0.5, -0.5, 0.5, 0.35, 0.6)
    B("Shaft", -0.38, 0.38, -0.38, 0.38, 0.6, 5.3)
    B("Band", -0.45, 0.45, -0.45, 0.45, 2.8, 3.0)
    for s in (-1, 1):
        B("Flute", -0.46, -0.38, s * 0.18 - 0.08, s * 0.18 + 0.08, 0.6, 5.3, soft=0.02)
    frustum("Capital", 0, 0, 5.3, 5.7, 0.4, 0.4, 0.58, 0.58)
    B("Abacus", -0.62, 0.62, -0.62, 0.62, 5.7, 6.0)

def k_corner():
    B("Core", -0.6, 0.6, -0.6, 0.6, 0, H)
    B("Foot", -0.72, 0.72, -0.72, 0.72, 0, 0.5)
    B("Cap", -0.75, 0.75, -0.75, 0.75, 5.5, 6.0)
    frustum("Top", 0, 0, 6.0, 6.6, 0.6, 0.6, 0.22, 0.22)
    for s in (-1, 1):   # 네 면의 세로 리브
        B("Rib", s * 0.58, s * 0.7, -0.12, 0.12, 0.5, 5.5, soft=0.02)
        B("Rib", -0.12, 0.12, s * 0.58, s * 0.7, 0.5, 5.5, soft=0.02)

def k_floor():
    B("FloorBase", -2, 2, -2, 2, -0.35, -0.025, DARK, soft=0)   # 줄눈 사이로 보이는 어두운 바닥
    for ix in (-1, 1):
        for iy in (-1, 1):
            x0, y0 = (0 if ix > 0 else -2), (0 if iy > 0 else -2)
            B("Slab", x0 + 0.02, x0 + 1.98, y0 + 0.02, y0 + 1.98, -0.3, 0.0, soft=0.03)

def k_stairs():
    N, RUN, RISE = 6, 4.0 / 6, 0.25
    for i in range(N):
        B("Step", i * RUN, (i + 1) * RUN, -2, 2, 0, (i + 1) * RISE, soft=0.03)
    for s in (-1, 1):
        y0, y1 = sorted((s * 2.0, s * 2.3))
        for i in range(N):
            B("Stringer", i * RUN, (i + 1) * RUN, y0, y1, 0, (i + 1) * RISE + 0.2, soft=0.03)

def k_platform():
    PH = 1.5
    B("Block", -2, 2, -2, 2, 0, PH - 0.2)
    B("Lip", -2.08, 2.08, -2.08, 2.08, PH - 0.2, PH)
    B("Foot", -2.12, 2.12, -2.12, 2.12, 0, 0.25)
    for s in (-1, 1):
        B("Rib", -2.12, -1.95, s * 1.0 - 0.12, s * 1.0 + 0.12, 0.25, PH - 0.2, soft=0.02)
        B("Rib", -1.0 * s - 0.12, -1.0 * s + 0.12, -2.12, -1.95, 0.25, PH - 0.2, soft=0.02)
        B("Rib", -1.0 * s - 0.12, -1.0 * s + 0.12, 1.95, 2.12, 0.25, PH - 0.2, soft=0.02)
    corbels(-2.14, -1.98, -1.6, 1.6, PH - 0.2, h=0.2, w=0.18, step=0.8)

def k_moss():
    for _ in range(7):
        s = random.uniform(0.25, 0.55)
        blob((random.uniform(-0.6, 0.6), random.uniform(-0.6, 0.6), 0.02), (s, s * random.uniform(0.6, 1.0), s * 0.35), random.uniform(0, 3))

KIT = [
    ("SM_CK_Wall_Tall", k_wall_tall),
    ("SM_CK_Wall_TallNiche", k_wall_tall_niche),
    ("SM_CK_Wall_Door", k_wall_door),
    ("SM_CK_Wall_Low", k_wall_low),
    ("SM_CK_Pillar", k_pillar),
    ("SM_CK_Corner", k_corner),
    ("SM_CK_Floor_4x4", k_floor),
    ("SM_CK_Stairs", k_stairs),
    ("SM_CK_Platform_4x4", k_platform),
    ("SM_CK_MossPatch", k_moss),
]

OUT = r"C:\Users\User\Documents\Unreal Projects\Dreamscape\Dreamscape\SourceArt\CastleKit"
os.makedirs(OUT, exist_ok=True)
kitcol = wipe("CastleKit")
wipe(PARTS)

def finalize(name):
    parts = list(get_col(PARTS).objects)
    dg = bpy.context.evaluated_depsgraph_get()
    bm = bmesh.new()
    for o in parts:
        me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
        me.transform(o.matrix_world)
        tmp = bpy.data.objects.new("tmp", me)
        kitcol.objects.link(tmp)
    # 조인
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    tmps = [o for o in kitcol.objects if o.name.startswith("tmp")]
    for o in tmps:
        o.select_set(True)
    bpy.context.view_layer.objects.active = tmps[0]
    bpy.ops.object.join()
    ob = bpy.context.view_layer.objects.active
    ob.name = name
    ob.data.name = name
    bm.free()
    wipe(PARTS)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.01)
    bpy.ops.object.mode_set(mode='OBJECT')
    # 내보내기 (원점 기준)
    for o in bpy.context.view_layer.objects:
        o.select_set(False)
    ob.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, name + ".fbx"), use_selection=True, object_types={'MESH'},
                             apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE', use_mesh_modifiers=True,
                             mesh_smooth_type='FACE', add_leaf_bones=False, bake_anim=False, axis_forward='-Z', axis_up='Y')
    me = ob.data
    me.calc_loop_triangles()
    return ob, len(me.loop_triangles)

info = {}
for i, (name, fn) in enumerate(KIT):
    fn()
    ob, tris = finalize(name)
    ob.location = (-14.0, -22.0 + i * 5.0, 0.0)   # 진열 (내보낸 뒤 옮김)
    info[name] = tris

# ================= 샘플 방 (링크 복제) =================
room = wipe("CastleKit_SampleRoom")
def place(name, loc, rotz=0.0):
    src = bpy.data.objects[name]
    o = src.copy()
    o.location = loc
    o.rotation_euler = (0, 0, math.radians(rotz))
    room.objects.link(o)
for x in (-4, 0, 4):
    for y in (-4, 0, 4):
        place("SM_CK_Floor_4x4", (x, y, 0))
place("SM_CK_Wall_TallNiche", (6, -4, 0)); place("SM_CK_Wall_Door", (6, 0, 0)); place("SM_CK_Wall_TallNiche", (6, 4, 0))
for x, n in ((-4, "SM_CK_Wall_Tall"), (0, "SM_CK_Wall_TallNiche"), (4, "SM_CK_Wall_Tall")):
    place(n, (x, -6, 0), -90); place(n, (x, 6, 0), 90)
place("SM_CK_Wall_Low", (-6, -4, 0), 180); place("SM_CK_Wall_Low", (-6, 4, 0), 180)
place("SM_CK_Corner", (6.3, -6.3, 0)); place("SM_CK_Corner", (6.3, 6.3, 0))
place("SM_CK_Pillar", (1.5, 2.5, 0)); place("SM_CK_Pillar", (-2.5, 2.5, 0))
place("SM_CK_Platform_4x4", (4, -4, 0)); place("SM_CK_Stairs", (-2, -4, 0))
place("SM_CK_MossPatch", (-4.6, 4.6, 0)); place("SM_CK_MossPatch", (5.2, 1.6, 0)); place("SM_CK_MossPatch", (-1.0, -5.3, 0))

result = {"tris": info, "out": OUT}
