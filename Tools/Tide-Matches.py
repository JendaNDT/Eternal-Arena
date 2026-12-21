"""Reduce real 0.7 C matches, keeping only public game measurements. See Docs/Priliv-unik.md."""
import argparse
from collections import Counter, defaultdict
import csv
import json
import os
from pathlib import Path
import re
import runpy
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
A = runpy.run_path(str(ROOT/'Tools/Dry-Matches.py'))
GAMES = [f'{kind}{mode}{size}{water}' for kind in 'MP' for size in '248'
         for mode in 'FT' for water in 'DW']


def stream(log, kind):
    for line in re.findall('FLOW '+kind+r' (.+)', log):
        yield line.split()


def reference(text, log):
    """Same live bot, full-height samples in B and C. Never use probes for this."""
    assert 'regulation steps 36000' in text and 'BOTS PASS' in text
    start = int(re.search(r'FFA phase=3 tick=\d+ frame=(\d+)', log)[1])
    counts = Counter()
    for line in re.findall(r'BOT step (.+)', log):
        frame, slot, life, hp, x, y, z, *_ = map(int, line.split())
        t = frame-start
        if not (0 < t <= 36000 and hp > 0):
            continue
        counts['live'] += 1
        if 4200 <= t % 7200 < 6600:
            counts['high'] += 1
            counts['deep'] += int(z < 180)
    assert counts['live'] and counts['high']
    return dict(counts, wall_s=float(re.search(r'wall seconds ([\d.]+)', text)[1]))


def evacuations(log, samples, lives, start, end):
    pending, results = {}, []
    for line in stream(log, 'route'):
        frame, t, life, slot, leaving, door, hp, depth = map(int, line[:8])
        x, y, z, budget = map(float, line[8:])
        if not start < frame <= end:
            continue
        if leaving:
            if life not in pending:
                pending[life] = dict(t=t, frame=frame, start=(x,y,z), door=door, hp=hp,
                                     depth=depth, turns=0, estimate=budget)
            r = pending[life]
            if door >= 0:
                r['turns'] += int(r['door'] >= 0 and door != r['door'])
                r.update(door=door, estimate=budget)
        elif life in pending:
            r = pending.pop(life)
            # A knockback can carry the runner back onto the lip before it falls.
            # Do not count this as an ascent even if a target was selected in air.
            door = 0 if x<=710 and 1550<=y<=2250 else 1 if x>=6490 and 3350<=y<=4050 else -1
            status = 'receded' if z<396 else 'rim' if door>=0 and r['door']==door else 'lip'
            results.append((life, r, status, frame, (x,y,z)))
    for life, r in pending.items():
        v = lives[life]
        status = v['end'] or 'finished'
        results.append((life, r, status, v['frame']+v['age']-1, None))
    counts, paths = Counter(), []
    for life, r, status, last, point in results:
        counts[status] += 1
        counts['starts'] += 1
        counts['redirect'] += r['turns']
        goals = []
        track = [r['start']]
        for row in samples[life]:
            if r['frame'] <= row[0] < last:
                track.append(row[7:10])
                goal = row[13]
                if goal >= 0 and (not goals or goals[-1] != goal):
                    goals.append(goal)
        counts['abab'] += int(any(goals[j:j+2] == goals[j+2:j+4] for j in range(len(goals)-3)))
        if status == 'rim':
            assert r['door'] in (0,1)
            key = 'R'+str(r['door']+1)
            counts[key] += 1
            track.append(point)
            duration = last-r['frame']
            paths.append(dict(exit=key, ticks=duration, life=life, step=r['t'],
                              points=[[round(x),round(y)] for x,y,z in track]))
    return counts, paths


