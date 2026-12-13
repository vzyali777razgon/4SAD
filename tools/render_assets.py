import math
import os
import sys

import bpy
from mathutils import Vector


ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
OUTPUT = os.path.join(ROOT, "assets", "rendered")
os.makedirs(OUTPUT, exist_ok=True)

MODULES = {
    "noise":   ((0.24, 0.25, 0.28), (0.07, 0.08, 0.10), (0.52, 0.55, 0.62), "metal"),
    "tune":    ((0.20, 0.15, 0.34), (0.035, 0.025, 0.07), (0.60, 0.46, 1.00), "grain"),
    "pitch":   ((0.22, 0.12, 0.34), (0.05, 0.025, 0.10), (0.62, 0.36, 0.95), "grain"),
    "eq":      ((0.74, 0.53, 0.29), (0.42, 0.27, 0.13), (0.61, 0.43, 0.23), "stone"),
    "cheq":    ((0.31, 0.39, 0.29), (0.11, 0.16, 0.11), (0.43, 0.69, 0.31), "circuit"),
    "comp":    ((0.42, 0.45, 0.50), (0.17, 0.19, 0.22), (0.95, 0.49, 0.08), "brush"),
    "sat":     ((0.23, 0.10, 0.07), (0.055, 0.025, 0.02), (1.00, 0.31, 0.06), "lava"),
    "deess":   ((0.61, 0.64, 0.67), (0.27, 0.30, 0.34), (0.87, 0.64, 0.31), "mesh"),
    "doubler": ((0.78, 0.34, 0.32), (0.38, 0.10, 0.13), (1.00, 0.75, 0.67), "lacquer"),
    "delay":   ((0.66, 0.55, 0.36), (0.30, 0.23, 0.13), (0.84, 0.69, 0.43), "echo"),
    "reverb":  ((0.46, 0.34, 0.72), (0.17, 0.10, 0.31), (0.73, 0.59, 1.00), "cloud"),
    "stereo":  ((0.06, 0.49, 0.64), (0.015, 0.16, 0.26), (0.27, 0.83, 0.96), "glass"),
    "flanger": ((0.76, 0.58, 0.07), (0.34, 0.22, 0.015), (1.00, 0.84, 0.22), "groove"),
    "chorus":  ((0.77, 0.74, 0.66), (0.38, 0.36, 0.32), (0.90, 0.88, 0.81), "speckle"),
    "phaser":  ((0.56, 0.53, 0.72), (0.22, 0.19, 0.39), (0.61, 0.55, 0.88), "orbit"),
    "flangus": ((0.67, 0.06, 0.14), (0.24, 0.015, 0.04), (1.00, 0.30, 0.36), "circuit"),
    "limiter": ((0.64, 0.61, 0.49), (0.31, 0.29, 0.22), (0.74, 0.72, 0.60), "brush"),
}

LAYOUT = {
    "noise": (4, 0, 58, False), "tune": (5, 2, 78, True), "pitch": (3, 0, 84, False),
    "eq": (5, 0, 100, False), "cheq": (9, 0, 84, False), "comp": (6, 1, 62, False),
    "sat": (4, 1, 84, False), "deess": (3, 1, 58, False), "doubler": (5, 1, 84, False),
    "delay": (5, 2, 84, False), "reverb": (6, 1, 84, False), "stereo": (4, 0, 84, False),
    "flanger": (4, 0, 84, False), "chorus": (3, 0, 84, False), "phaser": (5, 0, 84, False),
    "flangus": (3, 0, 84, False), "limiter": (3, 0, 58, False),
}


def clear_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for datablocks in (bpy.data.materials, bpy.data.cameras, bpy.data.lights, bpy.data.meshes):
        for datablock in list(datablocks):
            if datablock.users == 0:
                datablocks.remove(datablock)


def material(name, color, metallic=0.0, roughness=0.35, texture=None):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color, 1.0)
    mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    if texture:
        noise = nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 22.0 if texture in ("stone", "lava", "cloud") else 95.0
        noise.inputs["Detail"].default_value = 5.0
        noise.inputs["Roughness"].default_value = 0.72
        ramp = nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = 0.22
        ramp.color_ramp.elements[0].color = (*(component * 0.58 for component in color), 1.0)
        ramp.color_ramp.elements[1].position = 0.78
        ramp.color_ramp.elements[1].color = (*(min(1.0, component * 1.18 + 0.025) for component in color), 1.0)
        links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
        links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])
        bump = nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.18 if texture == "stone" else 0.08
        bump.inputs["Distance"].default_value = 0.035 if texture == "stone" else 0.012
        links.new(noise.outputs["Fac"], bump.inputs["Height"])
        links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return mat


