#pragma once
// The village of one visitor's people (src/Own.h) reckoned where they look at it: years go by a few at a time (src/Dwell.h), then what hangs or stands there is looked for kind by kind, the
// commonest first. What comes out is a file of Found.h in pieces, so that a page can put a house in as soon as it is found without reckoning anything again.
//
//   village::Village v(numbers,who,year);  if (v.begin(place)) { while (!v.step()) {} const auto plan=v.plan(); }
//   plan.head + (for every one of plan.plots: the plot, or v.house(kind,...) in its place) + plan.tail        is the file
#include "DwellAloft.h"
#include "DwellBody.h"
#include "Found.h"
#include "SpireShape.h"
#include "VillageLand.h"
#include <map>

namespace genesis::world::village {
inline constexpr double kPast=100, kSpan=50;      // years it has stood in the year asked for; years before and after that the file is good for: houses are asked for by the century (world.js)
/// One sort of house of a village: what decides how it is built. count: how many stand in the year asked for.
struct Kind { double on=0, posts=0, users=0, floor=0, wide=0, deep=0, from=0, thick=0, over=0, count=0; }; static_assert(sizeof(Kind)==80);      // doubles only: a page hands them on as they are
struct Plan { std::vector<std::uint8_t> head, tail; std::vector<std::vector<std::uint8_t>> plots; std::vector<Kind> kinds; int houses=0, aloft=0, none=0; };      // plots: one for a kind, then the stems they built, whole; none: common places, nobody has a block for them yet

class Village {
public:
    Village(const std::string& numbers, std::string_view who_, double year_) : site(shelterSite(planet::Json(numbers))), radius(planet::Json(numbers).number("radiusKm",6371)*1e3), who(who_), year(year_) {
        using namespace aiverse::genesis; if (!site.present) return; const auto whose=dwellWho(site,who); if (!whose.present || whose.sea) return; dwellBody(site,whose.kg,whose.heightM); const auto& m=whose.mover; if (m.still || site.treeM<=0 || !(m.flies() || m.grip>=.5)) return;      // who neither flies nor climbs well stays on the ground (docs/grove.md)
        folk=dwellFolk(site,false,own::seed(site.seed,who,own::Of::towns),year+kSpan+20); folk.people.mover=m; able=folk.planted<=year-10;
    }
    Village(const Village&)=delete; Village& operator=(const Village&)=delete;
    /// Whether these can live up in the trees at all and stay in one place by then.
    bool may() const { return able; }
    bool begin(Place p) {
        using namespace aiverse::genesis; if (!able || p.people<1 || p.people>kMost || p.land.wood.empty()) return false; place=std::move(p); groves(); folk.people.most=std::clamp(int(place.people*1.25),60,kMost); lives=dwellLives(site,folk);
        const double from=std::max(folk.planted,year-kPast); living=std::make_unique<dwell::Living>(place.land,folk.people,lives,from,year+kSpan,10,place.before>0 ? int(std::min(place.before,double(folk.people.most))) : 0); return true;
    }
    /// Ten years more; true when there is no more to tell.
    bool step() { return !living || !living->step(); }
    Plan plan() const {
        using namespace aiverse::genesis; Plan o; if (!living) return o; const auto& told=living->told; std::map<std::array<int,4>,int> known; std::vector<std::pair<int,std::vector<abode::Work>>> by; std::vector<Kind> kinds;
        for (const auto& a:told.sites) { if (a.to<=year-kSpan || a.from>=year+kSpan) continue; if (!a.home()) { ++o.none; continue; } const bool now=a.from<=year && a.to>year, up=a.floor>0; const double thick=dwellStem(told,a);
            const auto [i,fresh]=known.try_emplace(up ? std::array<int,4>{a.on,a.posts,int(std::lround(a.floor*2)),int(std::lround(thick*4))} : std::array<int,4>{-1,a.id%2,0,0},int(kinds.size())); if (fresh) { Kind k; k.on=a.on; k.posts=a.posts; k.users=a.users; k.floor=a.floor; k.wide=a.wide; k.deep=a.deep; k.from=a.from; k.thick=thick; k.over=a.stem<0 ? 0 : told.stems[std::size_t(a.stem)].form.high-a.floor; kinds.push_back(k); by.push_back({int(by.size()),{}}); }
            kinds[std::size_t(i->second)].count+=now; o.houses+=now; o.aloft+=now && up; by[std::size_t(i->second)].second.push_back({a.x,a.y,a.turn,a.from,a.to,0}); }
        std::stable_sort(by.begin(),by.end(),[&](const auto& a, const auto& b) { return kinds[std::size_t(a.first)].count>kinds[std::size_t(b.first)].count; });
        abode::Found f; for (auto& [k,works]:by) { for (auto& w:works) { w.mass=int(f.masses.size()); f.works.push_back(w); } o.kinds.push_back(kinds[std::size_t(k)]); f.masses.push_back(bare(std::max(kinds[std::size_t(k)].wide,kinds[std::size_t(k)].deep))); f.raised.emplace_back(); }
        for (const auto& t:told.stems) { if (t.to<=year-kSpan || t.from>=year+kSpan) continue; spire::Stand one; one.all={t.form}; f.works.push_back({t.x,t.y,0,t.from,t.to,int(f.masses.size())}); f.masses.push_back(bare(2*t.form.foot+1)); f.raised.push_back(spire::shape(one,{{0,0,t.form.high,{}}})); }
        const auto line=[](const auto& from) { std::vector<std::array<double,2>> l; for (const auto& p:from) l.push_back({p[0],p[1]}); return l; };
        for (const auto& w:told.ways) if (w.line.size()>1 && w.to>year-kSpan) { abode::Way q; q.width=w.width; q.grade=w.paved || w.bridge ? 2 : 0; q.built=w.from; q.gone=w.to; q.line=line(w.line); f.ways.push_back(std::move(q)); }
        for (const auto& r:told.rings) for (std::size_t i=0;i<r.dry.size();++i) if (r.to>year-kSpan) { abode::Fence q; q.height=r.high; q.built=r.from; q.gone=r.to; if (!i) q.gates=line(r.gates); q.line=line(r.dry[i]); f.walls.push_back(std::move(q)); }
        for (const auto& t:told.trunks) if (t.gone>year-kSpan) f.trunks.push_back({t.x,t.y,folk.people.stand.girthM,folk.people.stand.tallM,t.gone});
        middle(f); std::vector<std::uint8_t> all; f.write(all); std::size_t masses=0; for (std::size_t i=0;i<f.masses.size();++i) { std::vector<std::uint8_t> b; f.masses[i].write(b); if (!f.raised[i].empty()) f.raised[i].write(b); masses+=b.size(); o.plots.push_back(std::move(b)); }
        const std::size_t tail=(f.trunks.empty() ? 0 : 4+f.trunks.size()*5*sizeof(double))+(f.place.known() ? 24+4*f.works.size() : 0), head=all.size()-tail-masses; o.head.assign(all.begin(),all.begin()+std::ptrdiff_t(head)); o.tail.assign(all.end()-std::ptrdiff_t(tail),all.end()); return o;
    }
    /// Looks for a house of that sort, a few trials at a time.
    void seek(const Kind& k, int number, int trials) {
        using namespace aiverse::genesis; dwell::Site a; a.on=int(k.on); a.posts=int(k.posts); a.users=int(k.users); a.floor=k.floor; a.wide=k.wide; a.deep=k.deep; const auto luck=own::seed(site.seed,who,own::Of::houses)+std::uint64_t(number)+1; up.reset(); down.reset();
        if (k.floor>0) { up=std::make_unique<AloftLife>(site,folk,a,k.from,luck,trials,k.thick,k.over); return; }
        const auto m=folk.own->at(k.from); cells::Site c; c.place=site.place; c.body=site.body; c.time=m.time; c.light=site.work.ground.flux; c.eyes=site.folk.bigEyes*(site.folk.day ? 1 : 3); c.people=std::max(1,a.users); c.plotWide=a.wide+.6; c.plotDeep=a.deep+.6; const double cell=site.body.heightM/4.5; c.have=cells::stuffs(m.hands,cell,c.time.fuelHours,c.soil,c.place.rainMm); pieces::lay(c,m.hands,cell); down=std::make_unique<frames::Life>(c,m.hands,luck,trials); down_=luck;
    }
    bool seek(int n) { return up ? up->step(n) : down ? down->step(n) : true; }
    /// The best so far, as a mass and what is raised over it; empty where nothing stands.
    std::vector<std::uint8_t> house() const {
        using namespace aiverse::genesis; std::vector<std::uint8_t> o; if (up) { const auto h=up->house(); if (h.good) { h.ground.write(o); h.raised.write(o); } } else if (down && down->kept().verdict.net>0) { frames::dug(down->kept(),std::uint32_t(down_)).write(o); frames::raised(down->yard(),down->kept()).write(o); } return o;
    }
    double people() const { return living && !living->told.years.empty() ? living->told.years.back().people : 0; }
private:
    /// They settle where a year costs them least, which may be hundreds of metres from where the history has the town: whoever comes to look finds it in the middle of what stands.
    void middle(abode::Found& f) const {
        double x=0, y=0; int n=0; for (const auto& w:f.works) if (w.from<=year && w.to>year) { x+=w.x; y+=w.y; ++n; } if (!n) return; x/=n; y/=n; const auto off=[&](auto& p) { p.x-=x; p.y-=y; }; const auto line=[&](auto& l) { for (auto& p:l) { p[0]-=x; p[1]-=y; } };
        for (auto& w:f.works) off(w); for (auto& t:f.trunks) off(t); for (auto& w:f.ways) line(w.line); for (auto& w:f.walls) { line(w.line); line(w.gates); }
        const auto s=planet::Sites::frame(place.lat,place.lon); const auto east=planet::normalize(planet::cross({0,1,0},s.up)), up=planet::normalize(s.up*radius+east*x+planet::cross(s.up,east)*y); f.place.lat=planet::latitude(up); f.place.lon=planet::longitude(up);
    }
    /// The woods of the living planets are not planted yet (planet/Herbs.h, waits), and a ground without them says that no tree stands anywhere. The planet has them all the same: then so many as its numbers tell, in groves and glades.
    void groves() {
        auto& l=place.land; const double share=std::min(1.,site.place.trees*1.8); if (share<.05 || std::any_of(l.wood.begin(),l.wood.end(),[](float w) { return w>0; })) return; const Valley v{unsigned(site.seed^site.seed>>32)};
        const auto wave=[&](int k) { return v.wave(k); }; for (int y=0;y<l.n;++y) for (int x=0;x<l.n;++x) if (const auto i=std::size_t(l.at(x,y));l.wet[i]<=0) { const double e=l.m(x), n=l.m(y); l.wood[i]=float(share*std::clamp(.55+.5*std::sin(e/97+wave(11))*std::sin(n/83+wave(12))+.25*std::sin(e/41+n/53+wave(13)),0.,1.)*std::clamp(1.6-1.6*l.steep(int(i)),0.,1.)); }
    }
    static mass::Mass bare(double wide) { mass::Mass m; m.make(wide,-wide/2,-wide/2,0,1,1,1); return m; }
    ShelterSite site; double radius=6371e3; std::string who; double year=0; bool able=false; DwellFolk folk; Place place; aiverse::genesis::dwell::Lives lives; std::unique_ptr<aiverse::genesis::dwell::Living> living; std::unique_ptr<AloftLife> up; std::unique_ptr<aiverse::genesis::frames::Life> down; std::uint64_t down_=0;
};
} // namespace genesis::world::village
