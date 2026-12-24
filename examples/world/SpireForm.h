#pragma once
// Hollow towers of baked earth in groups, and the flock that lives under them (docs/film-planets.md, M6-117): their form and the way of every animal, from numbers,
// without a video card. Spires.h draws them. The idea is of the film, the form is ours: nothing was measured off a picture of it.
// Metres; x east, y north, z up, zero in the middle of the groups on the ground.
#include "../planet/Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world::spire {

inline constexpr float kPi=3.14159265f;

/// A share 0..1 of the n-th throw for a seed.
inline float dice(std::uint32_t seed, std::uint32_t n) { std::uint32_t h=seed*0x9E3779B1u^(n+1)*0x85EBCA6Bu; h^=h>>15; h*=0xC2B2AE35u; h^=h>>13; h*=0x27D4EB2Fu; h^=h>>16; return float(h>>8)/16777216.f; }
/// Smooth noise, -1..1.
inline float noise(float x, float y, float z) {
    const float a=std::floor(x), b=std::floor(y), c=std::floor(z); const auto s=[](float t) { return t*t*(3-2*t); }; const float u=s(x-a), v=s(y-b), w=s(z-c); float sum=0;
    for (int i=0;i<8;++i) { const int p=i&1, q=i>>1&1, r=i>>2; sum+=(p ? u : 1-u)*(q ? v : 1-v)*(r ? w : 1-w)*dice(std::uint32_t(int(a)+p)*73856093u^std::uint32_t(int(b)+q)*19349663u,std::uint32_t(int(c)+r)*83492791u); }
    return sum*2-1;
}

struct Hole { float side, high, size; };       // where it looks, height of its middle, half its width
struct Tower {
    float x=0, y=0, tall=10, wide=2, wall=.4f, leanX=0, leanY=0; int ribs=6; float twist=1; std::uint32_t seed=0; std::vector<Hole> holes;
    std::array<float,2> axis(float z) const { const float k=std::clamp(z/tall,0.f,1.2f), s=k*std::sqrt(k); return {x+leanX*s+.05f*wide*std::sin(k*7+float(seed%7)),y+leanY*s+.05f*wide*std::cos(k*6+float(seed%5))}; }
    /// Radius of the outer side without its ribs and lumps: a wide foot, a slender body, a lip.
    float round(float z) const { const float k=std::clamp(z/tall,0.f,1.f), up=std::max(z,0.f); return wide*(.33f+.40f*std::pow(1-k,1.3f)+.62f*std::exp(-up/(.055f*tall+.55f)))+.16f*std::exp(-(tall-std::min(z,tall))/.55f); }
    float mouth() const { return std::max(round(tall)-wall,.3f); }
    /// How far a place of the wall is from the nearest opening: 0 its middle, 1 the size of the opening with its funnel.
    float opening(float side, float z) const {
        float best=2; const float r=round(z)*.95f;
        for (const auto& h:holes) { float a=std::fmod(side-h.side+9*kPi,2*kPi)-kPi; best=std::min(best,std::hypot(a*r/h.size,(z-h.high)/(h.size*1.3f))*(1+.14f*std::sin(3*std::atan2(z-h.high,a*r)+h.side*5))); }
        return best;
    }
};
inline constexpr float kThrough=.66f;          // of opening(): less is a hole
inline constexpr std::size_t kMostTowers=64;   // the shader has room for the ground under so many

