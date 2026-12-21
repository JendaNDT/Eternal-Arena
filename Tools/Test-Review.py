"""Příliv I. Silent, real-time acceptance route, loopback only. Run profiles separately."""
from pathlib import Path
import argparse
import json
import re
import socket
import subprocess as sp
import tempfile
import time

ROOT = Path(__file__).resolve().parents[1]
def require(ok, label):
    if not ok:
        raise RuntimeError(label)

def parse(path):
    def log(name):
        return (path / (name+'.log')).read_text(encoding="utf-8", errors="replace")
    view = log('view')
    server = log('server') if (path/'server.log').exists() else view
    for variable, target in (('t.MaxFPS',0),('r.VSync',0),('r.ScreenPercentage',100),('r.DynamicRes.OperationMode',0)):
        require(f'{variable} = "{target}"' in view, variable)
    require((path/'timing.utrace').stat().st_size>1000000, 'chybí časová stopa')
    require('Trace started (writing to file' in view, 'záznam časové stopy')
    if server!=view:
        for i in range(1,8):
            require('DUEL connected' in log(f'c{i}'), 'klient '+str(i))
    else:
        require('MENU play host=1 teams=0 bots=7' in view, 'hostitel')
    for p in path.glob('*.log'):
        data = log(p.stem)
        require(not re.search(r'Fatal error|Ensure condition failed|Assertion failed', data), p.name)
        require('-nosound' in data.lower() and 'SOUND stereo start' not in data, 'audio '+p.name)
        require('FFA reconnect' not in data, 'obnova spojení '+p.name)
        if p.stem!='server':
            require('BOT probe done' in data, 'nedokončený průchod '+p.name)
    output = []
    failures = []
    for period in range(1,5):
        row = dict(period=period)
        for label in ('frame','flood','gpu','draw','game','drawcalls','primitives'):
            hits = re.findall(rf'WHITE_STATS period={period} 1920x1080 {label} (.+)', view)
            require(len(hits)==1, (period,label))
            row[label] = dict((k,float(v)) for k,v in re.findall(r'(\w+)=([\d.]+)',hits[0]))
            require(row[label]['mean']>0,label+' chybí měřidlo')
        tail = re.findall(rf'REVIEW tail period={period} (.+)', view)
        # Pre-fix logs only contain a maximum. Never infer counts from that maximum.
        if tail or 'REVIEW tail period=' in view:
            require(len(tail)==1, ('tail', period))
            counts = dict((k,float(v)) for k,v in re.findall(r'(\w+)=([\d.]+)',tail[0]))
            row['tail'] = counts
            f = row['frame']
            require(f['p99'] <= counts['p999'] <= f['worst'], counts)
            require(f['samples'] >= counts['over12_5'] >= counts['over25'] >= counts['over50'] >= 0, counts)
            for key,limit in [('over12_5',12.5),('over25',25),('over50',50)]:
                require(counts[key].is_integer() and
                        (f['worst'] >= limit if counts[key] else f['worst'] <= limit), (key, counts))
            print('tail',period,counts)
        row['fps'] = round(1000*row['frame']['samples']/row['frame']['total'],2)
        row['worst_step'] = int(re.search(rf'REVIEW worst period={period} step=(\d+)',view)[1])
        sv = re.search(rf'REVIEW server period={period} (.+)',server)
        require(sv, ('server',period))
        row['server'] = s = dict((k,float(v)) for k,v in re.findall(r'(\w+)=([\d.]+)',sv[1]))
        require(s['steps']==7200 and s['seats']==8 and s['shards']>=24, s)
        segments = [int(y) for x,y in re.findall(r'REVIEW view step=(\d+) segment=(\d+)',view)
                    if (period-1)*7200 <= int(x) < period*7200]
        require(segments==[1100,1500,2750,3300,4200,5400,6600,7200], segments)
        if period>1:
            require(119000<row['frame']['total']<121000, row['frame'])
            for key,limit in dict(frame=8.33,game=4,draw=4,gpu=7.5,server=3).items():
                if row[key]['p95']>limit:
                    failures.append([period,key,'p95'])
            for key,limit in dict(frame=12.5,server=6).items():
                if row[key]['p99']>limit:
                    failures.append([period,key,'p99'])
        output.append(row)
        print(period, row['fps'], row['frame'], s)
    (path/'results.json').write_text(json.dumps(dict(runs=output,over=failures), indent=2))
    require(not failures, failures)

def run(game, mode):
    base = ROOT/'Generated'
    base.mkdir(exist_ok=True)
    path = Path(tempfile.mkdtemp(prefix='review-'+mode+'-',dir=base))
    print(path,flush=True)
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1',0))
        port=sock.getsockname()[1]
    running={}
    start=time.monotonic()
    def elapsed():
        return time.monotonic()-start
    def launch(name,*options):
        args=[str(game.resolve()),'-NoSound','-NoMessaging','-nop4','-NoLiveCoding','-NoSaveConfig',
              '-NoScreenMessages','-unattended','-nosplash','-PrilivReview',f'-abslog={path/name}.log',
              f'-UserDir={path/name}',f'-DuelPort={port}',*options]
        if name=='view':
            args.extend(['-RenderOffscreen','-ForceRes','-windowed','-ResX=1920','-ResY=1080','-MeasureCurrent',
                         '-ExecCmds=t.MaxFPS 0,r.Vsync 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0',
                         '-trace=frame,bookmark,counters,gpu',f'-tracefile={path}/timing.utrace'])
        else:
            args.extend(['-nullrhi','-ExecCmds=t.MaxFPS '+('120' if name=='server' else '60')])
        running[name]=sp.Popen(args,creationflags=sp.CREATE_NO_WINDOW,cwd=ROOT,stdout=sp.DEVNULL,stderr=sp.STDOUT)
    def wait(name, term, timeout):
        p=path/(name+'.log')
        while True:
            if p.exists() and term in p.read_text(encoding='utf-8',errors='replace'):
                print(name,term,round(elapsed(),2),flush=True)
                return
            require(elapsed()<timeout and running[name].poll() is None, (p,term))
            time.sleep(.2)
    try:
        if mode=='host':
            launch('view','-ReviewHost')
            server='view'
        else:
            server='server'
            launch(server,'-DuelHost','-Bots=0','-TideCycle','-FORCELOGFLUSH')
            wait(server,'DUEL ready',30)
            for i in range(8):
                launch(f'c{i}' if i else 'view','-DuelJoin','-DuelProbe','-BotProbe=28920',f'-BotObserver={i}')
                if i==0:
                    wait('view','DUEL connected slot=0 ',40)
                time.sleep(.25)
        wait('view','REVIEW view step=',75)
        wait(server,'REVIEW line step=1200 seats=8',90)
        for i in range(1,5):
            wait('view',f'WHITE_STATS period={i} 1920x1080 frame',60+i*120)
            wait(server,f'REVIEW server period={i} steps=7200 seats=8',60+i*120)
        for key,p in reversed(list(running.items())):
            require(p.wait(timeout=max(5,560-elapsed()))==0,key)
        parse(path)
    finally:
        for p in running.values():
            if p.poll() is None:
                p.terminate()
                p.wait(timeout=10)

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('game',type=Path)
    cli.add_argument('mode',choices=('host','server','read'),help='read expects a log folder instead of an executable')
    a=cli.parse_args()
    if a.mode=='read':
        parse(a.game)
    else:
        run(a.game,a.mode)
