"""Static dry checks and isolated planning arithmetic. Nothing imported by the game."""
from pathlib import Path
import csv
import hashlib
import heapq
import json
import math
import runpy
import struct
import unittest

import priliv

ROOT=priliv.ROOT
BASE=ROOT/'Docs/Sucho'
DRY=runpy.run_path(str(ROOT/'Tools/Test-Dry.py'))


class DryReference(unittest.TestCase):
    def test_hashes_and_inputs(self):
        base=json.loads((BASE/'summary.json').read_text(encoding='utf-8'))
        for name,value in base['hashes'].items():
            self.assertEqual(value,hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),name)
        tape=DRY['read_tape'](BASE/'steps.csv')
        self.assertEqual(set(base['runs']),set(tape))
        for job in DRY['jobs'](priliv.build(*priliv.load()),tape):
            k=job['id']
            self.assertEqual(len(job['tape']),base['runs'][k]['ticks'])
            self.assertEqual(DRY['gates'](job,tape[k]),base['runs'][k]['gates'])
        self.assertEqual(len(DRY['read_clips']()),6)

    def test_regression_detector(self):
        run=DRY['read_tape'](BASE/'steps.csv')['west+']
        copy=[row.copy() for row in run]
        copy[40]['x_mm']=str(int(run[40]['x_mm'])+10)
        self.assertEqual(DRY['compare'](copy,run),10)
        for key,value in [('x_mm',str(int(run[40]['x_mm'])+11)),('wall','K1'),('forward','0')]:
            copy[40]=dict(run[40],**{key:value})
            with self.assertRaises(ValueError):
                DRY['compare'](copy,run)

    def test_match_accounting(self):
        with (BASE/'lives.csv').open(encoding='utf-8') as f:
            lives=list(csv.DictReader(f))
        summary=json.loads((BASE/'matches.json').read_text(encoding='utf-8'))
        self.assertEqual(len(lives),len({(r['match'],r['life']) for r in lives}))
        self.assertEqual({r['match'] for r in lives},{'F2','T2','F4','T4','F8','T8'})
        self.assertEqual({int(r['pad']) for r in lives},set(range(1,15)))
        for r in lives:
            eligible=r['repeat']=='1' and (r['end'] in ('frag','self') or int(r['age'])>=180)
            self.assertEqual(eligible,int(r['eligible']))
            self.assertEqual(eligible and r['end'] in ('frag','self') and int(r['age'])<=180,int(r['quick']))
        for m in summary['matches']:
            group=[r for r in lives if r['match']==m['id']]
            self.assertEqual(len(group),m['all'])
            self.assertEqual(sum(int(r['quick']) for r in group),m['quick'])
            self.assertEqual(sum(int(r['eligible']) for r in group),m['n'])
            self.assertTrue(m['full_boards'] and m['rtt_n'])
        self.assertLessEqual(max(summary['matches'][-1]['wire']['max_bytes']),1200)

    def test_bridge_corner(self):
        def read(name):
            with (BASE/name).open(encoding='utf-8') as f:
                return {tuple(map(int,r[:4])):int(r[-1]) for r in list(csv.reader(f))[1:]}
        a,b=read('sight.csv'),read('sight-editor.csv')
        self.assertEqual(set(a),set(b))
        self.assertEqual(len(a),29*4*13)
        self.assertEqual([(k,a[k]^b[k]) for k in a if a[k]!=b[k]],[((-2,-1,4,11),16)])
        # Ray from (45.5,27.5) to (48,36+8/12) touches K16 at (47,33).
        x,_,_,y,_=priliv.load()[0]['blocks_xyxyz']['K16']
        self.assertAlmostEqual(27.5+(x-45.5)*(36+8/12-27.5)/(48-45.5),y)


class PaperSamples(unittest.TestCase):
    """Proposed schedule only. No flooding, gameplay or packet changes in A."""
    def test_paper_clock(self):
        lengths=(55,5,10,40,10)
        self.assertEqual(sum(lengths)*60,7200)
        def sample(t):
            k=t%7200
            return max(0,min((k-3600)*5,3000,(7200-k)*5))
        for k,heights in {0:(5,0,0),3300:(0,0,0),3480:(0,0,0),3600:(0,0,5),
                          3840:(1195,1200,1205),4200:(2995,3000,3000),
                          6600:(3000,3000,2995),6960:(1205,1200,1195),7200:(5,0,0)}.items():
            self.assertEqual(tuple(sample(k+i) for i in (-1,0,1)),heights)
        self.assertEqual([k for k in range(3800,3900) if sample(k)>1200][:6],list(range(3841,3847)))
        for k in (3479,3480,3599,3600,7199,7200):
            self.assertEqual(k%7200>=3480,k in (3480,3599,3600,7199))
        d=priliv.load()[0]
        self.assertEqual([s for s,p in d['spawns_xyzyaw'].items() if p[2]==0],['S13','S14'])
        self.assertEqual({s for s,p in d['pickups'].items() if p[2]==0},{'B1','W5','H4','M3'})
        ready=60*(54+d['pickup_types'][d['pickups']['B1'][3]]['respawn_s'])
        self.assertEqual((ready,sample(ready),sample(7200)),(5040,3000,0))
        for ramp in ('R1','R2'):
            a,b=(d['ramps'][ramp][edge] for edge in ('low','high'))
            self.assertEqual((abs(b[0]-a[0]),b[2]-a[2]),(12,4))
            for depth in (0,1,1199,1200,1201):
                distance=(3000-depth)*3/1000
                foot_mm=round(1000*distance*(b[2]-a[2])/abs(b[0]-a[0]))
                self.assertEqual(sample(4200)-foot_mm,depth)
                self.assertEqual((depth>0,depth>1200),(depth!=0,depth==1201))

    def test_escape_and_wire_estimate(self):
        nav=json.loads((ROOT/'Design/Priliv.nav.json').read_text(encoding='utf-8'))
        nodes=nav['nodes']
        queue=[(0,i) for i in [60,63]]
        shortest={}
        while queue:
            cost,i=heapq.heappop(queue)
            if i in shortest:
                continue
            shortest[i]=cost
            for j,adj in enumerate(nav['run']):
                if i in adj and nodes[j][2]==0:
                    heapq.heappush(queue,(cost+math.dist(nodes[i],nodes[j]),j))
        self.assertEqual(len(shortest),sum(p[2]==0 for p in nodes))
        self.assertEqual(max(shortest,key=shortest.get),97)
        self.assertAlmostEqual(shortest[97]+math.hypot(12,4),41.82,places=2)
        self.assertEqual(1144+struct.calcsize('<II'),1152)
