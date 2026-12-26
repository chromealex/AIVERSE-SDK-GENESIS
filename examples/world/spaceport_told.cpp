// Where the peoples of a list start for space, with what, and how large their ships are in each age: out of their history (src/Nation.h), the stuffs of
// their planet (src/Craftwork.h) and the ways up that these allow (src/Ascent.h). Reads the numbers of one planet, prints one line of JSON, nothing for
// a planet without a people that flies. tools/world/spaceports.py asks it for every planet of examples/site/alien/systems.json and writes `spaceport` there.
//   world_spaceport_told MOONS NAME < numbers.json      NAME: of ChoicePeople.h, then its ship has the engines of its own story; without one those of today
#include "../../src/Fit.h"
#include "../../src/Outpost.h"
#include "../../src/Shipform.h"
#include "../../src/Upways.h"
#include "../../src/Vessel.h"
#include "../planet/Imagine.h"
#include "ChoicePeople.h"
#include "NationLand.h"
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <iterator>
namespace gp=genesis::planet; namespace gn=aiverse::genesis::nation; namespace ga=aiverse::genesis::ascent; namespace gv=aiverse::genesis::vessel;

/// Ground for a road that throws a rocket: `lengthM` of it along a line, its middle at `at`, thrown towards where the planet turns, not far from where they start now. steep: evenly up a mountain, the higher the better; else as level as there is.
struct Line { gp::Vec at; double turn=90, high=0, tilt=0, rough=0; bool found=false; };
static Line line(const gn::Land& land, gp::Vec home, double lengthM, bool steep) {
    const auto high=[&](gp::Vec d, double step) { return land.high({d.x,d.y,d.z},step); }; const auto wet=[&](gp::Vec d) { return land.water({d.x,d.y,d.z},150)>high(d,150)-2; }; std::vector<std::pair<double,gp::Vec>> places; constexpr int n=60000; const double reach=steep ? 4e6 : 2e6;
    for (int i=0;i<n;++i) { const double y=1-2*(i+.5)/n, a=i*2.399963229728653, q=std::sqrt(1-y*y); const gp::Vec d{q*std::cos(a),y,q*std::sin(a)}; const double far=std::acos(std::clamp(gp::dot(d,home),-1.,1.))*land.radius; if (std::fabs(y)>.5 || far>reach) continue; double worth=high(d,150)-far*5e-4; if (!steep) { const gp::Vec e=gp::normalize(gp::cross({0,1,0},d)), o=gp::cross(d,e); double most=0; for (int k=0;k<8;++k) most=std::max(most,std::fabs(high(gp::normalize(d+e*(1200/land.radius*std::cos(k*.7854))+o*(1200/land.radius*std::sin(k*.7854))),150)-high(d,150))); worth=-most-far*2e-6; } places.push_back({worth,d}); }
    const std::size_t kept=std::min<std::size_t>(400,places.size()); std::partial_sort(places.begin(),places.begin()+std::ptrdiff_t(kept),places.end(),[](const auto& a, const auto& b) { return a.first>b.first; }); places.resize(kept);
    Line best; double most=-1e30; for (const auto& [_,top]:places) for (int k=0;k<(steep ? 60 : 12);++k) for (int turn=40;turn<=140;turn+=10) {
        const gp::Vec east=gp::normalize(gp::cross({0,1,0},top)), north=gp::cross(top,east); const double b=k*2.399963229728653, out=(steep ? 9e3 : 2e3)*std::sqrt((k+.5)/60.)/land.radius; const gp::Vec at=gp::normalize(top+east*(out*std::cos(b))+north*(out*std::sin(b))); const gp::Vec e=gp::normalize(gp::cross({0,1,0},at)), o=gp::cross(at,e), way=e*std::sin(turn*gp::kPi/180)+o*std::cos(turn*gp::kPi/180);
        const auto on=[&](double x) { return gp::normalize(at+way*(x/land.radius)); }; const double h0=high(on(-lengthM/2),150), h1=high(on(lengthM/2),150), rise=(h1-h0)/lengthM; if (steep ? rise<.12 : std::fabs(rise)>.02) continue; const double good=steep ? (h0+h1)/2+3000*std::min(rise,.5) : 0, dear=steep ? 10 : 1; if (good<=most) continue; double rough=0; for (int j:{8,4,12,2,6,10,14,1,3,5,7,9,11,13,15}) { rough=std::max(rough,std::fabs(high(on(lengthM*(j/16.-.5)),40)-(h0+(h1-h0)*j/16))); if (rough>60 || good-dear*rough<=most) { rough=1e9; break; } } if (rough>1e8) continue;
        if (high(on(lengthM/2+2500),150)>h1+(steep ? 400 : 60) || wet(at) || wet(on(-lengthM/2)) || wet(on(lengthM/2))) continue; const double worth=good-dear*rough;
        if (worth>most) { most=worth; best={at,double(turn),(h0+h1)/2,std::atan(rise),rough,true}; } }
    return best;
}

