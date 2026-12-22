"""Repeatable silent host hitch probe. Compare matching arguments on the two Win64 builds."""
import argparse
import csv
import json
from pathlib import Path
import re
import socket
import subprocess as sp
import tempfile

ROOT = Path(__file__).resolve().parents[1]

def require(ok, label):
    if not ok:
        raise RuntimeError(label)

def report(log, fps, periods, eviction, visibility, eco=False):
    require('-nosound' in log.lower() and 'SOUND stereo start' not in log, 'sound')
    require('MENU play host=1 teams=0 bots=7' in log, 'host')
    require(not re.search(r'Fatal error|Ensure condition failed|Assertion failed|FFA reconnect',log), 'game')
    for key,value in [('t.MaxFPS',fps), ('r.VSync',0), ('r.ScreenPercentage',70 if eco else 100),
                      ('r.DynamicRes.OperationMode',0), ('r.pso.evictiontime',eviction)]:
        require(f'{key} = "{value}"'.lower() in log.lower(),key)
    if visibility in ('buffer','on'):
        require('r.AllowOcclusionQueries = "true"' in log, 'occlusion enabled')
    if visibility == 'buffer':
        require('r.NumBufferedOcclusionQueries = "2"' in log, 'buffer')
    if visibility == 'off':
        require('r.AllowOcclusionQueries = "false"' in log, 'occlusion')
    if visibility == 'default':
        require(not re.search(r'-ExecCmds=[^\n]*r\.(?:NumBufferedOcclusionQueries|AllowOcclusionQueries)\b', log, re.I),
                'Unexpected occlusion override')
    resolution='1280x720' if eco else '1920x1080'
    if eco:
        require('-safevideo' in log.lower() and fps == 60, 'recovery mode')
    results = []
    for period in range(1,periods+1):
        p = {'period':period}
        for name in ['frame','draw','gpu','game','drawcalls']:
            matches = re.findall(rf'WHITE_STATS period={period} {resolution} {name} (.+)',log)
            require(len(matches)==1, name)
            p[name] = dict((k,float(v)) for k,v in re.findall(r'(\w+)=([\d.]+)',matches[0]))
            require(p[name]['mean']>0, name)
        f = p['frame']
        require(119000 < f['total'] < 121000, f)
        p['fps'] = round(1000*f['samples']/f['total'],2)
        step = re.search(rf'REVIEW worst period={period} step=(\d+)',log)
        require(step,'worst step')
        p['worst_step'] = int(step[1])
        require((period-1)*7200 < p['worst_step'] <= period*7200 + 8, p)
        require(re.search(rf'REVIEW server period={period} steps=7200 seats=8 shards=24\b',log),'salvo')
        tail = re.findall(rf'REVIEW tail period={period} (.+)',log)
        if tail or 'REVIEW tail period=' in log:
            require(len(tail)==1, 'tail')
            t = p['tail'] = dict((k,float(v)) for k,v in re.findall(r'(\w+)=([\d.]+)',tail[0]))
            require(f['p99'] <= t['p999'] <= f['worst'],t)
            require(f['samples'] >= t['over12_5'] >= t['over25'] >= t['over50'] >= 0,t)
            for key,limit in [('over12_5',12.5),('over25',25),('over50',50)]:
                require(t[key].is_integer() and
                        (f['worst'] >= limit if t[key] else f['worst'] <= limit),(key,t))
        results.append(p)
    return dict(limit=fps,eviction_s=eviction,visibility=visibility,periods=results)

def pso_counts(folder):
    # The CSV producer can append columns during a session. Only use a column
    # if its offset is stable in every header, including the final one.
    files = list((folder/'user'/'Saved'/'Profiling'/'CSV').glob('*.csv'))
    require(len(files)==1, 'CSV capture')
    with files[0].open(encoding='utf-8-sig',errors='replace') as f:
        csv.field_size_limit(5000000)
        rows = list(csv.reader(f))
    offsets = {r.index('PSO/PSOMisses') for r in rows if 'PSO/PSOMisses' in r}
    require(len(offsets)==1, 'PSO column')
    k = offsets.pop()
    misses = [int(float(r[k] or 0)) for r in rows
              if len(r)>k and r[0]!='EVENTS' and not r[0].startswith('[')]
    require(len(misses)==3000 and min(misses)>=0,'CSV frames')
    return dict(frames=len(misses), total=sum(misses),
                every_600=[sum(misses[i:i+600]) for i in range(0,len(misses),600)])

