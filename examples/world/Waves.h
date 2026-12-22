#pragma once
// The surface of a sea on AIVERSE's public RHI: wind waves and swell (Elfouhaily et al. 1997) under the planet's own gravity,
// summed by an FFT in five bands of wavelength, 2.3 km to 1 cm. Every band moves all the time; a band shows as soon as its waves
// are wider than a pixel, and until then the light sees it as roughness. So coming closer only adds.
//
// A shader that needs the surface includes Waves::glsl(first): two array sheets in slots `first` and `first`+1, the block U1.
//   vec3 seaMove(vec2 q, float d, float dc, float spacing)   the way a point of the still sea goes: east, north, up, metres
//   vec4 seaSlope(vec2 q, float d, float pix, out float foam)  slopes that can be seen, variance of those that can not
//   vec4 seaSurf(vec2 q, float dc, float d)                   surf: height, foam, share, growth towards deeper water
// q: metres east and north of the eye (seaQ); d: depth, dc: depth without the small forms of the bed; pix: size of a pixel.
//
// Only RGBA16F can be drawn into here, so every band is scaled to a few units before the transform and back after it: a
// half float then keeps slopes to a thousandth. The levels of the sheets are drawn, the RHI makes none for RGBA16F.
#include "Volume.h"

namespace genesis::world {

struct SeaModel {
    double radius=6371000;          // of the body, m
    double level=0;                 // of the sea above the radius, m
    double gravity=9.81;
    double pressurePa=101325;
    double dayHours=24;
    bool locked=false;
    std::uint32_t seed=1;
    double windMS() const { return pressurePa>600 ? 7*std::clamp(std::pow(pressurePa/101325,.25),.5,1.45) : 0; }   // mean over the sea; thinner air pushes less
};

inline constexpr const char* kNoiseGlsl=R"(
uint hsh(ivec3 p,uint s){ uvec3 q=uvec3(p); uint h=s*0x9E3779B1u; h=(h^q.x)*0x85EBCA77u; h^=h>>15; h=(h^q.y)*0xC2B2AE3Du; h^=h>>13; h=(h^q.z)*0x27D4EB2Fu; h^=h>>16; return h*0x165667B1u^(h>>11); }
vec3 h3(uint h){ return vec3(h&1023u,(h>>10)&1023u,(h>>20)&1023u)/1023.; }
// Gradient noise; b: lattice cell, f: position from it.
float noisy(ivec3 b,vec3 f,uint s){ vec3 fl=floor(f); ivec3 i=b+ivec3(fl); vec3 w=f-fl, u=w*w*w*(w*(w*6.-15.)+10.); float v=0.;
  for(int k=0;k<8;k++){ ivec3 c=ivec3(k&1,k>>1&1,k>>2); vec3 m=mix(1.-u,u,vec3(c)); v+=m.x*m.y*m.z*dot(h3(hsh(i+c,s))*2.-1.,w-vec3(c)); } return v*1.5; }
)";

class Waves {
public:
    static constexpr int kBands=5, kTextures=2;
    static constexpr double kLong[kBands]={2311,367,58.7,9.31,1.483}, kTurn[kBands]={0,.42,-.31,.83,-.67}, kShoal[kBands]={3.2,1.3,.35,.10,.03};
    static constexpr double kLoop=1024;                 // seconds until the sea repeats
    static constexpr double kBeach=.017;                // slope of a beach, for the pace of the surf

