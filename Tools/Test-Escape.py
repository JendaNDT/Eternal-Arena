"""Run physical escape trials in the game. Development Win64 or UnrealEditor-Cmd."""
from pathlib import Path
import argparse
import collections
import csv
import json
import re
import socket
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
HEADER='skill case id required chosen ticks dry hp recovery reverse passed x_cm y_cm z_cm end_hp'.split()


def launch(game,folder,skill):
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1',0))
        port=sock.getsockname()[1]
    command=[str(game.resolve(strict=True))]
    if 'UnrealEditor' in game.name:
        command+=[str(ROOT/'EternalArena.uproject'),'-game',
                  '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False']
    command+=['-DuelHost',f'-DuelPort={port}','-unattended','-nullrhi','-NoSound','-NoMessaging',
              '-NoLiveCoding','-NoSaveConfig','-nosplash','-nop4','-TideCycle','-TideTest','-EscapeChecks',
              '-Bots=1',f'-BotLevel={skill}',f'-abslog={folder/str(skill)}.log']
    subprocess.run(command,check=True,timeout=150,cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
                   stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT)


def verify(folder):
    nav=json.loads((ROOT/'Design/Priliv.nav.json').read_text(encoding='utf-8'))
    floor={i for i,p in enumerate(nav['nodes']) if p[2]==0}
    assert len(floor)==48
    rows=[]
    seams=[]
    for skill in range(1,6):
        data=(folder/f'{skill}.log').read_text(encoding='utf-8',errors='replace')
        assert not re.search('Fatal error|: Error: |Ensure condition failed',data)
        group=[list(map(float,row.split())) for row in re.findall('ESC route (.*)',data)]
        bad=[r for r in group if not r[10]]
        print('level',skill,'failed',len(bad),bad[:4])
        assert f'ESC trials=303 errors=0 skill={skill}' in data and not bad and len(group)==303
        assert all(r[0]==skill and r[5]>0 and r[7]>0 and r[9]<2 for r in group)
        for k in (0,1):
            trials=[r for r in group if r[1]==k]
            assert {(r[2],r[3]) for r in trials}=={(i,j) for i in floor for j in (0,1)}
            assert all(r[7]==100 and r[3]==r[4] and r[13]>=396 for r in trials)
        for k in (2,3):
            assert {r[2] for r in group if r[1]==k}==floor
        assert sum(r[1]==4 and r[7]==18 for r in group)==1
        rows+=group
        seam=[list(map(float,row.split())) for row in re.findall('ESC seam (.*)',data)]
        assert len(seam)==16 and {(r[1],r[2]) for r in seam}=={(s,k) for s in (3,4) for k in range(8)}
        assert all(r[0]==skill and r[6]>0 for r in seam)
        seams+=seam
    with (folder/'landings.csv').open('w',newline='',encoding='utf-8') as f:
        out=csv.writer(f)
        out.writerow('skill ramp approach goal flat_tick heal_tick sloped locked recoveries passed x_cm y_cm'.split())
        out.writerows(seams)
    failures=[r for r in seams if not r[9] or not 0<r[4]<=75 or
              (r[1]==3 and (r[3]!=nav['sites']['H2'] or not 0<r[5]<240))]
    print('Bridge landings',len(seams),'failed',len(failures),'max ticks to flat',max(r[4] for r in seams),
          'max ticks to H2',max(r[5] for r in seams if r[1]==3))
    assert not failures,failures[:5]
    with (folder/'escapes.csv').open('w',newline='',encoding='utf-8') as f:
        out=csv.writer(f)
        out.writerow(HEADER)
        out.writerows(rows)
    for k in range(8):
        batch=[r for r in rows if r[1]==k]
        print('case',k,len(batch),'max ticks',max(r[5] for r in batch),'min hp',min(r[7] for r in batch),
              'doors',dict(collections.Counter(int(r[4]) for r in batch)),
              'recoveries',sum(r[8] for r in batch),'reversals',sum(r[9] for r in batch))
    print('ESCAPE PASS',len(rows))


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('game',type=Path)
    parser.add_argument('--read',type=Path)
    args=parser.parse_args()
    if not __debug__:parser.error('Do not disable assertions')
    (ROOT/'Generated').mkdir(exist_ok=True)
    directory=args.read or Path(tempfile.mkdtemp(prefix='escape-',dir=ROOT/'Generated'))
    print(directory,flush=True)
    if not args.read:
        for i in range(1,6):
            launch(args.game,directory,i)
    verify(directory)
