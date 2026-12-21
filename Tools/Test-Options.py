"""Silent input-driven tests of the real packaged front end. Never write a player's profile."""
import argparse
from pathlib import Path
import re
import socket
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def verify(exe, width, height, short):
    base = ROOT / 'Generated'
    base.mkdir(exist_ok=True)
    folder = Path(tempfile.mkdtemp(prefix='options-', dir=base))
    print(folder, flush=True)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1', 0))
        port = sock.getsockname()[1]

    def run(name, *extra):
        log = folder / (name + '.log')
        cmd = [str(exe.resolve(strict=True)), '-unattended', '-NoSound', '-NoMessaging', '-nop4',
               '-NoSaveConfig', '-NoScreenMessages', '-NoLiveCoding', '-ForceRes', '-windowed',
               '-RenderOffscreen', f'-UserDir={folder / "seat"}', f'-abslog={log}', f'-DuelPort={port}',
               f'-ResX={width}', f'-ResY={height}', '-ExecCmds=t.MaxFPS 60', '-MenuCheck',
               '-OptionTrial', f'-DuelShots={folder}', *extra]
        subprocess.run(cmd, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW,
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT, timeout=90)
        data = log.read_text(encoding='utf-8', errors='replace')
        assert not re.search('Fatal error|: Error: |Ensure condition failed|send retry', data), log
        return data

    saved = run('write')
    assert 'MENU profile written' in saved and 'SOUND saved warning=0 steady=1' in saved
    assert 'MENU graphics applied' in saved and 'MENU round trips 1596' in saved
    path, = (folder / 'seat').rglob('Priliv-player.ini')
    first = path.read_text(encoding='utf-8')
    for line in ['Bind4=F', 'Mouse=13', 'Warning=0', 'Gentle=1', 'Window=0', 'Mark=1', 'Tint=1', 'Fov=110', 'Render=80', 'Limit=4']:
        assert line in first.splitlines(), line
    restored = run('read', '-ReadOptions', *([] if short else ['-ExtendedMenu']))
    assert 'SOUND preferences passed' in restored
    shots = ['Start', 'Guide', 'Screen', 'Sight', 'Quiet', 'Bind', 'Confirm', 'Restored']
    if not short:
        assert 'MENU extended passed' in restored and 'MENU play host=1 teams=1 bots=3 level=2 lan=0' in restored
        assert 'Bind4=SpaceBar' in path.read_text(encoding='utf-8').splitlines()
        shots.append('Play')
    for label in shots:
        image = folder / (label + '.png')
        assert image.stat().st_size > 10000 and struct.unpack('>II', image.read_bytes()[16:24]) == (width, height)
    print('OPTIONS PASS', width, height, len(shots), 'screens, extended', not short)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('game', type=Path)
    parser.add_argument('--width', type=int, default=1920)
    parser.add_argument('--height', type=int, default=1080)
    parser.add_argument('--short', action='store_true')
    args = parser.parse_args()
    if not __debug__:
        parser.error('requires asserts')
    verify(args.game, args.width, args.height, args.short)
