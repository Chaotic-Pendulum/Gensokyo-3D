"""Export a geometry study from the Torifune generators in metres, with Z up."""
from pathlib import Path
from math import isfinite, sin, cos
import argparse

from w22_mesh import Work
from w22_shrine import shrine
from w22_grove import fig, types


def meshes(part):
    model = Work()
    if part == 'shrine':
        shrine(model)
    elif part == 'fig':
        types(model)
        fig(model)
    else:
        raise ValueError(part)

    for (section, name, _role), mesh in model.parts.items():
        if mesh.f:
            yield section + ' ' + name, mesh.v, mesh
    for index, (name, at, scale, yaw, lean) in enumerate(model.instances):
        mesh = model.prototypes[name]
        verts = []
        ca, sa, cb, sb = cos(yaw), sin(yaw), cos(lean), sin(lean)
        for x, y, z in mesh.v:
            dx, dz = cb * x + sb * z, cb * z - sb * x
            verts.append((at[0] + scale * (ca * dx - sa * y),
                          at[1] + scale * (sa * dx + ca * y), at[2] + scale * dz))
        yield f"{name}_{index}", verts, mesh


def export(part, dest):
    points = faces = groups = 0
    with dest.open('x', encoding='utf-8', newline='\n') as f:
        f.write('# Torifune geometry study. Metres, Z up.\n')
        for name, verts, mesh in meshes(part):
            groups += 1
            f.write('o ' + name.replace(' ', '_') + '\n')
            for v in verts:
                if not all(map(isfinite, v)):
                    raise ValueError('Non-finite coordinate')
                f.write('v %.8g %.8g %.8g\n' % tuple(v))
            state = None
            for face, material, smooth in zip(mesh.f, mesh.m, mesh.s, strict=True):
                if len(face) < 3 or not 0 <= min(face) <= max(face) < len(verts):
                    raise ValueError('Invalid face index')
                if state != (material, smooth):
                    f.write('g ' + material + '\ns ' + ('1' if smooth else 'off') + '\n')
                    state = material, smooth
                f.write('f ' + ' '.join(str(i + 1 + points) for i in face) + '\n')
                faces += 1
            points += len(verts)
    print(f'{groups} objects, {points} vertices, {faces} faces')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('part', choices=('shrine', 'fig'))
    cli.add_argument('target', type=Path)
    args = cli.parse_args()
    if args.target.suffix.lower() != '.obj':
        cli.error('Use an unused .obj file name.')
    export(args.part, args.target)
