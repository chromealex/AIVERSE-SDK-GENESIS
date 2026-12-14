#pragma once
// GENESIS weather: the sky over a living world, spell by spell, in game time.
//
// A biome's climate (Biome.h: monthly temperature and rain, the day's swing) is the average; the
// weather is what a player stands in now. The year is cut into spells of a few game minutes
// (Config::spellS). Every spell is drawn from a seeded stream keyed by its own index, so any spell
// of any year is a pure function of (seed, index) and every peer of a multiplayer game sees the
// same sky; only the ground's water is a running state.
//
//   wet or dry   the month's rain decides how often a spell is wet (R / (R + 200 mm): Earth's 10 to 15 rain days a month), with
//                persistence: a wet spell tends to follow a wet one (Markov chain, r = 0.4)
//   what falls   rain above freezing, snow below; warm wet spells turn into
//                thunderstorms, more often the warmer they are (6 % plus 2.5 % per degree over 10 C); snow in a gale is a blizzard;
//                a still, damp, dry spell is fog
//   wind         mean 4 m/s on Earth, scaled by the air's density (v ~ rho^-1/3: thick air
//                moves slower for the same energy), gusts in storms and blizzards; direction
//                walks around the prevailing westerly
//   ground water soil water (mm, 150 mm field capacity) gains the rain and loses evaporation
//                (0.16 mm per degree above freezing plus 0.6 mm a planet day; a dry spell keeps
//                a third of the month's showers); dryness is what fires burn on; a long dry run is a drought;
//                rain on saturated ground runs off into the lowlands as a flood that drains
//                over a couple of planet days
//   lightning    thunderstorms strike a few times a game minute (Realm.h places the strikes)
//   catastrophes the planet's own kinds (History.h: drought, eruption, glaciation as a cold
//                snap), weighted the way the planet's history weights them, about one per
//                Config::catastropheYears game years at a seeded time; their climate shift is
//                History.h `effect`
//
// Time: a game year is Config::yearS seconds (living::Config::yearS) and has yearDays planet
// days, so a planet day is short in game time; water is counted per planet day.
//
// Integer arithmetic only: the same weather in both numeric modes and on every platform.
#include "Biome.h"
#include "BodyPlan.h"
#include "History.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace aiverse::genesis::weather {
using I=std::int64_t;

enum class Sky : std::uint8_t { clear, cloudy, fog, rain, storm, snow, blizzard };
inline const char* name(Sky s) {
    static const char* n[]={"clear","cloudy","fog","rain","storm","snow","blizzard"};
    return n[int(s)];
}
inline bool wet(Sky s) { return s==Sky::rain || s==Sky::storm || s==Sky::snow || s==Sky::blizzard; }

// A place's climate: the biome's months (month 0 starts at the northern spring equinox, as in
// Biome.h `moment`) and the air.
struct Climate {
    std::array<I,12> tempMilliC{}, rainMm{};
    I diurnalMilliC=10000;
    I pressurePa=101325, oxygenPermille=210, gravityMg=1000;
    I oceanPermille=710, rainYearMm=1000, meanMilliC=15000;
    I tiltTenths=234, eccentricityPermille=17;
    I yearDays=365;
    bool locked=false;
};

// The climate of an atlas biome.
inline Climate climate(const biome::Atlas& at,int biomeId) {
    const auto& b=at.biomes.at(std::size_t(biomeId));
    const auto& e=at.planet.env;
    Climate c;
    c.tempMilliC=b.tempMilliC; c.rainMm=b.rainMm;
    c.diurnalMilliC=b.diurnalMilliC;
    c.pressurePa=e.pressure_Pa; c.oxygenPermille=e.oxygen_permille; c.gravityMg=e.gravity_mg;
    c.oceanPermille=e.ocean_permille; c.rainYearMm=b.rainYearMm; c.meanMilliC=b.meanMilliC;
    c.tiltTenths=at.planet.tiltTenths; c.eccentricityPermille=at.planet.eccentricityPermille;
    c.yearDays=std::max<I>(at.climate.yearDays,1);
    c.locked=at.climate.locked;
    return c;
}

