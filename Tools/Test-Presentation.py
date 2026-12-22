"""0.7 L. Silent packaged quick game via the real menu and the in-memory mixer."""
import argparse
import re
import socket
import struct
import subprocess
import tempfile
from pathlib import Path
from verify_gpu import selected


def check(exe, small, full, api=None, size=None, adapter=None, eco=False):
    home = Path(__file__).resolve().parents[1]
    (home / 'Generated').mkdir(exist_ok=True)
    job = Path(tempfile.mkdtemp(prefix='presentation-', dir=home / 'Generated'))
    print(job, flush=True)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1', 0))
        port = sock.getsockname()[1]
    w, h = (960, 540) if small else (1920, 1080)
    if size:
        w, h = map(int, size.split('x'))
    log = job / 'presentation.log'
    cmd = [str(exe.resolve(strict=True)), '-unattended', '-NoSound', '-NoMessaging', '-nop4',
           '-NoSaveConfig', '-NoScreenMessages', '-NoLiveCoding', '-ForceRes', '-windowed',
           '-RenderOffscreen', f'-UserDir={job / "seat"}', f'-abslog={log}', f'-DuelPort={port}',
           f'-ResX={w}', f'-ResY={h}', '-ExecCmds=t.MaxFPS 90', '-MenuCheck', '-PresentationTrial',
           '-SoundCheck', f'-DuelShots={job}']
    if api:
        cmd.append('-d3d' + api)
    if adapter is not None:
        assert api == '11' and adapter >= 0
        cmd.append(f'-graphicsadapter={adapter}')
    if eco:
        cmd.remove('-ExecCmds=t.MaxFPS 90')
        cmd.append('-SafeVideo')
    if full:
        cmd.append('-PresentationFFA')
    if small:
        cmd.append('-Gentle')
    subprocess.run(cmd, cwd=home, creationflags=subprocess.CREATE_NO_WINDOW,
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT, timeout=70)
    data = log.read_text(encoding='utf-8', errors='replace')
    assert not re.search('SOUND stereo start|Fatal error|: Error: |Ensure condition failed|send retry', data)
    selected(data, api, adapter)
    assert 'SOUND checks=10 errors=0' in data
    assert 'POLISH checks=36 errors=0 cues=11' in data
    setup = 'teams=0 bots=7' if full else 'teams=1 bots=3'
    assert 'POLISH trial passed' in data and f'MENU play host=1 {setup} level=2 lan=0' in data
    assert f'steady={int(small)}' in data
    edges = [int(x) for x in re.findall(r'POLISH edge=(\d+)', data)]
    assert edges[:-1] in ([47, 47, 47, 48], [47, 47, 47, 48, 50]), edges
    # Derive the listener's result separately from the received scoreboard.
    board = re.search(r'POLISH board slot=(\d+) winners=(\d+) teams=(\d+) gap=(-?\d+)', data)
    assert board
    slot, winners, teams, gap = map(int, board.groups())
    assert teams == int(not full) and winners > 0
    owns_win = (winners >> slot) & 1
    shared = gap == 0 if teams else owns_win and winners.bit_count() > 1
    expected = 52 if shared else 51 if owns_win else 53
    assert edges[-1] == expected, (edges, board.groups(), expected)
    names = ['Demo', 'Warm', 'Gate', 'Start', 'Live', 'Score', 'Results']
    if 50 in edges:
        names.append('Extra')
    for name in names:
        image = job / (name + '.png')
        assert image.stat().st_size > 10000 and struct.unpack('>II', image.read_bytes()[16:24]) == (w, h)
    print('PASS', w, h, edges, sorted(x.stem for x in job.glob('*.png')))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path)
    parser.add_argument('--small', action='store_true', help='960x540, limited flashes')
    parser.add_argument('--ffa', action='store_true', help='Full FFA via custom local setup')
    parser.add_argument('--api', choices=['11', '12'])
    parser.add_argument('--size', help='override dimensions, e.g. 1280x960')
    parser.add_argument('--adapter', type=int, help='D3D11 adapter index in the game log')
    parser.add_argument('--eco', action='store_true', help='use recovery preset instead of normal quality')
    if not __debug__:
        parser.error('requires asserts')
    args = parser.parse_args()
    check(args.game, args.small, args.ffa, args.api, args.size, args.adapter, args.eco)