def analyze(name, text, log):
    kind, mode, size, water = name[:4]
    data, records = A['summarize'](mode+size+kind+water, text, log, exercise=kind=='S')
    clients = int(size) if kind=='P' else 4 if kind=='R' else int(kind=='M')
    data.update(id=name, clients=clients, bots=int(size)-clients,
                skill=0 if kind=='P' else int(name[4:] or 3))
    start = int(re.search(r'FFA phase=3 tick=\d+ frame=(\d+)', log)[1])
    end = start+data['ticks']
    life = {r['life']:r for r in records}
    actors = {'bot':Counter(), 'probe':Counter()}
    samples = defaultdict(list)
    for line in stream(log, 'sample'):
        row = list(map(int,line))
        frame,t,slot,i,bot,team,hp,x,y,z,depth,task,door,node,ground = row
        if not start < frame <= end:
            continue
        assert t == frame-start and hp > 0
        samples[i].append(row)
        counts = actors['bot' if bot else 'probe']
        counts['live'] += 1
        counts['below_3m'] += int(z<300)
        counts['basin'] += int(z<300 and 1800<=x<=5400 and 1200<=y<=4400)
        counts['deep'] += int(depth>1200)
        counts['wet'] += int(depth>0)
        if bot and depth>0 and (x-2300)**2+(y-3600)**2<=500**2:
            counts['near_H4'] += 1
            counts['hurt_H4'] += int(hp<=52)
            counts['evacuate_H4'] += int(task==6)
            counts['hurt_evacuate_H4'] += int(task==6 and hp<=52)
        counts['bridge'] += int(abs(z-800)<10 and 4200<=x<=5000 and 2000<=y<=3600)
    for line in stream(log,'death'):
        frame,i,source,target,electric,depth,bot,attacker = map(int,line)
        if not start < frame <= end:
            continue
        counts = actors['bot' if bot else 'probe']
        counts['deaths'] += 1
        counts['self'] += int(source==target)
        counts['current'] += electric
        counts['current_self'] += int(electric and source==target)
    for frame, i, site in A['rows'](log,'pickup'):
        t = int(frame)-start
        if 0 < t <= data['ticks'] and site in ('W5','H4','M3','B1'):
            if water=='W':
                assert not 3600 < t%7200 < 7200, (name,site,t)
            counts = actors['bot' if life[int(i)]['level'] else 'probe']
            counts[site] += 1
            if t >= 7200 and t%7200<3300:
                counts['back_'+site] += 1
    assert sum(v['deaths'] for v in actors.values()) == sum(r['end'] in ('frag','self') for r in records)
    if kind=='M':
        data['regulation'] = reference(text, log)
    if kind in 'MSR':
        windows = [list(map(int,p)) for p in re.findall(r'eligible windows 6/12 s (\d+) (\d+)',text)]
        data['windows'] = [sum(col) for col in zip(*windows)]
        spans = re.findall(r'min6/12 \(([\d.]+),.*?\) \(([\d.]+),', text)
        data['minimum_m'] = [min(float(p[i]) for p in spans) for i in [0,1]] if len(spans)==data['bots'] else None
    routes, paths = evacuations(log, samples, life, start, end)
    if water == 'D':
        assert not routes and all(not d['wet'] for d in actors.values())
    for r in records:
        r['quick_bot'] = int(r['quick'] and r['level']>0)
        r['quick_before_gun'] = int(r['quick'] and not r['gun'])
        r['quick_los'] = int(r['quick'] and r['los']>0)
        r['quick_front'] = int(r['quick'] and r['front']>0)
    data.update(water=actors, escapes=routes, lives=A['reduce_lives'](records))
    return data, records, paths


def write_csv(out, rows):
    with out.open('w', encoding='utf-8', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=rows[0], lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)


