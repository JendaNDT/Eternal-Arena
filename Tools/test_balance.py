"""Data and summary invariants. Physical capsule tests are in TeamChecks.cpp."""
import json
from pathlib import Path
import runpy
import unittest

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = runpy.run_path(str(ROOT/'Tools/Test-Balance.py'))


class BalanceTests(unittest.TestCase):
    def test_map(self):
        def read(name):
            return json.loads((ROOT/'Design'/name).read_text(encoding='utf-8'))
        arena = read('Priliv.json')
        rules = read('Priliv.returns.json')
        self.assertEqual((arena['id'],1),(rules['map'],rules['schema']))
        starts = arena['spawns_xyzyaw']
        self.assertEqual(set(starts),set(rules['exits_xyz']))
        self.assertEqual(14,len(starts))
        for name,(x,y,z,_) in starts.items():
            a,b = rules['exits_xyz'][name]
            self.assertNotEqual(a,b)
            for u,v,w in [a,b]:
                self.assertEqual(z,w)
                self.assertTrue(0 < (x-u)**2+(y-v)**2 <= 100)
                self.assertTrue(0 < u < 72 and 0 < v < 56)
        busy = rules['crowded_ffa']
        self.assertTrue(2 <= busy['min_players'] <= 8)
        self.assertTrue(set(busy['cost']) <= set(starts))
        self.assertTrue(all(0 <= n <= 8 for n in busy['cost'].values()))
        self.assertEqual((6,6,30), tuple(rules[k] for k in ('protection_m','recent_s','exposure_m')))

    def test_arm(self):
        flags = SCRIPT['flags']
        for k in SCRIPT['PLANS']['paired']:
            old,new = flags('I'+k[1:]),flags('J'+k[1:])
            self.assertEqual(old,new+['--reference-rank'])
            self.assertTrue('--exercise' in new and '--balance-seed' in new)
        for group in ('J','I','rounds'):
            for k in SCRIPT['PLANS'][group]:
                opts = flags(k)
                self.assertNotIn('--exercise',opts)
                self.assertNotIn('--audio',opts)
                self.assertEqual('--endurance' in opts, group!='rounds')
                self.assertEqual('--cycle' in opts, k[3]=='W')
                self.assertEqual('--teams' in opts, k[1]=='T')

    def test_impact_not_current_weapon(self):
        log = ('BAL fire 60 17 2\nBAL hit 61 19 2 25 15 1\nBAL fire 62 17 11\n'
               'BAL hit 64 18 2 11 0 0\nBAL hit 65 21 11 5 1 1\nBAL fire 67 19 1\n')
        data = SCRIPT['offense'](log,59,64)
        self.assertEqual([1,2,51,1],data['2A'])
        self.assertEqual([1,0,0,0],data['3A'])
        self.assertEqual([0,0,0,0],data['1B'])

    def test_chart(self):
        from xml.etree import ElementTree as ET
        batch = [dict(id='MF8W',batch=edition,pad=[[40,i,1,1,1] for i in range(14)])
                 for edition in ('I','J')]
        self.assertEqual('',SCRIPT['chart'](batch[:1]))
        elem = ET.fromstring(SCRIPT['chart'](batch))
        self.assertEqual(14,len(elem.findall('{*}circle')))
        self.assertIn('91 z 560 návratů',''.join(elem.itertext()))

    def test_ordinary_match_has_client(self):
        lives = [dict(repeat=i>=4,level=int(i%4!=0)*3) for i in range(8)]
        self.assertEqual({'clients':1,'bots':3},SCRIPT['participants'](lives,4,False))
        with self.assertRaises(AssertionError):
            SCRIPT['participants'](lives,4,True)

    def test_pressure(self):
        text = ('BAL hit 110 3 0 10 0 0\nBAL fire 154 3 0\nBAL fire 160 3 0\n'
                'DRY pickup 130 4 W4\nBAL hit 180 4 0 10 0 1\nBAL fire 201 5 0\n')
        rows = [dict(eligible=1,frame=101,age=80,quick=1,life=i) for i in (3,4)]
        pressure = SCRIPT['pressure'](text,rows)
        self.assertEqual(2,pressure['hit_first_by_3s'])
        self.assertEqual(1,pressure['quick_no_shot'])
        self.assertEqual(1,pressure['quick_trigger_54'])
        self.assertEqual(1,pressure['quick_pickup_54'])
        self.assertEqual(0,pressure['quick_no_trigger_or_item'])
        safe = SCRIPT['pressure']('',[dict(eligible=1,frame=101,age=180,quick=0,life=8)])
        self.assertEqual(0,json.loads(json.dumps(safe))['quick'])

    def test_denominator(self):
        rows = [dict(eligible=i,quick=q,los=l,quick_los=q*bool(l),quick_before_gun=q)
                for i,q,l in [(0,0,2),(1,1,3),(1,0,0)]]
        self.assertEqual([2,1,1,1,1],SCRIPT['cut'](rows))


if __name__=='__main__':
    unittest.main()