// A flat climate from the planet's means only (no atlas): seasons of +-8 C, rain spread evenly.
inline Climate climate(const bodyplan::Environment& e,I yearDays=365) {
    Climate c;
    for (int m=0;m<12;++m) {
        // Month 0 starts at the spring equinox: warmest around month 4, coldest around month 10.
        static constexpr I season[12]={0,4000,7000,8000,7000,4000,0,-4000,-7000,-8000,-7000,-4000};
        c.tempMilliC[std::size_t(m)]=e.temperature_C*1000+(e.locked ? 0 : season[m]);
        c.rainMm[std::size_t(m)]=std::max<I>(e.rain_mm,0)/12;
    }
    c.pressurePa=e.pressure_Pa; c.oxygenPermille=e.oxygen_permille; c.gravityMg=e.gravity_mg;
    c.oceanPermille=e.ocean_permille; c.rainYearMm=e.rain_mm; c.meanMilliC=e.temperature_C*1000;
    c.yearDays=std::max<I>(yearDays,1); c.locked=e.locked;
    return c;
}

struct Config {
    I yearMs=3600000;          // one planet year in game milliseconds (living::Config::yearS)
    I spellMs=240000;          // one weather spell
    I blendMs=30000;           // the sky changes over this at the start of a spell
    I catastropheYears=3;      // about one catastrophe per this many game years (0: none)
    I fieldCapacityMm=150;     // soil water the ground holds
};

// One spell as drawn: what the sky does for its whole length.
struct Spell {
    I index=0;
    Sky sky=Sky::clear;
    I cloud=0;                 // cover, permille
    I rainMmDay=0;             // water per planet day, micrometres (snow: water equivalent)
    I windMmS=0, windTenths=2700;   // speed, direction it blows from (tenths of a degree from north)
    I anomalyMilliC=0;         // temperature off the month's mean
    I strikesPerMin=0;         // lightning, per game minute
};

struct Catastrophe {
    bool active=false;
    history::Kind kind=history::Kind::drought;
    I index=0;                 // which one (0, 1, ...)
    I startMs=0, lengthMs=0;
    I strengthPermille=0;
    I ventXMm=0, ventZMm=0;    // eruption: where the vent is, relative to the map origin
};

// What the sky does now.
struct Now {
    Sky sky=Sky::clear;
    I cloud=0, rainMmDay=0, rainPermille=0;      // rainMmDay in micrometres per planet day; rainPermille: intensity for a renderer (1000 = downpour)
    I windMmS=0, windTenths=2700;
    I temperatureMilliC=0;                       // month mean + spell anomaly + catastrophe (no day swing)
    I strikesPerMin=0;
    I visibilityM=20000;
    I lightPermille=1000;                        // sunlight through cloud, ash and haze
    I moistureMm=0, dryness=0;                   // soil water; dryness permille (1000 = bone dry)
    I drought=0;                                 // permille, a long run of dryness
    I floodMm=0;                                 // water standing on the lowlands
    int month=0;
    Catastrophe catastrophe;
};

namespace detail {
inline std::uint64_t mix(std::uint64_t x) {
    x+=0x9e3779b97f4a7c15ULL; x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL; x=(x^(x>>27))*0x94d049bb133111ebULL; return x^(x>>31);
}
inline I below(std::uint64_t h,I n) { return n<=0 ? 0 : I(h%std::uint64_t(n)); }
inline I floorDiv(I a,I b) { return a>=0 ? a/b : -((-a+b-1)/b); }
inline I lerp(I a,I b,I t) { return a+(b-a)*t/1000; }
// Cube root of a ratio (permille in, permille out), integer bisection.
inline I cbrtP(I permille) {
    I lo=0, hi=20000;
    const I target=std::max<I>(permille,1)*1000000;
    while (lo<hi) { const I mid=(lo+hi+1)/2; if (mid*mid*mid<=target) lo=mid; else hi=mid-1; }
    return lo;
}
} // namespace detail

// Month of a year position (0..999, 0 = northern spring equinox).
inline int monthOf(I yearPermille) { return int(((yearPermille%1000+1000)%1000)*12/1000%12); }

