"""Plan-space motion reference for Příliv, not a game loop or a collision solver."""
from dataclasses import dataclass
from math import hypot, sqrt
from priliv import forward

EPS = 1e-9


def unit(v):
    n = hypot(*v)
    return (v[0]/n, v[1]/n) if n else (0.,0.)


def ground(m, v, wish, dt):
    """Linear acceleration towards the target. Integrate the exact time at speed."""
    g = m["ground"]
    target = tuple(x*g["speed"] for x in unit(wish))
    delta = (target[0]-v[0],target[1]-v[1])
    rate = g["accel"] if any(wish) else g["brake"]
    duration = hypot(*delta)/rate
    moving = min(dt,duration)
    result = target if duration <= dt else tuple(x+d*dt/duration for x,d in zip(v,delta))
    return result, tuple((x+y)*moving/2 + y*(dt-moving) for x,y in zip(v,result))


def air(m, v, wish, dt):
    u = unit(wish)
    d = max(0.,m["ground"]["speed"]-sum(x*y for x,y in zip(v,u)))
    a = m["air"]
    change = min(a["accel"]*dt,d)
    candidate = tuple(x+change*y for x,y in zip(v,u))
    k = a["speed_cap"]/max(a["speed_cap"],hypot(*candidate))
    return tuple(x*k for x in candidate)


@dataclass
class Jump:
    # Times refer to simulation events, never to the wall clock or a frame counter.
    grounded: bool = True
    left: float | None = None
    queued: float | None = None

    def contact(self, m, now, supported, press=False, held=False):
        if press:
            self.queued = now
        if self.grounded and not supported:
            self.left = now
        self.grounded = supported
        t = m["timing"]
        if self.queued is not None and now-self.queued > t["buffer_s"]+EPS:
            self.queued = None
        grace = self.left is not None and now-self.left <= t["coyote_s"]+EPS
        if supported:
            self.left = None
        if (supported or grace) and (self.queued is not None or (held and t["hold_jump"])):
            self.grounded, self.left, self.queued = False,None,None
            return True
        return False

    def step(self, m, now, supported, v, wish, dt, **keys):
        # The caller supplies contact only on actual floor support (not while ascending).
        if self.contact(m,now,supported,**keys):
            return v, m["air"]["jump_speed"]
        if supported:
            return ground(m,v,wish,dt)[0], 0.
        return air(m,v,wish,dt), None


def impulse(m, yaw, down, supported=True, health=100, ammo=8, ready=True):
    p = m["piston"]
    if not (supported and ready and health>p["health_cost"] and ammo>=p["ammo_cost"]
            and p["min_down_deg"] <= down <= 90):
        return None
    return (*forward(yaw,p["speed"]),p["vertical"])


def landing_time(m, z, vz, floor):
    g = m["air"]["gravity"]
    return (vz + sqrt(vz*vz+2*g*(z-floor)))/g


def flight(m, fps, feet, velocity, phases, lock_s=0.):
    """Steps end exactly at an input/lock boundary. Phases = (duration, plan yaw or None)."""
    x,y,z = feet
    vx,vy,vz = velocity
    t = end = 0.
    h = min(m["timing"]["max_step_s"],1/fps)
    for duration, direction in phases:
        end += duration
        while end-t > EPS:
            locked = t < lock_s-EPS
            dt = min(h,end-t,lock_s-t if locked else h)
            wish = (0,0) if locked or direction is None else forward(direction)
            nx,ny = air(m,(vx,vy),wish,dt)
            nz = vz - m["air"]["gravity"]*dt
            x,y,z = x+(nx+vx)*dt/2,y+(ny+vy)*dt/2,z+(nz+vz)*dt/2
            vx,vy,vz = nx,ny,nz
            t += dt
            yield t,(x,y,z),(vx,vy,vz)
