"""Offline contract checks against the same solids and vertices the importer will read."""
from collections import Counter
import itertools
from math import atan, degrees, dist, hypot, isclose
import unittest

from priliv import load, solids, xyz, build, length, serialize, OUT

D,M = load()
S = {s.name:s for s in solids(D)}
UE = build(D,M)
R = M["capsule"]["radius"]
H = M["capsule"]["half_height"]*2
EPS = 1e-7


def dot(a,b):
    return sum(x*y for x,y in zip(a,b))


def sub(a,b):
    return tuple(x-y for x,y in zip(a,b))


def cross(a,b):
    x,y,z = a
    u,v,w = b
    return y*w-z*v,z*u-x*w,x*v-y*u


def contains_xy(s,x,y,pad=0):
    a,b,c,d = s.rect
    return a-pad-EPS<=x<=c+pad+EPS and b-pad-EPS<=y<=d+pad+EPS


def cut(values):
    """Intersection of linear inequalities f(t)>=0 on a segment, t in [0,1]."""
    lo,hi = 0.,1.
    for a,b in values:
        if max(a,b)<-EPS:
            return None
        if a < -EPS:
            lo = max(lo,a/(a-b))
        if b < -EPS:
            hi = min(hi,a/(a-b))
    return (lo,hi) if lo<=hi+EPS else None


def interval(s,p,q,pad=0,height=0,support=False):
    a,b,c,d = s.rect

    def bounds(x,y,z):
        floor,top = s.span(x,y)
        planar = (x-a+pad,c-x+pad,y-b+pad,d-y+pad)
        if support:
            return planar+(z-top,top-z)
        return planar+(z+height-floor,top-z)

    return cut(zip(bounds(*p),bounds(*q)))


def walk(p,q):
    # Test continuity of support exactly along the axis, including ramp seams.
    ranges = [ab for s in S.values() if (ab:=interval(s,p,q,support=True))]
    end = 0.
    for low,high in sorted(ranges):
        if low > end+EPS:
            break
        end = max(end,high)
    if end < 1-EPS:
        raise AssertionError(f"gap {p} -> {q}, t={end}")
    # Conservative square around the body, excluding the contact at its feet.
    # Join to uphill ramp/landing is a contact margin, not a blocking wall.
    for s in S.values():
        margin = R*max(hypot(*s.gradient),abs(q[2]-p[2])/max(EPS,dist(p[:2],q[:2])))
        if s.name.startswith("K") or s.material in ("wall","glass","turbine"):
            margin = 0.
        # Avoid extending inclined planes past their ends. Their footprint, slope
        # and overhead clearance are verified independently below.
        pad = 0 if any(s.gradient) else R
        raised = lambda v: (*v[:2],v[2]+margin+1e-5)
        if interval(s,raised(p),raised(q),pad,H-margin-1e-5):
            raise AssertionError(f"obstruction {s.name} {p} -> {q}")


def free(p,r=R):
    x,y,z = p
    for s in S.values():
        if not contains_xy(s,x,y,r):
            continue
        a,b,c,d = s.rect
        for u in (max(a,x-r),min(c,x+r)):
            for v in (max(b,y-r),min(d,y+r)):
                bot,top = s.span(u,v)
                if z+H>bot+EPS and z<top-EPS and top>bot+EPS:
                    raise AssertionError(f"{p} inside {s.name}")


