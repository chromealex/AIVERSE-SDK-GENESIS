#pragma once
// The weather of a place in numbers, without a renderer: what can fall from the sky of a planet, when it does, how fast it falls, how far one sees through
// it, how wet the ground gets. It follows from the clouds that are drawn overhead, so rain comes only out of a cloud that is there. What falls, how fast, how far one
// sees through it and the wind of a hurricane are worked out by PHYSIS of AIVERSE (PhysisWeather.h, PhysisStorm.h). docs/weather.md
#include "Showers.h"
#include "Tile.h"
#include "../../src/Hours.h"
#include "engine/core/FixedMath.h"  // PhysisWeather.h of engine f18acca3 calls fxSinTurns() and does not include it
#include "engine/physis/PhysisStorm.h"
#include "engine/physis/PhysisWeather.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace genesis::planet {

namespace physis=aiverse::physis;
inline aiverse::Real fixed(double x) { return aiverse::Real::fromRatio(std::int64_t(std::llround(x*65536)),65536); }

/// What kind of weather a body can have at all.
struct Clime {
    enum Kind { None,           // no air to speak of: nothing falls, nothing blows
                Water,          // rain, snow, thunder, fog
                Methane,        // Titan: large slow drops
                Acid,           // Venus: it dries up thirty kilometres over the ground
                Dust,           // Mars and dry worlds
                Other };        // ammonia, frozen carbon dioxide: always from a layer of its own (Showers.h)
    Kind kind=None;
    double pressurePa=0, gravity=9.80665, rainMm=0, coldC=0, hotC=0, density=1.2;     // density: of the air at the ground, kg/m3
    bool mars=false;
    bool storms=false;          // a dry world whose clouds are storms of sand: dust blows where one of them stands
    double veil=1;              // a storm of dust against the usual one of a dry world: thinner ones leave the rocks near by in sight
    Showers showers;            // what falls from a layer of its own, not from the clouds that are drawn: acid, methane, ammonia, water that dries up on its way
    physis::WeatherAir air;     // the same for PHYSIS: drops, flakes, how fast they fall

    static constexpr double kFine=.05;      // mm: PHYSIS takes no finer drops well; those fall as the square of their size (Stokes)

    static Clime of(std::string_view id, double pressurePa, double gravity, double rainMm, double coldC, double hotC, double middleC, const Showers* own=nullptr) {
        Clime c; c.pressurePa=pressurePa; c.gravity=std::max(gravity,.01); c.rainMm=rainMm; c.coldC=coldC; c.hotC=hotC; c.mars=id=="mars";
        const double mass=c.mars || id=="venus" ? .0436 : .029; c.density=pressurePa*mass/(8.314*std::max(middleC+273.15,40.));
        if (pressurePa<300) return c;       // the air of Triton and Pluto, a pascal, carries frost and fine dust, no weather one could stand in
        c.kind=c.mars ? Dust : id=="titan" ? Methane : id=="venus" ? Acid : id=="earth" ? Water : pressurePa>2000 && rainMm>20 && hotC>-60 && coldC<90 ? Water : pressurePa<2e6 && rainMm<=20 ? Dust : None;
        if (own) c.showers=*own; else if (c.kind==Acid) c.showers=Showers::venus();
        // Water that reaches the ground falls from the clouds one sees.
        if (c.showers.of==Showers::Water && !c.showers.virga()) c.showers={}; if (c.showers.any()) c.kind=c.showers.of==Showers::Acid ? Acid : c.showers.of==Showers::Methane ? Methane : c.showers.of!=Showers::Water ? Other : c.kind==None ? Dust : c.kind;
        using K=physis::WeatherAirKind; auto a=physis::weatherAirPreset(c.kind==Water || c.showers.of==Showers::Water ? K::Water : c.kind==Methane ? K::Methane : c.kind==Acid ? K::Acid : c.kind==Dust ? K::Dust : c.kind==Other ? K::Water : K::None);
        if (c.kind==Water || c.kind==Methane) { a.gravity=fixed(std::min(c.gravity,300.)); a.density=fixed(std::clamp(c.density,.01,900.)); }
        // The common large drop: its skin holds it together against its own weight, so it grows as the root of skin over gravity. 2 mm on the Earth.
        if (c.kind==Water) a.dropMillimetres=fixed(std::clamp(2*std::sqrt(9.80665/c.gravity),.8,6.));
        if (c.kind==Acid) a.density=fixed(1.6);         // up in the clouds, where it falls
        if (c.kind==Other) { a.gravity=fixed(std::min(c.gravity,300.)); a.density=fixed(std::clamp(c.density,.01,900.)); const bool gas=c.showers.of==Showers::CarbonDioxide; a.dropDensity=fixed(gas ? 1100 : 682); a.dropSkin=fixed(gas ? 15 : 33); }
        if (c.showers.any()) a.dropMillimetres=fixed(std::clamp(c.showers.dropMm,kFine,9.));
        c.air=physis::prepareWeatherAir(a); return c;
    }
};

