import bpy, bmesh, math, os
from mathutils import Vector

NAME = "SM_CastleFacade"
src = bpy.data.collections["CastleFacade"]
sc = bpy.context.scene

def ensure_col(name):
    c = bpy.data.collections.get(name)
    if not c:
        c = bpy.data.collections.new(name)
        sc.collection.children.link(c)
    for o in list(c.objects):
        me = o.data
        bpy.data.objects.remove(o, do_unlink=True)
        if me and me.users == 0:
            bpy.data.meshes.remove(me)
    return c

exp = ensure_col("CastleFacade_Export")
colc = ensure_col("CastleFacade_Collision")

# ---- 모디파이어 적용 사본을 만들어 하나로 합친다 (원본 파츠는 남겨 둠) ----
dg = bpy.context.evaluated_depsgraph_get()
copies = []
for o in src.objects:
    if o.type != 'MESH':
        continue
    me = bpy.data.meshes.new_from_object(o.evaluated_get(dg), preserve_all_data_layers=True, depsgraph=dg)
    me.transform(o.matrix_world)
    c = bpy.data.objects.new(o.name + "_x", me)
    exp.objects.link(c)
    copies.append(c)

for o in bpy.context.view_layer.objects:
    o.select_set(False)
for c in copies:
    c.select_set(True)
bpy.context.view_layer.objects.active = copies[0]
bpy.ops.object.join()
main = bpy.context.view_layer.objects.active
main.name = NAME
main.data.name = NAME
# 혹시 빈 슬롯/중복 정리
bpy.ops.object.material_slot_remove_unused()

# UV (UE 라이트맵 생성용 UV0)
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=math.radians(66), island_margin=0.01)
bpy.ops.object.mode_set(mode='OBJECT')

# UCX 충돌은 UE 임포트(MCP)가 인식하지 않아 UE에서 단순 충돌을 직접 설정한다

# ---- 저장 & 내보내기 ----
OUT = r"C:\Users\User\Documents\Unreal Projects\Dreamscape\Dreamscape\SourceArt\Castle"
os.makedirs(OUT, exist_ok=True)
for o in bpy.context.view_layer.objects:
    o.select_set(False)
main.select_set(True)
bpy.context.view_layer.objects.active = main
fbx = os.path.join(OUT, NAME + ".fbx")
bpy.ops.export_scene.fbx(filepath=fbx, use_selection=True, object_types={'MESH'},
                         apply_unit_scale=True, apply_scale_options='FBX_SCALE_NONE',
                         use_mesh_modifiers=True, mesh_smooth_type='FACE',
                         add_leaf_bones=False, bake_anim=False, axis_forward='-Z', axis_up='Y')

# 편집용 원본 파츠는 숨겨 둔다
bpy.context.view_layer.layer_collection.children["CastleFacade"].hide_viewport = True
bpy.context.view_layer.layer_collection.children["CastleFacade_Collision"].hide_viewport = True
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, "Castle.blend"))

me = main.data
me.calc_loop_triangles()
bb = [main.matrix_world @ Vector(c) for c in main.bound_box]
result = {
    "fbx": fbx, "tris": len(me.loop_triangles), "materials": [m.name for m in me.materials],
    "ucx": len(colc.objects),
    "bbox_min": [round(min(v[i] for v in bb), 2) for i in range(3)],
    "bbox_max": [round(max(v[i] for v in bb), 2) for i in range(3)],
}
