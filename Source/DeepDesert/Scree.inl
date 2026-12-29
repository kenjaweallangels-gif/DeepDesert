// Wind-cut ledges and talus on the north lip of the excavation.
FRandomStream Erosion(3816);
auto Ledge=[&](double x,double y,double radius,double height,int layers){
 const int Sides=14;
 V Base(x,y,Sand(x,y)-height*.36),Profile[Sides],Lower[Sides],Upper[Sides];
 double turn=Erosion.FRandRange(-.49,.49);
 for(int i=0;i<Sides;i++){
  double a=turn+UE_DOUBLE_TWO_PI*i/Sides;
  Profile[i]=V(cos(a),.69*sin(a),0)*radius*Erosion.FRandRange(.76,1.14);
 }
 for(int row=0;row<=layers;row++){
  double f=double(row)/layers;
  double taper=1.09-.38*f-.25*pow(f,7)+Erosion.FRandRange(-.083,.066);
  for(int i=0;i<Sides;i++){
   V A=Profile[i]*taper*Erosion.FRandRange(.947,1.053);
   Upper[i]=Base+A+V(.15*radius*f,0,height*(f+.026*sin(i*3.1)+Erosion.FRandRange(-.11,.11)/layers)-.08*A.X);
  }
  for(int i=0;i<Sides;i++){
   int j=(i+1)%Sides;
   if(row){Face(Lower[i],Lower[j],Upper[j]); Face(Lower[i],Upper[j],Upper[i]);}
   if(row==layers)Face(Upper[i],Upper[j],Base+V(.15*radius,0,height*1.015));
  }
  for(int i=0;i<Sides;i++)Lower[i]=Upper[i];
 }
};
// Fractured sandstone: wind undercuts the softer beds, leaving raised lips.
// Share vertices inside each column so tiny triangles do not look like facets.
auto Outcrop=[&](double x,double y,double rad,double h){
 constexpr int S=112,T=82;
 int start=P.Num();
 double phase=Erosion.FRandRange(-3.14,3.14);
 V base(x,y,Sand(x,y)-h*.36);
 auto idx=[&](int i,int j){return start+i*S+(j+S)%S;};
 for(int i=0;i<=T;i++)for(int j=0;j<S;j++){
  double f=double(i)/T,a=j*UE_DOUBLE_TWO_PI/S;
  double u=cos(a),v=sin(a);
  double ledge=sin(31*f+phase+.4*u)+.48*sin(73*f+2*v);
  double slot=pow(.5+.5*cos(9*a+phase+.5*sin(5*f)+sin(3*a)),7);
  double grain=FMath::PerlinNoise3D(V(5*u,5*v,8*f+phase));
  double r=1.05-.23*f-.21*pow(f,9)+.087*sin(4*a+phase)+.066*cos(7*a-2*f)
           +.048*ledge-.18*slot+.082*grain+.012*Erosion.FRandRange(-1,1);
  // Close bedding planes and joint scars run continuously across the eroded face.
  double strike=f+.075*u+.016*grain+.008*cos(6*a+phase);
  double shale=sin(strike*113+phase+.62*sin(41*strike));
  double chip=FMath::PerlinNoise3D(V(16*u,16*v,34*f+phase));
  double face=sin(13*a+.44*sin(24*strike)+phase);
  r+=.018*shale+.031*chip-.05*pow(.5+.5*face,16)*(.58+.42*shale);
  V d(rad*(u*r+.08*f),rad*v*.72*r,h*(f+.026*sin(3*a+phase)+.017*grain));
  d.Z-=.08*d.X;
  P.Add(base+d); N.Add(V::ZeroVector);
 }
 auto triangle=[&](int a,int b,int c){
  V norm=V::CrossProduct(P[b]-P[a],P[c]-P[a]);
  I.Append({a,c,b});N[a]+=norm;N[b]+=norm;N[c]+=norm;
 };
 for(int j=0;j<S;j++){
  for(int i=0;i<T;i++){
   triangle(idx(i,j),idx(i,j+1),idx(i+1,j+1));
   triangle(idx(i,j),idx(i+1,j+1),idx(i+1,j));
  }
 }
 for(int i=start;i<N.Num();i++)N[i].Normalize();
 for(int j=0;j<S;j++){
  V A=P[idx(T,j)],B=P[idx(T,j+1)];
  Face(A,B,base+V(.08*rad,0,h*1.03));
 }
};
for(int i=0;i<34;i++){
 double x=Erosion.FRandRange(11700,21500),y=Erosion.FRandRange(4940,6320);
 double rad=Erosion.FRandRange(280,1420);
 Outcrop(x,y,rad,rad*Erosion.FRandRange(.82,1.98));
}
for(int i=0;i<1330;i++){
 double x=Erosion.FRandRange(11300,22100),y=Erosion.FRandRange(2440,4840);
 if(y<4650&&hypot(x-16940,y)<5000)continue;
 double rad=3+pow(Erosion.FRand(),4)*(.085*(y-2290));
 Ledge(x,y,rad,rad*Erosion.FRandRange(.53,1.32),3);
}

// Splintered fans of flat shale under outcrops.
for(int band=0;band<24;band++){
 double mid=Erosion.FRandRange(11850,21700),toe=Erosion.FRandRange(3420,4770);
 for(int j=0;j<68;j++){
  double x=mid+Erosion.FRandRange(-466,466),y=toe+Erosion.FRandRange(-620,460);
  if(hypot(x-16940,y)<4600)continue;
  double size=4+pow(Erosion.FRand(),4)*.078*(y-2410);
  Ledge(x,y,size,size*Erosion.FRandRange(.21,.56),2);
 }
}
