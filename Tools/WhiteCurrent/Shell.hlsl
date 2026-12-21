// The fourth vertex channel is a finish index, shared across each triangle.
float3 N=normalize(Basis.xyz);
float id=floor(Kind*255.+.5);
// Distant terrain is shaded with a separate height and slope law. No floor micro-detail here.
if(id==6. || id==4.)
{
    float2 horizontal=posM.xy-float2(-28.,36.);
    float dist=length(horizontal);
    float3 faceN=normalize(cross(ddy(posM),ddx(posM)));
    if(dot(faceN,N)<0.) faceN=-faceN;
    float3 scaleP=posM*(id==6.?.22:1.);
    float fissure=coast.stone(scaleP*.46);
    float rock=coast.stone(scaleP*1.28+fissure*.6);
    float gran=coast.stone(scaleP*4.3)-.5;
    float ridge=1.-smoothstep(.0,.043,abs(rock-.52));
    float ledge=smoothstep(.35,.68,fissure+.36*gran);
    float3 block=normalize(lerp(N,faceN,.58)+float3(rock-.5,fissure-.5,gran)*.8);
    float sun=saturate(dot(block,sunDir)*.49+.46+(rock-.49)*.87+gran*.36);
    float3 shaded=lerp(float3(.005,.011,.021),float3(.091,.127,.16),pow(sun,2.1));
    shaded*=.35+ledge*.52+rock*.39+.12*ridge+.3*gran;
    shaded+=float3(.081,.095,.134)*smoothstep(.43,.64,block.z*.34+fissure*.65+gran*.22)*sun;
    shaded*=.55+.45*smoothstep(-3.,-1.,posM.z+gran);
    if(id==6.)
    {
        float elevation=posM.z*(dist>540.?.55:1.);
        float snow=smoothstep(.52,.71,rock*.32+fissure*.27+gran*.27+block.z*.4+elevation*.0054-.16);
        shaded=lerp(shaded,float3(.53,.71,.98)*(.57+.82*sun),snow);
    }
    float haze=saturate(smoothstep(99.,1220.,dist)+.17*smoothstep(145.,355.,dist));
    BumpWS=N;Grain=.88;Conduct=.01;
    AmbientFill=lerp(shaded,float3(.265,.438,.644),haze*.94);
    return float3(.003,.004,.006);
}
// Equipment uses object colours without world-locked floor mapping.
if(id>=7. && id<=11.)
{
    float3 reflected=reflect(ray,N);
    float3 coat=coast.horizon(reflected)*.25;
    float f=pow(1.-saturate(dot(N,-ray)),3.);
    float3 tint=Paint.rgb;
    float band=pow(saturate(1.-abs(reflected.z-.18)),23.);
    BumpWS=N;
    Grain=.48;
    Conduct=.13;
    AmbientFill=tint*(.27+.24*saturate(N.z));
    if(id==10.) // Rubber and glove weave
    {
        Grain=.86;
        Conduct=.01;
        AmbientFill+=tint*.19+.009*f;
    }
    else if(id==11.) // Machined fittings and slide rails
    {
        Grain=.235;
        Conduct=.86;
        AmbientFill*=.75;
        AmbientFill+=tint*(coat*.69+.61*band+.08*f);
    }
    else if(id==9.)
    {
        Grain=.18;
        Conduct=.7;
        AmbientFill+=tint*.34+float3(.11,.29,.45)*(band+.33*reflected.z*reflected.z);
    }
    else if(id==8.)
    {
        Grain=.41;
        AmbientFill=tint*1.12;
    }
    else AmbientFill+=(coat*.18+band*.09)*(.08+f);
    return tint;
}
bool floorPanel=id==1.;
bool metal=id==2.;
bool glazing=id==3.;
bool basalt=id==4.;
bool rotor=id==5.;
bool brushed=metal||rotor;
float2 uv=posM.xy;
if (abs(N.z)<.65) uv=float2(abs(N.x)>.7?posM.y:posM.x,posM.z);
float2 wallAxis=float2(dot(posM.xy,float2(.76,.55)),posM.z);
float macro=coast.f(uv*.72);
float micro=coast.n(uv*31.);
float2 grainUV=uv*float2(195,168);
float limit=saturate(1.-length(fwidth(uv))*7.);
float speckle=(coast.n(grainUV)-.5)*limit;
float salt=coast.n(uv*8.6);
float3 base=Paint.rgb;
float3 viewDir=-ray;
float ebb=step(399.,FloodCm);
float depthLevel=(FloodCm-400.*ebb)*.01;
float d=depthLevel-posM.z;
float immersed=smoothstep(-.018,.032,d)*step(.01,FloodCm);
float wet=saturate(smoothstep(.559,.637,macro*.86+salt*.078+.08*micro+.054)*.95+immersed+.04);
float drying=ebb*(1.-smoothstep(3.,3.16,posM.z))*saturate(.89+.085*d+.18*macro);
wet=max(wet,drying);
float3 small=float3(micro-.5,salt-.5,speckle)*limit;
float seam=0.;
float contact=1.;
float3 bloom=0.;
float groove=0.;
if (floorPanel)
{
    float2 tile=uv*float2(.5,.4);
    float2 gap=(.5-abs(frac(tile)-.5))*float2(2.,2.5);
    float edge=min(gap.x,gap.y);
    float aa=clamp(length(fwidth(uv))*.42,.001,.04);
    seam=1.-smoothstep(.008-aa,.013+aa,edge);
    float inset=1.-smoothstep(.008,.025,edge);
    groove=(1.-seam)*inset;
    float screw=length(gap-.071);
    float bolt=1.-smoothstep(.018-aa,.021+aa,screw);
    float bevel=smoothstep(.022-aa,.029+aa,screw)-smoothstep(.031-aa,.035+aa,screw);
    float2 dotgrid=abs(frac(uv*float2(53.,98.))-.5);
    float grit=limit*(1.-smoothstep(.09,.3,dotgrid.x+.25*dotgrid.y));
    base*=1.-grit*.13;
    base+=bevel*.13;
    base*=1.-.72*seam-.25*inset-.48*bolt;
    float2 b=sign(frac(tile)-.5)*groove*float2(step(gap.x,gap.y),step(gap.y,gap.x));
    base*=.91+.14*coast.hash(floor(tile))+.32*speckle+.065*(micro-.5)+.1*salt;
    base*=1.-.36*wet;
    float bead=length(frac(uv*132.+micro*1.8)-.5);
    float spray=limit*smoothstep(.49,.74,salt)*(1.-smoothstep(.08,.27,bead));
    base*=1.-spray*.3;
    small+=float3(speckle*2.,(coast.n(grainUV.yx)-.5)*limit,0);
    N=normalize(N+float3(b*.25,0)+small*(.075-.05*wet));
    // Grounding at the real wall lines and machine plinth. Coordinates are UE world XY.
    float2 q=abs(posM.xy-float2(-28.,36.));
    float inner=max(q.x-6.,q.y-6.);
    float rim=min(16.-q.x,18.-q.y);
    float wing=min(abs(abs(posM.x+19.)-3.)+max(0.,posM.y-18.),
                   abs(abs(posM.x+37.)-3.)+max(0.,54.-posM.y));
    contact*=.54+.46*smoothstep(-.02,.68,min(abs(inner),wing));
    if(posM.z<.05)contact*=.65+.35*smoothstep(0.,.66,abs(rim));
}
else if(brushed)
{
    float radius=length(float2(posM.x+28.,posM.z-(posM.y<36.?9.63:11.86)));
    float axis=abs(posM.x+28.)<5.4&&abs(abs(posM.y-36.)-6.)<1.6?radius:dot(uv,float2(.06,1.));
    float lathe=coast.n(float2(axis*410.,micro*.08))*limit;
    base*=.88+.12*micro+.21*lathe;
    N=normalize(N+.018*small);
}
else
{
    base*=.94+.08*macro+.075*speckle+.04*micro;
    if(posM.z<4.)base*=.63+.32*smoothstep(2.94,3.04,posM.z+.04*salt);
    // White panels have gasket recesses, salt wash and a narrow bead along the joint.
    if(abs(N.z)<.06 && id==0. && base.r>.39)
    {
        float2 k=uv*float2(.416667,.52);
        float2 joint=(.5-abs(frac(k)-.5))*float2(2.4,1.923);
        float edge=min(joint.x,joint.y);
        float aa=clamp(length(fwidth(uv))*.54,.003,.035);
        seam=(1.-smoothstep(.004-aa,.006+aa,edge))*saturate(.022/aa);
        base*=1.-seam*.53;
        float slot=smoothstep(.005,.013,edge)-smoothstep(.018,.029,edge);
        base+=.026*slot;
        N=normalize(N+float3(sign(frac(k)-.5)*.046,0.)*slot);
        float streak=coast.n(float2(uv.x*38.,uv.y*1.1));
        base*=1.-.093*(1.-smoothstep(.0,.32,joint.y))*streak;
    }
    N=normalize(N+small*.014);
}
float3 refl=reflect(ray,N);
float fres=pow(1.-saturate(dot(viewDir,N)),4.);
float3 env=lerp(float3(.049,.084,.112),coast.horizon(refl)*.54,smoothstep(-.19,.44,refl.z));
float strips=1.-smoothstep(.0,.09,abs(refl.z-.14));
env+=strips*float3(.88,.96,1.08);
env+=float3(2.,1.98,1.93)*pow(saturate(dot(refl,sunDir)),28.);
float3 fill=base*lerp(float3(.145,.195,.25),float3(.48,.58,.75),saturate(.49+N.z*.5));
Conduct=metal?.84:(rotor?.55:(glazing?.53:.035));
Grain=metal?.29:(rotor?.24:(floorPanel?.62:(glazing?.16:.39)));
float flake=smoothstep(.64,.74,coast.n(uv*112.))*limit;
Grain=clamp(Grain+.095*(micro-.5)-wet*(floorPanel?.426:.139)+seam*.25-.16*flake,.135,.86);
float3 specTint=lerp(float3(.032,.032,.032),base*.78,Conduct);
float3 spec=env*(specTint+fres*(1.-specTint))*(1.-Grain);
if(glazing)
{
    float2 coord=wallAxis+float2(0.,refl.z*.12);
    float glint=smoothstep(.94,.99,cos(coord.x*5.2));
    float light=pow(saturate(cos(coord.y*1.21+refl.z)),55.);
    bloom=glint*.013+light*float3(.019,.028,.03)*smoothstep(.26,.64,macro);
    base*=.43;fill*=.4;
    spec=env*(.062+.21*fres)*float3(.23,.48,.64);
    spec+=float3(.013,.036,.048)*smoothstep(.2,.8,sin(dot(uv,float2(.32,1.7))));
}
if(floorPanel)
{
    spec*=.31+.93*wet;
    float2 floorQ=posM.xy-float2(-28.,36.);
    float2 vv=sign(refl.xy)/max(abs(refl.xy),.0001);
    float2 room=-floorQ*vv+abs(vv)*float2(28.,36.);
    float reach=min(room.x,room.y);
    float rimH=posM.z+reach*refl.z+macro*.86+small.x*.04;
    float wall=smoothstep(3.,5.,rimH)*(1.-smoothstep(14.,17.,rimH));
    float lamp=1.-smoothstep(.0,.12,abs(frac(rimH*.29)-.5));
    spec+=lerp(float3(.138,.204,.259),float3(.054,.103,.154),wall)*wet*fres*(.31+lamp*.46);
    base*=.78+.1*salt;
    spec+=lerp(float3(.016,.052,.11),float3(.15,.23,.27),smoothstep(.13,.74,refl.z))*wet;
}
if(immersed>.0)
{
    float c=coast.caustic(uv+posM.z*.27,Sec);
    float3 aqua=float3(.1,.77,.94);
    base*=lerp(1.,aqua,immersed*.84);
    fill=lerp(fill,base*float3(.09,.29,.49)+aqua*(c*.15+.008),immersed);
    spec*=1.-immersed*.76;
}
if(immersed>.0 && posM.z>0.)base*=1.-immersed*.32;
float along=abs(posM.y-36.)-18.;
float across=abs(posM.x+(posM.y<36.?19.:37.));
if(along>-.55 && along<11. && across<=3.06 && posM.z<4.)
{
    float h=posM.z-along/3.;
    // The same 60 Hz warning clock as the sound. -7 selects steady lighting.
    float w=max(0.,-FloodCm-1.);
    float lightPulse=FloodCm<=-7.?.68:FloodCm<0.?
        .17+.52*smoothstep(.22,.96,.5+.5*sin(w*6.283-along*1.15))+.38*smoothstep(4.4,4.55,w):0.;
    float led=exp(-abs(across-3.)*4.-abs(h-.18)*3.1)*pow(abs(sin(along*2.618)),3.);
    bloom+=float3(1.,.34,.009)*led*((FloodCm==0.)?.04:.41+lightPulse*1.12);
    if(floorPanel) Grain=max(.18,Grain-.14);
    if(immersed>.0 && !floorPanel && abs(h)<.16 && across<1.46)
        bloom+=float3(.32,.23,.21)*float3(1.,.95,smoothstep(.1,.45,Paint.b))*step(.3,Paint.g);
}
if(rotor){fill*=.57;spec*=.63;}
if(metal && posM.z>5. && abs(posM.x+28.)<5.4 && abs(abs(posM.y-36.)-6.)<1.6)
{
    float2 aa=normalize(float2(posM.x+28.,posM.z-(posM.y<36.?9.63:11.86))+.0001);
    float bands=pow(abs(dot(aa,normalize(float2(.37,.84)+viewDir.xz*.87))),8.);
    spec+=lerp(.01,.37,bands)*float3(.86,.95,1.);
    fill*=.61;
}
BumpWS=N;
AmbientFill=(fill*.81+spec*.73+bloom)*contact;
return base*contact;
