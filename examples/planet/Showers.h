#pragma once
// Rain that need not reach the ground: what it is made of, the layer it falls from, where the last drops dry up. The numbers come with the planet, field "precipitation"
// of its globe.json, worked out from what its air is made of; Venus has its own here. Without a renderer. docs/weather.md
#include <algorithm>
#include <cmath>
#include <string_view>

namespace genesis::planet {

struct Showers {
    enum Of { None, Water, Acid, Methane, Ammonia, CarbonDioxide };
    Of of=None;
    double baseM=0, topM=0;             // the layer, metres over the mean level
    double endM=0;                      // here the drops are gone; 0: they reach the ground
    double dropMm=2;                    // across a common drop
    double seeM=1000;                   // how far one sees inside the layer
    bool frozen=false;                  // flakes and crystals
    float color[3]={.92f,.95f,1.f};     // of the haze they make, linear

    static Of named(std::string_view s) { return s=="water" ? Water : s=="acid" ? Acid : s=="methane" ? Methane : s=="ammonia" ? Ammonia : s=="carbonDioxide" ? CarbonDioxide : None; }
    /// Venus. The lower and the middle clouds, their drops of 7 to 8 thousandths of a millimetre, and the thin haze under them down to 31 km: Knollenberg and Hunten 1980, J. Geophys. Res. 85, 8039;
    /// Titov et al. 2018, Space Sci. Rev. 214, 126. An optical depth of 6 to 12 over the three kilometres of the lower clouds leaves about a kilometre of sight.
    static Showers venus() { Showers s; s.of=Acid; s.baseM=47500; s.topM=56500; s.endM=31000; s.dropMm=.008; s.seeM=1200; s.color[0]=.93f; s.color[1]=.86f; s.color[2]=.66f; return s; }

    bool any() const { return of!=None && topM>baseM; }
    /// It dries up on its way.
    bool virga() const { return any() && endM>0; }
    /// Is an eye at this height among the clouds or under them, where any of it can be seen.
    bool sees(double high) const { return any() && high<topM+kEdge; }

    /// 0..1: how much of it falls past an eye so many metres over the mean level.
    double falls(double high) const {
        if (!any()) return 0;
        const double above=1-ramp(topM-.35*(topM-baseM),topM,high); return endM>0 ? above*std::pow(ramp(endM,baseM,high),1.5) : above;
    }
    /// Loss of light there, 1/m: the drops of the layer, and what is left of them below it.
    double loss(double high) const {
        if (!any()) return 0;
        const double full=3.912/std::max(seeM,50.), in=ramp(baseM-400,baseM+500,high)*(1-ramp(topM-500,topM+kEdge,high)), under=high<baseM+500 ? .012*(endM>0 ? ramp(endM,baseM,high) : 1) : 0;
        return full*std::max(in,under);
    }
private:
    static constexpr double kEdge=2500;
    static double ramp(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }
};

} // namespace genesis::planet
