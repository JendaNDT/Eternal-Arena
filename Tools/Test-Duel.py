"""Launch real UE game processes on loopback. Standard library only, Win64."""
import argparse
import heapq
import re
import os
import secrets
import select
import socket
import subprocess
import threading
import time
from pathlib import Path
from tempfile import mkdtemp

ROOT = Path(__file__).resolve().parents[1]
LOOP = '127.0.0.1'


def endpoint():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((LOOP, 0))
    return sock


class Link(threading.Thread):
    """Separate queues and counters in each direction, delay measured on send."""
    def __init__(self, server):
        super().__init__(daemon=True)
        self.server = server
        self.sock = endpoint()
        self.port = self.sock.getsockname()[1]
        self.count = [0, 0]
        self.drop = [0, 0]
        self.delay = []
        self.end = threading.Event()

    def run(self):
        client, queue = None, []
        while not self.end.is_set():
            if select.select([self.sock], [], [], .002)[0]:
                try:
                    data, peer = self.sock.recvfrom(4096)
                except ConnectionResetError:  # last snapshot arrived after the client exited
                    continue
                back = peer == self.server
                if not back:
                    client = peer
                self.count[back] += 1
                if self.count[back] % 100 == (47 if back else 22):
                    self.drop[back] += 1
                else:
                    heapq.heappush(queue, (time.monotonic(), client if back else self.server, data))
            while queue and time.monotonic() - queue[0][0] >= .04:
                start, dest, data = heapq.heappop(queue)
                self.sock.sendto(data, dest)
                self.delay.append(time.monotonic() - start)
        self.sock.close()


def run(args):
    folder = ROOT / 'Generated'
    folder.mkdir(exist_ok=True)
    folder = Path(mkdtemp(prefix='duel-', dir=folder))
    print(folder, flush=True)
    with endpoint() as sock:
        host = sock.getsockname()
    links, procs = [], {}
    launch = [str(args.game.resolve(strict=True))]
    if 'UnrealEditor' in args.game.name:
        launch += [str(ROOT / 'EternalArena.uproject'), '-game',
                   '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False']

    env = os.environ.copy()
    if args.normal:
        env['EA_DUEL_ROOM'] = str(secrets.randbelow(900000000000) + 100000000000)

    def start(name, port):
        server = name == 'server'
        options = ['-DuelHost' if server else '-DuelJoin', f'-DuelPort={port}',
                   '-unattended', '-NoLiveCoding', '-nosplash', '-nop4', '-NoScreenMessages',
                   '-NoSound', '-FORCELOGFLUSH', '-NoMessaging', f'-abslog={folder / name}.log',
                   '-ExecCmds=t.MaxFPS ' + ('120' if server else '60')]
        if not args.normal:
            options.append('-DuelLab')
        else:
            options.append('-DuelRoom')
            if not server:
                options.append('-DuelProbe')
        if server or not (args.render or args.normal):
            options.append('-nullrhi')
        else:
            options += ['-windowed', '-RenderOffscreen', '-ForceRes', '-ResX=1600', '-ResY=900',
                        f'-DuelShots={folder}']
        child_env = env.copy()
        if name == 'wrong':
            child_env['EA_DUEL_ROOM'] = '000000000001'
            options.append('-nullrhi')
        procs[name] = subprocess.Popen(launch + options, cwd=ROOT, env=child_env, creationflags=subprocess.CREATE_NO_WINDOW,
                                      stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)

    def contents(name):
        path = folder / (name + '.log')
        return path.read_text(encoding='utf-8', errors='replace') if path.exists() else ''

    def wait(name, pattern, seconds=75):
        deadline = time.monotonic() + seconds
        while not re.search(pattern, contents(name)):
            if procs[name].poll() is not None or time.monotonic() > deadline:
                raise RuntimeError(f'{name} missing {pattern}, inspect {folder}')
            time.sleep(.08)

    try:
        start('server', host[1])
        wait('server', 'DUEL ready')
        if args.normal:
            start('wrong', host[1])
            wait('wrong', 'DUEL probe no handshake')
            assert procs['wrong'].wait(20) == 0
            assert 'DUEL join' not in contents('server')
        for name in ['a', 'b']:
            if args.impaired:
                link = Link(host)
                links.append(link)
                link.start()
            start(name, links[-1].port if args.impaired else host[1])
            wait(name, 'DUEL connected')
            if name == 'a' and not args.normal:
                time.sleep(.45)
        wait('b', 'DUEL normal' if args.normal else 'DUEL finished')
        assert procs['b'].wait(25) == 0
        if not args.normal:
            wait('server', 'DUEL leave slot=1')
            start('rejoin', host[1])
            wait('rejoin', 'DUEL finished')
            assert procs['rejoin'].wait(25) == 0
        wait('a', 'DUEL normal' if args.normal else 'DUEL finished')
        assert procs['a'].wait(25) == 0
        assert procs['server'].wait(30) == 0
        logs = {name: contents(name) for name in procs}
        for name, log in logs.items():
            assert not re.search('Fatal error|: Error: |Ensure condition failed', log), name
            for line in log.splitlines():
                if 'DUEL ' in line and 'settle' not in line:
                    print(name, line.split('DUEL ')[-1])
        for link in links:
            print('proxy packets', link.count, 'dropped', link.drop, 'mean ms', round(1000*sum(link.delay)/len(link.delay), 2))
            assert link.is_alive() and all(link.drop) and min(link.delay) >= .04
            for lost, count in zip(link.drop, link.count):
                assert .009 <= lost / count <= .011
        verify(logs, args)
        print('DUEL PASS')
    finally:
        for link in links:
            link.end.set()
            link.join(2)
        for child in procs.values():
            if child.poll() is None:
                child.terminate()
                child.wait(10)


