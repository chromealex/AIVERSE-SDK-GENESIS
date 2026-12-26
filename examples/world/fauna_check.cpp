// The rules of the fauna without a picture, on a made-up planet: places do not hang on the camera, everybody stands in its own land
// and on its own ground, no foot slides, no two animals stand in one another, every kind is found.
//   c++ -std=c++20 -O2 -I. examples/world/fauna_check.cpp -o fauna_check && ./fauna_check examples/world/fauna.json [BODY ...]
#include "FaunaTable.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <unordered_map>

using namespace genesis;
using namespace genesis::world;

namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok && ++bad<=60) std::printf("FAIL %s\n",what.c_str()); }

/// Broad belts of forest, grass, sand and snow, a sea in the hollows, gentle hills.
struct Toy final : planet::Surface {
    double radius() const override { return 6371000; }
    double sea() const override { return 0; }
    double height(Vec d, double) const override { return 300+900*std::sin(d.x*7+1)*std::cos(d.z*9)+12*std::sin(d.y*9000)*std::cos(d.x*7000); }
    double warmth(Vec d) const override { return 30-45*d.y*d.y; }
    void fill(const planet::Tile& t, int n, double* h, planet::Cover* c) const override {
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { const Vec d=t.at(double(i)/n,double(j)/n); *h++=height(d,1); planet::Cover q; const double v=.5+.5*std::sin(d.x*50)*std::sin(d.z*43); q.trees=std::uint8_t(230*v); q.grass=std::uint8_t(220*(1-v*.6)); q.sand=v<.3 ? 120 : 0; q.snow=std::fabs(d.y)>.97 ? 200 : 0; *c++=q; } }
};
/// Answers at once instead of the workers.
void answer(Fauna& f, const planet::Surface& s) { const auto asks=f.asks(); std::vector<std::uint8_t> b; for (const auto& a:asks) { b.clear(); growFauna(s,a.tile,b); f.give(a.tile,b.data(),b.size()); } }
/// What a model would tell: a run, and that it lies down.
template<class K> void moves(K& k, double length, double tall) { k.room=Room::guess(length,tall); k.room.known=true; k.stride=k.speed; k.run=k.speed*3.7; k.runStride=k.stride*2; k.lies=true; }
double metres(Vec a, Vec b) { return length(a-b)*6371000; }
/// How deep bodies are in one another, all kinds together, metres; two who fight have a plane between their heads instead. Birds: over or under one another.
struct Bodies {
    double deep=0, meet=1e9, fights=0; long birds=0, crossed=0; std::string who;
    void look(const std::vector<Beast>& list, Fauna& f, Vec from) {
        const auto room=[&](const Beast& b)->const Room& { const auto& k=f.kind(b.kind%100); return b.kind<100 ? k.room : k.forms[std::size_t(b.kind/100-1)].room; }; const Vec e=planet::normalize(planet::cross(Vec{0,1,0},from)), n=planet::cross(from,e); std::vector<std::pair<const Beast*,Stand>> all;
        for (const auto& b:list) if (metres(b.dir,from)<400 && !b.rooted) { const Room& q=room(b); all.push_back({&b,{planet::dot(b.dir,e)*6371000,planet::dot(b.dir,n)*6371000,b.heading,double(b.size),Habits::swings(b.act) || (Habits::swings(b.was) && b.blend<1) ? &q.swung : &q.calm}}); }
        for (std::size_t i=0;i<all.size();++i) for (std::size_t j=0;j<i;++j) { const auto& [a,s]=all[i]; const auto& [b,t]=all[j]; if (a->flies!=b->flies) continue; const double off=std::hypot(s.x-t.x,s.y-t.y), reach=s.row->around*s.size+t.row->around*t.size;
            if (a->flies) { if (off<reach*2) ++birds; crossed+=off<reach*.7 && std::fabs(a->high-b->high)<.45*std::max(room(*a).high-room(*a).low,room(*b).high-room(*b).low); continue; }
            const auto head=[&](const Beast& q) { const Room& r=room(q); return (r.fore+(r.butt-r.fore)*q.butts*(q.act==Deed::Spar ? q.blend : 0))*q.size; }; const double full=head(*a)+head(*b); const auto faces=[&](const Stand& p, const Stand& q) { return std::cos(std::atan2(q.x-p.x,q.y-p.y)-p.yaw)>.97; };
            if (off<full*1.4 && (a->act==Deed::Spar || a->was==Deed::Spar) && (b->act==Deed::Spar || b->was==Deed::Spar) && faces(s,t) && faces(t,s)) { ++fights; meet=std::min(meet,off/full); continue; }
            if (off>reach) continue;
            if (const double in=-apart(s,t);in>deep) { deep=in; who=std::to_string(a->kind)+" at "+std::to_string(int(a->act))+" and "+std::to_string(b->kind)+" at "+std::to_string(int(b->act)); } }
    }
};

