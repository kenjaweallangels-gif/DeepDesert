 // Original sand-service pressure suit with a corrugated neck seal,
 // wraparound eye shield and a pair of replaceable dust cartridges.
 for(int i=0;i<6;i++)rod(suit,i%2?glove:iron,V(1,0,149+i*1.65),V(1,0,151+i*1.65),26-.51*i);
 Helmet32=add.operator()<USceneComponent>(suit);
 auto* helmet=Helmet32.Get();helmet->SetRelativeLocation(V(2,0,157));
 loft(helmet,ceramic,{{-1,8,9,0,0},{3,11,11,-1,0},{8,14,13,-2,0},{18,15,14.4,-2,0},
   {23,14.7,14,-2,0},{27,12.7,12.9,-2,0},{30,9,10,-2,0},{32,4,5,-2,0},{32.6,.32,.5,-2,0}},0.);
 loft(helmet,paint,{{24,14.8,14.58,-2,0},{26.1,14.1,13.97,-2,0}},0.);
 part(helmet,sphere,glove,V(7.5,0,16.7),V(24,30,20),R(-3,0,0));
 part(helmet,sphere,visor,V(8.9,0,17.1),V(23,29.3,17),R(-3,0,0));
 part(helmet,sphere,iron,V(13,0,6.1),V(14,22,12));
 part(helmet,sphere,glove,V(13,0,10),V(12,10,9));
 for(int i=-3;i<=3;i++)rod(helmet,steel,V(19.2,i*1.27,4),V(19.2,i*1.27,8.5),.64);
 for(int j=0;j<20;j++){
  double a=(j-10)*.121,b=a+.121;
  auto edge=[](double t){return V(8+12.3*cos(t),14.9*sin(t),24.8-4.1*t*t);};
  rod(helmet,iron,edge(a),edge(b),1.8);
 }
 for(int s:{-1,1}){
  rod(helmet,glove,V(-2,11*s,14),V(-2,15*s,14),12.8);
  rod(helmet,steel,V(-2,15*s,14),V(-2,16*s,14),10.4);
  rod(helmet,iron,V(-2,16*s,14),V(-2,17*s,14),7.3);
  rod(helmet,paint,V(-2,17*s,14),V(-2,17.5*s,14),3.7);
  for(int j=0;j<7;j++){
   double a=UE_DOUBLE_TWO_PI*j/7;
   V screw(-2+4.4*cos(a),16*s,14+4.4*sin(a));
   rod(helmet,iron,screw,screw+V(0,.5*s,0),.67);
  }
  rod(helmet,iron,V(9,8*s,6),V(14,12*s,6),8.6);
  rod(helmet,metal,V(14,12*s,6),V(16,13.6*s,6),8.3);
  rod(helmet,glove,V(16,13.6*s,6),V(16.6,14*s,6),6.2);
  rod(helmet,steel,V(-1,15*s,18),V(-6,13*s,27),1.53);
 }
 rod(helmet,iron,V(-6,-11,27),V(11,-11,27),6);
 rod(helmet,metal,V(10,-11,27),V(13,-11,27),7.2);
 rod(helmet,cool,V(13,-11,27),V(13.45,-11,27),5.5);
 rod(helmet,glove,V(-6,13,16),V(-13,10,44),1.12);
 // Hose sections are refitted each frame between helmet and pack.
 for(int s:{-1,1})for(int n=0;n<26;n++)
  Hoses32.Add(rod(suit,n%3?glove:iron,V(0),V(0,0,1),n%3?3.8:4.2));
 for(int s:{-1,1}){
  auto* upper=add.operator()<USceneComponent>(Deck32);
  auto* lower=add.operator()<USceneComponent>(Deck32);
  auto* palm=add.operator()<USceneComponent>(Deck32);
  Upper32.Add(upper);Lower32.Add(lower);Palms32.Add(palm);
  loft(upper,fabric,{{-5.3,4,5,0,0},{-1,8,9,0,0},{6,9,9.3,0,0},{11,8.6,9.2,0,0},
    {19,7.3,8.1,0,0},{27,6.6,7.2,0,0},{33.2,6,6.6,0,0}},.49);
  loft(upper,orange,{{5,9.4,9.8,0,0},{10.7,9.2,9.95,0,0}},.12);
  loft(upper,glove,{{19.5,8,8.9,0,0},{22,7.95,8.8,0,0}},.11);
  part(lower,sphere,glove,V(0),V(14.6,14.1,14.8));
  loft(lower,fabric,{{0,6,6,0,0},{5,7.3,7.5,0,0},{13,6.65,7,0,0},{19,6,6,0,0},
    {25,5.1,5,0,0},{30,4.3,4.7,0,0}},.48);
  for(int i=0;i<3;i++)rod(lower,i==1?steel:glove,V(0,0,21+i*2),V(0,0,23+i*2),12.8-.5*i);
  part(palm,sphere,glove,V(-2.3,s*1.,0),V(9,8.7,11.3));
  part(palm,sphere,iron,V(-4.4,2*s,1),V(4,6,8));
  for(int i=0;i<4;i++){
   double z=-3.6+2.32*i;
   V knuckle(.53,3.8*s,z),bend(3.42,2.1*s,z-.23),tip(2.49,-1.7*s,z-.55);
   part(palm,sphere,glove,knuckle,V(3.6,3.3,2.5));
   rod(palm,glove,knuckle,bend,2.27);rod(palm,glove,bend,tip,2.2);
   part(palm,sphere,glove,bend,V(2.45,2.45,2.41));
  }
  rod(palm,glove,V(-3,-2*s,2.26),V(2,-3*s,4.3),3.06);
  auto* stick=add.operator()<USceneComponent>(Deck32);
  stick->SetRelativeLocation(V(45,34*s,97.6));Rods32.Add(stick);
  rod(stick,steel,V(0),V(0,0,17),2.71);rod(stick,glove,V(0,0,13),V(0,0,26),4.56);
  rod(stick,paint,V(0,0,26),V(0,0,27),4.2);
 }
