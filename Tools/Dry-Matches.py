"""Reduce --dry logs to anonymous per-life data. Never copy account IDs or paths."""
import argparse
import csv
from collections import Counter
import json
from pathlib import Path
import re
from statistics import median, mean

ROOT = Path(__file__).resolve().parents[1]
LABELS = ['F2','T2','F4','T4','F8','T8']


def report(path):
    raw = path.read_bytes()
    text = raw.decode('utf-16' if raw.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig',errors='replace')
    server = (Path(text.splitlines()[0])/'server.log').read_text(encoding='utf-8',errors='replace')
    return text,server


def rows(log,key):
    return [s.split() for s in re.findall('DRY '+key+r' (.+)',log)]


def openings(logs,dst):
    with (dst/'openings.csv').open('w',newline='',encoding='utf-8') as f:
        writer=csv.writer(f,lineterminator='\n')
        writer.writerow('id start frame yaw pitch forward right keys weapon x_mm y_mm z_mm grounded'.split())
        for label,(_,log) in logs.items():
            first,life,start,*_=next(row for row in rows(log,'enter') if row[3]=='0')
            inputs=[row for row in rows(log,'input') if row[1]==life]
            assert inputs and all(int(row[0])==int(first)+i for i,row in enumerate(inputs))
            for frame,_,slot,*data in inputs:
                assert slot=='0'
                writer.writerow([label,'S'+start,frame,*data])
            print(label,'client steps',len(inputs))


def summarize(label, text, log, *, exercise=False):
    assert ('EXERCISE PASS' if exercise else 'BOTS PASS') in text and 'confined slots []' in text
    start,finish=[int(re.search(fr'FFA phase={phase} tick=\d+ frame=(\d+)',log)[1]) for phase in (3,7)]
    by_life={}
    for fields in rows(log,'enter'):
        t,life,pad,seat,bot,team,repeat,enemies,seen,front=map(int,fields)
        if start<t<=finish:
            assert life not in by_life
            by_life[life]=dict(match=label,life=life,pad=pad,seat=seat,level=bot,team=team,
                repeat=repeat,frame=t,enemies=enemies,los=seen,front=front,
                gun='',gun_tick='',end='',age=finish-t+1,credit='',bridge='',eligible=0,quick=0)
    left={int(life) for t,life in rows(log.split('FFA phase=7 ')[0],'leave') if int(t)<=finish}
    for t,life,source,target,x,y,z in rows(log,'down'):
        if int(life) not in by_life or int(t)>finish:
            continue
        r=by_life[int(life)]
        assert not r['end'] and int(target)==r['seat']
        kind='left' if int(life) in left else 'self' if source==target else 'frag'
        r.update(end=kind,age=int(t)-r['frame']+1,credit=int(source))
        if kind=='frag':
            r['bridge']=int(-3600<=float(x)<=-2000 and 4200<=float(y)<=5000 and abs(float(z)-800)<10)
    pickups=Counter()
    for t,life,item in rows(log,'pickup'):
        if int(life) in by_life and int(t)<=finish:
            pickups[item]+=1
            r=by_life[int(life)]
            if item.startswith('W') and not r['gun']:
                r.update(gun=item,gun_tick=int(t)-r['frame']+1)
    for r in by_life.values():
        r['eligible']=int(r['repeat'] and (r['age']>=180 or r['end'] in ('frag','self')))
        r['quick']=int(r['eligible'] and r['end'] in ('frag','self') and r['age']<=180)
    deck=Counter()
    previous={}
    for t,life,x,y,speed,mask in rows(log,'deck'):
        if not start<int(t)<=finish:
            continue
        deck['frames']+=1
        prev,count=previous.get(life,(0,0))
        count=(count+1 if prev==int(t)-1 else 1) if float(speed)<=10 else 0
        previous[life]=(int(t),count)
        deck['holds']+=int(count==30)
        for group in ('all','still') if count>=30 else ('all',):
            deck[group]+=1
            deck[group+'_pit']+=int(int(mask)&3==3)
            deck[group+'_access']+=int(int(mask)&12==12)
    lengths=list(map(float,re.findall(r'BOT RTT i=\d+ ms=([\d.]+)',log)))
    boards=re.findall(r'matched boards (\d+) full (\d+)',text)
    team=re.search(r'TDM final a=(-?\d+) b=(-?\d+)',log)
    scores=list(map(int,re.findall(r'FFA final id=\d+ score=(-?\d+)',log)))
    assert len(scores)==int(label[1])
    wire=re.search(r'WIRE (\d+) lost (\d+) duplicate (\d+) delayed (\d+) mean ms ([\d.]+) bytes \[(.*?)\]',text)
    net={}
    if wire:
        net=dict(total=int(wire[1]),lost=int(wire[2]),dup=int(wire[3]),late=int(wire[4]),
                 delay_ms=float(wire[5]),max_bytes=list(map(int,wire[6].split(','))))
    assert exercise or lengths
    players=int(label[1])
    m=dict(id=label,clients=4 if players==8 else 1,bots=4 if players==8 else players-1,
           skill=4 if players==2 else 3,ticks=finish-start,scores=scores,
           teams=list(map(int,team.groups())) if team else [],boards=sum(int(a) for a,b in boards),
           full_boards=sum(int(b) for a,b in boards),rtt_n=len(lengths),rtt_ms=round(mean(lengths),2) if lengths else None,
           wire=net,deck=deck,pickups=pickups)
    return m,list(by_life.values())


def reduce_lives(lives):
    eligible=[r for r in lives if r['eligible']]
    pickups=[r['gun_tick'] for r in eligible if r['gun']]
    return dict(all=len(lives),repeat=sum(r['repeat'] for r in lives),n=len(eligible),
                quick=sum(r['quick'] for r in eligible),los=sum(r['los']>0 for r in eligible),
                front=sum(r['front']>0 for r in eligible),guns=len(pickups),
                median_tick=median(pickups) if pickups else None,
                frags=sum(r['end']=='frag' for r in lives),bridge=sum(r['bridge']==1 for r in lives))


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('prefix',type=Path,help='e.g. Generated/ref for refF2.log through refT8.log')
    parser.add_argument('output',type=Path,help='new directory')
    args=parser.parse_args()
    logs={k:report(Path(str(args.prefix)+k+'.log')) for k in LABELS}
    matches=[]
    lives=[]
    for label,(text,log) in logs.items():
        match,spawn=summarize(label,text,log)
        match.update(reduce_lives(spawn))
        matches.append(match)
        lives.extend(spawn)
        print(label,match['ticks'],match['teams'] or max(match['scores']),match['boards'],match['rtt_ms'])
    args.output.mkdir(parents=True,exist_ok=False)
    openings(logs,args.output)
    result=dict(matches=matches,total=reduce_lives(lives),
                pads={f'S{i}':reduce_lives([r for r in lives if r['pad']==i]) for i in range(1,15)})
    print(result['total'])
    (args.output/'matches.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
    with (args.output/'lives.csv').open('w',newline='',encoding='utf-8') as f:
        writer=csv.DictWriter(f,fieldnames=lives[0].keys(),lineterminator='\n')
        writer.writeheader()
        writer.writerows(lives)


if __name__=='__main__':
    main()