    /// side: points of a band, a power of two. 256; 128 for a phone.
    bool init(gfx::Device& dev, int side) {
        n_=side; levels_=0; for (int k=n_;k>1;k>>=1) ++levels_;
        const auto wide=[&](const char* label, bool smooth) {
            gfx::TextureDesc d; d.width=n_*kBands; d.height=n_; d.format=gfx::PixelFormat::RGBA16F; d.renderTarget=true; d.label=label;
            d.filter=smooth ? gfx::Filter::Linear : gfx::Filter::Nearest; return dev.createTexture(d); };
        for (auto& t:step_) t=wide("sea transform",false);
        for (auto& t:flat_) t=wide("sea bands",true);
        for (auto& t:sheet_) {
            gfx::TextureDesc d; d.dimension=gfx::TextureDimension::Texture2DArray; d.width=d.height=n_; d.arrayLayers=kBands; d.mipLevels=levels_;
            d.format=gfx::PixelFormat::RGBA16F; d.renderTarget=true; d.repeat=true; d.label="sea sheet"; t=dev.createTexture(d);
        }
        for (int i=0;i<2;++i) { gfx::TextureViewDesc v; v.dimension=gfx::TextureDimension::Texture2DArray; v.mipLevelCount=levels_; v.arrayLayerCount=kBands; view_[std::size_t(i)]=dev.createTextureView(sheet_[std::size_t(i)],v); }
        gfx::SamplerDesc s; s.addressU=s.addressV=gfx::SamplerAddressMode::Repeat; s.maxAnisotropy=n_>128 ? 8.f : 4.f; sampler_=dev.createSampler(s);
        const std::vector<gfx::PixelFormat> two(2,gfx::PixelFormat::RGBA16F), four(4,gfx::PixelFormat::RGBA16F);
        const std::string n="const int N="+std::to_string(n_)+";\n";
        return step_[3].valid() && flat_[3].valid() && sheet_[1].valid() && moment_.init(dev,"sea moment",{n+kMoment,1,1,two}) &&
               turn_.init(dev,"sea transform",{n+kStep,2,1,two}) && band_.init(dev,"sea band",{n+kBand,3,1,two}) && level_.init(dev,"sea level",{n+kLevel,2,1,four});
    }
    void set(const SeaModel& m) { model_=m; key_=-1; at_={}; }
    bool windy() const { return model_.windMS()>0; }

