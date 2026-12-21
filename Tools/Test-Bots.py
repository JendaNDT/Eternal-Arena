"""Win64 UE tests on loopback. No client can write game state."""
from pathlib import Path
import argparse
import collections
from datetime import datetime
import math
import re
import runpy
import subprocess
import tempfile
import time

ROOT=Path(__file__).resolve().parents[1]
support=runpy.run_path(str(ROOT/'Tools/Test-Classic.py'))
Route, endpoint=support['Route'], support['endpoint']


def run(args):
    with endpoint() as sock:
        host=sock.getsockname()
    folder=ROOT/'Generated'
    folder.mkdir(exist_ok=True)
    folder=Path(tempfile.mkdtemp(prefix='bots-',dir=folder))
    print(folder,flush=True)
    game=[str(args.game.resolve(strict=True))]
    if 'UnrealEditor' in args.game.name:
        game += [str(ROOT/'EternalArena.uproject'),'-game',
                 '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False']
    procs, routes={},[]

    def log(name):
        p=folder/(name+'.log')
        return p.read_text(encoding='utf-8',errors='replace') if p.exists() else ''

    def wait(name,pattern,limit=60):
        deadline=time.monotonic()+limit
        while not re.search(pattern,log(name)):
            if procs[name].poll() is not None or time.monotonic()>deadline:
                raise RuntimeError(f'{name} missing {pattern} in {folder}')
            time.sleep(.15)

    def start(name,slot=0,frames=0):
        server=name=='server'
        port=host[1]
        if not server and args.impaired:
            link=Route(host)
            routes.append(link)
            port=link.sock.getsockname()[1]
            link.start()
        options=['-unattended','-NoMessaging','-nop4','-nosplash','-nosound','-NoLiveCoding',
                 '-NoScreenMessages','-NoSaveConfig',f'-abslog={folder/name}.log',
                 f'-DuelPort={port}','-ExecCmds=t.MaxFPS '+('120' if server else '60')]
        # Let UE buffer the per-step trace. finish() waits for the full file on exit.
        if server:
            options+=['-DuelHost',f'-Bots={args.bots}',f'-BotLevel={args.level}','-BotTrace']
            if args.cycle:
                options+=['-TideCycle']
            if args.dry:
                options+=['-DryMetrics']
            if args.teams:
                options+=['-TeamPlay']
            if args.endurance:
                options+=['-BotEndurance']
            if args.exercise:
                options+=['-BotExercise']
                if args.balance_seed:
                    options+=[f'-BalanceSeed={args.balance_seed}']
                    if args.reference_rank:
                        options+=['-ReferenceRank']
        else:
            options+=['-DuelJoin','-DuelProbe',f'-BotProbe={frames}',f'-BotObserver={slot}']
        if server or not args.render or slot>1:
            options+=['-nullrhi']
        else:
            options+=['-windowed','-RenderOffscreen','-ForceRes',f'-DuelShots={folder}',
                      '-ResX=960' if args.split else '-ResX=1920','-ResY=540' if args.split else '-ResY=1080']
        if name=='c0' and getattr(args,'audio',False):
            options.remove('-nosound')
            options+=['-SoundStats','-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0']
        if name=='c0' and getattr(args,'profile',False):
            options=[x for x in options if not x.startswith(('-ExecCmds=','-DuelShots='))]
            options+=[f'-ExecCmds=t.MaxFPS {args.profile_cap},r.Vsync 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0',
                      '-MeasureCurrent']
        procs[name]=subprocess.Popen(game+options,cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
                                     stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT)
        wait(name,'DUEL ready' if server else ('FFA declined full' if name=='full' else 'DUEL connected'))
        print('ready',name,flush=True)

    def finish(name,limit):
        assert procs[name].wait(timeout=limit)==0,name
        assert not re.search(r'Fatal error|: Error: |Ensure condition failed|cosmetic backlog|send retry',log(name)), name

    try:
        start('server')
        if args.exercise:
            finish('server',160)
            verify(folder,args)
            return
        length=0 if args.endurance or args.complete else args.seconds*60
        start('c0',0,length)
        if args.bots:
            wait('server',r'FFA phase=3 ')
        began=time.monotonic()
        for i in range(1,args.clients):
            start(f'c{i}',i,720 if args.rejoin and i==1 else length)
        if not args.bots:
            wait('server',r'FFA phase=3 ')
        if args.teams and args.clients+args.bots==8:
            start('full',8,60)
            finish('full',20)
            assert 'DUEL connected' not in log('full')
        if args.rejoin:
            finish('c1',60)
            wait('server','DUEL leave slot=1')
            start('back',1,length)
        finish('c0',740 if not length else args.seconds+40)
        duration=time.monotonic()-began
        for name in procs:
            if name not in ('server','c0'):
                finish(name,70)
        finish('server',75)
        if routes:
            assert all(link.failure is None and link.is_alive() for link in routes)
            n,lost,dup,late=(sum(getattr(link,k) for link in routes) for k in ('total','lost','duplicates','delayed'))
            delays=[s for link in routes for s in link.lags]
            sizes=[max(link.maximum[k] for link in routes) for k in range(5)]
            print('WIRE',n,'lost',lost,'duplicate',dup,'delayed',late,'mean ms',round(1000*sum(delays)/len(delays),2),'bytes',sizes)
            assert .009<lost/n<.011 and min(delays)>=.04 and dup and late and max(sizes)<=1200
        print('client wall seconds including exit',round(duration,2))
        verify(folder,args)
    finally:
        for link in routes:
            link.end.set()
            link.join(2)
        for proc in procs.values():
            if proc.poll() is None:
                proc.terminate()
                proc.wait(15)


