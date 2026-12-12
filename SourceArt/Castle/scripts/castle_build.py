import math, random
exec(open(LIB, encoding='utf-8').read(), globals())

random.seed(7)
clear_col()
MATS = materials()

GW = 1.6      # 성문 통로 반폭
SPRING = 2.8  # 아치 시작 높이 (아치 꼭대기 = 4.4)
GH_W = 3.6    # 게이트하우스 반폭
GH_D = 4.0    # 게이트하우스 깊이
GH_H = 6.8
REAR_X1 = 11.0
REAR_W = 3.0
REAR_H = 4.8
PLUG_X = 10.4

def opening(r=GW, steps=12):
    return [(-r, 0), (r, 0)] + arc(r, SPRING, 0, 180, steps)

def block_with_gate(half_w, h):
    return [(-half_w, 0), (-GW, 0)] + arc(GW, SPRING, 180, 0, 12) + [(GW, 0), (half_w, 0), (half_w, h), (-half_w, h)]

def tunnel_edge(p, q):
    if max(abs(p[0]), abs(q[0])) <= GW + 1e-3 and max(p[1], q[1]) > 0.01:
        return DARK
    return STONE

# ---- 게이트하우스 (앞 블록 + 뒤 통로 블록) ----
prism_x("GateHouse", block_with_gate(GH_W, GH_H), 0.0, GH_D, DARK, None, soft=0.08)
prism_x("GatePassage", block_with_gate(REAR_W, REAR_H), GH_D, REAR_X1, STONE, tunnel_edge, soft=0.06)
prism_x("GatePlug", opening(), PLUG_X, REAR_X1 - 0.01, DARK, None, soft=0)
box("GateFloor", -0.3, PLUG_X, -GW, GW, -0.05, 0.04, DARK, soft=0)

# 뒤 통로 지붕 (박공)
prism_x("PassageRoof", [(-REAR_W - 0.4, 4.6), (REAR_W + 0.4, 4.6), (REAR_W + 0.4, 4.85), (0, 7.0), (-REAR_W - 0.4, 4.85)],
        GH_D - 0.05, REAR_X1 + 0.35, ROOF, None, soft=0.05)

# 처마돌·흉벽·총안 (게이트하우스)
box("GH_Cornice", -0.22, GH_D + 0.22, -GH_W - 0.22, GH_W + 0.22, GH_H, GH_H + 0.32, STONE, soft=0.08)
PZ0, PZ1 = GH_H + 0.32, GH_H + 0.72
box("GH_ParapetF", -0.22, 0.38, -GH_W - 0.22, GH_W + 0.22, PZ0, PZ1, STONE, soft=0.08)
box("GH_ParapetB", GH_D - 0.38, GH_D + 0.22, -GH_W - 0.22, GH_W + 0.22, PZ0, PZ1, STONE, soft=0.08)
for s in (-1, 1):
    y0, y1 = sorted((s * (GH_W + 0.22), s * (GH_W - 0.38)))
    box("GH_ParapetS", 0.38, GH_D - 0.38, y0, y1, PZ0, PZ1, STONE, soft=0.08)

def merlon_row(axis, a0, a1, fixed0, fixed1, z0, w=0.72, gap=0.46, h=0.62, name="Merlon"):
    L = a1 - a0
    n = max(1, int((L + gap) / (w + gap)))
    total = n * w + (n - 1) * gap
    st = a0 + (L - total) / 2
    for i in range(n):
        c0 = st + i * (w + gap)
        if axis == 'y':
            box(name, fixed0, fixed1, c0, c0 + w, z0, z0 + h, STONE, soft=0.12, seg=3)
        else:
            box(name, c0, c0 + w, fixed0, fixed1, z0, z0 + h, STONE, soft=0.12, seg=3)

merlon_row('y', -GH_W - 0.22, GH_W + 0.22, -0.22, 0.38, PZ1)
merlon_row('y', -GH_W - 0.22, GH_W + 0.22, GH_D - 0.38, GH_D + 0.22, PZ1)
for s in (-1, 1):
    y0, y1 = sorted((s * (GH_W + 0.22), s * (GH_W - 0.38)))
    merlon_row('x', 0.6, GH_D - 0.6, y0, y1, PZ1)