    /// Once a frame, outside any pass; eye in metres from the centre, body axes.
    void prepare(gfx::Device& dev, Vec eye, double altitude, double seconds, bool instant, int every=1) {      // every: a phone moves the water in every second frame
        settle(dev,eye);
        const double t=std::fmod(seconds,kLoop);
        if (fresh_) { for (int i=instant ? 14 : 6;i>0;--i) run(dev,t-i*.22,.22); run(dev,t,.22); fresh_=false; last_=seconds; }
        else if (altitude<7e4 && seconds!=last_ && ++frame_%every==0) { run(dev,t,std::clamp(seconds-last_,0.0,.25)); last_=seconds; }
        fill(eye,std::fmod(last_,kLoop));
    }
    void bind(gfx::Device& dev, int first) const {
        for (int i=0;i<2;++i) if (!sampler_.valid() || !view_[i].valid() || !dev.bindTextureView(first+i,view_[i],sampler_)) dev.setTexture(first+i,sheet_[i]);
        dev.setUniforms(1,&u_,sizeof(u_));
    }
    /// Height of the surface over a place, metres above the still sea: the largest waves, summed here. depth: of the water there.
    double height(Vec place, double depth) const {
        if (!windy() || depth<=0) return 0;
        const double e=planet::dot(place,east_), n=planet::dot(place,north_), t=std::fmod(last_,kLoop);
        const double shoal[3]={1-std::exp(-depth/kShoal[0]),1-std::exp(-depth/kShoal[1]),1-std::exp(-depth/kShoal[2])};
        double qe=e, qn=n, up=0;
        for (int pass=0;pass<3;++pass) {                // the point of the still sea that has come to stand here
            double de=0, dn=0; up=0;
            const std::size_t count=pass<2 ? std::min<std::size_t>(big_.size(),800) : big_.size();   // the way needs only the largest
            for (std::size_t i=0;i<count;++i) {
                const Wave& w=big_[i];
                const double a=(w.kx*qe+w.ky*qn-w.pace*t+w.phase)*(1/(2*planet::kPi)), h=w.height*shoal[w.band];
                up+=h*wave(a+.25);
                if (pass<2) { const double s=h*wave(a); de-=s*w.dx; dn-=s*w.dy; }
            }
            if (pass<2) { qe=e-de; qn=n-dn; }
        }
        return up;
    }
    Vec origin() const { return at_; }                  // unit; east() and north() are the level axes there
    Vec east() const { return east_; }
    Vec north() const { return north_; }
    const std::string& error() const { return !moment_.error().empty() ? moment_.error() : !turn_.error().empty() ? turn_.error() : !band_.error().empty() ? band_.error() : level_.error(); }
    void shutdown(gfx::Device& dev) {
        for (auto& v:view_) { if (v.valid()) dev.destroyTextureView(v); v={}; }
        if (sampler_.valid()) dev.destroySampler(sampler_);
        sampler_={};
        for (auto* set:{&step_,&flat_}) for (auto& t:*set) drop(dev,t);
        for (auto& t:sheet_) drop(dev,t);
        drop(dev,start_);
        moment_.shutdown(dev); turn_.shutdown(dev); band_.shutdown(dev); level_.shutdown(dev);
    }
    static std::string glsl(int first) {
        const auto t=[&](int i) { return "tex"+std::to_string(first+i); };
        return std::string(kNoiseGlsl)+"uniform highp sampler2DArray "+t(0)+","+t(1)+";\n#define SEA_MOVE "+t(0)+"\n#define SEA_SLOPE "+t(1)+"\n"+kSurface;
    }

private:
    struct Wave { double kx, ky, dx, dy, pace, phase, height; int band; };
    /// Sine of x turns, to a thousandth: there are thousands of waves to sum.
    static double wave(double x) { x-=double(std::int64_t(x)); x=x>.5 ? x-1 : x<-.5 ? x+1 : x; const double y=8*x-16*x*std::fabs(x); return y*(.775+.225*std::fabs(y)); }
    static double dir(double x, double m) { const double c=std::cos(std::clamp(std::atan2(std::sin(x),std::cos(x))*m,-planet::kPi/2,planet::kPi/2)); return c*c; }

public:
    // Where the waves are counted from. It moves only when the eye has gone a long way: they are too small to see then.
    void settle(gfx::Device& dev, Vec eye) {
        const Vec up=planet::normalize(eye);
        if (planet::length(at_)>.5 && planet::dot(up,at_)>.985) return;
        at_=up; east_=planet::normalize(std::fabs(up.y)>.9999 ? Vec{0,0,1} : planet::cross({0,1,0},up)); north_=planet::cross(up,east_);
        // Trade winds, westerlies, polar winds; a planet that turns slowly has one cell to the pole.
        const double lat=std::asin(std::clamp(up.y,-1.0,1.0)), a=std::fabs(lat)*180/planet::kPi, side=lat<0 ? -1 : 1;
        const bool west=model_.locked || model_.dayHours>200 || a<30 || a>62;
        const double blow=(west ? planet::kPi : 0)+side*(west ? .45 : .4);
        if (key_<0 || std::fabs(std::atan2(std::sin(blow-blow_),std::cos(blow-blow_)))>.3) { blow_=blow; key_=1; spectrum(dev); }
    }
private:

