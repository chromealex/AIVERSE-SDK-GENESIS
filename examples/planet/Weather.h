#pragma once
// The weather of a place in numbers, without a renderer: what can fall from the sky of a planet, when it does, how fast it falls, how far one sees through
// it, how wet the ground gets. It follows from the clouds that are drawn overhead, so rain comes only out of a cloud that is there. docs/weather.md
#include "Tile.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string_view>

namespace genesis::planet {

/// What kind of weather a body can have at all.
struct Clime {
    enum Kind { None,           // no air to speak of: nothing falls, nothing blows
                Water,          // rain, snow, thunder, fog
                Methane,        // Titan: large slow drops
                Acid,           // Venus: drizzle that dries up thirty kilometres over the ground
                Dust };         // Mars and dry worlds
    Kind kind=None;
    double pressurePa=0, gravity=9.80665, rainMm=0, coldC=0, hotC=0, density=1.2;     // density: of the air at the ground, kg/m3
    bool mars=false;

    static Clime of(std::string_view id, double pressurePa, double gravity, double rainMm, double coldC, double hotC, double middleC) {
        Clime c; c.pressurePa=pressurePa; c.gravity=std::max(gravity,.01); c.rainMm=rainMm; c.coldC=coldC; c.hotC=hotC; c.mars=id=="mars";
        const double mass=c.mars || id=="venus" ? .0436 : .029; c.density=pressurePa*mass/(8.314*std::max(middleC+273.15,40.));
        if (pressurePa<300) return c;       // the air of Triton and Pluto, a pascal, carries frost and fine dust, no weather one could stand in
        c.kind=c.mars ? Dust : id=="titan" ? Methane : id=="venus" ? Acid : id=="earth" ? Water : pressurePa>2000 && rainMm>20 && hotC>-60 && coldC<90 ? Water : pressurePa<2e6 && rainMm<=20 ? Dust : None;
        return c;
    }
};

/// What somebody chose for a place; Real: what the clouds and the climate give.
enum class Wish { Real=0, Clear, Cloudy, Fall, Storm, Fog, Dust, Hurricane, Tornado };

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

struct WeatherRules {
    static double ramp(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }

    /// How hard it rains under a cloud: amount -1..2 and height of the top 0..1 as the sheets of Clouds.h have them. The shader has the same line, kPourGlsl.
    static double pour(double amount, double top) { return ramp(.30,1.10,amount)*ramp(.08,.50,top); }
    static constexpr const char* kPourGlsl="float pourOf(vec2 w){ return smoothstep(.30,1.10,w.x)*smoothstep(.08,.50,w.y); }\n";
    /// Millimetres an hour: drizzle under .5, a steady rain 2 to 4, a downpour 40.
    static double rate(double fall) { return fall<=0 ? 0 : 40*std::pow(fall,2.2); }

    /// Share of flakes: snow melts within a few hundred metres of air above zero, so it still reaches the ground at a degree or two.
    static double flakes(double groundC) { return 1-ramp(.3,2.8,groundC); }

    /// Speed at which a ball falls steadily: its weight against the drag, which for a small one is that of a thick syrup (Schiller and Naumann). Large drops
    /// flatten and are held back more, by the share their weight bends the skin (Eotvos number); `skin` is the surface tension, N/m.
    static double terminal(double metres, double gravity, double ball, double air, double skin, double viscosity=1.8e-5) {
        double v=1; for (int i=0;i<60;++i) {
            const double re=std::max(air*v*metres/viscosity,1e-6), eo=(ball-air)*gravity*metres*metres/skin, flat=1+.16*eo;
            const double cd=std::max(24/re*(1+.15*std::pow(re,.687)),.44)*flat; v=.5*v+.5*std::sqrt(4*gravity*metres*(ball-air)/(3*air*cd));
        } return v;
    }
    /// The common large drop: its skin holds it together against its own weight, so it grows as the root of skin over gravity. 2 mm on the Earth.
    static double drop(const Clime& c) { return c.kind==Clime::Methane ? .0045 : c.kind==Clime::Acid ? .0002 : std::clamp(.002*std::sqrt(9.80665/c.gravity),.0008,.006); }
    static double fallSpeed(const Clime& c, double snow) {
        if (c.kind==Clime::Methane) return terminal(drop(c),c.gravity,450,c.density,.017,6.2e-6);
        if (c.kind==Clime::Acid) return terminal(drop(c),c.gravity,1800,1.6,.07);
        const double wet=terminal(drop(c),c.gravity,1000,std::max(c.density,.01),.073), flake=1.1*std::sqrt(c.gravity/9.80665*1.2/std::max(c.density,.01));     // a flake is all drag
        return std::lerp(wet,flake,snow);
    }