/// Groups of towers that grew together at the foot, the highest in the middle, and single stumps between them.
inline std::vector<Tower> towers(std::uint32_t seed) {
    std::vector<Tower> all; struct Group { float far, side; int many; float tall; }; static constexpr Group groups[]{{0,0,12,36},{60,.55f,8,25},{68,2.35f,10,30},{54,3.9f,7,19},{86,5.2f,9,27}};
    std::uint32_t s=seed*977u+11; const auto draw=[&](std::uint32_t n) { return dice(s,n); };
    const auto put=[&](float x, float y, float tall) {
        Tower t; t.seed=s; t.x=x; t.y=y; t.tall=tall; t.wide=.105f*tall+.85f+.6f*draw(1); t.wall=.20f+.055f*t.wide; const float way=draw(2)*2*kPi, lean=tall*(.03f+.07f*draw(3)); t.leanX=std::cos(way)*lean; t.leanY=std::sin(way)*lean; t.ribs=5+int(draw(4)*4); t.twist=(draw(5)-.5f)*3;
        const int many=1+int(tall/4.2f+draw(6)*2); for (int i=0;i<many;++i) { const float q=t.wide*(.16f+.15f*draw(20+i))+.12f; t.holes.push_back({draw(40+i)*2*kPi,std::clamp(tall*(.18f+.70f*(i+draw(60+i))/many),q*2.2f,tall-q*2.4f),q}); }
        if (tall>11) { const int low=1+(draw(7)>.5f); for (int i=0;i<low;++i) t.holes.push_back({draw(80+i)*2*kPi,.55f,.55f+.17f*t.wide}); }     // a way in at the foot
        all.push_back(std::move(t)); s=s*69069u+1;
    };
    for (const auto& g:groups) { const float cx=std::cos(g.side)*g.far, cy=std::sin(g.side)*g.far;
        for (int i=0;i<g.many;++i) { const float a=i*2.39996f+g.side*3, d=i ? (3.4f+.03f*g.tall)*std::sqrt(float(i))+1.6f*draw(8) : 0, tall=i ? g.tall*(.88f-.66f*i/g.many)*(.72f+.45f*draw(9)) : g.tall; put(cx+std::cos(a)*d,cy+std::sin(a)*d,tall); } }
    for (int i=0;i<10;++i) { const float a=i*.628f+.9f*draw(10), d=24+75*draw(11); put(std::cos(a)*d,std::sin(a)*d,1.4f+4.2f*draw(12)*draw(13)); }
    return all;
}

/// n: the normal, and the number of the tower; more: opening()/2, how open the place is to the sky, a colour of its own, 1 inside.
struct Point { float at[3]; std::uint8_t n[4], more[4]; };
static_assert(sizeof(Point)==20);
struct Mesh { std::vector<Point> points; std::vector<std::uint32_t> index; };
inline constexpr float kDeep=1.3f, kFloor=.25f;     // metres of the foot under the ground; height of the dark floor inside