    void spectrum(gfx::Device& dev) {
        const double g=model_.gravity, U=std::max(model_.windMS(),.5), pi=planet::kPi, tau=2*pi; km_=370*std::sqrt(g/9.81);
        const auto om=[&](double k) { return std::sqrt(g*k*(1+(k/km_)*(k/km_))); };
        std::uint32_t seed=1234567u+model_.seed%100003u;
        const auto rnd=[&] { seed+=0x6D2B79F5u; std::uint32_t t=(seed^seed>>15)*(1|seed); t=(t+(t^t>>7)*(61|t))^t; return (t^t>>14)/4294967296.0; };
        // Elfouhaily et al. 1997, waves in balance with the wind; gravity enters through the dispersion.
        const double O=.84, kp=g*(O/U)*(O/U), cp=om(kp)/kp, z0=3.7e-5*U*U/g*std::pow(U/cp,.9), us=.41*U/std::log(10/z0), cm=std::sqrt(2*g/km_);
        const double am=.01*std::max(.05,us<cm ? 1+std::log(us/cm) : 1+3*std::log(us/cm)), sg=.08*(1+4/(O*O*O));
        struct Curve { double all, along; };
        const auto curve=[&](double k) {
            const double c=om(k)/k, l=std::exp(-1.25*(kp/k)*(kp/k)), r=std::sqrt(k/kp)-1;
            const double low=.5*.006*std::sqrt(O)*cp/c*l*std::pow(1.7,std::exp(-r*r/(2*sg*sg)))*std::exp(-O/std::sqrt(10)*r), high=.5*am*cm/c*std::exp(-.25*(k/km_-1)*(k/km_-1))*l;
            return Curve{low+high,std::tanh(std::log(2.0)/4+4*std::pow(c/cp,2.5)+.13*us/cm*std::pow(cm/c,2.5))}; };
        // A swell from a wind far away: long, even, from another side.
        const double ks=kp*.36, sw=blow_+.75, rms=U*U/g*.035, wide=ks*.16;
        const auto S=[&](double kx, double ky) {
            const double k=std::hypot(kx,ky), f=std::atan2(ky,kx)-blow_, q=(k-ks)/wide; const Curve b=curve(k);
            return b.all*(1+b.along*std::cos(2*f))/(tau*k*k*k*k)*(1+std::clamp(std::cos(f)*1.6,-.94,.94))+rms*rms*std::exp(-q*q/2)/(wide*2.5066*ks)*dir(std::atan2(ky,kx)-sw,4)*4/pi; };
        const auto cut=[&](int i) { return tau/kLong[i]*n_*(i==0 ? .25 : .21); };
        const double edge[kBands+1]={0,cut(0),cut(1),cut(2),cut(3),1e9};
        std::vector<float> h(std::size_t(n_)*n_*kBands*4); std::vector<double> one(std::size_t(n_)*n_*2); big_.clear();
        for (int b=0;b<kBands;++b) {
            const double d=tau/kLong[b], c=std::cos(kTurn[b]), s=std::sin(kTurn[b]); double sum=0, slope=0;
            for (int y=0,j=0;y<n_;++y) for (int x=0;x<n_;++x,j+=2) {
                const double X=(x<n_/2 ? x : x-n_)*d, Y=(y<n_/2 ? y : y-n_)*d, k=std::hypot(X,Y), r=std::sqrt(-2*std::log(1-rnd()*.9999)), t=tau*rnd();
                double a=0;
                if (k>edge[b] && k<=edge[b+1] && x!=n_/2 && y!=n_/2) { const double p=S(c*X-s*Y,s*X+c*Y)*d*d; a=std::sqrt(p)/2; sum+=p; slope+=p*k*k; }
                one[std::size_t(j)]=a*r*std::cos(t); one[std::size_t(j)+1]=a*r*std::sin(t);
                if (b<3 && a>0) {
                    const double kx=c*X-s*Y, ky=s*X+c*Y;
                    big_.push_back({kx,ky,kx/k,ky/k,std::floor(om(k)/(tau/kLoop)+.5)*(tau/kLoop),t-(X+Y)*kLong[b]/(2*n_),2*a*r,b});   // a point of the sheet stands in its middle
                }
            }
            scale_[b]=sum>0 ? float(4/std::sqrt(sum)) : 1.f; steep_[b]=slope>0 ? float(std::sqrt(sum/slope)) : 1.f;
            for (int y=0;y<n_;++y) for (int x=0;x<n_;++x) {
                const std::size_t j=std::size_t(y*n_+x)*2, m=std::size_t(((n_-y)%n_)*n_+(n_-x)%n_)*2, o=std::size_t(y*n_*kBands+b*n_+x)*4;
                h[o]=float(one[j]*scale_[b]); h[o+1]=float(one[j+1]*scale_[b]); h[o+2]=float(one[m]*scale_[b]); h[o+3]=float(-one[m+1]*scale_[b]);
            }
        }
        // The waves the eye rides on: from the largest down to where half a hundredth of their strength is left out.
        std::sort(big_.begin(),big_.end(),[](const Wave& a, const Wave& b) { return a.height>b.height; });
        double all=0, sum=0; for (const Wave& w:big_) all+=w.height*w.height;
        std::size_t most=0; while (most<big_.size() && sum<all*.995) { sum+=big_[most].height*big_[most].height; ++most; }
        big_.resize(most);
        drop(dev,start_);
        gfx::TextureDesc d; d.width=n_*kBands; d.height=n_; d.format=gfx::PixelFormat::RGBA32F; d.filter=gfx::Filter::Nearest; d.data=h.data(); d.label="sea spectrum"; start_=dev.createTexture(d);
        rest_=0; for (double k=tau/kLong[kBands-1]*n_/2;k<4000;k*=1.03) rest_+=curve(k).all/k*k*.03/2;      // waves shorter than the last band: always roughness
        fresh_=true;
    }

