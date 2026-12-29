#include "../Source/DeepDesert/Sill33.h"
#include <cstdio>
int main(){
 using namespace Sill33;
 Erg::Field t;t.build(InnerBasin);Barchan::Surface s;s.build(t);
 for(int j=0;j<ny;j++)for(int i=0;i<nx;i++){
  float z=s.read(x(i)-1400,y(j)-1200)-cz;
  if(fwrite(&z,sizeof(float),1,stdout)!=1)return 1;
 }
}
