// Shared by value in the cooked materials. Units are metres here.
struct FStrait
{
    float hash(float2 u)
    {
        float3 p=frac(float3(u.xyx)*float3(.1031,.1030,.0973));
        p+=dot(p,p.yzx+33.33);
        return frac((p.x+p.y)*p.z);
    }
    float n(float2 p)
    {
        float2 i=floor(p),a=frac(p);
        a=a*a*(3.-2.*a);
        return lerp(lerp(hash(i),hash(i+float2(1,0)),a.x),
                    lerp(hash(i+float2(0,1)),hash(i+1.),a.x),a.y);
    }
    float2 spin(float2 p) {return float2(.8*p.x+.6*p.y,.8*p.y-.6*p.x);}
    float f(float2 p)
    {
        float v=.51*n(p);
        p=spin(p)*2.09+3.4; v+=.26*n(p);
        p=spin(p)*2.17+2.6; v+=.14*n(p);
        return v+.09*n(spin(p)*2.11);
    }
    // Orthonormal projections for the sea cliffs. Evaluate at world position
    // including height, independent of vertex spacing and of camera direction.
    float stone(float3 p)
    {
        float2 a=float2(dot(p,float3(.68,.57,.45)),dot(p,float3(-.69,.67,.26)));
        float2 b=float2(dot(p,float3(.21,-.5,.84)),dot(p,float3(-.66,.57,.49)));
        return .54*f(a)+.46*f(b+13.55);
    }
    float2 sea(float2 p,float t)
    {
        float2 d=float2(.68,-.52)*t;
        float2 a=spin(p)+d*.3;
        float2 b=p*float2(2.4,1.1)-d;
        float w=n(a*1.6);
        float2 v=float2(n(b+w*1.7),n(b.yx+4.3+w*2.7));
        float2 c=spin(b)*2.93+v*1.5+d*3.1;
        return (v-.5)*.49+(float2(n(c),n(c+7.13))-.5)*.25
            +(float2(n(c*2.1+d),n(c*.84-d))-.5)*.14+(w-.5)*.19;
    }
    float caustic(float2 p,float t)
    {
        float2 a=spin(p)*3.1;
        float2 b=a+float2(n(a*.65+t*.38),n(a*.87-t*.35))*2.7;
        float c=abs(n(b+t*.34)-.51)+.38*abs(n(b.yx*1.25-t*.51)-.49);
        return .055/(c+.024);
    }
    float3 horizon(float3 r)
    {
        return lerp(float3(1.48,2.1,2.55),float3(.055,.36,.95),saturate(pow(max(.001,r.z),.49)*1.32));
    }
};
FStrait coast;
float3 posM=WorldCm.xyz*.01;
float3 ray=-normalize(EyeDir.xyz);
float3 sunDir=normalize(float3(-.69,-.61,.91));