/// What somebody chose for a place; Real: what the clouds and the climate give.
enum class Wish { Real=0, Clear, Cloudy, Fall, Storm, Fog, Dust, Hurricane, Tornado, Broken };      // Broken: thick low clouds with openings and no rain; asked for by the page for a place, not on its list

/// The weather where the eye is, shares 0..1 unless a unit is told.
struct Weather {
    double fall=0;              // how hard something falls: 1 is a downpour
    double mmh=0;               // the same as water, millimetres an hour
    double snow=0;              // of what falls, the share of flakes
    double storm=0;             // thunder
    double fog=0, dust=0;
    double wind=3;              // m/s near the ground
    double speed=0;             // of what falls, m/s
    double sizeMm=0;            // a common drop or flake
    double cover=0;             // how much cloud hangs overhead
};

/// What the planet's own model says of this hour at the place (Hourly.h); on false: nobody has worked it out, the rules below stand in for it.
struct Said {
    bool on=false; double wind=4, fogPerKm=0, gravityG=1, airC=15;      // m/s at ten metres; loss of light in fog, 1/km; of the air
    double topM=0;              // of the cloud overhead, over the ground
};

struct WeatherRules {
    static double ramp(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }

    /// How hard it rains under a cloud: amount -1..2 and height of the top 0..1 as the sheets of Clouds.h have them. The shader has the same line, kPourGlsl.
    static double pour(double amount, double top) { return ramp(.30,1.10,amount)*ramp(.08,.50,top); }
    static constexpr const char* kPourGlsl="float pourOf(vec2 w){ return smoothstep(.30,1.10,w.x)*smoothstep(.08,.50,w.y); }\n";
    /// Millimetres an hour: drizzle under .5, a steady rain 2 to 4, a downpour 40.
    static double rate(const Clime& c, double fall) { return physis::precipitationRate(c.air,fixed(fall)).toDouble(); }

    /// Share of flakes: snow melts within a few hundred metres of air above zero, so it still reaches the ground at a degree or two.
    static double flakes(double groundC) { return 1-ramp(.3,2.8,groundC); }

    static double fallSpeed(const Clime& c, double snow) { return std::lerp(c.air.dropSpeed.toDouble(),c.air.flakeSpeed.toDouble(),snow); }

    /// Loss of light, 1/m, in so many millimetres an hour, and in fog and dust of a share.
    static double thickRain(double mmh) { return mmh<=0 ? 0 : physis::rainExtinctionPerKm(fixed(mmh)).toDouble()/1000; }
    static double thickSnow(double mmh) { return mmh<=0 ? 0 : physis::snowExtinctionPerKm(fixed(mmh)).toDouble()/1000; }
    static double thickFog(double fog) { return physis::fogExtinctionPerKm(fixed(fog)).toDouble()/1000; }
    /// The share of a fog that takes so much light a kilometre.
    static double fogOf(double perKm) { if (perKm<=.4) return 0; double a=0, b=1; for (int i=0;i<14;++i) { const double m=(a+b)/2; (thickFog(m)*1000<perKm ? a : b)=m; } return b; }
    static double thickDust(double dust) { return physis::dustExtinctionPerKm(fixed(dust)).toDouble()/1000; }