class Weather {
public:
    Weather()=default;
    Weather(const Climate& c,const Config& cfg,std::uint64_t seed) : c_(c), cfg_(cfg), seed_(seed) {
        cfg_.yearMs=std::max<I>(cfg_.yearMs,1000);
        cfg_.spellMs=std::clamp<I>(cfg_.spellMs,1000,cfg_.yearMs);
        cfg_.blendMs=std::clamp<I>(cfg_.blendMs,0,cfg_.spellMs/2);
        cfg_.fieldCapacityMm=std::max<I>(cfg_.fieldCapacityMm,10);
        // Thick air: slower winds for the same energy (v ~ rho^-1/3, rho ~ pressure).
        windMean_=4000*1000/std::max<I>(detail::cbrtP(std::clamp<I>(c_.pressurePa*1000/101325,10,90000)),1);
        moisture_=cfg_.fieldCapacityMm*1000*std::clamp<I>(c_.rainYearMm*1000/(c_.rainYearMm+600),50,950)/1000;   // micrometres
        catWeights();
    }

    const Climate& climate() const { return c_; }
    const Config& config() const { return cfg_; }

    // The spell with this index, a pure function of the seed and the chain before it (the chain
    // only reaches back to the last dry/wet draw, which is itself a pure function: see wetAt).
    Spell spell(I index) const {
        Spell s;
        s.index=index;
        const auto h=[&](std::uint64_t salt) { return detail::mix(seed_^detail::mix(std::uint64_t(index)*0x51ed2701ULL+salt)); };
        const int month=monthOf(yearPermilleAtSpell(index));
        const I rain=c_.rainMm[std::size_t(month)];
        const I t=c_.tempMilliC[std::size_t(month)];
        const bool isWet=wetAt(index);
        s.windTenths=(2700+detail::below(h(3),1801)-900+3600)%3600;
        s.windMmS=windMean_*(400+detail::below(h(4),1000))/1000;
        s.anomalyMilliC=detail::below(h(5),6001)-3000;
        if (isWet) {
            const I pw=wetShare(rain);
            // Rain of a wet day: the month's rain over its wet days (planet days per month).
            const I days=std::max<I>(c_.yearDays/12,1);
            s.rainMmDay=std::max<I>(rain*1000000/std::max<I>(pw*days,1)*(500+detail::below(h(6),1000))/1000,200);
            s.cloud=750+detail::below(h(7),251);
            s.anomalyMilliC-=2000;
            const I temp=t+s.anomalyMilliC;
            if (temp<500) {
                s.sky=Sky::snow;
                if (s.windMmS>9000 || detail::below(h(8),1000)<150) { s.sky=Sky::blizzard; s.windMmS=std::max<I>(s.windMmS*5/2,12000); }
            } else {
                // Thunderstorms: warm, moist air rising; the warmer the more often; a cold front now and then.
                const I chance=std::clamp<I>((temp-10000)*25/1000,0,600)+60;
                if (detail::below(h(9),1000)<chance) {
                    s.sky=Sky::storm;
                    s.windMmS=std::max<I>(s.windMmS*5/2,9000);
                    s.rainMmDay*=2;
                    s.strikesPerMin=2+detail::below(h(10),7);
                } else s.sky=Sky::rain;
            }
        } else {
            s.cloud=detail::below(h(7),700);
            s.anomalyMilliC+=s.cloud<300 ? 1500 : 0;
            s.sky=s.cloud>=450 ? Sky::cloudy : Sky::clear;
            if (s.windMmS<3500 && (wetAt(index-1) || s.cloud>=450) && detail::below(h(11),1000)<300) { s.sky=Sky::fog; s.cloud=std::max<I>(s.cloud,600); }
        }
        return s;
    }

    // Wet or dry: a Markov chain with persistence whose state is redrawn from scratch every 16
    // spells (a pure function of the index, at most 16 draws back).
    bool wetAt(I index) const {
        const I start=detail::floorDiv(index,16)*16;
        bool w=false;
        for (I k=start;k<=index;++k) {
            const I pw=wetShare(c_.rainMm[std::size_t(monthOf(yearPermilleAtSpell(k)))]);
            const I p=k==start ? pw : w ? pw+(1000-pw)*400/1000 : pw*600/1000;
            w=detail::below(detail::mix(seed_^detail::mix(std::uint64_t(k)*0x2545f491ULL+77)),1000)<p;
        }
        return w;
    }

