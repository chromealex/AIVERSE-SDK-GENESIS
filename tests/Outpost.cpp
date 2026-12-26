// A home in orbit and the craft without folk (src/Outpost.h): what is chosen costs least, what cannot be says why, and the forms hold together.
#include "../src/Outpost.h"
#include <cstdio>

using namespace aiverse::genesis; namespace sw=shipwright; namespace so=outpost; namespace sf=shipform;
static int bad=0;
static void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("not so: %s\n",what); } }

static sw::Yard yard(bool steel, double kg, double weight) {
    sw::Yard y; y.folk.kg=kg; y.folk.weight=weight; y.stuffs={{steel ? 2.4e9 : 1.2e9,steel ? 1800. : 1300.,1.5},steel,!steel,true,.02,steel ? 2800. : 1200.,steel ? 2600. : 900.,1e9}; return y;
}

int main() {
    for (const bool steel:{true,false}) {
        const auto y=yard(steel,steel ? 40 : 90,steel ? 7 : 5); so::Duty d; const auto s=so::design(y,d); check(s.can,"a home in orbit can be made"); if (!s.can) continue;
        std::printf("%s: %d folk for %.0f days, weight %s, garden %.2f, %.0f t, %.0f kW, %.1f person-years of force a year\n",steel ? "steel" : "grown",s.folk,s.stay,sw::kWeights[std::size_t(int(s.is.weight))],s.is.closed,s.wet/1000,s.power/1000,s.yearly/sw::joules(y.folk,1));
        for (const auto& r:s.weights) check(r.can ? r.times>=1-1e-9 : r.why[0]!=0,"no other way of giving weight is cheaper, and one that cannot be says why"); check(s.hulls[steel ? 2 : 0].can==false,"nobody builds of what he has not"); check(s.dose<=.46,"nobody takes too many rays");
        auto more=d; more.yearly*=5; check(so::design(y,more).folk>s.folk,"more to be put together wants more hands"); if (s.is.weight!=sw::Weight::None) check(std::fabs(.314*.314*s.spin-.4*y.folk.weight)<.01,"the floor gives the weight it was made for");
        const auto of=steel ? sf::kSteel : sf::kWood; sf::Need n; n.ship=s; n.of=of; n.prop=sw::held(y.stuffs); n.tall=steel ? 1.4 : 2.1; const auto f=sf::grow(n,3,3000); check(f.can,"it has a form"); bool round=false, still=false; for (const auto& b:f.bodies) (b.turns ? round : still)=true; check(still && round==(s.spin>0),"its rooms go round and what drinks light stays still");
        for (std::size_t i=0;i<f.bodies.size();++i) for (std::size_t j=0;j<i;++j) check(sf::detail::gap(f.bodies[i],f.bodies[j])>-.01,"no part of it goes through another");
        for (const auto task:{so::Task::Watch,so::Task::Relay}) { const auto c=so::craft(y,task); check(c.mass>40 && c.mass<900 && c.wide>.2 && c.wide<6,"a craft without folk is of a size that one start brings up"); const auto g=so::grow(y,c,of,2,3000), again=so::grow(y,c,of,2,3000); check(g.can && sf::pack(g)==sf::pack(again),"the same numbers give the same craft");
            const sf::Body* eye=nullptr; for (const auto& b:g.bodies) if (b.kind==sw::Part::Barrel || b.kind==sw::Part::Coil) eye=&b; check(eye && std::fabs(eye->r*2-c.wide)<1e-6,"its eye is as wide as was asked"); if (eye) for (const auto& b:g.bodies) if (&b!=eye) check(b.at.z+b.half+b.r>eye->at.z-eye->half || std::hypot(b.at.x-eye->at.x,b.at.y-eye->at.y)>eye->r*.5,"nothing stands before its eye");
            std::printf("  %s: %.0f kg, %.2f m wide, %.0f W, %.1f m2 of cells, %d bars, reaches %.1f m\n",task==so::Task::Watch ? "watch" : "relay",c.mass,c.wide,c.watts,c.sheet,int(g.bars.size()),sf::span(g)); }
    }
    const auto y=yard(true,65,9.8); check(so::craft(y,so::Task::Watch,1361,1e6).wide>so::craft(y,so::Task::Watch,1361,4e5).wide,"from higher up a wider eye is needed"); check(so::craft(y,so::Task::Relay,400).wide>so::craft(y,so::Task::Relay,1361).wide,"under a dim star a wide ear is cheaper than more force");
    if (!bad) std::puts("outpost: all is well"); return bad ? 1 : 0;
}
