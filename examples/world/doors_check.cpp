// What AbodeGaps.h promises of a way in: whoever lives there walks through it upright, nothing hangs in it, the wall round it is whole and its foot lies on the ground.
//   world_doors [FILE.houses ...]        also: the same of every house in these files; the name says whose they are
#include "AbodeGaps.h"
#include "../../src/Raised.h"
#include "../../src/SkinsCast.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

namespace ab=genesis::world::abode; namespace ms=genesis::world::mass; using ab::V; using K=aiverse::genesis::fabric::Kind;
static int wrong=0; static void sure(bool ok, const std::string& whose, const char* what) { if (!ok) { ++wrong; std::printf("wrong: %s: %s\n",whose.c_str(),what); } }

/// How many ways in it has.
static int doors(const ms::Cast& c, double tall, const std::string& whose) {
    const double wide=.3*tall; const auto all=ab::gapsOf(c,tall,wide); const auto cut=ab::opened(c,all); int n=0; std::vector<std::array<V,3>> wall; const auto p=[&](std::uint32_t i) { return V{cut.p[i][0],cut.p[i][1],cut.p[i][2]}; }; for (const auto& f:cut.face) { wall.push_back({p(f.v[0]),p(f.v[1]),p(f.v[2])}); for (auto v:f.v) if (!(std::fabs(cut.p[v][0]+cut.p[v][1]+cut.p[v][2])<1e4)) sure(false,whose,"a corner is nowhere"); }
    for (const auto& g:all) { if (!g.door) continue; ++n; const double foot=g.mid.z+g.span(0)[0]; if (!g.walked) { sure(foot>.4*tall,whose,"a door by the ground is not one to walk through"); continue; }
        const auto look=[](std::uint8_t) { struct { ab::Colour k{.5,.5,.5}; ab::Stuff s=ab::kClay; bool edges=false; } l; return l; }; std::vector<std::array<V,3>> hung[2]; ab::Mesh m[2]; for (int far:{0,1}) { ab::close(m[far],g,look,1,unsigned(n)*7+unsigned(tall*100),far==1); const auto q=[&](std::uint32_t i) { const auto& e=m[far].points[i]; return V{e.x,e.y,e.z}; }; for (std::size_t i=0;i+2<m[far].index.size();i+=3) hung[far].push_back({q(m[far].index[i]),q(m[far].index[i+1]),q(m[far].index[i+2])}); }
        const auto [in,out]=std::minmax_element(g.rise.begin(),g.rise.end()); const double from=*out+.6, way=from-*in+*std::max_element(g.deep.begin(),g.deep.end())*.6;
        // A body as high and as wide as theirs, moved through it.
        int stuck=0, caught=0, sky=0; for (int i=0;i<=4;++i) for (int j=0;j<=8;++j) { const double x=wide*.42*(i/2.-1), z=.16+(tall*(i==2 ? 1. : .84)-.16)*j/8; V at=g.mid+g.X*x+g.out*from; at.z=z; stuck+=ab::gaps::meets(wall,at,g.out*-1.,way)>=0; for (int far:{0,1}) caught+=ab::gaps::meets(hung[far],at,g.out*-1.,way)>=0; const auto s=g.span(x); sky+=z>g.mid.z+s[1] || z<g.mid.z+s[0]; }
        sure(!stuck,whose,"the wall stands in the way"); sure(!caught,whose,"something hangs in the way"); sure(!sky,whose,"they have to stoop");
        // Beside it is wall on every side, and it goes round without a gap wider than a hand.
        int bare=0; for (int i=0;i<36;++i) { const double a=2*ab::kPi*i/36; const V at=g.at(a,1+.10/ab::Gap::of(g.r,a)); if (at.z<.05) continue; bare+=ab::gaps::meets(wall,at+g.out*from,g.out*-1.,from+way+1)<0; } sure(bare<=2,whose,"the wall beside it is not whole");
        // The jambs and the sill meet the ground.
        for (int far:{0,1}) { double left=9, right=9, sill=9; for (const auto& e:m[far].points) { const V d=V{e.x,e.y,e.z}-g.mid; const double x=dot(d,g.X); (x<0 ? left : right)=std::min(x<0 ? left : right,double(e.z)); if (std::fabs(x)<.1*wide) sill=std::min(sill,double(e.z)); } sure(left<=0 && right<=0 && sill<=0,whose,"its foot hangs over the ground"); V at=g.mid+g.out*(ab::Gap::of(g.rise,-ab::kPi/2)); at.z=.6; const double d=ab::gaps::meets(hung[far],at,V{0,0,-1},2); sure(d>.45 && d<.65,whose,"there is no sill on the ground"); } }
    return n;
}

int main(int c, char** v) {
    // Every way a wall may lean, every stuff that may close it, folk of every height.
    namespace sh=aiverse::genesis::shells; const std::vector<std::pair<const char*,std::vector<double>>> walls{{"upright",{2.6,2.6,2.6,2.4,1.4,-.1}},{"a dome",{3.2,3.,2.5,1.8,1.,-.1}},{"a cone",{4.6,3.4,2.4,1.6,.8,-.1}},{"leaning out",{2.,2.6,3.1,3.,1.8,-.1}}}; const K closing[]{K::Hide,K::Cob,K::Film,K::Timber,K::Rubble,K::Living}; int n=0;
    for (std::size_t w=0;w<walls.size();++w) for (double tall:{1.02,1.75,2.63}) { sh::Site at; at.have.resize(7); at.have[0].kind=K::Cob; for (int i=0;i<6;++i) at.have[std::size_t(i+1)].kind=closing[i]; sh::Plan p; sh::Shoot q; q.stuff=q.upper=1; for (std::size_t i=0;i<6;++i) q.wide[i]=walls[w].second[i]; q.longM=5; q.thick=q.thin=.25; p.shoots={q}; const int in=int((w*3+std::size_t(tall*2))%7); p.gaps={{0,-1,.55*tall,.24*tall,.55*tall,in},{0,2.1,.55*tall+2.6,.2*tall,.45*tall,(in+3)%7}}; const sh::Form f(at,p); const auto up=aiverse::genesis::skins::raised(f,.09); const int k=doors(up.skin,tall,walls[w].first+std::string(", ")+std::to_string(tall).substr(0,4)+" m"); sure(k>=1,walls[w].first,"it has no door"); n+=k; }
    std::printf("%d doors in walls of every slope\n",n);
    for (int i=1;i<c;++i) { std::ifstream f(v[i],std::ios::binary); const std::vector<std::uint8_t> all{std::istreambuf_iterator<char>(f),{}}; const std::string name=std::string(v[i]).substr(std::string(v[i]).find_last_of("/\\")+1); const auto its=[&](const char* q) { return name.find(q)!=std::string::npos; }; const double tall=its("vihor") ? 1.61 : its("lethe") ? 2.63 : its("aera") ? 1.02 : its("grava") ? 1.18 : 1.75;      // as in tools/world/peoples_table.h
        std::size_t at=0; int houses=0, in=0, none=0; for (ms::Mass m;at<all.size() && m.read(all.data(),all.size(),at);++houses) { ms::Raised r; r.read(all.data(),all.size(),at); const int k=doors(r.skin,tall,name+" "+std::to_string(houses)); in+=k; none+=!k; } sure(houses>0,name,"it has no houses"); std::printf("%s: %d houses, %d doors, %d without one in its skin\n",name.c_str(),houses,in,none); }
    std::printf("%d wrong\n",wrong); return wrong ? 1 : 0;
}
