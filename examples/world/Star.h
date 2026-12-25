#pragma once
// The body of a star close up: boiling granules, spots with fibrous penumbrae, faculae, the darkened limb, spicules,
// prominences and the corona. One layer from the whole disc down to a few kilometres. docs/world-viewer.md, "Солнце".
//
// Sizes, times and heat are measured ones (docs/world-viewer.md lists the sources); the places of the Sun's spots come from
// the map of SDO/HMI, everything finer is drawn. Real granules change in minutes, so time runs `pace` times faster here and
// the page has to say so. The corona is a million times fainter than the disc: it is shown brightened, and the page says that.
//
// Granules.h computes the granulation on a small square that repeats. The star is laid out in patches, each with its own turn
// and shift of that square; where patches meet, the higher gas wins, so a join is one more dark lane between granules.
#include "Granules.h"
#include "Volume.h"
#include <cstring>
#include <map>
#include <memory>

namespace genesis::world {

/// What the layer has to know of one star.
struct StarSpec {
    double radius=695700e3, kelvin=5772;
    double gravity=274;                     // m/s2; granules grow with the scale height of the gas, T/g
    double pace=60;                         // how many times faster than in nature the gas moves
    bool spots=true;                        // the measured map of spots; it belongs to the Sun
    bool gilded=true;                       // golden as pictures of the Sun are; false: the star's own colour, for stars are told apart by it
    std::uint32_t seed=1;                   // of the prominences
    double spin=0;                          // s, one turn: a star that spins fast is flattened by it, its poles are hotter; 0: too slow to show
    Vec face{0,0,0};                        // the middle of the brighter half of a star of two faces, own axes; how much brighter is its length
    double faceTurn=0;                      // s in which it goes round; 0: it stands in the star's axes
    float tint[3]{1,1,1};                   // light beside the Sun's, linear: GenesisStar.linear() of star.js, luminance 1
    /// Distance between granules, m: 1300 km on the Sun.
    double granule() const { return 1300e3*(kelvin/5772)*(274/gravity); }
    /// Time in which the pattern of granules changes, s: six minutes on the Sun, longer the wider they are.
    double turnover() const { return 360*std::sqrt(274/gravity)*std::sqrt(kelvin/5772); }
    /// Its light in Suns.
    double suns() const { return std::pow(radius/695700e3,2)*std::pow(kelvin/5772,4); }
    /// log10 of the gravity in cm/s2: 4.4 the Sun, 5.2 a red dwarf, 1..3 a giant, 8 a white dwarf.
    double logG() const { return std::log10(std::max(gravity,1e-4)*100); }
    /// Contrast of the granules against the Sun's: faint on red dwarfs, a little stronger on giants, none where the gas carries
    /// its heat as light, above some ten thousand kelvins. From the 3D models of Tremblay et al. (2013), arXiv:1307.2810.
    double boil() const {
        if (std::min(kelvin,5772.)==5772 && std::fabs(gravity-274)<1) return kelvin<5800 ? 1 : 1.05;
        static constexpr double at[][2]={{2400,.09},{3000,.12},{3500,.18},{4000,.30},{5000,.56},{5772,1},{6500,1.08},{7200,.95},{8000,.45},{9000,.12},{10000,0}};
        const double t=kelvin-600*(logG()-4.44)*(kelvin>9500 && logG()<6 ? 0 : 1); if (t<=at[0][0]) return at[0][1];
        for (std::size_t i=1;i<std::size(at);++i) if (t<at[i][0]) return std::lerp(at[i-1][1],at[i][1],(t-at[i-1][0])/(at[i][0]-at[i-1][0]));
        return 0;
    }
    /// Hot gas, 0..1: the disc is even and hardly darker at its edge.
    double hot() const { const double x=std::clamp((kelvin-6500)/5500,0.,1.); return x*x*(3-2*x); }
    /// A thick wind driven by the star's own light, 0..1: only the brightest hot stars have it.
    double wind() const { const double x=kelvin<9500 ? 0 : std::clamp((std::log10(suns())-3.2)/2.2,0.,1.); return x*x*(3-2*x); }
    /// Chromosphere and corona, 0..1: they need a boiling surface to feed them.
    /// Cool giants have none: beyond the dividing line of Linsky & Haisch (1979) a slow cold wind blows instead.
    double crown() const { return logG()>6 ? 0 : std::clamp((8200-kelvin)/1200,0.,1.)*std::clamp((logG()-.6)/2.6,.15,1.)*std::max(std::clamp((logG()-1.2)/1.2,0.,1.),std::clamp((kelvin-4700)/600,0.,1.)); }
    /// Share of the Sun's own size of spots, 0: none are drawn. The cooler the dwarf, the more of it they cover; where they lie nobody has seen.
    double freckles() const { return spots || logG()<3.6 || logG()>6 ? 0 : std::clamp((5700-kelvin)/2200,0.,1.); }
    /// Heat of a spot against the star's: Herbst et al. (2021), arXiv:2011.03761.
    double spotHeat() const { return std::clamp((-3.58e-5*kelvin*kelvin+1.0188*kelvin+239.3)/kelvin,.6,.95); }
    /// Fully convective dwarfs flare many times a day.
    bool flares() const { return kelvin<3050 && logG()>4.6 && logG()<6; }
};

struct StarQuality {
    int detail=3;               // octaves of the finest gas
    int fibre=8;                // samples along a filament to either side
    int march=28;               // steps through a prominence
    int stride=1;               // the granulation is computed every so many frames
    static StarQuality phone() { return {2,4,12,2}; }
};

class StarBody final : public Layer {
public:
    explicit StarBody(StarQuality q={}) : quality_(q) {}
    const char* name() const override { return "star"; }

    bool init(gfx::Device& dev) override {
        if (!dev.supports(gfx::PixelFormat::RGBA16F) || !dev.supportsRenderTargetPasses()) { error_="star: this backend cannot draw it yet"; return false; }
        const std::string head="#define DETAIL "+std::to_string(quality_.detail)+"\n#define FIBRE "+std::to_string(quality_.fibre)+"\n#define MARCH "+std::to_string(quality_.march)+"\n"+kPlaceGlsl+kView+kLensGlsl+kBlock+kShared;
        const std::string surface=head+kGas+kArches+kSurface;
        gfx::ShaderDesc s; s.glslVertex=kFullScreen; s.glslFragment=surface.c_str(); s.textureSlots=4; s.uniformSlots=4; s.label="star surface";
        surface_=dev.createShader(s);
        if (!surface_.valid()) { error_="star surface: "+dev.lastError(); return false; }
        gfx::PipelineDesc p; p.shader=surface_; p.indexType=gfx::IndexType::None; p.cull=gfx::CullMode::None; p.label="star surface";
        pipe_=dev.createPipeline(p);
        gfx::TextureDesc g; g.width=g.height=Granules::kSide; g.repeat=true; g.mipmaps=true; g.label="granules";
        pixels_.assign(std::size_t(Granules::kSide)*Granules::kSide*4,128); g.data=pixels_.data(); map_=dev.createTexture(g);
        const std::uint32_t none=0; gfx::TextureDesc n; n.width=n.height=1; n.data=&none; none_=dev.createTexture(n);
        ok_=pipe_.valid() && map_.valid() && none_.valid() && noise_.init(dev,64) &&
            around_.init(dev,"star surroundings",{head+kArches+kAround,2,4,{gfx::PixelFormat::RGBA16F},gfx::BlendMode::Premultiplied,true});
        if (!ok_) error_="star: "+dev.lastError()+noise_.error()+around_.error();
        return ok_;
    }
    void add(int body, const StarSpec& s) { Sun& q=suns_[body]; q=Sun{}; q.spec=s; q.shape=Drop::spinning(s); plant(q); }
    /// Another size or heat of the same star; its gas goes on.
    void change(int body, const StarSpec& s) { const auto i=suns_.find(body); if (i==suns_.end()) { add(body,s); return; } i->second.spec=s; if (s.spin>0) i->second.shape=Drop::spinning(s); plant(i->second); }
    void remove(int body) { suns_.erase(body); }
    /// A heavy neighbour: `to` metres from the star's centre in its own axes, gm: G times its mass, m3/s2. A close one draws the
    /// star out into a drop and gathers its wind; a far one changes nothing. Call it when it moves, before prepare().
    /// fill, 0..1: the two overflow their necks and share one surface, so far from the inner to the outer potential (Mochnacki & Doughty 1972);
    /// each of them then draws its own side of the neck. mate: the body of the neighbour, whose colour the gas takes on near the neck.
    void partner(int body, Vec to, double gm, double fill=0, int mate=-1) {
        const auto i=suns_.find(body); if (i==suns_.end()) return; Sun& s=i->second; const double far=length(to), own=s.spec.gravity*s.spec.radius*s.spec.radius;
        s.toward=to*(1/std::max(far,1.0)); s.mate=mate; const double q=gm/std::max(own,1.0);
        if (s.shape.spun) s.shape=Drop{};
        if (std::fabs(far/std::max(s.shape.apart,1.0)-1)<.002 && std::fabs(q/std::max(s.shape.q,1e-12)-1)<.002 && s.shape.radius==s.spec.radius && s.shape.fill==fill) return;
        s.shape=fill>0 ? Drop::contact(q,far,s.spec.radius,fill) : Drop::of(q,far,s.spec.radius);
    }
    /// Height of the drawn surface over the sphere of the star's radius along a unit vector of its own axes, m.
    /// The tops of granules count too: lower the eye would be inside the glowing gas and see nothing but its light.
    double swell(int body, Vec dir) const { const auto i=suns_.find(body); if (i==suns_.end()) return 0; const auto& s=i->second; if (!s.shape.on) return 260e3*s.spec.granule()/1300e3*std::min(1.,s.spec.boil()*1.6); return s.shape.reach(dir,s.toward)*s.shape.apart-s.spec.radius; }

