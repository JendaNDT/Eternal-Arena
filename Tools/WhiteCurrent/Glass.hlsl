// The glass has no screen texture. Console banks, overhead rings and the service core sit behind it.
float3 n=normalize(cross(ddy(posM),ddx(posM)));
float3 r=reflect(ray,n);
float grazing=pow(1.-saturate(abs(dot(n,ray))),3.);
float2 uv=r.xy/(max(0.,r.z)+.24);
float cloud=smoothstep(.45,.7,coast.f(uv*1.5+Sec*.001));
float3 color=lerp(float3(.003,.018,.036),float3(.025,.121,.208),smoothstep(-.36,.1,r.z));
color+=float3(.073,.135,.17)*cloud*smoothstep(-.13,.43,r.z);
color+=float3(.16,.29,.34)*pow(saturate(1.-abs(r.z-.14)),55.);
float speck=coast.n(posM.xy*90.+posM.z*134.);
Coverage=saturate(.48+.39*grazing+.027*speck);
return color*(.27+.66*grazing)+float3(.16,.28,.37)*pow(saturate(dot(r,sunDir)),33.);
