// Colluvial fans in the lee of the four major escarpments. A fan has a
// long weathered toe. Individual blocks grow smaller away from the talus.
FRandomStream screeStream(883);
auto rubble=[&](V at,double r){
 double turn=screeStream.FRandRange(-3.14,3.14);
 double rise=r*screeStream.FRandRange(.32,1.3);
 double tilt=screeStream.FRandRange(-.32,.32),lean=screeStream.FRandRange(-.39,.38);
 V rim[6],foot[6];
 for(int i=0;i<6;i++){
  double a=turn+i*UE_DOUBLE_PI/3.;
  V v=V(cos(a),.73*sin(a),0)*r*screeStream.FRandRange(.71,1.26);
  foot[i]=at+v-V(0,0,r*.91);
  rim[i]=at+v*screeStream.FRandRange(.46,.93)+V(.105*r,0,rise*.52+v.X*tilt+v.Y*lean);
 }
 for(int i=0;i<6;i++){
  int k=(i+1)%6;Face(foot[i],foot[k],rim[k]);Face(foot[i],rim[k],rim[i]);Face(rim[i],rim[k],at+V(.117*r,-.14*r,rise));
 }
};
auto fan=[&](double x,double y,double length,double width,double turn){
 V along(cos(turn),sin(turn),0),side(-sin(turn),cos(turn),0);
 for(int j=0;j<20;j++){
  double a=j*UE_DOUBLE_TWO_PI/20.+screeStream.FRandRange(-.08,.08);
  V root=V(x,y,0)+along*(.92*length*cos(a))+side*(.91*width*sin(a));
  V radial=(along*cos(a)+side*sin(a)).GetSafeNormal();
  V across(-radial.Y,radial.X,0);
  double span=screeStream.FRandRange(2410,4140),height=span*screeStream.FRandRange(.36,.58);
  double w=screeStream.FRandRange(1020,2520);
  auto fanPoint=[&](double t,double b){
   V p=root+radial*(span*t)+across*(w*b*(.41+.66*t));
   double lip=FMath::Square(1.-b*b);
   double noise=FMath::PerlinNoise2D(FVector2D(.0026*p.X,.0026*p.Y));
   p.Z=Sand(p.X,p.Y)-62+height*FMath::Max(0.,1-t)*lip*(.97+.16*noise)*FMath::SmoothStep(-.54,-.22,t);
   return p;
  };
  V prev[14];
  for(int m=0;m<=16;m++){
   V next[14];
   for(int n=0;n<14;n++){
    next[n]=fanPoint(-.54+1.54*m/16.,2.*n/13.-1.);
    if(m&&n){Face(prev[n-1],next[n-1],next[n]);Face(prev[n-1],next[n],prev[n]);}
   }
   for(int n=0;n<14;n++)prev[n]=next[n];
  }
  for(int k=0;k<93;k++){
   double t=screeStream.FRandRange(.01,1.29),b=screeStream.FRandRange(-1,1);
   V seed=fanPoint(t,b);
   double radius=(18+pow(screeStream.FRand(),3)*373)*(1.23-.68*t);
   seed.Z=FMath::Max(Sand(seed.X,seed.Y),seed.Z)-.19*radius;
   rubble(seed,radius);
  }
 }
};
fan(-24400,-48000,9050,3650,.31);
fan(-9400,-17700,6330,3230,-.25);
fan(20800,-49200,7780,3690,-.24);
fan(39800,-15200,6350,3820,.16);
// Sparse lag gravel is exposed in the hollows, without crossing the skids.
for(int site=0;site<3;site++)for(int j=0;j<1650;j++){
 double x=site==1?51200.:-67200.,y=site==2?56200.:-32600.;
 double u=screeStream.FRandRange(-3170,3170),v=screeStream.FRandRange(-3260,3260);
 if(hypot(u,v)<691)continue;
 double band=FMath::PerlinNoise2D(FVector2D(.0018*u,.0035*v));
 if(band<.14)continue;
 double r=1.6+pow(screeStream.FRand(),5.)*62.*band;
 rubble(V(x+u,y+v,Sand(x+u,y+v)-.2*r),r);
}