    /// spots.bin (tools/solar/spots.py). Kept as it came, half a megabyte; the picture of 22 is made when the disc is large enough to show spots.
    bool file(gfx::Device& dev, const std::uint8_t* b, std::size_t size) override { packed_.assign(b,b+size); if (spots_.valid()) drop(dev,spots_); return spread(dev,true); }
    void rest(gfx::Device& dev, int body) override { if (suns_.count(body)) drop(dev,spots_); }
    /// check: only whether the file is whole.
    bool spread(gfx::Device& dev, bool check) {
        const std::uint8_t* b=packed_.data(); const std::size_t size=packed_.size();
        std::uint32_t h[6]; if (size<28 || std::memcmp(b,"SPT1",4)) { packed_.clear(); return false; }
        std::memcpy(h,b+4,24); const std::size_t side=h[4], piece=4+side*side*3;
        if (!side || side>256 || h[0]>16384 || h[3]>8192 || (size-28)/piece<h[5]) { packed_.clear(); return false; }
        if (check) return true;
        gfx::TextureDesc d; d.width=int(h[0]); d.height=int(h[3]); d.repeat=true; d.mipmaps=true; d.label="spots of the Sun";
        std::vector<std::uint8_t> all(std::size_t(h[0])*h[3]*4); const std::uint8_t* p=b+28;
        for (std::uint32_t i=0;i<h[5];++i,p+=piece) {
            const std::size_t x=(p[0]|p[1]<<8)*side, y=(p[2]|p[3]<<8)*side; if (x+side>h[0] || y+side>h[3]) return false;
            for (std::size_t j=0;j<side;++j) for (std::size_t k=0;k<side;++k) std::memcpy(&all[((y+j)*h[0]+x+k)*4],p+4+(j*side+k)*3,3);
        }
        d.data=all.data(); drop(dev,spots_); spots_=dev.createTexture(d);
        spotRow_[0]=float(h[2])/float(h[1]); spotRow_[1]=float(h[1])/float(h[3]); spotRow_[2]=float(h[0]);
        return spots_.valid();
    }

    /// The light of the star's disc in the picture, 1: white. The viewer lowers it as the disc grows, as a camera would.
    void exposure(float e) { exposure_=e; }
    /// How strongly the colours of hot and cold gas are drawn apart, 0: as the eye would see them, 1: as solar telescopes show them.
    void colour(float c) { colour_=c; }
    double pace(int body) const { const auto i=suns_.find(body); return i==suns_.end() ? 1 : i->second.spec.pace; }
    /// Its gas is there: the layer draws it. Till then the sky has to.
    bool shown(int body) const { const auto i=suns_.find(body); return i!=suns_.end() && i->second.ready; }
    /// Lets the gas run for so many seconds of the star at once, for stills.
    void run(double seconds) { ahead_=seconds; }
    /// For stills: the whole warming up in one frame.
    void instant(bool on) { instant_=on; }

    void prepare(gfx::Device& dev, const Frame& f) override {
        Sun* s=find(f); if (!s) return;
        asked_=true;
        if (s->spec.spots && !spots_.valid() && !packed_.empty() && f.pixels>30 && !spread(dev,false)) packed_.clear();
        const bool ready=noise_.step(dev,instant_ ? 1<<30 : 6);
        const double dt=std::min(double(f.dt),.1)*s->spec.pace+std::exchange(ahead_,0); s->age+=dt;
        // Cells of a planet-sized disc are far below a pixel: they boil only where they are seen.
        const double foot=2*std::tan(f.camera.fovY*.5)/f.height*std::max(f.altitude,1.0); const bool seen=foot<s->spec.granule()*1.5 && s->spec.boil()>0;
        int steps=0;
        if (gas_.unripe()) steps=instant_ ? gas_.unripe() : std::min(gas_.unripe(),24);
        else if (seen) { owed_+=dt/s->spec.turnover()*Granules::kLife/Granules::kTime; if (++beat_%quality_.stride==0 || instant_) { steps=int(owed_); owed_-=steps; if (!instant_) steps=std::min(steps,8); } }
        if (steps>0) { gas_.step(steps); gas_.pack(pixels_.data()); fresh_=true; }
        if (fresh_ && (seen || !gas_.unripe())) {
            gfx::TextureUploadDesc u; u.width=u.height=Granules::kSide; u.rowPitchBytes=Granules::kSide*4; u.slicePitchBytes=int(pixels_.size()); u.data=pixels_.data(); dev.updateTextureRegion(map_,u); fresh_=false;
        }
        s->ready=ready;
        block(*s,f);
    }
    void opaque(gfx::Device& dev, const Frame& f) override {
        Sun* s=find(f); if (!s || !s->ready) return;
        dev.setPipeline(pipe_); bind(dev,*s,f); dev.draw(3);
    }
    void blend(gfx::Device& dev, const Frame& f) override {
        Sun* s=find(f); if (!s || !s->ready) return;
        around_.use(dev); bind(dev,*s,f); dev.draw(3);
    }
    double ready() const override { return std::exchange(asked_,false) ? .5*noise_.share()+.5*gas_.share() : 1; }
    const std::string& error() const { return error_; }
    void shutdown(gfx::Device& dev) override {
        drop(dev,map_); drop(dev,none_); drop(dev,spots_); noise_.shutdown(dev); around_.shutdown(dev);
        if (pipe_.valid()) dev.destroyPipeline(pipe_);
        if (surface_.valid()) dev.destroyShader(surface_);
        pipe_={}; surface_={}; suns_.clear(); ok_=false;
    }

private:
    static constexpr int kLoops=5, kMarks=8;
    struct View { float lens[4]; float4 x, y, z; float clip[4]; float4 more; };
    struct Block { float4 eye, low, size, tint, heat, spot, time, at[5], loop[kLoops], arch[kLoops], kind, pull, form, mark[kMarks], flash, face, bond, other; };     // as kBlock
    struct Loop { Vec up; double turn=0, half=0, high=0, thick=0, kind=0; };
    // The shape of a star beside a heavy neighbour: a surface of equal potential of both and of their turning (Roche). Lengths
    // in distances between the two, potential in G times the star's mass over that distance.
    struct Drop {
        bool on=false, spun=false; double q=0, apart=0, radius=0, level=0, top=0, pull=1, fill=0, neck=0;
        double psi(Vec p, Vec to) const { return 1/length(p)+q*(1/length(p-to)-dot(p,to))+.5*(1+q)*(dot(p,p)-p.y*p.y); }
        double reach(Vec d, Vec to) const { double lo=.02, hi=top; if (const double a=dot(d,to); fill>0 && a*hi>neck) hi=neck/a; for (int i=0;i<40;++i) { const double m=(lo+hi)/2; (psi(d*m,to)>level ? lo : hi)=m; } return (lo+hi)/2; }
        double size() const { double v=0; constexpr int n=16; for (int i=0;i<n;++i) for (int j=0;j<2*n;++j) { const double y=(i+.5)*2/n-1, a=(j+.5)*std::numbers::pi/n, c=std::sqrt(1-y*y); v+=std::pow(reach({c*std::cos(a),y,c*std::sin(a)},{1,0,0}),3); } return std::cbrt(v/(2*n*n)); }
        static Drop of(double q, double apart, double radius) {
            Drop d; d.q=q; d.apart=apart; d.radius=radius; const double r=radius/std::max(apart,1.0); if ((q>0 ? q : 1)*r*r*r<.004) return d;
            // The neck between the two: beyond it gas falls to the neighbour, so the star cannot be larger.
            const Vec to{1,0,0}; double lo=.01, hi=.99; for (int i=0;i<50;++i) { const double x=(lo+hi)/2, g=-1/(x*x)+q*(1/((1-x)*(1-x))-1)+(1+q)*x; (g<0 ? lo : hi)=x; }
            d.on=true; d.top=lo; const double neck=d.psi({lo,0,0},to); double a=neck*1.0005, b=neck*4+4/r;
            for (int i=0;i<36;++i) { d.level=(a+b)/2; (d.size()>r ? a : b)=d.level; }
            const double far=d.reach({0,1,0},to); d.pull=1/(far*far); d.top=std::min(d.top,d.reach(to,to)*1.002); return d;
        }
        /// Both stars in one envelope. A place where no force is left lies between them and another behind the lighter one: the common surface
        /// is between their two potentials, so its size follows from the masses and the filling alone.
        static Drop contact(double q, double apart, double radius, double fill) {
            Drop d; d.on=true; d.q=q; d.apart=apart; d.radius=radius; const Vec to{1,0,0};
            const auto rest=[&](double lo, double hi) { const auto g=[&](double x) { const double w=x-1; return -x/std::pow(std::fabs(x),3)-q*(w/std::pow(std::fabs(w),3)+1)+(1+q)*x; }; const bool up=g(hi)>0; for (int i=0;i<60;++i) { const double x=(lo+hi)/2; ((g(x)>0)==up ? hi : lo)=x; } return (lo+hi)/2; };
            const double neck=rest(.01,.99), back=q<1 ? rest(1.01,3) : rest(-3,-.01), in=d.psi({neck,0,0},to), out=d.psi({back,0,0},to);
            d.level=std::lerp(in,out,std::clamp(fill,.01,.95)); d.neck=neck; d.fill=fill;
            // As far as its side of the surface goes: the back, the flank, the rim of the neck.
            d.top=1; double most=d.reach({-1,0,0},to), rim=0; for (double lo=0, hi=.6; hi-lo>1e-5;) { rim=(lo+hi)/2; (d.psi({neck,0,rim},to)>d.level ? lo : hi)=rim; }
            most=std::max({most,d.reach({0,0,1},to),std::hypot(neck,rim)}); d.top=most*1.01;
            // One scale of gravity for both, or the gas would change its light at the neck: the mean of what the two poles have.
            const double own=d.reach({0,1,0},to); double lo=.02, hi=1; for (int i=0;i<40;++i) { const double m=(lo+hi)/2; (d.psi({1,m,0},to)>d.level ? lo : hi)=m; } d.pull=std::sqrt(1/(own*own)*q/(lo*lo)); return d;
        }
        /// Turning alone, no neighbour: lengths in the radius at which a stone would circle the star in one turn of it.
        static Drop spinning(const StarSpec& s) {
            if (!(s.spin>0)) return {}; const double w=2*std::numbers::pi/s.spin; Drop d=of(0,std::cbrt(s.gravity*s.radius*s.radius/(w*w)),s.radius); d.spun=true; return d;
        }
    };
    struct Sun { StarSpec spec; Block block{}; std::array<Loop,kLoops> loops; std::array<Loop,kMarks> marks; Drop shape; Vec toward{1,0,0}; int mate=-1; double age=0; bool ready=false; };

    Sun* find(const Frame& f) { const auto i=suns_.find(f.body); return !ok_ || i==suns_.end() || f.pixels<kLeast ? nullptr : &i->second; }

