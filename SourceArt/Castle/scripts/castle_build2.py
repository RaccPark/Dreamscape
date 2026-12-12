import math, random
exec(open(LIB, encoding='utf-8').read(), globals())

# ---- 단색 톤 팔레트 (레퍼런스: 하나의 석재 톤, 깊이는 매스와 그림자로) ----
MAT_DEFS = [
    ("M_Castle_Stone",     "#7c7280", 0.90),
    ("M_Castle_StoneDark", "#3f3744", 0.95),
    ("M_Castle_Roof",      "#8a8090", 0.85),   # 경사 지붕돌 (같은 계열, 조금 밝게)
    ("M_Castle_Wood",      "#4b3a33", 0.85),
    ("M_Castle_Moss",      "#7d9046", 0.95),
]
random.seed(11)
clear_col()
MATS = materials()
TINT = (0.9, 1.0)

HW = 1.6        # 통로 반폭
SPRING = 2.8    # 아치 시작 높이
R0 = 2.6        # 첨두 아치 반지름 (중심 y = ±(HW-R0))
SOFT = 0.04

def pointed(o=0.0, steps=3):
    """첨두 아치 윗선: (hw+o, spring) → 꼭대기 → (-(hw+o), spring)"""
    c = R0 - HW
    R = R0 + o
    ta = math.acos(c / R)
    right = [(-c + R * math.cos(ta * i / steps), SPRING + R * math.sin(ta * i / steps)) for i in range(steps + 1)]
    left = [(-y, z) for y, z in reversed(right)]
    return right + left[1:]

def apex(o=0.0):
    c = R0 - HW
    return SPRING + math.sqrt((R0 + o) ** 2 - c * c)

def opening(o=0.0):
    return [(-(HW + o), 0), (HW + o, 0)] + pointed(o)

def block_with_gate(half_w, h):
    return [(-half_w, 0), (-HW, 0)] + list(reversed(pointed(0))) + [(HW, 0), (half_w, 0), (half_w, h), (-half_w, h)]

def u_frame(o_in, o_out):
    return [(-(HW + o_out), 0), (-(HW + o_in), 0)] + list(reversed(pointed(o_in))) + [(HW + o_in, 0), (HW + o_out, 0)] + pointed(o_out)

def frustum(name, xc, yc, z0, z1, hx0, hy0, hx1, hy1, mi, soft=SOFT):
    import bmesh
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

def B(name, x0, x1, y0, y1, z0, z1, mi=STONE, soft=SOFT):
    if y0 > y1:
        y0, y1 = y1, y0
    return box(name, x0, x1, y0, y1, z0, z1, mi, soft=soft, seg=2)

def mirror(fn):
    for s in (-1, 1):
        fn(s)

# ---------- 반복 부품 ----------
def crenels(xf, depth, ya, yb, z0, hmin=0.5, hmax=0.8):
    """두꺼운 블록형 총안 (불규칙 폭·높이)"""
    y = ya
    while y < yb - 0.3:
        w = random.uniform(0.55, 0.85)
        ye = min(y + w, yb)
        h = random.uniform(hmin, hmax)
        B("Crenel", xf, xf + depth, y, ye, z0, z0 + h)
        if random.random() < 0.35:   # 위에 작은 덧블록
            B("CrenelTop", xf + 0.08, xf + depth - 0.08, y + 0.1, ye - 0.1, z0 + h, z0 + h + 0.22)
        y = ye + random.uniform(0.28, 0.4)

def ledge(x0, x1, y0, y1, z, t=0.32):
    B("Ledge", x0, x1, y0, y1, z, z + t)
    return z + t

