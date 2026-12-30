// Continuous bedding through corners and overhangs. Dissolution follows the
// soft beds and the narrow joints intersecting them.
float2 face42=float2(.811*x42.x-.584*x42.y,.584*x42.x+.811*x42.y);
float flake42=d42.field42(face42*.61+x42.z*.31);
float line42=x42.z+.044*x42.x-.12*x42.y+.13*flake42;
float bed42=d42.field42(float2(.37*face42.x+.21*face42.y,line42*2.7));
float dist42=d42.field42(float2(.48*face42.y+.22*face42.x,line42*.79));
float micro42=1.-smoothstep(.006,.055,pixel42);
float tooth42=d42.field42(face42*11.3+float2(4.1,14.25)*line42+.35*bed42);
float plane42=d42.field42(face42*float2(.75,.52)+float2(.048,.092)*x42.z+.063*dist42);
float seam42=abs(plane42-.49+.022*(tooth42-.5)*micro42);
float cut42=(1.-smoothstep(.002,.021+min(.044,pixel42*.4),seam42))*
             smoothstep(.18,.61,dist42)*(1.-smoothstep(.037,.21,pixel42));
float lam42=d42.field42(float2(.61*face42.x+.83*face42.y,16.9*line42+.37*tooth42));
float pocket42=smoothstep(.58,.93,tooth42+.26*lam42-.22*bed42)*micro42;
float soft42=smoothstep(.57,.84,bed42+.13*dist42);
float varnish42=(1.-smoothstep(.13,.74,abs(n42.z)))*smoothstep(.33,.86,dist42+.21*flake42);
float dust42=smoothstep(.62,.95,n42.z+.15*(tooth42-.5));
float relief42=.018*(bed42-.5)*(1.-smoothstep(.09,.32,pixel42))
 +micro42*(.0056*(lam42-.5)+.0032*(tooth42-.5))-.014*cut42-.011*pocket42;
float3 albedo42=lerp(float3(.94,.97,1.02),float3(.77,.604,.525),varnish42);
albedo42=lerp(albedo42,float3(1.13,1.055,.964),dust42*.81);
albedo42*=(1.-.56*cut42)*(1.-.37*pocket42)*(1.-.216*soft42+.22*micro42*(lam42-.5));
float rough42=.041*pocket42-.123*varnish42+.053*dust42;
