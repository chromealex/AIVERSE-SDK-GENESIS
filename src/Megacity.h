#pragma once
// What a people of src/Nation.h has built by a year beyond streets and houses: how high and deep its towns reach, their tiers, rings and threads over the air,
// where the force comes from, how the climate is held and how much of it all shines at night. The whole planet as one machine, from the first launch to the end
// of the years counted. Every craft does it its own way. Numbers only: examples/world/CityShell.h draws them from orbit, the houses close by.
#include "Nation.h"

namespace aiverse::genesis::nation {

/// One level of the city, metres over the ground (below it: less than 0). share: of the built land it covers; shine: of the light of the night it gives off.
struct Tier { double low=0, high=0, share=0, shine=0; Said what{"",""}; };
/// A ring round the whole planet. It holds itself up: something runs in it faster than an orbit asks, or it hangs in the orbit of one day. Tethers lead down.
struct Ring {
    double since=kNever, overKm=0, wideKm=0, tilt=0, node=0, built=0;           // over the ground; tilt to the equator and node: radians; built: 0..1 of its round
    int tethers=0, docks=0; double turnHours=0;                                 // docks: ships that can lie there; turnHours: one round of what stands on it, over the ground, 0: it stands over one place
};
/// Shares of all the force they use, 1 together.
struct Sources { double ground=0, depths=0, sky=0; };
struct Megacity {
    double year=0, grown=0;                         // grown: 0..1 of what it can ever become
    double topM=0, deepM=0;                         // the highest works and the deepest
    double reachKm=0;                               // from the middle of an old town to its edge, all it has grown together with counted in; from Era::Whole on Nation dense() tells it
    std::vector<Tier> tiers; std::vector<Ring> rings; Sources from;
    double nightWm2=0, corridors=0;                 // light that leaves a square metre of the built land at night; 0..1 of the ways between the towns that are built along
    double movers=0, moversKmh=0, shipsPerDay=0;    // on their way at one time in between the tiers; how fast; ships to and from the rings
    double veil=0, steadyK=0, clouds=1;             // share of the star's light held back; how much of the swing of the weather they take away, kelvins; share of the clouds that are left over the city
};

namespace detail {
struct Built { double topM, deepM; Said tiers[7]; };
// GIVEN(planet-city): height, depth and tiers of the city of each craft; to come out of the strength of stuffs, heat and carrying.
/// From the deepest to the highest. Heights are for the weight of the Earth: what is lighter stands higher.
inline constexpr Built kBuilt[7]{
    {2600,700,{{"Плавильни в глубине","Melting halls in the deep"},{"Каналы расплава","Channels of melt"},{"Литые улицы","Cast streets"},{"Жилые отливки","Cast homes"},{"Сады под лампами","Gardens under lamps"},{"Рёбра, что отдают тепло","Fins that shed heat"},{"Причалы железной реки","Docks of the iron river"}}},
    {3400,350,{{"Корни и память","Roots and memory"},{"Соки и тепло","Sap and warmth"},{"Живые улицы","Living streets"},{"Дома в чашах","Homes in cups"},{"Светящиеся сады","Gardens that shine"},{"Листья, что ловят свет","Leaves that catch light"},{"Почки для кораблей","Buds for ships"}}},
    {9000,120,{{"Якоря нитей","Anchors of the threads"},{"Сады под шатрами","Gardens under canopies"},{"Нижняя сеть","The lower web"},{"Подвешенные дома","Homes that hang"},{"Верхняя сеть","The upper web"},{"Паруса, что ловят свет","Sails that catch light"},{"Станции на нитях","Halts on the threads"}}},
    {1900,1200,{{"Тёплое море подо льдом","The warm sea under the ice"},{"Паровые каналы","Channels of steam"},{"Улицы во льду","Streets in the ice"},{"Прозрачные дома","Clear homes"},{"Сады под линзами","Gardens under lenses"},{"Большие линзы","The great lenses"},{"Причалы пара","Docks of steam"}}},
    {1100,5200,{{"Жар недр","The heat of the depths"},{"Глубокие заводы","Deep works"},{"Сады в колодцах света","Gardens in wells of light"},{"Дома в стенах","Homes in the walls"},{"Улицы вокруг колодцев","Streets round the wells"},{"Зеркала над колодцами","Mirrors over the wells"},{"Шахты кораблей","Shafts of ships"}}},
    {1500,2600,{{"Глубокие сады моря","Deep gardens of the sea"},{"Каналы прилива","Channels of the tide"},{"Затопленные улицы","Streets under water"},{"Дома в раковинах","Homes in shells"},{"Террасы","Terraces"},{"Купола с облаками","Domes with clouds"},{"Капли для кораблей","Drops for ships"}}},
    {2300,900,{{"Реакторы и склады","Reactors and stores"},{"Поезда и коллекторы","Trains and ducts"},{"Улицы-каньоны","Streets like canyons"},{"Ковёр домов","The carpet of houses"},{"Мосты и сады на крышах","Bridges and gardens on the roofs"},{"Башни","Towers"},{"Площадки кораблей","Decks for ships"}}}};
// GIVEN(planet-city): how a city grows by era; to come out of people, carrying and what pays.
/// By the last years of an era: how much of the last height they reach, km from the middle of a town to its edge, shares of the ways built along.
inline constexpr double kGrown[kEras]{0,0,.002,.012,.035,.07,.11,.17,.30,1}, kReachKm[kEras]{.05,.2,.8,2.5,6,9,13,21,45,0}, kAlong[kEras]{0,0,0,.02,.10,.22,.36,.55,.85,1};
/// Between the steps of a table, by how far the year is on its way through an era. Whole takes 500 years for it.
inline double through(const History& h, const double (&t)[kEras], double year) { const int e=int(h.era(year)); const double a=h.since[std::size_t(e)], b=e+1<kEras && h.since[std::size_t(e+1)]<kNever ? h.since[std::size_t(e+1)] : a+500, q=ramp(a,b,year), was=e ? t[e-1] : 0; return was+(t[e]-was)*q; }
}

inline Megacity megacity(const History& h, double year) {
    using namespace detail; Megacity m; m.year=year; if (!h.any || year<h.from || year>=h.ended) return m; year=std::min(year,h.to-1e-6);
    const auto& b=kBuilt[int(h.ways.craft)]; const double g=std::max(h.gravityG,.1); const Nation n=at(h,year); const Whole& w=n.whole; const bool over=w.population>0;
    m.grown=through(h,kGrown,year); m.topM=std::max(6.,b.topM/g*m.grown); m.deepM=b.deepM/std::sqrt(g)*m.grown; m.reachKm=through(h,kReachKm,year); m.corridors=through(h,kAlong,year);
    if (over) m.reachKm=std::sqrt(w.built*w.landKm2/std::max(h.cores,1.)/kPi);
    // The tiers come one after another, from the street up and down.
    // GIVEN(planet-city): when the tiers come, how much they cover and shine; to come out of the same.
    static constexpr double from[7]{.10,.05,0,.012,.07,.16,.24}, cover[7]{.35,.6,1,.8,.45,.22,.03}, shine[7]{.02,.10,.30,.22,.16,.06,.14}; double all=0; const double lows[7]{-1,-.45,0,.04,.22,.45,.75}, highs[7]{-.45,0,.04,.22,.45,.75,1};
    if (m.grown>.012) for (int i=0;i<7;++i) if (m.grown>from[i]) { const double q=ramp(from[i],from[i]*1.8+.02,m.grown); m.tiers.push_back({lows[i]*(lows[i]<0 ? m.deepM : m.topM),highs[i]*(highs[i]<0 ? m.deepM : m.topM),cover[i]*q,shine[i]*q,b.tiers[i]}); all+=shine[i]*q; }
    for (auto& t:m.tiers) t.shine/=all;
    // A ring over the air. The people of threads hang theirs where a day is one round, others let something run in it and keep it low.
    if (const double first=h.since[int(Era::Ships)]; first<kNever) {
        const double G=g*9.80665, R=h.radius, T=h.dayHours*3600, day=dmath::exp(dmath::log(G*R*R*T*T/(4*kPi*kPi))/3)-R, air=8.4*(h.folk.warmC+273.15)/288/g;      // air: km in which it gets e times thinner
        const double whole_=h.since[int(Era::Whole)], starts[4]{first+90,whole_+60,whole_+260,whole_+480}; const bool threads=h.ways.craft==Craft::Spun;
        // GIVEN(planet-city): width and number of rings by craft; to come out of loads and engines (Thrust.h).
        static constexpr double wide[7]{60,170,40,90,70,110,50}; static constexpr int many[7]{4,2,2,3,3,2,3};
        for (int i=0;i<many[int(h.ways.craft)];++i) if (year>starts[i]) { Ring r; r.since=starts[i]; r.built=ramp(0,i ? 160 : 260,year-starts[i]);
            const bool still=threads && i==0 && day<9*R && day>.5*R; r.overKm=still ? day/1000 : std::max(140.,13*air)*(1+.9*i)+(h.ways.craft==Craft::Grown ? .10*R/1000 : 0); r.wideKm=wide[int(h.ways.craft)]*(i ? .7 : 1);
            r.tilt=still || i==0 ? 0 : (i%2 ? 1 : -1)*(.35+.5*chance(h.seed,0x41,std::uint64_t(i))); r.node=2*kPi*chance(h.seed,0x42,std::uint64_t(i)); r.tethers=int((still ? 36 : 24)*r.built*(i ? .5 : 1)); r.docks=int(r.built*(still ? 9000 : 2400)*(i ? .6 : 1)); r.turnHours=still ? 0 : h.dayHours; m.rings.push_back(r); }
    }
    // Open ground can give some 0.35 W for a square metre of all dry land without starving what grows there; the depths what the craft asks of them; the rest is caught over the air.
    const double land=n.whole.landKm2*1e6, uses=n.remaking.allW; if (uses>0) { const double deep=(h.ways.craft==Craft::Carved ? .30 : h.ways.craft==Craft::Cast ? .16 : h.ways.craft==Craft::Frozen ? .22 : .06)*through(h,kAlong,year), can=.35*land/uses; m.from.depths=deep; m.from.ground=std::min(1-deep,can); m.from.sky=1-m.from.depths-m.from.ground; if (year<h.since[int(Era::Aloft)]) { m.from.ground+=m.from.sky; m.from.sky=0; } }
    // Light that leaves for the sky: a share of what a head uses, spread over the ground they build on.
    double ground=0; if (over) ground=w.built*w.landKm2*1e6; else for (const auto& t:n.towns) ground+=kPi*m.reachKm*m.reachKm*1e6*std::clamp(double(t.population)/2000,.02,1.); if (ground>0 && h.era(year)>=Era::Shaped) m.nightWm2=std::min(n.population*watts(h,year)*(over ? .08-.068*std::min(w.built*2,1.) : .02+.2*std::min(m.grown,.3))/ground,6.);
    m.movers=over ? w.flying : n.population*.004*through(h,kAlong,year); m.moversKmh=60+900*std::sqrt(m.grown); m.shipsPerDay=over ? w.orbitsPerDay+n.space.launchesPerYear/365 : n.space.launchesPerYear/365;
    m.veil=w.shade; m.steadyK=over ? 6*ramp(h.since[int(Era::Whole)],h.since[int(Era::Whole)]+400,year) : 0; m.clouds=1-.55*(over ? std::sqrt(w.population/w.most) : 0); return m;
}
/// The middles that the city of a whole planet turns round: first the towns that are left when it begins, in the order of at(), then hearts that rose where
/// the nearest of them is too far, `apart` km. `most`: no more than so many. The same for every year and every machine.
inline std::vector<V> hearts(const History& h, const Land& land, double apart=620, std::size_t most=160) {
    using namespace detail; std::vector<V> o; const double year=h.since[int(Era::Whole)]; if (!h.any || year>=kNever) return o; for (const auto& l:h.lives) if (l.founded<=year && l.ended>year) o.push_back(h.sites[std::size_t(l.site)].dir);
    const double far=apart*1000/h.radius; const int n=6000; std::vector<V> dry; for (int i=0;i<n;++i) { const double y=1-(2*i+1.)/n, r=std::sqrt(1-y*y), a=i*2.399963229728653; const V d{r*dmath::cos(a),y,r*dmath::sin(a)}; if (land.high(d,kRough)>land.sea+20) dry.push_back(d); }
    std::vector<double> gap(dry.size(),9); for (std::size_t i=0;i<dry.size();++i) for (const auto& q:o) gap[i]=std::min(gap[i],length(q-dry[i]));
    while (o.size()<most) { std::size_t best=0; double top=0; for (std::size_t i=0;i<dry.size();++i) if (const double v=coarse(gap[i]*h.radius/1000,.1); v>top) { top=v; best=i; } if (top*1000/h.radius<=far) break; const V d=dry[best]; o.push_back(d); for (std::size_t i=0;i<dry.size();++i) gap[i]=std::min(gap[i],length(d-dry[i])); }
    return o;
}
}