def pier(xf, yc, w, prot, z0, z1, glyph_z=None, band_z=None):
    """수직 기둥: 몸체 + 캡 2단 + 중간 띠 + 문양"""
    B("Pier", xf - prot, xf + 0.05, yc - w / 2, yc + w / 2, z0, z1)
    B("PierCap", xf - prot - 0.15, xf + 0.05, yc - w / 2 - 0.15, yc + w / 2 + 0.15, z1, z1 + 0.28)
    frustum("PierTop", xf - prot / 2 - 0.05, yc, z1 + 0.28, z1 + 0.75, prot / 2 + 0.05, w / 2, prot / 4, w / 4, STONE)
    if band_z:
        B("PierBand", xf - prot - 0.12, xf + 0.05, yc - w / 2 - 0.1, yc + w / 2 + 0.1, band_z, band_z + 0.26)
    B("PierFoot", xf - prot - 0.12, xf + 0.05, yc - w / 2 - 0.1, yc + w / 2 + 0.1, z0, z0 + 0.45)
    if glyph_z:
        glyph(xf - prot, yc, glyph_z, min(0.5, w * 0.6))

def glyph(xf, yc, zc, s=0.5):
    """각진 브래킷 문양 (윗판 + 두 다리 + 가운데 홈)"""
    B("Glyph", xf - 0.14, xf + 0.02, yc - s / 2, yc + s / 2, zc + s * 0.25, zc + s * 0.45, soft=0.02)
    for k in (-1, 1):
        B("Glyph", xf - 0.1, xf + 0.02, yc + k * s * 0.32 - 0.07, yc + k * s * 0.32 + 0.07, zc - s * 0.45, zc + s * 0.25, soft=0.02)
    B("Glyph", xf - 0.18, xf + 0.02, yc - 0.06, yc + 0.06, zc - s * 0.2, zc + s * 0.25, soft=0.02)
    B("Glyph", xf - 0.14, xf + 0.02, yc - s * 0.42, yc + s * 0.42, zc - s * 0.6, zc - s * 0.45, soft=0.02)

def corbels(x0, x1, ya, yb, ztop, h=0.34, w=0.24, step=0.6):
    """처마 아래 까치발 줄"""
    n = max(1, int((yb - ya) / step))
    for i in range(n + 1):
        y = ya + (yb - ya) * i / n
        B("Corbel", x0, x1, y - w / 2, y + w / 2, ztop - h, ztop, soft=0.02)
        B("Corbel", x0 + (x1 - x0) * 0.45, x1, y - w / 2, y + w / 2, ztop - h * 1.7, ztop - h, soft=0.02)

def rib(xf, yc, w, prot, z0, z1):
    B("Rib", xf - prot, xf + 0.05, yc - w / 2, yc + w / 2, z0, z1)

def niche(xf, yc, w, z0, z1, deep=0.28, frame=0.2, pointed_top=False, glyph_z=None):
    """틀이 튀어나와 생기는 오목한 벽감. 안쪽 판은 어두운 석재"""
    B("NichePanel", xf - 0.02, xf + 0.05, yc - w / 2, yc + w / 2, z0, z1, DARK, soft=0)
    for s in (-1, 1):
        B("NicheJamb", xf - deep, xf + 0.05, yc + s * (w / 2), yc + s * (w / 2 + frame), z0, z1 + frame)
    B("NicheSill", xf - deep - 0.08, xf + 0.05, yc - w / 2 - frame - 0.08, yc + w / 2 + frame + 0.08, z0 - 0.22, z0)
    if pointed_top:
        prism_x("NicheHood", [(yc - w / 2 - frame, z1), (yc + w / 2 + frame, z1), (yc, z1 + w * 0.75)], xf - deep, xf + 0.05, STONE, None, soft=SOFT)
        B("NicheLintel", xf - deep, xf + 0.05, yc - w / 2 - frame, yc + w / 2 + frame, z1, z1 + 0.05)
    else:
        B("NicheLintel", xf - deep - 0.06, xf + 0.05, yc - w / 2 - frame - 0.06, yc + w / 2 + frame + 0.06, z1, z1 + 0.3)
    if glyph_z:
        glyph(xf, yc, glyph_z, w * 0.5)