    // Prominences stand where fields of opposite sign meet: beside the belts of spots and as long hedges nearer the poles.
    static void plant(Sun& s) {
        std::uint32_t h=s.spec.seed*747796405u+2891336453u;
        const auto next=[&] { h=h*1664525u+1013904223u; return double(h>>8)/double(1<<24); };
        for (int i=0;i<kLoops;++i) {
            Loop& l=s.loops[std::size_t(i)]; const bool hedge=i%2; const double lat=(next()>.5 ? 1 : -1)*(hedge ? 32+next()*22 : 8+next()*20), lon=(i+next()*.7)*360/kLoops;
            l.up=planet::direction(lat,lon); l.turn=(next()-.5)*1.6; const double k=s.spec.radius/695700e3;
            l.half=(hedge ? 70e6+next()*60e6 : 32e6+next()*30e6)*k; l.high=(hedge ? 24e6+next()*20e6 : 34e6+next()*46e6)*k; l.thick=(hedge ? 5e6 : 7e6)*k; l.kind=hedge;
        }
        // Spots of a cool dwarf: a few large ones and many small, at any latitude.
        const double most=s.spec.freckles();
        for (int i=0;i<kMarks;++i) { Loop& l=s.marks[std::size_t(i)]; l.up=planet::direction((next()-.5)*(i<3 ? 150 : 110),(i+next()*.8)*360*.618); l.half=most*(.03+.19/(1+i))*(.7+next()*.6); l.turn=next()*6.28; }
    }
    void block(Sun& s, const Frame& f) {
        Block& b=s.block; const StarSpec& q=s.spec;
        b.eye=pack(f.eye); b.eye.w=float(length(f.eye)-q.radius);     // not f.altitude: the viewer counts that from swell()
        b.low=pack(f.eye-Vec{double(b.eye.x),double(b.eye.y),double(b.eye.z)});
        const double t=s.age, cell=q.granule();
        b.low.w=float(cell); b.size={float(q.radius),float(cell*Granules::cells()),float(std::numbers::pi*q.radius/(24e6*cell/1300e3)),exposure_};
        b.size.z=std::max(6.f,std::round(b.size.z)); b.size.w=exposure_*kWhite*float(1+1.5*q.hot());
        // Bands of titanium oxide eat the green and blue of a cool giant: it is redder than a black body of its heat.
        const double oxide=std::clamp((4200-q.kelvin)/1300,0.,1.)*std::clamp((2.5-q.logG())/1.,0.,1.);
        const double g=std::max({double(q.tint[0]),double(q.tint[1]),double(q.tint[2]),.01}); b.tint={float(q.tint[0]/g),float(q.tint[1]/g*(1-.52*oxide)),float(q.tint[2]/g*(1-.72*oxide)),colour_};
        // Planck's law near the star's own heat: light of a wavelength goes as T to the power of hc/(kT) / wavelength.
        for (int i=0;i<3;++i) { const double um[3]={.61,.55,.465}, x=14387.77/(um[i]*q.kelvin); (&b.heat.x)[i]=float(x/(1-std::exp(-x))); }
        b.heat.w=float(cell/1300e3);
        b.spot={spotRow_[0],spotRow_[1],spotRow_[2],q.spots && spots_.valid() ? 1.f : 0.f};
        const auto turn=[](double v) { return float(v-std::floor(v)); };
        b.time={turn(t/420),turn(t/150),turn(t/900),float(std::fmod(t,86400*64.))};
        const double box[5]={1250e3,137e3,15.1e3,120e6,9.7e6};
        for (int i=0;i<5;++i) { const double w=box[i]*double(b.heat.w); b.at[i]={turn(f.eye.x/w),turn(f.eye.y/w),turn(f.eye.z/w),float(1/w)}; }
        for (int i=0;i<kLoops;++i) { const Loop& l=s.loops[std::size_t(i)]; b.loop[i]=pack(l.up,l.turn); b.arch[i]={float(l.half),float(l.high),float(l.thick),float(l.kind)}; }
        b.kind={float(q.boil()),float(q.hot()),s.shape.on ? 0.f : float(q.crown()),float(q.wind())};
        b.pull=pack(s.toward,s.shape.on ? 1 : 0); b.form={float(s.shape.q),float(s.shape.apart),float(s.shape.level),float(s.shape.top)};
        for (int i=0;i<kMarks;++i) b.mark[i]=pack(s.marks[std::size_t(i)].up,s.marks[std::size_t(i)].half);
        // A flare: up within a minute, out within ten or twenty; beside one of the spots.
        const double beat=t/2600, k=beat-std::floor(beat); const auto n=std::uint32_t(std::fmod(std::floor(beat),1e6))*2654435761u; const auto& m=s.marks[(n>>13)%5];
        const double blaze=q.flares() ? std::min(k/.03,1.)*std::exp(-k*7)*(.25+double(n>>22)/1024) : 0;
        b.flash={float(q.spotHeat()),float((n>>13)%5),float(blaze<.004 ? 0 : blaze),float(s.shape.on ? s.shape.pull : 1)};
        // The second of a pair in one envelope: the lighter star. Its neighbour's colour comes in towards the neck.
        const auto mate=suns_.find(s.mate); const StarSpec& other=s.shape.fill>0 && mate!=suns_.end() ? mate->second.spec : q; const double og=std::max({double(other.tint[0]),double(other.tint[1]),double(other.tint[2]),.01});
        b.bond={s.shape.fill>0 ? float(s.shape.neck) : 0.f,s.shape.q>1 ? 1.f : 0.f,float(other.kelvin/q.kelvin),float(s.shape.apart>0 ? other.radius/s.shape.apart : 0)}; b.other={float(other.tint[0]/og),float(other.tint[1]/og),float(other.tint[2]/og),0};
        const double two=length(q.face), way=q.faceTurn>0 ? std::fmod(f.julianDay*86400,q.faceTurn)/q.faceTurn*2*std::numbers::pi : 0, fc=std::cos(way), fs=std::sin(way);
        b.face=pack(two>0 ? Vec{q.face.x*fc+q.face.z*fs,q.face.y,q.face.z*fc-q.face.x*fs}*(1/two) : Vec{1,0,0},two);
    }
    void bind(gfx::Device& dev, const Sun& s, const Frame& f) {
        const Lens l=Lens::of(f); View v{};
        const double own=s.spec.gilded ? std::clamp((std::fabs(s.spec.kelvin-5772)-300)/900,0.,1.) : 1;     // the Sun of another age is no longer golden
        std::copy(l.wide,l.wide+4,v.lens); std::copy(l.clip,l.clip+4,v.clip); v.x=pack(l.x); v.y=pack(l.y); v.z=pack(l.z); v.more={2*l.wide[1]/float(f.height),turnOf(++tick_),float(own),float(std::lerp(1.,std::clamp((9000-s.spec.kelvin)/3500,0.,1.),own))};
        dev.setTexture(0,noise_.body()); dev.setTexture(1,noise_.soft()); dev.setTexture(2,map_); dev.setTexture(3,spots_.valid() ? spots_ : none_);
        dev.setUniforms(0,&v,sizeof v); dev.setUniforms(3,&s.block,sizeof s.block);
    }
    static float turnOf(std::uint32_t n) { return float(std::fmod(double(n)*.61803399,1.0)); }
    static constexpr float kWhite=.47f;      // light of the middle of the disc before the engine's tone curve, so that granules keep their shades
    static constexpr double kLeast=3;       // pixels of radius from which the layer draws the star instead of the sky

    StarQuality quality_;
    bool ok_=false, instant_=false, fresh_=false;
    mutable bool asked_=false;
    float exposure_=1, colour_=1, spotRow_[3]{0,1,1};
    double ahead_=0, owed_=0;
    std::uint32_t beat_=0, tick_=0;
    std::string error_;
    Granules gas_;
    std::vector<std::uint8_t> pixels_;
    Noise noise_;
    Program around_;
    gfx::ShaderHandle surface_;
    gfx::PipelineHandle pipe_;
    std::vector<std::uint8_t> packed_;
    gfx::TextureHandle map_, spots_, none_;
    std::map<int,Sun> suns_;

    static constexpr const char* kView=R"(
layout(std140) uniform U0 { vec4 uLens,uX,uY,uZ,uClip,uMore; };
in vec2 vUv;
)";
    static constexpr const char* kBlock=R"(
layout(std140) uniform U3 {     // U1 is the engine's
  vec4 sEye;      // the eye from the centre, rounded to floats; altitude
  vec4 sLow;      // what the rounding took away; distance between granules
  vec4 sSize;     // radius, side of the square of granules, rows of patches from pole to pole, exposure
  vec4 sTint;     // colour of the star; how far colours are drawn apart
  vec4 sHeat;     // powers of the temperature in red, green, blue light; granules against the Sun's
  vec4 sSpot;     // map of spots: first row, height of the whole map against it, width in pixels, is there one
  vec4 sTime;     // three circling phases, seconds
  vec4 sAt[5];    // the eye in the boxes of noise, 1/box: fine gas, finer, finest, network, spicules
  vec4 sLoop[5];  // prominences: place, turn
  vec4 sArch[5];  // half length, height, thickness, is it a hedge
  vec4 sKind;     // contrast of granules against the Sun's, hot even gas, chromosphere and corona, wind
  vec4 sPull;     // the way to a close heavy neighbour, is the star drawn out by it
  vec4 sForm;     // mass of the neighbour against the star's, metres between them, potential of the surface, its farthest point
  vec4 sMark[8];  // spots of other stars: place, radius in radians
  vec4 sFlash;    // heat of spots against the star's; a flare: beside which spot, how bright; gravity at the poles
  vec4 sFace;     // the middle of the brighter half of a star of two faces, how much brighter
  vec4 sBond;     // two stars in one envelope: distance to the neck, 0: they are apart; is this the lighter one, heat of the other against its own, the other's radius
  vec4 sOther;    // colour of the other
};
)";
    static constexpr const char* kShared=R"(
