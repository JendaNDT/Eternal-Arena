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
PLANS = dict(I=BASE, J=(*BASE, 'MF4D','MT4D','MF4W','MT4W','MF2W','MT2W'),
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
