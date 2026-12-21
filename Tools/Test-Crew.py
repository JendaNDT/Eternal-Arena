"""Repeatable tests in UE. No output device. Unattended loopback scenes only."""
import argparse
import re
import struct
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def verify(folder, mode):
    log = (folder/'crew.log').read_text(encoding='utf-8', errors='replace')
    assert not re.search(r': Error: |Fatal error|Ensure condition failed|DUEL connected|DUEL ready|SOUND stereo start', log)
    assert '-nosound' in log.lower()
    if mode == 'joints':
        summary = re.search(r'CREW checks=(\d+) errors=0 ramps=24 samples=(\d+) locked=(\d+) blocked=17 '
                            r'grip_cm=([\d.]+) skid_cm=([\d.]+) floor_cm=([\d.]+) rate_cm=([\d.]+) shin_scale=([\d.]+)', log)
        assert summary, 'Failed pose or level checks'
        assert len(re.findall(r'CREW ramp=R[1-4] dir=-?1 contacts/slip 60Hz=.*120Hz=.*240Hz=', log)) == 8
        _, samples, locks, grip, skid, floor, rate, shin = map(float, summary.groups())
        assert samples > 5000 and locks > 1200
        assert grip < .01 and max(skid, floor) < .8 and rate < 1 and shin <= 1.001
        print(summary[0])
    else:
        rows = [tuple(map(int, row)) for row in re.findall(
            r'CREW frame=(\d+) t=[\d.]+ tool=(\d+) side=(\d+) safe=(\d+) alive=(\d+) wet=(\d+)', log)]
        assert [x[0] for x in rows] == list(range(1,38)), rows
        assert {x[1] for x in rows} == {0,1,2,3} and {x[2] for x in rows} == {0,1,2}
        assert rows[33][4] == 0 and rows[34][3:5] == (1,1) and rows[35][3:5] == (0,1)
        assert rows[25][5] == 1 and rows[27][5] == 0
        assert len(list((folder/'Shots').glob('Posadka-*.png'))) == 37
        for n in range(1,38):
            png = folder/'Shots'/f'Posadka-{n:02}.png'
            with png.open('rb') as f:
                assert struct.unpack('>II', f.read(24)[16:24]) == SIZES[mode]
            assert png.stat().st_size > 50000
        print('37 frames, 4 tools, 3 suits, down, protection, water', SIZES[mode])
    print('CREW PASS', mode)


SIZES = dict(hd=(1920,1080), narrow=(960,540), wide=(1680,720), middle=(1280,720), legacy=(1280,720))
if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('game', type=Path)
    p.add_argument('--mode', choices=['joints', *SIZES], default='joints')
    p.add_argument('--read', type=Path)
    args = p.parse_args()
    if not __debug__:
        p.error('Assertions required')
    if args.read:
        verify(args.read, args.mode)
    else:
        base = ROOT/'Generated'
        base.mkdir(exist_ok=True)
        dst = Path(tempfile.mkdtemp(prefix='crew-'+args.mode+'-',dir=base))
        print(dst, flush=True)
        opts = ['-CrewWalk','-unattended','-NoSound','-NoMessaging','-nop4','-nosplash','-NoLiveCoding',
                '-NoScreenMessages','-NoSaveConfig',f'-abslog={dst}/crew.log',f'-UserDir={dst}']
        if args.mode == 'joints':
            opts += ['-CrewCheck','-nullrhi']
        else:
            w,h = SIZES[args.mode]
            opts += ['-RenderOffscreen','-ForceRes','-windowed',f'-ResX={w}',f'-ResY={h}',
                     '-ExecCmds=t.MaxFPS 48',f'-WalkShots={dst}/Shots']
            if args.mode == 'narrow':
                opts += ['-Gentle','-WarningLevel=0']
            if args.mode == 'legacy':
                opts += ['-LegacyCrew']
        subprocess.run([args.game.resolve(strict=True), *opts], cwd=ROOT, timeout=100, check=True,
                       creationflags=subprocess.CREATE_NO_WINDOW, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)
        verify(dst, args.mode)