uniform highp sampler3D tex0,tex1; uniform sampler2D tex2,tex3;
#define uGas tex0
#define uWide tex1
#define uCells tex2
#define uSpots tex3
// Metres to a sphere of radius R+h around the star; below 0: missed.
float shell(vec3 d,float h){ float b=dot(sEye.xyz,d), a=sEye.w-h, q=b*b-a*(sEye.w+h+2.*sSize.x); if(q<0.||b>0.&&a>0.) return -1.; return a>0.?a*(sEye.w+h+2.*sSize.x)/(-b+sqrt(q)):-b+sqrt(q); }
// The star drawn out into a drop. Potential of a place in distances between the two, and its slope.
float psi(vec3 p){ return 1./length(p)+sForm.x*(1./length(p-sPull.xyz)-dot(p,sPull.xyz))+.5*(1.+sForm.x)*(dot(p,p)-p.y*p.y); }
vec3 slopeOf(vec3 p){ vec3 w=p-sPull.xyz; float a=length(p), b=length(w); return -p/(a*a*a)-sForm.x*(w/(b*b*b)+sPull.xyz)+(1.+sForm.x)*vec3(p.x,0.,p.z); }
// Along a ray the potential has one highest point: a halving finds it, another the way in. Metres, below 0: missed.
float drop(vec3 d){ vec3 e=(sEye.xyz+sLow.xyz)/sForm.y; float b=dot(e,d), q=b*b-dot(e,e)+sForm.w*sForm.w; if(q<=0.) return -1.; q=sqrt(q); float lo=max(-b-q,0.), hi=-b+q, t0=lo; if(hi<=0.) return -1.;
  if(sBond.x>0.){ float a=sBond.x+4e-4-dot(e,sPull.xyz), k=dot(d,sPull.xyz), tp=abs(k)<1e-6?1e9:a/k; if(a>0.){ if(k>0.) hi=min(hi,tp); } else { if(k>=0.) return -1.; lo=max(lo,tp); t0=lo; } if(lo>=hi) return -1.; }      // each draws its own side of the neck
  for(int i=0;i<16;i++){ float m=(lo+hi)*.5; if(dot(slopeOf(e+d*m),d)>0.) lo=m; else hi=m; } if(psi(e+d*lo)<sForm.z) return -1.;
  hi=lo; lo=t0; for(int i=0;i<9;i++){ float m=(lo+hi)*.5; if(psi(e+d*m)<sForm.z) lo=m; else hi=m; }
  float t=lo; for(int i=0;i<4;i++){ vec3 p=e+d*t; t=clamp(t+(sForm.z-psi(p))/max(dot(slopeOf(p),d),1e-3),lo,hi); } return max(t,1e-7)*sForm.y; }
float meet(vec3 d){ return sPull.w>.5?drop(d):shell(d,0.); }
// A place of a common envelope for both of its stars: from the heavier one, x to the lighter one, y along the axis, z where the lighter one is bound.
vec3 shared(vec3 p){ bool second=sBond.y>.5; vec3 X=second?-sPull.xyz:sPull.xyz; return vec3(dot(p,X)+(second?1.:0.),p.y,dot(p,vec3(-X.z,0.,X.x))); }
float hash(vec2 p){ uvec2 q=uvec2(ivec2(p))*uvec2(1597334677u,3812015801u); uint n=(q.x^q.y)*1597334677u; n^=n>>15; n*=2246822519u; n^=n>>13; return float(n>>8)/16777216.; }
// Limb darkening measured at 0.6, 0.55 and 0.45 micrometres (Allen's Astrophysical Quantities, 4th edition).
vec3 limb(float m){ m=clamp(m,0.,1.); return mix(1.-vec3(.88,.93,.99)*(1.-m)+vec3(.23,.23,.17)*(1.-m*m),1.-vec3(.30,.33,.38)*(1.-m),sKind.y); }
)";
    // The gas of the surface: q metres from the eye, n the direction of the place from the centre.
    static constexpr const char* kGas=R"(
vec4 bs(float t){ float s=1.-t; return vec4(s*s*s,3.*t*t*t-6.*t*t+4.,3.*s*s*s-6.*s*s+4.,t*t*t)/6.; }
vec4 smoothAt(sampler2D s,vec2 uv,float lod){ vec2 z=vec2(textureSize(s,int(lod))), u=uv*z-.5, b=floor(u), f=u-b; vec4 x=bs(f.x), y=bs(f.y); vec2 gx=vec2(x.x+x.y,x.z+x.w), gy=vec2(y.x+y.y,y.z+y.w); vec4 h=vec4(x.y/gx.x-.5,x.w/gx.y+1.5,y.y/gy.x-.5,y.w/gy.y+1.5), c=vec4(b+h.xz,b+h.yw); c/=z.xyxy; float l=floor(lod);
  return (textureLod(s,c.xy,l)*gx.x+textureLod(s,c.zy,l)*gx.y)*gy.x+(textureLod(s,c.xw,l)*gx.x+textureLod(s,c.zw,l)*gx.y)*gy.y; }
// Height 0..1, heat 0..1, and how clear the winner of the patches is.
vec3 cells(vec3 q,vec3 n,float lod,bool fine){
  float lat=asin(clamp(n.y,-1.,1.)), lon=atan(-n.z,n.x), row=(lat/3.14159265+.5)*sSize.z, r0=floor(row), best=-9., next=-9.; vec3 o=vec3(.5,.5,1.);
  for(int j=0;j<2;j++){ float r=min(r0+float(j),sSize.z), wr=j==0?1.-(row-r0):row-r0, a=(r/sSize.z-.5)*3.14159265, N=max(1.,floor(2.*sSize.z*cos(a)+.5)), col=N<1.5?0.:(lon/6.2831853+.5)*N, c0=floor(col);
    if(wr<.02) continue;
    for(int i=0;i<2;i++){ float w=wr*(i==0?1.-(col-c0):col-c0); if(w<.03) continue; float c=mod(c0+float(i),N), l=(c/N-.5)*6.2831853; vec2 id=vec2(r,c);
      vec3 up=vec3(cos(a)*cos(l),sin(a),-cos(a)*sin(l)), e=vec3(-sin(l),0.,-cos(l)), m=cross(up,e), p=(sEye.xyz-up*sSize.x)+(sLow.xyz+q);
      float t=hash(id)*6.2831853; vec2 v=vec2(dot(p,e),dot(p,m)); v=vec2(v.x*cos(t)-v.y*sin(t),v.x*sin(t)+v.y*cos(t))*(.88+.28*hash(id+71.))/sSize.y+vec2(hash(id+13.),hash(id+37.));
      vec4 g=fine?smoothAt(uCells,v,0.):textureLod(uCells,v,lod); float h=g.x+g.y/255., s=h+2.*log2(w);
      if(s>best){ next=best; best=s; o.xy=vec2(h,g.z); } else next=max(next,s); } }
  o.z=best-next; o.x=mix(min(o.x,.36),o.x,smoothstep(0.,.5,o.z)); return o; }
// Noise that lives: it is carried along `flow` and into the depth while a second copy, half a turn later, takes over.
vec4 living(int k,vec3 q,vec3 n,vec3 flow,float phase,float deep){ vec3 p=sAt[k].xyz+q*sAt[k].w; float a=phase, b=fract(phase+.5), w=abs(2.*a-1.);
  vec4 x=textureLod(uGas,p-flow*sAt[k].w*(a-.5)+n*a*deep,0.)-.5, y=textureLod(uGas,p.yzx+.37-flow.yzx*sAt[k].w*(b-.5)+n.yzx*b*deep,0.)-.5; return (x*(1.-w)+y*w)/sqrt((1.-w)*(1.-w)+w*w); }
// Between the points of a map met far above its own size filtering in eight bits shows as steps: there the sixteen are summed here.
vec4 exactAt(sampler2D s,vec2 uv){ ivec2 z=textureSize(s,0); vec2 u=uv*vec2(z)-.5, b=floor(u), f=u-b; vec4 x=bs(f.x), y=bs(f.y), o=vec4(0.); for(int j=0;j<4;j++) for(int i=0;i<4;i++){ ivec2 k=ivec2(b)+ivec2(i-1,j-1); k=ivec2((k.x+z.x)%z.x,clamp(k.y,0,z.y-1)); o+=texelFetch(s,k,0)*x[i]*y[j]; } return o; }
vec3 spotAt(vec2 uv,float lod){ if(sSpot.w<.5) return vec3(-16.,-16.,0.); float y=(uv.y-sSpot.x)*sSpot.y; if(y<.01||y>.99) return vec3(-16.,-16.,0.); vec4 s=lod<0.?exactAt(uSpots,vec2(uv.x,y)):smoothAt(uSpots,vec2(uv.x,y),lod); return vec3((s.rg*255.-128.)/8.,s.b); }
)";
    // Low over the star one flies among its magnetic loops: thin clear threads of gas that stand on the lanes between granules and
    // carry blobs of light from foot to foot. Two or three sheets of threads a loop, so that a ray meets each at one point.
    static constexpr const char* kArches=R"(
vec3 arches(vec3 d,float far,float across){
  float big=sHeat.w, near=(1.-smoothstep(7e6,15e6,sEye.w/big))*sKind.z, sum=0.; if(near<=0.||sPull.w>.5) return vec3(0.);
  float R=sSize.x, step_=11e6*big, rows=max(4.,floor(3.14159265*R/step_+.5)); vec3 e=sEye.xyz+sLow.xyz, n=normalize(e);
  float row0=floor((asin(clamp(n.y,-1.,1.))/3.14159265+.5)*rows), lon=atan(-n.z,n.x)/6.2831853+.5;
  for(int j=-2;j<=2;j++){ float row=row0+float(j); if(row<0.||row>=rows) continue; float a0=((row+.5)/rows-.5)*3.14159265, N=max(1.,floor(2.*rows*cos(a0)+.5)), c0=floor(lon*N);
    for(int i=-2;i<=2;i++){ vec2 id=vec2(row,mod(c0+float(i),N)); float h0=hash(id+5.), h1=hash(id+19.), h2=hash(id+31.), h3=hash(id+43.); if(h3>.86) continue;
      float a=a0+(h1-.5)*.8*3.14159265/rows, l=((id.y+.5+(h2-.5)*.8)/N-.5)*6.2831853; vec3 up=vec3(cos(a)*cos(l),sin(a),-cos(a)*sin(l)), base=((up*R-sEye.xyz)-sLow.xyz);
      float half_=(2.6e6+6.5e6*h0*h0)*big, high=half_*(.55+.75*h2), away=length(base), seen=near*smoothstep(26e6*big,15e6*big,away); if(seen<=0.) continue;
      vec3 mid=base+up*high*.5; float along=dot(mid,d); if(length(mid-d*max(along,0.))>(half_+high)*.95) continue;
      vec3 E=normalize(vec3(up.z,0.,-up.x)), M=cross(up,E); float turn=h1*6.2831853, beat=sTime.w/(2600.+2200.*h3)+h0*9., life=fract(beat); life=smoothstep(0.,.25,life)*smoothstep(1.,.7,life);
      for(int k=0;k<3;k++){ float f=float(k)-1., w=turn+f*.16, size=1.+f*.17; vec3 X=E*cos(w)+M*sin(w), Z=normalize(cross(X,up)+up*(h2-.5+f*.12)*.8), Y=cross(Z,X); float face=dot(d,Z), t=(dot(base,Z)+f*.05*half_)/face; if(t<=0.||t>=far) continue;
        vec3 p=d*t-base; vec2 v=vec2(dot(p,X)/half_,dot(p,Y)/high)/size; if(v.y<-.12) continue; float rho=length(v+vec2(0.,.05)); if(rho>1.15||rho<.2) continue;
        float th=atan(v.y+.05,v.x)/3.14159265, seed=h3*7.+f*.21, drift=sTime.w*(1.1e-4+6e-5*h2)*(h1>.5?1.:-1.), wave=(textureLod(uGas,vec3(th*.17,seed,sTime.w*3e-5),0.).a-.5)*.3; float lane=rho+wave*sin(th*3.14159265);
        float thin=clamp(across*t/(half_*.02),0.,1.);
        vec4 g=textureLod(uGas,vec3(lane*3.1,th*.10+drift*.12,seed),0.), g2=textureLod(uGas,vec3(lane*9.7,th*.16+drift*.2,seed+.4),0.); float blob=textureLod(uGas,vec3(lane*2.3,th*1.5-drift,seed+.7),0.).a;
        float thread=mix(smoothstep(.50,.74,g.a*.45+g2.a*.55),.16,thin*.7)*smoothstep(1.1,.86,rho)*smoothstep(.28,.62,rho);
        thread*=(.35+1.5*smoothstep(.40,.68,blob))*(.55+.9*pow(abs(v.x),2.))*smoothstep(-.10,.06,v.y)*smoothstep(.02,.22,abs(face))*life*seen*smoothstep(.12,.8,t/half_);
        sum+=thread; } } }
  sum=1.-exp(-sum*.75); return mix(vec3(.50,.022,0.),vec3(1.15,.235,.012),sum)*sum*.75*sTint.rgb; }
)";
    static constexpr const char* kSurface=R"(