    // The catastrophe that is active at a time, if any (pure function of time).
    Catastrophe catastropheAt(I ms) const {
        Catastrophe c;
        if (cfg_.catastropheYears<=0 || catTotal_<=0) return c;
        const I period=cfg_.yearMs*cfg_.catastropheYears;
        for (I k=std::max<I>(detail::floorDiv(ms,period)-1,0);k<=detail::floorDiv(ms,period);++k) {
            const auto h=[&](std::uint64_t salt) { return detail::mix(seed_^0x4341544153ULL^detail::mix(std::uint64_t(k)*0x9e37ULL+salt)); };
            if (k==0) continue;                               // the first period is calm: the player arrives first
            Catastrophe e;
            const I pick=detail::below(h(1),catTotal_);
            e.kind=pick<catW_[0] ? history::Kind::drought : pick<catW_[0]+catW_[1] ? history::Kind::glaciation : history::Kind::eruption;
            e.lengthMs=e.kind==history::Kind::drought ? cfg_.yearMs*3/10 : e.kind==history::Kind::eruption ? cfg_.yearMs/10 : cfg_.yearMs/4;
            e.lengthMs=std::min(e.lengthMs,period*3/4);
            e.startMs=k*period+detail::below(h(2),std::max<I>(period-e.lengthMs,1));
            e.strengthPermille=600+detail::below(h(3),401);
            e.index=k;
            const I turn=detail::below(h(4),3600);
            const I r=1500000+detail::below(h(5),2500000);
            e.ventXMm=r*biome::cosT(turn)/biome::unit; e.ventZMm=r*biome::sinT(turn)/biome::unit;
            if (ms>=e.startMs && ms<e.startMs+e.lengthMs) { e.active=true; return e; }
        }
        return c;
    }
    // The next catastrophe starting after a time (for a game's forecast or a test).
    Catastrophe nextCatastrophe(I ms) const {
        if (cfg_.catastropheYears<=0 || catTotal_<=0) return {};
        const I period=cfg_.yearMs*cfg_.catastropheYears;
        for (I t=std::max<I>(ms,0);t<ms+4*period;t+=cfg_.spellMs/4) {
            const auto c=catastropheAt(t);
            if (c.active && c.startMs>=ms) return c;
        }
        return {};
    }

    // The first spell of a kind from an index on (within `within` spells; -1: none).
    I find(Sky sky,I from,I within=2000) const {
        for (I k=from;k<from+within;++k) if (spell(k).sky==sky) return k;
        return -1;
    }
    // Shift the weather's clock (a game that starts in a storm, a capture): the sky at game time t
    // is the sky at t + offset. Set before the first advance.
    void setOffset(I ms) { offset_=ms; }
    I offset() const { return offset_; }

    // Advance the ground's water to a game time (milliseconds, monotonic) and report the sky.
    const Now& advance(I gameMs) {
        I ms=gameMs+offset_;
        if (ms_<offset_) ms_=offset_;
        if (ms<ms_) ms=ms_;
        // Water is counted in steps of at most a planet day's tenth.
        const I dayMs=std::max<I>(cfg_.yearMs/std::max<I>(c_.yearDays,1),1);
        const I stepMs=std::max<I>(dayMs/10,1);
        while (ms_<ms) {
            const I dt=std::min(stepMs,ms-ms_);
            ms_+=dt;
            water(skyAt(ms_),dt,dayMs);
        }
        now_=skyAt(ms_);
        now_.moistureMm=moisture_/1000;
        now_.dryness=1000-std::clamp<I>(moisture_/cfg_.fieldCapacityMm,0,1000);
        now_.drought=drought_/1000;
        now_.floodMm=flood_/1000;
        return now_;
    }
    const Now& now() const { return now_; }
    I ms() const { return ms_; }

    std::uint64_t digest() const {
        std::uint64_t h=0xcbf29ce484222325ULL^seed_;
        for (I v:{ms_,offset_,moisture_,drought_,flood_,I(now_.sky),now_.cloud,now_.rainMmDay,now_.windMmS,now_.temperatureMilliC}) { h^=std::uint64_t(v); h*=0x100000001b3ULL; }
        return h;
    }

