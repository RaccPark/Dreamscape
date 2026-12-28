# ABP_Raccoon_PostProcess의 물리 노드를 만드는 DSL 생성기 (언리얼 에디터 MCP의 AnimBlueprintDslToolset 용)
# 뼈 축: 뼈 길이 = -Y, 바깥쪽 = +Z, 자락이 들썩이는 회전축 = X (음수가 바깥쪽)
# 뼈마다 단일 바디 AnimDynamics를 하나씩 잇는다. 체인 방식은 자식 바디의 기준이 부모 방향이라 휜 꼬리가 펴진다.

# 흔들림 세기는 ABP 변수 CapeSway / TailSway로 조절한다 (Class Defaults, 기본 1)
#   0~1: 물리를 섞는 비율(Alpha), 1 초과: 속도 저항·가속 반응의 배수
#   스프링은 변수에 묶지 않는다. 낮추면 달리기 동작과 공진한다
SWAY = {"Cape": "CapeSway", "Tail": "TailSway"}

# 이름: (무게중심 거리 cm, 스프링, 속도 저항, 가속 반응, 최소 각, 최대 각)
# 감쇠는 1초 뒤에 사라지는 운동량의 비율. 기본값 0.7이면 이어진 뼈끼리 공진해 가만히 있어도 떤다
# 스프링: 고유 진동수가 달리기 동작(약 1.4Hz)과 겹치면 공진하므로 3~4Hz가 되게 단단히 잡는다
#   각도(rad) ≈ 속도 275 × vel × 거리 ÷ spring
CAPE = dict(spring=14000, vel=3.0, acc=0.25, damp=0.99998, turn=0.2, box=6)
# 꼬리는 박스(관성)를 키우고 무게중심을 관절 가까이 두어, 앞 뼈가 흔들 때 끝이 채찍처럼 튀지 않게 한다
TAIL = dict(spring=30000, vel=3.8, acc=0.30, damp=0.999999, turn=0.15, box=20)


def tail(spring):
    """끝으로 갈수록 단단하게 해서 앞 뼈의 흔들림이 증폭되지 않게 한다."""
    return dict(TAIL, spring=spring)



NODES = [
    ("CapeBack", 5.0, CAPE, (-35, 0, -10), (8, 0, 10)),
    ("LeftCapeBack", 6.0, CAPE, (-35, 0, -10), (8, 0, 10)),
    ("RightCapeBack", 6.0, CAPE, (-35, 0, -10), (8, 0, 10)),
    ("LeftCapeFront", 6.0, CAPE, (-25, 0, -8), (5, 0, 8)),
    ("RightCapeFront", 6.0, CAPE, (-25, 0, -8), (5, 0, 8)),
    ("Tail", 3.0, TAIL, (-14, 0, -16), (14, 0, 16)),
    ("Tail1", 3.0, tail(44000), (-16, 0, -20), (16, 0, 20)),
    ("Tail2", 3.0, tail(60000), (-12, 0, -14), (12, 0, 14)),
    ("Tail3", 3.0, tail(68000), (-9, 0, -11), (9, 0, 11)),
]


def vec(v):
    return "(struct :`X` %s :`Y` %s :`Z` %s)" % tuple(float(x) for x in v)


def build():
    out = ["(animgraph `AnimGraph`",
           "  (bind InPose (`LinkedInputPose`))",
           "  (bind ToComponent (`LocalToComponentSpace` :`LocalPose` InPose))"]
    for k, var in SWAY.items():
        p = CAPE if k == "Cape" else TAIL
        out += ["  (bind %sAlpha (`KismetMathLibrary.FClamp` (`self.%s`) 0.0 1.0))" % (k, var),
                "  (bind %sBoost (`KismetMathLibrary.FMax` (`self.%s`) 1.0))" % (k, var),
                "  (bind %sVel (`KismetMathLibrary.Conv_DoubleToVector` (* %sBoost %s)))" % (k, k, float(p["vel"])),
                "  (bind %sAcc (`KismetMathLibrary.Conv_DoubleToVector` (* %sBoost %s)))" % (k, k, float(p["acc"]))]
    prev = "ToComponent"
    for bone, d, p, lo, hi in NODES:
        setup = ("(struct :`AngularConstraintType` Angular :`TwistAxis` AxisY :`AngularTargetAxis` AxisY"
                 " :`AngularLimitsMin` %s :`AngularLimitsMax` %s :`AngularTarget` %s)"
                 % (vec(lo), vec(hi), vec((0, 1, 0))))
        body = ("(struct :`BoundBone` (struct :`BoneName` \"%s\") :`BoxExtents` %s :`LocalJointOffset` %s"
                " :`ConstraintSetup` %s)" % (bone, vec([p["box"]] * 3), vec((0, -d, 0)), setup))
        name = "Dyn_" + bone
        k = "Cape" if "Cape" in bone else "Tail"
        out.append(
            "  (bind %s (`AnimDynamics` :`ComponentPose` %s :`SimulationSpace` Component"
            " :`BoundBone` (struct :`BoneName` \"%s\") :`ChainEnd` (struct :`BoneName` \"%s\") :`bChain` false"
            " :`PhysicsBodyDefinitions` [%s] :`GravityScale` 0.0"
            " :`bOverrideLinearDamping` true :`LinearDampingOverride` %s"
            " :`bOverrideAngularDamping` true :`AngularDampingOverride` %s"
            " :`bAngularSpring` true :`AngularSpringConstant` %s"
            " :`ComponentLinearVelScale` %s :`ComponentLinearAccScale` %s :`ComponentAppliedLinearAccClamp` %s"
            " :`SimSpaceSettings` (struct :`SimSpaceAngularAlpha` %s :`MaxAngularVelocity` 8.0"
            " :`MaxAngularAcceleration` 100.0) :`Alpha` %sAlpha))"
            % (name, prev, bone, bone, body, p["damp"], p["damp"], float(p["spring"]), k + "Vel", k + "Acc",
               vec([2000] * 3), p["turn"], k))
        prev = name
    out += ["  (bind ToLocal (`ComponentToLocalSpace` :`ComponentPose` %s))" % prev,
            "  (bind Root_0 (`Root` :`Result` ToLocal)))"]
    return "\n".join(out)