/// Whether they keep still where they stand: how often one turns to and fro from picture to picture, six times and more without a break, by more than a tenth of a degree.
struct Tremble { struct Was { double yaw=0, by=0; int turns=0; }; std::unordered_map<std::uint32_t,Was> last; long bouts=0; std::string who;
    void look(const std::vector<Beast>& list) { for (const auto& b:list) { if (b.flies || b.rooted) continue; const auto [at,fresh]=last.try_emplace(b.id,Was{b.heading}); if (fresh) continue; auto& w=at->second; const double by=b.heading-w.yaw;
        if (by*w.by<0 && std::min(std::fabs(by),std::fabs(w.by))>2e-3) { if (++w.turns==6) { ++bouts; who=std::to_string(b.kind)+" at "+std::to_string(int(b.act)); } } else if (by*w.by>0) w.turns=0; w.by=by; w.yaw=b.heading; } }
};

/// A plain strewn with stones round a place, small ones many, a rock as large as a house now and then, and trunks here and there.
struct Strewn {
    Vec up, e, n; static constexpr double kGap=5; explicit Strewn(Vec at) : up(at), e(planet::normalize(planet::cross(Vec{0,1,0},at))), n(planet::cross(at,e)) {}
    static double dice(int i, int j, int k) { std::uint32_t h=std::uint32_t(i)*73856093u^std::uint32_t(j)*19349663u^std::uint32_t(k)*83492791u; h=(h^h>>15)*0x2c1b3c6du; h=(h^h>>12)*0x297a2d39u; return (h^h>>15)/4294967296.; }
    void near(double x, double y, double reach, double least, const std::function<void(double,double,double,double)>& say) const {
        const int a=int(std::floor((x-reach)/kGap))-2, b=int(std::ceil((x+reach)/kGap))+2, c=int(std::floor((y-reach)/kGap))-2, d=int(std::ceil((y+reach)/kGap))+2;
        for (int j=c;j<=d;++j) for (int i=a;i<=b;++i) { const double u=dice(i,j,1); if (u>.7) continue; const bool trunk=u<.06; const double r=trunk ? .1+.4*dice(i,j,2) : std::min(7.,.11*std::pow(1-dice(i,j,2),-.62)), tall=trunk ? 9 : r*(.7+.5*dice(i,j,5)); if (tall<least) continue; const double px=(i+dice(i,j,3))*kGap, py=(j+dice(i,j,4))*kGap; if (std::hypot(px-x,py-y)<reach+r) say(px,py,r,tall); } }
};
/// How animals get on among stones: metres one stood in them, and how sharply they bend their way.
struct Among { double deep=0; long in=0, looks=0; std::string who;
    void look(const std::vector<Beast>& list, Fauna& f, const Strewn& s) { for (const auto& b:list) { if (b.flies || b.rooted || metres(b.dir,s.up)>250) continue; const auto& k=f.kind(b.kind%100); const Room& r=b.kind<100 ? k.room : k.forms[std::size_t(b.kind/100-1)].room;
        const Stand at{planet::dot(b.dir-s.up,s.e)*6371000,planet::dot(b.dir-s.up,s.n)*6371000,b.heading,double(b.size),Habits::swings(b.act) || (Habits::swings(b.was) && b.blend<1) ? &r.swung : &r.calm}; double worst=0; ++looks;
        s.near(at.x,at.y,at.row->around*at.size,Habits::step(k.tall)*b.size,[&](double x, double y, double round, double tall) { worst=std::max(worst,-Rocks::apart(at,{x,y,round,tall},k.tall*b.size)); }); in+=worst>.02*k.length; if (worst/k.length>deep) { deep=worst/k.length; who=std::to_string(b.kind)+" at "+std::to_string(int(b.act))+" after "+std::to_string(int(b.was)); } } }
};
}

