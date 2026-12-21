"""Exercise the packaged menu using controller input in offscreen windows."""
import argparse
from pathlib import Path
import re
import socket
import subprocess
import tempfile
import time

ROOT=Path(__file__).resolve().parents[1]


def verify(exe,small=False,pair=False):
    base=ROOT/'Generated'
    base.mkdir(exist_ok=True)
    folder=Path(tempfile.mkdtemp(prefix='harbor-',dir=base))
    print(folder,flush=True)
    procs={}
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(('127.0.0.1',0))
        port=sock.getsockname()[1]

    def log(k):
        file=folder/(k+'.log')
        return file.read_text(encoding='utf-8',errors='replace') if file.exists() else ''

    def launch(k,*opts):
        p=subprocess.Popen([str(exe.resolve(strict=True)),'-unattended','-NoMessaging','-nop4',
            '-NoSaveConfig','-NoScreenMessages','-NoSound','-NoLiveCoding','-ForceRes','-windowed',
            '-RenderOffscreen',f'-UserDir={folder/k}',f'-abslog={folder/k}.log',f'-DuelPort={port}',
            '-ResX=960' if small else '-ResX=1920','-ResY=540' if small else '-ResY=1080',
            '-ExecCmds=t.MaxFPS 60',*opts],cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
            stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT)
        procs[k]=p

    def finish(k):
        assert procs[k].wait(timeout=85)==0,k
        text=log(k)
        assert not re.search('Fatal error|: Error: |Ensure condition failed|send retry',text),k
        return text

    try:
        launch('rules','-nullrhi','-DuelHost','-TeamPlay','-TeamChecks')
        checks=re.search(r'TDM checks=(\d+) errors=0',finish('rules'))
        assert checks and int(checks[1])>=121
        print('TDM rules',checks[0])
        launch('host','-MenuCheck',f'-DuelShots={folder}',*(['-MenuPair'] if pair else []))
        if pair:
            start=time.monotonic()
            while 'MENU play host=1 teams=1' not in log('host'):
                if procs['host'].poll() is not None or time.monotonic()-start>40:
                    raise RuntimeError('menu host failed')
                time.sleep(.1)
            launch('guest','-MenuCheck','-MenuGuest',f'-DuelShots={folder}')
        text=finish('host')
        assert 'MENU checks complete' in text
        assert re.findall('MENU cycle=(.)',text)==['1','0']
        assert re.findall('MENU play host=1 teams=(.) bots=3 level=3 lan=0',text)==['1','0']
        assert 'FFA phase=3 ' in text and 'TDM spawn' in text
        assert text.count('MENU page=0')>=4
        shots=['Front','Home','Map','Address','Roster','Leave']
        if pair:
            guest=finish('guest')
            assert 'MENU guest complete' in guest and 'DUEL connected slot=1 ' in guest
            assert text.count('FFA seated slot=1 id=5')==2
            assert 'DUEL leave slot=1' in text and guest.count('DUEL connected slot=1 ')==2
            shots+=['Guest']
        for pic in shots:
            p=folder/(pic+'.png')
            assert p.stat().st_size>10000,p
        print('MENU PASS',len(shots),'screens, pair',pair)
    finally:
        for p in procs.values():
            if p.poll() is None:
                p.terminate()
                p.wait(timeout=15)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('game',type=Path)
    parser.add_argument('--small',action='store_true')
    parser.add_argument('--pair',action='store_true')
    args=parser.parse_args()
    if not __debug__:
        parser.error('requires asserts')
    verify(args.game,args.small,args.pair)