def trace_times(file, log, periods):
    """Match exported Unreal Insights Game Frames to the first active tick.
    This interval can differ from SampleCurrent, which runs inside the tick.
    """
    def stamp(marker):
        line = next(s for s in log.splitlines() if marker in s)
        h,m,s,ms = map(int,re.search(r'-(\d+)\.(\d+)\.(\d+):(\d+)\]', line).groups())
        return h*3600 + m*60 + s + ms*.001

    timeline = []
    submissions = []
    saw_submit = False
    with file.open(encoding='utf-8-sig',newline='') as stream:
        for r in csv.DictReader(stream):
            if r['ThreadName']=='Game Frames':
                timeline.append((int(r['TimerId']),float(r['StartTime']),1000*float(r['Duration'])))
            elif r.get('TimerName')=='FD3D12Queue::ExecuteCommandLists':
                saw_submit = True
                duration = float(r['Duration'])
                if duration > .010:
                    t = float(r['StartTime'])
                    submissions.append((t,t+duration))
    require(timeline and all(i==row[0] for i,row in enumerate(timeline)), 'Need full Game Frames track')
    start = timeline[0][1]
    ix = int(re.search(r'\[\s*(\d+)\]LogTemp: Display: REVIEW view step=1 segment=1100',log)[1])
    target = start + (stamp('REVIEW view step=1 ') - stamp('Engine is initialized.'))%86400
    candidates = [i for i,t,_ in timeline if i%1000==ix and abs(t-target)<0.6]
    require(len(candidates)==1, 'Ambiguous trace start')
    offset = candidates[0]
    for row in periods:
        end = offset + int(row['frame']['samples'])
        last = re.search(rf"\[\s*(\d+)\].*REVIEW worst period={row['period']} ",log)
        require(end<len(timeline) and end%1000==int(last[1]), 'Trace alignment')
        require(abs(timeline[end][1]-timeline[offset][1]-120)<1, 'Trace duration')
        values = sorted(ms for _,_,ms in timeline[offset:end])
        row['insights'] = dict(worst=round(values[-1],3),
            p999=round(values[-1-len(values)//1000],3),
            over12_5=sum(v>12.5 for v in values), over25=sum(v>25 for v in values),
            over50=sum(v>50 for v in values))
        # ReviewLine respawns all eight and switches their equipment together.
        # Use the actual frame counter, not a nominal FPS times elapsed seconds.
        step = 7200*(row['period']-1)+1200
        marker = f'REVIEW line step={step} seats=8'
        event = re.search(r'\[\s*(\d+)\]LogTemp: Display: '+marker, log)
        if event:
            time = timeline[candidates[0]][1]+(stamp(marker)-stamp('REVIEW view step=1 '))%86400
            matches = [i for i in range(offset,end)
                       if i%1000==int(event[1]) and abs(timeline[i][1]-time)<.6]
            require(len(matches)==1, 'Ambiguous equipment switch')
            i = matches[0]
            row['insights']['switch_frame'] = i
            row['insights']['switch_ms'] = round(timeline[i][2],3)
            row['insights']['switch_nearby_max_ms'] = round(max(
                d for _,t,d in timeline[offset:end] if abs(t-timeline[i][1])<=.050),3)
        if saw_submit:
            # Time overlap, not an attribution of all wait time to the driver.
            slow = [(t,t+ms/1000) for _,t,ms in timeline[offset:end] if ms>12.5]
            calls = [(t,e) for t,e in submissions
                     if t<timeline[end][1] and e>timeline[offset][1]]
            row['insights']['d3d12_submissions_over10'] = len(calls)
            row['insights']['over12_5_during_submission_over10'] = sum(
                any(a<e and b>t for a,b in calls) for t,e in slow)
            row['insights']['longest_submission_over10_ms'] = round(
                max((e-t for t,e in calls),default=0)*1000,3)
        offset = end
    return {str(k):round(max(ms for _,t,ms in timeline if k-.02<t-start<k+.5),3)
            for k in range(10,120*len(periods)+1,10)}

def backend(log, wanted):
    # A launch option alone does not establish which path ended up in use.
    apis = set(re.findall(r'LogRHI: Using (?:Forced|Default) RHI: (\w+)',log))
    require(len(apis)==1, ('ambiguous RHI',apis))
    actual = apis.pop()
    require(actual in ('D3D11','D3D12') and
            (wanted=='default' or wanted.upper()==actual), ('RHI',actual,wanted))
    require('Chosen '+actual+' Adapter' in log and
            'Using Highest Feature Level of '+actual+': SM5' in log, 'RHI/SM5')
    return actual

def run(args):
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1',0))
        port=sock.getsockname()[1]
    root=ROOT/'Generated'
    root.mkdir(exist_ok=True)
    path=Path(tempfile.mkdtemp(prefix='hitches-',dir=root))
    print(path,flush=True)
    seconds=120*args.periods+20
    width, height, percentage = (1280,720,70) if args.eco else (1920,1080,100)
    flags=['-NoSound','-NoMessaging','-nop4','-NoLiveCoding','-NoSaveConfig','-NoScreenMessages',
           '-unattended','-nosplash','-PrilivReview','-ReviewHost',f'-abslog={path}/view.log',
           f'-UserDir={path}/user',f'-DuelPort={port}','-RenderOffscreen','-ForceRes','-windowed',
           f'-ResX={width}',f'-ResY={height}','-MeasureCurrent',
           f'-ExecCmds=t.MaxFPS {args.fps},r.Vsync 0,r.ScreenPercentage {percentage},r.DynamicRes.OperationMode 0,r.pso.evictiontime {args.eviction}',
           '-LogCmds=LogGarbage Verbose,LogGarbageCollection Verbose',f'-seconds={seconds}']
    if args.eco:
        flags.append('-SafeVideo')
    if args.adapter is not None:
        flags.append(f'-graphicsadapter={args.adapter}')
    if args.rhi!='default':
        flags.append('-'+args.rhi)
    if args.visibility != 'default':
        command = {'off':'r.AllowOcclusionQueries 0', 'on':'r.AllowOcclusionQueries 1',
                   'buffer':'r.AllowOcclusionQueries 1,r.NumBufferedOcclusionQueries 2'}[args.visibility]
        flags = [f + ',' + command if f.startswith('-ExecCmds=') else f for f in flags]
    if args.psos:
        flags = [f for f in flags if not f.startswith(('-ExecCmds=', '-seconds='))]
        flags += ['-ExecCmds=t.MaxFPS 120,r.Vsync 0,r.ScreenPercentage 100,r.DynamicRes.OperationMode 0,csv.ContinuousWrites 0,csvprofile FRAMES=3000',
                  '-seconds=33', '-csvcategories=PSO','-csvNoProcessingThread']
    elif args.trace!='off':
        flags += [f'-trace={args.trace}',f'-tracefile={path}/detail.utrace']
    sp.run([args.game.resolve(strict=True),*flags],cwd=ROOT,creationflags=sp.CREATE_NO_WINDOW,
           timeout=seconds+60,check=True,stdout=sp.DEVNULL,stderr=sp.STDOUT)
    return path

if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('game',type=Path)
    cli.add_argument('--eco', action='store_true',help='Test SafeVideo at 1280x720 / 70 percent, limit 60')
    cli.add_argument('--adapter',type=int,help='D3D11 adapter index in the game log')
    cli.add_argument('--fps',type=int,choices=[0,240],default=0)
    cli.add_argument('--periods',type=int,choices=[1,2,3,4],default=1)
    cli.add_argument('--rhi',choices=['default','d3d11','d3d12'],default='default',
                     help='Override the Windows backend on this launch only')
    cli.add_argument('--eviction',type=int,choices=[10,60],default=60,
                     help='10 is only a diagnostic control on the old build')
    cli.add_argument('--trace',choices=['off','frame,bookmark','cpu,frame,bookmark,log','cpu,frame,bookmark,log,gpu'],default='frame,bookmark')
    cli.add_argument('--visibility',choices=['default','on','buffer','off'],default='default',
                     help='Use build defaults, force hardware queries, buffer them or disable them')
    cli.add_argument('--ticks',type=Path,help='Optional exported Insights CSV with the entire Game Frames track')
    cli.add_argument('--read',type=Path,help='Recheck an existing probe folder')
    cli.add_argument('--psos',action='store_true',help='Independent 3,000-frame PSO count at 120 FPS instead of frame timing')
    a=cli.parse_args()
    if a.adapter is not None and (a.rhi!='d3d11' or a.adapter<0 or a.psos):
        cli.error('Use --adapter with --rhi d3d11 and frame timing')
    if a.eco:
        if a.fps or a.psos or a.rhi!='d3d11':
            cli.error('Use --eco with --rhi d3d11 without an FPS override or --psos')
        a.fps=60
    if a.ticks and not a.read:
        cli.error('Use --ticks with --read on the corresponding probe folder')
    if a.psos and (a.ticks or a.visibility!='default' or a.eviction!=60 or a.periods!=1 or a.fps or a.trace!='frame,bookmark'):
        cli.error('Use --psos separately from timing options')
    folder=a.read or run(a)
    log=(folder/'view.log').read_text(encoding='utf-8',errors='replace')
    if a.psos:
        require('-nosound' in log.lower() and 'SOUND stereo start' not in log and 't.MaxFPS = "120"' in log,'silent 120')
        require('REVIEW line step=1200 seats=8' in log and 'Capture Ended.' in log, 'incomplete PSO run')
        counts = pso_counts(folder)
        (folder/'counts.json').write_text(json.dumps(counts,indent=2)+'\n',encoding='utf-8')
        print(counts)
        raise SystemExit(0)
    results=report(log,a.fps,a.periods,a.eviction,a.visibility,a.eco)
    if a.adapter is not None:
        from verify_gpu import selected
        results['adapter']=selected(log,'11',a.adapter)
    if a.eco:
        results['preset']='SafeVideo 1280x720 at 70%'
    results['rhi']=backend(log,a.rhi)
    if a.ticks:
        results['insights_window_max_ms']=trace_times(a.ticks,log,results['periods'])
    (folder/'hitches.json').write_text(json.dumps(results,indent=2)+'\n',encoding='utf-8')
    for row in results['periods']:
        print('period',row['period'],'fps',row['fps'],'worst ms',row['frame']['worst'],row.get('tail',''))
    print('HITCH LOG VALID')
