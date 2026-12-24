// The caves of CaveForm.h and the way through them (Caves.h) without a picture: one closed space from the mouth of a tower to the nest, light only where a shaft or a grub gives it,
// the camera never in a wall, the flock at home by day, out in the dark and back, and never through the rock.
#include "Caves.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <numeric>

using namespace genesis::world::cave;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"caves: %s\n",what); std::exit(1); } }

int main() {
    const auto clock=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }; Way way(7); const Field& f=way.field();
    must(f.shafts().size()>12 && f.shafts().size()<=Field::kShafts,"shafts"); for (const auto& s:f.shafts()) { must(s.floor<s.out-3 && s.out<-4,"a shaft comes out over open ground"); for (float z=8;z>s.floor+1;z-=.5f) if (z<f.towers()[std::size_t(s.tower)].tall) { const float bend=std::min(std::max(-z-1,0.f),12.f)*.05f; const auto a=z>0 ? f.towers()[std::size_t(s.tower)].axis(z) : std::array<float,2>{s.x+bend*std::sin(z*.35f),s.y+bend*std::cos(z*.3f)}; must(f.air({a[0],a[1],z})>.2f,"a shaft is open all the way"); } }

    const double start=clock(); const Cave c=carve(f,.5f); const double took=clock()-start; std::vector<std::uint8_t> bytes; pack(c,bytes); Cave d; must(unpack(bytes.data(),bytes.size(),d) && d.points.size()==c.points.size() && d.roosts.size()==c.roosts.size() && !unpack(bytes.data(),bytes.size()-1,d),"there and back as bytes");
    std::printf("%zu corners, %zu triangles, %.1f MB, %zu grubs, %.1f s\n",c.points.size(),c.index.size()/3,bytes.size()/1048576.,c.grubs.size(),took); must(bytes.size()<8e6,"memory"); { const Cave small=carve(f,.75f); must(small.points.size()*2<c.points.size()+c.points.size()/5,"half as much for a phone"); }
    // One closed skin: every edge has two sides, and nearly all of it hangs together.
    { std::vector<std::uint32_t> root(c.points.size()); std::iota(root.begin(),root.end(),0u); const auto top=[&](std::uint32_t i) { while (root[i]!=i) i=root[i]=root[root[i]]; return i; }; std::vector<std::uint64_t> edges; int back=0;
      for (std::size_t k=0;k<c.index.size();k+=3) { const std::uint32_t t[3]{c.index[k],c.index[k+1],c.index[k+2]}; for (int i=0;i<3;++i) { must(t[i]<c.points.size(),"index"); const auto a=t[i], b=t[(i+1)%3]; edges.push_back(std::uint64_t(std::min(a,b))<<32|std::max(a,b)); root[top(a)]=top(b); }
          const auto at=[&](int i) { const auto& p=c.points[t[i]]; return P3{p.at[0],p.at[1],p.at[2]}; }; const P3 u=at(1)-at(0), v=at(2)-at(0), n{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x}; const auto& p=c.points[t[0]]; back+=dot(n,{p.n[0]-127.5f,p.n[1]-127.5f,p.n[2]-127.5f})<0; }
      std::sort(edges.begin(),edges.end()); std::size_t open=0; for (std::size_t i=0;i<edges.size();) { std::size_t j=i; while (j<edges.size() && edges[j]==edges[i]) ++j; open+=(j-i)&1; i=j; } std::vector<int> size(root.size(),0); int most=0; for (std::uint32_t i=0;i<root.size();++i) most=std::max(most,++size[top(i)]);
      std::printf("%zu open edges, %.1f %% in one piece, %d faces look back\n",open,100.*most/double(root.size()),back); must(open==0,"no hole in the skin"); must(most>double(root.size())*.96,"one space"); must(back<int(c.index.size()/3/50),"faces look into the open"); }
    { int bright=0, green=0, skies=0; double high=0; for (const auto& p:c.points) { bright+=p.from[3]>90; green+=p.more[0]>90; skies+=p.more[3]==Sky; if (p.at[2]<-42) high=std::max(high,double(p.from[3])); } must(bright>500 && bright<int(c.points.size()/3),"spots of daylight"); must(green>300,"light of the grubs"); must(skies>=int(f.shafts().size())*3,"the sky over a shaft"); must(high<12,"no daylight in the nest"); must(c.grubs.size()>400 && c.grubs.size()<4000,"grubs"); }

    // By itself from over the tower to the hall, to the nest and out again.
    const auto& t0=f.towers()[0]; const auto top=t0.axis(t0.tall); const auto ride=[&](Stop s, const char* what) { way.to(s); double least=9, spent=0, fast=0, turned=0, was=way.heading(); while (way.going() && !way.out() && spent<120) { way.step(1/30.); spent+=1/30.; fast=std::max(fast,way.speed()); turned=std::max(turned,std::fabs(std::remainder(way.heading()-was,6.2831853))*30); was=way.heading(); if (way.below()) least=std::min(least,way.room(way.eye())); } std::printf("%s in %.0f s, never nearer to a wall than %.2f m, up to %.1f m/s\n",what,spent,least,fast); must(spent<60,"arrives"); must(least>.35,"through a wall"); must(fast<12.5,"slow enough to look about"); must(turned<1.2,"turns calmly"); };
    way.enter({top[0]+2.,top[1]-3.,t0.tall+15.},.4,-1.3); must(!way.below(),"over the tower first"); ride(Hall,"to the hall"); must(way.below() && way.stop()==Hall && way.dark()<.01,"in the hall"); ride(Nest,"to the nest"); must(way.stop()==Nest,"in the nest"); ride(Hall,"back to the hall"); ride(Away,"out"); must(way.out(),"over the tower");
    way.enter({top[0]+.2,top[1],t0.tall-1.},.4,-1.3); way.fall(); for (int i=0;i<400 && way.going();++i) way.step(1/30.); must(way.eye().z<-8,"a mouth leads down by hand too");
    // By hand into every wall there is.
    way.enter({14,-6,-26},0,0); std::uint32_t n=0; double low=9; for (int i=0;i<9000;++i) { if (i%60==0) { way.look((dice(3,n)-.5f)*900,(dice(3,n+1)-.5f)*500); way.stroke(dice(3,n+2)*1.4f-.4f,dice(3,n+3)-.5f,dice(3,n+4)*.8f-.4f,dice(3,n+5)>.5f); n+=6; } if (i%211==0) way.wheel(dice(3,n)-.5); way.step(1/30.); if (way.out()) way.enter({14,-6,-26},0,0); if (way.below()) low=std::min(low,way.room(way.eye())); } std::printf("by hand never nearer than %.2f m\n",low); must(low>.2,"a hand does not get into the rock");

    Colony all; all.set(c,f,9000); must(all.count()>8500,"a large flock"); double now=50, spent=0; all.step(.05f,now,false); must(all.flying()<60,"at home by day"); int most=0, steps=0; long seen=0, bad=0; float fast=0; std::vector<P3> was(std::size_t(all.count()));
    for (int half=0;half<2;++half) for (int i=0;i<int((half ? 30 : 46)*20);++i) { now+=.05; for (std::size_t k=0;k<was.size();++k) was[k]=all.place(k); const double a=clock(); all.step(.05f,now,half==0); spent+=clock()-a; ++steps; most=std::max(most,all.flying());
        if (i>2) for (std::size_t k=0;k<was.size();++k) { genesis::world::spire::Bird b; if (!all.bird(k,now,b) || all.hangs(k)) continue; const P3 p=all.place(k); fast=std::max(fast,length(p-was[k])/.05f); if ((i+k)%16==0) { ++seen; bad+=f.air(p)<-.15f; } }
        if (half==0 && i==int(46*20)-1) must(all.flying()==0,"all are out"); }
    std::printf("%d at once in the air, up to %.0f m/s, %.2f %% in the rock, %.2f ms a step\n",most,fast,100.*bad/std::max(seen,1L),spent/steps*1e3); must(most>1500,"a stream"); must(bad<seen/50,"through the rock"); must(fast<65,"no jumps, not even on the dive home"); must(all.flying()<60,"home when a sun shines");
}
