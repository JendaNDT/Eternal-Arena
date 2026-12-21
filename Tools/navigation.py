"""Bake and verify Priliv's directed travel graph in map metres. No editor required."""
from math import ceil, dist, hypot
import json
from heapq import heappush, heappop
from priliv import load, solids, ROOT

OUT = ROOT / 'Design/Priliv.nav.json'


def flood(level,movement,nodes,walk,ramps,falls):
    """Clip supported links against the basin. Drop times start at the lip."""
    c=level['tide_cycle']
    top,deep=c['height_m'],c['height_m']-c['deep_m']
    regions=[level['arena']['pit_xyxy']]
    for key in ('R1','R2'):
        r=level['ramps'][key]
        x,y,_=r['low']
        u,v,_=r['high']
        w=r['width']/2
        regions.append([min(x,u),y-w,max(x,u),y+w])

    def inside(p):
        x,y,z=p
        return z<top and any(a<=x<=u and b<=y<=v for a,b,u,v in regions)

    floor=[i for i,p in enumerate(nodes) if inside(p)]
    # Every supported horizontal edge is either wholly low or wholly dry.
    wet=0
    for i,edges in enumerate(walk):
        for j in edges:
            for n in range(21):
                p=[a+(b-a)*n/20 for a,b in zip(nodes[i],nodes[j])]
                assert inside(p)==(i in floor), (i,j)
            wet+=i in floor
    exits=[]
    for a,b in ramps:
        if a not in floor:
            assert nodes[a][2]>=top
            continue
        z=nodes[a][2]
        dz=nodes[b][2]-z
        assert dz>0 and z<deep<top<nodes[b][2]
        exits.append([a,b,(top-z)/dz,(deep-z)/dz])
    # Mark commitment at takeoff and both crossing times for a free fall.
    drops=[]
    g=movement['air']['gravity']
    for (a,b),name in zip(falls,('D1','D2','D3')):
        z=level['drops'][name]['edge'][2]
        if b in floor:
            drops.append([a,b,*[round((2*(z-h)/g)**.5,6) for h in (top,deep)]])
    paths=[]
    for a,b,_,_ in exits:
        best={a:(dist(nodes[a],nodes[b]),b)}
        todo=[(best[a][0],a)]
        while todo:
            cost,i=heappop(todo)
            if cost!=best[i][0]:continue
            for j in walk[i]:
                new=cost+dist(nodes[i],nodes[j])
                if j not in best or new<best[j][0]:
                    best[j]=(new,i)
                    heappush(todo,(new,j))
        assert set(best)==set(floor)
        paths.append(best)
    assert len(exits)==2 and len(drops)==len(falls)
    safe=set(range(len(nodes)))-set(floor)
    seen=set()
    todo=[min(safe)]
    while todo:
        i=todo.pop()
        if i in seen:continue
        seen.add(i)
        todo.extend(walk[i])
        todo.extend(v for a,b in ramps for u,v in ((a,b),(b,a)) if u==i and v in safe)
    assert seen==safe
    return dict(wet_runs=wet,exits=exits,drops=drops,
                floor=[[i,*[x for p in paths for x in (p[i][1],round(p[i][0],6))]] for i in floor])


