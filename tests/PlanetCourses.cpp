// Every river of an invented planet rises somewhere and ends somewhere (examples/planet/Vistas.h, Regions.h): planet_courses worlds.json.
// At the famous places: water at the spring, a lake at the mouth, a level that only falls between them. In the wide land: whoever follows the
// water down from any point comes to a lake or a greater river, never climbs, and finds no land beside the river that lies under it.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Vistas.h"
#include <fstream>
#include <iostream>
#include <mutex>
#include <set>
#include <thread>

using namespace genesis::planet;
namespace {
int bad=0; std::mutex one_;
void check(bool ok, const std::string& what, double got=0) { if (ok) return; const std::lock_guard<std::mutex> hold(one_); if (++bad<60) std::cout<<"FAILED "<<what<<": "<<got<<"\n"; }

/// The rivers of the famous places.
int places(const Vistas& all, const std::string& id) {
    int seen=0; for (const auto* v:all.finest(60,2500)) {
        const auto k=v->kind; if (!v->wet || v->frozen || !(k==Vista::Towers || k==Vista::Canyon || k==Vista::Loops || k==Vista::Valley || k==Vista::Braids)) continue;
        const std::string name=id+" "+Vista::kNames[k]+" at "+std::to_string(latitude(v->at))+" "+std::to_string(longitude(v->at)); const auto& c=v->course; if (!c) continue;      // no room for a lake: a dry bed
        ++seen; const auto wet=[&](double x, double y) { return all.water(all.at(*v,x,y),4); }; const auto& end=c.end.a>0 ? c.end : v->pool;
        check(std::fabs(wet(c.spring.x,c.spring.y)-v->base-c.spring.level)<.02,name+": water at the spring",wet(c.spring.x,c.spring.y)); check(std::fabs(wet(end.x,end.y)-v->base-end.level)<.02,name+": a lake at the mouth",wet(end.x,end.y));
        check(c.spring.level>=end.level,name+": the spring lies over the lake",c.spring.level-end.level); check((c.mouth-c.head)*c.down>1000,name+": a river between them",(c.mouth-c.head)*c.down);
        double was=1e9, rise=0, line=c.spring.y; int steps=0, dry=0; for (double x=c.head;(c.mouth-x)*c.down>0;x+=c.down*100.) {
            rise=std::max(rise,c.at(x)-was); was=c.at(x); ++steps; bool any=false; for (double off=0;off<9000 && !any;off+=4) for (const double y:{line-off,line+off}) if (!any && std::fabs(wet(x,y)-was)<.02) any=true, line=y; dry+=!any; }     // from where it ran a step before
        check(rise<1e-9,name+": its level only falls",rise); check(dry<=steps/20,name+": water all the way, steps without",dry);
    }
    return seen;
}
/// The rivers of the wide land, `want` of them followed down.
void wide(const Vistas& all, const std::string& id, int want) {
    const double R=all.radius(), step=20; unsigned dice=5; const auto next=[&] { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; }; int seen=0, lost=0, dams=0, sides=0; double climbs=0;
    const auto flows=[](const Regions::Land& o) { return o.brink>o.bed; };
    for (int n=0;n<200000 && seen<want;++n) {
        const double z=next()*2-1, l=next()*2*kPi, r=std::sqrt(1-z*z); Vec d{r*std::cos(l),z,r*std::sin(l)}; if (all.country(d)<.9) continue; auto o=all.wide(d,step); if (o.kind!=Regions::Canyons && o.kind!=Regions::Alps) continue;
        const Vec e=normalize(cross({0,1,0},d)), way=e*std::cos(l*7)+cross(d,e)*std::sin(l*7); bool in=false; for (int k=0;k<300 && !in;++k) { d=normalize(d+way*(45/R)); o=all.wide(d,step); in=flows(o); } if (!in) continue;
        ++seen; double level=o.brink, up=0; bool home=false; Vec was{}; int k=0;
        for (;k<1500 && !home;++k) {
            const double long_=length(o.along); if (o.fast<.12 || long_<1e-6) { home=true; break; }                          // still water
            const Vec along=o.along*(1/long_), side=cross(d,along); if (k && dot(along,was)<-.3) { home=true; break; }     // it comes from the other side too: the lowest point between two
            was=along; const Vec on=normalize(d+along*(40/R)); double left=1e9, right=-1e9; for (double s=-190;s<=190;s+=10) if (flows(all.wide(normalize(on+side*(s/R)),step))) left=std::min(left,s), right=std::max(right,s);
            if (left>right) { for (double s=-190;s<=190;s+=10) { const auto q=all.wide(normalize(on+side*(s/R)),step); home|=q.sands>.15 || q.ice>.3; } home|=o.sands>.15; break; }      // it seeps away in its own gravel, or runs on under ice; or it has come to nothing
            Vec at=normalize(on+side*((left+right)/2/R)); auto q=all.wide(at,step); if (!flows(q)) at=normalize(on+side*(left/R)), q=all.wide(at,step); 
            if (k%20==10) for (const double s:{-1.,1.}) { ++sides; dams+=all.wide(normalize(at+side*(s*140/R)),step).h<q.brink-3; }
            up=std::max(up,q.brink-level); level=std::min(level,q.brink); d=at; o=q;
        }
        lost+=!home && k<1500; climbs=std::max(climbs,up);
        check(up<12,id+": a river of the wide land does not climb, at "+std::to_string(latitude(d))+" "+std::to_string(longitude(d)),up);
    }
    check(seen>=want/2,id+": rivers in the wide land",seen); check(lost<=std::max(2,seen/10),id+": rivers that end nowhere, of "+std::to_string(seen),lost); check(dams<=sides/50,id+": rivers on dams, of "+std::to_string(sides),dams);
}
}

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream f(argv[1]); int seen=0; std::vector<std::thread> hands;
    for (std::string line;std::getline(f,line);) {
        const auto colon=line.find("\":{"); if (colon==std::string::npos) continue;
        const std::string id=line.substr(1,colon-1), body=line.substr(colon+2,line.rfind('}')-colon-1); if (id!="kepler-452-b" && id!="gj-667-c-c" && id!="toi-700-d") continue;
        ++seen; hands.emplace_back([id,body] {
            const auto o=imagine(body,512); const auto s=open({o.globe,512,256,o.relief.data(),{256,128,nullptr,o.life},{256,128,nullptr,o.ground},{},{}}); const auto* all=vistasOf(s.get()); check(all!=nullptr,id+" has places"); if (!all) return;
            const int rivers=places(*all,id); check(rivers>=4,id+": places with a river",rivers); wide(*all,id,24);
            const std::lock_guard<std::mutex> hold(one_); std::cout<<id<<": "<<rivers<<" places with a river\n";
        });
    }
    for (auto& t:hands) t.join();
    check(seen==3,"planets looked at",seen); if (!bad) std::cout<<"planet courses: ok\n"; return bad!=0;
}
