"""Test the executable's local guided tour, game submix and reduced-flash view."""
from array import array
import argparse
from collections import Counter
import math
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import wave

ROOT=Path(__file__).resolve().parents[1]


def verify(folder,mode):
    text=(folder/'tour.log').read_text(encoding='utf-8',errors='replace')
    assert not re.search('Fatal error|: Error: |Ensure condition failed|DUEL connected|DUEL ready',text)
    picks=re.findall(r'GEAR accepted id=(\d+) kind=(\d+) owner=(\d+) life=(\d+) seq=(\d+)',text)
    assert picks and [int(x[0]) for x in picks]==list(range(1,len(picks)+1))
    kinds=Counter(int(p[1]) for p in picks)
    assert kinds[17]==16 and kinds[11]==2 and kinds[5]==1 and kinds[6]==1
    assert kinds[15]==kinds[16]==kinds[4]==1
    impulses=re.findall(r'GEAR impulse life=(\d+) seq=(\d+) mode=(\d+)',text)
    own=[(life,seq,kind) for _,kind,slot,life,seq in picks
         if slot=='0' and int(kind) in (0,1,2,3,4,11,12,13,14)]
    assert own==impulses and len(own)==len(set(own))
    assert {int(x[-1]) for x in impulses}=={0,1,2,3,4,11,12,13,14}
    frames=re.findall(r'GEAR frame=(\d+) t=[\d.]+ tool=(\d+) wet=(\d+) shield=(\d+) ready=(\d+) live=(\d+)',text)
    shots=49 if mode=='small' else 29
    assert [int(r[0]) for r in frames]==list(range(1,shots+1))
    assert frames[11][-1]=='0' and frames[12][-1]==frames[13][-1]=='1' and frames[14][-1]=='0'
    assert [int(r[3]) for r in frames[24:29]]==[0,50,50,50,50]
    assert [int(r[4])>0 for r in frames[24:29]]==[False,True,True,False,False]
    assert [int(r[2]) for r in frames[24:29]]==[0,0,0,0,1]
    if mode!='mix':
        extent=(960,540) if mode=='small' else (1920,1080)
        files=list((folder/'Shots').glob('Zbrane-*.png'))
        assert len(files)==shots
        for p in files:
            assert struct.unpack('>II',p.read_bytes()[16:24])==extent and p.stat().st_size>50000
        print('Images',len(files),extent)
    if mode=='small':
        assert 'warning=0 steady=1' in text and 'SOUND event=' not in text
        assert [int(r[1]) for r in frames[29:]]==[w for w in range(4) for _ in range(5)]
    else:
        counts=Counter(map(int,re.findall('SOUND event=(\\d+) ',text)))
        assert all(counts[k] for k in (7,8,9,10,11,12,13,16,17,18,19,24))
        assert counts[40]==1 and counts[41]==3 and counts[23]==counts[22]==1
        assert len(re.findall(r'SOUND event=16 world=0',text))==1
        assert re.search(r'SOUND event=40 world=1',text)
        if mode=='mix':
            assert 'SOUND wav=1 channels=2' in text and 'clipped=0' in text
            wav,=(folder/'Saved'/'Poslech').glob('Mix-*.wav')
            with wave.open(str(wav),'rb') as src:
                hz=src.getframerate()
                assert hz==48000 and src.getnchannels()==2 and src.getsampwidth()==2
                data=array('h',src.readframes(src.getnframes()))
            if sys.byteorder!='little': data.byteswap()
            duration=len(data)/(2*hz)
            peak=max(abs(min(data)),max(data))/32768
            assert 34<duration<38 and .1<peak<.995
            def rms(seq):
                return 10*math.log10(sum(x*x for x in seq)/len(seq)/32768**2)
            ms=rms(data)
            mono=rms([(x+y)*.5 for x,y in zip(data[::2],data[1::2])])
            assert mono-ms > -4 and all(rms(data[n::2])>-50 for n in (0,1))
            # Measure the actual stereo bus, not the peak of an isolated sample.
            # The audio device may start a few buffers before/after the tour clock.
            def loudness(t,d):
                v=data[2*round(t*hz):2*round((t+d)*hz)]
                return 10*math.log10(sum(x*x for x in v)/len(v)/32768**2+1.e-12)
            for i,label in enumerate(('Spona A','Spona B','Pist A','Pist B','Hreben A','Hreben B','Vreteno A','Vreteno B','Boost')):
                center=1.47+4*(i//2)+1.6*(i%2) if i<8 else 17.35
                active,when=max((loudness(center+.005*j,.04),center+.005*j) for j in range(-32,37))
                lead=loudness(center-.39,.18)
                print('Bus',label,round(when,3),round(active,1),round(lead,1),round(active-lead,1))
                assert active-lead>6.,label
            print('UE stereo',round(duration,3),'s peak',round(peak,5),'RMS',round(ms,2),'mono delta',round(mono-ms,3))
    print('GEAR PASS',mode,'unique events',len(picks),'discharges',len(own),'rays',kinds[17]+kinds[11])


if __name__=='__main__':
    if not __debug__: raise RuntimeError('Assertions required')
    p=argparse.ArgumentParser()
    p.add_argument('game',type=Path)
    p.add_argument('--mode',choices=('images','small','mix'),default='images')
    p.add_argument('--read',type=Path,help='Revalidate a previous run with the matching mode')
    args=p.parse_args()
    if args.read:
        verify(args.read,args.mode)
        sys.exit(0)
    base=ROOT/'Generated'
    base.mkdir(exist_ok=True)
    dest=Path(tempfile.mkdtemp(prefix='gear-'+args.mode+'-',dir=base))
    print(dest,flush=True)
    small=args.mode=='small'
    opts=['-unattended','-nosplash','-NoMessaging','-nop4','-NoLiveCoding','-NoScreenMessages',
          '-RenderOffscreen','-ForceRes','-windowed','-ExecCmds=t.MaxFPS 90','-ArsenalWalk','-SoundCheck',
          '-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0',f'-abslog={dest}/tour.log',f'-UserDir={dest}']
    opts+=['-ResX=960','-ResY=540','-NoSound','-WarningLevel=0','-Gentle','-ArsenalAudit'] if small else ['-ResX=1920','-ResY=1080']
    opts+=['-RecordWalk'] if args.mode=='mix' else [f'-WalkShots={dest}/Shots']
    subprocess.run([args.game.resolve(strict=True),*opts],cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
                   check=True,timeout=100,stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT)
    verify(dest,args.mode)
