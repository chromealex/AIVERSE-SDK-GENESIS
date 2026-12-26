#pragma once
// The years of a people for src/Dwell.h: what their hands can make, what a field bears and what house they come to, out of their own story (src/Choice.h, src/Means.h). No ages. No renderer.
#include "Bestiary.h"
#include "Dwell.h"
#include "Means.h"
#include "ShelterSite.h"
#include "../planet/Sites.h"
#include "Mass.h"
#include <fstream>
#include <istream>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace genesis::world {
/// Prices of stuffs by what they have learnt, not by a table of ages. Limits as in cells::stuffs.
inline void dwellPrices(aiverse::genesis::shelter::Time& t, const aiverse::genesis::cells::Hands& h, const aiverse::genesis::nation::Ground& g, const aiverse::genesis::weigh::Purse& p) {
    using namespace aiverse::genesis; using shelter::Fabric; using shelter::kNone; for (int i=0;i<shelter::kFabrics;++i) { const auto& m=shelter::kFabric[i]; bool can=true; double hours=m.hours+(m.joule>0 ? m.joule/1e6*std::min(1.,t.fuelHours) : 0), late=0;
        switch (Fabric(i)) { case Fabric::Brush: can=h.plants; hours/=std::clamp(g.grow+.2,.25,1.); break; case Fabric::Pole: can=h.plants; hours=g.trees>.05 ? .12/std::min(1.,g.trees*3) : hours/std::clamp(g.grow+.2,.25,1.); break; case Fabric::Stone: can=h.stone; break; case Fabric::Ice: can=h.ice; break;
            case Fabric::Cast: can=h.heat>=5; late=h.heat-5; break; case Fabric::Grown: can=h.living>=3; late=h.living-3; break; case Fabric::Woven: can=h.spin>=2; late=h.spin-2; break; case Fabric::Film: can=h.spin>=5; late=h.spin-5; break; case Fabric::Iron: can=p.has(weigh::Stuff::Iron) && p.skill[std::size_t(weigh::Skill::Heat)]>=3; late=1; break; case Fabric::Glass: can=h.heat>=4; late=h.heat-4; break; case Fabric::Carbon: can=p.has(weigh::Stuff::Carbon) && p.skill[std::size_t(weigh::Skill::Spin)]>=6; late=1; break; default: break; }
        t.price[std::size_t(i)]=can ? hours*(*m.tech ? 1+3*dmath::exp(-1.2*late) : 1)*t.byHand(m.machine) : kNone; }
}
/// The same planet for a body of another make. What follows from weight and height does; the life they lead stays.
inline void dwellBody(ShelterSite& s, double kg, double heightM) { auto& f=s.folk; const double m=kg/66; f.massKg=kg; f.heightM=heightM; f.girth=std::sqrt(m/std::pow(heightM/1.72,3)); f.foodKgDay=1.7*std::pow(m,.75); f.loadKg=22*std::pow(m,.67)/f.gravity; f.lifeYears=68*std::pow(m,.18); f.grownYears=f.lifeYears*.235; f.walkMps=.45*std::sqrt(9.80665*f.gravity*.52*heightM); s.body=aiverse::genesis::shelter::body(f); s.work.ground.bodyKg=kg; }
struct DwellFolk { aiverse::genesis::dwell::People people; std::shared_ptr<const aiverse::genesis::means::People> own; double planted=1e9; };      // planted: the first year in which they stay in one place for as long as a house stands, five years
/// seed: of this people and its places, one for every teller of the planet (src/Own.h). to: the last year that will be asked for. charm: 0..1 of weigh::Purse for this people (src/Taste.h).
inline DwellFolk dwellFolk(const ShelterSite& s, bool hive=false, std::uint64_t seed=1, double to=3000) {
    using namespace aiverse::genesis; DwellFolk o; o.people.place=s.place; o.people.body=s.body; o.people.mores=taste::mores(s.folk,taste::kinOf(s.folk,s.place.rainMm,hive)); o.people.seed=seed; o.own=std::make_shared<const means::People>(shelterHome(s),seed,s.folk,to); o.people.births=.2/o.own->home.folk.grown; o.people.stand=grove::stand(s.treeM,s.treeApartM,s.place.gravity/9.81,s.woody); if (s.treeM<=0) o.people.stand.tallM=0; else if (s.place.footM>0) o.people.stand.girthM=s.place.footM; o.people.beasts=grove::hunters(aiverse::genesis::bestiary::make(s.life),s.body.kg);
    for (const auto& y:o.own->story.years) if (means::of(o.own->home,o.own->story,s.body,y.year).time.stay>=5) { o.planted=y.year; break; } return o;
}
/// The house of every year grows out of the one before, so years are to be asked in order. `s` and `f` have to outlive it.
inline aiverse::genesis::dwell::Lives dwellLives(const ShelterSite& s, const DwellFolk& f) {
    using namespace aiverse::genesis; const auto own=f.own; const auto parts=std::make_shared<shelter::Parts>(), hung=std::make_shared<shelter::Parts>();
    return [&s,&f,own,parts,hung](double year, double landHours) {
        const auto* home=&own->home; auto m=own->at(year); auto& t=m.time; const auto p=choice::purse(own->story,year,home->folk); dwellPrices(t,m.hands,home->ground,p); t.charm=taste::weight(f.people.mores); shelter::Asked ask; ask.landHours=landHours; const auto found=shelter::seek(s.place,s.body,t,*parts,ask,12,.02); *parts=found.parts;
        dwell::Life q; q.time=t; q.house=dwell::house(found.view,t.hand); q.house.net=found.sum.net; q.burns=m.hands.fire && !t.lamps && t.fuelHours<1e3 ? 5.25*s.body.watts : 0;
        // The best house that may hang in the air: nothing dug, nothing heavy.
        if (!f.people.mover.still) { auto air=t; for (auto k:{shelter::Fabric::Earth,shelter::Fabric::Stone,shelter::Fabric::Ice,shelter::Fabric::Cast}) air.price[std::size_t(k)]=shelter::kNone; air.digSoil=air.digRock=1e6; const auto up=shelter::seek(s.place,s.body,air,*hung,ask,12,.02); *hung=up.parts; q.hangs=!up.parts.nothing() && up.view.belowM<=0; if (q.hangs) { q.light=dwell::house(up.view,t.hand); q.light.net=std::min(up.sum.net,q.house.net); } }
        q.heat=s.body.fire ? p.skill[std::size_t(weigh::Skill::Heat)] : p.skill[std::size_t(weigh::Skill::Living)]*.5; const double fine=p.skill[std::size_t(weigh::Skill::Fine)], living=p.skill[std::size_t(weigh::Skill::Living)]; q.carry=1+1.5*std::max(0.,fine-1);
        // What a square metre of tended ground gives, W: between the steps of Choice.h (planted, bred), with the ground of a whole planet taken as a half of what is good.
        const double y=.002*dmath::exp(std::clamp(living-1,0.,3.)/3*dmath::log(15.))*std::max(.1,home->ground.grow); q.fieldM2=home->folk.foodW/y*(1-.7*m.gathered); return q; };
}
/// A house found cell by cell (src/Cells.h) and made a block of stuff (src/Mass.h), for a settlement to stand with: whose years it is, who sleeps in it and what it took.
struct DwellMass { std::string file; double year=0, heads=1, hours=0, wide=0, deep=0, high=0, below=0, x=0, y=0; int kind=0; };      // x, y: the middle of what is built or dug, from that of the block; kind: 0 a house, else a bit of dwell::Need
/// Lines of KIND YEAR HEADS HOURS FILE.mass. False: a file cannot be read, or nothing is built in it.
inline bool dwellMasses(std::istream& in, std::vector<DwellMass>& o) {
    DwellMass d; while (in>>d.kind>>d.year>>d.heads>>d.hours>>d.file) { std::ifstream f(d.file,std::ios::binary); const std::string all{std::istreambuf_iterator<char>(f),{}}; mass::Mass m; std::size_t at=0; if (!m.read(reinterpret_cast<const std::uint8_t*>(all.data()),all.size(),at)) return false;
        double x0=1e9, x1=-1e9, y0=1e9, y1=-1e9; d.high=d.below=0; for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) { const auto c=m.get(i,j,k); if (!c.laid && !(c.stuff==0 && c.fill && m.z(k)<0)) continue; x0=std::min(x0,m.x(i)); x1=std::max(x1,m.x(i)); y0=std::min(y0,m.y(j)); y1=std::max(y1,m.y(j)); d.high=std::max(d.high,m.z(k)); d.below=std::max(d.below,-m.z(k)); }
        if (x1<x0) return false; d.wide=x1-x0+m.cell; d.deep=y1-y0+m.cell; d.x=(x0+x1)/2; d.y=(y0+y1)/2; o.push_back(d); }
    return !o.empty(); }
