// Interleaved zones of deflation and fresh deposition. The long axes run
// downwind. Most of the visible grains at distance are aggregates.
float2 uv42=mul(float2x2(.854,.520,-.520,.854),x42.xy);
float s42=d42.field42(uv42*float2(.072,.157));
float f42=d42.field42(uv42*float2(.31,.74)+2.71*s42);
float2 w42=uv42+float2(.57*s42+.084*f42,.19*f42+.87*s42);
float shear42=1.-smoothstep(.19,.51,dot(n42.xy,float2(.854,.520)));
float drift42=d42.field42(w42*float2(.93,3.8));
float lag42=smoothstep(.34,.81,.39*s42+.31*f42+.30*drift42);
float angle42=20.6*w42.x+1.6*w42.y+2.7*f42+.72*drift42;
float fork42=16.41*w42.x-2.21*w42.y+3.46*f42;
float ripple42=lerp(sin(angle42)+.245*sin(2.*angle42-.51),
                     sin(fork42)+.257*sin(2.*fork42-.81),smoothstep(.34,.7,f42));
float mobile42=shear42*(1.-smoothstep(.017,.116,pixel42))*(.36+.64*lag42);
float band42=d42.field42(w42*float2(3.41,23.5)+.46*drift42);
float near42=1.-smoothstep(.006,.048,pixel42);
float sand42=(d42.field42(uv42*89.4+.62*band42)-.5)*(1.-smoothstep(.0029,.014,pixel42));
float fines42=(d42.field42(uv42*436.3+.89*sand42)-.5)*(1.-smoothstep(.00069,.0037,pixel42));
float coarse42=d42.field42(uv42*float2(51.,76.)+.9*drift42);
float dark42=smoothstep(.72,.955,coarse42+.14*sand42)*near42*(.19+.81*lag42);
float lee42=mobile42*smoothstep(-.47,.76,-ripple42);
float oxide42=saturate(.34*lag42+.36*lee42+.47*dark42+.26*band42*near42);
float relief42=.0047*mobile42*ripple42+.0021*near42*(band42-.5)+.00162*sand42+.00053*fines42+.0024*dark42;
float3 albedo42=lerp(float3(1.,.992,.954),float3(.612,.50,.428),oxide42);
albedo42*=.948+.138*(f42-.5)+.149*(s42-.5)+.28*sand42+.43*fines42-.39*dark42;
float rough42=.035*lee42-.061*dark42+.034*sand42;