class Geometry(unittest.TestCase):
    def test_contract(self):
        self.assertEqual((D["schema"],M["schema"]),(1,1))
        self.assertEqual((D["arena"]["size"],D["arena"]["pit_xyxy"]),([72,56],[18,12,54,44]))
        self.assertEqual(len(S),37)
        self.assertEqual(set(S),{a["id"] for a in UE["solids"]})
        self.assertEqual(set(D["blocks_xyxyz"]),{"T",*(f"K{i}" for i in range(1,17))})
        self.assertEqual(set(UE["spawns"]),{f"S{i}" for i in range(1,15)})
        self.assertEqual(set(UE["markers"]),{f"{k}{i+1}" for k,n in zip("WBHM",[5,3,4,4]) for i in range(n)})
        self.assertTrue(all(not q["active"] for q in UE["markers"].values()))
        self.assertEqual(UE["spawns"]["S1"]["center_cm"],[-400,500,496])
        self.assertEqual(UE["spawns"]["S1"]["yaw_deg"],-180)
        self.assertEqual(UE["drills"]["piston"]["yaw_deg"],-90)
        self.assertEqual(UE["markers"]["W3"]["feet_cm"],[-2800,4650,800])
        self.assertEqual(UE["movement"]["gravity_z_cm_s2"],-2000)
        self.assertEqual(UE["movement"]["eye_above_center_cm"],66)
        self.assertEqual(UE["kill_z_cm"],-300)
        if OUT.exists():
            self.assertEqual(OUT.read_text(encoding="utf-8"),serialize(D,M),"regenerate first")

    def test_closed_convex_meshes(self):
        for mesh in UE["solids"]:
            name = mesh["id"]
            solid = S[name]
            vs = mesh["vertices_local_cm"]
            self.assertEqual(len(vs),6 if solid.wedge else 8)
            edges = Counter()
            volume = 0.
            for i,j,k in mesh["triangles"]:
                a,b,c = vs[i],vs[j],vs[k]
                n = cross(sub(b,a),sub(c,a))
                self.assertGreater(dot(n,n),0,name)
                self.assertLessEqual(max(dot(n,sub(p,a)) for p in vs),EPS,name)
                edges.update([(i,j),(j,k),(k,i)])
                volume += dot(a,cross(b,c))/6
            for edge,count in edges.items():
                self.assertEqual((count,edges[edge[::-1]]),(1,1),name)
            x,y,u,v = solid.rect
            lo,hi = solid.span((x+u)/2,(y+v)/2)
            self.assertAlmostEqual(volume/1e6,(u-x)*(v-y)*(hi-lo),places=6,msg=name)
            for vertex in vs:
                X,Y,Z = [a+b for a,b in zip(vertex,mesh["center_cm"])]
                self.assertIn(Y/100,(x,u))
                self.assertIn(-X/100,(y,v))
                self.assertTrue(any(abs(z-Z/100)<EPS for z in solid.span(Y/100,-X/100)))

    def test_no_interpenetration(self):
        for s,t in itertools.combinations(S.values(),2):
            x0,y0 = [max(i,j) for i,j in zip(s.rect[:2],t.rect[:2])]
            x1,y1 = [min(i,j) for i,j in zip(s.rect[2:],t.rect[2:])]
            if x1<=x0 or y1<=y0:
                continue
            spans = [(s.span(x,y),t.span(x,y)) for x in (x0,x1) for y in (y0,y1)]
            self.assertTrue(all(a[1]<=b[0]+EPS for a,b in spans) or
                            all(b[1]<=a[0]+EPS for a,b in spans), (s.name,t.name))

    def test_rim_tiling(self):
        # Partition by every face coordinate. A rectangle has constant coverage inside each cell.
        solids = [s for s in S.values() if s.name.startswith("Rim") or s.wedge]
        for axis in (0,1):
            self.assertEqual(max(s.rect[axis+2] for s in solids),D["arena"]["size"][axis])
        a,b,c,d = D["arena"]["pit_xyxy"]
        xs = sorted({a,c,*(x for s in solids for x in s.rect[0::2])})
        ys = sorted({b,d,*(y for s in solids for y in s.rect[1::2])})
        for x0,x1 in zip(xs,xs[1:]):
            for y0,y1 in zip(ys,ys[1:]):
                x,y = (x0+x1)/2,(y0+y1)/2
                n = sum(contains_xy(s,x,y) for s in solids)
                self.assertEqual(n,0 if a<x<c and b<y<d else 1,(x,y))

    def test_ramps(self):
        for name,r in D["ramps"].items():
            s = S[name]
            self.assertEqual(r["width"],6)
            self.assertLess(degrees(atan(hypot(*s.gradient))),M["capsule"]["walkable_deg"])
            for p in (r["low"],r["high"]):
                self.assertAlmostEqual(s.span(*p[:2])[1],p[2])
                self.assertTrue(any(t.name!=name and contains_xy(t,*p[:2]) and
                                    isclose(t.span(*p[:2])[1],p[2],abs_tol=EPS) for t in S.values()))
            if not s.wedge:
                self.assertAlmostEqual(s.span(*r["low"][:2])[0],3.6)
                self.assertGreater(3.6-H-M["air"]["jump_speed"]**2/(2*M["air"]["gravity"]),0.45)
            for offset in (-2.45,0,2.45):
                axis = 1 if s.gradient[0] else 0
                a,b = list(r["low"]),list(r["high"])
                a[axis] += offset
                b[axis] += offset
                walk(a,b)

    def test_points(self):
        points = [v[:3] for v in list(D["spawns_xyzyaw"].values())+list(D["pickups"].values())]
        self.assertGreater(min(dist(a,b) for a,b in itertools.combinations(points,2)),2)
        for p in points+[d["feet"] for d in D["drills"].values()]:
            walk(p,p)
            free(p)
            for dx,dy in itertools.product((-R,R),repeat=2):
                q = p[0]+dx,p[1]+dy,p[2]
                self.assertTrue(any(interval(s,q,q,support=True) for s in S.values()),p)

    def test_routes(self):
        lengths = dict(outer=240.160,inner=76,bridge=41.889,west=31.649,east=31.649,detour=51.444)
        for k,expected in lengths.items():
            path = D["routes_xyz"][k]
            if k in ("outer","inner"):
                self.assertEqual(path[0],path[-1])
            self.assertAlmostEqual(length(path),expected,places=3)
            self.assertAlmostEqual(length(UE["routes_cm"][k]),100*length(path))
            for a,b in zip(path,path[1:]):
                walk(a,b)
                walk(b,a)
        walk(D["drills"]["run"]["feet"],D["drills"]["run"]["end"])
        walk(D["drills"]["piston_run"]["feet"],D["drills"]["piston"]["feet"])
        walk((19,22,0),(19,32,0))
        with self.assertRaises(AssertionError):
            walk((8,15.5,4),(8,22.5,4))
        with self.assertRaises(AssertionError):
            walk((26,28,0),(46,28,0))

    def test_sight(self):
        markers = {**D["spawns_xyzyaw"],**D["pickups"]}
        def eye(name):
            x,y,z = markers[name][:3]
            return x,y,z+M["capsule"]["eye_from_floor"]
        for a,b,expected in [("W3","W1",[]),("W3","B1",["Deck","T"]),
                             ("W3","S3",["K15"]),("W4","B2",["K8"])]:
            hits = [(ab[0],s.name) for s in S.values() if (ab:=interval(s,eye(a),eye(b)))]
            self.assertEqual([name for _,name in sorted(hits)],expected)
