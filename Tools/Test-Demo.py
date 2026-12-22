"""Verify the actual Win64 Shipping frontend and ordinary loopback games, silently."""
import argparse
import re
import socket
import struct
import subprocess as sp
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ['-NoSound', '-unattended', '-RenderOffscreen', '-NoSaveConfig', '-NoMessaging',
         '-windowed', '-ForceRes', '-nosplash', '-NoScreenMessages', '-NoLiveCoding']
SEED = b'[Priliv]\nWindow=2\nGentle=1\nWarning=0\nFov=95\n'


def require(ok, value):
    if not ok:
        raise ValueError(value)


def screen(path, size):
    with path.open('rb') as f:
        header = f.read(24)
    require(header[:8] == b'\x89PNG\r\n\x1a\n' and path.stat().st_size > 10000 and
            struct.unpack('>II', header[16:24]) == size, path)


def reports(saved, size, mode):
    files = sorted((saved / "Hlaseni").glob("*.txt"))
    require(len(files) == 4, files)
    data = [p.read_text(encoding="utf-8-sig") for p in files]
    for name in ['07-Hlaseni','08-Namet','09-Voda','10-Classic']:
        screen(saved / (name+'.png'), size)
    for t in data:
        require(t.startswith('Eternal Arena / Příliv 0.7 O / Windows x64\n'), t)
        require(not re.search(r'(?i)\\|@|https?:|\d{10}|127\.0|192\.168|ticket|nonce|profil A|SECRET', t), t)
        require(len(t) < 510, 'unexpected extra metadata')
    home, = (x for x in data if 'Hlavní nabídka' in x)
    require('Plynulost\nVýskyt: Občas' in home and 'bez zvuku' in home and 'p95' not in home, home)
    idea, = (x for x in data if 'Trénink' in x)
    require('Námět' in idea and 'Výskyt:' not in idea and 'Co bych změnil' in idea, idea)
    require(all(x not in idea for x in ('D3D', 'bez zvuku', 'p95', 'ms', '×')), idea)
    tide, = (x for x in data if 'Týmy' in x)
    require('Hratelnost\nVýskyt: Vždy' in tide and 'příliv' in tide and 'hráči 1, boti 3' in tide, tide)
    classic, = (x for x in data if 'Classic' in x)
    require('Připojení' in classic and 'sucho' in classic and 'hráči 1, boti 7' in classic, classic)
    for t in (home,tide,classic):
        require(f'{size[0]} × {size[1]}' in t and 'Jak chybu vyvolat' in t, t)
    require('Mapa XYZ' not in home and all('Mapa XYZ (m)' in t for t in (idea,tide,classic)), data)
    for t in (tide,classic):
        require(re.search(r'\d+ snímků / p95 [0-9.]+ ms / max [0-9.]+ ms',t), t)
    print('FEEDBACK PASS', mode, len(files), flush=True)