    /// Optical depth of the dust over Mars by the time of its year, away from storms: clear in the northern summer, hazy from the southern spring on
    /// (Montabone et al. 2015, Icarus 251, 65; rounded).
    static double marsHaze(double ls) {
        static constexpr double at[][2]={{0,.45},{60,.40},{120,.42},{160,.55},{200,.80},{240,1.0},{270,.95},{300,.75},{325,.95},{345,.65},{360,.45}};
        ls-=360*std::floor(ls/360); std::size_t i=1; while (ls>at[i][0]) ++i; const double k=(ls-at[i-1][0])/(at[i][0]-at[i-1][0]); return std::lerp(at[i-1][1],at[i][1],k);
    }
    static constexpr double kMarsStorm=5;       // optical depth inside a storm; 8 to 11 were met by Opportunity in 2018

    static double chance(std::uint64_t h) { h^=h>>31; h*=0xBF58476D1CE4E5B9ull; h^=h>>29; h*=0x94D049BB133111EBull; h^=h>>32; return double(h>>11)/9007199254740992.; }
    /// Fog forms where the ground has cooled a moist calm air: late in the night and in the morning, under a clear sky, on one night out of eight, over patches of a
    /// hundred kilometres. day: julian; dir: the place; high: sine of the star's height; morning: is it going up.
    static double fog(const Clime& c, Vec dir, double day, double high, bool morning, double cover, double groundC) {
        if (c.kind!=Clime::Water) return 0;
        const double lat=latitude(dir), lon=longitude(dir); const auto y=std::int64_t(std::floor(lat+90)), x=std::int64_t(std::floor((lon+180)*std::max(std::cos(lat*kPi/180),.05))), n=std::int64_t(std::floor(day+lon/360));
        const double luck=chance(std::uint64_t(y)*0x9E3779B97F4A7C15ull+std::uint64_t(x)*0xD1B54A32D192ED03ull+std::uint64_t(n)*0x94D049BB133111EBull);
        if (luck>.125*ramp(100,800,c.rainMm) || groundC>24) return 0;
        const double hour=morning ? 1-ramp(.12,.35,high) : 1-ramp(-.45,-.2,high);
        return hour*(1-ramp(.1,.5,cover))*(.5+4*luck);
    }

