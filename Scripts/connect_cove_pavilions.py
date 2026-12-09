"""Join Scenic Cove's two northern promenade bays into one continuous walkway.

Bay 05 used to sit deeper, higher and larger than bay 04. It now copies bay 04's size, height and heading and
butts against its northern edge, the same way bays 01-03 join in the middle of the promenade.
Moving actors from Python does not dirty the navmesh; run rebuild_cove_navigation.py --async-task afterwards.
"""
import math
import unreal

levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
assert levels.load_level('/Game/HumanFishing/Maps/L_ScenicCove')
by_label = {a.get_actor_label(): a for a in actors.get_all_level_actors()}

def get(label):
    assert label in by_label, 'Missing ' + label
    return by_label[label]

deck04 = get('EnvPolish_CoveDeck04')
pavilion04 = get('EnvPolish_CovePavilion04')
yaw = pavilion04.get_actor_rotation().yaw
scale = pavilion04.get_actor_scale3d().x
height = pavilion04.get_actor_location().z
# Bays run along the pavilion's local X axis; the deck's local Y spans that direction.
along = unreal.Vector(-math.cos(math.radians(yaw)), -math.sin(math.radians(yaw)), 0)
mesh = deck04.static_mesh_component.static_mesh
depth = mesh.get_bounds().box_extent.y * 2 * deck04.get_actor_scale3d().y
# Bays 01-03 overlap by a few units so no seam shows between the boards.
shift = along * (depth - 4)

def copy(source, target, offset=unreal.Vector(0, 0, 0)):
    s, t = get(source), get(target)
    t.set_actor_location(s.get_actor_location() + shift + offset, False, False)
    t.set_actor_rotation(s.get_actor_rotation(), False)
    t.set_actor_scale3d(s.get_actor_scale3d())

parts = ['EnvPolish_CoveDeck{}', 'EnvPolish_CovePavilion{}', 'EnvPolish_CoveSeat{}',
         'Atmosphere_EnvPolish_CovePavilion{}Hanging', 'Atmosphere_EnvPolish_CovePavilion{}HangingLight']
parts += ['EnvPolish_CoveDeckPost{}_%d' % post for post in range(4)]
for part in parts:
    copy(part.format('04'), part.format('05'))

centre = get('EnvPolish_CovePavilion05').get_actor_location()
hanging = get('Atmosphere_EnvPolish_CovePavilion05Hanging').get_actor_location()
chain = get('Atmosphere_EnvPolish_CovePavilion05Chain')
chain.set_actor_location(hanging + unreal.Vector(0, 0, 49 * scale / 1.28), False, False)
old_chain = chain.get_actor_scale3d()
chain.set_actor_scale3d(unreal.Vector(old_chain.x, old_chain.y, .11 * scale / 1.28))

# The original layout's formulas, re-evaluated for the new bay: a rear railing 155 units behind the pavilion centre
# and three steps rising to the deck from its front edge.
rail = get('EnvPolish_CoveShortRail05')
rail.set_actor_location(unreal.Vector(centre.x + 155 * scale, centre.y, height), False, False)
rail.set_actor_rotation(unreal.Rotator(0, 0, yaw), False)
rail.set_actor_scale3d(unreal.Vector(1.58, 1.58, 1.58) * (scale / 1.28))
front = centre.x - 220 * scale
for step in range(3):
    rise = height * (step + 1) / 3
    stair = get('EnvPolish_CoveStair1_%d' % step)
    stair.set_actor_location(unreal.Vector(front - 125 + 50 * step, centre.y + 90, -10 + (rise + 10) / 2), False, False)
    stair.set_actor_scale3d(unreal.Vector(1, 2.3, (rise + 10) / 100))

o4, e4 = deck04.get_actor_bounds(False)
o5, e5 = get('EnvPolish_CoveDeck05').get_actor_bounds(False)
assert abs((o5.z + e5.z) - (o4.z + e4.z)) < 1, 'Decks are not level'

assert levels.save_current_level()
unreal.log('HF_COVE_BAYS bay05 now at (%.0f, %.0f, %.0f), shifted %.0f along the walkway' % (centre.x, centre.y, centre.z, depth - 4))