    // Year position of a time, permille from the northern spring equinox.
    I yearPermilleAt(I ms) const { return (yearStart_+((ms%cfg_.yearMs+cfg_.yearMs)%cfg_.yearMs)*1000/cfg_.yearMs)%1000; }
    // The year position of a game (Living.h yearStart counts from midwinter; northern midwinter is
    // three quarters of a year after the spring equinox).
    void setYearStart(I fromMidwinterPermille) { yearStart_=((fromMidwinterPermille+750)%1000+1000)%1000; }

    // Snapshot fields (src/Snapshot.h): what changes while the weather runs; the climate, config,
    // seed and the catastrophe weights come from the constructor.
    template<class A> void io(A& a) {
        a(yearStart_); a(offset_); a(ms_); a(moisture_); a(drought_); a(flood_);
        auto& n=now_;
        a(n.sky); a(n.cloud); a(n.rainMmDay); a(n.rainPermille); a(n.windMmS); a(n.windTenths); a(n.temperatureMilliC);
        a(n.strikesPerMin); a(n.visibilityM); a(n.lightPermille); a(n.moistureMm); a(n.dryness); a(n.drought); a(n.floodMm); a(n.month);
        auto& c=n.catastrophe;
        a(c.active); a(c.kind); a(c.index); a(c.startMs); a(c.lengthMs); a(c.strengthPermille); a(c.ventXMm); a(c.ventZMm);
    }

private:
    I yearPermilleAtSpell(I index) const { return yearPermilleAt(index*cfg_.spellMs+cfg_.spellMs/2); }
    static I wetShare(I rainMm) { return std::clamp<I>(rainMm*1000/(rainMm+200),30,800); }

    void catWeights() {
        // History.h `schedule` weights, from the planet's own numbers.
        catW_[0]=200+std::clamp<I>(1000-c_.oceanPermille,0,1000)+std::clamp<I>(900-c_.rainYearMm,0,900)/2;
        catW_[1]=200+std::clamp<I>(c_.tiltTenths,0,900)*2+c_.eccentricityPermille*4+std::clamp<I>(25-c_.meanMilliC/1000,0,60)*15;
        catW_[2]=200+std::clamp<I>(c_.gravityMg,0,5000)*3/10;
        catTotal_=catW_[0]+catW_[1]+catW_[2];
    }

    Now skyAt(I ms) const {
        Now n;
        const I index=detail::floorDiv(ms,cfg_.spellMs);
        const Spell s=spell(index);
        const I into=ms-index*cfg_.spellMs;
        n.month=monthOf(yearPermilleAt(ms));
        I cloud=s.cloud, rain=s.rainMmDay, wind=s.windMmS, anomaly=s.anomalyMilliC;
        Sky sky=s.sky;
        if (into<cfg_.blendMs && cfg_.blendMs>0) {
            const Spell p=spell(index-1);
            const I t=into*1000/cfg_.blendMs;
            cloud=detail::lerp(p.cloud,s.cloud,t); rain=detail::lerp(p.rainMmDay,s.rainMmDay,t);
            wind=detail::lerp(p.windMmS,s.windMmS,t); anomaly=detail::lerp(p.anomalyMilliC,s.anomalyMilliC,t);
            if (t<500) sky=p.sky;
        }
        n.windTenths=s.windTenths;
        I temp=c_.tempMilliC[std::size_t(n.month)]+anomaly;
        I light=1000-cloud*7/10;
        n.catastrophe=catastropheAt(ms);
        if (n.catastrophe.active) {
            history::Event ev; ev.kind=n.catastrophe.kind; ev.strengthPermille=n.catastrophe.strengthPermille;
            // The shift ramps in and out over a tenth of the event each way.
            const I len=std::max<I>(n.catastrophe.lengthMs,1), at=ms-n.catastrophe.startMs, edge=std::max<I>(len/10,1);
            const I ramp=std::clamp<I>(std::min(at,len-at)*1000/edge,0,1000);
            const auto d=history::detail::effect(ev);
            temp+=d.milliC*ramp/1000;
            rain=rain*(1000-(1000-d.rain)*ramp/1000)/1000;
            light=light*(1000-(1000-d.light)*ramp/1000)/1000;
            if (n.catastrophe.kind==history::Kind::drought && wet(sky) && rain<300) { sky=Sky::cloudy; rain=0; }
            if (n.catastrophe.kind==history::Kind::glaciation && (sky==Sky::rain || sky==Sky::storm) && temp<500) sky=Sky::snow;
        }
        if (temp<500 && (sky==Sky::rain || sky==Sky::storm)) sky=Sky::snow;
        n.sky=sky; n.cloud=cloud; n.rainMmDay=wet(sky) ? rain : 0; n.windMmS=wind;
        n.temperatureMilliC=temp;
        n.strikesPerMin=sky==Sky::storm ? s.strikesPerMin : 0;
        n.rainPermille=wet(sky) ? std::clamp<I>(rain/60,80,1000) : 0;
        n.lightPermille=std::clamp<I>(light,50,1000);
        n.visibilityM=sky==Sky::fog ? 150 : sky==Sky::blizzard ? 60 : sky==Sky::snow ? 900 : sky==Sky::storm ? 1500 : sky==Sky::rain ? 4000 : 20000;
        if (n.catastrophe.active && n.catastrophe.kind==history::Kind::eruption) n.visibilityM=std::min<I>(n.visibilityM,2500);
        return n;
    }

