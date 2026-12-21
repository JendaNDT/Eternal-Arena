"""Real Win64 processes over loopback. Server-side unattended fixture, no client cheats."""
import argparse
import collections
from pathlib import Path
import math
import re
import runpy
import statistics
import subprocess
import tempfile
import time

ROOT=Path(__file__).resolve().parents[1]
support=runpy.run_path(str(ROOT/'Tools/Test-Classic.py'))
Route, endpoint=support['Route'],support['endpoint']


def launch(args):
    with endpoint() as sock:
        host=sock.getsockname()
    base=ROOT/'Generated'
    base.mkdir(exist_ok=True)
    folder=Path(tempfile.mkdtemp(prefix='tide-',dir=base))
    print(folder,flush=True)
    procs={}
    links=[]

    def tail(name):
        p=folder/(name+'.log')
        if not p.exists():
            return ''
        with p.open('rb') as f:
            f.seek(max(0,p.stat().st_size-64000))
            return f.read().decode('utf-8',errors='replace')

    def wait(name,condition,timeout=40):
        end=time.monotonic()+timeout
        while not condition(tail(name)):
            if procs[name].poll() is not None or time.monotonic()>end:
                raise RuntimeError(f'{name} timeout or failure in {folder}')
            time.sleep(.075)

    def start(name,seat=0,until=7350,port=None,gate=False,parallel=False):
        server=name=='server'
        port=port or host[1]
        # Allow both clients to consume step 7350 before their departure pauses
        # the match. Do not delay a deliberate mid-round disconnect or any input.
        drain = (name.startswith('c') or name=='return') and until==7350
        if not server and (args.impaired or drain):
            link=Route(host,impaired=args.impaired,drain=drain)
            link.offline=gate
            links.append(link)
            port=link.sock.getsockname()[1]
            link.start()
        opts=['-unattended','-NoMessaging','-nop4','-nosplash','-NoSaveConfig','-NoLiveCoding',
              '-TideTest','-TideDriver',f'-abslog={folder/name}.log',
              f'-DuelPort={port}','-ExecCmds=t.MaxFPS '+('120' if server else '60')]
        if server:
            opts+=['-DuelHost','-TideCycle']
            if args.checks:
                opts+=['-TideChecks']
            if args.teams:
                opts+=['-TeamPlay']
        else:
            opts+=['-DuelJoin',f'-TideSeat={seat}',f'-TideUntil={until}']
            if name in ('wrong','old'):
                opts.append('-Mismatch' if name=='wrong' else '-Previous')
        if name in ('c0','late1','return') and args.render:
            opts+=['-windowed','-RenderOffscreen','-ForceRes','-NoScreenMessages',
                   '-ResX=960' if args.small else '-ResX=1920',
                   '-ResY=540' if args.small else '-ResY=1080']
            if getattr(args,'silent',False):
                opts.append('-NoSound')
            else:
                opts+=['-SoundStats','-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0']
            if name=='c0':
                opts.append(f'-TideShots={folder}')
            if getattr(args,'quiet',False):opts+=['-Gentle','-WarningLevel=0']
        else:
            opts+=['-nullrhi','-nosound']
        if name=='c0' and getattr(args,'profile',False):
            opts.remove('-ExecCmds=t.MaxFPS 60')
            opts+=['-ExecCmds=t.MaxFPS 0,r.Vsync 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0',
                   '-MeasureCurrent']
            if args.legacy:
                opts+=['-ClassicLook']
        program=[str(args.game.resolve(strict=True))]
        if args.sight_host:
            if server:
                program=[str(args.sight_host.resolve(strict=True)),str(ROOT/'EternalArena.uproject'),'-game',
                         '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False',
                         '-TideSight']
            if name=='c0': opts+=['-SoundCheck']
        procs[name]=subprocess.Popen([*program,*opts],cwd=ROOT,
            creationflags=subprocess.CREATE_NO_WINDOW,stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT)
        if gate:
            # Warm the executable, not the connection. No packets reach the
            # server until the target phase, even on a slow first launch.
            return link
        if parallel:
            return
        marker={'old':'TIDE incompatible','wrong':'TIDE incompatible','ninth':'FFA declined full','server':'DUEL ready'}.get(name,'DUEL connected')
        wait(name,lambda s:marker in s)
        print('ready',name,flush=True)

    def finish(name,limit):
        assert procs[name].wait(timeout=limit)==0,name

    def after(step):
        def reached(s):
            ns=re.findall(r'TIDE snap \d+ \d+ (\d+) ',s)
            return ns and int(ns[-1])>=step
        wait('server',reached,155)

    try:
        # A checks-only host can finish all 1,800 spawns between two polls.
        # Its startup marker then precedes the last 64 KB. Check it in the full log.
        start('server',parallel=args.checks)
        if args.checks:
            finish('server',30)
            return folder
        for i,k in enumerate(('wrong','old')):
            start(k,9+i)
            finish(k,15)
        assert 'DUEL join' not in tail('server')
        start('c0')
        for i in range(1,args.clients):
            start(f'c{i}',i,3477 if args.pause and i==1 else 7350,parallel=args.clients>2)
        if args.clients>2:
            for i in range(1,args.clients):
                wait(f'c{i}',lambda s:'DUEL connected' in s or 'TIDE snap ' in s)
        if args.clients==8:
            start('ninth',8)
            finish('ninth',15)
        if args.late:
            steps=[580,3310,3670,4600,6670]
            ends=[n+(274 if i==1 and args.render else 196) for i,n in enumerate(steps)]
            delayed={}
            if args.impaired:
                for i,n in enumerate(steps):
                    delayed[i]=start(f'late{i}',i+2,ends[i],gate=True)
            for i,n in enumerate(steps):
                after(n)
                if args.impaired:
                    delayed[i].offline=False
                    wait(f'late{i}',lambda s:'DUEL connected' in s)
                    print('ready',f'late{i}',flush=True)
                else:
                    start(f'late{i}',i+2,ends[i])
                finish(f'late{i}',20)
        if args.pause:
            finish('c1',100)
            wait('server',lambda s:'FFA phase=5 ' in s)
            time.sleep(1)
            start('return',1)
        finish('c0',180)
        for k in procs:
            if k not in ('server','c0'):
                finish(k,25)
        finish('server',80)
        if links:
            assert all(link.failure is None and link.is_alive() for link in links)
            final = [link for link in links if link.drain]
            assert len(final)==args.clients and all(link.byes for link in final)
            print('Terminal disconnects', [link.byes for link in final])
        if args.impaired:
            total,lost,dup,late=(sum(getattr(link,k) for link in links)
                                 for k in ('total','lost','duplicates','delayed'))
            sizes=[max(link.maximum[i] for link in links) for i in range(5)]
            delays=[s for link in links for s in link.lags]
            print('WIRE',total,lost,dup,late,round(1000*statistics.mean(delays),2),sizes)
            assert .009<lost/total<.011 and min(delays)>=.04 and dup and late and max(sizes)<=1200
        return folder
    finally:
        for link in links:
            link.end.set()
        for p in procs.values():
            if p.poll() is None:
                p.terminate()
                p.wait(timeout=15)


