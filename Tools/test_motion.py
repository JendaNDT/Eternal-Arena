"""Executable examples for movement tuning, using only the two source JSON files."""
from math import hypot, sqrt, dist
import unittest

from priliv import forward, xyz
from motion import Jump, ground, air, flight, impulse, landing_time
from test_geometry import D, M, S, UE, R, H, free, walk, contains_xy

DR = D["drills"]
G = M["air"]["gravity"]
J = M["air"]["jump_speed"]
FPS = (60,120,240)


def fly(fps,feet,velocity,phases,lock=0):
    for t,p,v in flight(M,fps,feet,velocity,phases,lock):
        free(p)
    return t,p,v


class Movement(unittest.TestCase):
    def close(self,a,b,tol=1e-6):
        self.assertLess(dist(a,b),tol,(a,b))

    def test_acceleration_braking_and_diagonal(self):
        for fps in FPS:
            dt = min(1/fps,M["timing"]["max_step_s"])
            v, x = (0,0),0
            for _ in range(round(0.25/dt)):
                v,ds = ground(M,v,(1,0),dt)
                x += ds[0]
            self.close(v,(8,0))
            self.assertAlmostEqual(x,1)
            brake = 0
            for _ in range(round(1/dt)):
                v,ds = ground(M,v,(0,0),dt)
                brake += ds[0]
            self.close(v,(0,0))
            self.assertAlmostEqual(brake,8**2/(2*28))
        self.assertAlmostEqual(hypot(*ground(M,(0,0),(1,1),1)[0]),8)
        self.close(ground(M,(8,0),(-1,0),0.25)[0],(0,0))

    def test_grace_once(self):
        for delay,expected in [(0.059,True),(0.06,True),(0.061,False)]:
            j = Jump()
            self.assertFalse(j.contact(M,1,False))
            self.assertEqual(j.contact(M,1+delay,False,press=True),expected)
            self.assertFalse(j.contact(M,1+delay+0.001,False,press=True))
        j = Jump()
        self.assertTrue(j.contact(M,0,True,press=True))
        self.assertFalse(j.contact(M,0.01,False,held=True))

    def test_buffer_and_contact_before_brake(self):
        for delay,expected in [(0.099,True),(0.100,True),(0.101,False)]:
            j = Jump(grounded=False)
            self.assertFalse(j.contact(M,1-delay,False,press=True))
            v,vz = j.step(M,1,True,(0,11),(0,0),1/120)
            self.assertEqual(vz==J,expected)
            self.assertAlmostEqual(v[1],11 if expected else 11-28/120)
            self.assertIsNone(j.queued)
        self.assertEqual(Jump(False).step(M,1,True,(0,11),(0,0),1/120,held=True),((0,11),7))

    def test_steering_and_cap(self):
        v = (8,0)
        for _ in range(60):
            v = air(M,v,forward(60),1/120)
        self.assertAlmostEqual(hypot(*v),sqrt(112))
        self.assertEqual(air(M,v,(0,0),1/120),v)
        self.assertAlmostEqual(hypot(*air(M,(12,0),(0,1),1/120)),12)
        self.close(air(M,(8,0),(1,0),1/120),(8,0))

    def test_plain_jump_and_straight_repeats(self):
        d = DR["flat"]
        for fps in FPS:
            v = forward(d["yaw"],d["speed"])
            p = d["feet"]
            j = Jump()
            for index in range(2):
                v,vz = j.step(M,index*0.7,True,v[:2],(0,0),1/fps,held=True)
                samples = list(flight(M,fps,p,(*v,vz),[(2*J/G,d["yaw"])]))
                for _,position,_ in samples:
                    free(position)
                t,p,v = samples[-1]
                self.assertAlmostEqual(t,0.70)
                self.assertAlmostEqual(max(point[2] for _,point,_ in samples)-4,1.225)
                self.assertAlmostEqual(p[0]-d["feet"][0],(index+1)*5.6)
                self.assertAlmostEqual(v[0],8)
                walk(p,p)

    def test_gap_requires_speed_at_mark(self):
        gap = DR["gap"]
        self.assertAlmostEqual((gap["safe_y"]-gap["feet"][1])/(2*J/G),10)
        ramp = S["R1"]
        for k,y in [("gap",21.1),("gap_fast",23.2)]:
            d = DR[k]
            _,p,_ = fly(120,d["feet"],(*forward(d["yaw"],d["speed"]),J),[(2*J/G,None)])
            self.close(p,(8,y,4))
            if k=="gap":
                self.assertTrue(contains_xy(ramp,*p[:2]))
                self.assertLess(ramp.span(*p[:2])[1],p[2])
                self.assertLess(p[1]+R,ramp.rect[3])
                with self.assertRaises(AssertionError):
                    walk(p,p)
            else:
                self.assertGreater(p[1]-R,ramp.rect[3])
                walk(p,p)

    def test_reachable_chain_from_rest(self):
        # No speed injection. Two mirror-image wishes then coast to the lip.
        d = DR["chain"]
        for fps in FPS:
            v,ds = ground(M,(0,0),forward(d["yaw"]),d["run_s"])
            x,y,z = d["feet"]
            start = x+ds[0],y+ds[1],z
            walk(d["feet"],start)
            j = Jump()
            v,vz = j.step(M,0,True,v,(0,0),1/fps,press=True)
            t,p,v = fly(fps,start,(*v,vz),d["air_phases_s_yaw"])
            self.close(p,DR["gap"]["feet"])
            self.close(v[:2],(0,11))
            self.assertFalse(j.contact(M,t-0.09,False,press=True))
            v,vz = j.step(M,t,True,v[:2],(0,0),1/fps)
            self.assertEqual(vz,J)
            t,p,_ = fly(fps,p,(*v,vz),[(2*J/G,None)])
            self.close(p,(8,23.2,4))
            walk(p,p)

    def test_impulse_conditions_and_lock(self):
        for kwargs in ({"health":8},{"ammo":1},{"supported":False},{"ready":False}):
            self.assertIsNone(impulse(M,180,60,**kwargs))
        self.assertIsNone(impulse(M,180,54.99))
        self.close(impulse(M,180,55,health=9,ammo=2),(-9.25,0,14.5))
        v = impulse(M,180,90)
        lock = M["piston"]["steering_lock_s"]
        samples = list(flight(M,120,DR["piston"]["feet"],v,[(lock,90),(0.1,90)],lock))
        self.assertTrue(all(abs(w[1])<1e-6 for t,p,w in samples if t<=0.1500001))
        self.assertAlmostEqual(samples[-1][2][1],0.9)

    def test_w1_to_w3(self):
        d = DR["piston"]
        x,y,z = d["feet"]
        self.assertEqual(DR["piston_run"]["feet"],D["pickups"]["W1"][:3])
        target = D["pickups"][d["target"]][:3]
        v = impulse(M,d["yaw"],d["down_deg"])
        total = landing_time(M,z,v[2],target[2])
        self.assertAlmostEqual(total,1.07944,places=4)
        self.assertLess(z+H+v[2]**2/(2*G),D["arena"]["ceiling"])
        deck = S["Deck"]
        t_edge = (deck.rect[2]+R-x)/v[0]
        self.assertAlmostEqual(z+v[2]*t_edge-G*t_edge*t_edge/2-target[2],1.21,places=2)
        for fps in FPS:
            for origin in [x,*d["stripe_x"]]:
                t,p,_ = fly(fps,(origin,y,z),v,[(total,None)],M["piston"]["steering_lock_s"])
                self.close(p,(origin+v[0]*t,28,8))
                self.assertLess(dist(p,target),0.53 if origin!=x else 0.021)
                walk(p,p)
        approach = dist(DR["piston_run"]["feet"],d["feet"])/M["ground"]["speed"]
        self.assertAlmostEqual(approach+total,1.64,places=2)
        self.assertAlmostEqual(approach+total+8/(2*32),1.77,places=2)

    def test_drop_targets(self):
        for name,expected in [("D1",(32,15,0)),("D2",(37.53,35.2,0)),("D3",(31,41,0))]:
            d = D["drops"][name]
            time = landing_time(M,d["edge"][2],0,d["floor_z"])
            samples = list(flight(M,120,d["edge"],d["velocity"],[(time,None)]))
            _,p,_ = samples[-1]
            self.close(p,expected,0.01)
            self.close(xyz(p),UE["drops"][name]["landing_cm"],1e-5)
            # Ignore the launch lip until the body has left it. This is free fall only.
            for _,b,_ in samples:
                if dist(b[:2],d["edge"][:2])>R:
                    free(b)
            free(p,1)
            walk(p,p)
