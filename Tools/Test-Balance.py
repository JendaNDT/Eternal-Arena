"""Příliv J. Repeat silent comparisons, or reduce already completed runs. Localhost only."""
import argparse
from collections import Counter, defaultdict
from concurrent.futures import ThreadPoolExecutor
import csv
import json
import os
from pathlib import Path
import re
import runpy
import subprocess as sp
import sys

ROOT = Path(__file__).resolve().parents[1]
TIDE = runpy.run_path(str(ROOT / 'Tools/Tide-Matches.py'))
# ECue entries used by Simulate and Damage. The boost is a separate use of Píst B.
MODES = {0:'1A',1:'1B',2:'2A',3:'2B',4:'boost',11:'3A',12:'3B',13:'4A',14:'4B'}
SEEDS = (71,83,97,109,127,139)
BASE = ('MF8W','MF8W3b','MF8D','MF8D3b','MT8W','MT8D')
PLANS = dict(I=BASE, J=(*BASE, 'MF4D','MT4D','MF4W','MT4W',
                        'MF2W','MT2W','MF2D','MT2D','MF2W3b','MT2W3b','MF2D3b','MT2D3b',
                        'MT2D3c','MT2W3c','MT8W3b','MT8D3b','MT4W3b','MT4D3b',
                        'MF4W3b','MF4D3b','MT2W3d','MT2D3d'),
             rounds=[f'N{mode}4W{level}' for mode in 'FT' for level in range(1,6)],
             paired=[f'{arm}F8{tide}{seed}' for seed in SEEDS for tide in 'DW' for arm in 'IJ'])


def flags(name):
    kind,mode,n,water = name[:4]
    paired = kind in 'IJ'
    result = ['--bots', str(int(n)-int(not paired)), '--dry']
    if mode=='T':
        result.append('--teams')
    if water=='W':
        result.append('--cycle')
    if paired:
        result += ['--exercise','--balance-seed',name[4:]]
        if kind=='I':
            result.append('--reference-rank')
    else:
        result.append('--complete')
        if kind=='M':
            result.append('--endurance')
        else:
            result += ['--level',name[4:]]
    return result


def launch(folder, batch, game, workers):
    dest = folder/batch
    dest.mkdir(parents=True,exist_ok=False)
    exe = str(game.resolve(strict=True))

    def one(name):
        # --dry instruments both variants. Only --cycle enables flooding.
        cmd = [sys.executable,'-X','utf8','-B','-u','Tools/Test-Bots.py',exe,*flags(name)]
        with (dest/(name+'.log')).open('xb') as f:
            p = sp.run(cmd,env=dict(os.environ,PYTHONUTF8='1'),cwd=ROOT,
                       stdout=f,stderr=sp.STDOUT,creationflags=sp.CREATE_NO_WINDOW)
        print(batch,name,p.returncode,flush=True)
        return p.returncode

    with ThreadPoolExecutor(workers) as pool:
        results = list(pool.map(one,PLANS[batch]))
    if any(results):
        raise SystemExit('Inspect failed runs in '+str(dest))


def offense(log, first, last):
    shots, hits, pool, kills = (Counter() for _ in range(4))
    for tick, life, event in re.findall(r'BAL fire (\d+) (\d+) (\d+)',log):
        if first<int(tick)<=last:
            shots[MODES[int(event)]] += 1
    for tick, life, event, hp, armor, killed in re.findall(
            r'BAL hit (\d+) (\d+) (\d+) (\d+) (\d+) (\d+)',log):
        if first<int(tick)<=last:
            key = MODES[int(event)]
            hits[key] += 1
            pool[key] += int(hp)+int(armor)
            kills[key] += int(killed)
    return {key:[shots[key],hits[key],pool[key],kills[key]] for key in MODES.values()}


def participants(lives, seats, isolated):
    # Tide-Matches uses N for a client-free historical run. Here the ordinary
    # rounds use one separate probe instead, so count actual opening lives.
    levels = [r['level'] for r in lives if not r['repeat']]
    assert len(levels) == seats and levels.count(0) == int(not isolated)
    return dict(clients=levels.count(0), bots=seats-levels.count(0))


