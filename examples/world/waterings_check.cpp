// Where a people leads water to, without a window (Waterings.h): what they did about it in the largest towns of a planet by years, and that it hangs together.
//   genesis_waterings_check systems.json PLANET YEAR [YEAR...] [map=FILE.ppm]
#include "Waterings.h"
#include "../planet/Delve.h"
#include "../planet/Imagine.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
namespace gw=genesis::world; namespace gp=genesis::planet; namespace nation=aiverse::genesis::nation; namespace wt=aiverse::genesis::watering;
static int bad=0; static void sure(bool is, const char* what) { if (!is) { std::printf("NOT: %s\n",what); ++bad; } }
static void draw(const gw::Waterings& w, const nation::Town& town, const std::string& file) {
    constexpr int s=8; const auto& l=w.land; const int n=l.n; std::vector<std::uint8_t> p(std::size_t(n*s*n*s*3)); float lo=1e9f, hi=-1e9f; for (const float z:l.z) { lo=std::min(lo,z); hi=std::max(hi,z); }
    const auto dot=[&](double x, double y, int r, int g, int b, int wide) { const int i=int((x/l.cell+n*.5)*s), j=int((n*.5-y/l.cell)*s); for (int a=-wide;a<=wide;++a) for (int c=-wide;c<=wide;++c) if (i+a>=0 && j+c>=0 && i+a<n*s && j+c<n*s) { auto* q=&p[std::size_t(((j+c)*n*s+i+a)*3)]; q[0]=std::uint8_t(r); q[1]=std::uint8_t(g); q[2]=std::uint8_t(b); } };
    for (int k=0;k<n*n;++k) { const float t=(l.z[std::size_t(k)]-lo)/std::max(hi-lo,.1f); const bool wet=l.open[std::size_t(k)]>wt::kNone/2, shut=l.shut[std::size_t(k)]; for (int a=0;a<s;++a) for (int b=0;b<s;++b) { const bool line=int(std::floor(l.z[std::size_t(k)]))%2==0; dot(l.x(k)+(a+.5-s*.5)*l.cell/s,l.y(k)+(b+.5-s*.5)*l.cell/s,wet ? 40 : shut ? 150 : int(120+110*t),wet ? 90 : shut ? 110 : int(115+100*t),wet ? 160 : shut ? 90 : int(line ? 90+90*t : 100+90*t),0); } }
    for (std::size_t i=0;i<w.fields.size();++i) { const auto& f=w.fields[i]; const auto& q=town.plots[std::size_t(w.plots[i])]; const bool led=i<w.plan.share.size() && w.plan.share[i]>gw::watering::harvest(w.sky,0,gw::dig::soil(gw::dig::Kind(w.land.kind[0]))).share+.01; const double c=std::cos(q.heading), v=std::sin(q.heading); for (double a=-.5;a<=.5;a+=.03) for (double b=-.5;b<=.5;b+=.03) dot(f.x+a*q.width*c+b*q.depth*v,f.y-a*q.width*v+b*q.depth*c,led ? 60 : 170,led ? 150 : 160,60,0); }
    for (const auto& k:w.plan.works) { for (const auto& q:k.way) for (double t=0;t<=1;t+=.05) dot(std::lerp(l.x(q.from),l.x(q.to),t),std::lerp(l.y(q.from),l.y(q.to),t),q.way==wt::Way::Cut ? 0 : q.way==wt::Way::Hollow ? 255 : 40,q.way==wt::Way::Hollow ? 60 : 120,q.way==wt::Way::Hollow ? 200 : 255,q.m3s>.001 ? 1 : 0); for (const auto& q:k.lifts) dot(l.x(q.cell),l.y(q.cell),255,40,20,2); for (const auto& h:k.held) { for (const int c:h.wet) dot(l.x(c),l.y(c),60,140,255,3); for (const int c:h.raised) dot(l.x(c),l.y(c),90,50,20,3); } dot(l.x(k.from),l.y(k.from),255,255,255,3); }
    std::ofstream o(file,std::ios::binary); o<<"P6\n"<<n*s<<" "<<n*s<<"\n255\n"; o.write(reinterpret_cast<const char*>(p.data()),std::streamsize(p.size()));
}
int main(int argc, char** argv) {
    if (argc<4) { std::fprintf(stderr,"genesis_waterings_check systems.json PLANET YEAR [YEAR...] [map=FILE.ppm]\n"); return 2; }
    std::ifstream in(argv[1]); const std::string told{std::istreambuf_iterator<char>(in),{}}; std::string body; const auto object=[&](std::size_t from) { std::size_t to=from; for (int d=0;to<told.size();++to) { d+=(told[to]=='{')-(told[to]=='}'); if (!d) break; } return told.substr(from,to-from+1); };
    for (std::size_t at=0;(at=told.find("\"numbers\"",at))!=std::string::npos;++at) { const auto one=object(told.find('{',at)); if (gp::Json(one).word("name")==argv[2]) { body=one; break; } } if (body.empty()) { std::fprintf(stderr,"no such planet\n"); return 2; }
    const auto o=gp::imagine(body,1024); const auto surface=gp::open({o.globe,o.width,o.width/2,o.relief.data(),{o.width/2,o.width/4,nullptr,o.life},{o.width/2,o.width/4,nullptr,o.ground},{},{}}); if (!surface) return 2;
    const gp::Json numbers(body); const auto& land=gp::Delve::untouched(*surface); const auto people=gw::peopled(land,body,0); const auto& h=people.history; sure(h.any,"somebody lives there"); std::string map; for (int a=3;a<argc;++a) if (!std::string(argv[a]).rfind("map=",0)) map=argv[a]+4;
    for (int a=3;a<argc;++a) { if (argv[a][0]=='m') continue; const double year=std::atof(argv[a]); const auto now=nation::at(h,year); std::vector<const nation::Town*> by; for (const auto& t:now.towns) if (t.body==0 && t.population>0) by.push_back(&t); std::stable_sort(by.begin(),by.end(),[](auto* p, auto* q) { return p->population>q->population; });
        for (std::size_t i=0;i<by.size() && i<4;++i) { std::size_t life=0; while (life<h.lives.size() && h.lives[life].id!=by[i]->id) ++life; nation::Town town; if (life>=h.lives.size() || !nation::plan(h,people.land,life,year,town)) continue; const auto from=std::chrono::steady_clock::now(); const auto w=gw::waterings(land,h,people.land,life,year,town,numbers); const double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-from).count();
            double rain=0, thirst=0, dry=0, led=0, now_=0; for (int m=0;m<12;++m) { rain+=w.sky.rainMm[std::size_t(m)]; thirst+=w.sky.thirstMm[std::size_t(m)]*w.sky.grows[std::size_t(m)]; } if (!w.fields.empty()) dry=wt::harvest(w.sky,0,gw::dig::soil(gw::dig::Kind(w.land.kind[0]))).share; for (const double v:w.plan.share) { now_+=std::max(v,0.)/double(w.plan.share.size()); led+=v>dry+1e-6; }
            int open=0, table=0; double deep=0; for (std::size_t k=0;k<w.land.z.size();++k) { open+=w.land.gives[k]>0; if (w.land.table[k]>wt::kNone/2) { ++table; deep+=w.land.z[k]-w.land.table[k]; } }
            std::printf("%s %.0f town %zu: %d people, %zu fields; rain %.0f, thirst %.0f mm; ground %d, sweet water in %d cells, in the ground %.1f m down; harvest %.2f -> %.2f, water to %.0f fields, %zu works; %.0f ms\n",argv[2],year,i,town.population,w.fields.size(),rain,thirst,w.land.kind.empty() ? -1 : int(w.land.kind[0]),open,deep/std::max(table,1),dry,now_,led,w.plan.works.size(),ms);
            for (std::size_t k=0;k<w.plan.works.size();++k) { const auto& q=w.plan.works[k]; double len[3]{}, down=0; for (const auto& s:q.way) { len[int(s.way)]+=w.land.apart(s.from,s.to); down=std::max(down,s.bed); sure(s.level1<=s.level0+1e-5,"water never runs up"); sure(!w.land.shut[std::size_t(s.to)],"nobody digs through a house"); sure(s.deep>0 && s.deep<3,"a channel is as deep as its water"); } double up=0; for (const auto& s:q.lifts) up=std::max(up,s.to-s.from); sure(q.pays(w.purse),"it pays");
                std::printf("   %.0f: %zu fields, %.1f l/s, well %.1f m, cut %.0f, hollow %.0f, heaped %.0f m, bed to %.1f m; %zu lifts to %.1f m; held %.0f m3; %.0f m3 moved, %.0f h once, %.0f h a year, gain %.0f h a year\n",w.begun[k],q.served.size(),q.m3s*1000,q.digs,len[0],len[1],len[2],down,q.lifts.size(),up,q.held.empty() ? 0. : q.held[0].m3,q.m3,q.hours,q.hoursYear,q.gain); }
            if (!map.empty() && !i) draw(w,town,map); } }
    std::printf(bad ? "%d bad\n" : "ok\n",bad); return bad!=0;
}