def draw(summary, output):
    """Self-contained floor plan from observed paths, not a reconstruction from graph nodes."""
    arena = json.loads((ROOT/'Design/Priliv.json').read_text(encoding='utf-8'))
    mixed = {m['id']:m for m in summary['games'] if m['id'].startswith('M') and m['id'].endswith('W')}
    paths = [p for p in summary['paths'] if p['game'] in mixed]
    colors = {'R1':'#62eddd','R2':'#ffd072'}
    focus = [max((p for p in paths if p['exit']==door), key=lambda p:p['ticks']) for door in colors]
    white, muted = '#f1faf9', '#acc6d0'
    chunks = ['<svg xmlns="http://www.w3.org/2000/svg" width="1360" height="884" viewBox="0 0 1360 884">',
              '<title>Únik z jímky • Příliv 0.7 C</title>',
              '<desc>Skutečné trasy botů na Přílivu a čas v hluboké vodě při vrcholu přílivu.</desc>',
              '<rect width="100%" height="100%" fill="#091a26"/>',
              '<g font-family="Segoe UI, Arial, sans-serif" fill="#ffffff">']
    add = chunks.append

    def label(x,y,s,size=18,color=white,bold=False,anchor='start'):
        add(f'<text x="{x}" y="{y}" text-anchor="{anchor}" font-weight="{700 if bold else 400}" '
            f'font-size="{size}" fill="{color}">{s}</text>')

    def number(n):
        return f'{n:.2f}'.replace('.',',')

    label(52,49,'ETERNAL ARENA     /     PŘÍLIV     +     0.7 C',18,colors['R1'],True)
    label(49,105,'Kudy boti unikají před vodou',46,white,True)
    label(52,143,'Šest zápasů s cyklem  •  každý proti všem i týmy  •  1 řízený klient a 1, 3 nebo 7 botů  •  obtížnost 3 z 5',21,muted)
    add('<g transform="translate(52 178) scale(10)">')
    add('<rect width="72" height="56" rx="0.5" fill="#132f40" stroke="#466476" stroke-width=".15"/>')

    def box(rect,fill,stroke='#416276',dashes=''):
        x,y,X,Y = rect[:4]
        add(f'<rect x="{x}" y="{y}" width="{X-x}" height="{Y-y}" fill="{fill}" stroke="{stroke}" '
            f'stroke-width=".15" {dashes}/>')

    box(arena['arena']['pit_xyxy'],'#15485d','#558499')
    for key,block in arena['blocks_xyxyz'].items():
        if block[-1] < 8:
            box(block,'#0b202e')
    box(arena['arena']['bridge_xyxy'],'none',muted,'stroke-dasharray=".6 .45"')
    for key,color in colors.items():
        ramp = arena['ramps'][key]
        x,X = sorted([ramp[side][0] for side in ('low','high')])
        y,w = ramp['low'][1],ramp['width']/2
        box([x,y-w,X,y+w],'#0e2937',color)
        label(x+(7 if key=='R2' else 6), y-4.25, key,2.4,color,True,'middle')
    for i in range(12):
        add(f'<path d="M36 23.45 L37 25.75 L36 26.65 Z" fill="#386073" transform="rotate({30*i} 36 28)"/>')
    add('<circle cx="36" cy="28" r="1.5" fill="#547788"/>')
    for path in [p for p in paths if p not in focus] + focus:
        color = colors[path['exit']]
        bright = path in focus
        xy = ' '.join(f'{x/100:g},{y/100:g}' for x,y in path['points'])
        x,y = path['points'][0]
        add(f'<polyline points="{xy}" stroke="{color}" fill="none" stroke-width="{.45 if bright else .18}" '
            f'stroke-linejoin="round" stroke-linecap="round" opacity="{1 if bright else .38}"/>')
        if bright:
            add(f'<circle cx="{x/100}" cy="{y/100}" r=".65" fill="{color}" stroke="#091a26" stroke-width=".2"/>')
    for key,color in colors.items():
        x,y,_ = arena['ramps'][key]['high']
        sign = 1 if key=='R1' else -1
        add(f'<path d="M{x-sign*1.1},{y} l{sign*2},-1.25 v2.5 Z" fill="{color}"/>')
    label(36,7.8,'SEVER',1.65,muted,True,'middle')
    label(36,53.0,'PŘÍLIV    /    72 × 56 m',1.8,muted,True,'middle')
    add('</g>')
    label(825,205,'Výjezdy na obvod',27,white,True)
    for i,p in enumerate(focus):
        y = 257+i*83
        door = p['exit']
        count = sum(t['exit']==door for t in paths)
        label(825,y,door+'   '+('Západ' if i==0 else 'Východ'),23,colors[door],True)
        label(1309,y,f'{count} / {len(paths)}',24,white,True,'end')
        label(825,y+29,'Nejdelší výjezd   '+number(p['ticks']/60)+' s    ·    '+p['game']+'    /    život '+str(p['life']),17,muted)
    add('<path d="M825 406 H1309" stroke="#496575"/>')
    label(825,454,'Pobyt v hluboké vodě',27,white,True)
    label(825,485,'Součet sekund tří botů při plné hladině',18,muted)
    scale = 317 / max(v['deep']/4 for v in summary['baseline'].values())
    for i,mode in enumerate('FT'):
        y = 531+i*119
        label(825,y,['Každý proti všem','Týmový souboj'][i],19,white,True)
        for j,data in enumerate((summary['baseline'][mode],mixed[f'M{mode}4W']['regulation'])):
            top = y+16+j*32
            color = [muted,colors['R1']][j]
            value = data['deep']/4
            label(825,top+15,['B','C'][j],17,color,True)
            add(f'<rect x="861" y="{top}" width="317" height="16" rx="3" fill="#203849"/>')
            add(f'<rect x="861" y="{top}" width="{value*scale:.2f}" height="16" rx="3" fill="{color}"/>')
            label(1309,top+15,number(value)+' s',18,color,True,'end')
    add('<path d="M52 770 H1309" stroke="#496575"/>')
    label(52,810,'Čáry sledují dokončené výjezdy. Bod označuje začátek zvýrazněné cesty, přerušovaný obrys most nad jímkou.',18,white)
    label(52,844,'Server zaznamenal polohy 4× za sekundu. Graf srovnává jedno desetiminutové kolo na verzi a režim, bez lidských hráčů.',18,muted)
    add('</g></svg>')
    output.write_text('\n'.join(chunks)+'\n',encoding='utf-8')


