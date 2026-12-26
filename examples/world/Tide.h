#pragma once
// The tide of a sea: how high the water stands over its mean level at a place and a date, from who goes round and past the body. No renderer, only numbers. docs/tides.md.
//
//   Tide t; t.set(radius, gravity, spin, raisers, jd);              // whoever pulls at the water: its GM and where it is, in axes that turn with the body; spin: radians a second, below zero to the west
//   t.step(place, altitude, ground, jd, milliseconds);              // each frame: a piece of the work, till done()
//   t.at(direction, jd)                                             // metres; the same place and date always give the same height
//
// The pull of a body falls with the cube of its distance and draws the water up under it and on the far side. That sets the forcing. What a coast sees of it is a wave: it runs over
// the bed of the sea with sqrt(g*depth), turns with the body (Coriolis), leans on the coasts and piles up in gulfs. So the linear long-wave equations with friction are worked out over
// the heights of the body itself, first for the whole ball on cells of two degrees, then for some five hundred kilometres round the eye on cells of eight. Both give for every
// place how much higher and how much later than the pull its water stands. Dates, distances and the lean of the orbit come in afterwards, so time may run at any speed and back.
#include "../planet/Tile.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdint>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace genesis::world {

class Tide {
public:
    using Vec=planet::Vec; using Wave=std::complex<double>;
    /// who: a number of the caller's. at: from the middle of the body to the one that pulls, metres, in the axes that turn with the body. year: days of the way round; faces: the body keeps one side to it.
    struct Raiser { int who=-1; double gm=0, year=1; bool faces=false; std::function<Vec(double jd)> at; };
    /// Metres over the mean sea of the ground at a direction, NAN: not known yet. Land that lies low and dry counts as above it.
    using Heights=std::function<double(Vec)>;

    static constexpr double kGive=.69;                      // 1+k-h: the ground goes up with the water, and what is raised pulls too (Earth, Love numbers .30 and .61)
    static constexpr double kOwn=.085;                      // the water's own pull on itself, a share of its slope (Accad & Pekeris 1978)
    static constexpr double kLeast=.002, kMost=20;          // m: whoever raises less is left out; no tide stands higher
    static constexpr double kEven=8;                        // days: a slower wave has time to stand as the pull has it

    void set(double radius, double gravity, double spin, std::vector<Raiser> raisers, double jd) {
        *this={}; radius_=radius; g_=gravity; spin_=spin;
        for (auto& r:raisers) { Pull p; p.r=std::move(r); if (weigh(p,jd)) pulls_.push_back(std::move(p)); }
        std::sort(pulls_.begin(),pulls_.end(),[](const Pull& a, const Pull& b) { return a.high>b.high; }); if (pulls_.size()>kPulls) pulls_.resize(kPulls);
        // Those that go round in nearly the same time share one wave: the Sun and the Moon.
        for (auto& p:pulls_) for (int m=1;m<=2;++m) {
            const double w=m*p.rate; int& to=p.wave[m-1]; to=-1; if (p.r.faces || std::fabs(w)<2*planet::kPi/kEven || p.high*p.usual[m-1]*.75<.004) continue;
            for (std::size_t k=0;k<waves_.size() && to<0;++k) if (waves_[k].m==m && std::fabs(waves_[k].w/w-1)<.08) to=int(k);
            if (to<0) { if (waves_.size()>=kWaves) continue; waves_.push_back({m,w,0}); to=int(waves_.size())-1; }
            waves_[std::size_t(to)].pull+=p.high*p.usual[m-1];
        }
        on_=!pulls_.empty();
    }
    void clear() { *this={}; }
    bool on() const { return on_; }
    /// Is all known that is to be known at this place?
    bool done() const { return !on_ || waves_.empty() || (whole_.ready() && (!near_ || near_->ready()) && !fresh_); }
    /// Metres the tide of the open water would rise without land and without delay, all that pull in one line.
    double pull() const { double h=0; for (const auto& p:pulls_) h+=p.high; return h*kGive; }
    std::size_t pulls() const { return pulls_.size(); }
    int who(std::size_t i) const { return i<pulls_.size() ? pulls_[i].r.who : -1; }
    double pull(std::size_t i) const { return i<pulls_.size() ? pulls_[i].high*kGive : 0; }