    // Soil water (micrometres): rain in, evaporation out (about 0.2 mm per degree above
    // freezing per planet day, plus 1 mm), runoff onto the lowlands when the soil is full.
    void water(const Now& n,I dtMs,I dayMs) {
        const I cap=cfg_.fieldCapacityMm*1000;
        // A spell is many planet days long: a dry one still has showers between its fair days, a
        // third of the month's mean daily rain.
        const I days=std::max<I>(c_.yearDays/12,1);
        const I shower=wet(n.sky) ? 0 : c_.rainMm[std::size_t(n.month)]*1000/days/3;
        const I in=(n.rainMmDay+shower)*dtMs/dayMs;                           // micrometres (rainMmDay is micro per day)
        const I evap=(160*std::max<I>(n.temperatureMilliC,0)/1000+600)*(1000-n.cloud/2)/1000*dtMs/dayMs;
        moisture_+=in-evap;
        if (moisture_>cap) { flood_+=(moisture_-cap)*6; moisture_=cap; }    // the lowlands collect a catchment
        moisture_=std::max<I>(moisture_,0);
        // The flood drains over about two planet days.
        flood_-=flood_*dtMs/(2*dayMs);
        flood_=std::clamp<I>(flood_,0,3000000);
        // Drought: dryness averaged over about forty planet days.
        const I dry=1000-std::clamp<I>(moisture_*1000/cap,0,1000);
        const I k=std::clamp<I>(dtMs*1000000/(40*dayMs),1,1000000);       // millionths
        const I target=n.temperatureMilliC>0 ? std::max<I>(dry-600,0)*1000000/400 : 0;   // frozen ground is not a drought
        drought_+=(target-drought_)*k/1000000;
        drought_=std::clamp<I>(drought_,0,1000000);
    }

    Climate c_{};
    Config cfg_{};
    std::uint64_t seed_=0;
    I windMean_=4000;
    I yearStart_=750;
    I offset_=0;
    std::array<I,3> catW_{};
    I catTotal_=0;
    I ms_=0;
    I moisture_=75000, drought_=0, flood_=0;   // micrometres, millionths, micrometres
    Now now_{};
};

inline std::string describe(const Now& n) {
    char line[320];
    std::snprintf(line,sizeof line,"sky=%s cloud=%lld rain=%lld.%03lldmm/d wind=%lld.%01lldm/s from %lld T=%lld.%01lldC light=%lld vis=%lldm "
                  "moisture=%lldmm dryness=%lld drought=%lld flood=%lldmm strikes=%lld/min month=%d%s%s",
        name(n.sky),(long long)n.cloud,(long long)(n.rainMmDay/1000),(long long)(n.rainMmDay%1000),
        (long long)(n.windMmS/1000),(long long)(n.windMmS%1000/100),(long long)(n.windTenths/10),
        (long long)(n.temperatureMilliC/1000),(long long)(std::abs(n.temperatureMilliC)%1000/100),(long long)n.lightPermille,(long long)n.visibilityM,
        (long long)n.moistureMm,(long long)n.dryness,(long long)n.drought,(long long)n.floodMm,(long long)n.strikesPerMin,n.month,
        n.catastrophe.active ? " catastrophe=" : "",n.catastrophe.active ? history::name(n.catastrophe.kind) : "");
    return line;
}

} // namespace aiverse::genesis::weather