/// One skin: up the outer side, over the lip, down the inner side to the floor. At an opening both sides bend towards each other and meet; the middle is cut out by the shader.
/// coarse: times larger steps, for phones.
inline void build(Mesh& m, const Tower& t, int number, float coarse=1) {
    const int N=std::clamp(int(2*kPi*t.round(t.tall*.4f)/(.36f*coarse)),18,48), up=std::clamp(int(t.tall/(.40f*coarse)),10,60), down=std::clamp(int(t.tall/(.55f*coarse)),8,44), rows=up+1+2+down+1; const std::uint32_t first=std::uint32_t(m.points.size());
    std::vector<std::array<float,3>> at(std::size_t(rows*N)), n(at.size(),{0,0,0}); std::vector<std::array<float,3>> own(at.size());
    for (int j=0;j<rows;++j) for (int i=0;i<N;++i) {
        const float a=i*2*kPi/N, top=t.tall*(1+.085f*noise(std::cos(a)*1.4f+t.seed%97,std::sin(a)*1.4f,3.1f))+.22f*noise(std::cos(a)*5,std::sin(a)*5,float(t.seed%31));
        const bool inside=j>up+1; float z; if (j<=up) { const float k=float(j)/up; z=-kDeep+(top+kDeep)*k; } else if (j<=up+2) z=top+(j==up+1 ? .06f : 0); else { const float k=float(j-up-2)/(down+1); z=top+(kFloor-top)*k; }
        const float c=std::cos(a), s=std::sin(a), base=t.round(z), k=std::clamp(z/t.tall,0.f,1.f); const auto ax=t.axis(z); const float px=ax[0]+c*base, py=ax[1]+s*base;
        // Ribs that rain once cut, wound a little; lumps of every size; ledges of the beds the earth was laid in.
        const float rib=std::fabs(std::sin(t.ribs*.5f*a+t.twist*k*2+1.1f*noise(px*.22f,py*.22f,z*.16f))), lump=noise(px*.55f,py*.55f,z*.42f), fine=noise(px*1.7f,py*1.7f,z*1.3f), bed=std::sin(z*3.1f+5.5f*noise(px*.3f,py*.3f,z*.5f));
        const float rough=base*((.17f+.11f*(1-k))*(rib-.62f)+.17f*lump+.10f*noise(px*.21f+9,py*.21f,z*.17f))+.13f*fine+.022f*bed, outer=base+rough, inner=std::max(base+rough*.35f-t.wall,.24f), d=t.opening(a,z), bend=std::clamp((1.25f-d)/(1.25f-kThrough),0.f,1.f), soft=bend*bend*(3-2*bend);
        float r; if (!inside && j!=up+1) r=outer+(inner-outer)*soft+.10f*std::exp(-(d-1.38f)*(d-1.38f)*30); else if (j==up+1) r=(outer+inner)*.5f; else r=inner;
        const auto q=std::size_t(j*N+i); at[q]={ax[0]+c*r,ax[1]+s*r,z};
        const float deep=std::max(top-z,0.f)/(2.1f*t.mouth()), open=inside ? std::max(.55f*std::exp(-deep),std::max(.22f*(1.7f-d),.012f)) : (.50f+.50f*std::min(rib*1.25f,1.f))*(.62f+.38f*std::clamp(z/1.6f,0.f,1.f))*(1-.62f*soft)*std::clamp(1+.35f*lump,.6f,1.f);
        own[q]={std::min(d*.5f,1.f),std::clamp(open,0.f,1.f),inside ? 1.f : 0.f};
    }
    const auto id=[&](int j, int i) { return std::size_t(j*N+(i+N)%N); };
    for (int j=0;j+1<rows;++j) for (int i=0;i<N;++i) {
        const std::size_t a=id(j,i), b=id(j,i+1), c=id(j+1,i+1), d=id(j+1,i); const auto e=[&](std::size_t p, std::size_t q) { return std::array<float,3>{at[q][0]-at[p][0],at[q][1]-at[p][1],at[q][2]-at[p][2]}; }; const auto u=e(a,c), v=e(b,d);
        const std::array<float,3> f{u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]}; for (auto q:{a,b,c,d}) for (int w=0;w<3;++w) n[q][std::size_t(w)]+=f[std::size_t(w)];
        for (auto q:{a,b,c,a,c,d}) m.index.push_back(first+std::uint32_t(q));
    }
    const auto byte=[](float v) { return std::uint8_t(std::lround(std::clamp(v,0.f,1.f)*255)); }; const std::uint8_t tint=byte(dice(t.seed,90));
    for (std::size_t q=0;q<at.size();++q) { const float l=std::max(std::sqrt(n[q][0]*n[q][0]+n[q][1]*n[q][1]+n[q][2]*n[q][2]),1e-9f); m.points.push_back({{at[q][0],at[q][1],at[q][2]},{byte(n[q][0]/l*.5f+.5f),byte(n[q][1]/l*.5f+.5f),byte(n[q][2]/l*.5f+.5f),std::uint8_t(number)},{byte(own[q][0]),byte(own[q][1]),tint,byte(own[q][2])}}); }
    const auto ax=t.axis(kFloor); const std::uint32_t mid=std::uint32_t(m.points.size()); m.points.push_back({{ax[0],ax[1],kFloor-.1f},{128,128,255,std::uint8_t(number)},{255,2,tint,255}}); for (int i=0;i<N;++i) m.index.insert(m.index.end(),{first+std::uint32_t(id(rows-1,i)),first+std::uint32_t(id(rows-1,i+1)),mid});
}

// ---- the flock
struct Bird { float at[3], size, dir[3], beat; };      // where it is, its span, where it flies, the angle of its wings in turns
static_assert(sizeof(Bird)==32);