def verify(logs, args):
    server, first, second = logs['server'], logs['a'], logs['b']
    assert 'DUEL join slot=1' in server and 'DUEL idle shutdown' in server
    assert 'DUEL leave slot=0' in server and 'DUEL leave slot=1' in server
    if args.normal:
        for log in (first, second):
            values = re.search(r'DUEL input help=1 weapon=1 speed=([\d.]+) z=([\d.]+) practice=0', log)
            assert values and all(float(v) > 0 for v in values.groups()), 'W/space/H/2/9'
            assert 'DUEL primary ammo=7 help=0' in log, 'primary'
            assert 'DUEL normal ammo=5 weapon=0' in log, 'secondary, numpad'
        return
    assert 'DUEL validation passed=1' in server
    results = dict(re.findall(r'DUEL result stage=(\d+) (.+)', server))
    expected = ['100,100', '92,100', '100,100', '62,100', '100,24', '100,74',
                '100,82', '96,100', '100,70', '100,86', '100,100', '100,100', '100,86']
    for i, hp in enumerate(expected, 1):
        assert results[str(i)].startswith('hp=' + hp + ' '), (i, results[str(i)])
    observed = dict((int(n), (float(h), float(x))) for n, h, x in re.findall(
        r'observed slot=1 stage=(\d+) apex=([\d.]+) travel=([\d.]+)', second))
    assert 119 < observed[1][0] < 124 and observed[1][1] > 700, observed
    assert 520 < observed[2][0] < 528 and observed[2][1] > 950, observed
    assert 'ammo=6,8' in results['2'] and ',2800.00,896.40' in results['2']
    assert 'DUEL correction cm=25.' in first and 'settle slot=0 cm=0.000' in first
    assert 'settle slot=1 cm=0.000 other_yaw=125.0' in second
    assert 'score=1,0' in results['3'] and 'DUEL shield blocked=1 hp=100' in server
    assert int(results['3'].split('stale=')[1]) > 0
    assert re.search(r'DUEL spawn slot=1 S\d+ life=\d+ hp=100 ammo=8 shield=0.9', server)
    assert 'DUEL life slot=1 id=9 hp=100 ammo=8' in second
    assert len(re.findall(r'event stage=3 t=\d+ kind=7 from=0 to=1 amount=14', server)) == 8
    assert len(re.findall(r'event stage=3 t=\d+ kind=8 ', server)) == 1
    assert len(re.findall(r'event stage=4 t=\d+ kind=5 ', server)) == 1
    assert 'from=1 to=0 amount=38' in server
    assert len(re.findall(r'event stage=5 t=\d+ kind=7 ', server)) == 1
    assert 'from=0 to=1 amount=76' in server and 'from=0 to=1 amount=26' in server
    assert 'from=0 to=1 amount=18' in server and float(results['7'].split(' b=')[1].split(',')[0]) > 1190
    assert re.search(r'splash stage=8 victim=1 cm=1[\d.]+ blocked=1', server)
    assert 'from=1 to=1 amount=30' in server
    assert re.search(r'event stage=11 t=\d+ kind=0 ', server) and 'ammo=0,8' in results['12']
    waves = [int(t) for t in re.findall(r'event stage=12 t=(\d+) kind=3 ', server)]
    assert len(waves) == 4 and all(b-a >= 57 for a, b in zip(waves, waves[1:])), waves
    assert 'DUEL fresh hud=1' in first, 'stale ammo prompt after a new life'
    assert 'DUEL protected hp=100 shooter_safe=0 target_safe=1' in server
    assert len(re.findall(r'event stage=13 t=\d+ kind=0 ', server)) == 2
    assert 'live_hit=0 past_hit=1' in server, 'moving hitscan must actually require rewind'
    assert server.count('DUEL join slot=1') == 2 and 'DUEL connected slot=1' in logs['rejoin']
    rtt = [float(t) for result in results.values() for t in result.split('ping=')[1].split()[0].split(',')]
    print('RTT min/avg/max ms', min(rtt), round(sum(rtt)/len(rtt), 1), max(rtt))
    if args.impaired:
        assert min(rtt) >= 80 and max(rtt) < 220
    else:
        assert sum(rtt)/len(rtt) < 60


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('game', type=Path)
    parser.add_argument('--render', action='store_true')
    parser.add_argument('--normal', action='store_true')
    parser.add_argument('--impaired', action='store_true')
    if not __debug__:
        raise RuntimeError('Test assertions require Python without -O')
    run(parser.parse_args())
