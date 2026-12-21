"""Exercise Classic with independent Win64 UE processes. All endpoints are loopback."""
import argparse
import heapq
from pathlib import Path
import re
import runpy
import select
import subprocess
import threading
import time
from tempfile import mkdtemp

ROOT = Path(__file__).resolve().parents[1]
endpoint = runpy.run_path(str(ROOT / 'Tools/Test-Duel.py'))['endpoint']


class Route(threading.Thread):
    def __init__(self, server, *, impaired=True, drain=False):
        super().__init__(daemon=True)
        self.impaired = impaired
        self.drain = drain
        self.byes = 0
        self.server = server
        self.sock = endpoint()
        self.end = threading.Event()
        self.maximum = [0]*5
        self.total = self.lost = self.duplicates = self.delayed = 0
        self.lags = []
        self.offline = False
        self.failure = None

    def run(self):
        peer = None
        queue = []
        try:
            while not self.end.is_set():
                if select.select([self.sock], [], [], .002)[0]:
                    try:
                        data, addr = self.sock.recvfrom(65535)
                    except ConnectionResetError:
                        continue
                    if self.offline:
                        continue
                    if addr != self.server:
                        peer = addr
                    kind = data[28] if addr == self.server else 0
                    self.maximum[kind] = max(self.maximum[kind],len(data))
                    assert len(data) <= 1200
                    self.total += 1
                    dest = peer if addr == self.server else self.server
                    # Two final survey clients can receive their last step together
                    # with the match pause. Defer only their FInputPacket.Bye (u32 #5).
                    bye = self.drain and addr != self.server and len(data)==144 and data[16:20]==b'\1\0\0\0'
                    if bye:
                        self.byes += 1
                    if not self.impaired and not bye:
                        self.sock.sendto(data,dest)
                    elif self.impaired and self.total % 100 == 43:
                        self.lost += 1
                    else:
                        now = time.monotonic()
                        extra = .034 if self.impaired and self.total % 71 == 3 else 0.
                        self.delayed += int(extra > 0)
                        send_at = now + (.04 if self.impaired else 0.) + (.25 if bye else 0.)
                        heapq.heappush(queue, (send_at+extra,now,dest,data))
                        if self.impaired and self.total % 109 == 64:
                            self.duplicates += 1
                            heapq.heappush(queue, (send_at+.07,now,dest,data))
                while queue and time.monotonic() >= queue[0][0]:
                    _, sent, dest, data = heapq.heappop(queue)
                    self.sock.sendto(data,dest)
                    self.lags.append(time.monotonic()-sent)
        except Exception as exc:
            self.failure = exc
        finally:
            self.sock.close()


