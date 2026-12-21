"""Generate a deterministic metric greybox manifest. Python standard library only."""
from dataclasses import dataclass
import hashlib
import json
import re
from math import cos, sin, radians, dist, sqrt
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Generated" / "Priliv.ue.json"


def load():
    def unique(pairs):
        result = {}
        for key, value in pairs:
            if key in result:
                raise ValueError(f"duplicate JSON key {key}")
            result[key] = value
        return result

    return tuple(json.loads((ROOT / "Design" / name).read_text(encoding="utf-8"),
                            object_pairs_hook=unique)
                 for name in ("Priliv.json", "Movement.json"))


def xyz(v):
    x, y, z = v
    return [round(-100*y, 6), round(100*x, 6), round(100*z, 6)]


def yaw(angle):
    return (angle + 270) % 360 - 180


def forward(angle, speed=1):
    return cos(radians(angle))*speed, sin(radians(angle))*speed


@dataclass(frozen=True)
class Solid:
    name: str
    material: str
    rect: tuple  # x0,y0,x1,y1
    bottom: float  # height at (x0,y0)
    top: float
    gradient: tuple = (0, 0)
    wedge: bool = False

    def span(self, x, y):
        rise = (x-self.rect[0])*self.gradient[0] + (y-self.rect[1])*self.gradient[1]
        return (self.bottom if self.wedge else self.bottom+rise, self.top+rise)

    def mesh(self):
        # Clockwise in plan coordinates viewed as a page. Outward via numeric cross product.
        x0, y0, x1, y1 = self.rect
        corners = [(x0,y0), (x1,y0), (x1,y1), (x0,y1)]
        vertices, rings = [], []
        for plane in (0, 1):
            ring = []
            for x, y in corners:
                v = xyz((x, y, self.span(x, y)[plane]))
                if v not in vertices:
                    vertices.append(v)
                ring.append(vertices.index(v))
            rings.append(ring)
        lo, hi = rings
        faces = [lo[::-1], hi]
        for i in range(4):
            j = (i+1) % 4
            faces.append(list(dict.fromkeys([lo[i], lo[j], hi[j], hi[i]])))
        triangles = [[f[0], a, b] for f in faces for a,b in zip(f[1:],f[2:])]
        center = [(min(axis)+max(axis))/2 for axis in zip(*vertices)]
        local = [[round(q-c, 6) for q,c in zip(p,center)] for p in vertices]
        return {"id": self.name, "surface": self.material,
                "shape": "box" if self.gradient == (0,0) else "convex",
                "center_cm": center, "size_cm": [max(a)-min(a) for a in zip(*vertices)],
                "vertices_local_cm": local, "triangles": triangles}


def subtract(rect, hole):
    x,y,u,v = rect
    a,b,c,d = hole
    a,b,c,d = max(x,a),max(y,b),min(u,c),min(v,d)
    if a >= c or b >= d:
        return [rect]
    return [q for q in [(x,y,u,b), (x,d,u,v), (x,b,a,d), (c,b,u,d)]
            if q[0] < q[2] and q[1] < q[3]]


def ramp(name, r, thickness):
    x,y,z = r["low"]
    u,v,w = r["high"]
    axis_x = x != u
    if axis_x == (y != v) or z >= w or r["width"] <= 0:
        raise ValueError(name)
    dx,dy = (0,r["width"]/2) if axis_x else (r["width"]/2,0)
    rect = (min(x,u)-dx, min(y,v)-dy, max(x,u)+dx, max(y,v)+dy)
    grad = ((w-z)/(u-x),0) if axis_x else (0,(w-z)/(v-y))
    top = z + (rect[0]-x)*grad[0] + (rect[1]-y)*grad[1]
    if r["shape"] == "wedge":
        return Solid(name,"concrete",rect,z,top,grad,True)
    if r["shape"] == "slab":
        return Solid(name,"grate",rect,top-thickness,top,grad)
    raise ValueError(r["shape"])


def solids(data):
    a = data["arena"]
    w,h = a["size"]
    t,z,L = a["shell"],a["rim_z"],a["ceiling"]
    x,y,u,v = a["pit_xyxy"]
    b = a["bridge_z"]
    th = a["deck_thickness"]
    yield Solid("Base","sump",(0,0,w,h),-t,0)
    yield Solid("North","wall",(-t,-t,w+t,0),-t,L)
    yield Solid("West","wall",(-t,0,0,h),-t,L)
    yield Solid("East","wall",(w,0,w+t,h),-t,L)
    yield Solid("SouthBase","wall",(-t,h,w+t,h+t),-t,z)
    yield Solid("SeaGlass","glass",(-t,h,w+t,h+t),z,L)
    yield Solid("Ceiling","invisible",(0,0,w,h),L,L+t)
    ramps = [ramp(k,r,th) for k,r in data["ramps"].items()]
    bands = [(0,0,w,y),(0,v,w,h),(0,y,x,v),(u,y,w,v)]
    for r in ramps:
        if r.wedge:
            bands = [piece for band in bands for piece in subtract(band,r.rect)]
    for i, rect in enumerate(bands):
        yield Solid(f"Rim{i+1}","concrete",rect,0,z)
    yield from ramps
    yield Solid("Deck","grate",tuple(a["bridge_xyxy"]),b-th,b)
    for name, (x0,y0,x1,y1,start) in data["blocks_xyxyz"].items():
        yield Solid(name, "turbine" if name=="T" else "cover", (x0,y0,x1,y1),start,L)