# 성문 아치 테두리 (쐐기돌 7개, 가운데 = 키스톤)
N = 7
for i in range(N):
    t0 = 180.0 * i / N + 0.8
    t1 = 180.0 * (i + 1) / N - 0.8
    key = (i == N // 2)
    ro = 2.45 if key else 2.15
    pts = arc(GW + 0.01, SPRING, t1, t0, 3) + arc(ro, SPRING, t0, t1, 3)
    prism_x("ArchStone", pts, -0.42 if key else -0.3, 0.05, STONE, None, soft=0.07, seg=2, angle=30)
# 기둥돌 (좌우 3단, 폭 교차)
for s in (-1, 1):
    zs = [(0.0, 0.92), (0.96, 1.86), (1.90, SPRING - 0.03)]
    for k, (z0, z1) in enumerate(zs):
        outer = 2.3 if k % 2 == 0 else 2.12
        y0, y1 = sorted((s * (GW + 0.01), s * outer))
        box("JambStone", -0.3, 0.05, y0, y1, z0, z1, STONE, soft=0.07)

# 나무 문틀 + 안쪽으로 열린 문짝
WI = 1.42
frame = [(-GW, 0), (-WI, 0)] + arc(WI, SPRING, 180, 0, 12) + [(WI, 0), (GW, 0)] + arc(GW, SPRING, 0, 180, 12)
prism_x("WoodFrame", frame, 0.32, 0.6, WOOD, None, soft=0.04, seg=2, angle=30)
for s in (-1, 1):
    y0, y1 = sorted((s * 1.46, s * 1.58))
    box("DoorLeaf", 0.66, 2.06, y0, y1, 0.04, 2.72, WOOD, soft=0.03)
    for z in (0.6, 2.1):  # 쇠띠
        y0b, y1b = sorted((s * 1.43, s * 1.47))
        box("DoorBand", 0.7, 2.0, y0b, y1b, z, z + 0.12, DARK, soft=0.015)

# 성문 위 창
win = [(-0.32, 0), (0.32, 0)] + arc(0.32, 0.8, 0, 180, 6)
prism_x("GateWindow", [(y, z + 4.95) for y, z in win], -0.04, 0.2, DARK, None, soft=0.02)
for y, z in ((-0.5, 4.85), (0.5, 4.85)):
    pass

# 기단 (게이트하우스)
for s in (-1, 1):
    y0, y1 = sorted((s * 2.3, s * (GH_W + 0.15)))
    box("Plinth", -0.15, 0.1, y0, y1, 0, 0.6, DARK, soft=0.06)
    y0, y1 = sorted((s * (GH_W - 0.1), s * (GH_W + 0.15)))
    box("Plinth", -0.15, GH_D, y0, y1, 0, 0.6, DARK, soft=0.06)

# ---- 성벽 (좌우) ----
CW_X0, CW_X1, CW_H = 0.6, 3.0, 5.6
TX, TY, TR = 1.2, 8.0, 2.4
for s in (-1, 1):
    y0, y1 = sorted((s * GH_W, s * 6.3))
    box("CurtainWall", CW_X0, CW_X1, y0, y1, 0, CW_H, DARK, soft=0.08)
    y0, y1 = sorted((s * GH_W, s * 6.1))
    box("CW_Cornice", CW_X0 - 0.2, CW_X1 + 0.2, y0, y1, CW_H, CW_H + 0.28, STONE, soft=0.07)
    box("CW_Parapet", CW_X0 - 0.2, CW_X0 + 0.35, y0, y1, CW_H + 0.28, CW_H + 0.6, STONE, soft=0.07)
    box("CW_ParapetB", CW_X1 - 0.35, CW_X1 + 0.2, y0, y1, CW_H + 0.28, CW_H + 0.5, STONE, soft=0.07)
    merlon_row('y', min(s * (GH_W + 0.3), s * 5.9), max(s * (GH_W + 0.3), s * 5.9), CW_X0 - 0.2, CW_X0 + 0.35, CW_H + 0.6)
    y0, y1 = sorted((s * (GH_W + 0.15), s * 6.0))
    box("Plinth", CW_X0 - 0.15, CW_X0 + 0.1, y0, y1, 0, 0.5, DARK, soft=0.06)
    # 성벽 창(좁은 슬릿)
    box("WallSlit", CW_X0 - 0.04, CW_X0 + 0.12, s * 4.9 - 0.13, s * 4.9 + 0.13, 2.6, 3.5, DARK, soft=0.03)

# ---- 원형 탑 (좌우) ----
for s in (-1, 1):
    cy = s * TY
    lathe("TowerPlinth", [(2.78, 0.0), (2.78, 0.75), (2.42, 1.0)], TX, cy, 16, DARK, cap_top=True, soft=0.05)
    tb = lathe("TowerBody", [(TR, 0.9), (TR, 7.5)], TX, cy, 16, DARK, cap_top=False, soft=0)
    for p in tb.data.polygons: p.use_smooth = True
    lathe("TowerCorbel", [(TR - 0.02, 7.3), (2.82, 7.8), (2.82, 8.4)], TX, cy, 16, STONE, cap_top=True, soft=0.06)
    lathe("TowerRoof", [(2.7, 8.32), (3.2, 8.32), (3.2, 8.52), (2.35, 9.7), (1.4, 11.1), (0.55, 12.4), (0.0, 13.0)],
          TX, cy, 16, ROOF, cap_top=False, soft=0.04, angle=40)
    lathe("Finial", [(0.0, 12.85), (0.16, 13.0), (0.2, 13.2), (0.0, 13.55)], TX, cy, 8, ROOF, cap_top=False, soft=0)
    # 화살 구멍: 정면(180°) 2개, 바깥쪽 1개
    rf = TR * math.cos(math.radians(11.25))
    for z in (3.2, 5.7):
        box_rot("TowerSlit", (TX - rf, cy, z), (0.16, 0.26, 0.95), 0.0, (TX, cy), DARK, soft=0.03)
    out_ang = math.radians(135 if s > 0 else 225)
    box_rot("TowerSlit", (TX - rf, cy, 4.4), (0.16, 0.26, 0.95), out_ang - math.pi, (TX, cy), DARK, soft=0.03)

# ---- 벽돌 줄눈 (벽 몸체 = 어두운 줄눈, 벽돌 = 석재 + 버텍스 컬러 밝기 차이) ----
BH, BG = 0.34, 0.05   # 벽돌 높이, 줄눈 폭

def cut(a0, a1, blocked, minlen):
    """[a0,a1]에서 막힌 구간을 빼고 남은 조각들"""
    pieces = [(a0, a1)]
    for b0, b1 in blocked:
        nxt = []
        for p0, p1 in pieces:
            if b1 <= p0 or b0 >= p1:
                nxt.append((p0, p1))
                continue
            if b0 - p0 > 0: nxt.append((p0, b0 - BG))
            if p1 - b1 > 0: nxt.append((b1 + BG, p1))
        pieces = nxt
    return [(p0, p1) for p0, p1 in pieces if p1 - p0 >= minlen]

def brick_flat(xf, ya, yb, za, zb, blocked_fn):
    z, row = za + BG, 0
    while z + BH <= zb - 0.01:
        bl = blocked_fn(z, z + BH)
        y = ya + (random.uniform(0.15, 0.45) if row % 2 else 0.02)
        while y < yb - 0.2:
            ye = min(y + random.uniform(0.5, 0.95), yb - 0.02)
            for p0, p1 in cut(y, ye, bl, 0.18):
                if random.random() > 0.015:
                    d = random.uniform(0.04, 0.08)
                    box("Brick", xf - d, xf + 0.05, p0, p1, z, z + BH, STONE, soft=0.035, seg=1)
            y = ye + BG
        z += BH + BG
        row += 1

def brick_tower(cx, cy, r, za, zb, a0, a1, blocked_fn):
    z, row = za + BG, 0
    gap = math.degrees(BG / r)
    while z + BH <= zb:
        bl = blocked_fn(z, z + BH)
        a = a0 + (random.uniform(4, 9) if row % 2 else 0)
        while a < a1 - 3:
            ae = min(a + math.degrees(random.uniform(0.5, 0.9) / r), a1)
            for p0, p1 in cut(a, ae, [(c0, c1) for c0, c1 in bl], 4.0):
                if random.random() > 0.015:
                    mid = math.radians((p0 + p1) / 2)
                    d = random.uniform(0.12, 0.17)
                    chord = 2 * r * math.sin(math.radians(p1 - p0) / 2)
                    box_rot("Brick", (cx + r - 0.07 + d / 2, cy, z + BH / 2), (d, chord, BH), mid, (cx, cy), STONE, soft=0.035, seg=1)
            a = ae + gap
        z += BH + BG
        row += 1

def ov(a0, a1, b0, b1):
    return a0 < b1 and b0 < a1

def gh_blocked(z0, z1):
    def archw(z):
        if z < SPRING:
            return 2.32
        w = math.sqrt(max(0.0, 2.2 ** 2 - (z - SPRING) ** 2))
        if z < SPRING + 2.5:
            w = max(w, 0.62)   # 키스톤
        return w
    w = max(archw(z0), archw(z1), archw((z0 + z1) / 2))
    bl = [(-w, w)] if w > 0.01 else []
    if ov(z0, z1, 4.85, 6.2):
        bl.append((-0.42, 0.42))   # 성문 위 창
    return bl

def cw_blocked(s):
    def f(z0, z1):
        if ov(z0, z1, 2.55, 3.55):
            return [(4.74, 5.06)] if s > 0 else [(-5.06, -4.74)]
        return []
    return f

def tw_blocked(s):
    outer = 135 if s > 0 else 225
    def f(z0, z1):
        bl = []
        if ov(z0, z1, 2.68, 3.72) or ov(z0, z1, 5.18, 6.22):
            bl.append((176.0, 184.0))
        if ov(z0, z1, 3.88, 4.92):
            bl.append((outer - 4.0, outer + 4.0))
        return bl
    return f

TINT = (0.6, 1.0)
brick_flat(0.0, -GH_W, GH_W, 0.6, GH_H, gh_blocked)
for s in (-1, 1):
    ya, yb = (GH_W + 0.02, 5.72) if s > 0 else (-5.72, -GH_W - 0.02)
    brick_flat(CW_X0, ya, yb, 0.5, CW_H, cw_blocked(s))
    brick_tower(TX, s * TY, TR, 1.0, 7.3, 95, 265, tw_blocked(s))
TINT = (0.72, 0.9)

# ================= 덩굴·이끼 =================
# 게이트하우스 왼쪽 모서리 담쟁이
for k in range(6):
    y0 = -GH_W + 0.25 + k * 0.22 + random.uniform(-0.05, 0.05)
    ivy_drip(flat_wall_pos(-0.0, y0), GH_H - 0.05, random.uniform(1.6, 3.6), random.uniform(0, 6))
for k in range(7):
    blob((-0.08, -GH_W + 0.2 + k * 0.2, GH_H + 0.05), (0.14, 0.26, 0.2), 0.0)
# 오른쪽 성벽 담쟁이
for k in range(5):
    y0 = 4.0 + k * 0.32 + random.uniform(-0.06, 0.06)
    ivy_drip(flat_wall_pos(CW_X0, y0), CW_H - 0.05, random.uniform(1.2, 3.0), random.uniform(0, 6))
for k in range(7):
    blob((CW_X0 - 0.25, 3.9 + k * 0.28, CW_H + 0.1), (0.16, 0.26, 0.2), 0.0)
# 아치 위 키스톤 오른쪽 작은 덩굴
for k in range(3):
    ivy_drip(flat_wall_pos(-0.3, 1.0 + k * 0.25), 4.55 - k * 0.15, random.uniform(0.6, 1.1), random.uniform(0, 6), 0.2, 0.1)
# 왼쪽 탑 담쟁이 (정면-바깥 사이)
for k in range(6):
    ang = 205 + k * 6
    ivy_drip(tower_pos(TX, -TY, TR, ang), 7.3, random.uniform(2.0, 4.6), random.uniform(0, 6))
# 오른쪽 탑 아래쪽 이끼 덩굴(짧게)
for k in range(4):
    ivy_drip(tower_pos(TX, TY, TR, 168 + k * 7), 2.6, random.uniform(0.8, 1.5), random.uniform(0, 6), 0.26, 0.14)

# 처마·흉벽 위 이끼
for _ in range(10):
    moss_top(random.uniform(-0.1, 0.25), random.uniform(-GH_W, GH_W), PZ1, random.uniform(0.18, 0.32), 0.08)
for s in (-1, 1):
    for _ in range(5):
        moss_top(random.uniform(CW_X0 - 0.1, CW_X0 + 0.25), s * random.uniform(GH_W + 0.4, 5.8), CW_H + 0.6, random.uniform(0.15, 0.28), 0.07)
    for _ in range(6):  # 탑 처마 위
        a = math.radians(random.uniform(120, 240))
        moss_top(TX + 2.7 * math.cos(a), s * TY + 2.7 * math.sin(a), 8.3, 0.22, 0.06)
# 기단 위 이끼
for s in (-1, 1):
    for _ in range(5):
        moss_top(random.uniform(-0.12, 0.05), s * random.uniform(2.4, GH_W), 0.6, random.uniform(0.15, 0.25), 0.06)
    for _ in range(5):
        moss_top(CW_X0 - 0.05, s * random.uniform(GH_W + 0.3, 5.8), 0.5, random.uniform(0.15, 0.25), 0.06)
# 바닥 이끼 덤불 (벽 밑동)
def ground_clump(x, y, big=0.55):
    for _ in range(3):
        blob((x + random.uniform(-0.3, 0.3), y + random.uniform(-0.3, 0.3), 0.08),
             (big * random.uniform(0.6, 1.0), big * random.uniform(0.5, 0.9), big * random.uniform(0.3, 0.5)), random.uniform(0, 3))
for s in (-1, 1):
    for a in (150, 175, 200, 225 if s < 0 else 135):
        r = math.radians(a)
        ground_clump(TX + 2.95 * math.cos(r), s * TY + 2.95 * math.sin(r), 0.5)
    ground_clump(-0.35, s * 3.1, 0.45)
    ground_clump(CW_X0 - 0.3, s * 4.6, 0.4)
# 통로 입구 바닥 이끼 약간
for y in (-1.25, 1.3):
    blob((0.2, y, 0.05), (0.35, 0.22, 0.07), random.uniform(0, 3))

result = {"objects": len(get_col().objects)}