def records(raw):
    for line in re.findall(r'TIDE snap (.*)',raw):
        fields=line.split()
        assert len(fields)==26,fields
        yield [*map(int,fields[:23]),*map(float,fields[23:])]


def verify(folder,args):
    def log(k):
        data=(folder/(k+'.log')).read_text(encoding='utf-8',errors='replace')
        assert not re.search('Fatal error|Assertion failed|Ensure condition failed|LogTemp: Error:',data),k
        return data

    server=log('server')
    if args.checks:
        assert 'DUEL ready' in server
        checks=re.search(r'TIDE checks=(\d+) errors=0\b',server)
        assert checks and int(checks[1])>=150000 and 'TIDE safe selections=1800' in server
        print(checks[0])
        return
    if getattr(args,'sight_host',None):
        assert re.findall(r'TIDE sight step=(\d+) queued=1',server)==['3309','3936']
        observer=log('c0')
        assert observer.count('SOUND event=11 ')==2
        a,b=[m.start() for m in re.finditer('SOUND event=11 ',observer)]
        assert observer.index('SOUND event=25 ')<a<observer.index('SOUND event=26 ')
        assert observer.index('SOUND under=1')<b<observer.index('SOUND under=0')
        print('Two confirmed hits, one during the warning, one underwater')
    for name in ('wrong','old'):
        assert 'TIDE incompatible' in log(name) and 'DUEL connected' not in log(name)
    if args.clients==8:
        assert 'FFA declined full' in log('ninth') and 'DUEL connected' not in log('ninth')
    ticks={}
    seat={}
    active=collections.Counter()
    for r in records(server):
        tick,rnd,n,i,life,height,depth,hp,armor,dose,x,y,z,speed,mask=r[:15]
        k=n%7200
        assert height==max(0,min(3000,5*(k-3600),5*(7200-k)))
        assert mask==(18480 if height else 0)
        inside=(-44000<=x<=-12000 and 18000<=y<=54000 or
                -22000<=x<=-16000 and 6000<=y<=18000 or
                -40000<=x<=-34000 and 54000<=y<=66000)
        if i==0:
            assert depth==(max(0,height-z+964) if inside and height else 0),(n,x,y,z,height,depth)
        assert r[20:22]==[int(args.teams),1]
        assert (tick,i) not in ticks
        ticks[tick,i]=r[:23]
        active[n]+=1
        if i==0:
            seat[n]=r
    assert min(active[n] for n in range(1,7351))>0
    assert max(active.values())==args.clients+int(args.late)
    assert active[4200]==args.clients
    for n in range(3840,3961):
        a=seat[n]
        assert a[6:10]==[5*(n-3600),100-(n-3840)//6,75,10*((n-3840)%6)],(n,a)
    assert not seat[3845][17] and seat[3846][17]==3846
    assert seat[3240][15] and not seat[3239][15]
    assert seat[5039][15] and not seat[5040][15]
    assert seat[5040][16]==seat[3240][16]+1==seat[7200][16]
    assert not seat[7199][15] and seat[7200][15]
    assert seat[7200][8]+ticks[seat[7200][0],1][8]==50
    for n in (260,300,4070,4110):
        assert seat[n][13]==(800 if n<1000 else 500),(n,seat[n])
    for n in (4300,4550):
        assert seat[n][6]>2800 and not seat[n+190][6] and seat[n+190][12]==4964
        assert seat[n][4]==seat[n+190][4] and seat[n+190][7]>0
    deaths=[n for n in range(2,7351) if seat[n-1][7]>0 and not seat[n][7]]
    # Take the remaining health and carried dose after the two escapes.
    # A shorter exposure on the ramps also delays this later death.
    expected=5099+math.ceil((60*seat[5099][7]-seat[5099][9])/10)
    assert deaths==[expected],(deaths,expected)
    n=deaths[0]
    assert seat[n][17]==n and seat[n+125][7:10]==[100,0,0] and seat[n+125][4]!=seat[n][4]
    assert seat[n+125][6]==0 and sum(seat[n][18:20])-sum(seat[n-1][18:20])==(-1 if args.teams else 0)
    if args.pause:
        transitions=re.findall(r'FFA phase=(\d+) tick=\d+ frame=(\d+)',server)
        ix=next(i for i,row in enumerate(transitions) if row[0]=='5')
        assert [p for p,t in transitions[ix:ix+3]]==['5','6','3']
        assert len({t for p,t in transitions[ix:ix+3]})==1
        assert server.count('FFA seated slot=1 id=2')==2
        frozen=[n for n in range(1,7350) if seat[n+1][0]>seat[n][0]+1]
        assert len(frozen)==1 and 3460<=frozen[0]<3500,frozen
        print('PAUSE',frozen[0])
    clients=['c'+str(i) for i in range(args.clients)]
    if args.pause:
        clients.append('return')
    late_at=[]
    if args.late:
        clients.extend('late'+str(i) for i in range(5))
    count=0
    for name in clients:
        data=log(name)
        rows=list(records(data))
        count+=len(rows)
        assert rows and 'TIDE finished' in data,name
        if name.startswith('c') and name!='c0':
            assert not any(row[3]==0 for row in rows)
        lo,hi=rows[0][2],rows[-1][2]
        assert len(rows)>.90*(hi-lo+1),(name,len(rows),lo,hi)
        if name.startswith('late'):
            i=int(name[-1])
            late_at.append(lo)
            assert [0,3300,3600,4200,6600][i]<=lo<[3300,3600,4200,6600,7200][i],lo
        elif name=='return':
            assert lo<3500 and hi>=7350 and rows[0][3]==1
        elif args.pause and name=='c1':
            assert lo<100 and 3460<=hi<3500
        else:
            assert lo<1000 and hi>=7350
        assert data.count('TIDE alarm ')==int(lo<3600 and hi>=3300),name
        if 'SOUND options ' in data:
            # One edge on an ordinary client, one short cue on an entrant.
            if name in ('late1','return'):
                assert re.search(r'TIDE alarm .*type=35',data) and 'TIDE pulse' not in data,name
            if name=='c0':
                assert re.search(r'TIDE alarm .*type=25',data) and data.count('TIDE pulse ')==1,name
            if args.render and name in ('c0','late1','return'):
                if getattr(args,'silent',False):
                    assert '-nosound' in data.lower() and 'SOUND stereo start' not in data,name
                    assert 'SOUND bus ' not in data and not re.search(r'TIDE alarm .*audio=1',data),name
                else:
                    assert re.search(r'SOUND bus .*peak=0\.[0-9]*[1-9].*clipped=0',data),name
                if getattr(args,'quiet',False): assert 'warning=0 steady=1' in data
        previous=-1
        for r in rows:
            assert r[0]>previous and ticks.get((r[0],r[3]))==r[:23],(name,r,ticks.get((r[0],r[3])))
            previous=r[0]
        if name=='c0':
            if args.render:
                assert 'TIDE water noCollision=1' in data
                if getattr(args,'silent',False):
                    assert 'SOUND options ' in data and re.search(r'TIDE alarm .*audio=0 type=25',data)
                    assert data.count('TIDE pulse ')==1
                else:
                    assert re.search(r'TIDE alarm .*audio=1',data)
                for pic in ('Alarm','Rise','Deep','R1','R2','W3','Pit','Fall','Low'):
                    assert (folder/(pic+'.png')).stat().st_size>10000,pic
            def values(a,b,k):
                v=[r[k] for r in rows if a<=r[2]<b]
                assert len(v)>.80*(b-a)
                return sorted(v)
            def p95(a,b):
                v=values(a,b,23)
                return v[math.ceil(.95*len(v))-1]
            dry,wet=p95(245,307),p95(4055,4117)
            still=max(values(343,370,24)+values(4153,4170,24))
            ping=statistics.median(values(200,7200,25))
            print('PAIR p95 cm',dry,wet,'standing',still,'ping ms',ping,'death',deaths[0])
            assert wet<=dry+5 and still<=1
            if args.impaired:
                assert ping>=80
    print('TIDE PASS',args.clients,'TDM' if args.teams else 'FFA',count,'snapshots, late',late_at)


def arguments():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game',type=Path)
    parser.add_argument('--sight-host',type=Path,help='Editor executable as extra offline sight fixture host')
    parser.add_argument('--read',type=Path,help='Recheck an existing captured log folder')
    parser.add_argument('--clients',type=int,choices=[2,4,8],default=2)
    for k in ['teams','late','pause','render','small','impaired','checks','quiet']:
        parser.add_argument('--'+k,action='store_true')
    parser.add_argument('--silent',action='store_true',help='Render without an audio device, verify silent alarm edges')
    parser.add_argument('--profile',action='store_true',help='Uncapped offscreen Win64 frames during the real 120 s trial')
    parser.add_argument('--legacy',action='store_true',help='0.7 C appearance in a profiled run')
    a=parser.parse_args()
    if a.silent and (not a.render or a.sight_host or a.checks):
        parser.error('Silent capture requires --render without a sound fixture')
    if a.sight_host and (not a.render or a.teams or a.clients!=2 or a.checks or a.pause or a.late):
        parser.error('Sight requires two rendered-test FFA participants and --render')
    if (a.profile and (not a.render or a.checks)) or (a.legacy and not a.profile):
        parser.error('Use --profile with --render. --legacy requires --profile')
    if not __debug__ or ((a.late or a.pause) and a.clients!=2) or (a.late and a.pause):
        parser.error('Use asserts. Late and pause require independent two-client runs.')
    return a

if __name__=='__main__':
    args=arguments()
    folder=args.read or launch(args)
    verify(folder,args)
    if args.profile:
        metrics=re.findall(r'WHITE_STATS .*',(folder/'c0.log').read_text(encoding='utf-8',errors='replace'))
        assert len(metrics)>=5,metrics
        print(*metrics,sep='\n')
