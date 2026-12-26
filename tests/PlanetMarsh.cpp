// Bogs and swamps (examples/planet/Marsh.h): planet_marsh worlds.json. Wet planets have some, dry ones none; water lies level with ridges between, tiles
// meet across it, eight at once say what one by one says, coming closer moves nothing by metres, and beyond a marsh the land is what it was.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Marsh.h"
#include "../examples/planet/Wood.h"
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <thread>

using namespace genesis::planet;
namespace {
int bad=0; std::mutex one_;
void check(bool ok, const std::string& what, double got=0) { if (ok) return; const std::lock_guard<std::mutex> hold(one_); if (++bad<60) std::cout<<"FAILED "<<what<<": "<<got<<"\n"; }
constexpr int n=128, row=n+3;
struct Baked { std::vector<double> h; std::vector<Cover> c; };
Baked bake(const Surface& s, Tile t) { Baked b{std::vector<double>(row*row),std::vector<Cover>(row*row)}; s.fill(t,n,b.h.data(),b.c.data()); return b; }
Tile over(Vec d, int level) { double a, b; const int face=faceOf(d,a,b), m=1<<level; return {face,level,std::clamp(int((a+1)*.5*m),0,m-1),std::clamp(int((b+1)*.5*m),0,m-1)}; }
}

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream f(argv[1]); int seen=0; double warmest=0, coldest=1; std::vector<std::thread> hands;      // a planet a thread
    for (std::string line;std::getline(f,line);) {
        const auto colon=line.find("\":{"); if (colon==std::string::npos) continue; const std::string id=line.substr(1,colon-1), body=line.substr(colon+2,line.rfind('}')-colon-1);
        if (id!="toi-700-d" && id!="gj-273-b" && id!="kepler-62-e" && id!="ross-508-b" && id!="wolf-1061-c" && id!="toi-715-b" && id!="kepler-296-e" && id!="toi-1266-d") continue;
        hands.emplace_back([id,body,&seen,&warmest,&coldest] { std::ostringstream say;
        const auto o=imagine(body,512); const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; for (std::size_t i=0;i<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; };
        const auto life=rgba(o.life), soil=rgba(o.ground); const auto make=[&] { return open({o.globe,512,256,o.relief.data(),{256,128,life.data()},{256,128,soil.data()},{},{}}); };
        const auto s=make(), twin=make(); const auto* m=marshOf(s.get()); if (!m) { const std::lock_guard<std::mutex> hold(one_); std::cout<<id<<": no marsh layer\n"; return; }
        // How much of the land is marsh: of places strewn evenly over the ball.
        int land=0; double all=0; for (int i=0;i<6000;++i) { const double y=1-2*(i+.5)/6000, r=std::sqrt(1-y*y), t=i*2.399963229728653; const Vec d{r*std::cos(t),y,r*std::sin(t)}; if (s->height(d,500)<=0) continue; ++land; all+=m->mire(d).share; }
        const double share=all/std::max(land,1); Vec at{}; const auto t0=std::chrono::steady_clock::now(); const bool found=nearestMarsh(*s,direction(12,40),at); const double took=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
        say<<id<<": "<<share*100<<" % of the land"; if (!found) { check(share<.003,id+": a marsh nobody finds",share); const std::lock_guard<std::mutex> hold(one_); ++seen; std::cout<<say.str()<<", none found\n"; return; }
        const double R=s->radius(), warm=m->mire(at).warm; { const std::lock_guard<std::mutex> hold(one_); ++seen; warmest=std::max(warmest,warm); coldest=std::min(coldest,warm); }
        say<<", nearest at "<<latitude(at)<<" "<<longitude(at)<<" in "<<took<<" s, warm "<<warm; check(share<.25,id+": all is marsh",share);
        const Surface* bare=m->under(); int lakes=0, points=0; double deepest=0;
        for (const int level:{12,14,16,18,20}) {
            const Tile t=over(at,level), next{t.face,level,t.x+1,t.y}, down{t.face,level,t.x,t.y+1}; const double step=t.side(R)/n; const Baked a=bake(*m,t), b=bake(*m,next), c=bake(*marshOf(twin.get()),down), e=bake(*bare,t), g=bake(*bare,next), z=bake(*bare,down); bool same=true; double gap=0;
            for (int j=0;j<row;++j) { const auto p=std::size_t(j*row+n+1), q=std::size_t(j*row+1), u=std::size_t((n+1)*row+j), v=std::size_t(row+j); gap=std::max({gap,std::fabs(a.h[p]-b.h[q]),std::fabs(a.h[u]-c.h[v])}); same=same && (a.h[p]==b.h[q] || e.h[p]!=g.h[q]) && (a.h[u]==c.h[v] || e.h[u]!=z.h[v]) && (!std::memcmp(a.c[p].color,b.c[q].color,3) || std::memcmp(e.c[p].color,g.c[q].color,3) /* the land under it was rounded so */) && a.c[p].lake==b.c[q].lake && a.c[p].deep==b.c[q].deep && a.c[u].lake==c.c[v].lake; }
            check(gap<1e-3,id+": a step between tiles of level "+std::to_string(level),gap);
            check(same,id+": tiles do not meet at level "+std::to_string(level),gap); double off=0, tilt=0, edge=0;
            for (int j=1;j<=n+1;++j) for (int i=1;i<=n+1;++i) { const auto k=std::size_t(j*row+i); const auto& q=a.c[k]; const Vec d=t.at(double(i-1)/n,double(j-1)/n);
                if (!(i%16) && !(j%16)) { off=std::max(off,std::fabs(m->height(d,step)-a.h[k])); if (q.lake>127 && q.shoal && q.flow[0]==128 && m->mire(d).share>.5) check(std::fabs(m->water(d,step)-a.h[k])<.02,id+": the water lies elsewhere than it says",m->water(d,step)-a.h[k]); }
                if (step<8) { ++points; if (q.lake>127 && q.shoal) { ++lakes; deepest=std::max(deepest,double(q.deep)); check(q.deep>0 && q.deep<=Marsh::kDeepest+2,id+": depth",q.deep); if (a.c[k+1].lake>127) tilt=std::max(tilt,std::fabs(a.h[k+1]-a.h[k])/step); else edge=std::max(edge,std::fabs(a.h[k+1]-a.h[k])/std::max(step,.4)); } }
                if (!m->touches(d,step)) check(a.h[k]==e.h[k] && !std::memcmp(a.c[k].color,e.c[k].color,3),id+": land beside a marsh changed",a.h[k]-e.h[k]);
                check(int(q.sand)+q.rock+q.snow<=258,id+": shares over the whole",q.sand+q.rock+q.snow); }
            check(off<.03+step*.02,id+": one by one is not what the tile has at level "+std::to_string(level),off); check(tilt<.03,id+": the water is not level",tilt); check(edge<1.6,id+": a wall round the water",edge);
        }
        say<<", water "<<100.*lakes/std::max(points,1)<<" %, to "<<deepest<<" m"; check(lakes>points*.02,id+": no water",lakes); check(lakes<points*.8,id+": nothing but water",lakes);
        // Eight at once.
        std::array<Vec,8> d; std::array<double,8> h; for (int i=0;i<8;++i) d[std::size_t(i)]=normalize(at+Vec{i*3/R,i*7/R,-i*5/R}); s->heights(d,1,h); for (std::size_t i=0;i<8;++i) check(std::fabs(h[i]-s->height(d[i],1))<1e-9,id+": eight at once",h[i]-s->height(d[i],1));
        // Closer: no leaps.
        double leap=0; for (int i=0;i<300;++i) { const Vec q=normalize(at+Vec{std::sin(i*1.7)*900/R,std::cos(i*2.3)*900/R,std::sin(i*.9)*900/R}); leap=std::max(leap,std::fabs(s->height(q,4)-s->height(q,8))); } check(leap<2.5,id+": coming closer moves the land",leap);
        // Trees stand in the water of a warm one only.
        if (const Wood* w=s->wood()) { int wading=0, dry=0; const int level=woodLevel(R,*w); const Tile c=over(at,level-2); for (int j=0;j<4;++j) for (int i=0;i<4;++i) { const Tile t{c.face,level,c.x*4+i,c.y*4+j}; const Grove g=plant(*s,t,*w,true); for (const auto& q:g.trees) { const Vec p=normalize(g.middle+Vec{q.x,q.y,q.z}); (s->height(p,.5)<s->water(p,.5)+.02 ? wading : dry)++; } }
            say<<", trees "<<dry<<" and "<<wading<<" in water"; if (warm<.3) check(wading==0,id+": trees in the pools of a peat bog",wading); }
        // What it costs, tiles of a marsh against the same without.
        double with=0, without=0; for (int k=0;k<6;++k) { const Tile t=over(normalize(at+Vec{k*200/R,0,k*150/R}),16); auto a=std::chrono::steady_clock::now(); bake(*m,t); auto b=std::chrono::steady_clock::now(); bake(*bare,t); auto c=std::chrono::steady_clock::now(); with+=std::chrono::duration<double,std::milli>(b-a).count(); without+=std::chrono::duration<double,std::milli>(c-b).count(); }
        say<<", a tile "<<with/6<<" ms, without "<<without/6<<"\n"; const std::lock_guard<std::mutex> hold(one_); std::cout<<say.str(); });
    }
    for (auto& h:hands) h.join();
    check(seen>=4,"planets with the layer",seen); check(warmest>.7,"no warm swamp",warmest); check(coldest<.3,"no cold bog",coldest); std::cout<<(bad ? "FAILED\n" : "marsh: fine\n"); return bad ? 1 : 0;
}
