// The fourth vertex channel is a finish index, shared across each triangle.
float3 N=normalize(Basis.xyz);
float id=floor(Kind*255.+.5);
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
float d=FloodCm*.01-posM.z;
float immersed=smoothstep(-.018,.032,d)*step(.01,FloodCm);
float wet=saturate(smoothstep(.505,.65,macro+salt*.09)*.89+immersed+.05);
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
    seam=1.-smoothstep(.006-aa,.008+aa,edge);
    float inset=1.-smoothstep(.008,.025,edge);
    groove=(1.-seam)*inset;
    float screw=length(gap-.071);
    float bolt=1.-smoothstep(.012-aa,.014+aa,screw);
    base*=1.-.72*seam-.25*inset-.48*bolt;
    float2 b=sign(frac(tile)-.5)*groove*float2(step(gap.x,gap.y),step(gap.y,gap.x));
    base*=.91+.14*coast.hash(floor(tile))+.32*speckle+.065*(micro-.5)+.1*salt;
    base*=1.-.24*wet;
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
    float lathe=coast.n(float2(radius*410.,0.))*limit;
    base*=.88+.12*micro+.21*lathe;
    N=normalize(N+.018*small);
}
else if(basalt)
{
    base*=.5+macro*.84+micro*.33;
    N=normalize(N+small*.28);
}
else
{
    base*=.94+.08*macro+.075*speckle+.04*micro;
    if(posM.z<4.)base*=.63+.32*smoothstep(2.94,3.04,posM.z+.04*salt);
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
Grain=clamp(Grain+.095*(micro-.5)-wet*(floorPanel?.385:.075)+seam*.25,.13,.86);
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
if(floorPanel)spec*=.36+.84*wet;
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
    float lightPulse=FloodCm<0.?smoothstep(.2,1.,.5+.5*sin(Sec*7.-along*1.15)):0.;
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