/// Thousands of small winged ones. While it is dark they come out of the shafts one after another, a column over each mouth, and gather in ribbons that wind over
/// the towers. When a sun returns they go back the way they came. Where one is follows from the time it has had, so nothing is kept but its last place.
class Flock {
public:
    static constexpr float kPour=26, kRise=16, kLag=13; static constexpr int kRibbons=9, kKnots=96;      // seconds until the last has left its shaft; from a shaft into a ribbon; a ribbon is so long
    void set(const std::vector<Tower>& t, int count, std::uint32_t seed) {
        towers_=t; drift_.assign(t.size(),{0,0}); own_.clear(); at_.clear(); time_=0; top_=0; std::vector<float> share; float sum=0; for (std::size_t i=0;i<t.size();++i) drift_[i]=aside(i); for (std::size_t i=0;i<t.size();++i) { const auto& q=t[i]; const float s=q.tall<6 || !clear(i) ? 0 : q.mouth()*q.mouth()*q.tall*q.tall; sum+=s; share.push_back(sum); top_=std::max(top_,q.tall); }
        for (int i=0;i<count;++i) {
            const auto d=[&](std::uint32_t n) { return dice(seed+std::uint32_t(i)*31u,n); }; const auto bell=[&](std::uint32_t n) { return (d(n)+d(n+1)+d(n+2)-1.5f)*1.6f; }; Own o;
            const float pick=d(0)*sum; o.tower=std::uint8_t(std::min<std::size_t>(std::size_t(std::lower_bound(share.begin(),share.end(),pick)-share.begin()),t.size()-1));
            // The highest shafts begin, the others follow; in the middle of the pouring most are on their way.
            const float late=(1-t[o.tower].tall/top_)*6; o.delay=std::min(late+(kPour-late)*std::pow(d(1),.85f),kPour); o.ribbon=std::uint8_t((o.tower+int(d(2)*3)*3)%kRibbons); o.lag=d(3)*kLag; o.a=bell(4); o.b=bell(7); o.c=bell(10); o.phase=d(13); o.rate=4.6f+1.8f*d(14); o.size=.85f+.75f*d(15)*d(15); o.spin=d(16)*2*kPi; own_.push_back(o);
        }
        at_.assign(own_.size(),{}); way_.assign(own_.size(),{0,0,1});
    }
    /// dt: seconds since the last call; dark: no sun shines there; now: any clock that runs on.
    void step(float dt, double now, bool dark) {
        time_=std::clamp(time_+(dark ? dt : -1.6f*dt),0.f,kPour+kRise); const double t=std::fmod(now,86400.); if (time_<=0) { out_=0; return; }
        for (int r=0;r<kRibbons;++r) for (int k=0;k<kKnots;++k) knots_[r][k]=lead(r,t-double(k)*kLag/(kKnots-1));
        out_=0; const float beat=float(std::fmod(t,1000.));
        for (std::size_t i=0;i<own_.size();++i) {
            const Own& o=own_[i]; const float a=std::min(time_-o.delay,kRise); auto& p=at_[i]; if (a<=0) { p[2]=-1e6f; continue; } ++out_;
            const auto q=place(o,a,beat); auto& w=way_[i];
            if (p[2]>-1e5f && dt>1e-4f) { std::array<float,3> v{(q[0]-p[0])/dt,(q[1]-p[1])/dt,(q[2]-p[2])/dt}; const float l=std::sqrt(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]); if (l>.3f) { const float k=1-std::exp(-dt*9); for (std::size_t c=0;c<3;++c) w[c]+=(v[c]/l-w[c])*k; } }
            p=q;
        }
    }
    int count() const { return int(own_.size()); }
    int out() const { return out_; }        // so many are in the air
    float time() const { return time_; }
    void clock(float seconds) { time_=std::clamp(seconds,0.f,kPour+kRise); }
    void rest() { time_=0; out_=0; for (auto& p:at_) p={0,0,-1e6f}; }
    bool flies(std::size_t i) const { return at_[i][2]>-1e5f; }
    const std::array<float,3>& at(std::size_t i) const { return at_[i]; }
    int tower(std::size_t i) const { return own_[i].tower; }
    Bird bird(std::size_t i, double now) const { const Own& o=own_[i]; const auto& p=at_[i]; const auto& w=way_[i]; return {{p[0],p[1],p[2]},o.size,{w[0],w[1],w[2]},float(std::fmod(now*o.rate+o.phase,1000.))}; }
    static constexpr float kFar=230, kTop=135;       // nobody is farther from the middle, or higher
