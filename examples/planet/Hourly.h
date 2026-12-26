#pragma once
// The weather of the place under the eye by its hour, its season and its lie, out of the model of the planet itself (src/Biome.h, src/Daily.h, src/Hours.h). No renderer.
// The heights of the planet say how far the sea is (src/Coast.h). It is worked out a piece a frame: a day of the air over the ground costs about a millisecond.
// Only where the climate of a planet was worked out (Bands.h); the Earth and Mars keep what was measured. docs/weather.md, "Из расчёта планеты".
#include "../../src/Coast.h"
#include "../../src/Hours.h"
#include "Weather.h"
#include "Wetness.h"
#include "Bands.h"
#include <array>
#include <functional>
#include <vector>

namespace genesis::planet {

class Hourly {
public:
    using Coast=aiverse::genesis::Coast; using Now=aiverse::genesis::hours::Now; static constexpr int kCoast=128;
    /// Of a band of latitude: how much more cloud there is these weeks than in the mean of the year, and how that goes with the hour, about noon and about six in the evening.
    struct Band { float more=0, noon=0, evening=0, spare=0; };
    /// A body with a climate of its own. False: there is none, everything goes by the rules of Weather.h.
    bool take(int body, const Bands& bands, double radiusM) {
        if (body==body_) return known(); body_=body; coast_={}; wet_.clear(); row_=0; row2_=-1; ready_=false; part_=0; bands_=bands; radius_=radiusM; ls_=-1e9; skies_=0; return known();
    }
    bool known() const { return bands_.known; }
    int body() const { return body_; }
    const Coast& coast() const { return coast_; }
    bool ashore() const { return !coast_.km.empty(); }
    /// The heights of the planet, some rows a call. high(place, metres over the sea): false while there is nothing to read. sea: has it one. True on the call that ends it.
    bool shore(bool sea, const std::function<bool(Vec,double&)>& high) {
        dry_=!sea; if (!known() || ashore() || !sea) return false; constexpr int h=kCoast/2; wet_.resize(std::size_t(kCoast)*h);
        for (int n=0;n<8 && row_<h;++n,++row_) for (int x=0;x<kCoast;++x) { double up=0; if (!high(direction(90-(row_+.5)*180/h,(x+.5)*360/kCoast-180),up)) return false; wet_[std::size_t(row_*kCoast+x)]=up<0; }
        if (row_<h) return false; coast_=Coast::of(kCoast,radius_/1000,[&](double lat, double lon) { return wet_[std::size_t(std::clamp(int((90-lat)*h/180),0,h-1)*kCoast+std::clamp(int((lon+180)*kCoast/360),0,kCoast-1))]!=0; }); ready_=false; part_=0; return true;
    }
    /// Once a frame. dir: the place; high: of its ground over the sea, m; ls: longitude of the star. One piece of the work is done.
    void step(Vec dir, double high, double ls) {
        namespace m=aiverse::genesis; if (!known()) return; high=std::max(high,0.);
        if (part_==0 && (!ready_ || length(dir-at_)*radius_>3e4 || std::fabs(high-high_)>250 || std::fabs(std::remainder(ls-ls_,360.))>4)) {
            at_=dir; high_=high; ls_=ls; const double lat=bands_.parallel(dir), km=dry_ ? Coast::kFar : ashore() ? std::max(coast_.from(latitude(dir),longitude(dir)),0.) : -1, rain=bands_.rain(lat);
            next_=m::biome::placeMonths(bands_.made,*bands_.all,lat,bands_.year(lat).mean-bands_.lapse*1e-3*high,rain,km<0 ? Bands::kInland : -1,km,high); double x=(ls-15)/30; x-=12*std::floor(x/12); month_=std::min(int(x),11); share_=x-month_; part_=1; return;
        }
        if (part_==0) { bands(ls); return; }
        if (part_<=2) { pair_[std::size_t(part_-1)]=m::hours::day(next_.days[std::size_t((month_+part_-1)%12)]); ++part_; return; }
        year_=next_; for (int i=0;i<2;++i) shown_[std::size_t(i)]=pair_[std::size_t(i)]; of_=month_; mix_=share_; ready_=true; part_=0;
    }
    bool ready() const { return ready_; }
    /// The place at an hour of its day, 0..24, 12: the star stands highest.
    Now at(double hour) const {
        const auto a=shown_[0].at(hour), b=shown_[1].at(hour); const auto k=[&](double p, double q) { return p+(q-p)*mix_; };
        return {k(a.airC,b.airC),k(a.skinC,b.skinC),k(a.windMps,b.windMps),k(a.stirredM,b.stirredM),k(a.dewC,b.dewC),k(a.damp,b.damp),k(a.heaps,b.heaps)};
    }
    /// The air at the ground for what it wets and dries (Wetness.h). up: sine of the height of the star; cover: of the sky.
    Wetness::Air air(double hour, double up, double cover, double stray) const {
        const auto& p=year_.days[std::size_t(of_)]; auto a=Wetness::of(shown_[0],p,hour,up,cover,stray), b=Wetness::of(shown_[1],p,hour,up,cover,stray); const auto k=[&](double& x, double y) { x+=(y-x)*mix_; };
        k(a.airC,b.airC); k(a.dewC,b.dewC); k(a.windMps,b.windMps); return a;
    }
    double cloud() const { return year_.days[std::size_t(of_)].cloud; }
    /// The luck of a night holds over a hundred kilometres and passes into that of the next one at noon.
    static double luck(Vec dir, double day, std::uint64_t what) {
        const double lat=latitude(dir), lon=longitude(dir); const auto y=std::int64_t(std::floor(lat+90)), x=std::int64_t(std::floor((lon+180)*std::max(std::cos(lat*kPi/180),.05))), d=std::int64_t(std::floor(day+lon/360-.5));
        return WeatherRules::chance(std::uint64_t(y)*0x9E3779B97F4A7C15ull+std::uint64_t(x)*0xD1B54A32D192ED03ull+std::uint64_t(d)*0x94D049BB133111EBull+what*0xA24BAED4963EE407ull);
    }
    /// How much damper the air of that night is than the mean of these weeks, a factor: as in hours::fog.
    static double stray(Vec dir, double day) { const double k=std::clamp(luck(dir,day,2),1e-4,1-1e-4); return std::exp(.2*std::log(k/(1-k))/1.7); }
    double white() const { return year_.white[std::size_t(of_)]+(year_.white[std::size_t((of_+1)%12)]-year_.white[std::size_t(of_)])*mix_; }
    /// What an hour of this very day does to the weather of Weather.h: its wind, its fog, the warmth of its air. day: julian, for the luck of the day.
    Said said(Vec dir, double day, double hour) const {
        Said s; if (!ready_) return s; namespace h=aiverse::genesis::hours; const auto now=at(hour);
        const double calm=luck(dir,day,1), damp=luck(dir,day,2); s.on=true; s.airC=now.airC; s.gravityG=double(bands_.made.env.gravity_mg)/1000; s.wind=now.windMps*h::gust(calm);
        const double a=h::fog(shown_[0],hour,damp,calm), b=h::fog(shown_[1],hour,damp,calm); s.fogPerKm=h::fogPerKm(a+(b-a)*mix_); return s;
    }
    /// By bands of ten degrees from the south: clouds of these weeks and of the hours of a day. skies(): grows when they have changed.
    const std::array<Band,Bands::kBands>& sky() const { return sky_; }
    int skies() const { return skies_; }

private:
    // Clouds of the year stand on the map; a month with more rain than the mean pours more often, and the ground lifts heaps of cloud by day.
    // GIVEN(cloud-strays): how far the amount of cloud strays about its mean on the sheets of Clouds.h, by eye: it turns a share of time into an amount; replaced by the spread of the sheets themselves.
    static constexpr double kStrays=.42;
    // GIVEN(hourly-pour): it pours over seven hundredths of a planet, as over ours; heaps close four tenths of the sky at most; replaced by clouds that grow in the column of Daily.h.
    static constexpr double kPours=.07, kHeaps=.4;
    void bands(double ls) {
        namespace m=aiverse::genesis; if (bands_.locked) return; if (skies_ && std::fabs(std::remainder(ls-skyLs_,360.))<4 && row2_<0) return; if (row2_<0) { row2_=0; skyLs_=ls; }
        const int i=row2_++; const double lat=-85+10*i, rain=bands_.rain(lat); double x=(skyLs_-15)/30; x-=12*std::floor(x/12); const int n=std::min(int(x),11), k=(n+1)%12; const double q=x-n;
        const auto y=m::biome::placeMonths(bands_.made,*bands_.all,lat,bands_.year(lat).mean,rain); auto& b=made_[std::size_t(i)]; b={};
        const double month=y.rainMm[std::size_t(n)]*(1-q)+y.rainMm[std::size_t(k)]*q; if (rain>1) b.more=float(kStrays*m::hours::shift(kPours,std::clamp(kPours*month*12/rain,.002,.5)));
        const auto d=m::hours::day(y.days[std::size_t(q<.5 ? n : k)]); double c=0, s=0; for (int h=0;h<24;++h) { const double a=(h+.5-12)*kPi/12, v=d.at(h+.5).heaps-d.meanHeaps; c+=v*std::cos(a)/12; s+=v*std::sin(a)/12; }
        const double much=kStrays*2.5*kHeaps; b.noon=float(c*much); b.evening=float(s*much); if (row2_==Bands::kBands) { sky_=made_; row2_=-1; ++skies_; }
    }
    int body_=-1, row_=0, part_=0, month_=0, of_=0, row2_=-1, skies_=0; bool ready_=false, dry_=false; double radius_=6.371e6, high_=0, ls_=-1e9, share_=0, mix_=0, skyLs_=0; Vec at_{0,1,0};
    Bands bands_; Coast coast_; std::vector<std::uint8_t> wet_; aiverse::genesis::biome::PlaceYear next_, year_; std::array<aiverse::genesis::hours::Day,2> pair_, shown_; std::array<Band,Bands::kBands> sky_{}, made_{};
};

} // namespace genesis::planet