    // One moment of the sea.
    void run(gfx::Device& dev, double t, double dt) {
        struct { float4 band[kBands], more[kBands]; float4 at; } m{};
        for (int i=0;i<kBands;++i) { m.band[i]={float(kLong[i]),float(std::cos(kTurn[i])),float(std::sin(kTurn[i])),scale_[i]}; m.more[i]={steep_[i],0,0,0}; }
        m.at={float(t<0 ? t+kLoop : t),float(model_.gravity),float(km_),float(dt)};
        if (!openTargets(dev,{step_[0],step_[1]},false,true)) return;
        moment_.use(dev); dev.setTexture(0,start_); dev.setUniforms(0,&m,sizeof(m)); dev.draw(3); dev.endPass();
        int a=0;
        for (int down=0;down<2;++down) for (int half=1;half<n_;half*=2) {
            if (!openTargets(dev,{step_[std::size_t(2-2*a)],step_[std::size_t(3-2*a)]},false,true)) return;
            const std::int32_t at[4]={half,down,0,0};
            turn_.use(dev); dev.setTexture(0,step_[std::size_t(2*a)]); dev.setTexture(1,step_[std::size_t(2*a+1)]); dev.setUniforms(0,at,sizeof(at)); dev.draw(3); dev.endPass();
            a=1-a;
        }
        const std::size_t old=std::size_t(flip_)*2; flip_=1-flip_; const std::size_t now=std::size_t(flip_)*2;
        if (!openTargets(dev,{flat_[now],flat_[now+1]},false,true)) return;
        band_.use(dev); dev.setTexture(0,step_[std::size_t(2*a)]); dev.setTexture(1,step_[std::size_t(2*a+1)]); dev.setTexture(2,flat_[old]);
        dev.setUniforms(0,&m,sizeof(m)); dev.draw(3); dev.endPass();
        // Two bands at once into the sheets, every level from the finest.
        for (int l=0;l<levels_;++l) for (int b=0;b<kBands;b+=2) {
            const int c=std::min(b+1,kBands-1);
            gfx::RenderTargetPassDesc d; d.colorCount=b==c ? 2 : 4; d.requireLinkedPrograms=true;
            for (int i=0;i<d.colorCount;++i) { auto& x=d.colors[std::size_t(i)]; x.texture=sheet_[i&1]; x.mipLevel=l; x.arrayLayer=i<2 ? b : c; x.clear=false; }
            const std::int32_t at[4]={b,c,l,0};
            const Program& p=d.colorCount==4 ? level_ : lone(dev);
            if (!dev.beginRenderTargets(d)) return;
            p.use(dev); dev.setTexture(0,flat_[now]); dev.setTexture(1,flat_[now+1]); dev.setUniforms(0,at,sizeof(at)); dev.draw(3); dev.endPass();
        }
    }
    const Program& lone(gfx::Device& dev) {
        if (!lone_.valid()) { std::string s="const int N="+std::to_string(n_)+";\n"+kLevel; s.replace(s.find("#define PAIR"),12,"//"); lone_.init(dev,"sea level",{s,2,1,std::vector<gfx::PixelFormat>(2,gfx::PixelFormat::RGBA16F)}); }
        return lone_;
    }

