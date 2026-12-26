#pragma once
// The time of the year on a planet: snow, withered grass, bare and yellow trees, ice on the sea, frost on Mars. No renderer, no files.
// docs/world-viewer.md, "Времена года".
//
// `ls` is the longitude of the star as the planet sees it, degrees from its northern spring: 90 the northern summer, 180 the autumn,
// 270 the winter. Of the Earth the year is known month by month (tools/seasons/pack.py). Of Mars the edge of the frost of carbon
// dioxide is. Elsewhere a year is worked out from the tilt, the climate, the air and the length of the year; a planet that stands
// upright or keeps one side to its star has none. Where the model has the climate by latitude (Bands.h), the year goes by that:
// warmC of globe.json are the coldest and the hottest place of the map, and the coldest is a mountain top, not the pole.
#include "../../src/Coast.h"
#include "Bands.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace genesis::planet {

struct YearOf {
    enum Kind { None, Earth, Mars, Model } kind=None;
    double tiltDeg=0, coldC=-19, hotC=36, rainMm=0, pressurePa=101325, gravityG=1, days=365.25;       // days: of a year, 24 hours each
    Bands bands;                                                                                   // of a planet that the model has worked out
    const aiverse::genesis::Coast* coast=nullptr;                                                  // of such a one: how far its sea is (Hourly.h), nullptr: not known yet
    /// A year worth drawing: `locked` planets and those that stand upright have one season.
    static YearOf of(double tiltDeg, double coldC, double hotC, double rainMm, double pressurePa, double gravityG, double days, bool locked, bool earth, bool mars) {
        YearOf y{None,std::min(std::fabs(tiltDeg),180-std::fabs(tiltDeg)),coldC,hotC,rainMm,pressurePa,gravityG,days};
        // Snow is of water: where there is neither rain nor a warm day nothing can come and go.
        y.kind=earth ? Earth : mars ? Mars : locked || y.tiltDeg<3 || days<=0 || pressurePa<2000 || rainMm<20 || hotC<-5 || coldC>40 ? None : Model;
        return y;
    }
};

/// What the season is at one place, shares 0..1.
struct SeasonAt {
    double snow=0;          // of the ground that lies under it
    double wither=0;        // -1..1: grass drier than on the picture of the planet, below 0 greener
    double bare=0;          // leaves that have fallen, of trees that shed them
    double amber=0;         // of the leaves still there that have turned
};

class Season {
public:
    static constexpr int W=512, H=256, w=128, h=64;
    static constexpr double kLow=-1500, kStep=40, kDeep=1200;     // of the snow line: metres of its lowest value and of a unit; from the first snow to the last bare place
    /// For the video card, four bytes a cell, latitude from north, longitude from -180: the height where half of the ground is white;
    /// wither, 128 is none; bare and amber as shares of the wood there, evergreen trees and all.
    std::vector<std::uint8_t> map;
    /// Share of the sea under ice, a byte a cell. Empty: the year of the ice is not known, the planet keeps its own.
    std::vector<std::uint8_t> ice;
    double ls=-1;
    /// For which shores the map was made.
    const aiverse::genesis::Coast* coast() const { return planet.coast; }

    /// The Earth's year, seasons/earth.bin out of zlib. False: not that file.
    bool open(std::span<const std::uint8_t> raw) {
        if (raw.size()!=kBytes) return false;
        year.assign(raw.begin(),raw.end()); auto* p=year.data();
        const auto rows=[&](int wide, int high) { for (int y=0;y<high;++y) { std::uint8_t last=0; for (int x=0;x<wide;++x) last=*p=std::uint8_t(*p+last), ++p; } };
        for (int m=0;m<12;++m) rows(W,H);
        for (int m=0;m<12;++m) rows(W/2,H);
        for (int m=0;m<12;++m) rows(w,h);
        rows(W,H); rows(W,H); ls=-1; return true;
    }
    bool known() const { return !year.empty(); }

