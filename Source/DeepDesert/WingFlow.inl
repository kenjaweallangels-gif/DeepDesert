// Fixed 10 Hz finite-volume sweep, in cm on the 12.5 cm work bed.
// One flux per source with the same amount added to the four downstream cells.
void ABasinPilot::Scour(double D,double AGL){
 const double h=FMath::Max(0.,AGL*.01);
 JetSpeed=DuneDrive::jet(h,Rotor,.01*Velocity.Size2D());
 if(Attack>=9||JetSpeed<4||Craft.X<Bed::Left-1400||Craft.X>34400||FMath::Abs(Craft.Y)>3850)return;
 ScourClock+=D;
 if(ScourClock<.1)return;
 ScourClock-=.1;
 int a=FMath::Max(1,int((Craft.X-1900-Bed::Left)/Bed::Pitch));
 int b=FMath::Min(Bed::NX-2,int((Craft.X+1900-Bed::Left)/Bed::Pitch));
 V dir=Ship->GetForwardVector().GetSafeNormal2D(),span(-dir.Y,dir.X,0);
 double pulse=.87+.13*cos(Beats*2),width=1+.047*h;
 int first=Bed::NX,last=-1;
 for(int i=a;i<=b;i++)for(int j=1;j<Bed::NY-1;j++){
  V p(Bed::Left+i*Bed::Pitch-Craft.X,Bed::Bottom+j*Bed::Pitch-Craft.Y,0);
  double x=p.Dot(dir)+187,y=p.Dot(span);
  double r2=(x*x/(286*286)+FMath::Square((FMath::Abs(y)-554)/237))/FMath::Square(width);
  if(r2>4.5)continue;
  int src=Bed::At(i,j);
  double q=DuneDrive::flux(JetSpeed*pulse,r2,FMath::Clamp((BedRest[src]-Depths[src])/46.,0.,1.));
  if(q<=0)continue;
  V d=(dir*x+span*(y-FMath::Sign(y)*390)).GetSafeNormal2D();
  double amount=FMath::Min(.49,q*.32);
  double stride=1.6+1.9*q;
  double u=i+d.X*stride,v=j+d.Y*stride;
  int m=int(u),n=int(v);
  if(m<1||m>=Bed::NX-2||n<1||n>=Bed::NY-2)continue;
  double sx=u-m,sy=v-n;
  Drift[src]-=amount;
  Drift[Bed::At(m,n)]+=amount*(1-sx)*(1-sy);
  Drift[Bed::At(m+1,n)]+=amount*sx*(1-sy);
  Drift[Bed::At(m,n+1)]+=amount*(1-sx)*sy;
  Drift[Bed::At(m+1,n+1)]+=amount*sx*sy;
  first=FMath::Min(first,FMath::Min(i,m));last=FMath::Max(last,FMath::Max(i,m+1));
  Displaced+=amount*Bed::Pitch*Bed::Pitch*.001;
 }
 if(first>last)return;
 for(int i=first;i<=last;i++)for(int j=1;j<Bed::NY-1;j++){
  int k=Bed::At(i,j);
  float old=Depths[k];
  Depths[k]+=Drift[k];Drift[k]=0;
  Lost+=(Depths[k]-old)*Bed::Pitch*Bed::Pitch*.001;
 }
 for(int tile=(first-1)/Bed::Span;tile<=FMath::Min(23,(last+1)/Bed::Span);tile++)DrawBed(tile,false);
}
void ABasinPilot::ObserveContact(double t,V q){
 auto shot=[&](V at,V target,double fov){
  Eye->SetFieldOfView(fov);
  Eye->SetWorldLocationAndRotation(at,(target-at).Rotation());
 };
 if(t<4.8){
  double a=-.88-.102*t;
  shot(q+V(7070*cos(a),7070*sin(a),1430-179*t),q+V(40,0,810),57);
 }else if(t<9.){
  double u=t-4.8;
  shot(q+V(2620-185*u,-2260,143+25*u),q+V(1480,-1540,167),55);
 }else if(t<13.7){
  double u=t-9;
  shot(q+V(-2350-106*u,-1860,153-13*u),q+V(-1720,-1360,57),63);
 }else if(t<17.5){
  double u=t-13.7;
  shot(q+V(-3210-390*u,-1290+120*u,585+295*u),q+V(-2510,-870,70),64);
 }else if(t<22.6){
  double u=t-17.5;
  shot(Craft+V(-2220,1440-261*u,496+178*u),Craft+V(800,0,63),62);
 }else if(t<26.2){
  double u=t-22.6;
  shot(V(16920-220*u,-2320,810+140*u),Craft+V(-125,0,0),58);
 }else if(t<30.2){
  double u=t-26.2;
  shot(V(16690,-951-60*u,101+31*u),Craft+V(0,0,-13),66);
 }else if(t<34.5){
  double u=t-30.2;
  shot(V(15020+115*u,-417,59),V(15381,-181,-15),58);
 }else if(t<38.3){
  double u=t-34.5;
  shot(V(14300,-2010-145*u,1360+360*u),Craft+V(-135,0,-113),58);
 }else{
  double u=t-38.3;
  shot(Craft+V(2150-106*u,-1360-220*u,820-170*u),Craft+V(-240,0,-210),58);
 }
}
