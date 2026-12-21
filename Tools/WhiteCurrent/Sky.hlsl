float2 p=ray.xy/(max(0.,ray.z)+.105)*1.64 + float2(Sec*.0017,0);
float3 air=lerp(float3(.42,.64,.88),float3(.013,.137,.466),smoothstep(.026,.73,ray.z));
float gloss=saturate(dot(ray,sunDir));
float body=coast.f(p+coast.n(p*1.9)*.58)+.058*coast.n(p*25)+.028*coast.n(p*57.);
float shadow=coast.f(p+sunDir.xy*.15);
float alpha=smoothstep(.465,.625,body+(.23-ray.z)*.085);
float3 cloud=lerp(float3(.45,.67,1.03),float3(2.9,3.05,3.18),saturate(.31+(body-shadow)*2.7+.23*ray.z));
cloud+=float3(1.1,1.17,1.2)*pow(saturate(1.-abs(.54-body)*11.),3.);
return lerp(air,cloud*.31,alpha*smoothstep(-.02,.16,ray.z))+
    float3(1.1,1.,.88)*(.102*pow(gloss,12.)+3.*pow(gloss,130.)+60.*pow(gloss,2600.));
