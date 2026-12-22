"""Verify the complete portable Win64 folder against UAT and emit a portable inventory."""
import argparse
import re
import hashlib
import json
from pathlib import Path
import subprocess as sp

ROOT = Path(__file__).resolve().parents[1]
MODULE = 'Source/EternalArena/'
ASSETS = 'Content/Art/'
INPUTS = ('Content', 'Source', 'Config', 'Design', 'Tools/WhiteCurrent', 'Tools/Play', 'EternalArena.uproject')

def check(good, what):
    if not good:
        raise ValueError(what)

def git(*args):
    return sp.check_output(['git', *args], cwd=ROOT, encoding='utf-8').strip()

def record(p):
    with p.open('rb') as f:
        h = hashlib.file_digest(f, 'sha256')
    return {'bytes':p.stat().st_size, 'sha256':h.hexdigest()}

def main():
    global ROOT
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('windows', type=Path, help='Portable Windows directory')
    parser.add_argument('archive', type=Path, help='Matching UAT archive Windows directory with File manifests')
    parser.add_argument('out', type=Path)
    parser.add_argument('--revision', default='HEAD', help='Source of the executable')
    parser.add_argument('--source', type=Path, default=ROOT, help='Exact build checkout, including Git line endings')
    parser.add_argument('--make-index', action='store_true', help='Add portable checksums after UAT verification')
    args = parser.parse_args()
    ROOT = args.source.resolve(strict=True)
    version = git('rev-parse','--verify',args.revision+'^{commit}')
    check(not git('diff','--name-only',version,'--',*INPUTS), 'Source does not match the build')
    paths = git('ls-tree','-r','--name-only',version,'--',*INPUTS).splitlines()
    tracked = {name:record(ROOT/name) for name in paths}
    for path in INPUTS:
        for f in (ROOT/path).rglob('*'):
            if f.is_file() and f.suffix.lower() not in ('.pyc','.tmp'):
                check(f.relative_to(ROOT).as_posix() in tracked, f)
    for name in tracked:
        if name.startswith('Content/'):
            with (ROOT/name).open('rb') as f:
                check(f.read(4)==b'\xc1\x83\x2a\x9e',name+' is not a UE package')
    project = json.loads((ROOT/'EternalArena.uproject').read_text(encoding='utf-8'))
    check(project['EngineAssociation']=='5.9', 'Engine')
    build = (ROOT/MODULE/'EternalArena.Build.cs').read_text()
    settings = (ROOT/'Config/DefaultGame.ini').read_text(encoding='utf-8')
    check('/Game/Maps/L_Priliv' in settings and '/Game/Art' in settings and 'CulturesToStage=en' in settings
          and 'CulturesToStage=cs' in settings and 'bUseIoStore=True' in settings, 'Cook settings')
    staged = {line.split('\t')[0].replace('\\','/') for line in
              (args.archive/'Manifest_UFSFiles_Win64.txt').read_text(encoding='utf-8-sig').splitlines()}
    design = {'Design/'+s+'.json' for s in ('Classic','Priliv','Priliv.nav','Bots','Priliv.returns')}
    check(set(re.findall(r'\$\(ProjectDir\)/(Design/.*?\.json)',build))==design,'RuntimeDependencies')
    cooked = sorted(design | {p for p in paths if p.startswith('Content/')})
    for name in cooked:
        check('EternalArena/'+name in staged, 'Missing in UFS '+name)
    check({n for n in staged if n.startswith('EternalArena/Design/')}=={'EternalArena/'+p for p in design},
          'Unplanned design in build')
    for shader in ('Shell','Glass','Ocean','Lagoon','Sky'):
        check(ASSETS+'M_Current'+shader+'.uasset' in cooked and
              'Tools/WhiteCurrent/'+shader+'.hlsl' in paths, shader)
    portable = {}
    # UE ships a generic DX cache diagnostic containing a literal <username>.
    # Match the path prefix through chunk boundaries, exempt only this exact example.
    examples = [r'c:\users\<username>\appdata\local'.encode(code)
                for code in ('ascii','utf-16le')]
    markers = [m.encode(code) for m in ('\\users\\','/users/') for code in ('ascii','utf-16le')]
    for f in sorted(args.windows.rglob('*')):
        if not f.is_file():
            continue
        name = f.relative_to(args.windows).as_posix()
        check(not set(f.parts).intersection({'Saved','Intermediate','DerivedDataCache','.git'})
              and f.suffix.lower() not in ('.pdb','.log','.dmp','.utrace')
              and not name.startswith('Manifest_'),name)
        if name == 'Soubory.json':
            continue  # verified below against every other byte in the delivery
        portable[name] = record(f)
        check(portable[name] == record(args.archive/name),name+' differs from UAT archive')
        with f.open('rb') as stream:
            tail = b''
            while chunk := stream.read(1024*1024):
                buffer = (tail+chunk).lower()
                for example in examples:
                    buffer = buffer.replace(example,b'')
                # Defer the final bytes so a split example is checked in full.
                edge = max(0,len(buffer)-100)
                check(all(buffer.find(m)<0 or buffer.find(m)>=edge for m in markers),
                      name+' has a user path')
                tail = buffer[edge:]
            check(not any(m in tail for m in markers),name+' has a user path')
    for f in args.archive.rglob('*'):
        rel = f.relative_to(args.archive)
        if not f.is_file() or 'Saved' in rel.parts or f.suffix.lower() in ('.log','.pdb') or f.name.startswith('Manifest_'):
            continue
        check(rel.as_posix() in portable, 'Missing dependency '+rel.as_posix())
    for name in paths:
        if name.startswith('Tools/Play/'):
            check(portable[Path(name).name] == tracked[name],name)
    exe = 'EternalArena/Binaries/Win64/EternalArena'
    shipping = exe+'-Win64-Shipping.exe' in portable
    check(shipping != (exe+'.exe' in portable), 'Require exactly one player executable')
    if shipping:
        check('Engine/Extras/Redist/en-us/vc_redist.x64.exe' in portable, 'Missing Visual C++ x64 runtime')
        if 'Tools/Play/Hlaseni.txt' in tracked:
            check({'0-START.txt','Hlaseni.txt','Jak-hrat.txt'} <= portable.keys(), 'Missing demo documentation')
            for n in ('0-START.txt','Hlaseni.txt','Jak-hrat.txt'):
                guide = (args.windows / n).read_text(encoding='utf-8-sig')
                check('F8' in guide and '0.7 O' in guide, 'Stale '+n)
            form = 'https://github.com/JendaNDT/Eternal-Arena/issues/new'
            links = re.findall(r'https://[^\s]+', (args.windows/'Hlaseni.txt').read_text(encoding='utf-8-sig'))
            check(links == [form[:-4], form], 'Wrong feedback links')
            check(form in (ROOT/MODULE/'Feedback.cpp').read_text(encoding='utf-8'), 'Wrong feedback site')
        check('Zkouska-dema.cmd' in portable and 'Overit-soubory.cmd' in portable, 'Missing demo checks')
    check('EternalArena.exe' in portable
          and 'NOTICES.txt' in portable and 'Tise.cmd' in portable, 'Windows package')
    for ext in ('.utoc','.ucas','.pak'):
        check('EternalArena/Content/Paks/EternalArena-Windows'+ext in portable,ext)
    if 'Overit-soubory.cmd' in portable:
        index = args.windows / 'Soubory.json'
        encoded = (json.dumps({n: p['sha256'] for n, p in portable.items()}, indent=2, sort_keys=True)+'\n').encode()
        if args.make_index:
            with index.open('xb') as f:
                f.write(encoded)
        check(index.read_bytes() == encoded, 'Wrong verification index')
        portable[index.name] = record(index)
    report = dict(revision=version, engine=project['EngineAssociation'], ufs=cooked,
                  source=tracked, windows=portable, total=sum(p['bytes'] for p in portable.values()))
    args.out.parent.mkdir(parents=True,exist_ok=True)
    args.out.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print('HANDOFF PASS',version,'source',len(paths),'UFS',len(cooked),'Win64',len(portable),'bytes',report['total'])

if __name__=='__main__':
    main()