    /// Works out `map` and `ice` for a moment of the year. False: this planet has no seasons, or the year of the Earth is not here yet.
    bool at(const YearOf& y, double longitude) {
        if (y.kind==YearOf::None || (y.kind==YearOf::Earth && !known())) return false;
        ls=longitude-360*std::floor(longitude/360); planet=y; map.resize(std::size_t(W)*H*4); whole.resize(std::size_t(W)*H*2);
        if (y.kind==YearOf::Earth) earth(); else rings();
        return true;
    }
    /// The season of a place `high` metres over the sea, its trees as those that shed.
    SeasonAt here(Vec dir, double high) const {
        SeasonAt o; if (map.empty()) return o;
        const double u=(longitude(dir)/360+.5)*W-.5, v=(.5-latitude(dir)/180)*H-.5, fu=std::floor(u), fv=std::floor(v); double q[4]{};
        for (int j=0;j<2;++j) for (int i=0;i<2;++i) {
            const std::size_t c=std::size_t(std::clamp(int(fv)+j,0,H-1))*W+std::size_t(((int(fu)+i)%W+W)%W); const double k=(i ? u-fu : 1-u+fu)*(j ? v-fv : 1-v+fv);
            q[0]+=k*map[c*4]; q[1]+=k*map[c*4+1]; q[2]+=k*whole[c*2]; q[3]+=k*whole[c*2+1];
        }
        o.snow=std::clamp((high-kLow-q[0]*kStep)/kDeep+.5,0.,1.); o.wither=(q[1]-128)/127; o.bare=q[2]/255; o.amber=q[3]/255; return o;
    }

    /// Mean temperature of the air of this time of the year, `high` metres over the sea, C: rain or snow. NaN: not known.
    double warmth(Vec dir, double high) const {
        const auto& p=planet; if (map.empty() || p.kind==YearOf::None || p.kind==YearOf::Mars) return std::nan("");
        const double cx=(longitude(dir)/360+.5)*w-.5, cy=(.5-latitude(dir)/180)*h-.5;
        if (p.kind==YearOf::Earth) { const double a=heat(month_,cx,cy), b=heat((month_+1)%12,cx,cy); return a+(b-a)*part_-6.5e-3*high; }
        double t=0, then=0; if (made_.empty()) annual(latitude(dir)*kPi/180,t,then); else { const auto q=place(latitude(dir),shoreOf(dir),ls); t=q[0]; } return t-std::clamp(6.5*p.gravityG,1.,10.)*1e-3*high;
    }

    /// The Earth: 0..1 how near the soil is these weeks to all the water it can hold. NaN: not known.
    double damp(Vec dir) const {
        if (map.empty() || planet.kind!=YearOf::Earth) return std::nan("");
        const int x=std::clamp(int((longitude(dir)/360+.5)*W),0,W-1), y=std::clamp(int((.5-latitude(dir)/180)*H),0,H-1); const auto* soil=year.data()+12*W*H; const auto wet=[&](int m) { const int b=soil[m*(W*H/2)+y*(W/2)+x/2]; return double(x&1 ? b&15 : b>>4)/15*.45; };
        return std::clamp((wet(month_)*(1-part_)+wet((month_+1)%12)*part_)/.33,0.,1.);
    }

    /// Longitude of the star for a day of the Earth's year, days from the first of January 2000, noon; to a hundredth of a degree.
    static double lsOfDay(double n) {
        const double g=(357.528+.9856003*n)*kPi/180, l=280.46+.9856474*n+1.915*std::sin(g)+.02*std::sin(2*g); return l-360*std::floor(l/360);
    }
    /// How far north the star stands, degrees.
    static double declination(double tiltDeg, double ls) { return std::asin(std::clamp(std::sin(tiltDeg*kPi/180)*std::sin(ls*kPi/180),-1.,1.))*180/kPi; }
    /// The latitudes where the frost of Mars ends, south and north, degrees; 90: there is none beside the caps that stay.
    /// The widest caps, 50 N and 48 S: Piqueux et al. 2015, Icarus 251, 164. In between rounded values of the way the edge goes.
    static std::array<double,2> frost(double ls) {
        static constexpr double south[][2]={{0,86},{20,76},{50,62},{90,52},{130,48},{165,50},{180,54},{210,61},{240,70},{265,80},{285,87},{330,90},{360,86}},
                                north[][2]={{0,58},{20,64},{45,70},{65,76},{80,82},{95,90},{150,90},{170,82},{190,72},{225,61},{270,53},{310,50},{335,52},{360,58}};
        const auto on=[&](const auto& t) { std::size_t i=1; while (ls>t[i][0]) ++i; const double k=(ls-t[i-1][0])/(t[i][0]-t[i-1][0]); return t[i-1][1]+(t[i][1]-t[i-1][1])*k; };
        return {on(south),on(north)};
    }

private:
    static constexpr std::size_t kBytes=std::size_t(12)*(W*H+W*H/2+w*h)+2*W*H;
    std::vector<std::uint8_t> year, whole;       // whole: bare and amber of the trees that shed alone
    YearOf planet;