def movement_cm(m):
    # Positive gravity in source, signed world acceleration in output.
    c,g,a,t,p = [m[key] for key in ("capsule","ground","air","timing","piston")]
    return {"radius_cm":100*c["radius"],"half_height_cm":100*c["half_height"],
            "eye_above_center_cm":round(100*(c["eye_from_floor"]-c["half_height"]),6),
            "step_cm":100*c["step"],"walkable_deg":c["walkable_deg"],
            "ground_cm_s":100*g["speed"],"accel_cm_s2":100*g["accel"],
            "brake_cm_s2":100*g["brake"],"air_accel_cm_s2":100*a["accel"],
            "cap_cm_s":100*a["speed_cap"],"gravity_z_cm_s2":-100*a["gravity"],
            "jump_cm_s":100*a["jump_speed"],"timing":t,
            "piston":{"forward_cm_s":100*p["speed"],"up_cm_s":100*p["vertical"],
                      **{k:v for k,v in p.items() if k not in ("speed","vertical")}},
            "practice":m["practice"]}


def build(data, m):
    def start(feet, angle, speed=0):
        x,y,z = feet
        return {"feet_cm":xyz(feet), "center_cm":xyz((x,y,z+m["capsule"]["half_height"])),
                "yaw_deg":yaw(angle), "velocity_cm_s":xyz((*forward(angle,speed),0))}
    out = {"schema":1,"id":data["id"], "revision":data["revision"],
           "frame":"UE cm, north +X, east +Y, up +Z; degrees; seconds",
           "kill_z_cm":100*data["arena"]["kill_below"], "movement":movement_cm(m),
           "solids":[s.mesh() for s in solids(data)],
           "spawns":{k:start(v[:3],v[3]) for k,v in data["spawns_xyzyaw"].items()},
           "markers":{k:{"feet_cm":xyz(v[:3]), "kind":v[3], "active":False,
                         **data["pickup_types"][v[3]]} for k,v in data["pickups"].items()},
           "routes_cm":{k:list(map(xyz,path)) for k,path in data["routes_xyz"].items()},
           "drops":{}, "drills":{}}
    for key, d in data["drops"].items():
        x,y,z = d["edge"]
        vx,vy,_ = d["velocity"]
        dt = sqrt(2*(z-d["floor_z"])/m["air"]["gravity"])
        out["drops"][key] = {"edge_cm":xyz((x,y,z)), "velocity_cm_s":xyz(d["velocity"]),
                              "landing_cm":xyz((x+dt*vx,y+dt*vy,d["floor_z"]))}
    for key, d in data["drills"].items():
        a = start(d["feet"],d["yaw"],d["speed"])
        a["pitch_deg"] = -d.get("down_deg",0)
        if "end" in d:
            a["end_cm"] = xyz(d["end"])
        if "safe_y" in d:
            a["safe_world_x_cm"] = -100*d["safe_y"]
        if "target" in d:
            a["target"] = d["target"]
            a["stripe_world_y_cm"] = [100*x for x in d["stripe_x"]]
        if "air_phases_s_yaw" in d:
            a["run_s"] = d["run_s"]
            a["air_phases_s_yaw"] = [[s, None if a0 is None else yaw(a0)]
                                     for s,a0 in d["air_phases_s_yaw"]]
        out["drills"][key] = a
    return out


def dry_hash(path):
    """Match the byte reference from 0.7 A, excluding the two separate flood metadata blocks."""
    raw=path.read_bytes()
    if path.name=='Priliv.json':
        raw=re.sub(rb'^  "tide_cycle": \{[^{}]+\},\n',b'',raw,count=1,flags=re.M)
    if path.name=='Priliv.nav.json' and b',\n  "flood":' in raw:
        raw=raw.split(b',\n  "flood":',1)[0]+b'\n}\n'
    return hashlib.sha256(raw).hexdigest()


def tide(data):
    """Independent check of FBasin::Load. No changes to the baked dry manifest."""
    c=data['tide_cycle']
    phases=c['phases_s']
    if (c['schema']!=1 or len(phases)!=5 or sum(phases)!=120 or
            not all(type(t) is int and t>0 for t in phases) or
            not 0<c['deep_m']<c['height_m']<=3 or not 0<c['slow_m_s']<=8 or
            not 0<c['lookahead_s']<=sum(phases[:2]) or
            type(c['damage_hp_s']) is not int or not 1<=c['damage_hp_s']<=60):
        raise ValueError('invalid tide rules')
    boxes=[data['arena']['pit_xyxy']]
    for name in ('R1','R2'):
        r=data['ramps'][name]
        x,y,z=r['low']
        u,v,w=r['high']
        d=r['width']/2
        if z!=0 or w!=4 or y!=v or d<=0:
            raise ValueError(name)
        boxes.append([min(x,u),y-d,max(x,u),y+d])
    return dict(boundaries=[60*sum(phases[:i+1]) for i in range(5)],
                top_cm=round(100*c['height_m']),deep_cm=round(100*c['deep_m']),
                run_cm_s=100*c['slow_m_s'],lead=round(60*c['lookahead_s']),
                drain=c['damage_hp_s'],boxes_cm=[[-100*b,100*x,-100*y,100*a] for x,y,a,b in boxes])


def length(path):
    return sum(dist(p,q) for p,q in zip(path,path[1:]))


def serialize(data, m):
    return json.dumps(build(data,m), sort_keys=True, ensure_ascii=False,
                      indent=2, allow_nan=False) + "\n"


if __name__ == "__main__":
    data, movement = load()
    print('Design/Priliv.json:',tide(data))
    payload = serialize(data, movement)
    OUT.parent.mkdir(exist_ok=True)
    OUT.write_text(payload,encoding="utf-8",newline="\n")
    print("Generated/Priliv.ue.json:", len(list(solids(data))), "solids")
    for route,path in data["routes_xyz"].items():
        print(f"{route:9} {length(path):8.3f} m  {length(path)/movement['ground']['speed']:6.3f} s")