    /// Loss of light, 1/m. Rain: twice the area of the drops of Marshall and Palmer (1948), .365 R^.63 a kilometre. Snow of the same water hides ten times more.
    static double thickRain(double mmh) { return mmh<=0 ? 0 : 3.65e-4*std::pow(mmh,.63); }
    static double thickSnow(double mmh) { return mmh<=0 ? 0 : 3.6e-3*std::pow(mmh,.7); }
    /// Fog one sees 150 m through, dust 400 m: what is one fiftieth as strong as white is lost.
    static double thickFog(double fog) { return 3.912/150*fog; }
    static double thickDust(double dust) { return 3.912/400*dust; }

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

    /// Wind of a hurricane, m/s, at a distance from its middle: calm in the eye, fiercest under the wall, dying away as the root and a little of it (Holland 1980,
    /// with the shape of a common strong one). Wind round a tornado: a turning core and free air round it (Rankine).
    static double gale(double metres, double eye) { const double r=metres/eye; return r<1.25 ? 3+57*std::pow(r/1.25,3) : 3+57*std::pow(r/1.25,-.62)*(1-ramp(18,28,r)); }
    static double twister(double metres, double core) { const double r=metres/core; return 75*(r<1 ? r : 1/r); }

    /// Everything at once. amount, top: the cloud overhead; below -1: it is not known, then nothing falls.
    static Weather at(const Clime& c, Wish wish, double amount, double top, double groundC, double fogged, double ls) {
        Weather w; if (c.kind==Clime::None) { w.wind=0; return w; }
        w.wind=c.kind==Clime::Methane ? .5 : c.mars ? 7 : c.kind==Clime::Acid ? 1 : 4;
        w.cover=std::clamp(amount,0.,1.);
        if (c.kind==Clime::Dust) {
            w.dust=wish==Wish::Dust ? 1 : 0; if (w.dust>0) w.wind=c.mars ? 24 : 17; (void)ls; return w;
        }
        if (c.kind==Clime::Methane) { w.fall=wish==Wish::Fall ? .6 : wish==Wish::Storm ? 1 : 0; if (w.fall>0) w.wind=1.2; }
        else if (c.kind==Clime::Acid) w.fall=.12;
        else {
            // A chosen rain waits for its cloud as well, but does not depend on how the noise tore it.
            const double own=amount<-1 ? 0 : pour(amount,top), sure=amount<-1 ? 0 : ramp(.1,.6,amount);
            w.fall=wish==Wish::Clear || wish==Wish::Fog || wish==Wish::Dust || wish==Wish::Cloudy ? 0 : wish==Wish::Fall ? std::max(.42*sure,std::min(own,.6)) : wish==Wish::Storm ? std::max(.85*sure,own) : wish==Wish::Tornado ? .10*sure : own;
            w.snow=flakes(groundC);
            // Thunder needs towers of ice over warm ground.
            w.storm=wish==Wish::Storm || wish==Wish::Tornado ? sure*(1-w.snow*.7) : wish==Wish::Hurricane ? .5*own : wish==Wish::Real ? own*ramp(.62,.9,top)*ramp(8,20,groundC) : 0;
            w.fog=wish==Wish::Fog ? 1 : wish==Wish::Real ? fogged*(w.fall>.02 ? 0 : 1) : 0;
            w.dust=wish==Wish::Dust ? 1 : 0;
            w.wind=w.fog>.3 ? 1 : w.dust>0 ? 17 : 4+6*w.fall+7*w.storm;
        }
        w.mmh=rate(w.fall); w.speed=fallSpeed(c,w.snow); w.sizeMm=std::lerp(drop(c)*1000,4.,c.kind==Clime::Water ? w.snow : 0);
        return w;
    }
};

/// What the weather leaves on the ground: water that soaks in and dries, a fresh white cover. Told in seconds of the one who looks: a real ground takes minutes to
/// get wet and hours to dry, nobody would see either.
struct Soaked {
    double wet=0, white=0;
    /// True while something changes that can be seen.
    bool step(const Weather& w, double dt) {
        const double rain=w.fall*(1-w.snow), flakes=w.fall*w.snow, a=wet, b=white;
        const double soaked=std::clamp(rain*3,0.,1.); wet+=(soaked-wet)*(1-std::exp(-dt/(soaked>wet ? 7 : 40)));
        const double lies=w.snow>.5 ? std::clamp(flakes*2.2,0.,.95) : 0; white+=(lies-white)*(1-std::exp(-dt/(lies>white ? 18 : 40)));
        if (soaked==0 && wet<.002) wet=0;
        if (lies==0 && white<.002) white=0;
        return std::fabs(wet-a)+std::fabs(white-b)>1e-5;
    }
};

} // namespace genesis::planet