layout(location=0) out vec4 o;
// How thickly tufts cover a place of the disc. Each stands on its own foot in a grid of rows; a thread of height h over a foot
// covers the disc h*tan(angle) behind it, so the feet are looked for from the place towards the eye.
float tufts(vec3 q,vec3 n,vec3 d,float mu,float big,float across){
  float R=sSize.x, step_=9.5e6*big, rows=max(4.,floor(3.14159265*R/step_+.5)), tilt=min(sqrt(1.-mu*mu)/max(mu,.05),7.), sum=0., soft=clamp(across/(260e3*big),0.,1.);
  vec3 away=normalize(d-n*dot(d,n)), side=cross(n,away); vec2 seen[15]; int count=0; float rung=min(2.4e6,9e6/tilt);
  for(int k=0;k<15;k++){ float h=(float(k/3)+.05)*rung*big; vec3 b=normalize(n+(side*((float(k%3)-1.)*7e6*big)-away*tilt*h)/R);
    float row=clamp(floor((asin(clamp(b.y,-1.,1.))/3.14159265+.5)*rows),0.,rows-1.), a=((row+.5)/rows-.5)*3.14159265, N=max(1.,floor(2.*rows*cos(a)+.5)), col=mod(floor((atan(-b.z,b.x)/6.2831853+.5)*N),N); vec2 id=vec2(row,col);
    bool old=false; for(int i=0;i<count;i++) if(all(lessThan(abs(seen[i]-id),vec2(.5)))) old=true; if(old) continue; seen[count++]=id;
    float h0=hash(id+3.), h1=hash(id+17.), h2=hash(id+29.), h3=hash(id+41.), life=fract(sTime.w/1500.+h0*7.); if(h3>.78) continue;
    a+=(h1-.5)*.5*3.14159265/rows; float l=((col+.5+(h2-.5)*.5)/N-.5)*6.2831853; vec3 up=vec3(cos(a)*cos(l),sin(a),-cos(a)*sin(l)), v=((sEye.xyz-up*R)+(sLow.xyz+q))/big;
    float tall=min((3.2e6+5.0e6*h1)*(.75+.25*sin(life*6.2831853)),rung*3.6), wide=1.7e6+2.9e6*h2*h2, y=dot(v,away)/tilt, x=dot(v,side); y+=x*x*(h0-.5)*7e-8; float ragged=(textureLod(uGas,vec3(x/6e6+h1,h2,.5),0.).a-.5)*3.2e6, t=y/tall; if(t<-.12||t>1.25||abs(x)>wide*2.8) continue; t=max(t,0.);
    // Threads lean apart from the foot and bend over together.
    float bend=(h0-.5)*2.6, c=(x/wide-bend*t*t*tall/wide*.55)/(1.+t*(.3+.9*h3)); if(abs(c)>1.25) continue;
    vec3 at=vec3(c*wide/2.1e6+h0*5.,t*.13+sTime.w*2e-5,h1*3.); vec4 g=textureLod(uGas,at,0.); float f=textureLod(uGas,at*vec3(2.7,1.5,1.)+.37,0.).a, top=.35+.95*smoothstep(.28,.72,textureLod(uGas,vec3(at.x*1.3,h2,h3),0.).a);
    float hair=textureLod(uGas,at*vec3(5.3,2.,1.)+.71,0.).a, thread=.22+.85*mix(smoothstep(.34,.66,g.a*.3+f*.4+hair*.3),.42,soft*.6); thread*=smoothstep(1.2,.35,abs(c)+(f-.5)*1.3+(g.g-.5)*.5)*smoothstep(top,top*.25,t)*smoothstep(-.10,.28,(y+ragged)/tall)*(.55+.6*h2); sum=1.-(1.-sum)*(1.-thread); }
  return sum; }