    void fill(Vec eye, double t) {
        const double e=planet::dot(eye,east_), n=planet::dot(eye,north_);
        const auto part=[](double x) { return float(x-std::floor(x)); };
        u_.east=pack(east_,t); u_.north=pack(north_,model_.gravity); u_.state={windy() ? 1.f : 0.f,float(rest_),float(kBeach),0};
        for (int i=0;i<kBands;++i) {
            const double c=std::cos(kTurn[i]), s=std::sin(kTurn[i]), l=kLong[i];
            u_.turn[i]={float(c/l),float(s/l),float(n_/l),float(kShoal[i])}; u_.from[i]={part((c*e+s*n)/l),part((c*n-s*e)/l),0,0};
        }
        constexpr double wide[8][2]={{1900,900},{430,270},{137,137},{41,41},{71,71},{19,19},{12,12},{6,6}};
        for (int i=0;i<8;++i) { const double a=e/wide[i][0], b=n/wide[i][1]; u_.cell[i][0]=std::int32_t(std::floor(a)); u_.cell[i][1]=std::int32_t(std::floor(b)); u_.cell[i][2]=u_.cell[i][3]=0; u_.at[i]={part(a),part(b),0,0}; }
    }

    int n_=256, levels_=8, flip_=0, key_=-1; bool fresh_=true; int frame_=0;
    double blow_=0, last_=0, km_=370, rest_=0; float scale_[kBands]{}, steep_[kBands]{};
    SeaModel model_; Vec at_{}, east_{1,0,0}, north_{0,1,0}; std::vector<Wave> big_;
    std::array<gfx::TextureHandle,4> step_{}, flat_{}; std::array<gfx::TextureHandle,2> sheet_{}; gfx::TextureHandle start_;
    std::array<gfx::TextureViewHandle,2> view_{}; gfx::SamplerHandle sampler_;
    Program moment_, turn_, band_, level_, lone_;
    struct { float4 east, north, state, turn[kBands], from[kBands], at[8]; std::int32_t cell[8][4]; } u_{};