    static double ramp(double a, double b, double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3-2*x); }
    static std::uint8_t byte(double x) { return std::uint8_t(std::lround(std::clamp(x,0.,255.))); }
    /// Trees and grass live by the warmth of these weeks and by whether it comes or goes. t: C, rise: C in thirty days, drought -1..1.
    void put(std::size_t c, double snow, double line, double t, double rise, double drought, double shed) {
        const double comes=ramp(-3,3,rise);     // buds open later than leaves fall: at eleven degrees, against six
        const double bare=(1-ramp(4.5,8.5,t))*(1-comes)+(1-ramp(7,11.5,t))*comes, amber=(1-ramp(8,12.5,t))*(1-comes), cold=(1-ramp(-2,5,t))*(1-comes)+(1-ramp(0,7,t))*comes;
        map[c*4]=byte((line-kLow)/kStep); map[c*4+1]=byte(128+127*std::clamp(std::max(cold*.85*(1-snow*.3),0.)+drought*(1-cold),-1.,1.));
        map[c*4+2]=byte(bare*shed*255); map[c*4+3]=byte(amber*shed*255); whole[c*2]=byte(bare*255); whole[c*2+1]=byte(amber*255);
    }
    /// The height where half of the ground is white, for a share of snow at `high`: over warm plains only mountains are, under cold ones only gorges are not.
    static double line(double snow, double high, double t, double lapse) {
        const double own=high-(snow-.5)*kDeep, per=std::max(lapse,.5)*1e-3, over=high+(t+4)/per, under=high+(t-2)/per;
        return own+(1-ramp(0,.12,snow))*std::max(over-own,0.)-ramp(.88,1,snow)*std::max(own-under,0.);
    }
    int month_=0; double part_=0;       // the moment lies between the middles of two months of the Earth's year
    /// Temperature of a month at the level of the sea, C; x, y: cells of the coarse map.
    double heat(int month, double x, double y) const {
        const auto* p=year.data()+std::size_t(12)*(W*H+W*H/2)+month*w*h; const double fx=std::floor(x), fy=std::floor(y);
        const auto a=[&](int i, int j) { return double(p[std::clamp(int(fy)+j,0,h-1)*w+(int(fx)+i+w)%w]); };
        return ((a(0,0)*(1-x+fx)+a(1,0)*(x-fx))*(1-y+fy)+(a(0,1)*(1-x+fx)+a(1,1)*(x-fx))*(y-fy))*.5-70;
    }
    void earth() {
        // The months stand by their middles.
        static const std::array<double,13> middle=[] { std::array<double,13> a{}; double last=0; for (int m=0;m<13;++m) { a[std::size_t(m)]=lsOfDay(5493.5+m*30.4369); while (a[std::size_t(m)]<last) a[std::size_t(m)]+=360; last=a[std::size_t(m)]; } return a; }();      // from the middle of January 2015
        double q=ls; while (q<middle[0]) q+=360; int m=0; while (m<11 && q>=middle[std::size_t(m)+1]) ++m;
        const double k=std::clamp((q-middle[std::size_t(m)])/(middle[std::size_t(m)+1]-middle[std::size_t(m)]),0.,1.); const int n=(m+1)%12; month_=m; part_=k;
        const auto* snowy=year.data(); const auto* soil=snowy+12*W*H; const auto* high=soil+12*W*H/2+12*w*h; const auto* shed=high+W*H;
        ice.resize(std::size_t(W)*H);
        const auto wet=[&](int month, int x, int y) { const int b=soil[month*(W*H/2)+y*(W/2)+x/2]; return double(x&1 ? b&15 : b>>4)/15*.45; };
        const auto dry=[&](double s) { return 1-ramp(.09,.26,s); };
        for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
            const std::size_t c=std::size_t(y*W+x); const int a=snowy[std::size_t(m)*W*H+c], b=snowy[std::size_t(n)*W*H+c];
            const double up=high[c]*50.-1000, cx=(x+.5)*w/W-.5, cy=(y+.5)*h/H-.5, t0=heat(m,cx,cy), t1=heat(n,cx,cy), t=t0+(t1-t0)*k-6.5e-3*up;
            const double snow=((a>>4)*(1-k)+(b>>4)*k)/15; double mean=0; for (int i=0;i<12;++i) mean+=dry(wet(i,x,y))/12;
            ice[c]=byte(((a&15)*(1-k)+(b&15)*k)*17);
            put(c,snow,line(snow,up,t,6.5),t,t1-t0,dry(wet(m,x,y))*(1-k)+dry(wet(n,x,y))*k-mean,shed[c]/255.);
        }
    }
    /// Means of the star's light over a day at a latitude, as shares of its full strength.
    static double sun(double lat, double dec) {
        const double c=-std::tan(lat)*std::tan(dec), a=c>=1 ? 0 : c<=-1 ? kPi : std::acos(c); return (a*std::sin(lat)*std::sin(dec)+std::cos(lat)*std::cos(dec)*std::sin(a))/kPi;
    }
    /// Temperature at the level of the sea on a parallel now and thirty days on, of a planet of which only the climate is known.
    void annual(double lat, double& t, double& then) const {
        // The Earth's continents answer 100 W/m2 more with some nine degrees, a month late. Thick air is slower, a short year leaves no time.
        if (const auto& b=planet.bands; b.known) { const double deg=lat*180/kPi; t=b.season(deg,ls); then=b.season(deg,ls+360*30/std::max(planet.days,60.)); return; }
        const auto& p=planet; const double tilt=p.tiltDeg*kPi/180, slow=30*std::max(p.pressurePa/101325,.05), turn=2*kPi/p.days*slow, reply=1361*.09/std::sqrt(1+turn*turn), late=std::atan(turn)*180/kPi;
        const auto dec=[&](double l) { return std::asin(std::sin(tilt)*std::sin(l*kPi/180)); };
        double mean=0; for (int i=0;i<24;++i) mean+=sun(lat,dec(i*15))/24;
        const double calm=std::pow(std::fabs(std::sin(lat)),2.6), year=p.hotC+(p.coldC-p.hotC)*calm; t=year+reply*(sun(lat,dec(ls-late))-mean); then=year+reply*(sun(lat,dec(ls-late+360*30/std::max(p.days,60.)))-mean);
    }
    // Of a planet that the model has worked out: warmth and snow of every month by latitude and by how far the sea is, for the snow of a year lies and melts by both (biome::snows).
    static constexpr int kRows=37, kFars=5; static constexpr double kFar[kFars]{0,250,700,1800,5000};
    struct Month { float C=0, white=0; }; std::vector<Month> made_; Bands madeOf_;
    void make() {
        namespace m=aiverse::genesis::biome; const auto& b=planet.bands; if (!b.known || b.locked) { made_.clear(); return; }
        if (!made_.empty() && madeOf_.made.env.temperature_C==b.made.env.temperature_C && madeOf_.made.env.rain_mm==b.made.env.rain_mm && madeOf_.made.env.gravity_mg==b.made.env.gravity_mg && madeOf_.made.env.ocean_permille==b.made.env.ocean_permille && madeOf_.made.tiltTenths==b.made.tiltTenths) return;
        madeOf_=b; made_.resize(kRows*kFars*12);
        for (int y=0;y<kRows;++y) for (int k=0;k<kFars;++k) { const double lat=-90+5*y; const auto o=m::placeMonths(b.made,*b.all,lat,b.year(lat).mean,b.rain(lat),-1,kFar[k]); for (int n=0;n<12;++n) made_[std::size_t((y*kFars+k)*12+n)]={float(o.tempC[std::size_t(n)]),float(o.white[std::size_t(n)])}; }
    }
    /// Which column of the table a place has; where nobody knows the shores, that of the middle of a land.
    double shoreOf(Vec d) const { return planet.coast && !planet.coast->km.empty() ? column(planet.coast->from(latitude(d),longitude(d))) : 2; }
    static double column(double km) { if (km<=0) return 0; int k=0; while (k<kFars-2 && km>kFar[k+1]) ++k; return k+std::min((km-kFar[k])/(kFar[k+1]-kFar[k]),1.); }
    std::array<double,2> place(double lat, double shore, double when) const {
        const double v=std::clamp((lat+90)/5,0.,kRows-1.001); double x=(when-15)/30; x-=12*std::floor(x/12); const int y=int(v), k=std::min(int(shore),kFars-2), n=std::min(int(x),11); const double fy=v-y, fk=shore-k, fn=x-n; std::array<double,2> o{};
        for (int j=0;j<2;++j) for (int i=0;i<2;++i) for (int l=0;l<2;++l) { const double w_=(j ? fy : 1-fy)*(i ? fk : 1-fk)*(l ? fn : 1-fn); const auto& q=made_[std::size_t(((y+j)*kFars+k+i)*12+(n+l)%12)]; o[0]+=w_*double(q.C); o[1]+=w_*double(q.white); } return o;
    }
    /// Planets of which nothing but the climate is known: every parallel is alike, but for its shores.
    void rings() {
        const auto& p=planet; ice.clear();
        if (p.kind==YearOf::Mars) {
            const auto edge=frost(ls); for (int y=0;y<H;++y) {
                const double lat=(.5-(y+.5)/H)*180, in=std::fabs(lat)-(lat<0 ? edge[0] : edge[1]);
                for (int x=0;x<W;++x) {      // frost keeps to no height; the edge is torn, a degree or two
                    const double lon=(x+.5)/W*2*kPi, torn=1.1*std::sin(lon*3+1.7)+.8*std::sin(lon*7+lat*.06)+.4*std::sin(lon*17+lat*.11), q=std::clamp((in+torn)/3+.5,0.,1.);
                    const std::size_t c=std::size_t(y*W+x); map[c*4]=byte(255*(1-q)); map[c*4+1]=128; map[c*4+2]=map[c*4+3]=0; whole[c*2]=whole[c*2+1]=0; }
            }
            return;
        }
        make(); if (!made_.empty()) {
            const double on=ls+360*30/std::max(p.days,60.), lapse=std::clamp(6.5*p.gravityG,1.,10.); const bool shores=p.coast && !p.coast->km.empty();
            for (int y=0;y<H;++y) {
                const double lat=(.5-(y+.5)/H)*180; std::array<std::array<double,4>,kFars> row{}; for (int k=0;k<kFars;++k) { const auto a=place(lat,k,ls), b=place(lat,k,on); row[std::size_t(k)]={a[0],a[1],b[0],line(a[1],0,a[0],lapse)}; }
                for (int x=0;x<W;++x) {
                    const double c=shores ? column(p.coast->from(lat,(x+.5)*360/W-180)) : 2; const int k=std::min(int(c),kFars-2); const auto &a=row[std::size_t(k)], &b=row[std::size_t(k+1)]; const auto mix=[&](int i) { return a[std::size_t(i)]+(b[std::size_t(i)]-a[std::size_t(i)])*(c-k); };
                    put(std::size_t(y*W+x),mix(1),mix(3),mix(0),mix(2)-mix(0),0,.85);
                }
            }
            return;
        }
        for (int y=0;y<H;++y) {
            double t=0, then=0; annual((.5-(y+.5)/H)*kPi,t,then);
            const double snow=(1-ramp(-7,1.5,t))*ramp(20,250,p.rainMm);
            const double over=line(snow,0,t,std::clamp(6.5*p.gravityG,1.,10.));
            for (int x=0;x<W;++x) put(std::size_t(y*W+x),snow,over,t,then-t,0,.85);
        }
    }
};

} // namespace genesis::planet