private:
    struct Own { float delay, lag, a, b, c, phase, rate, size, spin; std::uint8_t tower, ribbon; };
    /// The head of a ribbon: round the towers, now wide and low, now narrow and high; one in three the other way.
    std::array<float,3> lead(int r, double t) const {
        const double q=r*1.7, turn=(r%3==1 ? -1 : 1)*(t*(.185+.012*r)+.8*std::sin(t*.071+q))+r*2*3.14159265/kRibbons, far=62+34*std::sin(t*.093+q*2.3)+16*std::sin(t*.213+q);
        return {float(std::cos(turn)*far),float(std::sin(turn)*far),float(top_+24+21*std::sin(t*.137+q*1.9)+9*std::sin(t*.31+q*3))};
    }
    static constexpr float kOpens=.30f, kHigh=48, kFast=12;       // how wide a column opens; as high it goes over the mouth, m, and as fast it leaves it
    /// A column leans away from the higher towers beside it.
    std::array<float,2> aside(std::size_t i) const {
        const Tower& t=towers_[i]; const auto a=t.axis(t.tall); float x=0, y=0; for (const auto& u:towers_) if (u.tall>t.tall) { const auto b=u.axis(t.tall); const float dx=a[0]-b[0], dy=a[1]-b[1], l=std::hypot(dx,dy); if (l>.01f && l<18) { x+=dx/(l*l); y+=dy/(l*l); } }
        const float l=std::hypot(x,y); return l>.01f ? std::array<float,2>{x/l*.75f,y/l*.75f} : std::array<float,2>{0,0};
    }
    std::array<float,2> middle(std::size_t i, float z) const { auto a=towers_[i].axis(z); const float over=std::min(std::max(z-towers_[i].tall,0.f),30.f); a[0]+=drift_[i][0]*over; a[1]+=drift_[i][1]*over; return a; }
    /// No higher tower stands in the way of its column.
    bool clear(std::size_t i) const {
        const Tower& t=towers_[i]; for (const auto& u:towers_) if (&u!=&t) for (float z=t.tall-1;z<u.tall*1.02f;z+=.5f) { const auto a=middle(i,z), b=u.axis(z); if (std::hypot(a[0]-b[0],a[1]-b[1])<u.round(z)*1.2f+t.mouth()*.75f+std::pow(std::max(z-t.tall,0.f),.82f)*kOpens) return false; }
        return true;
    }
    std::array<float,3> place(const Own& o, float a, float now) const {
        const Tower& t=towers_[o.tower]; const float mouth=t.mouth();
        // Up the shaft faster and faster, over the mouth the column opens.
        const float z=a<1.3f ? 1+(t.tall-1)*(a/1.3f)*(.45f+.55f*a/1.3f) : t.tall+kHigh*(1-std::exp(-(a-1.3f)*kFast/kHigh)), over=std::max(z-t.tall,0.f), ring=mouth*std::min(.15f+.35f*std::fabs(o.a),.75f)+std::pow(over,.82f)*std::min(.05f+.15f*std::fabs(o.b),kOpens), s=o.spin+a*1.9f+over*.03f; const auto ax=middle(o.tower,z);
        std::array<float,3> p{ax[0]+std::cos(s)*ring,ax[1]+std::sin(s)*ring,z}; const float from=std::max(3.f,top_*1.05f-t.tall), late=1.3f-kHigh/kFast*std::log(1-from/kHigh), k=std::clamp((a-late)/(kRise-late),0.f,1.f), w=k*k*(3-2*k); if (w<=0) return p;
        const float at=o.lag/kLag*(kKnots-1); const int i=std::min(int(at),kKnots-2); const float f=at-i; const auto& u=knots_[o.ribbon][std::size_t(i)]; const auto& v=knots_[o.ribbon][std::size_t(i)+1];
        // The ribbon swells and draws together as it goes; each keeps its place in it and wavers.
        const float breath=4.3f+2.9f*std::sin(now*.21f+o.lag*.9f+o.ribbon*1.3f), roll=now*.16f+o.lag*.35f, c=std::cos(roll), e=std::sin(roll), wave=std::sin(now*(.8f+.5f*o.phase)+o.spin)*1.3f;
        std::array<float,3> q{u[0]+(v[0]-u[0])*f+(o.a*c-o.b*e)*breath*1.5f+wave,u[1]+(v[1]-u[1])*f+o.c*breath*1.5f+wave*.6f,u[2]+(v[2]-u[2])*f+(o.a*e+o.b*c)*breath*.8f+wave*.5f};
        if (const float d=q[2]-top_-3; d<8) q[2]=top_+3+8*std::exp(d/8-1);        // none dives between the towers
        for (std::size_t j=0;j<3;++j) p[j]+=(q[j]-p[j])*w;
        return p;
    }
    std::vector<Tower> towers_; std::vector<std::array<float,2>> drift_; std::vector<Own> own_; std::vector<std::array<float,3>> at_, way_; std::array<std::array<std::array<float,3>,kKnots>,kRibbons> knots_{}; float time_=0, top_=0; int out_=0;
};

