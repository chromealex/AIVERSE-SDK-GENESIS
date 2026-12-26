#pragma once
// How warm it is at one place of a planet of which the model has worked out the climate: by latitude, height, time of the year and hour. No renderer.
//
// THE ONE SOURCE for whoever asks: snow, leaves and grass of the season (Season.h), rain or flakes and the thermometer (World.cpp), which plants
// can live there (Ground.h, Wood.h). Its numbers are those of src/Biome.h, by which src/Globe.h has drawn the ice and the woods of the maps;
// globe.json keeps what it takes under `make.env`. Never a planet whose climate was measured. docs/seasons.md.
#include "../../src/Biome.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <span>

namespace genesis::planet {

struct Bands {
    static constexpr int kBands=18, kMonths=12, kNumbers=14;
    /// The bands of the model are means of coast and inland; inland a season swings half as much again (src/Globe.h, `swing`: .35 by the sea, .80 far from it).
    static constexpr double kInland=1.5;
    struct Year { double mean=15, warm=15, cold=15; };      // C at the level of the sea: of the year, of its warmest and its coldest month
    bool known=false, locked=false;
    aiverse::genesis::biome::Planet made; std::shared_ptr<const aiverse::genesis::biome::Yearly> all;                   // the planet as the model has it, for whoever asks src/Biome.h himself (Hourly.h)
    double lapse=6.5, beat=0;                               // C lost in a kilometre of height; half of what noon has over midnight under a clear sky, C

    /// make.env of globe.json: fourteen numbers, in the order of Herbs.h.
    static Bands of(std::span<const double> env) {
        Bands b; if (env.size()<std::size_t(kNumbers)) return b;
        namespace m=aiverse::genesis::biome; m::Planet p; auto& e=p.env; int k=0;
        for (auto* x:{&e.gravity_mg,&e.pressure_Pa,&e.oxygen_permille,&e.temperature_C,&e.light_permille,&e.red_permille,&e.ocean_permille,&e.rain_mm,&e.carbon_ppm,&e.locked,&p.tiltTenths,&p.dayHours,&p.orbitMilliAU,&p.eccentricityPermille}) *x=std::llround(env[std::size_t(k++)]);
        if (e.pressure_Pa<2000) return b;                   // so thin an air keeps no warmth: the ground goes by its star alone
        const auto c=m::climate(p); const auto y=m::year(p,c);
        for (int i=0;i<kBands;++i) {
            auto& row=b.month_[std::size_t(i)]; auto& o=b.year_[std::size_t(i)]; double sum=0; for (int n=0;n<kMonths;++n) sum+=double(y.land[std::size_t(i)][std::size_t(n)])/1000; o.mean=sum/kMonths; o.warm=-1e9; o.cold=1e9;
            for (int n=0;n<kMonths;++n) { row[std::size_t(n)]=o.mean+(double(y.land[std::size_t(i)][std::size_t(n)])/1000-o.mean)*kInland; o.warm=std::max(o.warm,row[std::size_t(n)]); o.cold=std::min(o.cold,row[std::size_t(n)]); }
        }
        b.lapse=std::clamp(6.5*double(e.gravity_mg)/1000,1.,10.); b.locked=c.locked; { const auto wet=m::rains(p,c,y); for (int i=0;i<kBands;++i) { auto& r=b.rain_[std::size_t(i)]; r=0; for (const auto x:wet[std::size_t(i)]) r+=double(x); } b.made=p; b.all=std::make_shared<const m::Yearly>(m::Yearly{c,y,wet}); } b.beat=c.locked ? 0 : std::min(double(c.diurnalMilliC)/2000,20.); b.known=true; return b;
    }
    /// Degrees from the equator; where one side always faces the star, 90 under it and -90 on the far side of the night.
    double parallel(Vec d) const { return locked ? std::asin(std::clamp(d.x,-1.,1.))*180/kPi : latitude(d); }
    Year year(double lat) const { int i; double k; cell(lat,i,k); const auto &a=year_[std::size_t(i)], &b=year_[std::size_t(i+1)]; return {a.mean+(b.mean-a.mean)*k,a.warm+(b.warm-a.warm)*k,a.cold+(b.cold-a.cold)*k}; }
    /// Rain of a year on a parallel, mm.
    double rain(double lat) const { int i; double k; cell(lat,i,k); return rain_[std::size_t(i)]+(rain_[std::size_t(i+1)]-rain_[std::size_t(i)])*k; }
    /// Mean of these weeks at the level of the sea; ls: longitude of the star, degrees from the northern spring.
    double season(double lat, double ls) const {
        int i; double k; cell(lat,i,k); double x=(ls-15)/30; x-=kMonths*std::floor(x/kMonths); const int m=std::min(int(x),kMonths-1), n=(m+1)%kMonths; const double q=x-m;
        const auto at=[&](int j) { const auto& r=month_[std::size_t(j)]; return r[std::size_t(m)]+(r[std::size_t(n)]-r[std::size_t(m)])*q; }; return at(i)+(at(i+1)-at(i))*k;
    }
    /// The same `high` metres over the sea.
    double at(Vec d, double high, double ls) const { return season(parallel(d),ls)-lapse*1e-3*std::max(high,0.); }
    /// What the hour adds. sun: towards the star, of the planet's axes; cover: share of the sky under clouds; water hardly feels a day.
    /// It is warmest two hours after noon; in the polar night and day there is little between the hours.
    double hour(Vec d, Vec sun, double cover, bool water) const {
        const double lat=latitude(d)*kPi/180, dec=latitude(sun)*kPi/180, late=(longitude(d)-longitude(sun)-30)*kPi/180;
        return beat*std::max(0.,std::cos(lat)*std::cos(dec))*std::cos(late)*(1-.6*std::clamp(cover,0.,1.))*(water ? .15 : 1);
    }
private:
    // The lowest row is the south; on a locked planet, whose bands go from the star to the night, the night.
    std::array<std::array<double,kMonths>,kBands> month_{}; std::array<Year,kBands> year_{}; std::array<double,kBands> rain_{};
    void cell(double lat, int& i, double& k) const { const double f=std::clamp(((locked ? -lat : lat)+85)/10,0.,double(kBands-1)); i=std::min(int(f),kBands-2); k=f-i; }
};

} // namespace genesis::planet
