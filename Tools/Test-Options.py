"""Silent input-driven tests of the real packaged front end. Never write a player's profile."""
import argparse
from pathlib import Path
import re
import socket
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def migration(exe, folder):
    """Start with previous-format, persistently corrupt and valid isolated data."""
    seat = folder / 'legacy'
    saved = seat / 'Saved'
    saved.mkdir(parents=True)
    old = saved / 'Priliv-audio.ini'
    current = saved / 'Priliv-player.ini'
    original = b'[Priliv]\r\nWarning=3\r\nGentle=1\r\n'
    old.write_bytes(original)

    def check(label, warning, steady, angle, *extra):
        log = folder / (label + '.log')
        cmd = [str(exe.resolve(strict=True)), '-unattended', '-NoSound', '-NoMessaging', '-nop4',
               '-NoSaveConfig', '-NoScreenMessages', '-NoLiveCoding', '-nosplash', '-windowed',
               '-RenderOffscreen', f'-UserDir={seat}', f'-abslog={log}', '-OptionTrial', '-seconds=4',
               '-ResX=1280', '-ResY=720', '-ExecCmds=t.MaxFPS 60', *extra]
        subprocess.run(cmd, cwd=ROOT, creationflags=subprocess.CREATE_NO_WINDOW,
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT, timeout=40)
        text = log.read_text(encoding='utf-8', errors='replace')
        assert not re.search('SOUND stereo start|Fatal error|: Error: |Ensure condition failed', text)
        assert f'SOUND options warning={warning} steady={steady}' in text
        assert 'MENU page=0' in text and f'FOV={angle}.0' in text and old.read_bytes() == original

    check('migration', 3, 1, 105)
    assert not current.exists()
    current.write_text('[Priliv]\nWarning=40\nGentle=-1\nFov=91\n', encoding='utf-8')
    check('recovery', 8, 0, 105)
    current.write_text('[Priliv]\nWarning=9\nGentle=1\nFov=95\nWindow=2\n', encoding='utf-8')
    check('safe', 9, 1, 95, '-SafeVideo')
    print('PROFILE PASS legacy, malformed values, safe launch')


def verify(exe, width, height, short, profiles=False):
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
    if profiles:
        migration(exe, folder)
    print('OPTIONS PASS', width, height, len(shots), 'screens, extended', not short)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('game', type=Path)
    parser.add_argument('--width', type=int, default=1920)
    parser.add_argument('--height', type=int, default=1080)
    parser.add_argument('--short', action='store_true')
    parser.add_argument('--profiles', action='store_true', help='also test migration and fallback')
    args = parser.parse_args()
    if not __debug__:
        parser.error('requires asserts')
    verify(args.game, args.width, args.height, args.short, args.profiles)