# =========================================================
# 1) 중앙 게이트 타워 + 통로
GT_W, GT_D, GT_H1 = 4.3, 4.5, 7.8
prism_x("GateTower", block_with_gate(GT_W, GT_H1), 0.0, GT_D, STONE, None, soft=SOFT)
REAR_X1, REAR_W, REAR_H = 11.0, 3.0, 5.6
def tunnel_edge(p, q):
    if max(abs(p[0]), abs(q[0])) <= HW + 1e-3 and max(p[1], q[1]) > 0.01:
        return DARK
    return STONE
prism_x("GatePassage", block_with_gate(REAR_W, REAR_H), GT_D, REAR_X1, STONE, tunnel_edge, soft=SOFT)
# 게이트 타워 통로 안쪽면도 어둡게: 얇은 라이닝
prism_x("TunnelLining", u_frame(-0.02, 0.0), 0.0, GT_D, DARK, None, soft=0)
prism_x("GatePlug", opening(), 10.4, REAR_X1 - 0.01, DARK, None, soft=0)
B("GateFloor", -0.8, 10.4, -HW, HW, -0.05, 0.03, DARK, soft=0)
z = ledge(GT_D - 0.1, REAR_X1 + 0.2, -REAR_W - 0.2, REAR_W + 0.2, REAR_H)
for s in (-1, 1):
    y0, y1 = (REAR_W - 0.35, REAR_W + 0.2) if s > 0 else (-REAR_W - 0.2, -REAR_W + 0.35)
    B("PassageParapet", GT_D, REAR_X1 + 0.2, y0, y1, z, z + 0.5)

# 다층 아치 테두리 (바깥일수록 앞으로)
FR = [(0.0, 0.35, -0.25), (0.35, 0.72, -0.5), (0.72, 1.1, -0.78)]
for o_in, o_out, xf in FR:
    prism_x("PortalFrame", u_frame(o_in, o_out), xf, 0.02, STONE, None, soft=SOFT)
# 바깥 테두리 위 첨두 박공 + 꼭대기 블록
ao = apex(1.1)
B("PortalKey", -0.98, 0.02, -0.3, 0.3, ao - 0.35, ao + 0.35)
B("PortalKeyTop", -0.7, 0.02, -0.18, 0.18, ao + 0.35, GT_H1)
for s_ in (-1, 1):
    B("PortalStrip", -0.4, 0.02, s_ * 0.55, s_ * 0.8, ao - 0.2, GT_H1)
# 문짝 (안쪽으로 열림)
for s in (-1, 1):
    B("DoorLeaf", 0.6, 2.0, s * 1.46, s * 1.58, 0.04, 2.72, WOOD, soft=0.02)
    for zz in (0.6, 2.1):
        B("DoorBand", 0.64, 1.96, s * 1.43, s * 1.47, zz, zz + 0.12, DARK, soft=0.01)

# 게이트 타워 정면 기둥
for s in (-1, 1):
    pier(0.0, s * 3.75, 1.0, 0.75, 0.0, 9.0, glyph_z=5.6, band_z=4.0)
    pier(0.0, s * 2.95, 0.55, 0.38, 0.0, 6.6)
    B("Plinth", -1.0, 0.05, s * 2.7, s * 4.6, 0, 0.35)

# 1층 위 처마 + 총안
z1 = ledge(-0.35, GT_D + 0.2, -GT_W - 0.25, GT_W + 0.25, GT_H1)
crenels(-0.35, 0.6, -2.6, 2.6, z1)
corbels(-0.3, 0.02, -2.55, 2.55, GT_H1)
# 2층
T2X, T2W, T2H = 0.9, 3.3, 10.6
B("GateTier2", T2X, GT_D, -T2W, T2W, z1, T2H)
niche(T2X, 0.0, 0.8, z1 + 0.6, z1 + 2.0, pointed_top=True)
for s in (-1, 1):
    niche(T2X, s * 2.0, 0.55, z1 + 0.7, z1 + 1.9)
    pier(T2X, s * 3.05, 0.6, 0.4, z1, T2H + 0.4)