/// The body of one, for a shader that finds its corners by number: x to the right, y ahead, z up, in spans; w: how far out on the wing, -1..1, zero on the body.
struct Body { std::vector<std::array<float,4>> points; std::vector<std::uint16_t> index; };
inline Body body(bool fine) {
    Body b; const auto put=[&](float x, float y, float z, float w=0) { b.points.push_back({x,y,z,w}); return std::uint16_t(b.points.size()-1); }; const auto face=[&](std::uint16_t p, std::uint16_t q, std::uint16_t r) { b.index.insert(b.index.end(),{p,q,r}); };
    // Trunk and tail: rings along y. The tail is as long as the body and thin.
    struct Ring { float y, r, z; }; static constexpr Ring full[]{{.225f,.016f,.012f},{.175f,.030f,.012f},{.09f,.050f,.004f},{-.03f,.046f,0},{-.14f,.026f,.004f},{-.28f,.011f,.012f},{-.46f,.003f,.022f}}, few[]{{.21f,.018f,.01f},{.04f,.052f,0},{-.44f,.004f,.02f}};
    const int rings=fine ? 7 : 3, sides=fine ? 6 : 3; const Ring* line=fine ? full : few;
    for (int j=0;j<rings;++j) for (int i=0;i<sides;++i) { const float a=(i+.5f)*2*kPi/sides; put(std::cos(a)*line[j].r,line[j].y,line[j].z+std::sin(a)*line[j].r*.85f); }
    for (int j=0;j+1<rings;++j) for (int i=0;i<sides;++i) { const auto q=[&](int u, int v) { return std::uint16_t(u*sides+v%sides); }; face(q(j,i),q(j+1,i),q(j+1,i+1)); face(q(j,i),q(j+1,i+1),q(j,i+1)); }
    // The head goes out to both sides, as that of a hammer shark, and ends in a point in front.
    if (fine) for (int s=-1;s<=1;s+=2) { const auto in=put(0,.200f,.034f), low=put(0,.205f,-.010f), nose=put(0,.285f,.004f), out=put(s*.088f,.222f,.014f), back=put(s*.030f,.178f,.012f); face(in,nose,out); face(in,out,back); face(low,out,nose); face(low,back,out); }
    // Wings of skin: an arm in front, three fingers, the edge behind drawn in between them.
    for (int s=-1;s<=1;s+=2) {
        if (fine) {
            static constexpr float span[]{.03f,.13f,.23f,.31f,.40f,.50f}, front[]{.095f,.135f,.150f,.128f,.085f,-.010f}, rear[]{-.115f,-.075f,-.135f,-.055f,-.095f,-.055f}; std::uint16_t a[6], m[6], r[6];
            for (int i=0;i<6;++i) { const float x=s*span[i], w=s*span[i]*2; a[i]=put(x,front[i],.018f-.012f*i/5,w); m[i]=put(x,front[i]*.45f+rear[i]*.55f,.026f-.014f*i/5,w); r[i]=put(x,rear[i],.004f,w); }
            for (int i=0;i<5;++i) { face(a[i],a[i+1],m[i+1]); face(a[i],m[i+1],m[i]); face(m[i],m[i+1],r[i+1]); face(m[i],r[i+1],r[i]); }
        } else { const auto a=put(s*.02f,.10f,.015f,s*.04f), c=put(s*.24f,.145f,.012f,s*.48f), d=put(s*.5f,-.02f,0,float(s)), e=put(s*.22f,-.12f,.004f,s*.44f), g=put(s*.02f,-.11f,.01f,s*.04f); face(a,c,e); face(a,e,g); face(c,d,e); }
    }
    return b;
}

