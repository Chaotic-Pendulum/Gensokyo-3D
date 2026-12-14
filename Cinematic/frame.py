"""Build one camera and its animated elements on a fresh scene in memory.

Use Blender background mode with --disable-autoexec. Output is opt-in via --render.
The input project and its render presets on disk are never saved or overwritten.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
sys.path.insert(0, str(HERE))
from cut import shots, fps
ASSETS = json.loads((ROOT / 'Scenes/index.json').read_text('utf-8'))['scenes']


def setup(key, index, width=1280, samples=8):
    shot = shots[key]
    if shot.project not in ASSETS:
        raise ValueError(f'Shot {key} requires an archived set ({shot.project}) not shipped here.')
    if not 0 <= index < shot.frames:
        raise ValueError(f'Frame must be between 0 and {shot.frames - 1}.')
    if not 320 <= width <= 3840 or width % 20 or not 1 <= samples <= 256:
        raise ValueError('Width must be 320 to 3840 in steps of 20. Samples must be 1 to 256.')
    record = ASSETS[shot.project]
    model = ROOT / record['file']
    if not model.is_file():
        raise FileNotFoundError(f"Extract {record['archive']} into Scenes/ first.")
    with model.open('rb') as f:
        if hashlib.file_digest(f, 'sha256').hexdigest() != record['sha256']:
            raise ValueError(f'Expected an unmodified {record["archive"]}.')
    import bpy
    from camera import rig
    from life import SceneMotion

    if not bpy.app.background:
        raise RuntimeError('Run with Blender -b in a separate process to protect your open project.')
    bpy.ops.wm.open_mainfile(filepath=str(model), load_ui=False, use_scripts=False)
    scene = bpy.context.scene
    if key == '19':
        from ranges import canyon
        canyon(scene)
    if 'phase' in shot.options:
        scene = bpy.data.scenes[shot.options['phase']]
        bpy.context.window.scene = scene
    settings = scene.render
    settings.engine = 'CYCLES'
    settings.resolution_x, settings.resolution_y = width, width * 9 // 20
    settings.resolution_percentage = 100
    settings.fps, settings.fps_base = fps, 1.0
    settings.threads_mode, settings.threads = 'FIXED', 2
    settings.use_border = False
    settings.image_settings.file_format = 'PNG'
    settings.image_settings.color_mode = 'RGB'
    settings.image_settings.color_depth = '16'
    if hasattr(settings, 'compositor_device'):
        settings.compositor_device = 'CPU'
    if scene.compositing_node_group:
        for node in scene.compositing_node_group.nodes:
            if node.type == 'OUTPUT_FILE':
                node.mute = True
    cycles = scene.cycles
    cycles.device = 'CPU'
    cycles.samples = samples
    cycles.use_denoising = True
    cycles.denoiser = 'OPENIMAGEDENOISE'
    cycles.denoising_use_gpu = False
    cycles.denoising_prefilter = 'ACCURATE'
    cycles.seed = 121
    cycles.use_animated_seed = False
    cycles.use_adaptive_sampling = True
    cycles.adaptive_threshold = shot.options.get('threshold', 0.039)
    cycles.adaptive_min_samples = min(5, samples)
    camera, pose = rig(scene, shot, shot.options.get('blur', True))
    motion = SceneMotion(scene, shot, camera)
    u = index / max(1, shot.frames - 1)
    pose(index, u)
    motion.update(index / fps, u)
    return scene, motion


def main(args):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('shot', choices=shots)
    parser.add_argument('frame', type=int, help='Zero-based local frame index')
    parser.add_argument('--width', type=int, default=1280)
    parser.add_argument('--samples', type=int, default=8)
    parser.add_argument('--render', action='store_true', help='Write one PNG using CPU Cycles')
    opt = parser.parse_args(args)
    scene, motion = setup(opt.shot, opt.frame, opt.width, opt.samples)
    try:
        print('Prepared', opt.shot, opt.frame, scene.camera.name)
        if opt.render:
            import bpy
            target = HERE / 'output' / f'{opt.shot}_{opt.frame:04d}.png'
            target.parent.mkdir(exist_ok=True)
            if target.exists():
                raise FileExistsError(target)
            scene.render.filepath = str(target)
            bpy.ops.render.render(write_still=True, scene=scene.name)
    finally:
        motion.close()


if __name__ == '__main__':
    main(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else sys.argv[1:])
