# 너구리 웨이트 계산. PART_ 버텍스 그룹으로 파츠를 구분하고, 위치에 따라 뼈 웨이트를 매긴다.
# 좌표는 raccoon_build.py와 같은 px 단위 (발바닥 z=0, 왼쪽 +x, 정면 -y).
import bpy
from mathutils import Vector

F = 0.5633582797931878            # 기존 캐릭터와 키를 맞추는 배율
OFFSET = Vector((0.005, 0.045, -0.03106))   # 기존 캐릭터의 몸 중심·발바닥 위치 (m)
PX = 0.002 * F

TAIL = [(-20, 78, 302), (-90, 148, 280), (-170, 222, 266), (-236, 279, 296), (-290, 328, 337)]
TAIL_BONES = ["Tail", "Tail1", "Tail2", "Tail3"]

# 망토 자락 뼈 (부모 Spine2): 이름 → (시작, 끝). 언리얼에서 AnimDynamics로 흔든다
CAPE = {
    "CapeBack": ((0, 76, 508), (0, 98, 446)),
    "LeftCapeBack": ((98, 70, 500), (124, 96, 404)),
    "RightCapeBack": ((-98, 70, 500), (-124, 96, 404)),
    "LeftCapeFront": ((78, -62, 494), (104, -92, 406)),
    "RightCapeFront": ((-78, -62, 494), (-104, -92, 406)),
}


def px_to_world(p):
    return Vector(p) * PX + OFFSET


def ss(a, b, v):
    """a에서 0, b에서 1인 부드러운 계단. a > b 도 된다."""
    t = max(0.0, min(1.0, (v - a) / (b - a)))
    return t * t * (3 - 2 * t)


def chain(v, names, spans):
    """v가 spans를 지날 때마다 다음 뼈로 넘어간다."""
    w = {names[0]: 1.0}
    for n, (a, b) in zip(names[1:], spans):
        t = ss(a, b, v)
        w = {k: x * (1 - t) for k, x in w.items()}
        w[n] = w.get(n, 0) + t
    return w


def mix(a, b, t):
    out = {k: v * (1 - t) for k, v in a.items()}
    for k, v in b.items():
        out[k] = out.get(k, 0) + v * t
    return out


def spine(z):
    return chain(z, ["Hips", "Spine", "Spine1", "Spine2"], [(338, 362), (362, 405), (405, 455)])


def arm(x):
    s = "Left" if x >= 0 else "Right"
    return chain(abs(x), ["Spine2", s + "Shoulder", s + "Arm", s + "ForeArm", s + "Hand"],
                 [(55, 88), (88, 132), (172, 212), (297, 318)])


def legs(x, width=22):
    t = ss(-width, width, x)
    return {"LeftUpLeg": t, "RightUpLeg": 1 - t}


def flutter(w, x, y, z):
    """몸통(Spine2)을 따르던 몫만 망토 뼈로 넘긴다. 망토 뼈가 움직이지 않으면 결과는 그대로다."""
    share = w.pop("Spine2", 0.0)
    t = ss(512, 440, z) * ss(6, 40, abs(y - 8))      # 팔 바로 위는 소매와 함께 움직여야 하므로 제외
    s = "Left" if x >= 0 else "Right"
    if y > 8:
        side = ss(25, 85, abs(x))
        flap = {"CapeBack": 1 - side, s + "CapeBack": side}
    else:
        flap = {s + "CapeFront": 1.0}
    w["Spine2"] = share * (1 - t)
    for k, v in flap.items():
        w[k] = w.get(k, 0) + share * t * v
    return w


RIGID = {
    "Head": "Head", "Ears": "Head", "Eyes": "Head", "Nose": "Head", "Mouth": "Head",
    "Undershirt": "Spine2", "Clasp": "Spine2", "Belt": "Hips", "BeltBuckle": "Hips",
}


