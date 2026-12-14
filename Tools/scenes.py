"""Inspect, locate and verify separately downloaded scene packages. Python 3.11+."""
import argparse
import hashlib
import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOG = json.loads((ROOT / 'Scenes/index.json').read_text(encoding='utf-8'))
SCENES = CATALOG['scenes']


def verify(path, expected_size, expected_hash):
    if not path.is_file() or path.is_symlink() or path.stat().st_size != expected_size:
        return False
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest() == expected_hash


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    show = commands.add_parser('list', help='List scenes and download sizes')
    show.add_argument('query', nargs='?', default='')
    room = commands.add_parser('room', help='Find room names and entry coordinates')
    room.add_argument('scene', choices=SCENES)
    room.add_argument('query', nargs='?', default='')
    check = commands.add_parser('verify', help='Verify unpacked files or their original ZIPs')
    check.add_argument('ids', nargs='*', metavar='ID', help='Default: check all 35 scenes')
    check.add_argument('--archives', type=Path, help='Check ZIPs in this directory instead of extracted scenes')
    args = parser.parse_args()
    if args.command == 'list':
        for key, item in SCENES.items():
            label = f"{key:5} {item['archive_size']/2**20:6.1f} MiB  {item['title']}  {item['archive']}"
            if args.query.casefold() in label.casefold():
                print(label)
        return 0
    if args.command == 'room':
        nav = json.loads((ROOT / 'Scenes/navigation.json').read_text(encoding='utf-8'))
        hits = 0
        for key, r in nav.get(args.scene, {}).get('rooms', {}).items():
            label = f"{key}  {r['building']} · {r['name']}"
            if args.query.casefold() in label.casefold():
                print(label, '入口', r['entry'], '室内', r['inside'])
                hits += 1
        return int(not hits)
    missing = set(args.ids).difference(SCENES)
    if missing:
        parser.error('Unknown ID(s): ' + ', '.join(sorted(missing)))
    errors = 0
    for key in args.ids or SCENES:
        item = SCENES[key]
        if args.archives:
            path = args.archives / item['archive']
            valid = verify(path, item['archive_size'], item['archive_sha256'])
        else:
            path = ROOT / item['file']
            valid = verify(path, item['bytes'], item['sha256'])
        print('OK' if valid else 'FAILED', key, path.name, flush=True)
        errors += not valid
    return int(errors > 0)


if __name__ == '__main__':
    raise SystemExit(main())
