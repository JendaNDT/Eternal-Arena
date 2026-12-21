"""Record, replay and verify the dry Příliv courses in Unreal. Python standard library."""
from pathlib import Path
import argparse
import array
import csv
import hashlib
import heapq
import json
import math
import re
import struct
import subprocess
import sys
import zlib

import priliv

ROOT = priliv.ROOT
BASE = ROOT/'Docs'/'Sucho'
FILES = ('Design/Priliv.json', 'Design/Priliv.nav.json', 'Design/Movement.json',
         'Design/Classic.json', 'Content/Maps/L_Priliv.umap')
FIELDS = 'id tick yaw100 forward keys x_mm y_mm z_mm grounded gate wall hp residual_mm'.split()
VIEWS = [('B1', (26,28,0), 0,90), ('R1', (18,19,0), 13,-90), ('R2', (54,37,0), 13,90),
         ('under', (46,28,0), 0,0), ('W3', (46.5,28,8), -9,180)]


def require(ok, message):
    if not ok:
        raise ValueError(message)


def dump(path, obj):
    path.write_text(json.dumps(obj, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')


def gun_path(name):
    graph = json.loads((ROOT/FILES[1]).read_text(encoding='utf-8'))
    nodes = graph['nodes']
    edges = [set(row) for row in graph['run']]
    for a,b in graph['ramp']:
        edges[a].add(b)
        edges[b].add(a)
    guns = {node for key,node in graph['sites'].items() if key.startswith('W')}
    queue = [(0,[graph['starts'][name]])]
    visited = set()
    while queue:
        length, path = heapq.heappop(queue)
        i = path[-1]
        if i in guns:
            return [priliv.xyz(nodes[k]) for k in path]
        if i not in visited:
            visited.add(i)
            for j in sorted(edges[i]-visited):
                heapq.heappush(queue, (length+math.dist(nodes[i],nodes[j]),path+[j]))
    raise ValueError(name)


def jobs(data, tape):
    def item(name, points, yaw, pad=0):
        inputs = [[int(r[f]) for f in ('yaw100','forward','keys')] for r in tape.get(name,[])[1:]]
        return dict(id=name, cm=points, yaw=yaw, pad=pad, tape=inputs)
    def angle(a,b):
        return round(math.degrees(math.atan2(b[1]-a[1],b[0]-a[0])),2)
    for name, points in data['routes_cm'].items():
        for suffix, path in (('+',points),('-',points[::-1])):
            yield item(name+suffix,path,angle(*path[:2]))
    for name,d in data['drops'].items():
        yield item(name,[d['edge_cm']],angle((0,0),d['velocity_cm_s']))
    d = data['drills']['piston']
    yield item('piston',[d['feet_cm']],d['yaw_deg'])
    for i in range(1,15):
        name = f'S{i}'
        yield item(name,gun_path(name),data['spawns'][name]['yaw_deg'],i)


def read_tape(path):
    runs = {}
    with path.open(encoding='utf-8',newline='') as f:
        for row in csv.DictReader(f):
            runs.setdefault(row['id'],[]).append(row)
    return runs


def launch(game, dst, render):
    args = [str(game.resolve(strict=True))]
    if 'UnrealEditor' in game.name:
        args += [str(ROOT/'EternalArena.uproject'),'-game',
                 '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False']
    args += ['-unattended','-NoMessaging','-nop4','-nosplash','-nosound','-NoLiveCoding','-NoScreenMessages',
             '-NoSaveConfig','-DuelJoin',f'-DrySurvey={dst}',f'-abslog={dst/"survey.log"}']
    args += ['-windowed','-RenderOffscreen','-ForceRes','-ResX=1920','-ResY=1080'] if render else ['-nullrhi']
    subprocess.run(args,cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,check=True,timeout=240)
    log = (dst/'survey.log').read_text(encoding='utf-8',errors='replace')
    require('SURVEY done' in log and 'DUEL ready' not in log, 'survey incomplete or network enabled')
    return log


def depth_map(path):
    w,h = 480,270
    values = array.array('H',path.read_bytes())
    if sys.byteorder!='little':
        values.byteswap()
    require(len(values)==w*h and max(values)>100, path)
    out = bytearray()
    for i,d in enumerate(values):
        if i%w==0:
            out.append(0)
        edge = (i%w and abs(d-values[i-1])>55) or (i>=w and abs(d-values[i-w])>55)
        t = 1/(1+d/900)
        out.extend((239,176,91) if edge else (int(8+75*t),int(18+208*t),int(28+188*t))
                   if d else (6,11,20))

    def chunk(kind,data):
        return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data))
    header = struct.pack('>2I5B',w,h,8,2,0,0,0)
    path.with_suffix('.depth.png').write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)
        +chunk(b'IDAT',zlib.compress(out,9))+chunk(b'IEND',b''))
    return hashlib.sha256(path.read_bytes()).hexdigest()