/// The same people with these houses in place of those of src/Shelter.h: in every year the last one known by then, before the first the first.
inline aiverse::genesis::dwell::Lives dwellWith(aiverse::genesis::dwell::Lives life, const std::vector<DwellMass>& all) {
    return [life=std::move(life),&all](double year, double landHours) { auto q=life(year,landHours); int is=-1; for (std::size_t i=0;i<all.size();++i) if (!all[i].kind && (is<0 || (all[i].year<=year && all[i].year>=all[std::size_t(is)].year))) is=int(i); if (is<0) return q;
        const auto& m=all[std::size_t(is)]; auto& h=q.house; h.wide=m.wide; h.deep=m.deep; h.high=std::max(.4,m.high); h.heads=std::max(1.,m.heads); h.hours=m.hours; h.storeys=1; h.mass=is; h.wallHours=std::max(.5,m.hours/std::max(2*(m.wide+m.deep)*h.high,1.)); return q; }; }
/// A valley to try things in: a river with bends, a terrace, hills, a brook. seed: another one. Metres.
struct Valley { unsigned seed=1; double rough=1;
    double wave(int k) const { return 6.2831853*aiverse::genesis::taste::detail::chance(seed,std::uint64_t(k)); }
    double off(double x, double y) const { return y+95-55*std::sin(x/170+wave(1))-18*std::sin(x/61+wave(2)); }
    double brook(double x, double y) const { return x-60*std::cos(wave(3))-40*std::sin(y/95+wave(4)); }
    double high(double x, double y) const { const double d=std::fabs(off(x,y)), up=std::max(0.,d-14); double h=std::min(d,14.)*.1-1.4+3.2*(1-std::exp(-up/45))+rough*26*(1-std::exp(-up*up/9e4)); h+=rough*(2.4*std::sin(x/83+wave(5))*std::sin(y/71+wave(6))+1.1*std::sin(x/37+y/43+wave(7)))*std::min(1.,up/60); if (y>-95) { const double b=brook(x,y); h-=1.5*std::exp(-b*b/90)*std::min(1.,up/20); } return h; }
    double water(double x, double y) const { const double d=std::fabs(off(x,y)); double w=d<11 ? 2.2*(1-d*d/121)*(.55+.45*std::sin(x/130+wave(8)))+.05 : 0; if (off(x,y)>0 && std::fabs(brook(x,y))<2.6) w=std::max(w,.12); return w; }
    double wood(double x, double y) const { const double d=std::fabs(off(x,y)); return d<14 ? 0 : std::clamp(.55+.5*std::sin(x/97+wave(11))*std::sin(y/83+wave(12))+.25*std::sin(x/41+y/53+wave(13)),0.,1.); }      // groves and glades; how much wood there is at all is the planet's
    double good(double x, double y) const { const double d=std::fabs(off(x,y)); return d<12 ? 0 : std::clamp(.95*std::exp(-d/900)+.25*std::sin(x/310+wave(9))*std::sin(y/270+wave(10)),.08,1.); } };
