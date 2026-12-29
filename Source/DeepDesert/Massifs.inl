// Centimetres. Each weathered cap belongs to a fault block. Large fronts
// share strata across neighbouring stacks, even where joints cut through them.
FRandomStream faults(17120);
auto Table=[&](V at,double width,double depth,double top,double turn,double seed,bool close){
 int count=close?96:48,levels=close?73:28;
 int start=P.Num();
 double ca=cos(turn),sa=sin(turn);
 double toe=Sand(at.X,at.Y)-FMath::Max(2300.,.66*width);
 double scale=FMath::Clamp(width*.0003,.32,1.3);
 auto idx=[&](int i,int j){return start+i*count+j%count;};
 double cut=.49+.24*sin(seed*15.);
 double taper=close?.153:.09+.165*(.5+.5*cos(seed*1.72));
 double tilt=close?.023:.039*sin(seed*1.38);
 double sector=.9+.18*cos(seed);
 for(int i=0;i<=levels;i++){
  double f=double(i)/levels;
  for(int j=0;j<count;j++){
   double a=UE_DOUBLE_TWO_PI*j/count;
   double u=cos(a),v=sin(a);
   // Unequal planar facets on the cap. The same fissures continue down the face.
   double polygon=pow(pow(FMath::Abs(u),3.7)+pow(FMath::Abs(v),3.7),-.27027);
   double block=FMath::PerlinNoise2D(FVector2D(3.2*u+seed,3.2*v+2*seed));
   double notch=pow(.5+.5*cos(9*a+seed+2.6*block+.45*sin(5.*f+2.*a)),9);
   double z=FMath::Lerp(toe,top,f);
   double ledge=FMath::SmoothStep(cut-.054,cut+.048,f);
   double height=.991-taper*f-.128*ledge+.56*pow(1.-f,4)-.135*pow(f,13);
   double r=polygon*FMath::Max(.19,height+.17*block+.053*cos(5*a+seed)-.155*notch);
   double x=at.X+width*(u*r*ca+.081*f*cos(seed))-depth*v*r*sa;
   double y=at.Y+depth*v*r*ca+width*u*r*sa;
   double h=z+.058*x+.027*y+55*block;
   double stone=FMath::PerlinNoise2D(FVector2D(.00175*h,5.23));
   double strata=.48*stone+.32*sin(h*.015+.37*stone)+.20*sin(.032*h+.47*stone);
   double fissure=pow(.5+.5*cos(a*26+seed+3*block+.38*sin(.002*z)),13);
   double scar=FMath::PerlinNoise3D(V(.003*x,.003*y,.002*z));
   double wear=scale*(139*strata-172*fissure+178*scar+76*stone);
   wear=FMath::Clamp(wear,-.095*FMath::Min(width,depth),.095*FMath::Min(width,depth));
   double bevel=FMath::SmoothStep(.87,1.,f);
   x+=(wear-FMath::Min(155.,.035*FMath::Min(width,depth))*bevel)*u*ca-(wear-FMath::Min(155.,.035*FMath::Min(width,depth))*bevel)*v*sa;
   y+=(wear-FMath::Min(155.,.035*FMath::Min(width,depth))*bevel)*u*sa+(wear-FMath::Min(155.,.035*FMath::Min(width,depth))*bevel)*v*ca;
   z+=-.075*(x-at.X)-.024*(y-at.Y)+scale*(76*scar+64*block-48*notch)+
      (top-toe)*bevel*(.041*block-.012*notch+tilt*sin(3*a+seed));
   P.Add(V(x,y,z));N.Add(V(0));
  }
 }
 auto tri=[&](int a,int b,int c){
  V norm=V::CrossProduct(P[b]-P[a],P[c]-P[a]);
  I.Append({a,c,b});N[a]+=norm;N[b]+=norm;N[c]+=norm;
 };
 for(int i=0;i<levels;i++)for(int j=0;j<count;j++){
  int a=idx(i,j),b=idx(i,j+1),c=idx(i+1,j+1),d=idx(i+1,j);
  tri(a,b,c);tri(a,c,d);
 }
 for(int k=start;k<N.Num();k++)if(!N[k].Normalize())N[k]=V::UpVector;
 // The flat crown is independently shaded so the cliff rim stays crisp.
 int last=P.Num();
 for(int j=0;j<count;j++){V rim=P[idx(levels,j)];P.Add(rim);N.Add(V(0));}
 for(int i=1;i<=5;i++){
  int ring=P.Num();
  double ratio=1.-i*.19999;
  for(int j=0;j<count;j++){
   V p=FMath::Lerp(V(at.X,at.Y,top+38*sector),P[idx(levels,j)],ratio);
   p.Z+=scale*89*(1-ratio)*FMath::PerlinNoise2D(FVector2D(p.X*.002,p.Y*.002));
   P.Add(p);N.Add(V(0));
  }
  for(int j=0;j<count;j++){
   int k=(j+1)%count;
   tri(last+j,last+k,ring+k);tri(last+j,ring+k,ring+j);
  }
  last=ring;
 }
 for(int k=idx(levels+1,0);k<N.Num();k++)if(!N[k].Normalize())N[k]=V::UpVector;
};
auto Mesa=[&](double x,double y,double length,double width,double height,double angle,bool close){
 double seed=faults.FRandRange(10,590);
 V center(x,y,0),along(cos(angle),sin(angle),0),side(-sin(angle),cos(angle),0);
 if(!close)height=FMath::Min(height,1.34*FMath::Min(length,width)+2900.);
 double top=Sand(x,y)+height;
 Table(center,length,width,top,angle,seed,close);
 for(int j=0;j<(close?11:5);j++){
  double u=faults.FRandRange(-1.04,1.04),v=(j%2?1:-1)*faults.FRandRange(.59,1.09);
  double fraction=faults.FRandRange(.39,.99);
  V a=center+along*(length*u)+side*(width*v);
  Table(a,length*faults.FRandRange(.14,.46),width*faults.FRandRange(.23,.59),top-(1-fraction)*height,
        angle+faults.FRandRange(-.29,.29),seed+j+31,close&&j<7);
 }
};
Mesa(-24400,-48000,9050,3650,9790,.31,true);
Mesa(-9400,-17700,6330,3230,6720,-.25,true);
Mesa(20800,-49200,7780,3690,11450,-.24,true);
Mesa(39800,-15200,6350,3820,8680,.16,true);
// A few isolated outliers in front of the continuous regional escarpment.
Mesa(-70600,-85300,12600,5510,5200,-.73,false);
Mesa(84100,14100,8430,4670,6810,.28,false);
Mesa(22800,84500,11640,5940,4490,-.45,false);
Mesa(-10300,-91400, 7510,3530,3760,1.08,false);