/// The same animal for the eye a few metres off: smooth, with arms, fingers, legs and claws. n: how it faces at rest. Corners of the wings have w=2x, all others 0.
struct Fine { struct Corner { float at[4], n[3], part; }; std::vector<Corner> points; std::vector<std::uint16_t> index; };      // part: 0 trunk, 1 skin of a wing, 2 arm or finger, 3 leg, 4 claw
inline Fine fine() {
    Fine f; using V=std::array<float,3>; const auto put=[&](V p, float w, V n, float part) { const float l=std::max(std::hypot(n[0],n[1],n[2]),1e-9f); f.points.push_back({{p[0],p[1],p[2],w},{n[0]/l,n[1]/l,n[2]/l},part}); };
    const auto net=[&](std::size_t from, int rows, int cols, bool round) { for (int j=0;j+1<rows;++j) for (int i=0;i<(round ? cols : cols-1);++i) { const auto q=[&](int u, int v) { return std::uint16_t(from+std::size_t(u*cols+v%cols)); }; for (auto k:{q(j,i),q(j+1,i),q(j+1,i+1),q(j,i),q(j+1,i+1),q(j,i+1)}) f.index.push_back(k); } };
    const auto along=[](const float* v, int n, float t) { t=std::clamp(t,0.f,1.f)*float(n-1); const int i=std::min(int(t),n-2); const float x=t-float(i), a=v[std::max(i-1,0)], b=v[i], c=v[i+1], d=v[std::min(i+2,n-1)]; return b+.5f*x*(c-a+x*(2*a-5*b+4*c-d+x*(3*(b-c)+d-a))); };
    // Trunk from the snout to the end of the tail: a deep chest, a waist, vertebrae along the back.
    static constexpr float line[]{.300f,.270f,.225f,.170f,.090f,-.010f,-.110f,-.200f,-.320f,-.460f}, wide[]{.002f,.012f,.022f,.030f,.050f,.048f,.029f,.017f,.009f,.0015f}, deep[]{.002f,.010f,.017f,.027f,.052f,.046f,.026f,.015f,.008f,.0015f}, high[]{.000f,.002f,.006f,.010f,.002f,.000f,.004f,.009f,.014f,.022f};
    constexpr int kRings=34, kSides=12; const auto trunk=[&](float t, float a) { const float y=along(line,10,t), bone=std::max(std::sin(a),0.f); return V{std::cos(a)*along(wide,10,t),y,along(high,10,t)+std::sin(a)*along(deep,10,t)*(1+.10f*std::pow(bone,8.f)*std::sin(t*kPi*52))}; };
    const auto across=[](V a, V b) { return V{a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]}; }; const auto less=[](V a, V b) { return V{a[0]-b[0],a[1]-b[1],a[2]-b[2]}; };
    std::size_t from=f.points.size(); for (int j=0;j<kRings;++j) for (int i=0;i<kSides;++i) { const float t=float(j)/(kRings-1), a=i*2*kPi/kSides; put(trunk(t,a),0,across(less(trunk(std::min(t+.01f,1.f),a),trunk(std::max(t-.01f,0.f),a)),less(trunk(t,a+.05f),trunk(t,a-.05f))),0); } net(from,kRings,kSides,true);
    // The head goes out to both sides, as that of a hammer shark.
    from=f.points.size(); for (int j=0;j<13;++j) for (int i=0;i<10;++i) { const float u=float(j)/6-1, a=i*2*kPi/10, k=std::sqrt(std::max(1-std::pow(std::fabs(u),3.5f),0.f)), chord=(.036f-.014f*std::fabs(u))*k+.0008f, thick=(.017f-.006f*std::fabs(u))*k+.0006f; put({u*.094f,.214f+.020f*u*u+std::cos(a)*chord,.010f+.006f*u*u+std::sin(a)*thick},0,{u*std::pow(std::fabs(u),4.f)*1.2f,std::cos(a)/chord*.02f,std::sin(a)/thick*.01f},0); } net(from,13,10,true);
    // A limb through points, thinner to its end; w follows x on a wing.
    const auto limb=[&](std::initializer_list<V> through, float r0, float r1, bool wing, float part) {
        std::vector<V> v(through); const int n=int(v.size()), rows=(n-1)*3+1; const std::size_t first=f.points.size(); std::vector<float> c[3]; for (const auto& q:v) for (int k=0;k<3;++k) c[k].push_back(q[std::size_t(k)]);
        const auto at=[&](float t) { return V{along(c[0].data(),n,t),along(c[1].data(),n,t),along(c[2].data(),n,t)}; };
        for (int j=0;j<rows;++j) { const float t=float(j)/float(rows-1), r=(r0+(r1-r0)*t)*(1+.35f*std::pow(std::fabs(std::cos(t*float(n-1)*kPi)),10.f)); const V p=at(t), go=less(at(std::min(t+.02f,1.f)),at(std::max(t-.02f,0.f))); V e=across(go,{0,0,1}); const float l=std::max(std::hypot(e[0],e[1],e[2]),1e-9f); e={e[0]/l,e[1]/l,e[2]/l}; for (int i=0;i<5;++i) { const float a=i*2*kPi/5; const V m{e[0]*std::cos(a),e[1]*std::cos(a),std::sin(a)}; put({p[0]+m[0]*r,p[1]+m[1]*r,p[2]+m[2]*r},wing ? 2*p[0] : 0,m,part); } } net(first,rows,5,true); };
    static constexpr float front[]{.095f,.128f,.150f,.137f,.105f,.058f,-.010f}, rear[]{-.115f,-.128f,-.140f,-.135f,-.105f,-.092f,-.055f};       // over x=.03.. .5
    for (int s=-1;s<=1;s+=2) {
        // Skin between a body, an arm and three fingers: drawn in between their ends, hollow between the fingers.
        constexpr int kSpan=25, kDeepness=7; const auto skin=[&](float u, float v) { const float gap=std::fabs(std::sin(u*4*kPi)), a=along(front,7,u), b=along(rear,7,u)+.055f*gap*std::min(1.f,(1-u)*4+.25f), hollow=gap*std::sin(v*kPi); return V{s*(.03f+.47f*u),a+(b-a)*v,.020f-.014f*u+.010f*std::sin(v*kPi)+.012f*hollow}; };
        from=f.points.size(); for (int j=0;j<kSpan;++j) for (int i=0;i<kDeepness;++i) { const float u=float(j)/(kSpan-1), v=float(i)/(kDeepness-1); const V p=skin(u,v), n=across(less(skin(std::min(u+.01f,1.f),v),skin(std::max(u-.01f,0.f),v)),less(skin(u,std::max(v-.01f,0.f)),skin(u,std::min(v+.01f,1.f)))); put(p,2*p[0],n,1); } net(from,kSpan,kDeepness,false);
        const auto on=[&](float u, float v) { V p=skin(u,v); p[2]+=.002f; return p; };
        limb({on(0,.06f),on(.18f,.03f),on(.42f,.02f)},.0125f,.0080f,true,2); limb({on(.42f,.02f),on(.62f,.01f),on(.82f,.01f),on(1,.1f)},.0070f,.0016f,true,2);
        limb({on(.42f,.02f),on(.33f,.45f),on(.25f,1)},.0058f,.0014f,true,2); limb({on(.42f,.02f),on(.48f,.5f),on(.50f,1)},.0058f,.0014f,true,2); limb({on(.42f,.02f),on(.66f,.4f),on(.75f,1)},.0058f,.0014f,true,2);
        const V wrist=on(.42f,.02f); limb({wrist,{wrist[0]+s*.012f,wrist[1]+.030f,wrist[2]+.004f},{wrist[0]+s*.004f,wrist[1]+.048f,wrist[2]-.010f}},.0050f,.0006f,true,4);
        // Legs trail behind; it hangs by their claws.
        limb({{s*.018f,-.090f,.000f},{s*.050f,-.160f,-.014f},{s*.036f,-.270f,-.006f},{s*.040f,-.400f,-.004f}},.0150f,.0045f,false,3); for (int k=-1;k<=1;++k) limb({{s*.040f,-.398f,-.004f},{s*.040f+k*.012f,-.432f,.004f},{s*.040f+k*.016f,-.458f,-.008f}},.0040f,.0005f,false,4);
    }
    return f;
}

} // namespace genesis::world::spire