    /// A piece of the work. share: of the time of a picture it may take. altitude: only from low down the coast at hand is worked out by itself. dt: seconds since the last call, for what is newly known comes in softly.
    void step(Vec place, double altitude, const Heights& ground, double share, double dt, bool instant=false) {
        if (!on_ || waves_.empty()) return;
        const auto from=std::chrono::steady_clock::now(); const double ms=std::clamp(std::chrono::duration<double,std::milli>(from-worked_).count()*share,.5,60.); worked_=from; const auto late=[&] { return !instant && std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-from).count()>ms; };
        if (!whole_.made()) whole_.lay(radius_,g_,spin_,0,0,2*kDeg,2*kDeg,180,78,true);
        while (!whole_.ready() && !late()) if (!whole_.work(ground,waves_,nullptr)) break;
        if (whole_.ready()) {
            const double lat=std::asin(std::clamp(place.y,-1.,1.)), lon=std::atan2(-place.z,place.x);
            if (altitude<kNear && std::fabs(lat)<72*kDeg) {
                const Sea* last=fresh_ ? &*fresh_ : near_ ? &*near_ : nullptr;
                if (!last || last->apart(lat,lon)>kMoved*last->half() || (last->ready() && !fresh_ && (since_+=dt)>kAgain && last->changed(ground))) { since_=0; const double c=kCell/radius_; fresh_=std::make_unique<Sea>(); fresh_->lay(radius_,g_,spin_,lat,lon,c,c/std::cos(lat),64,64,false); }
            }
            while (fresh_ && !fresh_->ready() && !late()) if (!fresh_->work(ground,waves_,&whole_)) break;
            if (fresh_ && fresh_->ready() && (!near_ || blend_>=1)) { before_=std::move(near_); near_=std::move(fresh_); blend_=0; }
        }
        const double k=instant ? 1 : std::clamp(dt/kSoft,0.,1.); if (whole_.ready()) shown_=std::min(1.,shown_+k); if (near_) { blend_=std::min(1.,blend_+k); if (blend_>=1) before_.reset(); }
    }

    /// Metres over the mean sea.
    double at(Vec d, double jd) const {
        if (!on_) return 0;
        const double lat=std::asin(std::clamp(d.y,-1.,1.)), lon=std::atan2(-d.z,d.x); Wave z[kWaves]; for (std::size_t k=0;k<waves_.size();++k) z[k]=wave(k,lat,lon);
        double h=0; const double y=std::sin(lat), c=std::cos(lat); const Wave turn(std::cos(lon),std::sin(lon)), even[2]={turn*(2*y*c*.75*kGive),turn*turn*(c*c*.75*kGive)};
        for (const auto& p:pulls_) {
            const Say s=say(p,jd); h+=kGive*(3*y*y-1)*.25*(s.flat-p.mean.flat);
            for (int m=0;m<2;++m) h+=((p.wave[m]<0 ? even[m] : z[p.wave[m]])*(s.turn[m]-p.mean.turn[m])).real();
        }
        return std::clamp(h*(waves_.empty() ? 1 : shown_),-kMost,kMost);
    }
    /// The highest it stood in the hours before.
    double lately(Vec d, double jd, double hours=6) const { double h=at(d,jd); if (on_) for (int i=1;i<=12;++i) h=std::max(h,at(d,jd-hours/24*i/12)); return h; }
    /// How the water of a place answers the pull twice a day or once: times the open even tide, and degrees behind it. For tests and tables.
    std::pair<double,double> answer(Vec d, int m) const {
        const double lat=std::asin(std::clamp(d.y,-1.,1.)), lon=std::atan2(-d.z,d.x);
        for (std::size_t k=0;k<waves_.size();++k) if (waves_[k].m==m) { const Wave z=wave(k,lat,lon); return {std::abs(z),std::arg(z)/kDeg}; }
        return {0,0};
    }