int main(int argc, char** argv) {
    // --rocks before the table: the same among stones and trunks, which they have to go round.
    const bool rocks=argc>1 && std::string(argv[1])=="--rocks"; if (rocks) { --argc; ++argv; }
    std::ifstream in(argc>1 ? argv[1] : "examples/world/fauna.json"); std::stringstream text; text<<in.rdbuf(); const std::string all=text.str(); const planet::Json table(all);
    const Toy toy; const Fauna::Height ground=[&](Vec d, double& h) { h=toy.height(d,1); return true; };
    int seen=0, fought=0; long calls=0;
    const std::vector<const char*> bodies=argc>2 ? std::vector<const char*>(argv+2,argv+argc) : std::vector<const char*>{"earth","kepler-452b","planet-of-an-f-star-hypothetical","super-earth-of-a-k-star-hypothetical","life-aera","life-nox","life-grava","life-lethe","life-vihor","life-quartz"};
    // On an invented world somebody is there wherever the camera comes down on land, and is there before it.
    { auto own=faunaKinds(table,"earth"); std::erase_if(own,[](const auto& k) { return k.flies(); }); for (std::size_t i=0;i<own.size();++i) { own[i].made=true; own[i].lands.clear(); own[i].beast=int(i); own[i].trees=own[i].grass=own[i].ice=own[i].sand=own[i].warm=own[i].high={}; }
        int met=0, places=0; for (int i=0;i<60;++i) { const Vec to=planet::direction(-50+i*1.7,i*37.); if (toy.height(to,1)<40) continue; ++places; Fauna f; f.set(toy.radius(),7,own); f.shore=1.5; std::set<std::uint32_t> seen_; std::uint32_t first=0; double nearest=1e9;
            for (double high=9000;high>25;high*=.93) { const auto& list=f.step(to,to,high,1/30.,ground); answer(f,toy); for (const auto& b:list) { check(toy.height(b.dir,1)>.5,"a host stands in the sea"); if (high<400) nearest=std::min(nearest,metres(b.dir,to)); if (high>260) first=std::max(first,b.id); else if (seen_.insert(b.id).second && b.id>first) { const auto& k=own[std::size_t(b.kind)]; const double half=.55*std::hypot(k.length,k.tall)*b.size/std::hypot(metres(b.dir,to),high)/.0006; check(half<6 || metres(b.dir,to)>high*.75,"a host comes while one looks, "+std::to_string(half)+" pixels"); } } }
            met+=nearest<190; }
        check(places>20 && met>=places*9/10,"somebody is met at "+std::to_string(met)+" of "+std::to_string(places)+" places"); std::printf("%d of %d places with a host\n",met,places); }
    // From kilometres off a flock flies before the eye; it is there before the camera, and nobody springs up later.
    { auto own=faunaKinds(table,"earth"); std::erase_if(own,[](const auto& k) { return !k.flies() || k.length<.3; }); if (!own.empty()) { own.resize(1); own[0].made=true; own[0].lands.clear(); own[0].roosts=false; own[0].beast=0; own[0].trees=own[0].grass=own[0].ice=own[0].sand=own[0].warm=own[0].high={};
        const Vec to=planet::direction(12,40), eye=planet::normalize(to+Vec{0,4000/toy.radius(),0}); Fauna f; f.set(toy.radius(),7,own); f.from=eye*(toy.radius()+std::max(0.,toy.height(eye,1))+900); double nearest=1e9;
        for (int i=0;i<200;++i) { f.fresh=i<100; const auto& list=f.step(eye,to,900,1/30.,ground); answer(f,toy); nearest=1e9; for (const auto& b:list) nearest=std::min(nearest,length(b.dir*(toy.radius()+toy.height(b.dir,1)+b.lift)-f.from)); }
        check(nearest<450,"no flock before an eye far from the place: "+std::to_string(nearest)); std::printf("a flock %.0f m before the eye\n",nearest); } }
    for (const char* body:bodies) {
        auto kinds=faunaKinds(table,body); if (kinds.empty()) { check(false,std::string(body)+" has nobody"); continue; } check(kinds.size()>=(argc>2 ? 1u : 3u),std::string(body)+": no kinds"); for (std::size_t i=0;i<kinds.size();++i) { kinds[i].beast=int(i); moves(kinds[i],kinds[i].length,kinds[i].tall); for (std::size_t j=0;j<kinds[i].forms.size();++j) if (kinds[i].forms[j].own) { kinds[i].forms[j].beast=int(i+100*(j+1)); moves(kinds[i].forms[j],kinds[i].length,kinds[i].tall); } }
        const auto lands=kinds; const auto home=lands.empty() || lands[0].lands.empty() || argc<3 ? Fauna::Land{-5,-5,33,33} : lands[0].lands[0]; double homeLat=(home.south+home.north)/2, homeLon=(home.west+home.east)/2; Fauna f; f.set(toy.radius(),7,kinds);
        for (int k=0;k<f.kinds();++k) {
            const std::string name=std::string(body)+" "+table.word("planets."+std::string(body)+".kinds."+std::to_string(k)+".file");
            f.seek(k,planet::direction(10,20)); Fauna::Found at; int turns=0;
            while (!f.found(at) && ++turns<4000) { f.step(planet::direction(10,20),planet::direction(10,20),1e6,0,ground); answer(f,toy); }
            check(at.kind==k,name+" is not found"); if (at.kind!=k) continue;
            if (argc>2 && k==0) { homeLat=planet::latitude(at.dir); homeLon=planet::longitude(at.dir); }      // a small land: the descent is over somebody
            ++seen; const auto& kind=lands[std::size_t(k)];
            if (!kind.lands.empty()) { const double a=planet::latitude(at.dir), o=planet::longitude(at.dir); check(std::any_of(kind.lands.begin(),kind.lands.end(),[&](const auto& l) { return a>=l.south && a<=l.north && o>=l.west && o<=l.east; }),name+" is out of its land"); }
            check(toy.height(at.dir,1)>1.5,name+" stands in the sea");
            // Asked again from that very place, however late the tile around it comes, the search stays there (alien/places.json leans on it).
            if (!lands[std::size_t(k)].flies()) { Fauna g; g.set(toy.radius(),7,kinds); g.seek(k,at.dir); Fauna::Found again; turns=0;
                planet::Tile own; bool first=true;      // the tile around the place is the slowest of all to come
                while (!g.found(again) && ++turns<4000) { g.step(at.dir,at.dir,1e6,0,ground); const auto asks=g.asks(); if (first && !asks.empty()) { own=asks[0].tile; first=false; }
                    for (const auto& a:asks) if (turns>40 || !(a.tile==own)) { std::vector<std::uint8_t> b; growFauna(toy,a.tile,b); g.give(a.tile,b.data(),b.size()); } }
                check(again.kind==k && metres(again.dir,at.dir)<1,name+": the search went off from its own place by "+std::to_string(metres(again.dir,at.dir))+" m"); }
            // Two minutes beside them; beside those who live alone up to six, till all that they do has been seen: what comes when hangs on the last bits of sines, which are not the same everywhere.
            const Strewn strewn(at.dir); Among among; if (rocks) f.boulders=[&](Vec p, double reach, double least, std::vector<Boulder>& out) { const Vec d=planet::normalize(p)-strewn.up; strewn.near(planet::dot(d,strewn.e)*6371000,planet::dot(d,strewn.n)*6371000,reach,least,[&](double x, double y, double r, double tall) { out.push_back({planet::normalize(strewn.up+(strewn.e*x+strewn.n*y)*(1/6371000.))*6371000,r,tall}); }); };
            std::map<std::uint32_t,Beast> last; double slip=0; long beasts=0, busy=0, ran=0; std::set<Deed> deeds; Bodies bodies_; Tremble tremble; std::unordered_map<std::uint32_t,std::uint32_t> cries; long called=0, wideOpen=0, steps=0, crowd=0; double spent=0; const double dt=1/30.;
            for (int i=0;i<3600 || (i<10800 && beasts && deeds.size()<5);++i) {
                const auto began=std::chrono::steady_clock::now(); const auto& list=f.step(at.dir,at.dir,5,dt,ground); spent+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count(); ++steps; crowd+=long(list.size()); answer(f,toy); if (i<3) { last.clear(); for (const auto& b:list) last[b.id]=b; continue; }
                tremble.look(list); if (i>30 && i%5==0) { bodies_.look(list,f,at.dir); if (rocks && i>90) among.look(list,f,strewn); }      // the stones are laid under a herd that is there already: in the game that is far off, and for the first seconds some still step out of them
                for (const auto& b:list) { const auto c=cries.find(b.id); if (c!=cries.end() && c->second!=b.cry) ++called; cries[b.id]=b.cry; wideOpen+=b.gape>.85f; }
                bool here=false; for (const auto& b:list) { if (b.kind%100!=k) continue; here=true; deeds.insert(b.act); check(std::isfinite(b.dir.x+b.heading+b.phase+b.lift) && (b.size>.4 || kind.rooted()) && b.size<1.2,name+": numbers");
                    const auto l=last.find(b.id); if (l!=last.end()) { const double way=metres(b.dir,l->second.dir); if (kind.flies()) { check(metres(b.dir,at.dir)>1300 || way<kind.speed*dt*1.5+.01,name+" jumps"); check(b.lift>=1.5 && b.lift<kind.top+510,name+" flies too low or too high"); } else { const double foot=(b.phase-l->second.phase)*(b.kind<100 ? kind.stride : kind.forms[std::size_t(b.kind/100-1)].stride)*b.size; const bool runs=b.act==Deed::Run || b.was==Deed::Run, pushed=b.act==Deed::Spar || l->second.act==Deed::Spar;
                            // At a run one step is twice as long (moves()); while the pose changes, something between.
                            slip=std::max(slip,pushed ? way-kind.length*.2*dt*6 : runs ? std::max(foot-way,way-foot*2) : std::fabs(way-foot)); } }
                    if (!kind.flies() && !kind.rooted() && metres(b.dir,at.dir)<250) { ++beasts; busy+=strides(b.act); ran+=b.act==Deed::Run; } }
                check(here,name+" is gone"); last.clear(); for (const auto& b:list) last[b.id]=b; }
            if (beasts) { const double share=double(busy)/double(beasts); check(share>.12,name+": most of them only stand, "+std::to_string(share)); check(deeds.size()>=5,name+" knows "+std::to_string(deeds.size())+" things to do"); if (argc>2) std::printf("%-46s on the go %.2f, running %.2f, %zu deeds, %.2f ms a step for %ld animals\n",name.c_str(),share,double(ran)/double(beasts),deeds.size(),spent/double(steps),crowd/steps); }
            // Two minutes later they have walked on: whoever asks is led to a living animal, not to the place the herd belongs to.
            if (!kind.flies() && !kind.rooted()) { f.seek(k,at.dir); Fauna::Found now; turns=0; std::vector<Beast> all; while (!f.found(now) && ++turns<4000) { all=f.step(at.dir,at.dir,5,0,ground); answer(f,toy); }
                double off=1e9; for (const auto& b:all) if (b.kind%100==k) off=std::min(off,metres(b.dir,now.dir)); check(now.kind==k && off<.5,name+": the search leads "+std::to_string(off)+" m past them"); }
            if (rocks) { check(among.deep<.03,name+": in a stone by "+std::to_string(among.deep)+" of its length, "+among.who); if (argc>2 && among.looks) std::printf("    among stones: %ld looks, %ld in them, deepest %.3f, %s\n",among.looks,among.in,among.deep,among.who.c_str()); f.boulders=nullptr; }
            check(tremble.bouts==0,name+": trembles on the spot "+std::to_string(tremble.bouts)+" times, "+tremble.who);
            check(bodies_.deep<.01,name+": bodies in one another by "+std::to_string(bodies_.deep)+" m, "+bodies_.who); check(bodies_.meet>.985,name+": heads that fight are in one another, "+std::to_string(bodies_.meet)); check(bodies_.crossed<=bodies_.birds/200,name+": birds in one another "+std::to_string(bodies_.crossed)+" of "+std::to_string(bodies_.birds)); check((called==0)==(wideOpen==0),name+" calls with its mouth shut"); fought+=bodies_.fights>0; calls+=called;
            if (argc>2) std::printf("    fights %.0f, meet %.2f, calls %ld, birds %ld/%ld\n",bodies_.fights,bodies_.meet,called,bodies_.crossed,bodies_.birds);
            check(slip<.004,name+": feet slide "+std::to_string(slip)); check(kind.rooted() || kind.flaps || deeds.size()>=2,name+" does one thing only");
            if (kind.rooted()) { double low=1e9, high=0; int n=0; for (const auto& [id,b]:last) if (b.kind%100==k && metres(b.dir,at.dir)<kind.spread) { ++n; low=std::min(low,metres(b.dir,at.dir)); high=std::max(high,metres(b.dir,at.dir)); check(b.act==Deed::Stand,name+" does not stand"); }
                check(n>=kind.least/2 && low<.1 && high>kind.spread*.6,name+": a grove of "+std::to_string(n)+" from "+std::to_string(low)+" to "+std::to_string(high)); }
            if (!kind.flies()) { double least=1e9; std::vector<Beast> own; for (const auto& [id,b]:last) if (b.kind%100==k) own.push_back(b); for (std::size_t i=0;i<own.size();++i) for (std::size_t j=0;j<i;++j) least=std::min(least,metres(own[i].dir,own[j].dir)/kind.length); check(least>.27,name+": one stands in another "+std::to_string(least)); }
        }
        // Coming down from sixty kilometres: who stands below is known, and so are the models to fetch, before anybody can be seen.
        {
            Fauna c; c.set(toy.radius(),7,kinds); const Vec g=planet::direction(homeLat,homeLon); double known=0, first=0; std::set<std::uint32_t> ids;
            for (double h=70000;h>20;h*=.97) { const auto& list=c.step(g,g,h,1/30.,ground); answer(c,toy); if (!known && !c.present().empty()) known=h;
                for (const auto& e:list) if (ids.insert(e.id).second) { const double far=std::hypot(metres(e.dir,g),h), pixels=e.size*.5*std::hypot(std::max(lands[std::size_t(e.kind%100)].length,1.2),lands[std::size_t(e.kind%100)].tall)*1.1/far/.0006; if (!first) first=h; check(pixels<6,std::string(body)+": somebody comes before the eye, "+std::to_string(pixels)+" pixels"); } }
            check(known>50000 && first>0 && first<Fauna::kFar+300,std::string(body)+": known from "+std::to_string(known)+", seen from "+std::to_string(first));
        }
        // From another side and height the same herds stand in the same places.
        Fauna a, b; a.set(toy.radius(),7,kinds); b.set(toy.radius(),7,kinds); const Vec p=planet::direction(homeLat,homeLon), q=planet::direction(homeLat-.002,homeLon+.003);
        for (int i=0;i<3;++i) { a.step(p,p,20,0,ground); answer(a,toy); b.step(q,q,300,0,ground); answer(b,toy); }
        std::set<std::pair<int,long long>> x, y; const auto put=[&](auto& s, const std::vector<Beast>& l) { for (const auto& e:l) if (metres(e.dir,p)<300 && !e.flies) s.insert({e.kind,std::llround(e.dir.x*6371000*10)*1000003+std::llround(e.dir.y*6371000*10)}); };
        put(x,a.step(p,p,20,0,ground)); put(y,b.step(q,q,300,0,ground)); check(x==y,std::string(body)+": the herds hang on the camera");
    }
    // The camera flies and turns, and the ground that is loaded changes with it, by tens of metres at once: who flies keeps to a smooth way of its own and nobody in sight is lost.
    { const std::vector<const char*> air=argc>2 ? bodies : std::vector<const char*>{"earth","kepler-452b","planet-of-an-f-star-hypothetical","super-earth-of-a-k-star-hypothetical","life-aera","life-nox","life-grava","life-lethe","life-vihor","life-quartz"}; int birds=0; double worst=0;
      for (const char* body:air) for (int way=0;way<4;++way) {
        auto own=faunaKinds(table,body); std::erase_if(own,[](const auto& k) { return !k.flies(); }); if (own.empty()) continue;
        for (std::size_t i=0;i<own.size();++i) { auto& k=own[i]; k.beast=int(i); k.forms.clear(); k.dark=false; k.lands.clear(); k.made=way&1; k.trees=k.grass=k.ice=k.sand=k.warm=k.high={}; }
        const auto kinds=own; Fauna f; f.set(toy.radius(),std::uint32_t(7+way),own); Vec foot=planet::direction(8+way*3,20), from; const Vec e=planet::normalize(planet::cross(Vec{0,1,0},foot)), n=planet::cross(foot,e);
        struct Was { Vec at, go; double seen, last; }; std::map<std::uint32_t,Was> last; const double dt=1/30.; double up=way<2 ? 60 : 700, turn=0;
        const Fauna::Height loaded=[&](Vec d, double& h) { h=toy.height(d,1); const double far=metres(d,foot); const double coarse=far<150 ? 0 : far<600 ? 6 : 45; h+=coarse*std::sin(d.x*3e4+std::floor(far/200))*std::cos(d.z*2e4); return true; };
        for (int i=0;i<2400;++i) { const double t=i*dt; turn+=dt*(1.2*std::sin(t*.7)); const double v=way<2 ? 25 : 90; foot=planet::normalize(foot+(e*std::sin(turn)+n*std::cos(turn))*(v*dt/toy.radius())); const Vec look=planet::normalize(foot+(e*std::sin(turn*3)+n*std::cos(turn*3))*((300+250*std::sin(t))/toy.radius()));
            f.from=foot*(toy.radius()+toy.height(foot,1)+up); f.fresh=i<60; const auto& list=f.step(foot,look,up,dt,loaded); answer(f,toy); std::map<std::uint32_t,Was> now;
            for (const auto& b:list) { const auto& k=kinds[std::size_t(b.kind)]; const Vec at=b.dir*(toy.radius()+b.high); check(b.flies,"a bird that stands on the ground"); Was w{at,{},std::hypot(metres(b.dir,foot),up),std::clamp(.5*std::hypot(k.length,k.tall)/(1.8*.0006),250.,1200.)};
                if (const auto l=last.find(b.id);l!=last.end()) { w.go=(at-l->second.at)*(1/dt); const double fast=length(w.go), jerk=length(w.go-l->second.go)*dt/(k.speed*dt); check(fast<k.speed*1.6+2,std::string(body)+": a bird leaps, "+std::to_string(fast)+" m/s where it flies "+std::to_string(k.speed));
                    if (length(l->second.go)>0) { worst=std::max(worst,jerk); check(jerk<.35,std::string(body)+": a bird jerks by "+std::to_string(jerk)+" of its speed"); } }
                else ++birds;
                now[b.id]=w; }
            for (const auto& [id,w]:last) if (!now.contains(id)) check(w.seen>w.last,std::string(body)+": a bird is gone "+std::to_string(w.seen)+" m from the eye");
            last=std::move(now); } }
      check(birds>50 || argc>2,"nobody flies"); std::printf("%d birds followed by a camera that flies and turns, the sharpest change %.2f of their speed\n",birds,worst); }
    // Looks inside a kind: the sexes, calves and coats stand in the herd in their shares, no more males than there may be, guests on their own land.
    if (argc<3) {
        const auto kinds=faunaKinds(table,"earth"); int herds=0, mixed=0, males=0, others=0, calves=0; std::size_t lion=kinds.size();
        for (std::size_t i=0;i<kinds.size();++i) if (table.word("planets.earth.kinds."+std::to_string(i)+".file")=="lion") lion=i;
        check(lion<kinds.size() && kinds[lion].forms.size()==3 && kinds[lion].forms[0].least==1,"the lion has no looks");
        auto own=kinds; for (std::size_t i=0;i<own.size();++i) { own[i].beast=int(i); for (std::size_t j=0;j<own[i].forms.size();++j) if (own[i].forms[j].own) own[i].forms[j].beast=int(i+100*(j+1)); }
        for (int at=0;at<160 && lion<kinds.size();++at) { const Vec p=planet::direction(-24+at%16*1.4,14+at/16*2.4); Fauna f; f.set(toy.radius(),7,own); for (int i=0;i<3;++i) { f.step(p,p,20,0,ground); answer(f,toy); }
            const auto& list=f.step(p,p,20,0,ground); for (const auto& b:list) if (b.kind%100==int(lion)) ++(b.kind<100 ? males : b.kind<300 ? others : calves);
            const auto near=f.herds(); for (std::size_t i=0;i<near.size();++i) { const auto who=f.about(near[i].id); check(near[i].id && who.kind==near[i].kind && who.count==near[i].count,"the one a herd names is of another kind"); ++herds; if (i && near[i].kind!=near[i-1].kind && metres(near[i].over,near[i-1].over)<60) ++mixed; } }
        check(herds>50 && mixed>5,"no mixed herds: "+std::to_string(mixed)+" of "+std::to_string(herds)); check(males>0 && others>males && calves>0,"a pride of "+std::to_string(males)+", "+std::to_string(others)+", "+std::to_string(calves));
        // Before their models are here nobody is drawn with a wrong body.
        auto bare=kinds; for (std::size_t i=0;i<bare.size();++i) bare[i].beast=int(i); Fauna f; f.set(toy.radius(),7,bare); const Vec p=planet::direction(-3,35); for (int i=0;i<3;++i) { f.step(p,p,20,0,ground); answer(f,toy); }
        for (const auto& b:f.step(p,p,20,0,ground)) check(b.kind>=0 && b.kind<int(kinds.size()),"a look without its model is drawn");
    }
    // Coats of summer and of winter: only those of the season are worn and asked for, and they are changed when the year turns, not before the new ones are here.
    if (argc<3) {
        Fauna l; auto own=faunaKinds(table,"earth"); std::erase_if(own,[](const auto& k) { return k.flies(); }); own.resize(1); auto& k=own[0]; k.lands.clear(); k.with.clear(); k.trees=k.grass=k.ice=k.sand=k.warm=k.high={}; k.beast=0; k.least=6; k.most=8; k.young=.3; k.forms.clear();
        for (int i=0;i<6;++i) { Fauna::Kind::Form f; f.season=i<3 ? 1 : -1; f.turn=(i+3)%6; f.young=i%3==2; f.own=true; k.forms.push_back(f); }
        l.set(toy.radius(),7,own); double year=1; l.summer=[&](Vec) { return year; }; const Vec p=planet::direction(-24,14); std::set<int> asked; const auto live=[&](int n) { std::set<int> seen; for (int i=0;i<n;++i) { const auto& list=l.step(p,p,20,1/30.,ground); answer(l,toy); if (i>n-9) for (const auto& b:list) seen.insert(b.kind); for (int f=0;f<6;++f) if (l.worn(0,f)) asked.insert(f+1); } return seen; };
        live(40); check(!asked.empty() && *asked.begin()>0 && *asked.rbegin()<=3,"a coat of winter is asked for in summer"); for (int i=0;i<3;++i) l.kind(0).forms[std::size_t(i)].beast=i+1; auto worn=live(40); check(!worn.empty() && *worn.begin()>=1 && *worn.rbegin()<=3,"in summer they are not dressed for summer");
        year=-1; worn=live(700); check(!worn.empty() && *worn.rbegin()<=3,"somebody has changed for a coat that is not here"); check(*asked.rbegin()>3,"the coat of winter is not asked for"); for (int i=3;i<6;++i) l.kind(0).forms[std::size_t(i)].beast=i+1; worn=live(40); check(!worn.empty() && *worn.begin()>3,"in winter they are not dressed for winter"); std::printf("%zu coats of summer, then %zu of winter\n",std::size_t(3),worn.size());
    }
    check(argc>2 || (fought>10 && calls>100),"hardly anybody fights or calls: "+std::to_string(fought)+", "+std::to_string(calls)); std::printf("%d kinds fought, %ld calls\n",fought,calls);
    std::printf("%d kinds found and followed, %d faults\n",seen,bad); return bad!=0;
}
