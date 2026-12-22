"""Check the Win64 launchers, actual scene, menu and profile in a silent isolated seat."""
from pathlib import Path
from verify_gpu import selected
import argparse
import re
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
PROFILE = b'[Priliv]\nWindow=2\nSize=8\nFov=95\nGentle=1\nWarning=4\nMouse=15\nSync=1\n'
FLAGS = ['-unattended', '-NoSound', '-NoMessaging', '-nop4', '-NoSaveConfig', '-NoScreenMessages',
         '-NoLiveCoding', '-nosplash', '-windowed', '-RenderOffscreen', '-ForceRes', '-OptionTrial']


def run(exe, api, size, mode, adapter=None):
    w, h = map(int, size.split('x'))
    root = ROOT / 'Generated'
    root.mkdir(exist_ok=True)
    job = Path(tempfile.mkdtemp(prefix=f'compat-{mode}-{api}-', dir=root))
    print(job, flush=True)
    saved = job / 'Zkouška hráče' / 'Saved'
    saved.mkdir(parents=True)
    prefs = saved / 'Priliv-player.ini'
    prefs.write_bytes(PROFILE)
    log = job / 'game.log'
    cmd = [str(exe.resolve(strict=True)), *FLAGS, f'-UserDir={saved.parent}', f'-abslog={log}']
    if adapter is not None:
        assert api == '11' and adapter >= 0
        cmd.append(f'-graphicsadapter={adapter}')
    if mode == 'menu':
        cmd += [f'-d3d{api}']
    else:
        script = 'Bezpecny-obraz' if mode == 'safe' else 'Kontrola-PC' if api == '11' else 'Kontrola-DX12'
        line, = [s for s in (exe.parent / (script + '.cmd')).read_text().splitlines()
                 if s.startswith('"EternalArena.exe" ')]
        options = line.split()[1:]
        assert '-NoSound' in options and f'-d3d{api}' in options
        assert f'-ResX={w}' in options and f'-ResY={h}' in options
        cmd += [x for x in options if x not in cmd]
    if mode != 'probe':
        cmd += ['-MenuCheck', '-CompatTrial', f'-DuelShots={job}']
    cmd += [x for x in (f'-ResX={w}', f'-ResY={h}') if x not in cmd]
    subprocess.run(cmd, cwd=exe.parent, creationflags=subprocess.CREATE_NO_WINDOW, check=True,
                   stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT, timeout=100)
    data = log.read_text(encoding='utf-8', errors='replace')
    assert not re.search('SOUND stereo start|Fatal error|: Error: |Ensure condition failed|MENU test failed', data)
    assert '-NoSound' in data
    selected(data, api, adapter)
    if mode != 'menu':
        assert prefs.read_bytes() == PROFILE
    if mode == 'probe':
        text = (saved / 'Kontrola-PC.txt').read_text(encoding='utf-8-sig')
        row, = [s for s in text.splitlines() if s.startswith('PCPROBE ')]
        print(row)
        values = dict(kv.split('=') for kv in row.split()[1:])
        assert values['api'].endswith(api) and values['res'] == size and values['valid'] == '1'
        assert 29 < float(values['seconds']) < 32
        assert 0 < float(values['p95']) <= float(values['p99']) <= float(values['max'])
        assert abs(float(values['fps']) - int(values['frames'])/float(values['seconds'])) < .1
        images = [saved / 'Kontrola-PC.png']
    elif mode == 'safe':
        assert 'COMPAT safe passed' in data
        images = [job / 'Recovery.png']
    else:
        assert 'COMPAT profile passed' in data
        content = prefs.read_text(encoding='utf-8').splitlines()
        for option in ['Limit=2', 'AA=1', 'Shadows=1', 'Render=85', *PROFILE.decode().splitlines()]:
            assert option in content, option
        images = [job / (s+'.png') for s in ('Home', 'Original', 'Low', 'Balanced')]
    for image in images:
        assert image.stat().st_size > 10000 and struct.unpack('>II', image.read_bytes()[16:24]) == (w, h)
    print('PASS', mode, size, 'D3D'+api)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('game', type=Path)
    parser.add_argument('mode', choices=['menu', 'safe', 'probe'])
    parser.add_argument('--api', choices=['11', '12'], default='11')
    parser.add_argument('--size', default=None)
    parser.add_argument('--adapter', type=int, help='D3D11 adapter index in the game log')
    if not __debug__:
        parser.error('requires asserts')
    args = parser.parse_args()
    run(args.game, args.api, args.size or ('1280x720' if args.mode == 'safe' else '1920x1080'), args.mode, args.adapter)