void main(){
  vec3 d=lensRay(vUv); float t=meet(d); if(t<=0.) discard; bool pulled=sPull.w>.5, boils=sKind.x>.004;
  float R=sSize.x, big=sHeat.w; vec3 q=d*t, n=normalize(sEye.xyz+sLow.xyz+q), N=n, q0=q, n0=n; float weight=1.; if(pulled){ N=slopeOf((sEye.xyz+sLow.xyz+q)/sForm.y); weight=length(N)/sFlash.w; N=-normalize(N); } float mu=clamp(-dot(d,N),0.,1.), across=t*uMore.x, foot=across/sqrt(max(mu,.02));
  vec3 east=normalize(vec3(n.z,0.,-n.x)+vec3(1e-6,0.,0.)), north=cross(n,east);
  vec2 uv=vec2(atan(-n.z,n.x)/6.2831853+.5,.5-asin(clamp(n.y,-1.,1.))/3.14159265);
  float px=6.2831853*R/max(sSpot.z,1.), lodS=clamp(log2(foot/px),0.,8.); vec3 spot=spotAt(uv,lodS); if(spot.x>-3.&&foot<px*.25) spot=spotAt(uv,-1.);
  float s=.982, broad=smoothstep(60.,500.,big), low_=boils&&!pulled?1.-smoothstep(1.8e6,9e6,sEye.w/big):0.; if(boils){
  float texel=sSize.y/256., lod=max(broad*3.4,log2(foot/texel)+low_*1.3), see=1.-smoothstep(.45,1.3,foot/sLow.w);
  // The visible surface is not smooth: granules swell by tens of kilometres, a spot lies half a thousand deeper.
  vec3 g=vec3(.5,.54,1.); float deepS=clamp((spot.x+1.)*.12,0.,1.)*.4+clamp((spot.y+1.)*.25,0.,1.)*.6;
  // From near by the gas is a fog that thins out upwards within some tens of kilometres: it is gathered along the ray, so granules
  // have no hard outline, only gas that grows clear. What lies farther goes on as a surface.
  float close=pulled?0.:(1.-smoothstep(1.6e6,4e6,sEye.w/big))*min(1.,sKind.x*1.6), T=1., hazy=0.; vec3 seenG=vec3(0.), seenQ=vec3(0.);
  if(close>0.){ float A=520e3*big*close*(1.-deepS), a=max(shell(d,A*.42),0.), at=sEye.w<A*.42?0.:a, over=sEye.w*(sEye.w+2.*R), b=dot(sEye.xyz+sLow.xyz,d); vec3 lift=vec3(0.);
    if(at>0.||sEye.w<A*.42) for(int i=0;i<MARCH;i++){ if(at>11e6*big) break; vec3 p=d*at, m=normalize(sEye.xyz+sLow.xyz+p); float hh=over+2.*b*at+at*at; hh/=sqrt(max(R*R+hh,1.))+R; if(hh<-A*.7) break;
      vec4 w=living(0,p,m,vec3(0.),sTime.x,.5)*(1.-smoothstep(.005,.03,at*uMore.x/(max(-dot(d,m),.03)*sLow.w))); vec3 c=cells(p+(east*w.a+north*(w.g*.8))*150e3*big,m,max(0.,log2(at*uMore.x*3./texel)),false);
      float clear=hh+deepS*550e3*big*close-(c.x-.62)*A-(w.b*.6+w.a)*60e3*big*close, st=max((18e3*big+at*1.4/float(MARCH)),clear*.5), x=1.-exp(-exp(min(-clear/(44e3*big),2.))*st/(80e3*big));
      seenG+=T*x*c; seenQ+=T*x*p; T*=1.-x; at+=st; if(T<.02) break; }
    hazy=1.-T; }
  if(see>0.&&!pulled&&T>.02){ float amp=520e3*big*min(1.,sKind.x*1.6)*min(1.,mu*2.5)*(1.-smoothstep(.1,.45,foot/sLow.w));
    if(amp>0.) for(int i=0;i<3&&T>.02;i++){ g=cells(q,n,lod,false); float u=shell(d,(g.x-.62)*amp*(1.-deepS)-deepS*550e3*min(1.,mu*2.5)); if(u<=0.) break; q=d*u; n=normalize(sEye.xyz+sLow.xyz+q); } }
  // A wall of hot gas that faces the eye is seen deeper into, so it is brighter (slope, below).
  // Edges of cells are torn by the finer motions.
  float fine=1.-smoothstep(.02,.16,foot/sLow.w); vec4 w0=vec4(0.); if(fine>0.){ w0=living(0,q,n,vec3(0.),sTime.x,.5)*mix(1.,1.-smoothstep(.005,.03,foot/sLow.w),low_); }
  vec3 bent=q+(east*w0.a+north*(w0.g*.8))*150e3*big*fine;
  g=cells(bent,n,lod,fine>0.);
  if(hazy>0.){ g=g*T+seenG; q=q*T+seenQ; n=normalize(sEye.xyz+sLow.xyz+q); bent=q+(east*w0.a+north*(w0.g*.8))*150e3*big*fine; foot=mix(foot,length(q)*uMore.x,hazy); }
  float heat=g.y; heat=min(heat,mix(1.,.25+.75*broad+smoothstep(-.03,.24,g.z)*.9,1.-smoothstep(.08,.35,foot/sLow.w)));
  vec3 slope=vec3(0.);
  if(fine>0.){ float e=90e3*big, a=cells(bent+east*e,n,lod,false).x-g.x, b=cells(bent+north*e,n,lod,false).x-g.x; slope=clamp((east*a+north*b)*520e3*big/e,-.6,.6)*fine*mix(1.,smoothstep(.02,.3,g.z),low_); }
  // Gas spreads from the middle of a granule to its edges and takes the fine pattern along.
  float calm=1.;
  float grain=0.;
  { vec3 flow=-slope*1500e3*big; float f0=1.-smoothstep(.03,.2,foot/sLow.w); if(f0>0.){ vec4 x=living(0,q,n,flow,sTime.y,.25); grain+=f0*(x.a*.55+x.g*.3); }
    f0=1.-smoothstep(3e3,16e3,foot/big); if(f0>0.){ vec4 x=living(1,q,n,flow*.35,fract(sTime.y*3.),.3); grain+=f0*(x.a*.34+x.g*.2); }
#if DETAIL > 2
    f0=1.-smoothstep(.3e3,1.8e3,foot/big); if(f0>0.){ vec4 x=living(2,q,n,flow*.05,fract(sTime.y*7.),.3); grain+=f0*(x.a*.22+x.g*.13); }
#endif
  }
  // From near by the gas shows threads: the fine pattern is drawn out along the flow from the middle of a granule to its lanes.
  float comb=low_*(1.-smoothstep(5e3,30e3,foot/big)), hairs=0.;
  if(comb>0.){ vec3 way=slope+(east*w0.b+north*w0.r)*.35; float l=length(way); way/=max(l,1e-4); vec3 p=sAt[1].xyz+q*sAt[1].w, u=sAt[0].xyz+q*sAt[0].w; float sum0=0., ph=fract(sTime.y*2.), w=abs(2.*ph-1.);
    for(int i=-3;i<=3;i++){ float x=float(i)/3.; vec3 a=way*x; sum0+=(1.-x*x*.7)*(mix(textureLod(uGas,u*2.+a*.17-way*(ph-.5)*.5,0.).a,textureLod(uGas,u.yzx*2.+.3+a.yzx*.17-way.yzx*(fract(ph+.5)-.5)*.5,0.).a,w)*.6+textureLod(uGas,p*.55+a*.42-way*(ph-.5)*.9,0.).a*.4*(1.-w)+textureLod(uGas,p.zxy*.55+a.zxy*.42-way.zxy*(fract(ph+.5)-.5)*.9,0.).a*.4*w); }
    hairs=clamp((sum0/5.04-.5)*5.,-1.,1.)*comb; }
  float cool=1.-heat; s=mix(.862,1.05,smoothstep(.0,.85,heat)*.72+heat*.28)+(g.x-.62)*.07*see+grain*mix(.10,.075,heat)+w0.a*fine*.05*heat+hairs*mix(.05,.032,heat);
  // Magnetic fields gather in the lanes, along the borders of supergranules and around spots: chains of small bright points.
  float net=textureLod(uWide,sAt[3].xyz+q*sAt[3].w,0.).r, act=clamp(smoothstep(.36,.12,net)*.55+spot.z*1.15,0.,1.);
  { float bead=fine>0.?smoothstep(-.06,.32,w0.a*.9+w0.b*.25+act*.12-.04):.18; float lane=smoothstep(.62,.12,heat);
    s+=act*lane*bead*mix(.02,.15,see*fine+(1.-fine)*.25); s+=act*pow(1.-mu,1.5)*.035*(1.+3.*see*(heat-.5)); }
  s=.982+(s-.982)*sKind.x*(1.-broad*.86)*mix(mix(.28,.8,low_),1.,smoothstep(.12,.8,mu));
  // Low over the gas the far granules run together before they turn into stripes.
  s=mix(s,.985,low_*(.55*smoothstep(.2,.7,foot/sLow.w)+.45*smoothstep(.5,1.6,foot/sLow.w)));
  // A giant has few huge cells without straight borders: bright and dark clouds that flow into each other.
  if(broad>0.){ vec3 p=n*.8+sTime.w*2e-8, w=(vec3(textureLod(uGas,n*.9+.2,0.).ga,textureLod(uGas,n.zxy*.9+.6,0.).g)-.5)*.5; s+=broad*((textureLod(uWide,p+w*.35,0.).g-.5)*.12+(textureLod(uGas,n*1.5+w*.5+sTime.w*5e-8,0.).a-.5)*.11+(textureLod(uGas,n.yzx*3.4+w-sTime.w*9e-8,0.).g-.5)*.05); }
  // Spots. The map gives the edges, fibres along the field give their look.
  if(spot.x>-2.2){ vec2 e=vec2(1.6)/vec2(sSpot.z,sSpot.z*.5); float l=max(lodS,2.); vec3 a=spotAt(uv+vec2(e.x,0.),l), b=spotAt(uv-vec2(e.x,0.),l), c=spotAt(uv+vec2(0.,e.y),l), f=spotAt(uv-vec2(0.,e.y),l);
    vec3 in_=east*(a.x+a.y-b.x-b.y)+north*(f.x+f.y-c.x-c.y); in_=normalize(in_+east*1e-5);
    float fib=0., fw=0., thin=1.-smoothstep(60e3,420e3,foot/big);
    if(thin>0.){ vec3 at=sAt[0].xyz+q*sAt[0].w; float jig=(fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uMore.y)-.5)/float(FIBRE); for(int i=-FIBRE;i<=FIBRE;i++){ float x=float(i)/float(FIBRE), k=1.-x*x*.8; vec3 v=at+in_*((x+jig)*1500e3*big*sAt[0].w); float ph=sTime.z, k2=abs(2.*ph-1.);
        fib+=k*mix(textureLod(uGas,v-in_*(ph-.5)*1.6,0.).a,textureLod(uGas,v.yzx+.3-in_.yzx*(fract(ph+.5)-.5)*1.6,0.).a,k2); fw+=k; }
      fib=clamp((fib/fw-.5)*4.2,-1.,1.)*thin; }
    float edge=foot/px, pen=smoothstep(-.35-edge*.5,.35+edge*.5,spot.x+fib*1.1+w0.a*thin*.9), umb=smoothstep(-.3-edge*.5,.3+edge*.5,spot.y+fib*.75);
    float sp=.925+.062*fib+grain*.03-.02*clamp(spot.y+3.,0.,1.);
    float dots=thin*smoothstep(.10,.42,w0.a*.9+w0.b*.45)*.085, su=mix(.77,.695,clamp(spot.y/3.5,0.,1.))+dots+grain*.03;
    s=mix(s,sp,pen); s=mix(s,su,umb); slope*=1.-pen; }
  mu=clamp(mix(mu,clamp(mu+dot(slope,d)*.55*(1.-mu*.5),.0,1.),.8),0.,1.); }
  // Seen aslant the jets of the chromosphere stand in front of the disc: dark tufts of threads that fan out from the network, as
  // telescopes show them in the red line of hydrogen.
  float tuft=0.;
#if FIBRE > 4
  if(boils&&!pulled){ float m0=clamp(-dot(d,n0),0.,1.), low=sKind.z*smoothstep(.86,.55,m0)*smoothstep(.02,.12,m0)*(1.-smoothstep(150e3,700e3,across/big))*smoothstep(5e6,16e6,sEye.w/big); if(low>0.) tuft=low*tufts(q0,n0,d,m0,big,across); }