def cube(name, location, dimensions, mat, bevel=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=location)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = dimensions
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(mat)
    if bevel:
        modifier = obj.modifiers.new("Machined radii", "BEVEL")
        modifier.width = bevel
        modifier.segments = 5
        modifier.harden_normals = True
    return obj


def cylinder(name, location, radius, depth, mat, vertices=48, bevel=0.0):
    bpy.ops.mesh.primitive_cylinder_add(vertices=vertices, radius=radius, depth=depth, location=location)
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(mat)
    for polygon in obj.data.polygons:
        polygon.use_smooth = True
    if bevel:
        modifier = obj.modifiers.new("Rolled edge", "BEVEL")
        modifier.width = bevel
        modifier.segments = 4
    return obj


def torus(name, location, major, minor, mat):
    bpy.ops.mesh.primitive_torus_add(major_radius=major, minor_radius=minor, major_segments=48, minor_segments=12,
                                     location=location)
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(mat)
    return obj


def light(name, location, power, size, color, target=(0.0, 0.0, 0.0)):
    data = bpy.data.lights.new(name, "AREA")
    data.energy = power
    data.shape = "DISK"
    data.size = size
    data.color = color
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    obj.location = location
    obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z", "Y").to_euler()


def camera_for_card():
    data = bpy.data.cameras.new("Product camera")
    data.type = "ORTHO"
    data.sensor_fit = "VERTICAL"
    data.ortho_scale = 4.88
    obj = bpy.data.objects.new("Product camera", data)
    bpy.context.collection.objects.link(obj)
    obj.location = (0.0, 0.0, 8.0)
    obj.rotation_euler = (0.0, 0.0, 0.0)
    bpy.context.scene.camera = obj


def setup_scene(width, height):
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_EEVEE_NEXT" if bpy.app.version >= (4, 2, 0) else "BLENDER_EEVEE"
    scene.render.resolution_x = width
    scene.render.resolution_y = height
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.film_transparent = True
    scene.view_settings.view_transform = "Standard"
    scene.view_settings.look = "Medium High Contrast"
    if scene.render.engine == "BLENDER_EEVEE":
        scene.eevee.use_gtao = True
        scene.eevee.gtao_distance = 0.28
        scene.eevee.gtao_factor = 1.35
        scene.eevee.use_soft_shadows = True
        scene.eevee.taa_render_samples = 48
    world = bpy.data.worlds.new("Studio world") if not bpy.data.worlds else bpy.data.worlds[0]
    scene.world = world
    world.use_nodes = True
    world.node_tree.nodes["Background"].inputs["Color"].default_value = (0.18, 0.20, 0.25, 1.0)
    world.node_tree.nodes["Background"].inputs["Strength"].default_value = 0.28


def add_fastener(x, y, z, steel, dark):
    cylinder("Recessed screw well", (x, y, z), 0.047, 0.026, dark, bevel=0.006)
    cylinder("Brushed screw head", (x, y, z + 0.018), 0.036, 0.022, steel, bevel=0.006)
    slot = cube("Etched screw slot", (x, y, z + 0.031), (0.043, 0.006, 0.003), dark, 0.002)
    slot.rotation_euler.z = math.radians(24)


def add_keyboard(steel, dark, trim):
    cube("Piano key bed", (0.0, -1.65, 0.245), (1.78, 0.82, 0.075), dark, 0.035)
    key_width = 1.68 / 8.0
    ivory = material("Ivory ceramic", (0.82, 0.81, 0.77), roughness=0.24)
    white_key_x = []
    for i in range(8):
        x = -0.84 + key_width * (i + 0.5)
        white_key_x.append(x)
        cube("Ivory key", (x, -1.65, 0.295), (key_width - 0.012, 0.72, 0.07), ivory, 0.018)
    black_notes = (0, 1, 3, 4, 5)
    for i in black_notes:
        x = -0.84 + key_width * (i + 1)
        cube("Ebony key", (x, -1.48, 0.342), (key_width * 0.58, 0.43, 0.065), dark, 0.014)
    for x in (-0.91, 0.91):
        cube("Keybed accent", (x, -1.65, 0.30), (0.018, 0.73, 0.035), trim, 0.008)