EXTRA = [f'S{mode}{size}{water}' for size in '247' for mode in 'FT' for water in 'DW'] + ['SF4W1','SF4W5']


REGULAR = ['RF8W','RT8W']


def log_name(name):
    if name[0]=='R':
        return 'cComp'+name[1]
    return 'cs'+name[1:] if name[0]=='S' else 'cp'+name


def run_all(args):
    """Run sequentially on modest machines. Reuse an existing measurement only if it passed."""
    args.logs.mkdir(exist_ok=True,parents=True)

    def test(name, exe, options):
        path = args.logs/(name+'.log')
        if path.exists():
            if 'PASS' not in A['report'](path)[0]:
                raise RuntimeError(f'{path} is incomplete. Keep it for diagnosis and use a new directory.')
            return
        if not exe:
            raise RuntimeError('To measure B first, specify --before with the original 0.7 B executable')
        print(name, flush=True)
        cmd = [sys.executable,'-B','-u',str(ROOT/'Tools/Test-Bots.py'),str(exe),*options]
        with path.open('xb') as f:
            subprocess.run(cmd, check=True, stdout=f, stderr=subprocess.STDOUT,
                           env=dict(os.environ, PYTHONIOENCODING='utf-8'))

    for mode in 'FT':
        test('cBefore'+mode, args.before, ['--endurance','--cycle']+(['--teams'] if mode=='T' else []))
    for name in GAMES + EXTRA + REGULAR:
        kind,mode,size,water = name[:4]
        clients = int(size) if kind=='P' else 4 if kind=='R' else 1
        bots = int(size) if kind=='S' else int(size)-clients
        flags = ['--dry','--clients',str(clients),'--bots',str(bots),'--level',name[4:] or '3']
        flags += ['--exercise'] if kind=='S' else ['--complete']
        if kind=='M':
            flags.append('--endurance')
        if mode=='T':
            flags.append('--teams')
        if water=='W':
            flags.append('--cycle')
        if name=='RT8W':
            flags.append('--impaired')
        test(log_name(name), args.game, flags)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('logs', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--game', type=Path, help='Run missing matches with this 0.7 C binary')
    parser.add_argument('--before', type=Path, help='0.7 B binary for remeasuring the baseline')
    args = parser.parse_args()
    if not __debug__:
        parser.error('Do not disable assertions')
    if args.game:
        run_all(args)
    args.out.mkdir(exist_ok=True,parents=True)
    games, pads, tracks = [], [], []
    baseline = {m:reference(*A['report'](args.logs/f'cBefore{m}.log')) for m in 'FT'}
    for name in GAMES + EXTRA + REGULAR:
        file = log_name(name)
        game, records, paths = analyze(name, *A['report'](args.logs/(file+'.log')))
        games.append(game)
        tracks.extend(dict(game=name, **p) for p in paths)
        for i in range(1,15):
            rows = [r for r in records if r['pad']==i]
            pads.append(dict(game=name, pad=f'S{i}', **A['reduce_lives'](rows),
                             quick_bot=sum(r['quick_bot'] for r in rows),
                             quick_before_gun=sum(r['quick_before_gun'] for r in rows),
                             quick_los=sum(r['quick_los'] for r in rows),
                             quick_front=sum(r['quick_front'] for r in rows)))
    assert {t['exit'] for t in tracks} == {'R1','R2'}
    summary = dict(baseline=baseline, games=games, paths=tracks)
    (args.out/'mereni.json').write_text(json.dumps(dict(baseline=baseline,games=games),indent=1)+'\n',encoding='utf-8')
    (args.out/'trasy.jsonl').write_text(''.join(json.dumps(track)+'\n' for track in tracks),encoding='utf-8')
    write_csv(args.out/'starty.csv', pads)
    draw(summary, args.out/'unik.svg')
    print(len(games),'matches,',len(tracks),'completed escapes')


if __name__ == '__main__':
    main()
