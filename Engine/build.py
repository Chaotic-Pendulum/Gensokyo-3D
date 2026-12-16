"""Build the Windows viewer from the source snapshot. Requires Python 3.11 and Zig 0.14.1."""
from pathlib import Path
import argparse
import os
import shutil
import subprocess
import sys

BASE = Path(__file__).resolve().parent
LIBRARIES = (
    'd3d11', 'd3dcompiler_47', 'dxgi', 'gdi32', 'gdiplus', 'ole32', 'windowscodecs',
    'shell32', 'user32', 'dxguid', 'winmm', 'oleaut32', 'shlwapi', 'uuid', 'cabinet', 'bcrypt', 'comdlg32', 'imm32'
)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--zig', default=os.environ.get('ZIG_EXE') or shutil.which('zig'))
    cli.add_argument('--shaders-only', action='store_true')
    cli.add_argument('--debug', action='store_true')
    args = cli.parse_args()
    if os.name != 'nt':
        cli.error('This snapshot targets Windows x64.')
    if not args.shaders_only and not args.zig:
        cli.error('Install Zig 0.14.1 on PATH or pass --zig PATH.')
    if args.shaders_only:
        subprocess.run([sys.executable, '-B', str(BASE / 'shaders.py')], cwd=BASE, check=True)
        return
    zig = str(Path(args.zig).resolve())
    output = BASE / 'bin'
    output.mkdir(exist_ok=True)
    # Target a generic x86-64 CPU. Without -mcpu Zig compiles for the build
    # machine (e.g. znver4 with AVX-512) and the exe dies at launch elsewhere.
    flags = [
        '-target', 'x86_64-windows-gnu', '-mcpu=x86_64_v2',
        '-std=c++17', '-O0' if args.debug else '-O2', '-ffast-math', '-DNDEBUG',
        '-DUNICODE', '-D_UNICODE', '-I', 'src', '-Wno-microsoft-exception-spec',
        '-Wno-missing-braces', '-Wno-deprecated-declarations', '-Wno-pragma-pack', '-Wno-unqualified-std-cast-call'
    ]
    objects = []
    for source in sorted((BASE / 'src').glob('*.cpp')):
        obj = output / (source.stem + '.o')
        print('Compiling', source.name, flush=True)
        subprocess.run([zig, 'c++', *flags, '-c', str(source), '-o', str(obj)], cwd=BASE, check=True)
        objects.append(str(obj))
    resource = output / 'arrival.res'
    subprocess.run([zig, 'rc', '-fo', str(resource), 'arrival.rc'], cwd=BASE, check=True)
    print('Linking Play-Gensokyo.exe', flush=True)
    subprocess.run([zig, 'c++', *flags, *objects, str(resource), '-s', '-municode', '-Wl,--subsystem,windows',
                    *('-l'+lib for lib in LIBRARIES), '-o', str(output / 'Play-Gensokyo.exe')],
                   cwd=BASE, check=True)


if __name__ == '__main__':
    main()