def pressure(log, lives):
    """What could the victim do? Charge every trigger and impact to its server life."""
    first = {}
    for kind in ('fire','hit'):
        for frame, life in re.findall(r'BAL '+kind+r' (\d+) (\d+) ',log):
            first.setdefault((int(life),kind),int(frame))
    for tick, life, _ in TIDE['A']['rows'](log,'pickup'):
        first.setdefault((int(life),'pickup'),int(tick))
    # Keep measured zeros in JSON even when no one dies within three seconds.
    result = Counter(returns=0,shot_by_3s=0,hit_by_3s=0,hit_first_by_3s=0,
                     quick=0,quick_no_shot=0,quick_no_trigger_or_item=0,
                     quick_trigger_54=0,quick_pickup_54=0)
    for r in lives:
        if not r['eligible']:
            continue
        def step(event):
            t = first.get((r['life'],event))
            if t is None:
                return None
            age = t-r['frame']+1
            assert 0<age<=r['age'],(event,r,age)
            return age
        fire, hit, item = map(step, ('fire','hit','pickup'))
        result['returns'] += 1
        result['shot_by_3s'] += int(fire is not None and fire<=180)
        result['hit_by_3s'] += int(hit is not None and hit<=180)
        result['hit_first_by_3s'] += int(hit is not None and hit<=180 and (fire is None or hit<fire))
        if r['quick']:
            result['quick'] += 1
            result['quick_no_shot'] += int(fire is None)
            result['quick_no_trigger_or_item'] += int(fire is None and item is None)
            result['quick_trigger_54'] += int(fire is not None and fire<=54)
            result['quick_pickup_54'] += int(item is not None and item<=54)
    return result


def cut(rows):
    counted = [r for r in rows if r['eligible']]
    return [len(counted),sum(r['quick'] for r in counted),sum(bool(r['los']) for r in counted),
            sum(r['quick_los'] for r in counted),sum(r['quick_before_gun'] for r in counted)]


def read(batch, file):
    name = file.stem
    text, log = TIDE['A']['report'](file)
    assert '-nosound' in log.lower() and 'SOUND stereo start' not in log
    assert ('-tidecycle' in log.lower()) == (name[3]=='W')
    assert ('-teamplay' in log.lower()) == (name[1]=='T')
    key = ('S' if batch=='paired' else name[0])+name[1:4]
    if batch=='rounds':
        key += name[4:]
    data, lives, _ = TIDE['analyze'](key,text,log)
    assert len(data['scores'])==int(name[2])
    data.update(participants(lives,int(name[2]),batch=='paired'))
    if batch=='paired':
        assert f'BALANCE isolated seed={name[4:]} reference={int(name[0]=="I")}' in log
        assert 'DUEL join ' not in log and data['ticks']>=36000
        data['opening'] = [r['pad'] for r in sorted(lives,key=lambda r:r['seat']) if not r['repeat']]
        data['opening_lives'] = [r['life'] for r in sorted(lives,key=lambda r:r['seat']) if not r['repeat']]
        assert len(data['opening']) == 8
    else:
        assert data['boards'] and data['full_boards']
    stats = data['lives']
    assert cut(lives)[:3]==[stats['n'],stats['quick'],stats['los']]
    if batch!='I':
        start = int(re.search(r'FFA phase=3 tick=\d+ frame=(\d+)',log)[1])
        data['weapons'] = offense(log,start,start+data['ticks'])
        data['pressure'] = pressure(log,lives)
        assert data['pressure']['returns']==stats['n'] and data['pressure']['quick']==stats['quick']
        assert sum(a[0] for a in data['weapons'].values())>0
        assert sum(a[3] for a in data['weapons'].values())<=stats['frags']
    for label,subset in [('client',[r for r in lives if not r['level']]),
                         ('bot',[r for r in lives if r['level']])]:
        data[label+'_returns'] = cut(subset)
    data['pad'] = [cut([r for r in lives if r['pad']==i]) for i in range(1,15)]
    data['id'] = name
    data['batch'] = batch
    data.pop('wire')
    return data