def arguments():
    parser=argparse.ArgumentParser()
    parser.add_argument('game',type=Path)
    parser.add_argument('--bots',type=int,choices=range(0,9),default=3)
    parser.add_argument('--balance-seed',type=int,help='Isolated eight-seat spawn comparison with --exercise --dry')
    parser.add_argument('--reference-rank',action='store_true',help='Use prior start scoring and 3 m protection in a seeded exercise')
    parser.add_argument('--clients',type=int,choices=range(1,9),default=1)
    parser.add_argument('--level',type=int,choices=range(1,6),default=3)
    parser.add_argument('--seconds',type=int,default=60)
    parser.add_argument('--read',type=Path)
    for k in ('rejoin','impaired','render','split','endurance','complete','exercise','teams','dry','cycle'):
        parser.add_argument('--'+k,action='store_true')
    parser.add_argument('--audio',action='store_true',help='Use the real UE audio device on rendered c0')
    parser.add_argument('--profile',action='store_true',help='Real-time cycle, no screenshots during timing')
    parser.add_argument('--profile-cap',type=int,default=0,help='Optional frame cap for --profile (0 = uncapped)')
    a=parser.parse_args()
    if a.profile_cap and (not a.profile or not 30 <= a.profile_cap <= 360):
        parser.error('Use --profile-cap 30..360 with --profile')
    if a.audio and not a.render: parser.error('Use --audio with --render')
    if a.profile and (not a.render or not a.cycle or a.exercise or a.clients!=1):
        parser.error('Use --profile with --cycle --render and one client')
    if a.balance_seed is not None and not (0<a.balance_seed<2**31 and a.exercise and a.dry and a.clients==1):
        parser.error('Balance seed requires isolated dry metrics')
    if a.reference_rank and not a.balance_seed:
        parser.error('Reference rank requires a seeded exercise')
    if not __debug__ or (not a.balance_seed and a.clients+a.bots>8) or a.seconds<15 or (a.clients<2 and a.rejoin):
        parser.error('Require asserts, 2..8 players, >=15 seconds and >=2 clients for rejoin')
    if not a.bots and (a.clients<2 or not a.dry or a.exercise):
        parser.error("Zero bots requires --dry instrumentation and real clients")
    if a.exercise and (a.bots<2 or a.endurance or a.complete or a.impaired or a.rejoin):
        parser.error('Isolated exercise requires 2..7 bots (8 in balance test) and no network options')
    return a

def windows(rows,seconds):
    """Minimum box diagonal over all continuous same-life intervals (4 Hz)."""
    length=4*seconds
    for i in range(length,len(rows)):
        window=rows[i-length:i+1]
        a,b=window[0],window[-1]
        if a[2]!=b[2] or b[3]<=0 or a[0]+seconds*60!=b[0]:
            continue
        coords=[r[4:7] for r in window]
        span=math.sqrt(sum((max(c)-min(c))**2 for c in zip(*coords)))/100
        yield round(span,2),a[0],a[2]