z2 = ledge(T2X - 0.3, GT_D + 0.1, -T2W - 0.2, T2W + 0.2, T2H)
crenels(T2X - 0.3, 0.55, -T2W, T2W, z2, 0.45, 0.7)
corbels(T2X - 0.25, T2X + 0.02, -2.6, 2.6, T2H)
for s in (-1, 1):
    rib(T2X, s * 1.25, 0.22, 0.2, z1, T2H)
# 3층 + 경사 지붕
T3X0, T3X1, T3W, T3H = 1.8, 4.2, 2.2, 12.6
B("GateTier3", T3X0, T3X1, -T3W, T3W, z2, T3H)
glyph(T3X0, 0.0, z2 + 1.0, 0.7)
for s in (-1, 1):
    B("Tier3Rib", T3X0 - 0.3, T3X0 + 0.05, s * (T3W - 0.45), s * (T3W - 0.05), z2, T3H + 0.2)
z3 = ledge(T3X0 - 0.2, T3X1 + 0.2, -T3W - 0.2, T3W + 0.2, T3H, 0.25)
frustum("GateRoof", (T3X0 + T3X1) / 2, 0, z3, z3 + 1.6, (T3X1 - T3X0) / 2 + 0.1, T3W + 0.1, 0.35, 0.9, ROOF)
B("RoofSpire", (T3X0 + T3X1) / 2 - 0.18, (T3X0 + T3X1) / 2 + 0.18, -0.18, 0.18, z3 + 1.5, z3 + 2.3)

# =========================================================
# 2) 성벽 (좌우)
CW_X0, CW_X1, CW_H = 0.8, 3.2, 6.4
for s in (-1, 1):
    B("CurtainWall", CW_X0, CW_X1, s * GT_W, s * 6.3, 0, CW_H)
    niche(CW_X0, s * 5.25, 0.9, 1.1, 4.6, pointed_top=True, glyph_z=None)
    B("Plinth", CW_X0 - 0.3, CW_X0 + 0.05, s * GT_W, s * 6.3, 0, 0.45)
    zc = ledge(CW_X0 - 0.3, CW_X1 + 0.2, s * GT_W, s * 6.25, CW_H)
    ya, yb = sorted((s * (GT_W + 0.2), s * 6.2))
    crenels(CW_X0 - 0.3, 0.55, ya, yb, zc)
    corbels(CW_X0 - 0.25, CW_X0 + 0.02, ya + 0.2, yb - 0.2, CW_H)
    rib(CW_X0, s * 4.55, 0.25, 0.25, 0.45, CW_H)
    rib(CW_X0, s * 6.0, 0.25, 0.25, 0.45, CW_H)