def aggregate(games):
    groups = defaultdict(list)
    for g in games:
        kind = g['id']
        group = g['batch']+('-'+kind[0] if g['batch']=='paired' else '')
        groups[(group,kind[1:4],g['skill'])].append(g)
    for (group,mode,skill), rows in sorted(groups.items()):
        def total(key):
            return sum(r['lives'][key] for r in rows)
        counts = [sum(r['pad'][i][k] for r in rows for i in range(14)) for k in range(5)]
        assert counts[0:2]==[total('n'),total('quick')]
        yield [group,mode,skill,len(rows),*counts,total('frags'),total('bridge'),
               sum(r['pickups'].get('B1',0) for r in rows),
               sum(r['pickups'].get('W3',0) for r in rows),
               sum(r['water']['bot'].get('current',0) for r in rows),
               sum(r['water']['probe'].get('current',0) for r in rows)]


def chart(games):
    """One position per real start, north up. Denominators share the dry reference definition."""
    arena = json.loads((ROOT/'Design/Priliv.json').read_text(encoding='utf-8'))
    series = {}
    for batch in ('I','J'):
        rows = [g for g in games if g['id'].startswith('MF8W') and g['batch']==batch]
        if not rows:
            return ''
        series[batch] = [tuple(sum(g['pad'][i][k] for g in rows) for k in (0,1))
                         for i in range(14)]

    out = ['<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="800" viewBox="0 0 1280 800" role="img" aria-labelledby="title description">',
           '<title id="title">Příliv · návraty po smrti</title>',
           '<desc id="description">Plná aréna s přílivem. Poloha startů a počty rychlých úmrtí v sestavách I a J.</desc>',
           '<style>text{font-family:Segoe UI,Arial,sans-serif;font-variant-numeric:tabular-nums}</style>']
    white, faded, cyan, amber, ink = '#f2f7fc','#b1c8d6','#6de9d7','#ffc471','#081c2c'

    def rect(x,y,w,h,fill,rounding=0):
        out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rounding}" fill="{fill}"/>')

    def label(x,y,msg,size,fill=white,weight=400,anchor='start'):
        out.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}" font-weight="{weight}" text-anchor="{anchor}">{msg}</text>')

    def point(x,y):
        return 40+x*10,142+y*10

    def floor(box,fill):
        x1,y1,x2,y2 = box[:4]
        rect(*point(x1,y1),(x2-x1)*10,(y2-y1)*10,fill)

    def percent(n,q):
        return f'{q*100/n:.1f} %'.replace('.',',') if n else '—'

    rect(0,0,1280,800,ink)
    label(40,38,'ETERNAL ARENA     /     PŘÍLIV     +     0.7 J',16,cyan,700)
    label(40,84,'První tři sekundy po návratu',36,white,650)
    label(40,116,'Každý proti všem   •   8 účastníků   •   Cyklus   •   2 × 10 minut v každé verzi',19,faded)
    for x,k in ((850,'I'),(1055,'J')):
        n,q = map(sum,zip(*series[k]))
        label(x,48,'0.7 '+k,16,faded,700)
        label(x,86,percent(n,q),34,cyan if k=='J' else white,700)
        label(x,114,f'{q} z {n} návratů',17,faded)
    floor((0,0,72,56),'#234257')
    floor(arena['arena']['pit_xyxy'],'#105973')
    floor(arena['arena']['bridge_xyxy'],'#608396')
    for key,ramp in arena['ramps'].items():
        x,y,_ = ramp['low']
        u,v,_ = ramp['high']
        a,b = (0,ramp['width']/2) if v==y else (ramp['width']/2,0)
        floor([min(x,u)-a,min(y,v)-b,max(x,u)+a,max(y,v)+b],'#44677e')
        if key in ('R1','R2'):
            label(*point((x+u)/2,(y+v)/2+.6),key,17,white,600,'middle')
    for box in arena['blocks_xyxyz'].values():
        floor(box,'#102939')
    label(*point(36,28.5),'Turbína',17,faded,600,'middle')
    label(*point(46,28.5),'Most',16,white,600,'middle')
    label(*point(31,39),'Jímka',16,faded,600,'middle')
    for x,msg in [(811,'Start'),(985,'0.7 I'),(1111,'0.7 J'),(1228,'Podíl J')]:
        label(x,162,msg,17,faded,600,'end' if x!=811 else 'start')
    for i,(before,after) in enumerate(zip(series['I'],series['J'])):
        key = 'S'+str(i+1)
        n,q = after
        mark = faded if n<30 else amber if 10*q>n else cyan
        x,y = point(*arena['spawns_xyzyaw'][key][:2])
        out.append(f'<circle cx="{x}" cy="{y}" r="22" fill="{mark}" stroke="{ink}" stroke-width="3"/>')
        label(x,y+5,key,15,ink,700,'middle')
        y = 196+38*i
        if not i%2:
            rect(794,y-25,455,36,'#102939',5)
        label(811,y,key,18,mark,700)
        for x,(total,quick) in ((985,before),(1111,after)):
            label(x,y,f'{quick} / {total}',18,white,500,'end')
        label(1228,y,percent(n,q) if n>=30 else 'málo dat',17,mark,650,'end')
    label(40,738,'Do 10 %',17,cyan,700)
    label(155,738,'Nad 10 %',17,amber,700)
    label(280,738,'Méně než 30 návratů v J',17,faded,600)
    label(811,738,'Úmrtí do 3 s / hodnocené návraty',17,faded)
    label(40,775,'Jeden automatizovaný klient a sedm botů úrovně 3. První start se nepočítá. Mapa ukazuje výsledky zkoušky na jednom PC.',17,white)
    return '\n'.join(out+['</svg>',''])


