"""Repeatable tests on the packaged UE game. Only this process' submix is captured."""
from array import array
import argparse
import math
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import wave

ROOT=Path(__file__).resolve().parents[1]
AUDIO='-ini:Engine:[Audio]:UnfocusedVolumeMultiplier=1.0'


def run(exe,folder,label,*extra):
    folder.mkdir(exist_ok=True,parents=True)
    log=folder/(label+'.log')
    opts=['-unattended','-nosplash','-NoMessaging','-nop4','-NoLiveCoding',
          '-NoScreenMessages','-RenderOffscreen','-ForceRes','-windowed',
          '-ResX=1920','-ResY=1080','-ExecCmds=t.MaxFPS 90',AUDIO,
          f'-UserDir={folder}',f'-abslog={log}',*extra]
    subprocess.run([exe,*opts],cwd=ROOT,creationflags=subprocess.CREATE_NO_WINDOW,
                   check=True,timeout=80,stdout=subprocess.DEVNULL,stderr=subprocess.STDOUT)
    text=log.read_text(encoding='utf-8',errors='replace')
    assert not re.search('Fatal error|: Error: |Ensure condition failed|SOUND settings unavailable',text)
    return text


def preferences(exe,root):
    folder=root/'options'
    args=['-MenuCheck','-OptionTrial',f'-DuelShots={folder}']
    first=run(exe,folder,'write',*args)
    assert 'SOUND saved warning=0 steady=1' in first
    second=run(exe,folder,'read','-ReadOptions',*args)
    assert 'SOUND preferences passed' in second
    assert (folder/'Restored.png').stat().st_size>10000
    print('Menu, mute, keyboard, mouse, second process OK',flush=True)


