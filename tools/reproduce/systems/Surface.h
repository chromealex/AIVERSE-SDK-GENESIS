// GPU-TWIN: exempt — optional offline pointwise illumination reference.
#pragma once
#include "Weather.h"
#include <iomanip>
#include <sstream>
#include <locale>
#include <limits>
#include <string_view>

namespace systems {
struct Frame {
    Vec north,zero,east;
    Frame(Vec spin,Vec prime):north(unit(spin)),zero(unit(delta(prime,scaled(north,scalar(north,prime))))),
                              east(product(north,zero)) {}
    Vec normal(Vec local) const {
        return plus(scaled(north,local.z),plus(scaled(zero,local.x),scaled(east,local.y)));
    }
};

inline Vec localNormal(double z,double lon) {
    const double h=std::sqrt(1-z*z);
    return {h*std::cos(lon),h*std::sin(lon),z};
}

constexpr size_t width=16, size=width*width;
inline std::array<Vec,size> directions() {
    std::array<Vec,size> cells;
    for(size_t i=0;i<size;++i)
        cells[i]=localNormal(2*(i/width+.5)/width-1,2*pi*(i%width+.5)/width-pi);
    return cells;
}

struct Reading {
    double flux=0,par=0,uv=0,overlap=0,burst=0,burstUV=0,day=0;
    void add(const Reading& v) {
        flux+=v.flux;
        par+=v.par;
        uv+=v.uv;
        overlap+=v.overlap;
        burst+=v.burst;
        burstUV+=v.burstUV;
        day+=v.day;
    }
    void write(std::ostream& out,double divisor) const {
        for(double v:{flux,par,uv,overlap,burst,burstUV,day}) out<<','<<v/divisor;
    }
};
using Map=std::array<Reading,size>;
constexpr const char* fields=",flux_w_m2,par_m2_s,uv_w_m2,eclipse_w_m2,flare_w_m2,flare_uv_w_m2,day_fraction";

inline Reading receive(const Sky& sky,Vec normal) {
    // Pure colour ratios from Planck integrals. No habitable-zone fit
    // is extrapolated to the hotter transient.
    namespace sky5=kerr::radiation;
    using sky5::detail::tail;
    constexpr double kT=sky5::kB*9000;
    constexpr double nm=sky5::h*sky5::c*1e9/kT;
    static const double uv=(tail<3>(nm/400)-tail<3>(nm/100))/sky5::planckNorm;
    static const double par=(tail<2>(nm/700)-tail<2>(nm/400))/(sky5::planckNorm*kT);
    Reading v;
    for(const Star& a:sky.stars) {
        const auto& disc=sky.discs[a.body];
        const double mu=scalar(normal,disc.n);
        if (mu<=0) continue;
        const double visible=optics::visible(sky.discs,disc);
        const double factor=mu/(disc.distance*disc.distance);
        const double steady=factor*a.power*visible;
        const double flare=factor*a.burst*visible;
        if(visible>0) v.day=1;
        v.flux+=steady+flare;
        v.par+=steady*a.par+flare*par;
        v.uv+=steady*a.uv+flare*uv;
        v.overlap+=factor*(a.power+a.burst)*(1-visible);
        v.burst+=flare;
        v.burstUV+=flare*uv;
    }
    return v;
}

struct Archive {
    std::ostringstream scan,map,series,ages,stars;
    Archive() {
        for(auto* o:{&scan,&map,&series,&ages,&stars}) {
            o->imbue(std::locale::classic());
            o->precision(17);
        }
        scan<<"case,steps_per_day,bodies,stars,days,energy_error,momentum_error,total_heat_j,target_heat_j,"
              "x,y,z,wx,wy,wz,no_tide_xyz_au,no_tide_spin_rad_day,reference_f4,mean_pulse_j,"
              "max_pressure_npa,min_magnetopause_r,min_weak_r,eclipse_day"<<fields<<'\n';
        map<<"case,steps_per_day,kind,day,cell,lat_deg,lon_deg"<<fields<<'\n';
        series<<"case,steps_per_day,day,x,y,z,wx,wy,wz,tide_w_m2,ram_npa,quiet_npa,"
                "magnetopause_r,weak_r"<<fields<<'\n';
        ages<<"case,star,age_gyr,main_sequence_gyr,ratio,luminosity_w,fixed_path_f4,gough_ratio\n";
        stars<<"case,day,star,distance_au,visibility,quiet_normal_w_m2,flare_normal_w_m2,wind_npa\n";
    }
    void write(std::ostream& out) const {
        out<<"[scan]\n"<<scan.str()<<"[map]\n"<<map.str()<<"[series]\n"<<series.str()
           <<"[ages]\n"<<ages.str()<<"[stars]\n"<<stars.str();
    }
};

inline void writeMap(std::ostream& out,std::string_view name,double n,std::string_view kind,
                     double t,const Map& data,double divisor) {
    for(size_t i=0;i<size;++i) {
        out<<name<<','<<n<<','<<kind<<','<<t<<','<<i<<','
           <<std::asin(2*(i/width+.5)/width-1)*180/pi<<','<<360*(i%width+.5)/width-180;
        data[i].write(out,divisor);
        out<<'\n';
    }
}

inline void stellarAges(Archive& out,std::string_view name,const Sky& sky,const d::System& s,
                        const std::vector<double>& quiet,int count) {
    for(size_t j=0;j<sky.stars.size();++j) {
        const auto& a=sky.stars[j];
        const auto& b=s.bodies[sky.other[a.body]];
        const double life=lifetime(b.massSolar);
        // No post-main-sequence extrapolation or use of an evolved reference.
        if(life<4.57) continue;
        for(double t:{.1,.5,1.,2.,4.57,6.,8.,10.}) {
            if(t>life) continue;
            const double value=bright(b.massSolar,t);
            out.ages<<name<<','<<j<<','<<t<<','<<life<<','<<value<<','
                    <<4*pi*au*au*a.power*value<<','<<value*quiet[j]/(4*count)<<',';
            if(std::abs(b.massSolar-1)<1e-8 && t<=4.57)
                out.ages<<history::solar::luminosity(t*1000);
            out.ages<<'\n';
        }
    }
}

inline void run(Archive& out,std::string_view name,d::System s,int count,double dt,int stride,bool save) {
    d::System noTide=s;
    const auto normal=directions();
    Sky sky(s);
    std::vector<double> quiet(sky.stars.size());
    const auto energy=d::energy(s,true),momentum=d::momentum(s);
    const double eScale=energy==0?1:std::abs(energy), jScale=momentum==0?1:momentum;
    double de=0,dj=0,pulses=0,maxRam=0,best=-1,bestDay=0;
    size_t written=0;
    Map mean{},sample{},eclipse{};
    Reading total;
    const double n=1/dt;
    const double r=s.bodies[s.target].radiusSolar*radiusUnit;
    const double area=4*pi*r*r*au*au;
    for(int k=1;k<=count;++k) {
        d::step(s,dt,true);
        d::step(noTide,dt,false);
        const auto& b=s.bodies[s.target];
        const Frame frame(b.spin,b.prime);
        const double day=k*dt;
        sky.update(s,day,dt);
        pulses+=sky.emitted;
        maxRam=std::max(maxRam,sky.ram);
        de=std::max(de,std::abs((d::energy(s,true)+s.heat-energy)/eScale));
        dj=std::max(dj,std::abs((d::momentum(s)-momentum)/jScale));
        const bool scheduled=k==1 || k==count || k%stride==0;
        bool overlap=false;
        sky.project(s,b.position);
        for (auto& star:sky.stars)
            overlap|=optics::visible(sky.discs,sky.discs[star.body])<1;
        const bool emit=save && (scheduled || (name!="custom" && (overlap ||
                        sky.emitted>flareJ*1e-5 || sky.ram>1.01*sky.quietRam)));
        if (emit) {
            written+=sky.stars.size();
            check(written<=1000000,"too many stellar records, increase stride");
        }
        for(size_t j=0;j<sky.stars.size();++j) {
            const auto& star=sky.stars[j];
            const auto& a=sky.discs[star.body];
            const double visibility=optics::visible(sky.discs,a);
            const double q=visibility/(a.distance*a.distance);
            quiet[j]+=star.power*q;
            if(emit) out.stars<<name<<','<<day<<','<<j<<','<<a.distance<<','<<visibility<<','
                <<star.power*q<<','<<star.burst*q<<','<<wind(a.distance,day,star.peak)*1e9<<'\n';
        }
        Reading network;
        for(size_t i=0;i<size;++i) {
            const auto surface=frame.normal(normal[i]);
            sky.project(s,plus(b.position,scaled(surface,r)));
            sample[i]=receive(sky,surface);
            network.add(sample[i]);
            mean[i].add(sample[i]);
        }
        total.add(network);
        if(network.overlap>best) { best=network.overlap; bestDay=day; eclipse=sample; }
        if(save && k==1) writeMap(out.map,name,n,"first",day,sample,1);
        if(emit) {
            out.series<<name<<','<<n<<','<<day<<','<<b.position.x<<','<<b.position.y<<','<<b.position.z
                      <<','<<b.spin.x<<','<<b.spin.y<<','<<b.spin.z<<','<<b.powerW/area
                      <<','<<sky.ram*1e9<<','<<sky.quietRam*1e9<<','<<magnetopause(sky.ram)
                      <<','<<magnetopause(sky.ram,3.1e-6);
            network.write(out.series,size);
            out.series<<'\n';
        }
    }
    const auto& b=s.bodies[s.target];
    check(std::isfinite(total.flux+total.par+total.uv+de+dj),"invalid integrated state");
    const auto& other=noTide.bodies[s.target];
    double reference=0;
    for(double value:quiet) reference+=value/(4*count);
    writeMap(out.map,name,n,"mean",count*dt,mean,count);
    if(save) {
        if(best>0) writeMap(out.map,name,n,"shadow",bestDay,eclipse,1);
        stellarAges(out,name,sky,s,quiet,count);
    }
    out.scan<<name<<','<<n<<','<<s.bodies.size()<<','<<sky.stars.size()<<','<<count*dt
            <<','<<de<<','<<dj<<','<<s.heat*d::joules<<','<<b.heat*d::joules
            <<','<<b.position.x<<','<<b.position.y<<','<<b.position.z
            <<','<<b.spin.x<<','<<b.spin.y<<','<<b.spin.z
            <<','<<lengthOf(delta(b.position,other.position))<<','<<lengthOf(delta(b.spin,other.spin))
            <<','<<reference<<','<<pulses/sky.stars.size()<<','<<maxRam*1e9
            <<','<<magnetopause(maxRam)<<','<<magnetopause(maxRam,3.1e-6)<<','<<(best>0?bestDay:0);
    total.write(out.scan,double(count)*size);
    out.scan<<'\n';
}

inline void scan(std::ostream& out) {
    constexpr std::string_view names[]{"solar","kepler16","multi"};
    Archive a;
    for(int i=0;i<3;++i)
        for(int steps:{96,192}) run(a,names[i],d::setup(i),int(365.25*steps),1./steps,steps,steps==192);
    a.write(out);
}

inline void custom(std::istream& in,std::ostream& out) {
    int count=0,stride=0;
    double dt=0;
    check((in>>count>>dt>>stride) && count>0 && count<=4000000 && dt>0 && dt<=1 &&
          stride>0 && stride<=count && count/stride<=100000,"invalid sampling");
    auto s=d::load(in);
    check((in>>std::ws).eof(),"trailing data");
    Archive a;
    run(a,"custom",s,count,dt,stride,true);
    a.write(out);
}

inline void verify() {
    d::verify();
    const auto normal=directions();
    const Frame spin({0,0,1},{1,0,0}),quarter({0,0,1},{0,1,0});
    const Vec equator=localNormal(0,0);
    check(scalar(spin.normal(equator),{1,0,0})==1 &&
          scalar(quarter.normal(equator),{0,1,0})==1,"rotation longitude");
    const double tilt=23.44*pi/180;
    const Frame inclined({0,std::sin(tilt),std::cos(tilt)},{1,0,0});
    check(std::abs(scalar(inclined.normal({0,0,1}),{0,1,0})-std::sin(tilt))<1e-14 &&
          scalar(inclined.normal({0,0,-1}),{0,1,0})<0,"seasonal poles");
    for(int i=-8;i<=8;++i) for(int j=0;j<16;++j) {
        const auto source=localNormal(i/8.,pi*j/128);
        double total=0;
        for(auto v:normal) total+=std::max(0.,scalar(v,source));
        check(std::abs(4*total/size-1)<.02,"instantaneous sphere integral");
    }
    auto s=d::setup(0);
    Sky sky(s);
    sky.project(s,s.bodies[s.target].position);
    const auto ray=sky.discs[0].n;
    check(receive(sky,scaled(ray,-1)).flux==0 && receive(sky,ray).flux>1300,"night side");
    check(std::abs(magnetopause(64*wind(1,0,0,false))/magnetopause(wind(1,0,0,false))-.5)<1e-12,
          "dipole pressure scaling");
    check(std::abs(wind(2,0,0,false)/wind(1,0,0,false)-.25)<1e-12,"inverse square wind");
    check(bright(1,4.57)==1 && bright(1,.1)<1 && bright(1,8)>1,"stellar track");
    for(int n:{96,192}) {
        double energy=0;
        for(int i=1;i<=5*n;++i) energy+=fraction(double(i)/n,1./n,1.738);
        check(std::abs(energy-1)<1e-11,"flare normalization");
    }
}
} // namespace systems
