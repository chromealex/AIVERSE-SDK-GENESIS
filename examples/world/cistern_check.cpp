// «Капель», the settlement in the rock of Arrakis (CisternForm.h), and the way through it (Cistern.h) without a picture: a net without holes in the numbers, the sun only on the lake
// and round it, lamps before the fronts, the camera never in a wall, neither by itself nor by hand.
#include "Cistern.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>

using namespace genesis::world::cistern;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"cistern: %s\n",what); std::exit(1); } }
static double dice(std::uint32_t n) { n=(n^61)^(n>>16); n*=9; n^=n>>4; n*=0x27d4eb2du; n^=n>>15; return n/4294967296.; }

int main() {
    const auto clock=[] { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }; const Field f;
    const double start=clock(); const Cave c=grow(f,.5f); const double took=clock()-start; std::vector<std::uint8_t> bytes; pack(c,bytes); Cave d;
    must(unpack(bytes.data(),bytes.size(),d) && d.points.size()==c.points.size() && d.index==c.index && d.lamps.size()==c.lamps.size() && d.threads.size()==c.threads.size() && !unpack(bytes.data(),bytes.size()-1,d),"there and back as bytes");
    std::printf("%zu corners, %zu triangles, %.1f MB, %zu lamps, %zu threads, %.1f s\n",c.points.size(),c.index.size()/3,bytes.size()/1048576.,c.lamps.size(),c.threads.size(),took); must(bytes.size()<17e6,"memory");
    std::vector<std::uint8_t> small; pack(grow(f,.7f,9),small); std::printf("%.1f MB for a phone\n",small.size()/1048576.); must(small.size()*4<bytes.size()*3,"less for a phone");
    for (const auto i:c.index) must(i<c.points.size(),"index"); must(c.lamps.size()>20 && c.threads.size()>100,"lamps and harps");
    for (const auto& q:c.points) { const auto& p=q.p; must(std::isfinite(p.x+p.y+p.z) && std::fabs(p.x)<90 && std::fabs(p.y)<60 && p.z>-8 && p.z<60,"a corner far away"); }
    for (const auto& l:c.lamps) must(f.air(l.at)>-.1f,"a lamp in the rock");
    // The slit lets a blade of the sun down on the north shore and the water before it, not on the upper rings.
    int low=0, high=0; for (float y=-38;y<=38;++y) for (float x=-38;x<=38;++x) { const float r=std::hypot(x,y); low+=r<29.6f && slitAt({x,y,1.3f})>0; high+=r>34.7f && r<38.3f && slitAt({x,y,11.2f})>0; } std::printf("%d square metres of the shore in the sun, %d of the upper ring\n",low,high); must(low>25 && low<250 && !high,"a blade of light");

    Way way; const auto ride=[&](Stop s, const char* what) { way.to(s); double least=9, spent=0, fast=0, turned=0, was=way.heading(); while (way.going() && !way.out() && spent<120) { way.step(1/30.); spent+=1/30.; fast=std::max(fast,way.speed()); turned=std::max(turned,std::fabs(std::remainder(way.heading()-was,6.2831853))*30); was=way.heading(); least=std::min(least,way.room(way.eye())); }
        std::printf("%s in %.0f s, never nearer to a wall than %.2f m, up to %.1f m/s\n",what,spent,least,fast); must(spent<60,"arrives"); must(least>.35,"through a wall"); must(fast<8,"slow enough to look about"); must(turned<1.2,"turns calmly"); };
    way.enter(); must(way.on() && !way.out() && way.dark()>.9,"in at the door"); ride(Shore,"to the shore"); must(way.stop()==Shore && way.dark()<.01,"on the shore"); ride(Water,"to the water"); must(way.stop()==Water && way.eye().z<2.5,"over the water"); ride(Ring,"to the upper ring"); must(way.stop()==Ring,"on the upper ring"); ride(Shore,"back to the shore"); ride(Away,"out"); must(way.out(),"at the door again");
    // By hand into every wall there is.
    way.enter(); way.set(Water); std::uint32_t n=1; double near=9; int outs=0; for (int i=0;i<20000;++i) { if (i%60==0) { way.look((dice(n)-.5)*900,(dice(n+1)-.5)*500); way.stroke(dice(n+2)*1.4-.4,dice(n+3)-.5,dice(n+4)*.8-.4,dice(n+5)>.5); n+=6; } if (i%211==0) way.wheel(dice(n)-.5); way.step(1/30.); if (way.out()) { ++outs; way.set(Water); } near=std::min(near,way.room(way.eye())); }
    std::printf("by hand never nearer than %.2f m, %d times out\n",near,outs); must(near>.2,"a hand does not get into the rock");
}