/// The real ground of a planet about a direction: metres east and north of it, as nation::over() and the scene lay them. The surface has to outlive it.
struct Ground { const planet::Surface* s=nullptr; planet::Vec up, east, north;
    Ground(const planet::Surface& a, double latDeg, double lonDeg) : s(&a) { up=planet::Sites::frame(latDeg,lonDeg).up; east=planet::normalize(planet::cross({0,1,0},up)); north=planet::cross(up,east); }
    planet::Vec at(double x, double y) const { return planet::normalize(up*s->radius()+east*x+north*y); }
    /// n x n cells of c metres and the fields round them. Heights go eight at once; the ground does not change with the people, so one of these does for all years.
    aiverse::genesis::dwell::Land land(int n, double c) const {
        std::vector<double> high(std::size_t(n)*std::size_t(n)), wet(high.size()); const auto m=[&](int i) { return (i+.5-n*.5)*c; }; const double base=s->height(up,2); for (int i=0;i<n*n;i+=8) { std::array<planet::Vec,8> d; std::array<double,8> h{}; for (int k=0;k<8;++k) { const int q=std::min(i+k,n*n-1); d[std::size_t(k)]=at(m(q%n),m(q/n)); } s->heights(d,2,h); for (int k=0;k<8 && i+k<n*n;++k) { const auto I=std::size_t(i+k); high[I]=h[std::size_t(k)]-base; wet[I]=std::max(0.,s->water(d[std::size_t(k)],2)-h[std::size_t(k)]); } }
        const auto cell=[=](double x, double y) { const auto k=[=](double v) { return std::size_t(std::clamp(int(std::floor(v/c+n*.5)),0,n-1)); }; return k(y)*std::size_t(n)+k(x); }; return aiverse::genesis::dwell::land(n,c,[&](double x, double y) { return high[cell(x,y)]; },[&](double x, double y) { return wet[cell(x,y)]; },[this,half=n*c*.5](double x, double y) { return good(x,y,std::max(std::fabs(x),std::fabs(y))>half ? 80 : 20); },[this](double x, double y) { return wood(x,y); }); }
    /// Share of the ground under trees, as the planet has it on a grid of 20 m.
    double wood(double x, double y) const { good(x,y); return trees; }
    /// How good a field is there, 0..1: soil and what grows on it, warm enough, not steep, not under water. grid: metres between the points it is read at: far fields are wide, and one square of the map serves many of them.
    double good(double x, double y, double grid=20) const {
        const auto d=at(x,y); if (s->water(d,20)>s->height(d,20)) return 0; double a, b; const int face=planet::faceOf(d,a,b), level=std::clamp(int(std::floor(std::log2(s->radius()*planet::kPi/2/(grid*8)))),1,24); const double m=std::ldexp(1.,level); const auto cell=[&](double q) { return std::int32_t(std::clamp((q+1)/2*m,0.,m-1)); };
        const planet::Tile tile{face,level,cell(a),cell(b)}; if (const auto [i,fresh]=known.try_emplace({face,level,tile.x,tile.y});!fresh) { grows=i->second[0]; trees=i->second[1]; } else { constexpr int n=8, W=n+3; std::array<double,std::size_t(W*W)> h{}; std::array<planet::Cover,std::size_t(W*W)> c{}; s->fill(tile,n,h.data(),c.data()); double soil=0, tall=0; for (const auto& p:c) { soil+=std::max({int(p.soil),int(p.grass),int(p.trees)}); tall+=p.trees; } grows=soil/(255.*W*W); trees=tall/(255.*W*W); i->second={grows,trees}; }
        const double rise=[&] { const std::array<planet::Vec,8> by{at(x+20,y),at(x-20,y),at(x,y+20),at(x,y-20),d,d,d,d}; std::array<double,8> h{}; s->heights(by,20,h); return std::hypot(h[0]-h[1],h[2]-h[3])/40; }(); return grows*std::clamp(1.25-rise*4,.05,1.)*std::clamp((s->warmth(d)+4)/10,.05,1.); }
private: mutable std::map<std::array<std::int32_t,4>,std::array<double,2>> known; mutable double grows=0, trees=0; };
} // namespace genesis::world
