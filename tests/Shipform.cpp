// The forms of ships (src/Shipform.h): nothing touches, nothing hangs loose, the balance is kept, and what a stuff bears shows in the frame.
#include "../src/Shipform.h"
#include <cstdio>

using namespace aiverse::genesis; namespace sw=shipwright; namespace sf=shipform;
static int bad=0;
static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("not so: %s\n",what); } }

static sf::Need need(const sf::Matter& of, bool steel, const sw::Errand& errand) {
    sw::Yard y; y.stuffs={{steel ? 2.4e9 : 1.2e9,steel ? 1800. : 1300.,1.5},steel,!steel,true,.02,steel ? 2800. : 1200.,steel ? 2600. : 900.,1e9}; y.engines=sw::today(y.stuffs.hot,y.stuffs.film,false);
    sf::Need n; n.ship=sw::design(y,errand); n.of=of; n.prop=sw::held(y.stuffs); return n;
}
/// How many of the parts do not hang on the rest by bars. What turns goes round a hub, so it may be a whole by itself.
/// Whether every corner of the sheets is joined to the pin through their bars and the hub.
static bool held(const sf::Form& f) {
    std::vector<sf::Bar> bars=sf::hub(f); if (f.sheets.empty()) return true; if (bars.empty()) return false; for (const auto& b:f.bars) if (b.group==2) bars.push_back(b);
    std::vector<sf::V> met{bars[0].a}; std::vector<bool> used(bars.size()); const auto near=[&](const sf::V& p) { for (const auto& q:met) if (sf::length(p-q)<.06) return true; return false; };
    for (bool more=true;more;) { more=false; for (std::size_t i=0;i<bars.size();++i) if (!used[i]) { const bool a=near(bars[i].a), b=near(bars[i].b); if (!a && !b) continue; if (!a) met.push_back(bars[i].a); if (!b) met.push_back(bars[i].b); used[i]=more=true; } }
    for (const auto& s:f.sheets) for (const auto& p:s.rim) if (!near(p)) return false; return true;
}
static int loose(const sf::Form& f) {
    std::vector<std::vector<sf::V>> parts; for (const auto& b:f.bodies) parts.push_back(sf::detail::holds(b)); for (const auto& s:f.fins) parts.push_back(sf::detail::holds(s)); const auto of=sf::detail::clusters(f.bodies,parts,f.bars); int first[2]{-1,-1}, n=0;
    for (std::size_t i=0;i<of.size();++i) { auto& c=first[i<f.bodies.size() && f.bodies[i].turns]; if (c<0) c=of[i]; n+=of[i]!=c; } return n;
}

int main(int argc, char** argv) {
    if (argc>1) { for (int i=1;i<argc;++i) { std::vector<double> row; if (auto* in=std::fopen(argv[i],"r")) { double x; while (std::fscanf(in,"%lf",&x)==1) row.push_back(x); std::fclose(in); } if (!row.empty()) row.erase(row.begin()); const auto f=sf::unpack(row); std::printf("%s: %d bodies, %d fins, %d sheets, %d bars, loose %d\n",argv[i],int(f.bodies.size()),int(f.fins.size()),int(f.sheets.size()),int(f.bars.size()),loose(f)); } return 0; }
    sw::Errand near; near.folk=30; near.cargo=3e5; near.way=5e8; near.stay=20*sw::kDay; near.there={1.,1e6,0,250,.029,9e4};
    double thick[2]{}; int k=0; for (const bool steel:{true,false}) {
        const auto n=need(steel ? sf::kSteel : sf::kWood,steel,near); check(n.ship.can,"a ship to the moon can be made"); const auto f=sf::grow(n,3,3000), again=sf::grow(n,3,3000);
        check(f.can,"a form is found"); check(sf::pack(f)==sf::pack(again),"the same seed gives the same form"); check(sf::pack(sf::unpack(sf::pack(f)))==sf::pack(f),"what is written reads back");
        for (std::size_t a=0;a<f.bodies.size();++a) for (std::size_t b=a+1;b<f.bodies.size();++b) if (sf::detail::gap(f.bodies[a],f.bodies[b])<-1e-6) check(false,"no two bodies stand in one another");
        check(loose(f)==0,"every part hangs on the frame"); check(held(f),"the wings hang on their pin"); double r=0, l=0; for (const auto& b:f.bars) if (b.pressed && b.group!=3) { r+=b.r*sf::length(b.b-b.a); l+=sf::length(b.b-b.a); } thick[k++]=l>0 ? r/l : 0; std::printf("%s: %d bodies, %d bars, %.0f t of frame and wing\n",steel ? "steel" : "wood",int(f.bodies.size()),int(f.bars.size()),(f.bill.frame+f.bill.wing)/1000);
    }
    check(thick[1]>thick[0]*1.05,"wood has to be thicker than steel"); if (!bad) std::puts("all is well"); return bad ? 1 : 0;
}
