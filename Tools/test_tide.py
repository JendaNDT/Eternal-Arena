"""Cross-check the packaged basin data without the game or a graphics driver."""
import copy
import unittest
import priliv


class Basin(unittest.TestCase):
    def setUp(self):
        self.map,_=priliv.load()
        self.c=priliv.tide(self.map)

    def test_domain(self):
        self.assertEqual(self.c['boxes_cm'],[[-4400,1800,-1200,5400],
                                              [-2200,600,-1600,1800],[-4000,5400,-3400,6600]])
        def flooded(feet):
            x,y,z=priliv.xyz(feet[:3])
            return z<self.c['top_cm'] and any(a<=x<=u and b<=y<=v for a,b,u,v in self.c['boxes_cm'])
        self.assertEqual([k for k,p in self.map['pickups'].items() if flooded(p)],['W5','B1','H4','M3'])
        self.assertEqual([k for k,p in self.map['spawns_xyzyaw'].items() if flooded(p)],['S13','S14'])
        for foot in [(18,19,0),(54,37,0),(9,19,2.999),(63,37,2.999)]:
            self.assertTrue(flooded(foot))
        for foot in [(9,19,3),(63,37,3),(15,15.999,0),(56,40.001,0),(46,28,8)]:
            self.assertFalse(flooded(foot))

    def test_limits(self):
        for key,v in [('schema',2),('phases_s',[56,5,10,40,10]),('phases_s',[0,60,10,40,10]),
                      ('height_m',3.1),('deep_m',3),('slow_m_s',0),('lookahead_s',-1),('damage_hp_s',0)]:
            d=copy.deepcopy(self.map)
            d['tide_cycle'][key]=v
            with self.assertRaises(ValueError):
                priliv.tide(d)

    def test_clock(self):
        a,b,c,d,e=self.c['boundaries']
        self.assertEqual([a,b,c,d,e],[3300,3600,4200,6600,7200])
        self.assertEqual(b-self.c['lead'],3480)
        self.assertEqual(self.c['run_cm_s'],500)
        def h(n):
            t=n%e
            top=self.c['top_cm']*10
            return max(0,min(top,(t-b)*top//(c-b),(e-t)*top//(e-d)))
        for n,value in [(0,0),(3300,0),(3480,0),(3600,0),(3840,1200),
                        (4200,3000),(6600,3000),(6960,1200),(7200,0)]:
            for t in (n-1,n,n+1):
                self.assertEqual(h(t),h(t+e))
                self.assertLessEqual(abs(h(t)-value),5)
        deep=[i for i in range(e) if h(i)>10*self.c['deep_cm']]
        self.assertEqual((deep[0],deep[-1]),(3841,6959))
        self.assertEqual(deep[0]+60//self.c['drain']-1,3846)
        self.assertEqual(divmod(120*self.c['drain'],60),(20,0))