def verify(demo, mode, backend, size, feedback=False, blocked=False):
    demo = demo.resolve(strict=True)
    require((demo.parent / 'EternalArena/Binaries/Win64/EternalArena-Win64-Shipping.exe').is_file(),
            'Need Shipping layout')
    folder = ROOT / 'Generated'
    folder.mkdir(exist_ok=True)
    tmp = Path(tempfile.mkdtemp(prefix='demo-' + mode + '-', dir=folder))
    print(tmp, flush=True)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1', 0))
        port = sock.getsockname()[1]
    command = 'Kontrola-PC' if backend == '11' else 'Kontrola-DX12'
    if mode != 'probe':
        command = 'Zkouska-dema'
    line, = [s for s in (demo.parent / (command + '.cmd')).read_text().splitlines()
             if s.startswith('"EternalArena.exe" ')]
    defaults = line.split()[1:]
    require('-NoSound' in defaults and '-NoSaveConfig' in defaults, 'launcher must be silent and temporary')
    require(('-PrilivCheck' if mode == 'probe' else '-PrilivDemo') in defaults, line)
    width, height = size
    flags = list(FLAGS)
    for x in defaults:
        if x not in flags and not x.startswith(('-ResX=', '-ResY=', '-d3d', '-UserDir=')):
            flags.append(x)
    flags += [f'-d3d{backend}', f'-ResX={width}', f'-ResY={height}', f'-DemoPort={port}', '-DemoFrames']
    processes = []

    def launch(role, extra):
        seat = tmp / ('Čistý profil ' + role)
        saved = seat / 'Saved'
        saved.mkdir(parents=True)
        (saved / 'Priliv-player.ini').write_bytes(SEED)
        if blocked and role == 'A':
            # A pre-existing file blocks creation of the report folder in
            # this disposable profile. No system permissions are changed.
            (saved / 'Hlaseni').write_bytes(b'preserve-me')
        proc = sp.Popen([demo, *flags, f'-UserDir={seat}', *extra], cwd=demo.parent,
                        creationflags=sp.CREATE_NO_WINDOW, stdout=sp.DEVNULL, stderr=sp.STDOUT)
        processes.append(proc)
        return proc, saved

    def completed(proc, path, limit):
        require(proc.wait(timeout=limit) == 0, (path, proc.returncode))
        require((path / 'Priliv-player.ini').read_bytes() == SEED, 'changed player configuration')
        require(not (path / 'Crashes').exists(), 'unexpected crash report')

    try:
        extra = ['-DemoPair'] if mode == 'pair' else []
        if mode == 'solo':
            # Development-only switches must not override the Shipping frontend.
            extra += ['-ArenaInput', '-ArenaTest', '-ArenaBench=1', '-ArenaPhoto=7', '-MenuCheck']
        if feedback and mode != 'probe':
            extra += ['-DemoFeedback', '-PrivateTest=SECRET']
        player, saved = launch('A', extra)
        if mode == 'probe':
            completed(player, saved, 90)
            text = (saved / 'Kontrola-PC.txt').read_text(encoding='utf-8-sig')
            require(f'PCPROBE api=D3D{backend} res={width}x{height} valid=1' in text, text)
            screen(saved / 'Kontrola-PC.png', size)
            print(text.splitlines()[1])
            return
        note = saved / 'Priliv-demo.txt'
        if mode == 'pair':
            until = time.monotonic() + 40
            while not note.exists() or 'LOCAL' not in note.read_text(encoding='utf-8-sig', errors='replace'):
                require(player.poll() is None and time.monotonic() < until, 'local game did not start')
                time.sleep(.15)
            partner, other = launch('B', ['-DemoPartner'])
            completed(partner, other, 50)
            status = (other / 'Priliv-peer.txt').read_text(encoding='utf-8-sig')
            require('PAIR 5\nPASS GUEST' in status and 'audio=off' in status, status)
            screen(other / '03-Druhy-klient.png', size)
        completed(player, saved, 155)
        result = note.read_text(encoding='utf-8-sig')
        if blocked:
            require(result.count('REPORT FAIL') == 4 and 'REPORT SAVED' not in result, result)
            require((saved/'Hlaseni').read_bytes() == b'preserve-me', 'overwrote a file')
            for name in ['07-Hlaseni','08-Namet','09-Voda','10-Classic']:
                screen(saved / (name+'.png'), size)
            result=result.replace('REPORT FAIL\n','')
            print('BLOCKED PATH PASS', flush=True)
        elif feedback:
            require(result.count('REPORT SAVED') == 4 and 'REPORT FAIL' not in result, result)
            reports(saved, size, mode)
            result=result.replace('REPORT SAVED\n','')
        else:
            require(not (saved/'Hlaseni').exists(), 'unexpected report')
        require(f'Shipping D3D{backend} {width}x{height} audio=off map=L_Priliv' in result, result)
        require('MENU\nTRAINING\nLOCAL\n' in result and ('PAIR 5' in result) == (mode == 'pair'), result)
        event = re.search(r'ALARM (\d+)\nHIGH (\d+)\nTDM 4\nCLASSIC 8\nPASS MENU\n$', result)
        require(event and 3300 <= int(event[1]) < 3600 and 4200 <= int(event[2]) < 6600, result)
        images = sorted(saved.glob('0[1-6]-*.png'))
        require([p.name[:2] for p in images] == ['01','02','03','04','05','06'], images)
        for img in images:
            screen(img, size)
        print(result.strip(), flush=True)
    finally:
        for proc in processes:
            if proc.poll() is None:
                # Close only our bootstrap and its own game process if the timeout fired.
                sp.run(['taskkill.exe', '/PID', str(proc.pid), '/T', '/F'],
                       creationflags=sp.CREATE_NO_WINDOW, stdout=sp.DEVNULL, stderr=sp.DEVNULL)
                proc.wait(timeout=10)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path)
    parser.add_argument('mode', choices=['solo', 'pair', 'probe'])
    parser.add_argument('--api', choices=['11', '12'], default='11')
    parser.add_argument('--size', default=None)
    parser.add_argument('--feedback', action='store_true', help='Test the local report, without a browser or clipboard')
    parser.add_argument('--blocked', action='store_true', help='Simulate an unavailable output path in a temporary profile')
    args = parser.parse_args()
    if args.mode == 'probe' and (args.feedback or args.blocked):
        parser.error('Report checks require a game, use solo or pair.')
    res = tuple(map(int, (args.size or ('1920x1080' if args.mode == 'probe' else '1280x720')).split('x')))
    verify(args.game, args.mode, args.api, res, args.feedback or args.blocked, args.blocked)
