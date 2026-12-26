// What stands beside a house (src/Yard.h, src/YardCast.h): it is there because it pays, it stands within the yard, nothing stands in another thing or in the way to the door, and a file gives it back.
#include "../src/YardCast.h"
#include "../tools/world/peoples_table.h"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace aiverse::genesis; using yard::What; namespace gm=genesis::world::mass;
int main(int argc, char** argv) {
    int bad=0; const auto check=[&](bool ok, const std::string& who, const char* what, double v=0) { if (!ok) { std::printf("%s: %s, %g\n",who.c_str(),what,v); ++bad; } }; const bool show=argc>1;
    for (const char* id:{"earth","aera","lethe","crawlers","reefers","floaters"}) for (const auto& r:peoples::rows()) if (std::string(r.id)==id) {
        const auto h=peoples::settle(r,7,1000); if (h.kept.plan.all.empty()) { check(false,id,"no house"); continue; } things::Limbs l; l.legs=r.legs; l.crust=r.crust; const auto p=things::people(h.site,l); yard::Home m; m.herdKg=180;
        for (std::uint64_t seed=1;seed<=4;++seed) { const auto y=yard::yard(p,m,seed), twice=yard::yard(p,m,seed); check(y.all.size()==twice.all.size(),id,"not the same twice"); if (p.who.moves==hollows::Moves::Floats) { check(y.all.empty(),id,"who hangs in the air has a yard"); continue; } check(!y.all.empty(),id,"nothing stands in the yard");
            for (std::size_t i=0;i<y.all.size();++i) { const auto& a=y.all[i]; check(a.x==twice.all[i].x && a.yaw==twice.all[i].yaw && a.h==twice.all[i].h,id,"not the same place twice"); check(a.saves>0,id,"stands there and does not pay",a.saves); check(std::isfinite(a.x+a.y+a.h+a.l+a.w+a.hours) && a.h>0 && a.h<4*p.who.highM+3,id,"no size",a.h); check(!yard::told(a).empty() && !yard::because(a,true).empty(),id,"no reason told"); if (a.what==What::Fence) continue;
                const double c=std::cos(a.yaw), s=std::sin(a.yaw); for (double u:{-.5,.5}) for (double v:{-.5,.5}) { const double x=a.x+u*a.l*c-v*a.w*s, z=a.y+u*a.l*s+v*a.w*c, R=std::hypot(x,z); if (a.what!=What::Grain) check(R<m.freeM && R>m.roundM-.01,id,"stands in the house or beyond the yard",R); } }
            auto up=yard::raised(y,p,seed); check(up.good(),id,"poles or sheets are broken"); std::size_t tri=up.skin.face.size()+up.mesh(6).size()/3; check(tri<=3000,id,"triangles",double(tri)); std::vector<std::uint8_t> o; up.write(o); std::size_t at=0; gm::Raised two; check(two.read(o.data(),o.size(),at) && at==o.size() && two.poles.size()==up.poles.size() && two.leaves.size()==up.leaves.size() && two.skin.face.size()==up.skin.face.size(),id,"what was written cannot be read");
            // Sheets and turned things look outwards.
            double sum=0; for (const auto& f:up.skin.face) { const auto &a=up.skin.p[f.v[0]], &b=up.skin.p[f.v[1]], &q=up.skin.p[f.v[2]]; sum+=(double(a[0])*(double(b[1])*q[2]-double(b[2])*q[1])-double(a[1])*(double(b[0])*q[2]-double(b[2])*q[0])+double(a[2])*(double(b[0])*q[1]-double(b[1])*q[0]))/6; } check(up.skin.face.empty() || sum>0,id,"turned things are inside out",sum);
            int back=0; const auto M=up.mesh(6); for (std::size_t i=0;i+2<M.size();i+=3) { const auto &a=M[i].at, &b=M[i+1].at, &q=M[i+2].at; const double x1=b[0]-a[0], y1=b[1]-a[1], z1=b[2]-a[2], x2=q[0]-a[0], y2=q[1]-a[1], z2=q[2]-a[2]; const auto& n=M[i].normal; back+=(y1*z2-z1*y2)*n[0]+(z1*x2-x1*z2)*n[1]+(x1*y2-y1*x2)*n[2]<-1e-6; } check(back==0,id,"faces look inwards",back);
            if (seed==1) { std::printf("%s: %zu things, %d without room, %zu triangles, %zu bytes\n",id,y.all.size(),y.lost,tri,o.size()); if (show) for (const auto& q:y.all) std::printf("  %s\n    %s\n",yard::told(q,true).c_str(),yard::because(q,true).c_str()); } }
        if (p.who.moves==hollows::Moves::Floats) continue;
        // What is not needed goes.
        const auto has=[&](const std::vector<yard::Item>& all, What k) { return std::any_of(all.begin(),all.end(),[&](const auto& q) { return q.what==k; }); }; auto net=m; net.net=true; check(!has(yard::own(p,net),What::Water) && !has(yard::own(p,net),What::Fuel),id,"water and wood wait where pipes bring both"); auto none=m; none.herdKg=0; check(!has(yard::own(p,none),What::Pen),id,"a pen without beasts"); auto full=m; full.storeM3=1e3; check(!has(yard::own(p,full),What::Grain),id,"food outside though the rooms hold it"); auto still=p; still.at.time.stay=.1; check(yard::own(still,m).empty(),id,"who goes on has a yard");
        if (std::string(id)=="earth") { auto tame=p; tame.at.place.beasts=0; tame.life.shy=0; check(has(yard::own(p,m),What::Fence) && !has(yard::own(tame,m),What::Fence),id,"a fence against nobody"); auto cheap=p; cheap.at.time.foodHours*=.05; check(has(yard::own(p,m),What::Beds) && !has(yard::own(cheap,m),What::Beds),id,"beds though food costs nothing"); auto moon=p; moon.g=1.6; const auto a=yard::own(p,m), b=yard::own(moon,m); double A=0, B=0; for (const auto& q:a) if (q.what==What::Pen) A=q.h; for (const auto& q:b) if (q.what==What::Pen) B=q.h; check(B>1.3*A,id,"where beasts are light the pen is no higher",B); }
    }
    std::puts(bad ? "FAILED" : "ok"); return bad!=0;
}
