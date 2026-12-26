#pragma once
// GENESIS, the tree of Evolution.h in the words of Soma.h, for Thought.h until Descent.h grows bodies of its own. That tree knows five ways of life and one size for each,
// so where a line sleeps, in the crowns or on the ground, is drawn here from its number: GIVEN(bridge), gone with this file. No crowns before there are woods: on the Earth 385 million years ago, 155 after the first beasts.
#include "Biome.h"
#include "Evolution.h"
#include "Minds.h"
#include "Thought.h"

namespace aiverse::genesis::thought {

inline Place place(const biome::Planet& planet, double airKg) {
    Place p; const auto& e=planet.env; const auto f=bodyplan::factors(e); const auto share=[](double a, double b, double v) { return detail::ramp(a,b,v); }; const double rain=double(e.rain_mm), T=double(e.temperature_C);
    p.G=std::max(.05,double(e.gravity_mg)/1000); p.airKg=airKg; p.oxygenBar=double(e.pressure_Pa)/1e5*double(e.oxygen_permille)/1000; p.warmC=T; p.light=double(f.sight)/1000; p.sea=double(e.ocean_permille)/1000;
    p.trees=share(300,2000,rain)*share(-6,10,T)*std::min(1.,double(f.productivity)/700); p.dry=share(900,200,rain); p.lean=std::clamp(.15+.55*p.dry+.35*share(4,14,double(f.temperature-f.winter)/1.)+.2*share(12,-5,T)+.004*std::fabs(double(planet.tiltTenths)/10-10),0.,1.); return p; }

/// ageGyr: of the planet; the animals of its tree fill the last 540 million years of ours, less on a younger one.
inline Tree tree(const biome::Planet& planet, const evolution::History& h, const Place& p, double ageGyr=4.6) {
    using namespace bodyplan; Tree t; t.seed=h.settings.seed; t.ageMy=540*std::clamp(ageGyr-3.6,.05,2.); const double my=t.ageMy/h.settings.epochs;
    std::vector<char> leads(h.lines.size()); for (std::size_t i=h.lines.size();i--;) { leads[i]|=h.lines[i].alive(); if (leads[i] && h.lines[i].parent>=0) leads[std::size_t(h.lines[i].parent)]=1; }      // the living and what led to them
    for (const auto& l:h.lines) { if (!leads[std::size_t(l.id)]) continue; const auto b=develop(l.niche,planet.env,l.form); Kind k; k.number=l.id; k.parent=l.parent; k.bornMy=l.born*my; k.alive=l.alive(); k.goneMy=k.alive ? -1 : l.died*my; k.mass=double(b.massMg)/1e6; k.life.warm=l.form.thermo==Thermo::endotherm; k.meat=l.niche==Niche::predator ? 1 : l.niche==Niche::flyer || l.niche==Niche::crawler ? .4 : .05; k.eyes=b.eyes;
        std::uint64_t z=(h.settings.seed^0x7e0ull)+0x9e3779b97f4a7c15ull*std::uint64_t(l.id+1); z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; const double luck=double((z^z>>31)>>11)*0x1p-53; const bool bone=l.form.skeleton==Skeleton::endo;
        const bool climbs=l.form.form==Form::gliding || (l.niche==Niche::grazer && l.form.form==Form::legged && l.form.legPairs>=2 && k.bornMy>.29*t.ageMy && luck<.6*p.trees);
        k.realm=l.niche==Niche::swimmer ? (l.form.form==Form::tentacled ? Realm::bed : Realm::open) : l.niche==Niche::flyer ? Realm::air : climbs ? Realm::crowns : Realm::ground; if (k.realm==Realm::crowns) k.mass=std::min(k.mass,45/std::max(.3,p.G)); if (climbs) k.meat=.15;
        const double long_=.45*std::cbrt(k.mass/1000)*1.6; if (l.form.form==Form::tentacled) for (int i=0;i<8;++i) k.limbs.push_back({i,i<4,long_*2,long_*2,0,1,true}); else if (l.niche!=Niche::swimmer && l.form.form!=Form::radial) { for (int i=0;i<2*l.form.legPairs;++i) k.limbs.push_back({i,true,long_,long_,0,bone ? 5 : 2,false}); if (l.niche==Niche::flyer) k.limbs.push_back({99,false,long_,long_,0,2,false}); } t.kinds.push_back(k); }
    return t; }

/// The tree of the bodies a planet chose (descent::tree of Flesh.h) with its years drawn to those that animals have had there: it counts tries, not years.
inline Tree aged(Tree t, double ageGyr=4.6) { const double all=540*std::clamp(ageGyr-3.6,.05,2.), by=t.ageMy>0 ? all/t.ageMy : 1; t.ageMy=all; for (auto& k:t.kinds) { k.bornMy*=by; if (k.goneMy>=0) k.goneMy*=by; } return t; }

/// Who came to think here, in the words the bodies are built from: like us (Upright.h) or not (Minds.h). alike and life for the one, forebear for the other.
struct Descent { Mind mind; Place place; double massKg=0; bool alike=false; upright::Life life; minds::Forebear forebear; };
/// The tree belongs to the planet, so all who visit it meet the kin of one branch.
inline Descent descent(const biome::Planet& planet, std::uint64_t seed, double airKg, double ageGyr) {
    using namespace bodyplan; Descent o; evolution::Settings s; s.seed=seed; const auto h=evolution::run(planet.env,s); o.place=place(planet,airKg); const auto t=tree(planet,h,o.place,ageGyr); o.mind=find(t,o.place); if (!o.mind.present) return o;
    const auto& k=t.kinds[std::size_t(o.mind.kind)]; const auto& line=h.lines[std::size_t(k.number)]; const auto& f=line.form; const bool bone=f.skeleton==Skeleton::endo; o.massKg=k.mass; double crowns=0, total=0, air=0; for (std::size_t i=0;i<o.mind.line.size();++i) { const auto& q=t.kinds[std::size_t(o.mind.line[i])]; const double to=i+1<o.mind.line.size() ? t.kinds[std::size_t(o.mind.line[i+1])].bornMy : t.ageMy, my=std::max(0.,to-q.bornMy)*std::exp(-(t.ageMy-to)/60); total+=my; if (q.realm==Realm::crowns) crowns+=my; if (q.realm==Realm::air) air+=my; }      // what the forebears did last is seen best
    o.alike=bone && f.legPairs==2 && (k.realm==Realm::ground || k.realm==Realm::crowns) && f.form!=Form::limbless; auto& l=o.life; l.climb=total>0 ? crowns/total : 0; l.run=k.realm==Realm::ground ? 1 : .2; if (k.realm==Realm::crowns) l.climb=1; l.dig=f.form==Form::burrowing ? .8 : 0; l.hunt=k.meat>.6 ? 1 : 0; const double top=std::max({l.run,l.climb,l.dig}); l.run/=top; l.climb/=top; l.dig/=top;
    using K=minds::Forebear; auto& b=o.forebear; b.legs=std::max(1,f.legPairs); b.eyes=std::max(1,k.eyes); b.hard=!bone; enum { Sea, Ring, Herd, Hard, Crawl, Wing }; b.way=k.realm==Realm::bed || k.realm==Realm::open ? Sea : k.realm==Realm::air ? Wing : f.form==Form::radial ? Ring : f.form==Form::limbless ? Crawl : bone ? Herd : Hard; b.kind=b.way==Wing ? K::flyer : b.way==Ring ? K::radial : b.way==Crawl ? K::serpent : K::walker; return o; }

} // namespace aiverse::genesis::thought
