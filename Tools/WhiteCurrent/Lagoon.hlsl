// Surface Z is supplied by the actual prediction step. Only shading moves.
float2 q=posM.xy;
float t=Sec;
float2 slope=coast.sea(q*1.35,t)*.72+coast.sea(q*3.1,-.88*t)*.28;
float depth=max(0.,(OpaqueDepth-SurfaceDepth)*.01);
float3 n=normalize(float3(slope*.83,1.));
float3 r=reflect(ray,n);
float fres=pow(1.-saturate(abs(dot(n,ray))),3.5);
float2 tower=abs(q-float2(-28.,36.))-6.;
float edge=max(tower.x,tower.y);
float flow=coast.f(q*1.35+slope*1.7+t*.18);
float foamZone=1.-smoothstep(.04,1.03,edge+flow*.47+slope.x*.48);
float margin=1.-smoothstep(.0,.73,depth);
float foam=saturate((.12+foamZone+margin)*smoothstep(.56,.75,flow+slope.y*.46)+foamZone*.42+margin*.36);
float caustic=coast.caustic(q*1.18+t*.07,t);
float3 deep=lerp(float3(.004,.069,.113),float3(.008,.26,.28),.51+.65*slope.y+.28*(flow-.45));
float3 sky=coast.horizon(r)*.38;
float3 bounced=sky*(.47+.22*flow);
float2 inv=sign(r.xy)/max(abs(r.xy),.0001);
float2 wall=(float2(-28.,36.)-q)*inv;
float2 span=abs(inv)*6.;
float nearT=max(wall.x-span.x,wall.y-span.y);
float farT=min(wall.x+span.x,wall.y+span.y);
float3 hit=posM+nearT*r;
// Reflected silhouette of the fixed generator, its circular shell and intake.
if (nearT>0. && nearT<farT && hit.z<16. && hit.z>0.)
{
    float2 at=float2(hit.x+28.,hit.z-9.63);
    float radius=length(at);
    float ring=smoothstep(4.12,5.16,radius);
    float3 ivory=float3(.48,.69,.78);
    bounced=lerp(float3(.026,.078,.15),ivory,ring);
    if (abs(hit.x+28.)>5.99) bounced=ivory*.73;
    if (hit.z<3.36) bounced=float3(.045,.076,.085);
    if (hit.z>3.32 && hit.z<3.59) bounced=float3(.75,.35,.04);
}
else
{
    float2 rimDist=(float2(-28.,36.)-q)*inv+abs(inv)*float2(16.,18.);
    float f=min(rimDist.x,rimDist.y);
    float rh=posM.z+f*r.z;
    if(rh<4.)bounced=lerp(float3(.11,.18,.21),float3(.51,.42,.28),smoothstep(3.65,4.,rh));
}
float2 u=abs(q-float2(-28.,36.));
float side=min(16.-u.x,18.-u.y);
float fringe=1.-smoothstep(.0,.54,min(abs(side),edge));
float swirl=coast.f(q*float2(6.7,5.1)+slope*3.1+float2(-t,t*.4));
foam=saturate(foam+fringe*smoothstep(.35,.68,swirl));
// Eddy trains leaving the two side intakes. Reverse on the ebb. The water
// mesh stays at the simulated height; only normal highlights and foam move.
float2 vent=float2(abs(q.x+28.)-6.,q.y-36.);
float fwd=abs(vent.x);
float plume=(1.-smoothstep(0.,4.7,fwd))*(1.-smoothstep(1.7,5.8,abs(vent.y)));
float2 current=float2(vent.x*2.7-t*(.19+FlowSign*1.52),vent.y*1.8);
float lace=coast.f(current+slope*.86+float2(.45*cos(vent.y*3.1+t),t*.24));
float wetLip=1.-smoothstep(.04,.66,depth);
foam=saturate(foam+(.19+.55*abs(FlowSign))*plume*smoothstep(.46,.79,lace)
       +.38*wetLip*abs(FlowSign)*smoothstep(.51,.81,swirl));
float3 color=lerp(deep,bounced,saturate(.105+fres*.54+slope.y*.13));
color+=float3(.006,.038,.057)*caustic;
color+=pow(saturate(dot(r,sunDir)),255.)*float3(6.,5.8,5.4);
color=lerp(color,float3(1.05,1.48,1.58)*(.37+.31*swirl+.19*caustic),foam);
Coverage=saturate(.08+depth*.148+fres*.41+.73*foam);
Coverage=min(.92,Coverage);
if (ray.z>0.)
{
    color=lerp(float3(.004,.036,.087),float3(.093,.43,.52),saturate(.4+2.*slope.x-.3*slope.y));
    Coverage=.80+fres*.12;
}
float along=abs(posM.y-36.)-18.;
float across=abs(posM.x+(posM.y<36.?19.:37.));
float sideGlow=exp(-abs(across-2.85)*3.)*step(-.7,along);
float neon=pow(abs(sin(along*2.618+slope.x*2.)),4.)*sideGlow;
return color*.76+float3(.63,.28,.009)*neon;