#endif
  // In hot stars light carries the heat, there are no granules. Deep under the brightest of them a layer of iron boils: at the top
  // it shows as weak wide clouds that come and go within hours.
  if(sKind.w>0.){ vec3 p=n*1.7; float a=fract(sTime.w/21600.), w=abs(2.*a-1.); vec3 drift=vec3(0.,.12,.05); vec2 x=textureLod(uWide,p+drift*a,0.).rg, y=textureLod(uWide,p.yzx+.4+drift*fract(a+.5),0.).rg; vec3 p2=n*4.3; float f=mix(textureLod(uGas,p2-drift*a,0.).a,textureLod(uGas,p2.zxy+.2-drift*fract(a+.5),0.).a,w);
    s+=(mix(x.g+x.r*.5,y.g+y.r*.5,w)-.72+(f-.5)*.5)*.13*sKind.w; }
  // Where gravity is weaker the gas is cooler: the drawn out side of a hot star is dimmer (von Zeipel), of a cool one hardly.
  // Gas that does not boil is even; a faint slow shimmer is drawn so that the ball is not a flat disc.
  if(!boils){ vec3 w=vec3(textureLod(uGas,n*.7+.2,0.).ga,textureLod(uGas,n.zxy*.7+.6,0.).g)-.5; float a=textureLod(uWide,n*.55+w*.35+sTime.w*3e-6,0.).g+textureLod(uGas,n*1.7+w*.6-sTime.w*5e-6,0.).a*.6-.8; s*=1.+a*.10*(1.-.5*sKind.y*step(sHeat.w,1.)); }
  if(sFace.w>0.) s*=1.+sFace.w*(smoothstep(-.16,.16,dot(n,sFace.xyz)+(textureLod(uGas,n*1.1+.3,0.).a-.5)*.5)-.5);
  vec3 tint=sTint.rgb;
  if(sBond.x>0.){ // One envelope: the light of the two runs together at the neck, and gas of the heavier star streams through it.
)"
R"(    vec3 p=(sEye.xyz+sLow.xyz+q)/sForm.y, P=shared(p); float gap=sBond.x-dot(p,sPull.xyz), at=smoothstep(.30,0.,gap), T=sTime.w*1.1e-5, second=sBond.y;
    s=mix(s,.985,smoothstep(max(4.*sLow.w,6.*across)/sForm.y,0.,gap));
    vec3 k=(vec3(textureLod(uGas,P*1.3+.2,0.).ga,textureLod(uGas,P.zxy*1.3+.6,0.).g)-.5)*.30; float a=textureLod(uWide,P*1.5+k,0.).g-.5, f=textureLod(uGas,P*4.3+k*.9+sTime.w*3e-7,0.).a-.5, h=textureLod(uGas,P.yzx*11.+k*2.-sTime.w*5e-7,0.).g-.5;
    s+=(a*.07+f*.05+h*.035)*(1.-.5*at);
    // Through the neck: towards the lighter star on the side its turning drives the gas to, back on the other.
    vec3 u=vec3(P.x*.9,P.y*5.,P.z*5.)+k*.35; float to=smoothstep(-.05,.05,P.z), l1=textureLod(uGas,u-vec3(T,0.,0.),0.).a, l2=textureLod(uGas,u+vec3(T,.37,0.),0.).a, l3=textureLod(uGas,u*vec3(1.7,2.7,2.7)-vec3(T*1.7*(to*2.-1.),0.,.4),0.).g, run=mix(l2,l1,to)*.6+l3*.4-.5;
    float lane=at, heatTo=.5*at, cold=0.;
    if(second>.5){ // Round the lighter star it goes as a belt about its waist, 15 to 30 degrees to either side, and it keeps the heat it came with.
      vec3 m=normalize(p); float way=atan(-m.z,m.x)-atan(-sPull.z,sPull.x)-T*6.3, thin=textureLod(uGas,vec3(cos(way)*.42,m.y*2.6+k.x*.5,sin(way)*.42)+.1,0.).a*.55+textureLod(uGas,vec3(cos(way)*.9,m.y*7.+k.y,sin(way)*.9)+.5,0.).g*.45-.5;
      float belt=smoothstep(.55,.20,abs(m.y+(thin+k.z)*.22)); run=mix(thin,run,at); lane=max(belt,at); cold=.8*belt*(1.-at); heatTo=max(heatTo,cold); }
    s+=run*.24*lane; s*=mix(1.,sBond.z,cold); tint=mix(tint,sOther.rgb,heatTo); }
  if(pulled){ s*=pow(clamp(weight,.05,1.5),mix(.08,.25,sKind.y));
    if(sForm.x>0.&&sKind.y<.5&&broad<.5&&sBond.x<=0.){ // A star kept turning as fast as its pair is covered with fields: large dark and bright clouds, and the side towards the hot neighbour is warmed by it.
      vec3 v=n*vec3(1.,1.3,1.), k=(vec3(textureLod(uGas,v*1.9+.2,0.).ga,textureLod(uGas,v.zxy*1.9+.6,0.).g)-.5)*.35; float a=textureLod(uWide,v*1.3+k,0.).g-.5, f=textureLod(uGas,v*3.1+k*.8+sTime.w*2e-7,0.).a-.5, h=textureLod(uGas,v.yzx*7.3+k*2.-sTime.w*4e-7,0.).g-.5, i=textureLod(uGas,v.zxy*21.+k*3.,0.).g-.5;
      s+=a*.055+f*.036+h*.030+i*.026; s*=1.+.04*smoothstep(-.1,.8,dot(n,sPull.xyz)); } }
  // Spots of other stars: none has been seen in place, only their share of the disc is known.
  float blaze=0.;
  for(int i=0;i<8;i++){ float a=sMark[i].w; if(a<=0.) break; vec3 c=sMark[i].xyz; float near_=dot(n,c); if(near_<cos(min(a*1.9,1.5))) continue;
    vec3 E=normalize(vec3(c.z,0.,-c.x)+vec3(1e-6,0.,0.)), M=cross(c,E); vec2 v=vec2(dot(n,E),dot(n,M))/a; float l=length(v), se=float(i)*.137; vec4 w=textureLod(uGas,vec3(v*.55,se),0.); vec2 v2=v+(w.ga-.5)*.55; l=length(v2)*(1.+.3*sin(atan(v2.y,v2.x)*2.+se*50.));
    float th=atan(v.y,v.x)/6.2831853, fine=1.-smoothstep(.004,.03,foot/(a*R)), hair=(textureLod(uGas,vec3(cos(th*6.2831853),sin(th*6.2831853),l*.10+se)*vec3(4.5,4.5,1.),0.).a-.5)*fine, soft=.05+foot/(a*R);
    float pen=smoothstep(.95+soft,.95-soft,l+hair*.5), umb=smoothstep(.55+soft,.55-soft,l+hair*.42); s=mix(s,mix(.982,sFlash.x,.42)*(1.+hair*.10),pen); s=mix(s,sFlash.x*(1.+(w.b-.5)*.05*fine),umb);
    // A flare: two bright ribbons beside a spot that part slowly.
    if(sFlash.z>0.&&abs(sFlash.y-float(i))<.5){ vec2 g=v+(w.rg-.5)*.7; float gap=.34; blaze+=sFlash.z*(smoothstep(.10,.02,abs(abs(g.y-.9)-gap))*smoothstep(1.1,.6,abs(g.x))+.18*exp(-dot(v-vec2(0.,.9),v-vec2(0.,.9))*2.)); } }
  // The last strip before the horizon is all glow: there a pixel holds many granules.
  if(low_>0.){ float m0=clamp(-dot(d,n0),0.,1.), e=low_*(1.-smoothstep(.004,.045,m0)); s=mix(s,.985,e); mu=mix(mu,m0,e); }
  vec3 I=pow(vec3(max(s,.4)/.982),sHeat.xyz)*limb(mix(mu,.30+.70*mu,low_));
  I=pow(I,1.+vec3(.12,.75,1.7)*sTint.w*(1.-.8*uMore.z)*uMore.w)*tint*mix(mix(vec3(1.),vec3(1.45,.80,.24),sTint.w),vec3(1.05+.45*sKind.y),uMore.z);     // uMore.z: its own colour, not gold
  if(pulled&&sForm.x>0.&&sKind.y<.5&&broad<.5){ vec3 k=pow(tint,vec3(.9)); I*=k/dot(k,vec3(.2126,.7152,.0722)); }      // beside blue gas its own colour is seen the better
  I*=exp(-tuft*vec3(.72,1.9,3.)); I*=1.+mix(vec3(.75,.42,.03),vec3(.25),uMore.z)*low_*min(1.,sKind.x*1.6);
  I+=arches(d,t,uMore.x);
  I+=vec3(.86,.95,1.1)*blaze*3.;
  gl_FragDepth=lensDepth(t,lensAlong(d)); o=vec4(rtsEncodeScene(I*sSize.w),1.);
}
)";
    // Outside the disc: only rays that pass the star by.
    static constexpr const char* kAround=R"(