static std::string told(const std::string& body, int moons, const std::string& name) {
    const auto p=genesis::world::peopled(body,moons); if (!p.history.any) return {}; const gp::Json n(body); const auto now=gn::at(p.history,0); const auto& s=now.space; if (s.firstLaunch>=gn::kNever) return {};
    auto d=genesis::world::vec(s.pad); const auto m=gn::means(p.history.work,gn::Era::Leap); const ga::World w{n.number("gravityG",1)*9.81,n.number("radiusKm",6371)*1000,n.number("pressurePa",101325),n.number("surfaceC",15)+273.15,n.number("air.molarMg",28960)/1e6,n.number("dayHours",24)*3600};
    ga::Means a; a.fibre={m.fibrePa,m.fibreDensity,1.5}; a.metal=std::min(1.,m.ironTonsYear/1e7); a.film=m.filmGramsM2/1000; a.power=m.placeW; // One craft of each way is built for so much (LiftForm.h); a rocket carries what its people have to carry.
    double load=0; ga::Ascent up; for (auto [way,tonnes]:{std::pair{ga::Way::Thread,200.},{ga::Way::River,60.},{ga::Way::Beam,30.}}) if (up=ga::choose(w,a,tonnes*1000);up.can && up.way==way) { load=tonnes; break; } if (!load) load=std::max(s.cargoTonnes,7.);
    // A people whose whole story is known goes up the way it came to itself (src/Upways.h): something holds and drives the rocket at first, a thrown gas gives the rest.
    namespace gc=aiverse::genesis::choice; namespace gu=aiverse::genesis::upways; std::string road; double turn=0; for (const auto& who:genesis::world::people::peoples()) if (who.name==name) {
        const auto life=aiverse::genesis::phenomena::with(who.home,who.seed); const auto story=gc::live(life,-10000,12000); int own=0; for (const auto& c:story.choices) if (c.what.kind==gc::Kind::Rise && !c.learnt) { own=c.what.own; break; } aiverse::genesis::weigh::Purse able; able.year=2000; able.people=1e9; able.watts=3000; able.hand=15; able.spare=14; able.jouleWork=2e-10; able.skill.fill(9); for (int i=0;i<aiverse::genesis::weigh::kStuffs;++i) able.kg[std::size_t(i)]=aiverse::genesis::weigh::kMatter[i].work;
        for (const auto& q:gu::roads(life,who.seed,able)) if (own && int(q.way.option.id)==own && (q.hold==gu::Hold::Nothing || q.hold==gu::Hold::Slope || q.hold==gu::Hold::Wing) && q.gives>=1 && q.gives<=5) {
            double high=q.handM, tilt=q.hold==gu::Hold::Wing ? .05 : 0; if (q.hold!=gu::Hold::Nothing) { const auto on=line(p.land,d,q.hold==gu::Hold::Slope ? q.lengthM : 2600,q.hold==gu::Hold::Slope); if (!on.found) break; d=on.at; turn=on.turn; if (std::getenv("TELL")) std::fprintf(stderr,"%s: a road at %.0f m, %.3f up, %.1f m rough\n",name.c_str(),on.high,on.tilt,on.rough); if (q.hold==gu::Hold::Slope) { high=on.high; tilt=on.tilt; } } load=gu::detail::worldOf(life,who.seed).load/1000; up={}; up.can=true; up.load=load*1000; up.orbit=aiverse::genesis::rocketry::orbitHeight(w);
            char n[200]; std::snprintf(n,sizeof n,",\"road\":{\"hold\":%d,\"run\":%d,\"gives\":%d,\"high\":%.0f,\"speed\":%.0f,\"tilt\":%.3f,\"length\":%.0f,\"stuff\":%d}",int(q.hold),int(q.run),q.gives,q.hold==gu::Hold::Nothing ? 0. : high,q.handV,tilt,q.lengthM,int(q.stuff)); road=n; } }
    // The years of its ships: the first start, the station, the landing, the first way to another planet, a fleet, its city round the planet at its height, the way to a star.
    const double city=p.history.since[int(gn::Era::Whole)], year[gv::kSteps]{s.firstLaunch,s.station,s.firstLanding,s.shipsFrom,s.shipsFrom+350,city+1000,city+1500}; std::string years, watts; for (int i=0;i<gv::kSteps;++i) { char b[64]; const bool ever=year[i]<gn::kNever/2; const double e=ever ? gn::at(p.history,year[i]).population*gn::watts(p.history,year[i]) : 0; std::snprintf(b,sizeof b,"%s%.0f",i ? "," : "",ever ? year[i] : 1e6); years+=b; std::snprintf(b,sizeof b,"%s%.3g",i ? "," : "",e); watts+=b; }
    // The ship that goes to other planets, worked out for the year of the first: sixty of them there and back and two hundred tonnes to stay.
    namespace gs=aiverse::genesis::shipwright; std::string ship; int engine=0; if (year[3]<gn::kNever/2 && up.can) {
        const auto then=gn::means(p.history.work,gn::Era::Ships); const auto& folk=p.history.folk; const int craft=int(now.ways.craft); gs::Yard y; y.home=w; y.up=up; y.folk={folk.massKg,folk.heightM,w.gravity,w.pressure,gn::watts(p.history,year[3])};
        y.stuffs={{then.fibrePa,then.fibreDensity,1.5},then.iron && then.copper,craft==1,then.rocketFuel,then.filmGramsM2/1000,then.smeltK>0 ? std::min(then.smeltK,2800.) : 2400,craft==0 ? 900. : craft==2 ? 800. : 420.,then.placeW};
        y.engines=gs::today(y.stuffs.hot,y.stuffs.film,p.history.work.has("fusion",gn::Era::Ships)); for (const auto& who:genesis::world::people::peoples()) if (who.name==name) { namespace gt=aiverse::genesis::thrust; const auto life=aiverse::genesis::phenomena::with(who.home,who.seed); const auto story=gc::live(life,-10000,12000); const double when=aiverse::genesis::fit::leaves(story,gc::Room::Wheels); if (when<1e9) y.engines=aiverse::genesis::fit::planets(gt::engines(life,story,when,who.seed)); }
        namespace gf=aiverse::genesis::shipform; const auto numbers=[](const char* key, const std::vector<double>& v) { std::string o=std::string(",\"")+key+"\":["; char n[32]; for (std::size_t i=0;i<v.size();++i) { std::snprintf(n,sizeof n,"%s%.4g",i ? "," : "",std::fabs(v[i])<1e-3 ? 0. : v[i]); o+=n; } return o+"]"; };
        // The form of each is grown for its folk, its air and what its frame is made of (src/Shipform.h).
        const auto form=[&](const gs::Ship& s, std::uint64_t seed) { gf::Need n; n.ship=s; n.of=craft==1 ? gf::kWood : y.stuffs.steel ? gf::kSteel : gf::woven(then.fibrePa,then.fibreDensity); n.prop=gs::held(y.stuffs); n.tall=folk.heightM; n.air=std::max(.5*w.pressure,3e4); n.shieldDense=y.stuffs.steel ? 2600 : 1050; return gf::pack(gf::grow(n,seed,9000)); };
        if (const auto s=gs::design(y,{}); s.can) { char n[48]; std::snprintf(n,sizeof n,",\"tall\":%.2f,\"ship\":[",folk.heightM); ship=n; bool first=true; engine=y.engines[std::size_t(s.is.engine)].id; if (std::getenv("TELL")) for (std::size_t i=0;i<s.drives.size();++i) std::fprintf(stderr,"%s %s: x%.2f %s engine %d\n",name.c_str(),gs::kDrives[i],s.drives[i].times,s.drives[i].why,s.drives[i].can ? y.engines[std::size_t(s.drives[i].is.engine)].id : 0); for (double q:gs::pack(s)) { std::snprintf(n,sizeof n,"%s%.5g",first ? "" : ",",q); ship+=n; first=false; } ship+="]"+numbers("form",form(s,1));
            // The one that goes to the nearest moon and back: half as many folk, a way of days.
            gs::Errand near; near.folk=30; near.cargo=3e5; near.way=5e8; near.stay=20*gs::kDay; near.there={1.,1e6,0,250,.029,9e4}; if (const auto m=gs::design(y,near); m.can) { if (std::getenv("TELL")) std::fprintf(stderr,"%s to a moon: %s, engine %d, %.0f days, %.0f t\n",name.c_str(),gs::kDrives[std::size_t(m.is.drive)],y.engines[std::size_t(m.is.engine)].id,m.is.days,m.wet/1000); ship+=",\"flights\":"+std::to_string(int(std::ceil(m.wet/1000/load)))+numbers("near",form(m,2)); }
            // Where those live who put the ships together (src/Outpost.h): a start every five days brings what they work on.
            namespace go=aiverse::genesis::outpost; go::Duty duty; duty.lot=load*1000; duty.yearly=duty.lot*73; duty.flux=gp::Json(body).number("star.fluxEarth",1)*1361;
            if (const auto h=go::design(y,duty); h.can) { char b[200]; std::snprintf(b,sizeof b,",\"house\":{\"folk\":%d,\"stay\":%.0f,\"weight\":%d,\"hull\":%d,\"closed\":%.2g,\"tonnes\":%.4g,\"spin\":%.3g}",h.folk,h.stay,int(h.is.weight),int(h.is.hull),h.is.closed,h.wet/1000,h.spin); ship+=b+numbers("home",form(h,3));
                const auto of=craft==1 ? gf::kWood : y.stuffs.steel ? gf::kSteel : gf::woven(then.fibrePa,then.fibreDensity); for (const auto task:{go::Task::Watch,go::Task::Relay}) { const auto e=go::craft(y,task,duty.flux,aiverse::genesis::rocketry::orbitHeight(w)); if (std::getenv("TELL")) std::fprintf(stderr,"%s at home in orbit: a craft of %.0f kg, %.2f m wide, %.0f W, %.1f m2\n",name.c_str(),e.mass,e.wide,e.watts,e.sheet); ship+=numbers(task==go::Task::Watch ? "watch" : "relay",gf::pack(go::grow(y,e,of,4))); }
                if (std::getenv("TELL")) for (int i=0;i<3;++i) std::fprintf(stderr,"%s at home in orbit: weight %s x%.2f %s, hull %s x%.2f %s, garden x%.2f\n",name.c_str(),gs::kWeights[std::size_t(i)],h.weights[std::size_t(i)].times,h.weights[std::size_t(i)].why,gs::kHulls[std::size_t(i)],h.hulls[std::size_t(i)].times,h.hulls[std::size_t(i)].why,h.gardens[std::size_t(i)]); } }
    }
    char b[1100]; std::snprintf(b,sizeof b,"{\"lat\":%.4f,\"lon\":%.4f,\"tonnes\":%.3g,\"craft\":%d,\"way\":%d,\"stuffs\":{\"fibrePa\":%.3g,\"fibreDensity\":%.0f,\"metal\":%.2g,\"film\":%.3g,\"power\":%.2g},\"years\":[%s],\"watts\":[%s]",gp::latitude(d),gp::longitude(d),load,int(now.ways.craft),up.can ? int(up.way) : 0,a.fibre.strong,a.fibre.dense,a.metal,a.film,a.power,years.c_str(),watts.c_str()); return b+(turn>0 ? ",\"turn\":"+std::to_string(int(turn)) : "")+road+ship+(engine>0 ? ",\"engine\":"+std::to_string(engine) : "")+"}";
}
int main(int argc, char** argv) {
    const std::string body{std::istreambuf_iterator<char>(std::cin),{}}, line=told(body,argc>1 ? std::atoi(argv[1]) : 0,argc>2 ? argv[2] : ""); if (!line.empty()) std::puts(line.c_str()); return 0;
}
