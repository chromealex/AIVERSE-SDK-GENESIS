// The ship to another star (src/Farship.h): it is what the crossing says, nothing comes out of nowhere, and its form is whole.
#include "../src/Farship.h"
#include <cstdio>
using namespace aiverse::genesis; namespace sf=starflight;
static int bad=0; static void want(bool ok, const char* what, double got=0) { if (!ok) { ++bad; std::printf("not so: %s (%g)\n",what,got); } }

int main() {
    const farship::Folk folk; const sf::Road road{30*sf::kLy,3e5}; const sf::Engine flash{1,3e6,4.5e4,.03,1.3e11,.05,false}; const auto way=[&](sf::Kept k, double pace, double heads, sf::Stop stop, double speed) { return sf::attempt({},{},road,k,pace,heads,sf::Push::Tank,stop,speed,flash); };
    const auto asleep=way(sf::Kept::Bodies,.01,1e4,sf::Stop::Field,.02*sf::kC); const auto s=farship::design(asleep,road,folk); want(asleep.can && s.can,"sleepers can go");
    double parts=0; for (const auto& p:s.ship.parts) if (p.kind!=shipwright::Part::Radiator) parts+=p.mass; want(parts+s.fuel<s.start && parts+s.fuel>s.start*.9,"what is built and burnt is what leaves",(parts+s.fuel)/s.start); want(s.fuel>s.start*.5 && s.ring>0 && s.reach>1e5,"most of it is fuel, and a ring stops it",s.reach);
    want(s.ship.spin>0,"bodies that live through years on the way have weight",s.aged); want(farship::design(way(sf::Kept::Cells,0,0,sf::Stop::Field,.02*sf::kC),road,folk).ship.spin==0,"frozen cells need none");
    const auto twice=farship::design(way(sf::Kept::Bodies,.01,1e4,sf::Stop::Field,.025*sf::kC),road,folk); want(twice.can && twice.fuel>s.fuel && twice.reach<s.reach,"who goes faster burns more and stops on a smaller ring",twice.reach);
    sf::Crossing beam=asleep; beam.push=sf::Push::Beam; want(!farship::design(beam,road,folk).can,"a sheet in a beam is no hull");
    const auto f=farship::grow(s,folk,shipform::kSteel,1,3000); want(f.can,"a form is found"); if (!f.can) return 1; int halls=0, tanks=0, cages=0; double room=0; for (const auto& b:f.bodies) { halls+=b.kind==shipwright::Part::Home; cages+=b.kind==shipwright::Part::Truss; if (b.kind==shipwright::Part::Tank) { ++tanks; room+=shipform::detail::volume(b.r,b.half); } want(b.kind!=shipwright::Part::Home || b.turns,"the halls go round"); }
    want(halls>1 && tanks>0 && cages>0,"halls, tanks and engines are there",tanks); want(std::fabs(room*200/s.fuel-1)<.02,"the tanks hold the fuel",room*200/s.fuel); for (std::size_t i=0;i<f.bodies.size();++i) for (std::size_t j=i+1;j<f.bodies.size();++j) want(shipform::detail::gap(f.bodies[i],f.bodies[j])>0,"nothing touches",double(i));
    for (const auto& e:f.bodies) if (e.kind==shipwright::Part::Truss) for (const auto& b:f.bars) if (b.group==0) for (int i=0;i<=20;++i) { const auto p=b.a+(b.b-b.a)*(i/20.); const double back=e.at.z-e.half-e.r*2-p.z; want(back<=0 || std::hypot(p.x-e.at.x,p.y-e.at.y)>e.r*.5+back*.15,"no bar stands in a jet",back); }
    const auto again=farship::grow(s,folk,shipform::kSteel,1,3000); want(shipform::pack(again)==shipform::pack(f),"the same seed gives the same ship"); std::printf("%.0f m, %d tanks, %zu bars\n",shipform::around(f).r*2,tanks,f.bars.size()); std::puts(bad ? "not all is well" : "farship: all is well"); return bad!=0;
}
