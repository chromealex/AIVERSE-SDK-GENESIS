// The camp of Camp.h without a picture: closed forms of the size a person needs, nothing stands in anything else, everything stands on the ground.
#include "Camp.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis::world;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"camp: %s\n",what); std::exit(1); } }

int main() {
    std::size_t triangles=0, bytes=0; camp::V low[camp::kKinds], high[camp::kKinds];
    for (int k=0;k<camp::kKinds;++k) {
        const auto m=camp::form(camp::Kind(k),30); triangles+=m.index.size()/3; bytes+=m.index.size()*4+m.points.size()*sizeof(camp::Point); low[k]=m.low; high[k]=m.high;
        must(!m.index.empty() && (m.low.z<=.02 || k==camp::kWay) && m.high.z>.4 && m.high.z<16,"every form stands on the ground"); int turned=0;
        for (std::size_t i=0;i<m.index.size();i+=3) {
            for (int q=0;q<3;++q) must(m.index[i+std::size_t(q)]<m.points.size(),"index");
            const auto& a=m.points[m.index[i]]; const auto& b=m.points[m.index[i+1]]; const auto& c=m.points[m.index[i+2]]; const auto v=[](const camp::Point& p) { return camp::V{p.x,p.y,p.z}; };
            const auto n=camp::cross(v(b)-v(a),v(c)-v(a)); const double size=std::sqrt(camp::dot(n,n)); if (size<1e-7) continue;
            const auto told=camp::V{a.n[0]/127.5-1,a.n[1]/127.5-1,a.n[2]/127.5-1}; turned+=camp::dot(n,told)<-.05*size;
        }
        if (turned>int(m.index.size()/3/50)) { std::fprintf(stderr,"camp: form %d has %d of %zu faces turned inside out\n",k,turned,m.index.size()/3); return 1; }
    }
    must(triangles<240000 && bytes<20000000,"weight");
    // The smelter on the bank of the melt (SmelterForm.h): the same rules, and its yard holds it.
    { std::size_t all=0; for (int k=camp::smelter::kFurnace;k<camp::smelter::kEnd;++k) { const auto m=camp::smelter::form(k); const auto T=m.index.size()/3; must(T>0,"a form of the smelter"); int turned=0;
        for (std::size_t i=0;i<m.index.size();i+=3) { const auto v=[](const camp::Point& p) { return camp::V{p.x,p.y,p.z}; }; const auto& a=m.points[m.index[i]]; const auto n=camp::cross(v(m.points[m.index[i+1]])-v(a),v(m.points[m.index[i+2]])-v(a)); const double size=std::sqrt(camp::dot(n,n)); if (size<1e-7) continue; turned+=camp::dot(n,camp::V{a.n[0]/127.5-1,a.n[1]/127.5-1,a.n[2]/127.5-1})<-.05*size; }
        must(turned<=int(T/50),"faces of the smelter look out"); for (const auto& s:camp::smelter::plan(0)) { all+=int(s.kind)==k ? T : 0; must(std::hypot(s.x,s.y)<camp::smelter::kYard,"it stands on its yard"); } }
      must(all>20000 && all<150000,"weight of the smelter"); }
    // Rounds of the things do not meet; a lamp or a mast may stand close to a wall.
    for (double turn:{0.,37.,275.}) for (double south:{-1.,1.}) {
        const auto s=camp::plan(turn,south); must(s.size()==38,"how many");
        for (std::size_t i=0;i<s.size();++i) for (std::size_t j=0;j<i;++j) {      // two boxes on the plane, the axis that parts them
            bool apart=false; const std::size_t of[2]{i,j};
            for (int w=0;w<4 && !apart;++w) { const double t=(s[of[w/2]].turn+(w%2)*90)*genesis::planet::kPi/180, ax=std::cos(t), ay=std::sin(t); double from[2]{1e9,1e9}, to[2]{-1e9,-1e9};
                for (int e=0;e<2;++e) { const auto& p=s[of[e]]; const double q=p.turn*genesis::planet::kPi/180; for (int c=0;c<4;++c) { const double x=c&1 ? low[p.kind].x : high[p.kind].x, y=c&2 ? low[p.kind].y : high[p.kind].y, d=(p.x+x*std::cos(q)-y*std::sin(q))*ax+(p.y+x*std::sin(q)+y*std::cos(q))*ay; from[e]=std::min(from[e],d); to[e]=std::max(to[e],d); } }
                apart=from[0]>to[1] || from[1]>to[0]; }
            if (!apart) { std::fprintf(stderr,"camp: things %zu and %zu (kinds %d and %d) meet\n",i,j,s[i].kind,s[j].kind); return 1; }
            must(std::hypot(s[i].x,s[i].y)<Camp::kReach,"reach");
        }
    }
    // The station on snow: nothing meets but the covered ways and what they join, its bodies hang clear of the drifts.
    { const auto s=camp::polar(25); must(s.size()==26,"how many at the station"); for (const auto& p:s) must(std::hypot(p.x,p.y)<Camp::kReach,"reach of the station");
      for (auto k:{camp::kPod,camp::kLab,camp::kGate,camp::kRound,camp::kWay}) for (const auto& p:camp::form(k,30).points) must(p.z>-.7,"feet in the snow");
      const auto w=camp::form(camp::kWay,30); must(w.low.z>3,"a covered way hangs over the snow"); }
    // On a slope of one in twenty; the camera is stopped by a wall and by nothing over the roofs.
    const double R=5.98874e6; Camp c([] {},[](int) -> const Air* { return nullptr; },[&](int, Vec d) { return 100+genesis::planet::dot(d,Vec{0,1,0})*0+(d.y-std::sin(12*genesis::planet::kPi/180))*R*.05; }); CampSpec q; q.lat=12; q.lon=40; c.set(3,R,q); must(c.settle()==38,"all of it stands");
    const Vec up=c.over(0,0), eye=up*(R+101.5); int walls=0; for (int i=0;i<72;++i) { const double a=i*5*genesis::planet::kPi/180; const Vec to=genesis::planet::normalize(c.over(std::cos(a)*30,std::sin(a)*30)*(R+102)-eye); const double t=c.solidHit(3,eye,to,30); walls+=t>1 && t<30; }
    must(walls>15 && walls<70,"walls round the yard"); must(c.solidHit(3,up*(R+130),up,1e4)<0,"nothing above"); must(c.solidHit(2,eye,up,100)<0,"another body");
    std::printf("%zu triangles, %.1f MB, walls in %d of 72 directions\n",triangles,bytes/1e6,walls);
}