def knob_centres(module_id):
    count, combos, top_h, piano = LAYOUT[module_id]
    r_width, r_height = 200, 440
    body_x, body_y, body_w, body_h = 22, 80, 176, r_height - 70
    body_h -= int(r_height * 0.24) + 6 if piano else 16
    body_y += top_h + 6
    body_h -= top_h + 6
    if combos:
        body_y += 30
        body_h -= 30
    cols = count if count <= 3 else (4 if count == 4 and module_id == "eq" else 2 if count == 4 else 3)
    rows = (count + cols - 1) // cols
    cell_w = body_w // cols
    cell_h = min(88, body_h // rows)
    y0 = body_y + (body_h - cell_h * rows) // 2
    centres = []
    for i in range(count):
        cx, cy = i % cols, i // cols
        in_row = count - cy * cols if cy == rows - 1 else cols
        row_offset = (cols - in_row) * cell_w // 2
        d = max(24, min(cell_w - 8, cell_h - 30, 56))
        px = body_x + row_offset + cx * cell_w + cell_w // 2
        py = y0 + cy * cell_h + d // 2 + 2 + d // 2
        centres.append((px, py))
    return centres


def make_card(module_id, data):
    clear_scene()
    setup_scene(440, 920)
    camera_for_card()
    base_color, shadow_color, accent_color, texture = data
    casing = material(module_id + " enamel", base_color, 0.18, 0.29, texture)
    trim = material(module_id + " anodized trim", accent_color, 0.72, 0.22)
    dark = material("Graphite recess", (0.025, 0.03, 0.04), 0.58, 0.25)
    steel = material("Satin titanium", (0.56, 0.60, 0.65), 0.82, 0.2)
    glass = material("Smoked glass", (0.015, 0.02, 0.035), 0.26, 0.16)

    cube("Pressure-cast chassis", (0.0, 0.0, 0.0), (2.12, 4.58, 0.28),
         material("Dark chassis edge", shadow_color, 0.48, 0.26), 0.16)
    cube("Machined perimeter", (0.0, 0.0, 0.14), (2.08, 4.54, 0.20), trim, 0.15)
    cube("Textured enamel face", (0.0, 0.0, 0.245), (2.00, 4.46, 0.11), casing, 0.125)
    cube("Face highlight rail", (0.0, 2.12, 0.306), (1.68, 0.025, 0.012), steel, 0.006)
    cube("Lower shadow seam", (0.0, -2.14, 0.306), (1.74, 0.028, 0.012), dark, 0.006)

    cube("Raised display bezel", (0.0, 1.04, 0.315), (1.86, 0.96, 0.105), trim, 0.075)
    cube("Inset display glass", (0.0, 1.04, 0.372), (1.76, 0.86, 0.035), glass, 0.045)
    cube("Display top reflection", (0.0, 1.415, 0.394), (1.58, 0.022, 0.004), steel, 0.008)

    cube("Engraved title plinth", (0.11, 1.91, 0.318), (1.54, 0.43, 0.095), dark, 0.055)
    cube("Title lip", (0.11, 2.13, 0.37), (1.36, 0.012, 0.01), trim, 0.004)

    cylinder("Power switch socket", (-0.79, 1.97, 0.34), 0.125, 0.09, dark, bevel=0.02)
    cylinder("Power switch collar", (-0.79, 1.97, 0.39), 0.09, 0.035, steel, bevel=0.01)
    cylinder("Status jewel", (-0.79, 1.97, 0.414), 0.052, 0.02, material("Signal glass", accent_color, 0.05, 0.12), bevel=0.01)

    for x in (-0.91, 0.91):
        for y in (-2.12, 1.56):
            add_fastener(x, y, 0.31, steel, dark)

    washer = material("Control well", (0.03, 0.035, 0.045), 0.6, 0.25)
    for px, py in knob_centres(module_id):
        x = (px - 110.0) / 100.0
        y = (230.0 - py) / 100.0
        cylinder("Recessed dial socket", (x, y, 0.315), 0.315, 0.055, washer, bevel=0.018)
        torus("Raised knurled bezel", (x, y, 0.35), 0.292, 0.025, trim)
        torus("Inner steel lip", (x, y, 0.365), 0.252, 0.008, steel)
        cylinder("Dial shadow", (x, y, 0.357), 0.245, 0.018, dark, bevel=0.008)

    if module_id == "tune":
        add_keyboard(steel, dark, trim)
    elif module_id in ("eq", "cheq"):
        for x in (-0.88, 0.88):
            cube("Frequency rail", (x, 0.15, 0.315), (0.026, 0.44, 0.025), trim, 0.008)
    elif module_id in ("delay", "reverb"):
        for i in range(5):
            y = -0.35 - i * 0.10
            cube("Echo engraving", (0.0, y, 0.307), (0.65 - i * 0.08, 0.012, 0.006), trim, 0.004)
    elif module_id in ("stereo", "phaser"):
        for i in range(3):
            torus("Orbit etching", (0.0, 0.0, 0.305 + i * 0.002), 0.72 - i * 0.16, 0.009, trim)
    elif module_id == "sat":
        for x in (-0.63, 0.63):
            cylinder("Valve well", (x, 0.08, 0.32), 0.16, 0.035, dark, bevel=0.015)
            torus("Valve rim", (x, 0.08, 0.345), 0.13, 0.018, trim)
    elif module_id == "deess":
        for row in range(3):
            for col in range(9):
                x = -0.72 + col * 0.18
                y = 0.12 - row * 0.13
                cylinder("Vent perforation", (x, y, 0.31), 0.018, 0.008, dark, vertices=16)

    light("Softbox key", (-3.5, 4.8, 6.0), 720, 4.0, (1.0, 0.82, 0.62))
    light("Cool strip", (3.3, 1.0, 4.3), 500, 3.2, (0.60, 0.77, 1.0))
    light("Edge kicker", (-1.6, -4.4, 3.5), 260, 2.5, (1.0, 0.39, 0.22))
    scene = bpy.context.scene
    scene.render.filepath = os.path.join(OUTPUT, module_id + ".png")
    bpy.ops.render.render(write_still=True)


def make_knob():
    clear_scene()
    setup_scene(256, 256)
    scene = bpy.context.scene
    data = bpy.data.cameras.new("Dial camera")
    data.type = "ORTHO"
    data.ortho_scale = 2.30
    camera = bpy.data.objects.new("Dial camera", data)
    bpy.context.collection.objects.link(camera)
    camera.location = (0.0, -1.55, 7.0)
    camera.rotation_euler = (Vector((0.0, 0.0, 0.0)) - camera.location).to_track_quat("-Z", "Y").to_euler()
    scene.camera = camera
    body = material("Black ceramic dial", (0.035, 0.043, 0.055), 0.68, 0.21, "brush")
    face = material("Satin face", (0.10, 0.12, 0.15), 0.46, 0.27, "brush")
    steel = material("Rim titanium", (0.55, 0.61, 0.69), 0.9, 0.17)
    dark = material("Etched marks", (0.012, 0.016, 0.022), 0.22, 0.38)
    cylinder("Knob skirt", (0.0, 0.0, 0.20), 0.87, 0.32, body, bevel=0.09)
    torus("Lower bright rim", (0.0, 0.0, 0.34), 0.82, 0.035, steel)
    cylinder("Turned upper face", (0.0, 0.0, 0.39), 0.77, 0.17, face, bevel=0.08)
    torus("Outer engraved ring", (0.0, 0.0, 0.49), 0.66, 0.012, steel)
    torus("Inner engraved ring", (0.0, 0.0, 0.49), 0.49, 0.008, dark)
    cylinder("Centre medallion", (0.0, 0.0, 0.49), 0.34, 0.035, body, bevel=0.035)
    torus("Medallion rim", (0.0, 0.0, 0.514), 0.32, 0.012, steel)
    cylinder("Centre insert", (0.0, 0.0, 0.517), 0.27, 0.025, face, bevel=0.025)
    for i in range(32):
        angle = math.tau * i / 32.0
        radius = 0.70
        tick = cube("Index engraving",
                    (math.sin(angle) * radius, math.cos(angle) * radius, 0.485),
                    (0.012, 0.055 if i % 4 == 0 else 0.026, 0.008), dark, 0.003)
        tick.rotation_euler.z = -angle
    for i in range(36):
        angle = math.tau * i / 36.0
        tick = cube("Grip flute",
                    (math.sin(angle) * 0.85, math.cos(angle) * 0.85, 0.20),
                    (0.018, 0.055, 0.18), steel if i % 3 == 0 else body, 0.006)
        tick.rotation_euler.z = -angle
    light("Dial softbox", (-2.8, 3.2, 5.4), 900, 3.0, (1.0, 0.87, 0.70))
    light("Dial cool fill", (2.8, -1.2, 4.0), 520, 2.5, (0.61, 0.76, 1.0))
    scene.render.filepath = os.path.join(OUTPUT, "knob.png")
    bpy.ops.render.render(write_still=True)


def main():
    for module_id, data in MODULES.items():
        make_card(module_id, data)
    make_knob()


if __name__ == "__main__":
    main()
