void ABasinPilot::DrawBrink(bool first,int x,int y){
 using namespace Brink;
 if(!first){
  bool moved=false;
  for(auto& site:GravelSites){
   V p=site.origin;
   double delta=Ridge.steps==0&&Ridge.elapsed==0?0.:FMath::Min(site.drop,Ridge.read(p.X,p.Y)-p.Z);
   if(delta==site.drop)continue;
   for(int k=site.begin;k<site.end;k++)StonePose[k].Z=StoneShape[k].Z+delta;
   site.drop=delta;moved=true;
  }
  if(moved)Gravel->UpdateMeshSection(0,StonePose,StoneNormals,{},TArray<FColor>(),{});
 }
 constexpr int sx=100,sy=120;
 static_assert((nx-1)%sx==0&&(ny-1)%sy==0);
 for(int i=0;i<nx-1;i+=sx)for(int j=0;j<ny-1;j+=sy){
  if(x>=0&&(x<i-16||x>i+sx+16||y<j-16||y>j+sy+16))continue;
  TArray<V> verts,norm;TArray<FColor> shade;TArray<int32> tri;
  constexpr int length=(sx+1)*(sy+1);
  verts.Reserve(length);norm.Reserve(length);shade.Reserve(length);
  if(first)tri.Reserve(sx*sy*6);
  for(int a=i;a<=i+sx;a++)for(int b=j;b<=j+sy;b++){
   int key=Brink::index(a,b);
   int k=verts.Add(V(Brink::x(a),Brink::y(b),datum+Ridge.h[key]));
   norm.Add(V(Ridge.h[Brink::index(a-1,b)]-Ridge.h[Brink::index(a+1,b)],
              Ridge.h[Brink::index(a,b-1)]-Ridge.h[Brink::index(a,b+1)],2*Brink::dx).GetSafeNormal());
   double s=FMath::Clamp(1.-.33*Ridge.pack[key]+.027*FMath::Min(0.,Ridge.h[key]-Ridge.rest[key]),.63,1.);
   shade.Add(FColor(255*s,255*s,255*s*s));
   if(first&&a>i&&b>j)tri.Append({k-sy-2,k,k-1,k-sy-2,k-sy-1,k});
  }
  int tile=i/sx*((ny-1)/sy)+j/sy;
  if(first){
   RidgeMesh->CreateMeshSection(tile,verts,tri,norm,{},shade,{},false);
   RidgeMesh->SetMaterial(tile,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/M42_Quartz21.M42_Quartz21")));
  }else RidgeMesh->UpdateMeshSection(tile,verts,norm,{},shade,{});
 }
}
void ABasinPilot::StepBrink(double dt){
 if(BrinkFilm)Breeze=Time>=9.6&&Time<27.;
 double local=FrontActive?Storm*FMath::SmoothStep(-5200.,2200.,FrontX-Brink::cx):0.;
 double strength=FMath::Max(local,Breeze?1.:0.);
 GustGain=FMath::FInterpConstantTo(GustGain,strength,dt,1.24);
 if(GustGain==0&&GustSpeed<=.245)return;
 GustClock+=dt;GustCarry+=dt;
 while(GustCarry>=Brink::tick){
  GustCarry-=Brink::tick;
  GustSpeed=.16+GustGain*(.52+.093*sin(1.71*GustClock)+.057*sin(4.09*GustClock+.46));
  Ridge.step(GustSpeed);
  if(GustSpeed>.245)DrawBrink(false,-1,0);
 }
}
void ABasinPilot::SandRibbons(){
 using namespace Brink;
 const V eye=Eye->GetComponentLocation();
 double near=1-FMath::SmoothStep(1600.,5100.,hypot(eye.X-cx,eye.Y-cy));
 CrestSound=near*GustGain*FMath::Clamp((GustSpeed-.15)*1.8,0.,1.2);
 SprayCount=0;
 if(CrestSound<.005){
  if(RidgeHaze->GetNumSections())RidgeHaze->ClearAllMeshSections();
  return;
 }
 TArray<V> verts,norm;TArray<int32> tri;TArray<FColor> shades;TArray<FVector2D> uv;
 auto ribbon=[&](V at,V span,double width,double alpha,FColor color){
  V side=V::CrossProduct(span,eye-at).GetSafeNormal()*width;
  if(alpha<1||side.IsNearlyZero())return;
  int p=verts.Num();
  verts.Append({at-span-side,at+span-side,at+span+side,at-span+side});
  tri.Append({p,p+1,p+2,p,p+2,p+3});
  uv.Append({FVector2D(0,0),FVector2D(1,0),FVector2D(1,1),FVector2D(0,1)});
  color.A=uint8(FMath::Min(228.,alpha));
  for(int j=0;j<4;j++){norm.Add(V::UpVector);shades.Add(color);}
  SprayCount++;
 };
 FRandomStream gusts(27104);
 for(int n=0;n<8240;n++){
  bool veil=n<179;
  double px=gusts.FRandRange(veil?-168:-774,veil?23:164);
  double py=gusts.FRandRange(-508,508);
  double period=veil?gusts.FRandRange(.59,1.57):gusts.FRandRange(.078,.262);
  double age=FMath::Frac(GustClock/period+gusts.FRand());
  double vx=gusts.FRandRange(130,veil?428:323),vy=gusts.FRandRange(-21,31);
  int k=Brink::index(int(px/Brink::dx+400),int(py/Brink::dx+240));
  double q=FMath::Min(1.,Ridge.flux[k]*8.2);
  if(q<.012)continue;
  double life=sin(age*UE_DOUBLE_PI),t=age*period;
  V p(cx+px+t*vx,cy+py+t*vy,0);
  double floor=Ridge.read(p.X,p.Y);
  double weight=q*life*near*GustGain;
  if(veil){
   p.Z=FMath::Max(floor,datum+Ridge.h[k]+t*(22+24*sin(py*.027+GustClock*1.16)))+7;
   V span(vx*.37,vy*.37,9*sin(py*.018+2*GustClock));
   ribbon(p,span,7+age*33,weight*12,FColor(160,99,53));
  }else{
   double start=datum+Ridge.h[k];
   double end=Ridge.read(cx+px+vx*period,cy+py+vy*period);
   double vz=(end-start)/period+490.5*period;
   p.Z=start+t*(vz-490.5*t)+.18;
   if(p.Z<=floor)continue;
   ribbon(p,V(vx,vy,vz-981*t)*.0027,.118,weight*205,FColor(253,204,139));
  }
 }
 if(verts.IsEmpty())RidgeHaze->ClearAllMeshSections();
 else RidgeHaze->CreateMeshSection(0,verts,tri,norm,uv,shades,{},false);
}
void ABasinPilot::ObserveBrink(double t){
 auto surface=[&](double x,double y,double z){
  V p(Brink::cx+x,Brink::cy+y,0);p.Z=FloorAt(p)+z;return p;
 };
 auto view=[&](V camera,V aim,double lens){
  camera.Z=FMath::Max(camera.Z,FloorAt(camera)+8.);
  Eye->SetFieldOfView(lens);
  Eye->SetWorldLocationAndRotation(camera,(aim-camera).Rotation());
 };
 auto print=[&](){
  V mark(Brink::cx-219,Brink::cy-10,Brink::datum+Ridge.rest[Brink::index(312,236)]);
  view(mark+V(-49,-39,64),mark,52);
 };
 if(t<4.2){
  double u=t/4.2;
  view(surface(-1310+781*u,-732+542*u,1178-939*u),surface(-32,96,117),66);
 }else if(t<7.4){
  view(surface(Pos.X-Brink::cx-9,-56,64),surface(Pos.X-Brink::cx-91,0,1),67);
 }else if(t<10.4)print();
 else if(t<14.8){
  double u=(t-10.4)/4.4;
  view(surface(-340+188*u,-148,53-31*u),surface(-50,-13,15),56);
 }else if(t<19.7){
  double u=(t-14.8)/4.9;
  view(surface(337-124*u,-659+267*u,313+11*u),surface(45,99,10),58);
 }else if(t<23.1)print();
 else if(t<27.4){
  double u=(t-23.1)/4.3;
  view(surface(166+22*u,610-302*u,143+51*u),surface(-9,-32,19),51);
 }else if(t<30.7)print();
 else{
  double u=(t-30.7)/5.3;
  V lookout=surface(-349-2540*u,434+1860*u,413+3460*u);
  view(lookout,V(Brink::cx+2670,Brink::cy-6310,Brink::datum+126+960*u),69);
 }
}