def run(args):
    with endpoint() as sock:
        host = sock.getsockname()
    base = ROOT / 'Generated'
    base.mkdir(exist_ok=True)
    folder = Path(mkdtemp(prefix='ffa-',dir=base))
    print(folder,flush=True)
    game = [str(args.game.resolve(strict=True))]
    if 'UnrealEditor' in args.game.name:
        game += [str(ROOT/'EternalArena.uproject'),'-game',
                 '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False']
    procs, routes = {}, []
    count = 2 if args.duration or args.outage else args.players

    def log(name):
        p = folder / (name+'.log')
        return p.read_text(encoding='utf-8',errors='replace') if p.exists() else ''

    def wait(name, pattern, timeout=100):
        deadline = time.monotonic()+timeout
        while not re.search(pattern,log(name)):
            if procs[name].poll() is not None or time.monotonic()>deadline:
                raise RuntimeError(f'{name} missing {pattern} in {folder}')
            time.sleep(.15 if not args.duration else .6)

    def start(name, seat=0, *flags):
        server = name=='server'
        port = host[1]
        if not server and (args.impaired or args.outage):
            link = Route(host)
            routes.append(link)
            port = link.sock.getsockname()[1]
            link.start()
        opts = ['-DuelHost' if server else '-DuelJoin',f'-DuelPort={port}',
                '-unattended','-NoMessaging','-nop4','-nosplash','-nosound','-NoLiveCoding',
                '-NoScreenMessages','-FORCELOGFLUSH',f'-abslog={folder/name}.log',
                '-ExecCmds=t.MaxFPS '+('120' if server else '60')]
        if not (args.duration or args.outage):
            opts += ['-DuelLab',f'-ArenaTrial={count}',f'-TrialId={seat}']
        elif not server:
            opts += ['-DuelProbe','-OutageTest' if args.outage else '-LongMatch']
        if not args.render or server or name not in ('c0','c1'):
            opts += ['-nullrhi']
        else:
            opts += ['-windowed','-RenderOffscreen','-ForceRes',f'-DuelShots={folder}',
                     '-ResX=960' if args.split else '-ResX=1920','-ResY=540' if args.split else '-ResY=1080']
        procs[name] = subprocess.Popen(game+opts+list(flags),cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
                                      stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT)
        if name!='ninth':
            wait(name,'DUEL ready' if server else 'DUEL connected')
        print('ready',name,flush=True)

    def finished(name,seconds=25):
        assert procs[name].wait(seconds)==0, name
        assert not re.search(r'Fatal error|: Error: |Ensure condition failed|cosmetic backlog',log(name)), name

    try:
        start('server')
        start('c0')
        if not (args.duration or args.outage):
            start('cancel',1,'-TrialCancel')
            wait('cancel','FFA done')
            wait('server',r'FFA phase=0 .*players=1')
            finished('cancel')
        start('c1',1)
        wait('server',r'FFA phase=3 .*players=2')
        if args.outage:
            wait('c1',r'FFA client .* phase=3 ')
            routes[1].offline = True
            wait('server',r'FFA phase=5 ')
            wait('c1','FFA reconnect')
            time.sleep(1.)
            routes[1].offline = False
            wait('server',r'FFA phase=6 ')
            for name in ['c0','c1','server']:
                finished(name)
            lines = log('server')
            assert 'FFA seated slot=1 id=2 phase=5 score=-1 deaths=1 wait=0' in lines
            pause = re.search(r'FFA phase=5 tick=(\d+) frame=(\d+)',lines)
            resume = re.search(r'FFA phase=6 tick=(\d+) frame=(\d+)',lines)
            assert pause[2]==resume[2]
            assert lines.count('FFA phase=3 ')==2
            assert log('c1').count('DUEL connected slot=1')==2
            print('OUTAGE PASS frame',pause[2],'paused ticks',int(resume[1])-int(pause[1]))
            return
        if args.duration:
            wait('server','FFA phase=4 ',740)
            start('late',2)
            wait('server',r'FFA seated slot=2 .*phase=4 .*wait=1')
            wait('server','FFA phase=7 ',125)
            wait('server','FFA phase=0 ',25)
            for name in procs:
                finished(name)
            events = re.findall(r'FFA phase=(\d+) tick=(\d+).*?round=(\d+) remain=(\d+).*?winners=(\d+)',log('server'))
            print(events)
            assert [int(e[0]) for e in events[:6]]==[1,2,3,4,7,0]
            assert [int(e[3]) for e in events[:6]]==[480,180,36000,5400,720,0]
            assert int(events[4][-1])==3
            assert int(events[3][1])-int(events[2][1])==35999
            assert int(events[4][1])-int(events[3][1])==5400
            assert int(events[5][1])-int(events[4][1])==720
            print('DURATION PASS')
            return
        for i in range(2,count):
            start(f'c{i}',i)
        if count==8:
            start('ninth',8)
            wait('ninth','FFA declined full')
            finished('ninth')
        wait('server','FFA stage=12 ',150)
        for i in range(1,count):
            finished(f'c{i}')
        start('back',1,'-TrialReturn')
        wait('server','FFA stage=16 ',60)
        for name in ['back','c0','server']:
            finished(name)
        verify(log, count, args)
        if routes:
            for r in routes:
                assert r.failure is None and r.is_alive()
            n = sum(r.total for r in routes)
            lost = sum(r.lost for r in routes)
            dup = sum(r.duplicates for r in routes)
            late = sum(r.delayed for r in routes)
            delays = [d for r in routes for d in r.lags]
            sizes = [max(r.maximum[k] for r in routes) for k in range(5)]
            print('WIRE packets',n,'lost',lost,'duplicates',dup,'delayed',late,
                  'mean ms',round(1000*sum(delays)/len(delays),2),'bytes',sizes)
            assert .009<lost/n<.011 and min(delays)>=.04 and dup and late
            assert max(sizes)<=1200 and sizes[1]>0 and sizes[2]>=1000
        print('CLASSIC PASS',count)
    finally:
        for r in routes:
            r.end.set()
            r.join(2)
        for proc in procs.values():
            if proc.poll() is None:
                proc.terminate()
                proc.wait(15)


def verify(log,count,args):
    server = log('server')
    assert server.count('FFA verified ')==8 and 'DUEL validation passed=1' in server
    assert float(re.search(r'FFA spawn minimum=([\d.]+)',server)[1])>=200
    assert 'FFA locked score=25 deaths=1' in server
    if args.render:
        assert f'FFA models={count-1}' in log('c0')
    assert 'FFA capacity rows=16 bolts=128 zones=16' in server
    assert f'FFA live clean={count} expected={count}' in server
    assert 'FFA pause score=7 deaths=1' in server
    assert 'FFA resume frozen=1 score=7 deaths=1 hp=100 owned=1' in server
    assert 'FFA stage=16 ' in server and 'DUEL idle shutdown' in server
    assert server.count('FFA reject full')>0 if count==8 else 'FFA reject full' not in server
    assert len(re.findall(r'FFA seated slot=\d id=\d+ phase=3 score=0 deaths=0 wait=0',server))==count-2
    assert len(re.findall('bolt stage=2 kind=12 ',server))==6*count
    peak = int(re.search('FFA overlap peak=(\\d+)',server)[1])
    assert peak>3*count,peak
    print('peak',peak,'projectiles')
    assert max(map(int,re.findall('payload type=\\d bytes=(\\d+)',server)))<=1200
    for i in range(count):
        client = log(f'c{i}')
        assert f'FFA received bolts=128 zones=16 n={count}' in client
        assert 'FFA done' in client
        winners=re.findall(r'FFA client .* phase=7 .*winners=(\d+)',client)
        assert winners[:4]==['1','3','1','2'],(i,winners)
        assert 'phase=4 ' in client and 'phase=2 ' in client
        if not i:
            assert winners[4:]==['0'] and 'phase=5 ' in client and 'phase=6 ' in client
    assert 'score=7 deaths=1' in log('back')
    samples = [float(t) for t in re.findall(r'FFA sample ping=([\d.]+)',server)]
    assert len(samples)==count,samples
    print('RTT min/avg/max',min(samples),round(sum(samples)/len(samples),1),max(samples))
    assert min(samples)>=80 if args.impaired else sum(samples)/len(samples)<60


if __name__=='__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('game',type=Path)
    parser.add_argument('--players',type=int,choices=[4,8],default=4)
    for name in ['render','split','impaired','duration','outage']:
        parser.add_argument('--'+name,action='store_true')
    if not __debug__:
        raise RuntimeError('Assertions must be enabled')
    run(parser.parse_args())