def xyz(row):
    return [int(row[k]) for k in ('x_mm','y_mm','z_mm')]


def events(run):
    result=[]
    prev={}
    for step in run:
        for key in ('grounded','wall','hp','gate'):
            if step[key]!=prev.get(key) and (key!='gate' or step[key]!='0'):
                result.append((key,step[key],int(step['tick'])))
        prev=step
    return result


def compare(run, ref):
    require(len(run)==len(ref),'missing input step')
    drift=0
    for a,b in zip(run,ref):
        require(all(a[k]==b[k] for k in FIELDS[:5]),'changed inputs')
        drift=max(drift,math.dist(xyz(a),xyz(b)))
    require(drift<=10, f"position drift {drift} mm")
    a,b=events(run),events(ref)
    require(len(a)==len(b) and all(x[:2]==y[:2] and abs(x[2]-y[2])<=1
            for x,y in zip(a,b)), 'event order or timing')
    return drift


def read_clips():
    groups={}
    path=BASE/'openings.csv'
    if path.exists():
        with path.open(encoding='utf-8',newline='') as f:
            for row in csv.DictReader(f):
                name=row['id']
                clip=groups.setdefault(name,dict(id=name,start=row['start'],inputs=[],truth=[]))
                clip['inputs'].append([float(row[k]) for k in ('yaw','pitch','forward','right','keys','weapon')])
                clip['truth'].append(xyz(row)+[int(row['grounded'])])
    return list(groups.values())


def clip_errors(clips,results):
    actual={(name,int(t)):list(map(int,p)) for name,t,*p in results}
    errors={}
    for clip in clips:
        name=clip['id']
        residual=0
        for t,ref in enumerate(clip['truth'],1):
            p=actual[name,t]
            residual=max(residual,math.dist(ref[:3],p[:3]))
            require(p[3]==ref[3] and residual<=10,f'{name} frame {t} live delta {residual} mm')
        errors[name]=[len(clip['truth']),residual]
    return errors