layout(location=0) out vec4 o;
void main(){
  o=vec4(0.); gl_FragDepth=.99999; vec3 d=lensRay(vUv); float R=sSize.x, big=min(R/6.957e8,sHeat.w); bool pulled=sPull.w>.5;
  if(meet(d)>0.) return;
  vec3 e=sEye.xyz+sLow.xyz; float len=length(e), b=-dot(e,d), over=sEye.w*(sEye.w+2.*R), r, high; vec3 q;
  if(b>0.){ high=(over-b*b)/(sqrt(max(R*R+over-b*b,1.))+R); r=R+high; q=d*b; } else { high=sEye.w; r=len; q=vec3(0.); }
  high=max(high,0.); vec3 n=(e+q)/r, c=vec3(0.); float solid=0.; float x=r/R;
  // A star flattened by its turning: heights are counted from its own edge.
  if(pulled&&sForm.x<=0.){ float c2=dot(n.xz,n.xz), k=1./sForm.z; for(int i=0;i<8;i++) k=1./(sForm.z-.5*k*k*c2); x=max(r/(k*sForm.y),1.); }
  // A drop: how far the ray passes its surface, there the gas glows too, in threads that stand on the star.
  // Two in one envelope share their corona too: the heavier star draws it for both. Light gathered along the ray by the height over the common gas.
  if(sBond.x>0.&&sBond.y<.5){ vec3 E=e/sForm.y, M=sPull.xyz*.42; float ball=1.75, m=dot(E-M,d), h=m*m-dot(E-M,E-M)+ball*ball; if(h>0.&&-m+sqrt(h)>0.){ h=sqrt(h); float t=max(-m-h,0.), end=-m+h, dt=.03, jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uMore.y); vec3 sum=vec3(0.);
      t+=jit*.12; for(int i=0;i<MARCH*2&&t<end;i++,t+=dt){ vec3 p=E+d*t, w=p-sPull.xyz; float a=length(p)-R/sForm.y, b2=length(w)-sBond.w, k=clamp(.5+.5*(b2-a)/.34,0.,1.), up=mix(b2,a,k)-.34*k*(1.-k); if(up<.35){ float f=psi(p); if(f>sForm.z) break; float g=(sForm.z-f)/max(length(slopeOf(p)),.35); up=mix(min(g,up+.1),up,smoothstep(.1,.35,up)); } up=max(up,0.); dt=max(up*(MARCH>20?.30:.5),MARCH>20?.022:.05)*(.85+.3*fract(jit+float(i)*.618));
        vec3 P=shared(p), r=normalize(P-vec3(.42,0.,0.)); float n1=textureLod(uGas,r*1.2+vec3(0.,sTime.w*2e-7,0.)+P*.25,0.).a-.5, n2=textureLod(uGas,r*2.9+P*.5+.3,0.).a-.5, n3=textureLod(uWide,P*1.1+sTime.w*1.5e-7,0.).g-.5, ray=exp(n1*3.4+n2*2.4+n3*1.8-.35);
        sum+=dt*(vec3(1.,.93,.84)*(.42*exp(-up*18.)*mix(1.,ray,.7)+.055*exp(-up*5.)*ray)*smoothstep(1.,.35,length(p-M)/ball)+vec3(1.,.30,.10)*.75*exp(-up*70.)); }
      c+=sum; } }
  if(pulled&&sForm.x>0.&&sBond.x<=0.){ vec3 E=e/sForm.y; float ball=sForm.w*1.3, m=dot(E,d), h=m*m-dot(E,E)+ball*ball; if(h>0.&&-m+sqrt(h)>0.){ h=min(sqrt(h),sForm.w*.45); float lo=max(-m-h,0.), hi=max(-m+h,0.); for(int i=0;i<12;i++){ float u=(lo+hi)*.5; if(dot(slopeOf(E+d*u),d)>0.) lo=u; else hi=u; }
      vec3 p=E+d*lo, g=slopeOf(p), k=normalize(p); float gap=max(sForm.z-psi(p),0.)/max(length(g),.2)*sForm.y/R, th=textureLod(uGas,k*2.1+sTime.w*2e-7,0.).a-.5+.6*(textureLod(uGas,k*6.3+.4,0.).a-.5);
      c+=(.030*exp(-gap*30.)+.0045*exp(-gap*(9.-8.*th))*(1.+1.2*th)*smoothstep(.42,.12,gap))*smoothstep(ball,ball*.8,length(p))*smoothstep(.82,.40,dot(p,sPull.xyz)/max(sForm.w,.01)); } }
  // The corona: electrons scatter the light of the disc; its brightness falls as in an eclipse, compressed to fit a picture.
  float edge=sqrt(max(over,1.));
  if(x<9.&&sKind.z>0.){ n=normalize(e+d*edge); float a=textureLod(uWide,n*.62+.2+sMark[0].xyz*.6,0.).g, f=textureLod(uGas,n*1.35+sMark[1].xyz*.6+vec3(0.,sTime.w*2e-7,0.),0.).a, f2=textureLod(uGas,n*3.1+.4,0.).a;
    float belt=1.-.55*n.y*n.y, ray=exp((a-.5)*1.9+(f-.5)*2.2+(f2-.5)*1.3-.35)*belt, up=max(x,1.0);
    float k=.16*pow(up,-9.)+.07*pow(up,-3.6)*mix(1.,ray,smoothstep(1.,1.4,up))+.005*pow(up,-1.8)*ray; k*=smoothstep(9.,4.,x)*mix(.02,1.,smoothstep(3e4,6e5,edge*uMore.x))*mix(.012,.45,smoothstep(.03,1.6,sEye.w/R))*mix(.35,1.,smoothstep(-.1,.2,b/len))*sKind.z; c+=vec3(1.,.93,.84)*k; }
  // The wind of a hot bright star: its light drives off so much gas that the gas itself glows with scattered light, about a
  // hundredth of the disc at the edge. It comes in clumps, and a heavy neighbour gathers it into a stream towards itself.
  if(sKind.w>0.&&x<14.){ float mid=max(b,0.), half_=max(r,R)*2.2, a=max(mid-half_,0.), dt=(mid+half_-a)/float(MARCH/2), sum=0.;
    for(int k=0;k<MARCH/2;k++){ vec3 p=(e+d*(a+dt*(float(k)+.5)))/R; float l=length(p), v=max(1.-.9/max(l,1.),.1), to=pulled?dot(p/l,sPull.xyz):0.; vec3 m=p/l;
      float lump=textureLod(uGas,m*1.9+vec3(0.,0.,l*.22-sTime.w*4e-6),0.).a*.6+textureLod(uWide,m*2.3-l*.13+sTime.w*2e-6,0.).g*.6, den=exp((lump-.55)*3.4)/(l*l*v);
      if(pulled){ float side=length(p-sPull.xyz*dot(p,sPull.xyz)), far=sForm.y/R; den+=to>0.?14.*exp(-side*side/(.055+.05*max(far-l,0.)*max(far-l,0.)))*smoothstep(far*1.02,far*.9,l)*(.4+lump)/max(l,.6):0.; }
      sum+=den*(1.-sqrt(max(1.-1./max(l*l,1.),0.))); }
    c+=sKind.w*sum*dt/R*(pulled?.024:.015)*smoothstep(14.,3.,x); }
  if(sKind.y>.3) c+=.05*pow(max(x,1.),-14.)*sKind.y;
  // Spicules: jets of gas three hundred kilometres wide that rise to five or ten thousand and fall back within minutes. They stand
  // in bushes that lean apart, thin and clear, no two of one height, and only the lowest few thousand kilometres are closed.
  if(high<15e6*big&&sKind.z>0.){ float foot=edge*uMore.x/big, near=1.-smoothstep(120e3,700e3,foot), sum=0.; float hs=high/big;
    // Upright curtains at set distances around the edge of the disc, so that a jet stays a jet when the eye turns or rises.
    float wide=min(.012*R,edge*.2), along=dot(e,d);
    if(near>0.) for(int i=0;i<6;i++){ float at=edge+(float(i)-2.5)*wide, hh=over+2.*along*at+at*at; hh/=(sqrt(max(R*R+hh,1.))+R)*big; if(hh<0.) continue; vec3 v=d*at, m=normalize(e+v), ground=v-m*(hh*big); float set=float(i)*.19;
      for(int j=0;j<2;j++){ vec4 bush=textureLod(uWide,sAt[4].xyz*.125+ground*sAt[4].w*.125+set+float(j)*.41,0.); vec3 lean=(vec3(bush.g,bush.r,bush.g*2.-bush.r)-vec3(.5,.42,.58))*(j==0?1.3:.7);
        vec3 p=sAt[4].xyz+(ground+lean*hh*big*(1.+hh*4e-8))*sAt[4].w+set; vec4 g=textureLod(uGas,p*(j==0?7.:9.),0.); float own=textureLod(uGas,p.yzx*2.3+.3,0.).a, thick=smoothstep(.30,.66,textureLod(uWide,p*.9+.6,0.).g), life=.5+.5*sin(6.2831853*(sTime.x+own*4.+set*3.));
        float top=(1.6e6+10e6*pow(smoothstep(.36,.80,own),1.7)*(.15+1.5*thick))*(.4+.6*life), up=hh/top, thread=smoothstep(.53+.20*up,.68+.16*up,g.a); sum+=thread*max(1.-up,0.)*exp(-hh/5e6)*(.35+.9*thick); } }
    float haze=smoothstep(7.5e6,.3e6,hs); sum=mix(haze*haze*.10,haze*haze*.065+sum*.040,near);
    c+=vec3(.80,.034,0.)*sum*sKind.z*smoothstep(0.,.8,b/edge); }
  // Seen from low down the gas has no sharp end: its light runs out over some hundreds of kilometres. As much of it as lies along
  // the ray, also where the ray looks up from within it.
  float low=(1.-smoothstep(1.6e6,9e6,sEye.w/big))*sKind.z; if(low>0.&&!pulled){ float hs=high/big, z=b/len; vec2 H=vec2(130e3,800e3), w=sqrt(2.*H*big/R), path=exp(-hs/H)*(z>0.?1.-.5*exp(-z/w*1.6):.5*w/(w-z*1.6)); c+=(vec3(1.,.27,.018)*path.x+vec3(.24,.016,0.)*path.y)*.66*low; }
  // Prominences: cool dense gas held up by magnetic fields, threads along the field, seen in the red line of hydrogen.
  if(sKind.z>.5&&!pulled) for(int i=0;i<5;i++){ vec3 up=sLoop[i].xyz; vec4 A=sArch[i]; vec3 base=up*(R-A.y*.04)-e; float bound=max(A.x,A.y)*1.25, mid=dot(base,d); if(length(base-d*max(mid,0.))>bound*1.2) continue;
    vec3 E=normalize(vec3(up.z,0.,-up.x)), N=cross(up,E), X=E*cos(sLoop[i].w)+N*sin(sLoop[i].w), Z=cross(X,up);
    vec3 ro=-vec3(dot(base,X),dot(base,up),dot(base,Z)), rd=vec3(dot(d,X),dot(d,up),dot(d,Z)), box=vec3(A.x*1.1,A.y*1.1,A.z*3.);
    vec3 inv=1./(rd+vec3(1e-7)), lo=(vec3(-box.x,0.,-box.z)-ro)*inv, hi=(box-ro)*inv, mn=min(lo,hi), mx=max(lo,hi); float t0=max(max(max(mn.x,mn.y),mn.z),0.), t1=min(min(mx.x,mx.y),mx.z); if(t1<=t0) continue;
    float dt=(t1-t0)/float(MARCH), sum=0., seed=float(i)*.173, jit=fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))+uMore.y);
    for(int k=0;k<MARCH;k++){ vec3 p=ro+rd*(t0+dt*(float(k)+jit)); vec2 u=p.xy/A.xy; float drift=sTime.w*(A.w>.5?5e-5:1.1e-4); vec3 nz=p/(A.y*2.2)+seed; float wob=textureLod(uGas,nz*vec3(1.,1.,1.5)+vec3(0.,drift*.4,seed),0.).a-.5, zz=(p.z/A.z)+wob*2.6+sin(u.x*5.+seed*40.)*.8, den;
      if(A.w>.5){ float hill=(.45+.55*textureLod(uWide,vec3(u.x*.33+seed,seed,drift*.15),0.).g*1.5)*(1.-u.x*u.x), y=u.y/max(hill,.05); vec3 v=vec3(p.x/A.y*.95+wob*.16,p.y/A.y*.16+drift,p.z/A.y*.9)+seed; float th=textureLod(uGas,v,0.).a, tf=textureLod(uGas,v*vec3(2.7,2.2,2.7)+.4,0.).a; den=smoothstep(.40,.72,th*.62+tf*.38+.10*(1.-y))*smoothstep(1.05,.55,y+wob*.7); float foot=.5+.5*cos(u.x*11.+seed*50.+wob*3.); den*=mix(foot*foot,1.,smoothstep(.12,.5,y))*smoothstep(1.08,.80,u.y)*smoothstep(1.,.72,abs(u.x)); }
      else { vec2 w=vec2(p.x/A.x+.20*sin(seed*90.+1.)*u.y*u.y,p.y/A.y*(1.+.22*sin(u.x*2.4+seed*70.))+.02)+wob*.16; float rho=length(w), th=atan(w.y,w.x)/3.14159265; vec3 v=vec3(rho*2.6,th*.42*(1.+.0*rho)+drift*(p.x>0.?1.:1.),p.z/A.y*1.3)+seed; float a=textureLod(uGas,v,0.).a, f=textureLod(uGas,v*vec3(2.6,1.7,2.6)+.3,0.).a; den=smoothstep(.42,.66,a*.42+f*.58)*smoothstep(1.04,.80,rho)*smoothstep(.36,.74,rho)*(.15+1.1*smoothstep(.36,.62,textureLod(uGas,vec3(rho*1.3,th*1.1+drift*.5,seed*5.),0.).a)); }
      sum+=den*exp(-zz*zz*1.4); }
    sum=1.-exp(-sum*dt/(A.z*1.5)); sum*=.8; c=mix(c,vec3(.50,.016,.003)*(.12+.55*sum),sum); solid=max(solid,sum*.8); }
  c*=sTint.rgb; { vec3 a=arches(d,1e12,uMore.x); c+=a; } c*=sSize.w;
  // As far as the star: a planet before it hides the corona too. Never behind the sky, which is drawn already.
  if(sBond.x>0.) b=max(b,0.)+2.*sForm.y;      // the other star of one envelope stands before the glow, not in it
  gl_FragDepth=b>0.?min(lensDepth(b,lensAlong(d)),.99999):.99999;
  o=vec4(rtsEncodeScene(c),clamp(max(solid*.9,dot(c,vec3(.33))*.8),0.,.95));
}
)";
};

} // namespace genesis::world