    static constexpr const char* kSurface=R"(
layout(std140) uniform U1 { vec4 wEast,wNorth,wState,wTurn[5],wFrom[5],wAt[8]; ivec4 wCell[8]; };   // east.w: seconds, north.w: gravity; state: wind, rest of the slopes, beach
vec2 seaQ(vec3 p){ return vec2(dot(p,wEast.xyz),dot(p,wNorth.xyz)); }
vec2 seaUv(vec2 q,int i){ vec4 r=wTurn[i]; return wFrom[i].xy+vec2(r.x*q.x+r.y*q.y,r.x*q.y-r.y*q.x); }
float seaNoise(vec2 q,int i,float wx,float wy,float t,uint s){ return noisy(ivec3(wCell[i].xy,0),vec3(wAt[i].xy+q/vec2(wx,wy),t),s); }     // fixed to the planet
float seaShoal(int i,float d){ return 1.-exp(-max(d,0.)/wTurn[i].w); }
// A wind is never even.
float seaGust(vec2 q,float pix){ float a=smoothstep(400.,130.,pix), b=smoothstep(90.,30.,pix), g=0.; if(a>0.) g+=.30*a*seaNoise(q,0,1900.,900.,wEast.w*.004,401u); if(b>0.) g+=.35*b*seaNoise(q,1,430.,270.,wEast.w*.012,402u); return clamp(1.+g,.5,1.5); }
vec4 seaSurf(vec2 q,float dc,float d){
  float in1=smoothstep(8.,3.,d)*smoothstep(-2.5,-.4,d)*wState.x; if(in1<=0.||dc>14.) return vec4(0.);
  float n=seaNoise(q,2,137.,137.,.5,411u)+.4*seaNoise(q,3,41.,41.,.5,413u);
  float ph=(wEast.w+2.*sqrt(max(dc,0.)/wNorth.w)/wState.z)/8.98246+n*.55, u=fract(ph), low=max(d,0.);
  float set=clamp(.80+1.15*seaNoise(q,4,71.,71.,ph*.61,412u)+.6*seaNoise(q,5,19.,19.,ph*.83,414u),.06,1.4);     // no two waves alike, none the same along the beach
  float H=min(.62*low+.13,1.15)*set*in1, face=smoothstep(.88,1.,u), back=exp(-u*4.6), br=smoothstep(2.3,1.,low)*smoothstep(.2,.6,set);
  float e=clamp((u-.88)/.12,0.,1.), grow=dc>.02?H*(6.*e*(1.-e)/.12-4.6*back)/(sqrt(wNorth.w*dc)*wState.z*8.98246):0.;
  return vec4(H*(face+back-.22),br*in1*min(set*1.25,1.2)*(max(face*face,exp(-u*6.5))+.05),br*in1,grow); }
// spacing: of the points that are moved.
vec3 seaMove(vec2 q,float d,float dc,float spacing){ vec3 m=vec3(0.); float g=seaGust(q,spacing);
  for(int i=0;i<5;i++){ float lod=log2(max(spacing*wTurn[i].z,1e-3))+1.5; if(lod>7.) continue; m+=textureLod(SEA_MOVE,vec3(seaUv(q,i),float(i)),max(lod,0.)).xyz*seaShoal(i,d)*(i>2?g:1.); }
  m*=wState.x; if(spacing<8.) m.z+=seaSurf(q,dc,d).x*smoothstep(8.,2.5,spacing); return m; }
#ifdef SEA_FRAGMENT
vec4 seaSlope(vec2 q,float d,float pix,out float foam){ vec2 s=vec2(0.), v=vec2(wState.y); foam=0.; float g=seaGust(q,pix);
  for(int i=0;i<5;i++){ float a=seaShoal(i,d)*(i>2?g:1.); vec2 u=seaUv(q,i); vec4 t=texture(SEA_SLOPE,vec3(u,float(i)));
    // The coarsest level still has four points: repeated a thousand times in a pixel they weave a cloth over a far sea. Between them lies the mean.
    float mean=smoothstep(24.,64.,pix*wTurn[i].z); t=mix(t,vec4(0.,0.,textureLod(SEA_SLOPE,vec3(.5,.5,float(i)),16.).zw),mean);
    s+=t.xy*a; v+=max(t.zw-t.xy*t.xy,0.)*a*a; if(i<3) foam+=mix(texture(SEA_MOVE,vec3(u,float(i))).w,textureLod(SEA_MOVE,vec3(.5,.5,float(i)),16.).w,mean)*a*a*g; }
  return vec4(s*wState.x,v*wState.x+2e-5); }
#endif
)";
    // The spectrum at a moment: height, the sideways way of the water and their slopes, two real fields in a complex one.
    static constexpr const char* kMoment=R"(
layout(std140) uniform U0 { vec4 uBand[5],uMore[5],uAt; };
uniform highp sampler2D tex0; layout(location=0) out vec4 a; layout(location=1) out vec4 b;
vec2 im(vec2 v){ return vec2(-v.y,v.x); }
void main(){ ivec2 p=ivec2(gl_FragCoord.xy); int i=p.x/N; ivec2 c=ivec2(p.x%N,p.y); vec4 g=uBand[i]; vec2 n=vec2(c.x<N/2?c.x:c.x-N,c.y<N/2?c.y:c.y-N)*6.2831853/g.x, k=vec2(g.y*n.x-g.z*n.y,g.z*n.x+g.y*n.y);
  float l=length(k); vec4 h=texelFetch(tex0,p,0); if(l<=0.){ a=b=vec4(0.); return; }
  float w=sqrt(uAt.y*l*(1.+l*l/(uAt.z*uAt.z))); w=floor(w/6.13592315e-3+.5); w=6.2831853*fract(w*(uAt.x/1024.)); float cs=cos(w), sn=sin(w), f=uMore[i].x;
  vec2 z=vec2(h.x*cs+h.y*sn,h.y*cs-h.x*sn)+vec2(h.z*cs-h.w*sn,h.w*cs+h.z*sn), iz=im(z);
  a=vec4(z+im(iz*k.x/l),iz*k.y/l+im(iz*k.x*f)); b=vec4(iz*k.y+im(-z*k.x*k.x/l),-z*k.y*k.y/l+im(-z*k.x*k.y/l))*f; }
)";
    // One step of the transform (Stockham), all bands side by side.
    static constexpr const char* kStep=R"(