def reduce(directory, out, batches):
    games = [read(b,directory/b/(name+'.log')) for b in batches for name in PLANS[b]]
    if 'paired' in batches:
        pairs = {g['id']:(g['opening'],g['opening_lives']) for g in games if g['batch']=='paired'}
        for key in pairs:
            assert pairs['I'+key[1:]] == pairs['J'+key[1:]], key
    report = dict(version='0.7 J',pad_order='S1..S14',
                  counts=['eligible','quick','exposed','quick_exposed','quick_no_new_weapon'],
                  weapons=['fire','opponent_contacts','hp_plus_armor_removed','direct_or_effect_kills'],
                  games=games)
    out.parent.mkdir(exist_ok=True,parents=True)
    with out.with_suffix('.json').open('x',encoding='utf-8',newline='\n') as f:
        # Keep each round on its own line for comparison.
        meta = {k:v for k,v in report.items() if k!='games'}
        f.write(json.dumps(meta)[:-1]+', "games":[\n')
        f.write(',\n'.join(json.dumps(g,separators=(',',':')) for g in games)+'\n]}\n')
    with out.with_suffix('.csv').open('x',encoding='utf-8',newline='') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow(['batch','mode','level','rounds',*report['counts'],'frags','bridge_frags',
                         'B1','W3','bot_current','client_current'])
        for row in aggregate(games):
            writer.writerow(row)
            print(*row)
    graphic = chart(games)
    if graphic:
        with out.with_suffix('.svg').open('x',encoding='utf-8',newline='\n') as f:
            f.write(graphic)
    print('BALANCE PASS',len(games))


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('directory',type=Path)
    opt = cli.add_mutually_exclusive_group(required=True)
    opt.add_argument('--game',type=Path,help='Launch listed batches. Use the actual I executable only for I.')
    opt.add_argument('--report',type=Path,help='Output stem for .json and .csv, without extension')
    cli.add_argument('--batches',choices=PLANS,nargs='+',default=['J','rounds','paired'])
    cli.add_argument('--jobs',type=int,choices=range(1,13),default=1)
    args = cli.parse_args()
    if not __debug__ or (args.game and 'I' in args.batches and len(args.batches)!=1):
        cli.error('Keep assertions enabled and launch I separately')
    if args.game:
        for batch in args.batches:
            launch(args.directory,batch,args.game,args.jobs)
    else:
        reduce(args.directory,args.report,args.batches)
