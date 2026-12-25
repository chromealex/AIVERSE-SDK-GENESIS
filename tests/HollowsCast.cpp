// Houses of any outline for a scene (src/HollowsCast.h): the skin is closed, a file gives back what was written, what hangs or stands touches the house, courses are level and close on themselves.
#include "../examples/world/AbodeMass.h"
#include "../src/HollowsCast.h"
#include "../tools/world/peoples_table.h"
#include <cstdio>
#include <map>
using namespace aiverse::genesis; namespace ab=genesis::world::abode; namespace gm=genesis::world::mass;
int main() {
    int bad=0; const auto check=[&](bool ok, const char* who, const char* what, double v) { if (!ok) { std::printf("%s: %s, %g\n",who,what,v); ++bad; } };
    for (const char* id:{"vihor","aera","moros","winged"}) for (const auto& r:peoples::rows()) if (std::string(r.id)==id) {
        const auto h=peoples::settle(r,7,2000); if (h.kept.plan.all.empty()) { check(false,id,"no house",0); continue; } hollows::Solid q(h.site,h.kept.plan); auto up=hollows::raised(q); auto m=hollows::ground(q,7); const auto fine=up.skin; up.skin=ab::slim(up.skin,28000,.008); check(up.good(),id,"poles or sheets out of order",0); check(up.skin.face.size()>2000 && up.skin.face.size()<=28000,id,"triangles",double(up.skin.face.size()));
        // Closed: an edge has as many faces one way as the other, but where the skin ends under the ground.
        for (const gm::Cast* c:{&fine,static_cast<const gm::Cast*>(&up.skin)}) { std::map<std::pair<std::uint32_t,std::uint32_t>,int> edge; for (const auto& f:c->face) for (std::size_t i=0;i<3;++i) { const auto a=f.v[i], b=f.v[(i+1)%3]; edge[{std::min(a,b),std::max(a,b)}]+=a<b ? 1 : -1; } int open=0; for (const auto& [e,n]:edge) if (n && (c->p[e.first][2]>-.05 || c->p[e.second][2]>-.05)) ++open; check(!open,id,"open edges",open); }
        // The same bytes again; a cut file is not taken for a whole one.
        std::vector<std::uint8_t> o; m.write(o); up.write(o); std::size_t at=0; gm::Mass back; gm::Raised two; const bool read=back.read(o.data(),o.size(),at) && two.read(o.data(),o.size(),at); check(read && at==o.size() && two.skin.face.size()==up.skin.face.size() && two.poles.size()==up.poles.size() && two.leaves.size()==up.leaves.size(),id,"what was written cannot be read",double(at)); for (std::size_t cut:{o.size()-1,o.size()/2}) { std::size_t to=0; gm::Mass a; gm::Raised b; check(!a.read(o.data(),cut,to) || !b.read(o.data(),cut,to),id,"a cut file is taken for a whole one",double(cut)); } double off=0; for (std::size_t i=0;i<std::min(two.skin.p.size(),up.skin.p.size());++i) for (std::size_t a=0;a<3;++a) off=std::max(off,double(std::fabs(two.skin.p[i][a]-up.skin.p[i][a]))); check(off<.002,id,"points moved in the file, m",off);
        // No door, shutter or mat hangs in the air.
        const auto [X,Y]=hollows::middle(q); q.bare=false; for (const auto& l:up.leaves) { if (!l.moves) continue; double near_=1e9; for (const auto& p:l.rim) { hollows::Kind k; near_=std::min(near_,q.at(p[0]+X,p[1]+Y,p[2]+(p[2]<q.loft+.1 ? .1 : 0),k)); } check(near_<.09,id,"a leaf hangs in the air, m",near_); }
        // Level courses: on a wall the count up is the height, and nearly every face knows how its stuff lies.
        ab::detail::Skin s; ab::join(s,two.skin,m); double all=0, laid=0, level=0; for (const auto& f:s.face) { const auto w=ab::detail::away(s,f); const double a=std::sqrt(ab::dot(w,w)); if (a<1e-9) continue; const auto n=w*(1/a); if (std::fabs(n.z)>.97) continue;      /* what is flat lies east and north, joined to nothing */ std::array<std::array<double,2>,3> c; const bool ok=ab::lain(s,f,n,c); all+=a; laid+=ok ? a : 0; if (ok && std::fabs(n.z)<.1) for (std::size_t i=1;i<3;++i) level=std::max(level,std::fabs((c[i][1]-c[0][1])-(s.p[f.v[i]].z-s.p[f.v[0]].z))/std::max(.3,std::sqrt(a))); } check(laid/all>.93,id,"share of the skin whose lay is known",laid/all); check(level<.5,id,"courses climb on a wall",level);
        std::printf("%s: %zu faces, %.3f laid, level to %.3f\n",id,up.skin.face.size(),laid/all,level);
    }
    std::puts(bad ? "FAILED" : "ok"); return bad!=0; }