def verify(folder,args):
    server=(folder/'server.log').read_text(encoding='utf-8',errors='replace')
    water=re.findall(r'BOT water n=(\d+) level=(\d+)',server)
    assert bool(water)==args.cycle
    if args.cycle:
        print('TIDE samples',water)
        if args.seconds>=135 and not args.complete:
            assert ('4200','3000') in water and ('7200','0') in water
    steps=collections.defaultdict(list)
    for line in re.findall(r'BOT step (.*)',server):
        row=list(map(int,line.split()))
        steps[row[1]].append(row)
    bad=[]
    assert len(steps)==args.bots
    for i,rs in steps.items():
        short=list(windows(rs,6))
        long=list(windows(rs,12))
        minimum6=min(short,default=None)
        minimum12=min(long,default=None)
        print('slot',i,'eligible windows 6/12 s',len(short),len(long))
        counts=[sum(max(x[k] for x in rs if x[2]==life) for life in {x[2] for x in rs}) for k in range(9,14)]
        decks=sorted(set(r[6] for r in rs if r[6] in (0,400,800)))
        recover=len(re.findall(rf'BOT escape i={i} ',server))
        print('slot',i,'samples',len(rs),'min6/12',minimum6,minimum12,'escapes',recover,
              'shots/alt/jump/pick/heal',counts,'score/K/D',rs[-1][14:17],'decks',decks)
        if (minimum6 and minimum6[0]<3) or (minimum12 and minimum12[0]<8):
            bad.append(i)
        if args.exercise or args.endurance:
            assert len(rs)>=2400 and short and counts[0]>0 and counts[3]>0 and len(decks)>=2
            # At high density every life may be shorter than 12 s. Check the
            # longest available whole-second span instead, with a stricter
            # 8 m requirement, and still require 12 s in the smaller games.
            if not long:
                assert args.exercise and args.bots>3
                for seconds in range(11,5,-1):
                    alt=min(windows(rs,seconds),default=None)
                    if alt:
                        print('slot',i,'longest window',seconds,'min',alt)
                        assert alt[0]>=8
                        break
    print('confined slots',bad)
    truth=dict(re.findall(r'BOT truth (\d+) (.+)',server))
    if args.bots:assert f'BOT configured n={args.bots} level={args.level}' in server
    if args.exercise:
        if args.balance_seed:
            assert f'BALANCE isolated seed={args.balance_seed} reference={int(args.reference_rank)}' in server
            assert '-nosound' in server.lower() and 'SOUND stereo start' not in server
        assert 'BOT exercise finished' in server and 'DUEL join ' not in server
        assert all(len(rs)>=2400 for rs in steps.values())
        assert not bad,bad
        print('EXERCISE PASS')
        return
    assert 'DUEL idle shutdown' in server
    ping=list(map(float,re.findall(r'BOT RTT i=\d+ ms=([\d.]+)',server)))
    assert ping, "missing measured RTT"
    if ping:
        average=sum(ping)/len(ping)
        print('RTT samples, mean ms',len(ping),round(average,2))
        assert average>=80 if args.impaired else average<60
    assert 'BOT unseen attack' not in server
    if args.teams:
        complete=re.search(r'TDM final a=(-?\d+) b=(-?\d+) winners=(\d+) cancelled=0',server)
        if args.bots+args.clients==8:
            assert 'FFA reject full' in server
        teamspawns=re.findall(r'TDM spawn id=(\d+) team=([12]) start=(\d+) home=(\d+)',server)
        assert teamspawns and all(v[3]=='1' for v in teamspawns[:args.bots+1])
        print('TDM spawns',len(teamspawns),'fallback',sum(x[3]=='0' for x in teamspawns))
        for board in truth.values():
            people,teams=board.split(' | ')
            values=list(map(int,teams.split()))
            a,b=values[:2]
            sides=values[2:]
            assert set(sides)=={1,2} and abs(sides.count(1)-sides.count(2))<=1,(people,sides)
        if args.complete:
            assert complete
            print('TDM final',complete.groups())
    for logfile in sorted(folder.glob('*.log')):
        if logfile.name=='server.log':continue
        txt=logfile.read_text(encoding='utf-8',errors='replace')
        if logfile.stem=='full':
            assert args.teams and 'FFA declined full' in txt
            continue
        if args.teams and args.complete and not (args.rejoin and logfile.stem=='c1'):
            final=re.search(r'TDM result a=(-?\d+) b=(-?\d+) winners=(\d+)',txt)
            assert final and final.groups()==complete.groups(),logfile
        assert 'BOT probe done' in txt
        full=compared=0
        checked=set()
        for frame,board in re.findall(r'BOT view (\d+) (.+)',txt):
            if frame not in truth or frame in checked: continue
            checked.add(frame)
            assert truth[frame]==board,(logfile.name,frame,board,truth[frame])
            players=[list(map(int,p.split(','))) for p in board.split(' | ')[0].split()]
            assert (' | ' in board)==args.teams
            assert sum(p[1]==args.level for p in players)==args.bots
            if len(players)==args.bots+args.clients:full+=1
            compared+=1
        print(logfile.stem,'matched boards',compared,'full',full)
        assert compared>=5 and full>0
    if args.rejoin:
        seats=re.findall(r'FFA seated slot=1 id=(\d+) phase=\d+ score=(-?\d+) deaths=(\d+)',server)
        print('rejoined',seats)
        assert len(seats)==2 and seats[0][0]==seats[1][0] and int(seats[1][2])>=1
    if args.complete or args.endurance:
        assert 'FFA phase=7 ' in server and 'cancelled=1' not in server
        if args.endurance:
            begin=int(re.search(r'FFA phase=3 tick=\d+ frame=(\d+)',server)[1])
            after=int(re.search(r'FFA phase=[47] tick=\d+ frame=(\d+)',server)[1])
            assert after-begin==36000
            stamps=re.findall(r'\[([0-9.:-]+)\]\[.*?FFA phase=[347] ',server)
            a,b=(datetime.strptime(t,'%Y.%m.%d-%H.%M.%S:%f') for t in stamps[:2])
            wall=(b-a).total_seconds()
            print('regulation steps',after-begin,'server wall seconds',wall)
            assert 598<=wall<610
            if args.bots>=3:
                assert re.search(r'BOT pickup .* site=H[1-4] task=3',server)
                assert re.search(r'BOT pickup .* site=W3 ',server)
            assert all(rs[-1][15]>0 and rs[-1][16]>0 for rs in steps.values())
        else:
            begin=int(re.search(r'FFA phase=3 tick=\d+ frame=(\d+)',server)[1])
            after=int(re.search(r'FFA phase=[47] tick=\d+ frame=(\d+)',server)[1])
            assert 0<after-begin<=36000
            if after-begin<36000:
                if args.teams:
                    assert max(map(int,complete.groups()[:2]))>=35
                else:
                    assert max(map(int,re.findall(r'FFA final id=\d+ score=(-?\d+) ',server)))>=25
            print('regulation steps',after-begin)
    if getattr(args,'audio',False):
        rendered=(folder/'c0.log').read_text(encoding='utf-8',errors='replace')
        bus=re.search(r'SOUND bus .*peak=0\.[0-9]*[1-9].*clipped=0',rendered)
        voices=re.search(r'SOUND end blocks=(\d+) peakVoices=(\d+).*',rendered)
        assert bus and voices and int(voices[1])>0 and 6<int(voices[2])<=32
        print(bus[0],voices[0])
        if args.endurance and args.cycle:
            for name,start in [('alarm',3300),('pulse',3570)]:
                # Count only the five regulation cycles. Overtime may add more.
                times=[int(t) for t in re.findall(rf'TIDE {name} [^\n]*?step=(\d+)',rendered) if int(t)<36000]
                print('regulation',name,times)
                assert len(times)==5 and all(0<=t-(start+i*7200)<=6 for i,t in enumerate(times)),times
    if getattr(args,'profile',False):
        metrics=re.findall(r'WHITE_STATS .*',(folder/'c0.log').read_text(encoding='utf-8',errors='replace'))
        assert len(metrics)>=5,metrics
        print(*metrics,sep='\n')
    # Keep movement failures fatal, but retain independent audio/profile evidence.
    assert not bad,bad
    print('BOTS PASS')


if __name__=='__main__':
    args=arguments()
    if args.read:
        verify(args.read,args)
    else:
        run(args)
