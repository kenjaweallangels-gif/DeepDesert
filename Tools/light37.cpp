// Diffuse transfer on the actual two sandstone meshes. All lengths are cm.
// Each sample starts cosine-weighted in the vertex hemisphere. Integrate the
// visible sky, near-field occlusion and light returning from sand or rock.
// Portable cache accepts progressive batches with checksums of the inputs.
#include <embree4/rtcore.h>
#include "../Source/DeepDesert/Shelf34.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <omp.h>
namespace fs=std::filesystem;
using namespace std;
struct Vec {
 float x,y,z;
 Vec operator+(Vec q)const{return {x+q.x,y+q.y,z+q.z};}
 Vec operator-(Vec q)const{return {x-q.x,y-q.y,z-q.z};}
 Vec operator*(float s)const{return {x*s,y*s,z*s};}
 float dot(Vec b)const{return x*b.x+y*b.y+z*b.z;}
 Vec cross(Vec b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 Vec unit()const{return (*this)*(1.f/sqrtf(max(1.e-19f,dot(*this))));}
};
uint32_t mix(uint32_t x){
 x^=x>>16; x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);
}
struct Sample {
 uint32_t key;
 float next(){key+=0x9e3779b9;return (mix(key)>>8)*(1.f/16777216);}
 Vec cosine(Vec n){
  float t=next(),a=6.28318530718f*next();
  Vec u=(abs(n.z)<.87f?Vec{0,0,1}:Vec{1,0,0}).cross(n).unit();
  return (u*cosf(a)+n.cross(u)*sinf(a))*sqrtf(t)+n*sqrtf(1-t);
 }
};
struct Mesh {vector<Vec> p,n;vector<unsigned> idx;};
using Sums=array<double,4>;
struct Header {uint32_t magic=0x37334C44,arch=0,shelf=0,spp=0,id=2166136261u;};
static_assert(sizeof(Header)==20);
void require(bool ok,const char* why){if(!ok)throw runtime_error(why);}
template<class T> void readFile(ifstream& in,T* q,size_t n){in.read((char*)q,n*sizeof(T));require(in.good(),"truncated mesh or cache");}
Mesh readMesh(bool shelf,Header& header,Shelf34::Apron& hill){
 string name=shelf?"Content/Shelf34.bin":"Content/Window33.bin";
 ifstream f(name,ios::binary);
 unsigned h[7]={};readFile(f,h,shelf?5:7);
 require(h[0]==(shelf?0x34464853u:0x33435241u)&&h[1]>1000&&h[1]<2000000&&h[2]<16000000&&h[2]%3==0,"geometry format");
 (shelf?header.shelf:header.arch)=h[1];
 Mesh m;m.p.resize(h[1]);m.n.resize(h[1]);m.idx.resize(h[2]);
 for(unsigned i=0;i<h[1];i++){
  float v[8];readFile(f,v,shelf?8:7);
  for(unsigned j=0;j<6;j++)header.id=(header.id^bit_cast<unsigned>(v[j]))*16777619u;
  m.p[i]={v[0]+(shelf?float(Shelf34::ox):0.f),v[1]+(shelf?float(Shelf34::oy):0.f),v[2]};
  m.n[i]=Vec{v[3],v[4],v[5]}.unit();
 }
 readFile(f,m.idx.data(),h[2]);
 for(unsigned k:m.idx){
  require(k<m.p.size(),"mesh index");header.id=(header.id^k)*16777619u;
 }
 if(shelf){hill.site.resize(Sill33::nx*Sill33::ny);readFile(f,hill.site.data(),hill.site.size());}
 return m;
}
Mesh ground(Shelf34::Apron& hill){
 using namespace Sill33;
 Erg::Field t;t.build(InnerBasin);Barchan::Surface b;b.build(t);hill.init(b,false);
 Sill33::Bed arch;arch.reset();Mesh m;
 constexpr int cols=321,rows=513;
 for(int j=0;j<rows;j++)for(int i=0;i<cols;i++){
  double x=(i-200)*12.5,y=(j-256)*12.5;
  float z=b.read(x+cx,y+cy)-cz+hill.read(x+cx,y+cy)+arch.read(x+cx,y+cy);
  unsigned k=m.p.size();m.p.push_back({float(x),float(y),z});
  if(i&&j)m.idx.insert(m.idx.end(),{k-cols-1,k-1,k,k-cols-1,k,k-cols});
 }
 return m;
}
void attach(RTCDevice device,RTCScene scene,const Mesh& m,unsigned id){
 RTCGeometry obj=rtcNewGeometry(device,RTC_GEOMETRY_TYPE_TRIANGLE);
 auto v=rtcSetNewGeometryBuffer(obj,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,12,m.p.size());
 auto t=rtcSetNewGeometryBuffer(obj,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,12,m.idx.size()/3);
 memcpy(v,m.p.data(),12*m.p.size());memcpy(t,m.idx.data(),4*m.idx.size());
 rtcCommitGeometry(obj);rtcAttachGeometryByID(scene,obj,id);rtcReleaseGeometry(obj);
}
Sums path(RTCScene scene,Vec p,Vec n,Sample rng){
 Sums v={};double throughput=1.;bool sandy=false;
 for(int depth=0;depth<=3;depth++){
  Vec d=rng.cosine(n);RTCRayHit h={};
  h.ray.org_x=p.x;h.ray.org_y=p.y;h.ray.org_z=p.z;
  h.ray.dir_x=d.x;h.ray.dir_y=d.y;h.ray.dir_z=d.z;
  h.ray.tnear=.065f;h.ray.tfar=7200.f;h.ray.mask=~0u;h.hit.geomID=RTC_INVALID_GEOMETRY_ID;
  rtcIntersect1(scene,&h);
  if(h.hit.geomID==RTC_INVALID_GEOMETRY_ID){
   double sky=clamp(.65+.35*d.z,.0,1.);
   if(!depth)v[0]=sky;else{v[2]=throughput*sky;if(sandy)v[3]=v[2];}
   break;
  }
  if(!depth)v[1]=exp(-h.ray.tfar/24.);
  if(depth==3)break;
  n=Vec{h.hit.Ng_x,h.hit.Ng_y,h.hit.Ng_z}.unit();
  if(n.dot(d)>0)n=n*(-1.f);
  p=p+d*h.ray.tfar+n*.082f;
  bool sand=h.hit.geomID==2;
  sandy|=sand;throughput*=sand?.47:.31;
 }
 return v;
}
template<class T>void publish(const fs::path& out,const Header& h,const vector<T>& data){
 auto tmp=out.string()+".tmp";
 ofstream stream(tmp,ios::binary);stream.write((const char*)&h,sizeof(h));
 stream.write((const char*)data.data(),data.size()*sizeof(T));stream.close();
 require(bool(stream),"output write");fs::rename(tmp,out);
}
int main(int argc,char** argv){
 try{
  require(argc==4,"usage: light37 cache.bin output.bin target_spp");
  auto start=chrono::steady_clock::now();
  fs::path cache=argv[1],out=argv[2];int target=stoi(argv[3]);
  require(target>0&&target<=131072,"bad sample count");
  Header hdr;Shelf34::Apron hill;
  auto arch=readMesh(false,hdr,hill),shelf=readMesh(true,hdr,hill);
  int count=int(hdr.arch+hdr.shelf);vector<Sums> sums(count);
  if(fs::exists(cache)){
   ifstream f(cache,ios::binary);Header old;readFile(f,&old,1);
   require(old.magic==hdr.magic&&old.arch==hdr.arch&&old.shelf==hdr.shelf&&old.id==hdr.id,"cache belongs to another geometry");
   readFile(f,sums.data(),count);hdr.spp=old.spp;
   require(int(hdr.spp)<=target,"target below cached sample count");
  }
  auto sand=ground(hill);
  RTCDevice device=rtcNewDevice("threads=4");require(device,"Embree init");
  RTCScene scene=rtcNewScene(device);attach(device,scene,arch,0);attach(device,scene,shelf,1);attach(device,scene,sand,2);
  rtcCommitScene(scene);require(rtcGetDeviceError(device)==RTC_ERROR_NONE,"Embree scene");
  vector<array<uint8_t,4>> values(count);
  int first=hdr.spp;
  #pragma omp parallel for schedule(dynamic,128)
  for(int i=0;i<count;i++){
   bool west=unsigned(i)>=hdr.arch;
   auto& m=west?shelf:arch;unsigned k=west?i-hdr.arch:i;
   Vec n=m.n[k],p=m.p[k]+n*(west?.13f:.3f);
   auto& a=sums[i];
   for(int q=first;q<target;q++){
    auto l=path(scene,p,n,{mix(i*0x85ebca6bu)^mix(unsigned(q)+658027u)});
    for(int j=0;j<4;j++)a[j]+=l[j];
   }
   for(int j=0;j<4;j++)values[i][j]=uint8_t(round(clamp(a[j]/target,0.,1.)*255));
  }
  rtcReleaseScene(scene);rtcReleaseDevice(device);
  hdr.spp=target;publish(cache,hdr,sums);publish(out,hdr,values);
  cout<<"vertices="<<count<<" arch="<<hdr.arch<<" shelf="<<hdr.shelf<<" fingerprint="<<hdr.id<<" previous="<<first<<" samples="<<target<<" seconds="<<chrono::duration<double>(chrono::steady_clock::now()-start).count()<<endl;
 }catch(const exception& e){cerr<<e.what()<<endl;return 1;}
}
