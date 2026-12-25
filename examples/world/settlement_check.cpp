// The farm, the machine and the town of Settlement.h without a picture: whole forms, light far forms, houses that keep off the streets and the bays, and what it all weighs.
#include "CrawlerForm.h"
#include "CrawlerInside.h"
#include "FarmForm.h"
#include "TownForm.h"
#include <cstdio>

using namespace genesis::world; namespace si=genesis::planet::sites;
static int bad=0;
static void must(bool ok, const char* what, double got) { std::printf("%s %s: %.6g\n",ok ? "ok  " : "FAILED",what,got); bad+=!ok; }

int main() {
    const char* names[]{"farm","crawler","town"}; int n=0;
    for (const auto& s:{hamlet::farm(),hamlet::crawler(),hamlet::town()}) {
        std::printf("%s: %zu forms, %zu stands\n",names[n],s.forms.size(),s.stands.size()); std::size_t bytes=0, far=0, near=0; double turned=0, odd=0; std::vector<int> used(s.forms.size());
        for (const auto& o:s.stands) { if (o.form<0 || o.form>=int(s.forms.size())) { must(false,"a stand of no form",o.form); return 1; } ++used[std::size_t(o.form)]; far+=(s.forms[std::size_t(o.form)].far.index.empty() ? s.forms[std::size_t(o.form)].near : s.forms[std::size_t(o.form)].far).triangles()*(s.forms[std::size_t(o.form)].far.index.empty() ? 0 : 1); }
        for (std::size_t k=0;k<s.forms.size();++k) { const auto& f=s.forms[k]; if (!used[k]) must(false,"a form that stands nowhere",double(k)); if (f.near.index.empty()) must(false,"an empty form",double(k)); near=std::max(near,f.near.triangles()); if (!f.far.index.empty() && f.far.triangles()*4>f.near.triangles()) must(false,"a far form that is hardly lighter",double(k));
            for (const auto* m:{&f.near,&f.far}) { bytes+=m->points.size()*32+m->index.size()*4; int wrong=0; for (const auto& p:m->points) odd+=!(std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z)); for (std::size_t i=0;i<m->index.size();i+=3) { camp::V v[3]; for (int q=0;q<3;++q) { if (m->index[i+std::size_t(q)]>=m->points.size()) { must(false,"index",double(k)); return 1; } const auto& p=m->points[m->index[i+std::size_t(q)]]; v[q]={p.x,p.y,p.z}; } const auto& p=m->points[m->index[i]]; const camp::V g=camp::cross(v[1]-v[0],v[2]-v[0]), t{p.n[0]/127.5-1,p.n[1]/127.5-1,p.n[2]/127.5-1}; const double z=std::sqrt(camp::dot(g,g)); wrong+=z>1e-5 && camp::dot(g,t)<-.2*z; } if (!m->index.empty()) { const double share=double(wrong)/(double(m->index.size())/3); if (share>.06) std::printf("form %zu %s: %.3g turned\n",k,m==&f.near ? "near" : "far",share); turned=std::max(turned,share); } } }
        must(odd==0,"points that are no numbers",odd); must(turned<.06,"share of faces that look the other way than their light",turned); must(bytes<(n==2 ? 32e6 : n==1 ? 12e6 : 9e6),"bytes",double(bytes)); must(far<2'000'000,"triangles of all far forms",double(far));
        if (n==2) { int street=0, bay=0; for (const auto& o:s.stands) if (o.form<14) { street+=si::street(o.x,o.y)<4; for (const auto& b:si::kBays) bay+=std::hypot(o.x-b.x,o.y-b.y)<b.r+10; } must(!street,"houses in a street",street); must(!bay,"houses on a bay",bay); must(s.stands.size()>2500 && s.stands.size()<9000,"stands",double(s.stands.size())); }
        ++n;
    }
    {      // the crane: two rounds of work, then the ramp is wanted shut in the middle of a third
        using namespace hamlet; crane::Arm a; double leap=0, deep=1e9, before=0, gone=0; bool shut=false; hamlet::V was=a.at(crane::kScrap); int lifted=0; bool held=true;
        for (double t=0;t<240;t+=.05) { const bool wanted=t>4 && t<130; const double open=t>12; a.go(.05,wanted,open); const auto q=a.at(crane::kScrap); leap=std::max({leap,std::fabs(q.x-was.x),std::fabs(q.z-was.z)}); was=q; if (a.holds && !held) ++lifted; held=a.holds; deep=std::min(deep,a.at(crane::kClaw).z-crane::kGrip-crane::ramp(a.x)); if (wanted) before=a.drop; else if (t>130 && a.away() && !shut) shut=true, gone=t-130; }
        must(leap<.09,"the crane's bundle never leaps, metres in a step",leap); must(deep>-1e-6,"the claw stays over the ramp",deep); must(lifted>=2,"times it takes the bundle up",lifted); must(shut && gone<30 && a.holds,"seconds until the ramp may shut, the bundle in the claw",gone); (void)before;
        double room=1e9; for (const auto& p:crane::part(crane::kClaw,crane::kPoses-1).near.points) { const double x=crane::kHome+p.x, z=crane::kHub+p.z; room=std::min(room,z-craw::low(x)); } must(room>.25,"drawn in, the claw is behind the shut ramp",room);
    }
    {      // the rooms of the machine: all of it in the hull, the ride free of walls, no way through a wall
        using namespace hamlet; using namespace hamlet::rooms; const Hull h; const auto in=build(h); double out=0, tri=0; for (const auto& m:in.rooms) { tri+=double(m.index.size())/3; for (const auto& q:m.points) out=std::max({out,q.z-h.roof(std::clamp<double>(q.x,h.stern()+.1,h.tip()-.1)),std::fabs(q.y)-h.half(q.x,q.z),h.kBelly-q.z,h.stern()-q.x,q.x-h.front(q.z)}); }
        must(out<.12,"metres that stick out of the hull",out); must(tri>2e5 && tri<6e5,"triangles of the rooms",tri);
        double push=0, long_=0, leap=0, lost=0, blind=0; for (int a=0;a<kStops;++a) for (int b=0;b<kStops;++b) if (a!=b) { Tour t; const auto& n=kNodes[std::size_t(nodeOf(a))]; t.start(n.at,n.look-n.at,b); double T=0; V was=t.eye(); while (t.on() && T<90) { t.step(1/30.); T+=1/30.; const V e=t.eye(); push=std::max(push,std::sqrt(far2(e,pass(h,e,.22)))); leap=std::max(leap,std::sqrt(far2(e,was))); was=e; } long_=std::max(long_,T); lost=std::max(lost,std::sqrt(far2(t.eye(),kNodes[std::size_t(nodeOf(b))].at))); }
        for (int a=0;a<kStops;++a) { const V e=kNodes[std::size_t(nodeOf(a))].at; blind+=signs(e).empty(); double z=0; if (a!=kOutside && !(floor(e,z) && e.z-z>1.1 && e.z-z<2.6)) blind+=1; }
        must(push<.07,"the ride keeps off the walls, metres it would be pushed",push); must(leap<.25,"no leaps on it, metres in a thirtieth of a second",leap); must(long_<32,"seconds of the longest",long_); must(lost<.01,"it ends where it should",lost); must(blind==0,"stops without a floor or a way on",blind);
        unsigned seed=7; const auto roll=[&] { seed=seed*1664525u+1013904223u; return double(seed>>8)/double(1u<<24)*2-1; }; int walls=0, slips=0; std::array<int,kRooms> been{};
        for (int walk=0;walk<24;++walk) { V p=walk%3 ? kNodes[std::size_t(nodeOf(walk%9))].at : V{roll()*26,walk%2 ? 11. : -11.,8+roll()*7}, d{1,0,0}; bool inside=roomAt(p)>=0; for (int i=0;i<3000;++i) { if (i%25==0) d=unit({roll(),roll(),roll()*.6}); const V to=p+d*.12, q=pass(h,to,.22); if (far2(to,q)>1e-9) ++walls; const V was=p; p=q; const int room=roomAt(p); if (room>=0) ++been[std::size_t(room)]; const bool now=room>=0; if (now!=inside && !(was.x>kDoorFoot && was.z<Hull::kPointZ+.5 && was.x<Hull::kTip+1)) ++slips; if (!now && within(h,p,-.5)) ++slips; inside=now; if (std::fabs(p.x)>40 || std::fabs(p.y)>25 || p.z>40 || p.z<-5) { p=kNodes[0].at; inside=true; } } }
        must(walls>2000,"times a wall was met",walls); must(slips==0,"ways through a wall",slips); must(*std::min_element(been.begin(),been.end())>0,"steps in the room seen least",*std::min_element(been.begin(),been.end()));
    }
    return bad!=0;
}
