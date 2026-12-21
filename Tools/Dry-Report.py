"""Assemble a local offline comparison from --render and Dry-Matches outputs."""
import argparse
import html
import json
from pathlib import Path
import shutil

PAGE="""<!doctype html>
<html lang="cs"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Příliv / Suchá mapa / Eternal Arena</title>
<style>
*{box-sizing:border-box}body{margin:auto;max-width:1230px;padding:2vw 4vw 6vw;background:#091622;color:#eff8ff;font:16px/1.55 'Segoe UI',sans-serif}
nav,header,.bar{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
nav{padding:14px 0;border-bottom:1px solid #2f4d5c}a{color:#70e7d8;text-underline-offset:4px}
nav strong,small{font:700 13px/1.5 Consolas,monospace;letter-spacing:.11em;color:#ffb36b}
h1,h2{line-height:1.04;letter-spacing:-.04em}h1{font-size:clamp(42px,6.4vw,86px);margin:14px 0}h2{font-size:clamp(27px,4vw,42px);margin:0 0 16px}
section,header{padding:34px 0 20px}p{color:#bfd2df;max-width:85ch;margin:12px 0}
header p{max-width:40ch}strong{color:#fff}.plate{position:relative;overflow:hidden;aspect-ratio:16/9;background:#152838;border-radius:8px}
img{width:100%;display:block}.plate img{position:absolute;inset:0}.plate img+img{clip-path:inset(0 0 0 60%)}
#split{position:absolute;top:0;bottom:0;left:60%;width:2px;background:#fff}
select,button{cursor:pointer;background:#163747;color:white;border:1px solid #467286;padding:9px 14px;border-radius:5px;font:inherit}
input{width:100%;accent-color:#69dfd4;cursor:ew-resize}
.bar{margin:12px 0}.scroll{overflow:auto}table{width:100%;white-space:nowrap;border-collapse:collapse;font-variant-numeric:tabular-nums}
td,th{padding:.52em .7em;border-bottom:1px solid #294454;text-align:right}th{color:#74e6d6}td:first-child,th:first-child{text-align:left}
tr:hover td{background:#12313e}details{margin-top:22px;padding:15px 0;border-top:1px solid #294454}summary{cursor:pointer;font-weight:bold}
:focus-visible{outline:3px solid #ffbc70}small{display:block}footer{margin-top:36px}
@media print{body{padding:0;background:white}body,p,strong,td,th,a,small{color:black}select,button,input,nav{display:none}.plate{break-inside:avoid}section+section{break-before:page}.scroll{overflow:visible}table{font-size:10pt}tr{break-inside:avoid}}
</style>
<nav><strong>ETERNAL ARENA &nbsp; / &nbsp; 0.7 A</strong><a href="#trasy">Průchody</a><a href="#starty">Starty</a><a href="#hra">Zápasy</a></nav>
<header><div><small>PŘÍLIV &nbsp; / &nbsp; SUCHÁ MAPA</small><h1>Pod hranou mostu</h1></div>
<p>Most má dva přístupy. Z prostoru W3 lze po otočení hlídat oba, ale u výjezdů z jímky zbývá velká část cesty skrytá. Zkus pohled proti kolizím.</p></header>
<div class="bar"><label>Stanoviště &nbsp; <select id="camera">@OPTIONS@</select></label>
<div><button id="prev" aria-label="Předchozí pohled">←</button> <button id="next" aria-label="Další pohled">→</button></div>
<span id="pos"></span></div>
<div class="plate"><img id="scene" alt="Příliv v Unreal Engine"><img id="depth" alt="Vzdálenost kolizní překážky"><div id="split"></div></div>
<input type="range" min="0" max="100" value="60" aria-label="Podíl vykreslené scény" id="reveal">
<div class="bar"><a id="raw">Herní obraz 1920 × 1080 ↗</a><span>105° &nbsp; / &nbsp; 16 ∶ 9</span><a id="mask">Kolize 480 × 270 ↗</a></div>
<p>Posuvníkem odkryješ první překážku na každém paprsku. Světlejší tyrkys je blíž, zlatá zvýrazňuje skok ve vzdálenosti. Obložení turbíny a další dekorace nemusí kopírovat fyzické stěny. Kamery při letu mají pro srovnání pevný sklon −22°.</p>
<section id="trasy"><small>01 &nbsp; / &nbsp; 60 KROKŮ ZA SEKUNDU</small><h2>Stejná cesta z obou stran</h2>
<p>Z klidu až do poslední brány. Znaménko + drží směr návrhu. Vnější okruh obsahuje dvacet bran a vyžaduje nejvíc změn směru.</p>
@RUNS@
<details><summary>Průchody branami v krocích</summary><p>@GATES@</p></details>
<p><a href="steps.csv">Vstupy a poloha chodidel</a> · <a href="summary.json">Kamery, starty a odchylky</a> · <a href="sight.csv">Zorná pole z W3</a></p></section>
<section id="starty"><small>02 &nbsp; / &nbsp; 14 STARTŮ</small><h2>Čas ke krytu a zbrani</h2>
<p>První čtyři sloupce popisují pevnou scénu. Kryt znamená 15 kroků mimo dohled nejbližšího viditelného startu. Pomlčka značí, že do 2,25 s nebyl při přímém běhu nalezen. Čas zbraně měří sběr na volném stanovišti.</p>
@SPAWNS@
<p>Poslední dva sloupce ukazují skutečné návraty v šesti automatizovaných kolech. Vystavení znamená přímý výhled alespoň jednoho soupeře. U malých vzorků je důležitý jmenovatel. <a href="lives.csv">Jednotlivé životy</a></p></section>
<section id="hra"><small>03 &nbsp; / &nbsp; MÍSTNÍ SÍŤOVÁ SIMULACE</small><h2>Šest zápasů na Přílivu</h2>
<p>F znamená každý proti všem, T označuje týmovou hru. Zápasy proběhly na jediném PC s řízenými klienty a serverovými boty. V T8 přenos zahrnoval umělé zpoždění, ztráty i návrat hráče.</p>
@MATCHES@
<p>@TOTAL@</p><p><a href="matches.json">Souhrn měření</a> · <a href="openings.csv">Vstupy klienta po startu</a></p>
</section>
<footer><small>ETERNAL ARENA · PŘÍLIV · UE 5.9</small><p>Před rozhodnutím o geometrii ještě zbývá lidská zkouška.</p></footer>
<script>
const $=id=>document.getElementById(id), cam=$('camera'), shots=@VIEWS@;
function show(){
 const key=cam.value, [x,y,z]=shots[key];
 $('scene').src=$('raw').href=key+'.png';
 $('depth').src=$('mask').href=key+'.depth.png';
 $('pos').textContent='Oko v mapě · '+[y,-x,z].map(n=>(n/100).toLocaleString('cs-CZ')).join(' / ')+' m';
}
cam.onchange=show;
for(const [id,n] of [['prev',-1],['next',1]])$(id).onclick=()=>{cam.selectedIndex=(cam.selectedIndex+n+cam.length)%cam.length;show()};
$('reveal').oninput=e=>{const left=e.target.value+'%';$('split').style.left=left;$('depth').style.clipPath='inset(0 0 0 '+left+')'};
cam.value='W3';show();
</script></html>"""


