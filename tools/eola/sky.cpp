// The air and clouds of Eola for stills of the city (tools/eola/city.py, docs/eola.md): a march through noise on the processor, no video card.
//   sky env OUT.raw                                     1024x512 floats rgb, the whole sky round the city without the sun's disc
//   sky view OUT.raw W H FOV_X EYEx,y,z TOx,y,z [DEPTH.raw]     rgb and the share of light that comes through from behind; DEPTH: metres along the look, W*H floats
// Metres, +Z up, zero at 1.3 bar. The deck lies 2.5 km below, towers of cloud stand out of it, thin veils hang high over the city.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
#include <atomic>
struct V { float x,y,z; V operator+(V b) const { return {x+b.x,y+b.y,z+b.z}; } V operator-(V b) const { return {x-b.x,y-b.y,z-b.z}; } V operator*(float k) const { return {x*k,y*k,z*k}; } V operator*(V b) const { return {x*b.x,y*b.y,z*b.z}; } };
static float dot(V a, V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static V unit(V a) { return a*(1/std::sqrt(dot(a,a))); }
static V cross(V a, V b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
static float mix(float a, float b, float t) { return a+(b-a)*t; }
static float step3(float a, float b, float x) { x=std::clamp((x-a)/(b-a),0.f,1.f); return x*x*(3-2*x); }
static constexpr float kPi=3.14159265f, kRadius=6.2e7f;
static const float kUp=11*kPi/180, kAz=305*kPi/180;
static const V kSun{std::cos(kUp)*std::cos(kAz),std::cos(kUp)*std::sin(kAz),std::sin(kUp)}, kLight{5.4f,3.75f,2.2f};

static std::uint32_t hash(int x, int y, int z) { std::uint32_t h=std::uint32_t(x)*1597334673u^std::uint32_t(y)*3812015801u^std::uint32_t(z)*2798796415u; h=(h^h>>15)*2246822519u; h=(h^h>>13)*3266489917u; return h^h>>16; }
static float noise(V p) {      // -1..1, values of a lattice
    const float fx=std::floor(p.x), fy=std::floor(p.y), fz=std::floor(p.z); const int i=int(fx), j=int(fy), k=int(fz); const auto e=[](float t) { return t*t*t*(t*(t*6-15)+10); }; const float x=e(p.x-fx), y=e(p.y-fy), z=e(p.z-fz);
    const auto g=[&](int a, int b, int c) { return float(hash(i+a,j+b,k+c)>>8)*1.1920929e-7f-1; };
    return mix(mix(mix(g(0,0,0),g(1,0,0),x),mix(g(0,1,0),g(1,1,0),x),y),mix(mix(g(0,0,1),g(1,0,1),x),mix(g(0,1,1),g(1,1,1),x),y),z);
}
static float cells(V p) {      // 1 in the middle of a clump, 0 between them
    const int i=int(std::floor(p.x)), j=int(std::floor(p.y)), k=int(std::floor(p.z)); float best=9;
    for (int c=-1;c<2;++c) for (int b=-1;b<2;++b) for (int a=-1;a<2;++a) { const auto h=hash(i+a,j+b,k+c); const V q{i+a+(h&1023)/1023.f-p.x,j+b+(h>>10&1023)/1023.f-p.y,k+c+(h>>20&1023)/1023.f-p.z}; best=std::min(best,dot(q,q)); }
    return 1-std::min(std::sqrt(best),1.f);
}
/// Top of the clouds over a place: a rolling deck, here and there a tower.
static float roof(float x, float y) {
    const V p{x*.00011f,y*.00016f,3.7f}; const float roll=noise(p)*.6f+noise(p*2.3f)*.3f+noise(p*5.1f)*.15f;
    const float tower=step3(.05f,.42f,noise(V{x*.00011f+7.3f,y*.00011f+1.9f,9.1f})*.75f+noise(V{x*.00036f,y*.00036f,2.2f})*.4f), off=step3(2600,6500,std::sqrt(x*x+y*y));
    return -2300+roll*900+tower*(500+2900*off);
}
static float density(V p, bool fine) {
    const float high=p.z+(p.x*p.x+p.y*p.y)/(2*kRadius); float d=0;
    if (high<3600) {
        const float top=roof(p.x,p.y), deep=(top-high)/700; if (deep>-1.9f) {
            const V q=p*.00115f+V{0,0,noise(p*.0004f)*.5f}; float s=deep*1.25f+(cells(q*.42f)-.45f)*2.1f+(cells(q)-.45f)*1.3f+(cells(q*2.7f)-.45f)*.5f; if (fine && s>-.35f && s<.9f) s+=(cells(q*7.1f)-.45f)*.25f+(cells(q*18.3f)-.45f)*.13f+noise(q*41.f)*.045f;
            d=std::max(step3(.02f,.42f,s),step3(1.9f,2.8f,deep))*.016f;
        }
    }
    if (high>4200 && high<5600) { const float w=noise(V{p.x*.00012f,p.y*.00042f,high*.0006f})+.5f*noise(V{p.x*.0005f,p.y*.0015f,high*.002f})+(fine ? .25f*noise(V{p.x*.002f,p.y*.005f,high*.004f}) : 0); d+=step3(.25f,1.1f,w)*step3(4200,4700,high)*step3(5600,5000,high)*.00035f; }
    return d;
}
static float phase(float c, float g) { return (1-g*g)/(4*kPi*std::pow(1+g*g-2*g*c,1.5f)); }
/// Clear air: colour of the sky along a look.
static V sky(V d) {
    const float c=dot(d,kSun), h=std::max(d.z,0.f), low=std::exp(-h*5.5f); const V zenith{.115f,.235f,.33f}, rim{.95f,.56f,.36f}, away{.42f,.33f,.42f};
    const float to=.5f+.5f*c; V o=zenith*(1-low)+(away*(1-to*to)+rim*(to*to))*low; const float glow=std::pow(std::max(c,0.f),9.f)*.55f+std::pow(std::max(c,0.f),90.f)*1.1f; return o+V{1.f,.60f,.28f}*glow;
}
static V march(V eye, V d, float end, float jitter, float& through) {
    V sum{0,0,0}; through=1; const float c=dot(d,kSun), ph=.62f*phase(c,.72f)+.38f*phase(c,-.12f), soft=phase(c,.25f); float t=20+jitter*40, sunlit=1; int owed=0;
    for (int i=0;i<1500 && t<end && through>.01f;++i) {
        const V p=eye+d*t; const float high=p.z+(p.x*p.x+p.y*p.y)/(2*kRadius); if (d.z>.02f && high>5700) break; float dt=std::max(16.f,t*.0035f); const float edge=high<3600 ? high-roof(p.x,p.y) : 9999; if (edge>900) dt=std::max(dt,std::min(edge*.22f,900.f)); dt=std::min(dt,end-t+1);
        const float s=density(p,t<14000);
        if (s>1e-6f) {
            if (owed--<=0) { float depth=0, a=30; for (int k=0;k<7;++k) { const float w=a*1.0f; depth+=density(p+kSun*(a+w*.5f),k<3)*w; a*=1.95f; } sunlit=depth; owed=1; }
            const float T1=std::exp(-sunlit), T2=std::exp(-sunlit*.33f), T3=std::exp(-sunlit*.10f); const float powder=1-.55f*std::exp(-s*260);
            const float open=std::clamp((high-roof(p.x,p.y)+900)/1300,.12f,1.f); const V amb=V{.33f,.33f,.42f}*open+V{.26f,.14f,.10f}*(1-open)*.55f;
            const V lit=kLight*((ph*T1*2.6f+soft*T2*1.05f+.014f*T3)*powder)+amb*.34f; const V warm=lit*V{1.f,.955f,.885f};
            const float k=1-std::exp(-s*dt); const float haze=std::exp(-t/46000.f); const V air=sky(unit(V{d.x,d.y,std::max(d.z,.012f)})); sum=sum+(warm*haze+air*(1-haze))*(through*k); through*=1-k;
        }
        t+=dt*(.8f+.4f*float(hash(i,int(jitter*65536),5)&255)/255);
    }
    return sum;
}
static V look(V eye, V d, float depth, float jitter, float& through) {
    const V o=march(eye,d,std::min(depth,140000.f),jitter,through); if (depth<1e6f) { const float k=1-std::exp(-depth/46000.f); const V a=sky(unit(V{d.x,d.y,std::max(d.z,.012f)})); const V r=o+a*(through*k); through*=1-k; return r; }
    const V far=d.z<0 ? sky(unit(V{d.x,d.y,.004f}))*.92f : sky(d); return o+far*through;
}
int main(int argc, char** argv) {
    if (argc<3) return 2; const bool env=!std::strcmp(argv[1],"env"); if (!env && argc<8) return 2; const int w=env ? 1024 : std::atoi(argv[3]), h=env ? 512 : std::atoi(argv[4]); V eye{0,-900,0}, f{1,0,0}, r{}, u{}; float wide=1; std::vector<float> depth;
    if (!env) { V to; if (std::sscanf(argv[6],"%f,%f,%f",&eye.x,&eye.y,&eye.z)!=3 || std::sscanf(argv[7],"%f,%f,%f",&to.x,&to.y,&to.z)!=3) return 2; f=unit(to-eye); r=unit(cross(f,{0,0,1})); u=cross(r,f); wide=std::tan(float(std::atof(argv[5]))*kPi/360);
        if (argc>8) { depth.resize(std::size_t(w)*h); if (FILE* q=std::fopen(argv[8],"rb")) { if (std::fread(depth.data(),4,depth.size(),q)!=depth.size()) return 3; std::fclose(q); } else return 3; } }
    std::vector<float> out(std::size_t(w)*h*4); std::atomic<int> row{0}; std::vector<std::thread> all;
    for (unsigned k=0;k<std::max(1u,std::thread::hardware_concurrency());++k) all.emplace_back([&] { for (int y;(y=row++)<h;) for (int x=0;x<w;++x) {
        const std::size_t i=std::size_t(y)*w+x; V d; float end=1e9f; if (env) { const float az=(.5f-(x+.5f)/w)*2*kPi, up=(.5f-(y+.5f)/h)*kPi; d={std::cos(up)*std::cos(az),std::cos(up)*std::sin(az),std::sin(up)}; }
        else { const V v=f+r*((2*(x+.5f)/w-1)*wide)+u*((1-2*(y+.5f)/h)*wide*h/w); d=unit(v); if (!depth.empty() && depth[i]<1e6f) end=depth[i]*std::sqrt(dot(v,v)); }
        const float j=float(std::fmod(52.9829189*std::fmod(.06711056*x+.00583715*y,1.),1.)); float t; const V c=look(eye,d,end,j,t); out[i*4]=c.x; out[i*4+1]=c.y; out[i*4+2]=c.z; out[i*4+3]=t; } });
    for (auto& t:all) t.join(); FILE* q=std::fopen(argv[2],"wb"); if (!q) return 1; std::fwrite(out.data(),4,out.size(),q); std::fclose(q); return 0;
}