private:
    static constexpr double kDeg=planet::kPi/180, kCell=8000, kNear=6e4, kMoved=.45, kAgain=25, kSoft=6;      // m of a cell round the eye; m up; share of half its width the eye may go; s
    static constexpr std::size_t kPulls=6, kWaves=6;

    // ---- who pulls. With the pull written in waves round the axis: 1.5*(cos^2 z-1/3) = flat part + once a day + twice a day.
    struct Say { double flat=0; Wave turn[2]{}; };
    struct Pull { Raiser r; double high=0, rate=0, usual[2]{}; Say mean; int wave[2]{-1,-1}; };      // high: m, at its mean distance; rate: radians a day it goes to the west; mean: what never changes and belongs to the level of the sea
    struct Beat { int m=2; double w=0, pull=0; };
    std::chrono::steady_clock::time_point worked_{};
    std::vector<Pull> pulls_; std::vector<Beat> waves_;

    Say say(const Pull& p, double jd) const {
        const Vec v=p.r.at(jd); const double d=planet::length(v); if (!(d>radius_)) return {};
        const double high=p.r.gm*radius_*radius_/(g_*d*d*d), y=v.y/d, c=std::hypot(v.x,v.z)/d; const Wave turn=c>1e-9 ? Wave(v.x/(d*c),v.z/(d*c)) : Wave(1);      // e^(-i longitude)
        return {high*(3*y*y-1),{turn*(high*2*y*c),turn*turn*(high*c*c)}};
    }
    bool weigh(Pull& p, double jd) const {
        constexpr int n=48; double high=0, once=0, twice=0; Say sum;
        for (int i=0;i<n;++i) { const Say s=say(p,jd+p.r.year*(i+.5)/n); sum.flat+=s.flat/n; for (int m=0;m<2;++m) sum.turn[m]+=s.turn[m]/double(n); const Vec v=p.r.at(jd+p.r.year*(i+.5)/n); const double d=planet::length(v); high+=p.r.gm*radius_*radius_/(g_*d*d*d)/n; once+=std::norm(s.turn[0])/n; twice+=std::norm(s.turn[1])/n; }
        if (!(high*kGive>kLeast) || !std::isfinite(high)) return false;
        p.high=high; p.usual[0]=std::sqrt(once)/high; p.usual[1]=std::sqrt(twice)/high; p.mean=sum; if (!p.r.faces) p.mean.turn[0]=p.mean.turn[1]=0;
        // How fast it goes over the sky: small steps, so that no turn is lost.
        const auto lon=[&](double t) { const Vec v=p.r.at(t); return std::atan2(-v.z,v.x); }; const double step=1e-3; double way=0; for (int i=0;i<16;++i) { const double t=jd+p.r.year*i/16; way+=std::remainder(lon(t)-lon(t+step),2*planet::kPi); }
        p.rate=way/(16*step); return true;
    }

    // ---- the wave over a piece of the ball
    class Sea {
    public:
        bool made() const { return nx_>0; }
        bool ready() const { return made() && wave_==count_; }
        double half() const { return ny_*dy_*.5; }
        double apart(double lat, double lon) const { return std::max(std::fabs(lat-lat_),std::fabs(std::remainder(lon-lon_,2*planet::kPi))*std::cos(lat_)); }
        void lay(double radius, double g, double spin, double lat, double lon, double dy, double dx, int nx, int ny, bool round) {
            radius_=radius; g_=g; spin_=spin; lat_=lat; lon_=lon; dy_=dy; dx_=dx; nx_=nx; ny_=ny; wide_=nx+2; round_=round; const auto n=std::size_t(nx*ny);
            deep_.assign(n,0); known_=0; wave_=0; count_=~std::size_t(0); step_=-1; cos_.resize(std::size_t(ny)); edge_.resize(std::size_t(ny+1)); for (int j=0;j<ny;++j) cos_[std::size_t(j)]=std::cos(latOf(j)); for (int j=0;j<=ny;++j) edge_[std::size_t(j)]=std::max(std::cos(latOf(j)-dy*.5),0.);
        }
        /// A row of depths or some steps of the wave. False: the ground is not known yet.
        bool work(const Heights& ground, const std::vector<Beat>& beats, const Sea* round) {
            count_=beats.size(); if (ready()) return false;
            if (known_<ny_) { if (!sound(ground,known_)) return false; if (++known_==ny_) seen(); return true; }
            if (step_<0) begin(beats[wave_],round);
            for (int i=0;i<4 && step_<steps_;++i) move(beats[wave_]);
            if (step_>=steps_) end();
            return true;
        }
        /// Has finer ground come that lays the shore elsewhere?
        bool changed(const Heights& ground) const {
            int off=0, all=0; for (int j=1;j<ny_;j+=4) for (int i=1;i<nx_;i+=4) { const double h=ground(dir(i,j)); if (std::isnan(h)) return false; ++all; off+=h<-kThin && deep_[at(i,j)]<=0 ? 1 : h>kThin && deep_[at(i,j)]>0; } return off*25>all;
        }
        /// False: no water of this piece near there.
        bool look(std::size_t k, double lat, double lon, Wave& out) const {
            if (!made() || k>=done_.size()) return false; const auto& z=done_[k]; const double x=(round_ ? wrap(lon-lon_,2*planet::kPi) : std::remainder(lon-lon_,2*planet::kPi))/dx_+(round_ ? 0 : nx_*.5)-.5, y=(lat-lat_)/dy_+ny_*.5-.5;
            const double y1=std::clamp(y,0.,ny_-1.); if (!round_ && (x<0 || x>nx_-1 || y<0 || y>ny_-1)) return false;
            const int i=int(std::floor(x)), j=std::min(int(y1),ny_-2); const double fx=x-i, fy=y1-j; Wave sum=0; double w=0;
            const auto add=[&](int a, int b, double part) { if (b<0 || b>=ny_ || (!round_ && (a<0 || a>=nx_))) return; const auto n=at(a,b); if (deep_[n]>0) { sum+=z[n]*part; w+=part; } };
            for (int q=0;q<4;++q) add(i+(q&1),j+(q>>1),(q&1 ? fx : 1-fx)*(q>>1 ? fy : 1-fy)+1e-6);
            // A place on land belongs to the water next to it.
            for (int r=1;r<=6 && w<1e-3;++r) { sum=0; w=0; for (int b=-r;b<=r+1;++b) for (int a=-r;a<=r+1;++a) { const double e=a-fx, n=b-fy; add(i+a,j+b,1/((e*e+n*n)*(e*e+n*n)+1e-3)); } }
            if (w<1e-3) return false; out=sum/w; return true;
        }
        double fade(double lat, double lon) const { const double a=apart(lat,lon)/half(); return 1-std::clamp((a-.6)/.3,0.,1.); }
    private:
        static constexpr double kThin=.3, kLow=4; static constexpr std::size_t kPond=40;                                  // m: less is a wet beach and no sea; the least depth a cell is worked out with
        static constexpr double kBed=.0025, kDeepDrag=1/(1.3*86400);              // friction on the bed; what the deep loses to waves inside it over rough ground (a third of all on Earth, Egbert & Ray 2000), set by the coasts in docs/tides.md
        double radius_=1, g_=1, lat_=0, lon_=0, dy_=1, dx_=1; int nx_=0, ny_=0, known_=0, step_=-1, steps_=0, turn_=0; bool round_=false; std::size_t wave_=0, count_=0; double dt_=0, force_=1, spin_=0;
        int wide_=2; std::vector<float> deep_, cos_, edge_, u_, v_, h_, hx_, hy_, push_, evenC_, evenS_, slowX_, slowY_; std::vector<Wave> sum_; std::vector<std::pair<std::size_t,Wave>> rim_; std::vector<std::vector<Wave>> done_;
        static double wrap(double a, double b) { return a-std::floor(a/b)*b; }
        std::size_t at(int i, int j) const { if (round_) i=(i%nx_+nx_)%nx_; return std::size_t(j*nx_+i); }
        double latOf(int j) const { return lat_+(j+.5-ny_*.5)*dy_; }
        double lonOf(int i) const { return lon_+(i+.5-(round_ ? 0 : nx_*.5))*dx_; }
        Vec dir(double i, double j) const { const double a=lat_+(j+.5-ny_*.5)*dy_, b=lon_+(i+.5-(round_ ? 0 : nx_*.5))*dx_; return {std::cos(a)*std::cos(b),std::sin(a),-std::cos(a)*std::sin(b)}; }
        // The mean of four looks: a strait narrower than a cell still lets some water through.
        bool sound(const Heights& ground, int j) {
            for (int i=0;i<nx_;++i) { double sum=0; int wet=0; for (int q=0;q<4;++q) { const double h=ground(dir(i+(q&1 ? .25 : -.25),j+(q>>1 ? .25 : -.25))); if (std::isnan(h)) return false; if (h<-kThin) { sum-=h; ++wet; } } deep_[at(i,j)]=wet>1 ? float(std::max(sum/wet,kLow)) : 0; }
            return true;
        }
        void seen() {
            const float most=round_ ? 6000 : 2500;      // round the eye the deep is all one height: shallower there, the steps may be longer
            for (auto& d:deep_) d=std::min(d,most);
            // A few wet cells shut in by dry ones are a bay whose mouth is narrower than a cell: they take the water of the sea next to them, see look().
            std::vector<char> known(deep_.size(),0); std::vector<std::pair<int,int>> all;
            for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) if (deep_[at(i,j)]>0 && !known[at(i,j)]) {
                all.assign(1,{i,j}); known[at(i,j)]=1; bool rim=false;
                for (std::size_t k=0;k<all.size();++k) { const auto [a,b]=all[k]; rim|=!round_ && (a==0 || b==0 || a==nx_-1 || b==ny_-1); for (int q=0;q<4;++q) { int x=a+(q==0)-(q==1); const int y=b+(q==2)-(q==3); if (round_) x=(x+nx_)%nx_; if (x<0 || x>=nx_ || y<0 || y>=ny_ || known[at(x,y)] || deep_[at(x,y)]<=0) continue; known[at(x,y)]=1; all.push_back({x,y}); } }
                if (!rim && all.size()<kPond) for (const auto& [a,b]:all) deep_[at(a,b)]=0;
            }
            const auto n=std::size_t(wide_*(ny_+2)); for (auto* v:{&hx_,&hy_}) v->assign(n,0); const auto between=[](float d, float e) { return d>0 && e>0 ? std::min((d+e)*.5f,2*std::min(d,e)) : 0; };
            for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) { const float d=deep_[at(i,j)]; if (i>0 || round_) hx_[in(i,j)]=between(d,deep_[at(i-1,j)]); if (j>0) hy_[in(i,j)]=between(d,deep_[at(i,j-1)]); }
            close(hx_); close(hy_);
        }
        /// The fields of the wave have a row and a column more on every side: where the piece runs round the ball these hold what lies past the seam, else nothing flows there.
        std::size_t in(int i, int j) const { return std::size_t((j+1)*wide_+i+1); }
        void close(std::vector<float>& f) const { if (round_) for (int j=0;j<ny_;++j) { f[in(-1,j)]=f[in(nx_-1,j)]; f[in(nx_,j)]=f[in(0,j)]; } }
        // The pull of one wave is a cosine that runs round the axis: cos(m*longitude+w*t).
        void begin(const Beat& b, const Sea* round) {
            const auto n=std::size_t(wide_*(ny_+2)); for (auto* v:{&u_,&v_,&h_,&push_,&evenC_,&evenS_,&slowX_,&slowY_}) v->assign(n,0); sum_.assign(n,0); rim_.clear(); force_=std::max(b.pull,.02); step_=0;
            float most=1, thin=1; for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) if (deep_[at(i,j)]>0) { most=std::max(most,deep_[at(i,j)]); thin=std::min(thin,cos_[std::size_t(j)]); }
            const double side=radius_*std::min(dy_,dx_*thin), beat=2*planet::kPi/std::fabs(b.w)*86400; turn_=std::max(32,int(std::ceil(beat/(.62*side/std::sqrt(g_*most))))); dt_=beat/turn_;
            steps_=turn_*std::max(round_ ? 5 : 4,int(std::ceil((round_ ? 6 : 2)*86400/beat))); if (double(steps_)*double(n)>kWork) steps_=std::max(turn_*2,int(kWork/double(n)/turn_)*turn_);
            for (int j=0;j<ny_;++j) { const double a=latOf(j), p=.75*kGive*force_*(b.m==2 ? std::cos(a)*std::cos(a) : std::sin(2*a)); for (int i=0;i<nx_;++i) { const double l=b.m*lonOf(i); evenC_[in(i,j)]=float(p*std::cos(l)); evenS_[in(i,j)]=float(p*std::sin(l)); } }
            if (!round_) for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) if ((i==0 || j==0 || i==nx_-1 || j==ny_-1) && deep_[at(i,j)]>0) { Wave z=0; if (round) round->look(wave_,latOf(j),lonOf(i),z); rim_.push_back({in(i,j),z*force_}); }
        }
        // Friction grows with the speed and changes slowly: it is worked out anew every eighth step. A closed side of a cell has none to give way to: its stream stays nothing.
        void rub() {
            const float slow=float(kDeepDrag*dt_), bed=float(kBed*dt_); const int d=wide_;
            for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) { const auto n=in(i,j);
                if (hx_[n]>0) { const float a=.25f*(v_[n]+v_[n-1]+v_[n+d]+v_[n+d-1]); slowX_[n]=1/(1+slow+bed*std::sqrt(u_[n]*u_[n]+a*a)/hx_[n]); }
                if (hy_[n]>0) { const float a=.25f*(u_[n]+u_[n+1]+u_[n-d]+u_[n-d+1]); slowY_[n]=1/(1+slow+bed*std::sqrt(v_[n]*v_[n]+a*a)/hy_[n]); } }
        }
        void move(const Beat& b) {
            const double way=(b.w<0 ? -1. : 1.)*2*planet::kPi*(step_%turn_)/turn_, grow=std::min(1.,double(step_)/turn_); const float c=float(std::cos(way)*grow), s=float(std::sin(way)*grow), own=float(1-kOwn), gy=float(g_*dt_/(radius_*dy_)); const int d=wide_, nx=nx_;
            if (step_%8==0) rub();
            float* const u=u_.data(); float* const v=v_.data(); float* const h=h_.data(); float* const q=push_.data(); const float* const ec=evenC_.data(); const float* const es=evenS_.data(); const float* const sx=slowX_.data(); const float* const sy=slowY_.data(); const float* const hx=hx_.data(); const float* const hy=hy_.data();
            for (std::size_t n=0;n<h_.size();++n) q[n]=own*h[n]-ec[n]*c+es[n]*s;
            close(push_);
            const auto along=[&] { for (int j=0;j<ny_;++j) { const float gx=float(g_*dt_/(radius_*dx_*cos_[std::size_t(j)])), f=float(.5*spin_*std::sin(latOf(j))*dt_); const int o=int(in(0,j)); for (int n=o;n<o+nx;++n) u[n]=(u[n]+f*(v[n]+v[n-1]+v[n+d]+v[n+d-1])-gx*(q[n]-q[n-1]))*sx[n]; } close(u_); };
            const auto over=[&] { for (int j=1;j<ny_;++j) { const float f=float(.5*spin_*std::sin(latOf(j)-dy_*.5)*dt_); const int o=int(in(0,j)); for (int n=o;n<o+nx;++n) v[n]=(v[n]-f*(u[n]+u[n+1]+u[n-d]+u[n-d+1])-gy*(q[n]-q[n-d]))*sy[n]; } close(v_); };
            if (step_&1) { along(); over(); } else { over(); along(); }      // each with what the other has just become, by turns first
            for (int j=0;j<ny_;++j) { const float kx=float(dt_/(radius_*dx_*cos_[std::size_t(j)])), ky=float(dt_/(radius_*dy_*cos_[std::size_t(j)])), up=ky*edge_[std::size_t(j+1)], low=ky*edge_[std::size_t(j)]; const int o=int(in(0,j));
                for (int n=o;n<o+nx;++n) h[n]-=kx*(u[n+1]*hx[n+1]-u[n]*hx[n])+up*v[n+d]*hy[n+d]-low*v[n]*hy[n]; }
            for (const auto& [n,z]:rim_) h[n]=float((z*Wave(c,s)).real());
            if (step_>=steps_-turn_) { const Wave back(std::cos(way),-std::sin(way)); for (std::size_t n=0;n<h_.size();++n) sum_[n]+=back*double(h[n]); }
            ++step_;
        }
        void end() {
            std::vector<Wave> z(deep_.size()); for (int j=0;j<ny_;++j) for (int i=0;i<nx_;++i) z[at(i,j)]=sum_[in(i,j)]*(2./turn_/force_);
            done_.push_back(std::move(z)); ++wave_; step_=-1; if (ready()) { for (auto* v:{&u_,&v_,&h_,&push_,&evenC_,&evenS_,&slowX_,&slowY_,&hx_,&hy_}) std::vector<float>().swap(*v); std::vector<Wave>().swap(sum_); }
        }
        static constexpr double kWork=2.4e8;
    };

    Wave wave(std::size_t k, double lat, double lon) const {
        Wave z=0; whole_.look(k,lat,lon,z); const auto in=[&](const Sea* s) { Wave w; if (!s || !s->look(k,lat,lon,w)) return z; const double f=s->fade(lat,lon); return z*(1-f)+w*f; };
        if (!near_) return z; const Wave now=in(near_.get()); return blend_>=1 ? now : in(before_.get())*(1-blend_)+now*blend_;
    }
    double radius_=1, g_=1, spin_=0, shown_=0, blend_=1, since_=0; bool on_=false; Sea whole_; std::unique_ptr<Sea> near_, fresh_, before_;
};

} // namespace genesis::world