    /// Everything at once. amount, top: the cloud overhead; below -1: it is not known, then nothing falls. front: share of the dust of a chosen storm here, for it
    /// stands in its own place (DustFront.h) and one can walk out of it.
    static Weather at(const Clime& c, Wish wish, double amount, double top, double groundC, double fogged, double ls, double front=1, const Said& said={}) {
        Weather w; if (c.kind==Clime::None) { w.wind=0; return w; }
        w.wind=c.kind==Clime::Methane ? .5 : c.mars ? 7 : c.kind==Clime::Acid ? 1 : 4;
        w.cover=std::clamp(amount,0.,1.);
        if (c.kind==Clime::Dust) {
            (void)ls;
            if (c.storms) {     // a hundred kilometres an hour, as in the hardest walls of dust on the Earth
                w.dust=wish==Wish::Dust ? front : amount>=-1 && wish==Wish::Real ? ramp(.05,.75,amount) : 0; w.wind=4+24*w.dust; return w;
            }
            w.dust=wish==Wish::Dust ? front : 0; w.wind=std::lerp(w.wind,c.mars ? 24. : 17.,w.dust); return w;
        }
        if (c.kind==Clime::Methane) { w.fall=wish==Wish::Fall ? .6 : wish==Wish::Storm ? 1 : 0; if (w.fall>0) w.wind=1.2; }
        else if (c.kind==Clime::Acid || c.kind==Clime::Other) w.fall=0;      // from its own layer, shower()
        else {
            // A chosen rain waits for its cloud as well, but does not depend on how the noise tore it.
            const double own=amount<-1 ? 0 : pour(amount,top), sure=amount<-1 ? 0 : ramp(.1,.6,amount);
            w.fall=wish==Wish::Clear || wish==Wish::Fog || wish==Wish::Dust || wish==Wish::Cloudy || wish==Wish::Broken ? 0 : wish==Wish::Fall ? std::max(.42*sure,std::min(own,.6)) : wish==Wish::Storm ? std::max(.85*sure,own) : wish==Wish::Tornado ? .10*sure : own;
            w.snow=flakes(groundC);
            // Thunder needs towers of ice over warm ground.
            w.storm=wish==Wish::Storm || wish==Wish::Tornado ? sure*(1-w.snow*.7) : wish==Wish::Hurricane ? .5*own : wish==Wish::Real ? own*(said.on ? aiverse::genesis::hours::thunders(said.airC,said.topM,said.gravityG) : ramp(.62,.9,top)*ramp(8,20,groundC)) : 0;
            w.fog=wish==Wish::Fog ? 1 : wish==Wish::Real ? (said.on ? fogOf(said.fogPerKm) : fogged)*(w.fall>.02 ? 0 : 1) : 0;
            w.dust=wish==Wish::Dust ? front : 0;
            w.wind=w.dust>0 ? 17 : said.on ? said.wind+6*w.fall+7*w.storm : w.fog>.3 ? 1 : 4+6*w.fall+7*w.storm;
        }
        w.mmh=rate(c,w.fall); w.speed=fallSpeed(c,w.snow); w.sizeMm=std::lerp(c.air.dropMillimetres.toDouble(),4.,c.kind==Clime::Water ? w.snow : 0);
        return w;
    }
};

/// What falls from a layer of its own past an eye at this height; over the one who stands under it the sky is closed. Titan waits for years between its rains, so there only a chosen one falls.
inline void shower(const Clime& c, Wish wish, double high, Weather& w) {
    const auto& s=c.showers; if (!s.any() || w.dust>0 || (s.of==Showers::Methane && !s.virga() && wish!=Wish::Fall)) return; const double k=wish==Wish::Clear ? 0 : s.falls(high);
    w.fall=k*(s.virga() ? .5 : .6); w.snow=s.frozen ? 1 : 0; w.cover=high<s.topM ? 1 : 0; w.fog=w.dust=w.storm=0; const double slow=s.dropMm<Clime::kFine ? s.dropMm*s.dropMm/(Clime::kFine*Clime::kFine) : 1;
    w.mmh=s.virga() ? 0 : WeatherRules::rate(c,w.fall)*slow; w.speed=WeatherRules::fallSpeed(c,w.snow)*slow; w.sizeMm=s.dropMm;
}

/// What the weather leaves on the ground: water that soaks in and dries, a fresh white cover. Told in seconds of the one who looks: a real ground takes minutes to
/// get wet and hours to dry, nobody would see either.
struct Soaked {
    double wet=0, white=0;
    /// True while something changes that can be seen.
    /// ground 0..1: how wet the ground is, from one who keeps account of it (Wetness.h); below 0: it soaks and dries by itself, in seconds.
    bool step(const Weather& w, double dt, double ground=-1) {
        const double rain=w.fall*(1-w.snow), flakes=w.fall*w.snow, a=wet, b=white;
        const double soaked=ground<0 ? std::clamp(rain*3,0.,1.) : 0; if (ground>=0) wet=ground; else wet+=(soaked-wet)*(1-std::exp(-dt/(soaked>wet ? 7 : 40)));
        const double lies=w.snow>.5 ? std::clamp(flakes*2.2,0.,.95) : 0; white+=(lies-white)*(1-std::exp(-dt/(lies>white ? 18 : 40)));
        if (ground<0 && soaked==0 && wet<.002) wet=0;
        if (lies==0 && white<.002) white=0;
        return (ground<0 ? std::fabs(wet-a) : 0)+std::fabs(white-b)>1e-5;
    }
};

} // namespace genesis::planet