def table(head,rows):
    def row(items,tag):
        return '<tr>'+''.join(f'<{tag}>'+html.escape(str(i))+f'</{tag}>' for i in items)+'</tr>'
    return '<div class="scroll"><table><thead>'+row(head,'th')+'</thead><tbody>'+''.join(
        row(items,'td') for items in rows)+'</tbody></table></div>'


def sec(t):
    return f'{t/60:.3f}'.replace('.',',')+' s'


def make(src,stats,dst):
    data=json.loads((src/'summary.json').read_text(encoding='utf-8'))
    live=json.loads((stats/'matches.json').read_text(encoding='utf-8'))
    dst.mkdir(parents=True,exist_ok=False)
    for folder,names in ((src,['summary.json','sight.csv','steps.csv']),
                         (stats,['matches.json','lives.csv','openings.csv'])):
        for name in names:
            shutil.copyfile(folder/name,dst/name)
    options=''
    for k in data['views']:
        assert k.replace('-','').isalnum()
        for ext in ('.png','.depth.png','.u16'):
            shutil.copyfile(src/(k+ext),dst/(k+ext))
        name={'under':'Pod mostem','R1':'R1 · západ','R2':'R2 · východ','W3':'W3 · k moři',
              'B1':'B1 · turbína'}.get(k,k.replace('piston','Píst').replace('-',' · krok '))
        options+=f'<option value="{k}">{name}</option>'
    routes=[]
    gates=[]
    r=data['runs']
    for k in ('outer','inner','west','east','bridge','detour'):
        a,b=[r[k+i] for i in '+-']
        routes.append([k,len(a['gates']),sec(a['ticks']),sec(b['ticks']),a['touches']+b['touches']])
        for i in '+-':
            gates.append(k+i+' &nbsp; '+', '.join(map(str,r[k+i]['gates'])))
    pads=[]
    for k,p in live['pads'].items():
        v=r[k]
        seen,front,near=v['sight']
        cover='skrytý' if not near else sec(v['cover'][0]) if v['cover'][0] else '—'
        pads.append([k,str(seen.bit_count())+'/13',cover,'W'+str(v['gun'][1])+' · '+sec(v['gun'][0]),
                     str(p['los'])+'/'+str(p['n']),str(p['quick'])+'/'+str(p['n'])])
    matches=[]
    for m in live['matches']:
        score=' ∶ '.join(map(str,m['teams'])) or str(max(m['scores']))
        matches.append([m['id'],str(m['clients'])+' + '+str(m['bots']),sec(m['ticks']),score,
                        str(m['rtt_ms']).replace('.',',')+' ms',m['boards']])
    t=live['total']
    total=f"Z {t['n']} hodnotitelných návratů skončilo {t['quick']} smrtí do tří sekund. Počáteční rozestavení a vstupy do rozehraného kola jsou zvlášť."
    page=PAGE.replace('@OPTIONS@',options).replace('@VIEWS@',json.dumps(data['views']))
    page=page.replace('@RUNS@',table(['Trasa','Brány','Směr +','Směr −','Dotyky stěn'],routes))
    page=page.replace('@SPAWNS@',table(['Start','Výhled','Kryt','Sběr','Vystavení','Úmrtí ≤ 3 s'],pads))
    page=page.replace('@MATCHES@',table(['Kolo','Klienti + boti','Délka','Vítěz / týmy','RTT','Shody tabulek'],matches))
    (dst/'index.html').write_text(page.replace('@GATES@','<br>'.join(gates)).replace('@TOTAL@',total),encoding='utf-8')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('render','stats','output'):
        parser.add_argument(name,type=Path)
    a=parser.parse_args()
    make(a.render,a.stats,a.output)