layout(std140) uniform U0 { ivec4 uAt; };   // half, down
uniform highp sampler2D tex0,tex1; layout(location=0) out vec4 a; layout(location=1) out vec4 b;
vec4 turn(vec4 v,vec2 w){ return vec4(v.x*w.x-v.y*w.y,v.x*w.y+v.y*w.x,v.z*w.x-v.w*w.y,v.z*w.y+v.w*w.x); }
void main(){ ivec2 p=ivec2(gl_FragCoord.xy); int h=uAt.x, x=uAt.y>0?p.y:p.x%N, base=p.x-p.x%N, j=(x/(2*h))*h+x%h; float g=6.2831853*float(x%(2*h))/float(2*h); vec2 w=vec2(cos(g),sin(g));
  ivec2 s=uAt.y>0?ivec2(p.x,j):ivec2(base+j,p.y), t=uAt.y>0?ivec2(p.x,j+N/2):ivec2(base+j+N/2,p.y);
  a=texelFetch(tex0,s,0)+turn(texelFetch(tex0,t,0),w); b=texelFetch(tex1,s,0)+turn(texelFetch(tex1,t,0),w); }
)";
    // A band by itself: the way of the water and foam; slopes and their squares, whose mean over a pixel says how rough it is.
    static constexpr const char* kBand=R"(
layout(std140) uniform U0 { vec4 uBand[5],uMore[5],uAt; };
uniform highp sampler2D tex0,tex1,tex2; layout(location=0) out vec4 a; layout(location=1) out vec4 b;
void main(){ ivec2 p=ivec2(gl_FragCoord.xy); int i=p.x/N; float k=1./uBand[i].w, f=k/uMore[i].x; vec4 A=texelFetch(tex0,p,0)*vec4(k,k,k,f), B=texelFetch(tex1,p,0)*f; float xx=1.+B.y, yy=1.+B.z, J=xx*yy-B.w*B.w;
  float fold=i==0?.62:i==1?.50:i==2?.38:-9., fo=clamp((fold-J)*2.6,0.,1.), old=texelFetch(tex2,p,0).w; a=vec4(A.y,A.z,A.x,max(fo,old*exp(-uAt.w/(i==0?5.:i==1?3.2:1.2))));
  vec2 s=vec2(A.w/max(xx,.35),B.x/max(yy,.35)); b=vec4(s,s*s); }
)";
    // A level of the sheets: the mean of what lies under its point.
    static constexpr const char* kLevel=R"(
#define PAIR
layout(std140) uniform U0 { ivec4 uAt; };   // two bands, level
uniform highp sampler2D tex0,tex1; layout(location=0) out vec4 a; layout(location=1) out vec4 b;
#ifdef PAIR
layout(location=2) out vec4 c; layout(location=3) out vec4 d;
#endif
void mean(int band,out vec4 x,out vec4 y){ ivec2 p=ivec2(gl_FragCoord.xy), o=ivec2(band*N,0); if(uAt.z==0){ x=texelFetch(tex0,p+o,0); y=texelFetch(tex1,p+o,0); return; }
  int k=1<<uAt.z>>1; x=y=vec4(0.); vec2 z=1./vec2(float(N)*5.,float(N)); for(int j=0;j<k;j++) for(int i=0;i<k;i++){ vec2 u=(vec2((p<<uAt.z)+o+ivec2(i,j)*2)+1.)*z; x+=textureLod(tex0,u,0.); y+=textureLod(tex1,u,0.); } x/=float(k*k); y/=float(k*k); }
void main(){ mean(uAt.x,a,b);
#ifdef PAIR
  mean(uAt.y,c,d);
#endif
}
)";
};

} // namespace genesis::world