def gates(job, run):
    points=job['cm']
    require(math.dist(xyz(run[0]),[10*v for v in points[0]])<=1,job['id']+' spawn')
    crossed=[]
    for s in run:
        k=int(s['gate'])
        if k:
            pt=[10*v for v in points[k]]
            pos=xyz(s)
            require(k==len(crossed)+1 and math.dist(pos[:2],pt[:2])<=451 and
                    abs(pos[2]-pt[2])<=321,job['id']+' gate')
            crossed.append(int(s['tick']))
    require(len(crossed)==len(points)-1,job['id']+' did not finish')
    return crossed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game',type=Path)
    parser.add_argument('output',type=Path,help='new directory, outside the reference')
    parser.add_argument('--record',action='store_true',help='pilot fresh routes without overwriting baseline')
    parser.add_argument('--render',action='store_true')
    args = parser.parse_args()
    dst = args.output.resolve()
    dst.mkdir(parents=True,exist_ok=False)
    data = priliv.build(*priliv.load())
    tape = {} if args.record else read_tape(BASE/'steps.csv')
    spec = list(jobs(data,tape))
    if tape:
        require(set(tape)=={s['id'] for s in spec} and all(s['tape'] for s in spec),'incomplete tape')
    views = [dict(id=name,feet=priliv.xyz(pt),pitch=p,yaw=y) for name,pt,p,y in VIEWS]
    clips=read_clips()
    dump(dst/'job.json',dict(jobs=spec,views=views,clips=clips,render=args.render))
    log = launch(args.game,dst,args.render)
    require(json.loads((dst/'manifest.json').read_text(encoding='utf-8-sig'))==data,'map differs from Design')
    def rows(kind):
        return [s.split() for s in re.findall('SURVEY '+kind+r' (.+)',log)]
    with (dst/'steps.csv').open('w',encoding='utf-8',newline='') as f:
        writer=csv.writer(f,lineterminator='\n')
        writer.writerow(FIELDS)
        writer.writerows(rows('step'))
    runs=read_tape(dst/'steps.csv')
    require(len(runs)==len(spec)==30,'missing survey runs')
    print('Embedded manifest matches generated geometry and movement')
    ends={k:list(map(int,v)) for k,*v in rows('end')}
    cover={int(k):list(map(int,v)) for k,*v in rows('cover')}
    sight={int(k):list(map(int,v)) for k,*v in rows('sight')}
    init={k:list(map(float,v)) for k,*v in rows('initial')}
    summary={}
    worst=checked=0
    for job in spec:
        k=job['id']
        r=runs[k]
        require(all(int(t['tick'])==i for i,t in enumerate(r)),k+' missing ticks')
        gate_times=gates(job,r)
        corrections=[float(t['residual_mm']) for t in r if float(t['residual_mm'])>=0]
        require(len(corrections)==(len(r)-1)//30 and max(corrections)<=10,k+' prediction')
        checked+=len(corrections)
        if tape:
            worst=max(worst,compare(r,tape[k]))
        peak=max(r,key=lambda t:int(t['z_mm']))
        last=r[-1]
        rec=dict(yaw=float(r[0]['yaw100'])/100,initial=init[k],start=xyz(r[0]),end=xyz(last),
                 ticks=int(last['tick']),gates=gate_times,peak=[int(peak['tick']),int(peak['z_mm'])],
                 touches=sum(t['wall']!='-' for t in r),corrections=len(corrections),max_mm=max(corrections))
        require(last['grounded']=='1' and not rec['touches'],k+' collision or missed landing')
        if k in data['drops']:
            require(abs(int(last['z_mm']))<=10 and sum(t['grounded']=='1' for t in r)==1,k)
        if k=='piston':
            require(last['hp']=='92' and ends[k][4]==6 and int(last['z_mm'])==8000
                    and math.dist(rec['end'],[10*v for v in data['markers']['W3']['feet_cm']])<100,'piston')
        i=job['pad']
        if i:
            _,on_path,tick,gun,_=ends[k]
            require(tick>0 and 1<=gun<=5,k+' pickup')
            rec.update(sight=sight[i],cover=cover.get(i,[0,0]),on_path=on_path,gun=[tick,gun])
        summary[k]=rec
    openings=clip_errors(clips,rows('clip'))
    views={k:list(map(float,v)) for k,*v in rows('view')}
    require(len(views)==17 and all(v[-1]==105 for v in views.values()),'cameras')
    rays=[list(map(int,row)) for row in rows('exit')]
    require(len(rays)==len({tuple(v[:4]) for v in rays}) and len(rays)>=13*4,'W3 grid')
    with (dst/'sight.csv').open('w',encoding='utf-8',newline='') as f:
        writer=csv.writer(f,lineterminator='\n')
        writer.writerow(['east_half_m','south_half_m','ramp','twelfths','mask'])
        writer.writerows(rays)
    hashes={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest() for name in FILES}
    depth={}
    if args.render:
        for k in views:
            pic=(dst/(k+'.png')).read_bytes()
            require(struct.unpack('>II',pic[16:24])==(1920,1080) and len(pic)>30000,k)
            depth[k]=depth_map(dst/(k+'.u16'))
    record=dict(hashes=hashes,views=views,depth=depth,runs=summary,openings=openings)
    dump(dst/'summary.json',record)
    if not args.record:
        baseline=json.loads((BASE/'summary.json').read_text(encoding='utf-8'))
        require(len(clips)>0 and openings==baseline['openings'],'network replay missing')
        require(views==baseline['views'],'camera mismatch')
        # At one exact corner tangent (K16) the cooked and editor traces differ.
        # Compare all 7540 probes against the corresponding build, without a wildcard.
        sight_file='sight-editor.csv' if 'UnrealEditor' in args.game.name else 'sight.csv'
        require((dst/'sight.csv').read_text()==(BASE/sight_file).read_text(),'W3 changed')
        for k,rec in summary.items():
            prev=baseline['runs'][k]
            for field in ('initial','sight','cover','on_path','gun'):
                require(rec.get(field)==prev.get(field),k+' changed '+field)
            require(abs(rec['peak'][0]-prev['peak'][0])<=1,k+' apex tick')
        if hashes!=baseline['hashes']:
            print('Source fingerprints changed. Review before accepting.')
        if args.render:
            require(depth==baseline['depth'],'collision image changed')
    print('DRY PASS','record' if args.record else 'replay',len(runs),'runs',
          sum(len(r)-1 for r in runs.values()),'ticks',checked,'corrections',
          max(v['max_mm'] for v in summary.values()),'mm residual, replay delta mm',worst if tape else 'n/a')
    print('Openings',openings,'View pairs',len(depth),'W3 positions',len(rays)//52)
    print('Routes (ticks)',{k:v['ticks'] for k,v in summary.items() if not k.startswith('S')})


if __name__=='__main__':
    main()
