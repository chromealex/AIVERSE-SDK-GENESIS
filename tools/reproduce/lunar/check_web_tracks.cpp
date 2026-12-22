// GPU-TWIN: exempt — CPU checks of static mesh topology and contact sampling.
#include "WebTracks.h"
#include "WebAtlas.h"
#include <iostream>
#include <map>
#include <cassert>
using namespace lunar::flight;
using namespace aiverse::render;
int main(){
 constexpr float eps=.001f;
 const float l=(5-heightSegment(-2,0,5,8,1-eps))/eps;
 const float r=(heightSegment(0,5,8,1,eps)-5)/eps;
 assert(std::abs(l-r)<.1f);
 for(int i=0;i<=100;++i){
  float z=heightSegment(9,0,5,-10,i*.01f);
  assert(z>=0 && z<=5);
 }
 std::vector<int16_t> grid(32);
 std::iota(grid.begin(),grid.end(),0);
 const std::array<float,2> poles{3,29};
 auto globe=[&](double x,double y){return sampleHeight<8,4,true>(grid,x,y,&poles);};
 assert(globe(-.5,2)==globe(7.5,2));
 assert(globe(1,-.5)==3 && globe(6,3.5)==29);
 assert((sampleHeight<8,4,false>(grid,7,3)==31));
 double lat,lon;
 std::string name;
 WebTracks t;
 int runs=0;
 while(std::cin>>name>>lat>>lon){
  ++runs;
  Model m;
  constexpr int n=321;
  std::vector<float> axis;
  for(int i=0;i<n;++i){
   const double x=(i-160)*.375;
   axis.push_back(x-60*.62/std::numbers::pi*std::sin(std::numbers::pi*x/60));
  }
  t.clearContacts();
  if(name=="A11_PSE")t.protect(0,0,1.08f);
  assert(t.prepare(axis,lat*std::numbers::pi/180,lon*std::numbers::pi/180,name=="approach"?-6.:0.));
  if(name=="eva"){
   WebTracks carved;
   carved.press(t,axis,{{0,0,0},{.01,.02,.4},{.15,.59,.2}},.15,.59);
   t=std::move(carved);
  }
  for(float z:axis)for(float x:axis){ auto& v=m.vertices.emplace_back();v.pos={x,0,z};v.color=0xffaaaaaa; }
  std::map<std::pair<int,int>,int> edges;
  auto tri=[&](int a,int b,int c){
   auto p=m.vertices[a].pos,q=m.vertices[b].pos,r=m.vertices[c].pos;
   assert(cross(q-p,r-p).y>0); // Winding and nonzero projected area.
   for(auto [s,e]:{std::pair{a,b},std::pair{b,c},std::pair{c,a}})edges[std::minmax(s,e)]++;
  };
  for(int j=0;j<n-1;++j)for(int i=0;i<n-1;++i){
   const int k=j*n+i;
   if(!t.refine(m,k,n,tri)){tri(k,k+n,k+1);tri(k+1,k+n,k+n+1);}
  }
  t.finish(m,n);int boundary=0,deformed=0,distant=0;
  for(auto& [key,deg]:edges){assert(deg==1||deg==2);boundary+=deg==1;}
  std::vector<float3> p;
  for(auto& v:m.vertices){p.push_back(v.pos);if(v.pos.y<-.001){++deformed;distant+=std::hypot(v.pos.x,v.pos.z)>10;}}
  if(name=="Luna21"){
   // Move the camera alone to a distant rut, without stamping an EVA boot.
   const auto at=std::find_if(p.begin(),p.end(),[](float3 v){
    return v.y<-.01f && std::abs(std::hypot(v.x,v.z)-40.f)<.5f;
   });
   assert(at!=p.end() && t.nearTrack(at->x,at->z));
   WebTracks moved;
   moved.press(t,axis,{},at->x,at->z);
   Model zoom;
   for(float z:axis)for(float x:axis)zoom.vertices.emplace_back().pos={x,0,z};
   auto emit=[](int,int,int){};
   for(int j=0;j<n-1;++j)for(int i=0;i<n-1;++i)moved.refine(zoom,j*n+i,n,emit);
   moved.finish(zoom,n);
   auto cleats=[&](const Model& model){
    return std::count_if(model.vertices.begin(),model.vertices.end(),[&](const auto& v){
     return v.pos.y<-.023f && std::hypot(v.pos.x-at->x,v.pos.z-at->z)<2.5f;
    });
   };
   std::cout<<"Luna21 40m cleats "<<cleats(m)<<" -> "<<cleats(zoom)<<std::endl;
   assert(cleats(zoom)>cleats(m)+100 && zoom.vertices.size()-n*n<=165000);
   // The grid gathers around the camera. Queries must follow the bent lines.
   std::vector<float3> q;
   for(const auto& v:zoom.vertices)q.push_back(v.pos);
   const auto cell=[&](double x){return int(std::upper_bound(axis.begin(),axis.end(),x)-axis.begin())-1;};
   const int ci=cell(at->x),cj=cell(at->z);
   int close=0,found=0;
   for(const auto& v:q)close+=std::hypot(v.x-at->x,v.z-at->z)<.005f;
   for(int j=cj-1;j<=cj+1;++j)for(int i=ci-1;i<=ci+1;++i)for(int a=1;a<40;++a)for(int b=1;b<40;++b){
    WebTracks::Hit h;
    if(!moved.hit(j*n+i,a/40.,b/40.,h,q))continue;
    const auto r=q[h.a]*h.x+q[h.b]*h.y+q[h.c]*h.z;
    assert(std::min({h.x,h.y,h.z})>=-1.e-4f);
    assert(std::abs(r.x-std::lerp(axis[i],axis[i+1],a/40.))<.00002 && std::abs(r.z-std::lerp(axis[j],axis[j+1],b/40.))<.00002);
    ++found;
   }
   std::cout<<"Luna21 vertices within 5 mm "<<close<<" queries "<<found<<std::endl;
   assert(close>300 && found>1000);
  }
  if(name=="ChangE3" || name=="Yutu1"){
   // Both ends must see the complete traverse. Every 25 cm annulus
   // through the middle intersects two pressed wheel lanes.
   std::array<int,60> bins{};
   for(const auto& v:p)if(v.y<-.006f) {
    const int bin=int(std::hypot(v.x,v.z)*4);
    if(bin<60)++bins[bin];
   }
   int least=99;
   for(int i=16;i<60;++i)least=std::min(least,bins[i]);
   std::cout<<name<<" annulus minimum "<<least<<std::endl;
   assert(least>=6);
  }
  if(name=="A11_PSE"){
   int interior=0,compact=0;
   for(const auto& v:m.vertices) {
    const float r=std::hypot(v.pos.x,v.pos.z);
    if(r>2 && r<8 && v.pos.y<-.01f) {
     ++interior;
     compact+=(v.color&255)<145;
    }
   }
   std::cout<<"PSE interior="<<interior<<" compressed="<<compact<<std::endl;
   assert(interior>100 && compact>interior/2);
  }
  if(name=="approach"){
   // 0.67471 N, 23.47271 E relative to the Apollo 11 landing origin.
   const double x=-.00043*std::numbers::pi/180*1737400,z=-.00055*std::numbers::pi/180*1737400;
   assert(t.nearTrack(x,z));
   WebTracks moved;
   moved.press(t,axis,{},x,z);
   Model zoom;
   for(float b:axis)for(float a:axis){
    auto& v=zoom.vertices.emplace_back();v.pos={a,0,b};v.color=0xffaaaaaa;
   }
   auto emit=[](int,int,int){};
   for(int j=0;j<n-1;++j)for(int i=0;i<n-1;++i)moved.refine(zoom,j*n+i,n,emit);
   moved.finish(zoom,n);
   int light=0,dark=0;
   for(auto& v:zoom.vertices)if(std::hypot(v.pos.x-x,v.pos.z-z)<1 && v.pos.y<-.009f){
    light+=(v.color&255)>157;
    dark+=(v.color&255)<94;
   }
   std::cout<<"Apollo offset ribs "<<light<<" grooves "<<dark<<std::endl;
   assert(light>300 && dark>300 && zoom.vertices.size()-n*n<=110000);
  }
  if(name=="approach"){
   // Default Apollo descent intersects the heel 14 cm west of the aim.
   int detail=0;
   for(const auto& v:m.vertices)
    if(std::hypot(v.pos.x+6.138,v.pos.z+.0105)<.065 && v.pos.y<-.005f)++detail;
   std::cout<<"heel="<<detail<<std::endl;
   assert(detail>900);
  } else if(name=="boots") {
   int filtered=0,clear=0,overhang=0;
   for(int i=-100;i<=100;++i)for(int j=-100;j<=100;++j) {
    const double x=.002*i,z=.002*j;
    if(!t.touchesSole(axis,x,z,0)) {
     ++clear;
     if(t.touchesSole(axis,x,z,.006f))++overhang;
    }
   }
   assert(clear>1000&&overhang>100);
   std::cout<<"clear="<<clear<<" overhang="<<overhang<<std::endl;
   for(const auto& v:m.vertices) {
    if(v.pos.y>=-.005f || v.nrm.y!=1.f)continue;
    assert(t.touchesSole(axis,v.pos.x,v.pos.z,0));
    assert(std::isfinite(v.nrm.x)&&std::isfinite(v.nrm.z));
    ++filtered;
   }
   assert(filtered>100);
  }
  else if(name=="eva")assert(t.touchesSole(axis,0,0,.001f));
  else assert(!t.touchesSole(axis,0,0,.001f));
  // The collision query must recover each sample on the same triangle,
  // including collapsed boundary strips on both sides of each corner.
  int hits=0;
  for(int j=0;j<n-1;++j)for(int i=0;i<n-1;++i){
   for(double u:{.01,.26,.49,.8,.99})for(double v:{.01,.26,.49,.8,.99}){
    WebTracks::Hit q;
    if(!t.hit(j*n+i,u,v,q,p))continue;
    assert(q.x>=-1.e-5 && q.y>=-1.e-5 && q.z>=-1.e-5);
    auto r=p[q.a]*q.x+p[q.b]*q.y+p[q.c]*q.z;
    assert(std::abs(r.x-std::lerp(axis[i],axis[i+1],u))<.00002);
    assert(std::abs(r.z-std::lerp(axis[j],axis[j+1],v))<.00002);
    ++hits;
   }
  }
  std::cout<<name<<" verts="<<m.vertices.size()-n*n<<" boundary="<<boundary<<" pressed="<<deformed<<" beyond10m="<<distant<<" hits="<<hits<<std::endl;
  assert(boundary==4*(n-1)); // Only the outer border is open.
  const bool platform=name=="Luna17"||name=="Luna21";
  const bool rover=name=="Yutu1"||name=="Lunokhod1"||name=="Lunokhod2";
  const bool wheels=rover||name=="ChangE3"||platform||name=="lunokhod"||name=="lrv"||name=="yutu";
  assert(m.vertices.size()-n*n<=(name=="eva"?130000:wheels?165000:110000));
  if(rover || name=="ChangE3"){
   const auto yaw=t.wheelYaw(0,0,!rover);
   const bool six=name=="Yutu1"||name=="ChangE3";
   const float half=six?.62f:.8f;
   for(float side:{-half,half})for(int j=0;j<(six?3:4);++j){
    const float axle=rover?(six?.55f*(j-1):.74f*(j-1.5f)):3.5f+j*.15f;
    float minimum=0;
    for(const auto& v:p){
     const float along=v.x*std::sin(yaw)+v.z*std::cos(yaw);
     const float across=v.x*std::cos(yaw)-v.z*std::sin(yaw);
     if(std::abs(across-side)<.05f && std::abs(along-axle)<.04f)minimum=std::min(minimum,v.y);
    }
    assert(minimum<-.007f);
   }
  }
  if(platform){
   const auto yaw=t.wheelYaw(0,0,true);
   assert(std::abs(yaw)>.1);
   for(float side:{-.8f,.8f}){
    for(int metre:{3,7,10}){
     float low=0,high=-1;
     for(const auto& v:p){
      const float along=v.x*std::sin(yaw)+v.z*std::cos(yaw);
      const float across=v.x*std::cos(yaw)-v.z*std::sin(yaw);
      if(std::abs(across-side)<.05f && along>metre && along<metre+.23f){
       low=std::min(low,v.y);high=std::max(high,v.y);
      }
     }
     if(!(low<-.020f && high-low>.004f))std::cout<<name<<" side "<<side<<" at "<<metre<<" m low "<<low<<" high "<<high<<std::endl;
     assert(low<-.020f && high-low>.004f);
    }
   }
  }
  if(name=="control") assert(!deformed&&!hits&&m.vertices.size()==n*n);
  else if(name=="eva")assert(deformed>500 && hits && !distant);
  else assert(deformed&&hits&&distant);
 }
 assert(runs==14);
}