def weights(part, x, y, z):
    s = "Left" if x >= 0 else "Right"
    if part in RIGID:
        return {RIGID[part]: 1.0}
    if part == "Neck":
        return chain(z, ["Spine2", "Neck", "Head"], [(490, 510), (525, 545)])
    if part == "Torso":
        # 치맛자락은 반바지와 비슷하게 허벅지를 따라가야 뚫리지 않는다
        return mix(spine(z), legs(x, 45), 0.82 * ss(252, 212, z))
    if part == "Strap":
        return spine(z)
    if part == "StrapBuckle":
        return spine(410)
    if part.startswith("Pouch"):
        return {"Hips": 0.75, "LeftUpLeg": 0.25}
    if part == "Collar":
        return flutter(mix({"Spine2": 1.0}, arm(x), 0.35 * ss(80, 125, abs(x))), x, y, z)
    if part == "Cape":
        # 어깨 위쪽은 소매를 그대로 따라가고, 아래로 늘어진 자락은 몸통에 남는다
        return flutter(mix({"Spine2": 1.0}, arm(x), 0.45 + 0.55 * ss(405, 475, z)), x, y, z)
    if part in ("Sleeves", "Arms", "Cuffs", "Hands"):
        if part == "Sleeves":
            x = max(-165, min(165, x))
        if part == "Cuffs":
            x = max(-290, min(290, x))
        if part == "Hands":
            # 벙어리장갑 끝은 가운뎃손가락을 따라 구부러져 칼자루를 감싼다
            return mix(arm(x), {s + "HandMiddle1": 1.0}, 0.85 * ss(345, 378, abs(x)))
        return arm(x)
    if part == "Shorts":
        w = mix({"Hips": 1.0}, legs(x, 10), ss(252, 205, z))
        return mix(w, {s + "Leg": 1.0}, 0.35 * ss(172, 150, z))
    if part == "BootCuffs":
        return chain(z, [s + "UpLeg", s + "Leg"], [(172, 135)])
    if part == "Boots":
        w = chain(z, [s + "UpLeg", s + "Leg", s + "Foot"], [(172, 135), (66, 34)])
        return mix(w, {s + "ToeBase": 1.0}, ss(-18, -42, y) * ss(40, 25, z))
    if part == "Tail":
        # 꼬리 중심선을 따라간 거리로 나눈다
        p, best, run = Vector((x, y, z)), (1e9, 0.0), 0.0
        marks = [0.0]
        for a, b in zip(TAIL, TAIL[1:]):
            a, b = Vector(a), Vector(b)
            L = (b - a).length
            t = max(0.0, min(1.0, (p - a).dot(b - a) / (L * L)))
            d = (a + (b - a) * t - p).length
            if d < best[0]:
                best = (d, run + t * L)
            run += L
            marks.append(run)
        return chain(best[1], TAIL_BONES, [(m - 28, m + 28) for m in marks[1:4]])
    raise KeyError(part)


def assign(o):
    """o: 아마추어 공간에 놓인 메시. 원래 px 좌표는 'px' 속성에서 읽는다."""
    px = o.data.attributes["px"].data
    parts = {g.index: g.name[5:] for g in o.vertex_groups if g.name.startswith("PART_")}
    part_of = [next(parts[g.group] for g in v.groups if g.group in parts) for v in o.data.vertices]
    for g in [g for g in o.vertex_groups if not g.name.startswith("PART_")]:
        o.vertex_groups.remove(g)
    groups = {}
    for v, part in zip(o.data.vertices, part_of):
        w = {k: x for k, x in weights(part, *px[v.index].vector).items() if x > 0.01}
        w = dict(sorted(w.items(), key=lambda i: -i[1])[:4])      # 버텍스당 최대 4개 뼈
        tot = sum(w.values())
        for k, x in w.items():
            if k not in groups:
                groups[k] = o.vertex_groups.new(name=k)
            groups[k].add([v.index], x / tot, 'REPLACE')
    return sorted(groups)