def graph():
    level, movement = load()
    world = list(solids(level))
    routes = level['routes_xyz']
    nodes = []
    radius = movement['capsule']['radius']
    height = 2*movement['capsule']['half_height']

    def free(point, margin):
        x,y,z = point
        floor = False
        for s in world:
            a,b,c,d = s.rect
            dx,dy = max(0,a-x,x-c), max(0,b-y,y-d)
            if dx > margin or dy > margin:
                continue
            low,high = s.span(min(c,max(x,a)),min(d,max(y,b)))
            if dx==dy==0 and abs(z-high)<.01:
                floor = True
            if high > z+.01 and low < z+height+.05 and hypot(dx,dy)<margin:
                return False
        return floor

    def node(p):
        p = list(p)[:3]
        if p not in nodes:
            assert free(p,radius+.04), p
            nodes.append(p)
        return nodes.index(p)

    sites = {k:node(p) for k,p in level['pickups'].items()}
    starts = {k:node(p) for k,p in level['spawns_xyzyaw'].items()}
    for line in routes.values():
        for point in line:
            node(point)
    ramps = []
    for r in level['ramps'].values():
        low, high = r['low'], r['high']
        if r['shape']=='slab':
            low, high = [46.5,*low[1:]], [46.5,*high[1:]]
        ramps.append([node(low),node(high)])
    falls = []
    for name in ['D1','D2','D3']:
        drop=level['drops'][name]
        x,y,z=drop['edge']
        dx,dy,_=drop['velocity']
        length=hypot(dx,dy)
        falls.append([node([x-dx/length*1.5,y-dy/length*1.5,z]),
                      node([x+dx/length*6,y+dy/length*6,drop['floor_z']])])
    # Hand-picked turns near narrow mouths and cover, then fill open floors.
    for p in [[46.5,22,8],[46.5,25,8],[46.5,30,8],[46.5,34,8],[46.5,35.2,8],
              [16,14,4],[4,15,4],[4,23,4],[16,23.5,4],[55,29,4],[55,32,4],[68,33,4],
              [68,41,4],[56,41,4],[19.5,19,0],[52.5,37,0],[48.5,26,0],
              [48,20,0],[55.5,18,4],[61,18,4],[15,28,4],[41.5,52,4]]:
        node(p)
    w,h = level['arena']['size']
    for z in [0,4,8]:
        for x in range(2,w,4):
            for y in range(2,h,4):
                p=[x,y,z]
                if free(p,1.3) and all(dist(p,q)>2.6 for q in nodes):
                    node(p)
    # Only connect traversable, supported segments. Keep ramps and drops explicit.
    walk=[[] for _ in nodes]
    for i,p in enumerate(nodes):
        for j,q in enumerate(nodes[:i]):
            if p[2]!=q[2] or dist(p,q)>9:
                continue
            steps=ceil(dist(p,q)/.24)
            if all(free([a+(b-a)*t/steps for a,b in zip(p,q)],.83) for t in range(steps+1)):
                walk[i].append(j)
                walk[j].append(i)
    links=[set(n) for n in walk]
    for a,b in ramps:
        links[a].add(b)
        links[b].add(a)
    for direction in (1,-1):
        seen, todo = set(),[0]
        while todo:
            u=todo.pop()
            if u not in seen:
                seen.add(u)
                todo.extend(links[u] if direction==1 else [i for i,l in enumerate(links) if u in l])
        assert len(seen)==len(nodes), [(i,p) for i,p in enumerate(nodes) if i not in seen]
    return dict(schema=1,map=level['id'],frame='east, south, feet up (m)',sites=sites,starts=starts,
                nodes=nodes,run=walk,ramp=ramps,drop=falls,
                flood=flood(level,movement,nodes,walk,ramps,falls))


def encode(data):
    # One row per node so edits are diffable.
    fields=[]
    for k,v in data.items():
        value = json.dumps(v)
        if k in ('nodes','run'):
            value = '[\n    '+',\n    '.join(map(json.dumps,v))+'\n  ]'
        if k=='flood':
            value=json.dumps({n:v[n] for n in v if n!='floor'})[:-1]+',\n    "floor": [\n      '+',\n      '.join(map(json.dumps,v['floor']))+'\n    ]\n  }'
        fields.append('  '+json.dumps(k)+': '+value)
    return '{\n'+',\n'.join(fields)+'\n}\n'


if __name__ == '__main__':
    data=graph()
    OUT.write_text(encode(data),encoding='utf-8',newline='\n')
    print(len(data['nodes']),'nodes,',sum(map(len,data['run'])),'directed runs')
