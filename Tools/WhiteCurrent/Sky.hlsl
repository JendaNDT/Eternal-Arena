float2 p=ray.xy/(max(0.,ray.z)+.105)*1.64 + float2(Sec*.0017,0);
float3 air=coast.horizon(ray);
float gloss=saturate(dot(ray,sunDir));
float body=coast.f(p+coast.n(p*1.9)*.58)+.058*coast.n(p*25)+.028*coast.n(p*57.);
float shadow=coast.f(p+sunDir.xy*.15);
float alpha=smoothstep(.43,.58,body+(.28-ray.z)*.18);
float3 cloud=lerp(float3(.45,.72,1.12),float3(4.3,4.35,4.3),saturate(.31+(body-shadow)*2.7+.23*ray.z));
cloud+=float3(1.1,1.17,1.2)*pow(saturate(1.-abs(.54-body)*11.),3.);
return .41*lerp(air*.71,cloud*.77,alpha*smoothstep(-.02,.16,ray.z))+
    float3(1.1,1.,.88)*(.27*pow(gloss,12.)+3.*pow(gloss,130.)+60.*pow(gloss,2600.));
