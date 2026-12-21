"""Fast checks on the graph, profile ordering and walk-vs-oscillation detector."""
import json
from pathlib import Path
import runpy
import unittest

import navigation

ROOT=Path(__file__).resolve().parents[1]
windows=runpy.run_path(str(ROOT/'Tools/Test-Bots.py'))['windows']


class BotChecks(unittest.TestCase):
    def test_graph(self):
        actual=navigation.graph()
        self.assertEqual(actual,json.loads(navigation.OUT.read_text(encoding="utf-8")))
        self.assertEqual(len(actual['starts']),14)
        self.assertEqual(len(actual['sites']),16)
        self.assertEqual(len(actual['ramp']),4)
        self.assertEqual(len(actual['drop']),3)
        for i,j in actual['drop']:
            a,b=actual['nodes'][i],actual['nodes'][j]
            self.assertGreater(a[2],b[2])
            self.assertNotIn(i,actual['run'][j])

    def test_flood(self):
        data=navigation.graph()
        info=data['flood']
        nodes=data['nodes']
        low={row[0]:row[1:] for row in info['floor']}
        self.assertEqual((len(low),len(nodes)-len(low),info['wet_runs']),(48,138,414))
        for gate,(lip,top,wet,deep) in enumerate(info['exits']):
            self.assertEqual((wet,deep),(.75,.45))
            for origin in low:
                seen=set()
                node=origin
                while node!=top:
                    self.assertNotIn(node,seen)
                    seen.add(node)
                    dest=low[node][2*gate]
                    if node!=lip:
                        self.assertIn(dest,data['run'][node])
                        self.assertLess(low[dest][2*gate+1],low[node][2*gate+1])
                    else:
                        self.assertEqual(dest,top)
                    node=dest
        for a,b,wet,deep in info['drops']:
            self.assertNotIn(a,low)
            self.assertIn(b,low)
            self.assertLess(wet,deep)
        self.assertAlmostEqual(max(min(row[1],row[3]) for row in low.values()),41.82,places=2)

    def test_skill(self):
        profiles=json.loads((ROOT/'Design/Bots.json').read_text(encoding='utf-8'))['profiles']
        self.assertEqual(len(profiles),5)
        for a,b in zip(profiles,profiles[1:]):
            for key in ['reaction_s','error_deg']:
                self.assertGreater(a[key],b[key])
            for key in ['turn_dps','lead','aggression']:
                self.assertLess(a[key],b[key])
            self.assertLessEqual(a['timer_s'],b['timer_s'])
        self.assertEqual(profiles[0]['timer_s'],0)
        self.assertGreater(profiles[4]['timer_s'],0)

    def test_pacing(self):
        # 48 metres of travel back and forth in a two metre doorway.
        rows=[[15*i,4,1,100,200*(i%2),0,0] for i in range(25)]
        self.assertEqual(next(windows(rows,6))[0],2)
        for i,r in enumerate(rows):
            r[4]=i*200
        self.assertEqual(next(windows(rows,6))[0],48)
        rows[-1][2]=2
        self.assertFalse(list(windows(rows,6)))
        rows[-1][2:4]=[1,0]
        self.assertFalse(list(windows(rows,6)))

    def test_layer_boundaries(self):
        source=ROOT/'Source/EternalArena'
        for name in ('BotPlan.cpp','BotFlood.cpp','BotInput.cpp','BotServer.cpp'):
            text=(source/name).read_text(encoding='utf-8')
            for forbidden in ('AvatarMotion','DrawPlayer','SetActorLocation','ProceduralMesh','GetViewport'):
                self.assertNotIn(forbidden,text)
        plan=(source/'BotPlan.cpp').read_text(encoding='utf-8')
        for action in ('FIntent','EButton','FKey','GetWorld','FState','FPeerModel'):
            self.assertNotIn(action,plan)
        view=(source/'AvatarMotion.h').read_text(encoding='utf-8')
        self.assertIn('const FPlayer&',view)
        self.assertNotIn('FBotBrain',view)
