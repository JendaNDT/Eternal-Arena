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
        # Flushing every engine log line can delay the Win64 rejoin past
        # W2's 20 s restoration. Keep the generation check on the real server.
        if args.render and not args.solo and not args.normal:
            options.remove('-FORCELOGFLUSH')
        if args.audio and not server:
            options.remove('-NoSound')
            options+=['-SoundCheck','-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0']
        if args.solo:
            if not server:
                options += ['-DuelProbe','-DuelWalk']
        elif not args.normal:
            options.append('-DuelLab')
        else:
            options.append('-DuelRoom')
            if not server:
                options.append('-DuelProbe')
        if server or not (args.render or args.normal):
            options.append('-nullrhi')
        else:
            options += ['-windowed', '-RenderOffscreen', '-ForceRes', '-ResX=960' if args.split else '-ResX=1920', '-ResY=540' if args.split else '-ResY=1080']
            # At 1080p with simulated lag the observer's synchronous PNG at age 50
            # can block sampling of the following apex. Keep both renderers, the
            # movement checks and client A's captures. Record B in a direct run.
            timing_observer = (name == 'b' and args.impaired and args.render and
                               not args.split and not args.normal and not args.both_shots)
            if timing_observer and not args.no_shots:
                print('Full HD lag trial: B renders without PNG writes during measurement', flush=True)
            if not args.no_shots and not timing_observer:
                options.append(f'-DuelShots={folder}')
        child_env = env.copy()
        if name == 'wrong':
            child_env['EA_DUEL_ROOM'] = '000000000001'
            options.append('-nullrhi')
        procs[name] = subprocess.Popen(launch + options, cwd=ROOT, env=child_env, creationflags=subprocess.CREATE_NO_WINDOW,
                                      stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)

    def contents(name):
        path = folder / (name + '.log')
        return path.read_text(encoding='utf-8', errors='replace') if path.exists() else ''

    def wait(name, pattern, seconds=200):
        deadline = time.monotonic() + seconds
        while not re.search(pattern, contents(name)):
            if procs[name].poll() is not None or time.monotonic() > deadline:
                raise RuntimeError(f'{name} missing {pattern}, inspect {folder}')
            time.sleep(.08)

    try:
        start('server', host[1])
        wait('server', 'DUEL ready')
        if args.solo:
            start('solo', host[1])
            wait('solo', 'DUEL solo done', 60)
            assert procs['solo'].wait(20) == 0 and procs['server'].wait(30) == 0
            log = contents('solo')
            assert 'lab=0' in contents('server') and 'DUEL join slot=1' not in contents('server')
            assert re.search(r'DUEL solo start=S\d+ target=W\d mask=1 armor=0', log)
            gain = re.search(r'DUEL solo take site=W\d weapon=(\d) stock=(\d+) active=0 other=0', log)
            used = re.search(r'DUEL solo done weapon=(\d) stock=(\d+) ack=(\d+)', log)
            assert gain and used and gain[1] == used[1] and int(used[3]) > 0
            assert int(gain[2]) == (0, 8, 10, 5)[int(gain[1])] == int(used[2])+3
            assert not re.search('Fatal error|: Error: |Ensure condition failed', log + contents('server'))
            print(gain[0], used[0], 'SOLO PASS')
            return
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
            values = re.search(r'DUEL input help=1 weapon=0 speed=([\d.]+) z=([\d.]+) practice=0', log)
            assert values and all(float(v) > 0 for v in values.groups()), 'W/space/H/2/9'
            assert 'DUEL primary ammo=0 help=0' in log, 'primary'
            assert 'DUEL normal ammo=0 weapon=0' in log, 'secondary, numpad'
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
    assert re.search(r'DUEL spawn slot=1 S\d+ life=\d+ hp=100 ammo=0 shield=0.9', server)
    assert 'DUEL life slot=1 id=9 hp=100 ammo=0' in second
    assert len(re.findall(r'event stage=3 t=\d+ kind=7 from=0 to=1 amount=14', server)) == 8
    assert len(re.findall(r'event stage=3 t=\d+ kind=8 ', server)) == 1
    assert len(re.findall(r'event stage=4 t=\d+ kind=5 ', server)) == 1
    assert 'from=1 to=0 amount=38' in server
    assert len(re.findall(r'event stage=5 t=\d+ kind=7 ', server)) == 1
    assert 'from=0 to=1 amount=76' in server and 'from=0 to=1 amount=26' in server
    assert 'from=0 to=1 amount=18' in server and float(results['7'].split(' b=')[1].split(',')[0]) > 1190
    assert re.search(r'splash stage=8 victim=1 cm=1[\d.]+ blocked=1', server)
    assert 'from=1 to=1 amount=30' in server
    assert re.search(r'event stage=11 t=\d+ kind=0 ', server) and 'ammo=0,0' in results['12']
    waves = [int(t) for t in re.findall(r'event stage=12 t=(\d+) kind=3 ', server)]
    assert len(waves) == 4 and all(b-a >= 57 for a, b in zip(waves, waves[1:])), waves
    assert 'DUEL fresh hud=1' in first, 'stale ammo prompt after a new life'
    assert 'DUEL protected hp=100 shooter_safe=0 target_safe=1' in server
    assert len(re.findall(r'event stage=13 t=\d+ kind=0 ', server)) == 2
    assert 'live_hit=0 past_hit=1' in server, 'moving hitscan must actually require rewind'
    # Extended arsenal checks rely on server hit records, not just locally predicted ammo.
    assert len(results) == 35
    for i, hp in enumerate(['100,50', '20,100', '100,30', '60,100', '100,60', '100,100', '100,100'], 14):
        assert results[str(i)].startswith('hp=' + hp + ' '), (i, results[str(i)])
    assert server.count('absorbed stage=14 raw=99 plate=49 hp=50 armor=26') == 1
    assert server.count('absorbed stage=15 raw=35') == 2
    assert len(re.findall(r'event stage=15 t=\d+ kind=7 from=1 to=0 amount=35', server)) == 3
    assert re.findall(r'bolt stage=15 kind=12 offset=(-?\d+) speed=1600 ticks=72', server) == ['-8','0','8']
    assert 'bolt stage=17 kind=14 offset=0 speed=4000 ticks=60' in server
    assert 'anchor stage=17' not in server
    assert server.count('bolt-expired stage=20 kind=12') == 3 and 'bolt-expired stage=20 kind=14' in server
    assert len(re.findall(r'event stage=18 t=\d+ kind=7 from=0 to=1 amount=40', server)) == 1
    cross = [int(x) for x in re.findall(r'DUEL crossing age=\d+ distance=(\d+) hp=60', server)]
    assert len(cross) == 3 and cross[0] <= 250 < cross[1] and cross[2] <= 250, cross
    for stage in (18, 19):
        zones = re.findall(fr'anchor stage={stage} frame=(\d+) replacing=(\d)', server)
        assert [int(r) for _, r in zones] == ([0] if stage == 18 else [0,1]), zones
        expire = re.findall(fr'expire stage={stage} frame=(\d+)', server)
        assert expire == [str(int(zones[-1][0])+84)]
    assert 'site=W3 slot=0' in server and 'armor=25 mask=11 ammo=6,0,5 weapon=1 safe=0' in server
    assert 'DUEL start stage=3 armor=0 mask=15' in server
    assert 'DUEL restored=16' in server
    takes = re.findall(r'DUEL take stage=(\d+) site=(\w+) slot=(\d) frame=(\d+) gen=(\d+) next=(\d+) (.+)', server)
    circuit = [t for t in takes if 21 <= int(t[0]) <= 29]
    assert len(circuit) == 16 and len({t[1] for t in circuit}) == 16
    for stage, site, slot, frame, gen, ready, reward in circuit:
        seconds = 30 if site == 'B1' else {'W':20, 'M':12, 'H':15, 'B':20}[site[0]]
        assert int(ready)-int(frame) == seconds*60 and int(gen) == 1
        assert 'weapon=0 safe=0' in reward, reward
        assert f'DUEL restore site={site} frame={ready} gen=2' in server
    assert not any(int(t[0]) in (30,31,34) for t in takes)
    gains = {t[1]: t[6] for t in circuit}
    for site, part in {'W1':'mask=3 ammo=8,0,0','W2':'mask=3 ammo=8,0,0',
                       'W3':'mask=9 ammo=0,0,5','W4':'mask=5 ammo=0,10,0','W5':'mask=5 ammo=0,10,0',
                       'M1':'ammo=12,15,7','M2':'ammo=0,15,0','M3':'ammo=16,20,10','M4':'ammo=12,0,0',
                       'H1':'hp=65','H2':'hp=100','H3':'hp=55','H4':'hp=55',
                       'B1':'armor=50','B2':'armor=75','B3':'armor=25'}.items():
        assert part in gains[site], (site, gains[site])
    assert len([t for t in circuit if t[0]=='21']) == 1  # both clients on W1
    for site, stock in [('W3','0,0,7'), ('W2','12,0,0'), ('W4','0,15,0')]:
        assert any(t[1]==site and t[4]=='2' and 'ammo='+stock+' ' in t[6] for t in takes)
    below = re.search(r'DUEL below W3 ready=1 mask=1 xy=([\d.]+) z=96.4', server)
    assert below and float(below[1]) <= 85 and ',896.40' in results['32'].split(' b=')[0]
    assert 'take stage=32 site=W3 slot=0' in server
    assert 'DUEL sync stage=37 w2=1 gen=2 mask=1 armor=0' in logs['rejoin']
    assert 'DUEL sync stage=36 w2=1 gen=2' in second
    if args.render:  # NullRHI skips the presentation layer including proximity sounds.
        assert 'warning site=B1' in first and 'warning site=W2' in second
    for client in (first,second):
        assert all(0 < int(t) <= 60 for t in re.findall(r'warning site=\w+ left=(\d+)', client))
    authoritative=[tuple(map(int,m)) for m in re.findall(
        r'DUEL event stage=\d+ t=\d+ kind=(\d+) from=(\d+) to=(\d+) amount=(\d+)',server)]
    for slot,client in enumerate((first,second)):
        fx=[tuple(map(int,m)) for m in re.findall(
            r'GEAR accepted id=(\d+) kind=(\d+) owner=(\d+) life=(\d+) seq=(\d+)',client)]
        ids=[f[0] for f in fx]
        assert ids and ids==sorted(set(ids)), 'repeated or unordered effect'
        assert [(k,o) for _,k,o,_,_ in fx]==[(k,o) for k,o,_,_ in authoritative], 'effect stream mismatch'
        modes={f[1] for f in fx}
        assert {0,1,2,3,4,5,6,7,8,11,12,13,14,15,16,17}<=modes, modes
        impulses=[tuple(map(int,m)) for m in re.findall(
            r'GEAR impulse life=(\d+) seq=(\d+) mode=(\d+)',client)]
        assert impulses and len(impulses)==len(set(impulses)), 'repeated local shot'
        discharges=[(life,seq,kind) for _,kind,owner,life,seq in fx
                    if owner==slot and kind in (0,1,2,3,4,11,12,13,14)]
        assert set(discharges)<=set(impulses)
        if args.audio:
            voices=re.findall(r'SOUND event=(\d+) world=(\d)',client)
            for mode,voice in ((0,7),(1,8),(2,9),(3,10),(4,2),(11,16),(12,17),(13,18),(14,19)):
                assert voices.count((str(voice),'0'))==sum(v[-1]==mode for v in impulses)
                assert voices.count((str(voice),'1'))==sum(k==mode and who!=slot for _,k,who,_,_ in fx)
            assert voices.count(('11','0'))==sum(k==7 and owner==slot and victim!=slot for k,owner,victim,_ in authoritative)
            assert voices.count(('12','0'))==sum(k==7 and victim==slot for k,_,victim,_ in authoritative)
            assert voices.count(('41','1'))==sum(k==10 and amount==12 for k,_,_,amount in authoritative)
            assert voices.count(('40','1'))==sum(k==5 for _,k,*_ in fx)
            assert 'clipped=0' in client and 'SOUND checks=10 errors=0' in client
        print('Presentation',slot,len(ids),'unique events,',len(impulses),'unique pulls,',
              len(discharges),'confirmed, audio',args.audio)
    choices = [(int(w), int(a)) for w,a in re.findall(r'select step=\d+ wanted=(\d+) active=(\d+)', first)]
    assert choices == [(w,w) for w in [1,2,3,0,3,0,2,3,1,0,1]], choices
    print('ARSENAL PASS: 35 scenarios, 16 restores, zone crossing cm', cross)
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
    parser.add_argument('--audio', action='store_true',help='Check the stereo game bus against accepted network effects')
    parser.add_argument('--split', action='store_true')
    capture = parser.add_mutually_exclusive_group()
    capture.add_argument('--no-shots', action='store_true',
                         help='Render normally but skip all synchronous PNG captures')
    capture.add_argument('--both-shots', action='store_true',
                         help='Also save PNG on observer B in the 1080p lag trial (may stall sampling)')
    parser.add_argument('--solo', action='store_true')
    parser.add_argument('--normal', action='store_true')
    parser.add_argument('--impaired', action='store_true')
    if not __debug__:
        raise RuntimeError('Test assertions require Python without -O')
    options=parser.parse_args()
    if options.audio and (not options.render or options.solo or options.normal):
        parser.error('--audio requires --render and the full arsenal trial')
    run(options)