def analyse(folder,mode):
    text=(folder/'test.log').read_text(encoding='utf-8',errors='replace')
    assert 'SOUND checks=10 errors=0' in text
    assert 'SOUND wav=1 channels=2' in text and 'clipped=0' in text
    assert 'SOUND wake seat=1' in text and 'drop=1' in text and 'SOUND wake seat=0' in text
    assert re.findall('SOUND under=(.)',text)==list('1010')
    assert len(re.findall('SOUND event=7 world=1 shadow=1 pan=1.000',text))==3
    assert len(re.findall('SOUND event=7 world=1 shadow=1 pan=-1.000',text))==3
    assert len(re.findall('SOUND event=7 world=1 shadow=0',text))==3
    assert 'event=37 world=1 shadow=1' in text and 'event=29 world=0' in text
    assert text.count('TIDE alarm ')==text.count('TIDE pulse ')==1
    assert text.count('SOUND event=25 ')==text.count('SOUND event=26 ')==int(mode in ('main','images'))
    assert text.count('SOUND event=36 ')==(2 if mode=='backup' else 0)
    if mode=='mute':
        assert 'warning=0 steady=1' in text and 'SOUND event=27 ' not in text
    else:
        assert 'SOUND event=27 ' in text
    files=list((folder/'Saved'/'Poslech').glob('Mix-*.wav'))
    assert len(files)==1
    with wave.open(str(files[0]),'rb') as src:
        hz=src.getframerate()
        assert src.getnchannels()==2 and src.getsampwidth()==2 and 34<src.getnframes()/hz<38
        samples=array('h',src.readframes(src.getnframes()))
    if sys.byteorder!='little': samples.byteswap()
    peak=max(abs(min(samples)),max(samples))/32768
    assert .12<peak<.995
    def segment(t,d):
        return samples[2*round(t*hz):2*round((t+d)*hz)]
    def rms(v): return math.sqrt(sum(x*x for x in v)/len(v))/32768
    def db(x): return 20*math.log10(max(1.e-9,x))
    def pan(t):
        v=segment(t,.58)
        return db(rms(v[::2]))-db(rms(v[1::2]))
    def tone(t,d,f):
        v=segment(t,d)
        w=2*math.pi*f/hz
        a=b=0
        for i in range(len(v)//2):
            x=.5*(v[2*i]+v[2*i+1])
            a+=math.sin(i*w)*x
            b+=math.cos(i*w)*x
        return db(4*math.hypot(a,b)/len(v)/32768)
    mono=array('h',((l+r)//2 for l,r in zip(samples[::2],samples[1::2])))
    loss=db(rms(mono))-db(rms(samples))
    right,left=pan(6.23),pan(8.23)
    levels=[tone(11.57,1.28,660),tone(11.57,1.28,880),tone(16.03,.86,1100),tone(11.57,1.28,960)]
    print(mode, 'seconds %.3f peak %.4f mono %+.2f dB; L/R %+.2f, %+.2f dB; warning 660/880/1100/fallback 960 dBFS' %
          (len(samples)/2/hz,peak,loss,right,left),*[round(v,1) for v in levels],flush=True)
    assert -3.1<loss<=0
    assert right<-1 and left>1
    if mode in ('main','images'): assert min(levels[:3])>-44
    if mode=='backup': assert levels[-1]>-48
    if mode=='mute': assert max(levels)<-52
    if mode=='main':
        # The main take has no screenshot stalls. Check the actual waveform in
        # 20 ms bins, independent of the UE event log and absolute mix latency.
        def first(f,start,duration):
            for i in range(round(duration/.02)):
                at=start+i*.02
                if tone(at,.02,f)>-24: return at
            raise AssertionError(f'missing pulse at {f} Hz')
        a=first(660,11.45,1.1)
        b=first(880,11.81,1.1)
        c=first(1100,15.95,1.1)
        assert .28<b-a<.42 and 4.35<c-a<4.64
        # A nearby unobstructed burst with footsteps vs. the far hidden burst.
        # This is a joint distance, geometry and mix comparison, not wall loss.
        levels=[db(rms(segment(t,.57))) for t in (6.23,8.23,10.23)]
        assert levels[2]>max(levels[:2])+4
        print('Pulses in WAV (s)',*[round(x,3) for x in (a,b,c)],
              'burst RMS dBFS',*[round(x,2) for x in levels],flush=True)
        # The confirmation (1319 + 1976 Hz) is not filtered with the underwater bed.
        # Require both partials in the same 20 ms bin, above the nearby electrical noise.
        def hit_band(t):
            return min(tone(t,.02,f) for f in (1319,1976))
        peak_hit,when=max((hit_band(22.82+i*.01),22.82+i*.01) for i in range(60))
        background=max(hit_band(when-.20+i*.01) for i in range(16))
        print('Underwater confirmation',round(when,2),'s, weaker partial',round(peak_hit,2),
              'vs preceding bins',round(background,2),'dBFS',flush=True)
        assert peak_hit>-26 and peak_hit-background>15
    if mode=='images': assert len(list((folder/'pics').glob('Poslech-*.png')))==13


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game',type=Path)
    parser.add_argument('--mode',choices=('menu','main','images','mute','backup','all'),default='all')
    parser.add_argument('--read',type=Path,help='Re-evaluate a single captured walk')
    args=parser.parse_args()
    if not __debug__: parser.error('Assertions must be enabled')
    if args.read:
        analyse(args.read,args.mode)
    else:
        exe=args.game.resolve(strict=True)
        base=ROOT/'Generated'
        base.mkdir(exist_ok=True)
        out=Path(tempfile.mkdtemp(prefix='sound-',dir=base))
        print(out,flush=True)
        if args.mode in ('all','menu'): preferences(exe,out)
        for k,flags in [('main',[]),('images',[]),('mute',['-Gentle','-WarningLevel=0','-TestFallback']),
                        ('backup',['-TestFallback'])]:
            if args.mode not in ('all',k): continue
            folder=out/k
            if k in ('images','mute'): flags.append(f'-WalkShots={folder/"pics"}')
            run(exe,folder,'test','-SoundWalk','-SoundCheck','-RecordWalk',*flags)
            analyse(folder,k)
    print('SOUND PASS')