# =========================================================
# 3) 측면 탑 (사각, 계단식)
TX0, TX1 = -0.8, 3.8
for s in (-1, 1):
    yc = s * 8.4
    B("SideTower", TX0, TX1, yc - 2.2, yc + 2.2, 0, 9.0)
    B("Plinth", TX0 - 0.35, TX0 + 0.05, yc - 2.5, yc + 2.5, 0, 0.5)
    B("Plinth2", TX0 - 0.2, TX0 + 0.05, yc - 2.3, yc + 2.3, 0.5, 0.85)
    niche(TX0, yc, 1.2, 1.4, 6.0, pointed_top=True)
    glyph(TX0, yc, 7.5, 0.7)
    pier(TX0, yc - s * 2.0, 0.7, 0.6, 0.0, 9.6, band_z=4.6)
    pier(TX0, yc + s * 2.0, 0.7, 0.6, 0.0, 9.6, band_z=4.6)
    zt = ledge(TX0 - 0.3, TX1 + 0.2, yc - 2.45, yc + 2.45, 9.0)
    crenels(TX0 - 0.3, 0.55, yc - 1.5, yc + 1.5, zt)
    corbels(TX0 - 0.25, TX0 + 0.02, yc - 1.5, yc + 1.5, 9.0)
    for k in (-1, 1):
        rib(TX0, yc + k * 1.2, 0.26, 0.22, 0.85, 8.6)
    B("TowerBand", TX0 - 0.18, TX0 + 0.05, yc - 1.65, yc + 1.65, 6.75, 6.98)
    corbels(0.1 - 0.22, 0.12, yc - 1.3, yc + 1.3, 11.4, h=0.26, w=0.2, step=0.5)
    # 2층
    B("SideTier2", 0.1, 3.4, yc - 1.6, yc + 1.6, zt, 11.4)
    niche(0.1, yc, 0.6, zt + 0.5, zt + 1.6)
    z5 = ledge(-0.15, 3.6, yc - 1.8, yc + 1.8, 11.4, 0.25)
    frustum("SideRoof", 1.75, yc, z5, z5 + 1.3, 1.85, 1.85, 0.3, 0.3, ROOF)
    B("SideSpire", 1.6, 1.9, yc - 0.15, yc + 0.15, z5 + 1.2, z5 + 1.9)
    # 바깥쪽 계단식 버트레스
    B("Buttress", TX0 + 0.4, TX1 - 0.4, yc + s * 2.2, yc + s * 2.9, 0, 4.0)
    frustum("ButtressTop", (TX0 + TX1) / 2, yc + s * 2.55, 4.0, 4.7, (TX1 - TX0) / 2 - 0.4, 0.35, (TX1 - TX0) / 2 - 0.6, 0.12, STONE)

# =========================================================
# 이끼: 처마·바닥 위 평평한 이끼판(레퍼런스의 노란빛 윗면처럼) + 밑동 덤불 + 짧은 덩굴
def moss_plate(x0, x1, y0, y1, z, n):
    for _ in range(n):
        s = random.uniform(0.25, 0.5)
        blob((random.uniform(x0, x1), random.uniform(y0, y1), z + 0.02), (s, s * random.uniform(0.6, 1.0), 0.06), random.uniform(0, 3), jitter=0.2)

moss_plate(-0.3, 0.4, -3.8, 3.8, GT_H1 + 0.32, 7)
moss_plate(T2X - 0.25, T2X + 0.3, -3.0, 3.0, T2H + 0.32, 4)
for s in (-1, 1):
    moss_plate(CW_X0 - 0.25, CW_X0 + 0.3, s * 4.6, s * 6.0, CW_H + 0.32, 3)
    moss_plate(TX0 - 0.3, TX0 + 0.3, s * 6.6, s * 10.2, 9.32, 4)
    moss_plate(TX0 - 0.3, TX0 - 0.05, s * 6.4, s * 10.4, 0.85, 4)
    moss_plate(-0.95, -0.2, s * 2.8, s * 4.4, 0.35, 3)
for y0, x0 in ((-8.4 + 1.0, TX0 - 0.15), (8.4 - 0.6, TX0 - 0.15), (-5.25 + 0.4, CW_X0 - 0.3)):
    for k in range(3):
        ivy_drip(flat_wall_pos(x0, y0 + k * 0.28), 8.9 if abs(y0) > 7 else 6.3, random.uniform(1.0, 2.4), random.uniform(0, 6), 0.3, 0.14)
def ground_clump(x, y, big=0.5):
    for _ in range(3):
        blob((x + random.uniform(-0.3, 0.3), y + random.uniform(-0.3, 0.3), 0.06),
             (big * random.uniform(0.6, 1.0), big * random.uniform(0.5, 0.9), big * random.uniform(0.25, 0.4)), random.uniform(0, 3))
for s in (-1, 1):
    ground_clump(TX0 - 0.9, s * 7.0)
    ground_clump(TX0 - 0.8, s * 10.0, 0.45)
    ground_clump(-1.3, s * 3.4, 0.4)

result = {"objects": len(get_col().objects), "portal_apex": round(apex(0), 2)}
