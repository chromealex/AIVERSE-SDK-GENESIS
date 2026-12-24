#pragma once
// Where floating mountains, pillars and arches of rock stand over a wide land: fiction (docs/film-planets.md, Pandora). The land has no edge one could draw: crowds
// of them thin out over tens of kilometres, with bare gaps between. Cells of the planet's cube, each with the heights of its ground; what stands in a cell
// follows from its number and those heights alone, so it is the same on every way in. No renderer.
//
//   growIsleGround(surface,cell,bytes)                     // in a worker
//   IsleGround g; g.read(bytes,size); for (const Stand& s:isleStands(place,radius,cell,g))
#include "Isles.h"

namespace genesis::planet {

/// What stands somewhere: a rock, its axes, the metres its water can fall, the great one it belongs to.
struct Stand { Isle of; IsleFrame frame; double room=0; int crowd=0; };

/// Heights of the ground over a cell, over the radius, m.
struct IsleGround {
    static constexpr int kSide=65; std::vector<float> h;
    bool read(const std::uint8_t* b, std::size_t size) { if (size!=kSide*kSide*4) return false; h.resize(kSide*kSide); std::memcpy(h.data(),b,size); return true; }
    double at(double u, double v) const { u=std::clamp(u,0.,1.)*(kSide-1); v=std::clamp(v,0.,1.)*(kSide-1); const int i=std::min(int(u),kSide-2), j=std::min(int(v),kSide-2); const double x=u-i, y=v-j; const auto q=[&](int a, int b) { return double(h[std::size_t((j+b)*kSide+i+a)]); }; return (q(0,0)*(1-x)+q(1,0)*x)*(1-y)+(q(0,1)*(1-x)+q(1,1)*x)*y; }
    struct Range { double low=1e9, high=-1e9, mean=0; };
    /// Within `r` of a place, both as shares of the side.
    Range round(double u, double v, double r) const { Range o; int n=0; const int k=int(std::ceil(r*(kSide-1))); const int i0=int(std::lround(u*(kSide-1))), j0=int(std::lround(v*(kSide-1))); for (int j=std::max(j0-k,0);j<=std::min(j0+k,kSide-1);++j) for (int i=std::max(i0-k,0);i<=std::min(i0+k,kSide-1);++i) { if ((i-i0)*(i-i0)+(j-j0)*(j-j0)>k*k+1) continue; const double q=h[std::size_t(j*kSide+i)]; o.low=std::min(o.low,q); o.high=std::max(o.high,q); o.mean+=q; ++n; } if (n) o.mean/=n; else o={0,0,0}; return o; }
};
inline void growIsleGround(const Surface& s, const Tile& t, std::vector<std::uint8_t>& out) {
    constexpr int n=IsleGround::kSide; std::vector<float> h(n*n); std::array<Vec,8> d; std::array<double,8> v;
    for (int k=0;k<n*n;k+=8) { for (int l=0;l<8;++l) { const int q=std::min(k+l,n*n-1); d[std::size_t(l)]=t.at(double(q%n)/(n-1),double(q/n)/(n-1)); } s.heights(d,60,v); for (int l=0;l<8 && k+l<n*n;++l) h[std::size_t(k+l)]=float(v[std::size_t(l)]); }
    out.resize(h.size()*4); std::memcpy(out.data(),h.data(),out.size());
}

/// Cells are about nine kilometres wide. Their tiles differ from those of isleTile() by the level.
inline int isleCellLevel(double radius) { return std::clamp(int(std::lround(std::log2(radius*kPi/2/9000))),6,20); }

class IsleLand : Lattice {
public:
    IsleLand(const IslePlace& p, double radius) : p_(p), radius_(radius), middle_(direction(p.lat,p.lon)), axis_(isleFrame(p,{},radius)) {}
    static constexpr double kReach=1.35;                // of `wide`: nothing stands farther out

    /// How thickly the land is set here, 0..1.
    double crowded(Vec d) const {
        if (p_.wide<=0) return 0; const double off=length(d-middle_)*radius_/(p_.wide*1000); if (off>kReach) return 0;
        const double torn=off+.55*wave(d,52000,1)+.25*wave(d,17000,2); return (1-ramp(.45,1.05,torn))*(1-ramp(kReach-.2,kReach,off));
    }
    std::vector<Stand> stands(const Tile& cell, const IsleGround& g) const {
        std::vector<Stand> out; const double side=cell.side(radius_); int crowd=0;
        for (int k=0;k<kTries;++k) { const Seat s=seat(cell,k); if (!s.on) continue;
            // A place is left to the wider of two that meet, the same in both cells.
            bool free=true; for (int y=-1;y<=1 && free;++y) for (int x=-1;x<=1 && free;++x) { Tile c=cell; c.x+=x; c.y+=y; if (c.x<0 || c.y<0 || c.x>=(1<<c.level) || c.y>=(1<<c.level)) continue; for (int q=0;q<kTries && free;++q) { if (!x && !y && q==k) continue; const Seat o=seat(c,q); if (o.on && (o.room>s.room || (o.room==s.room && o.dice>s.dice)) && length(o.up-s.up)*radius_<o.room+s.room) free=false; } }
            if (free) { ++crowd; settle(out,s,cell,g,side,crowd); }
        }
        return out;
    }

private:
    static constexpr int kTries=26;
    struct Seat { bool on=false; Rock rock=Rock::Mount; double u=0, v=0, size=0, room=0; Vec up; std::uint32_t dice=0; };
    IslePlace p_; double radius_; Vec middle_; IsleFrame axis_;

    double wave(Vec d, double metres, std::uint32_t s) const { const double k=radius_/metres; return noise<false>({0,0,0},Vec3<Real>{Real(float(d.x*k)),Real(float(d.y*k)),Real(float(d.z*k))},p_.seed*31u+s).v[0]; }
    /// Few sizes and few numbers, so that hundreds of rocks share some dozens of meshes.
    static double sized(double r) { double s=12; while (s*1.17<r) s*=1.36; return std::round(s); }
    static std::uint32_t cast(std::uint32_t h, int many) { return 40001u+std::uint32_t(bergPart(h,77)*many)*7919u; }
    Seat seat(const Tile& c, int k) const {
        std::uint32_t h=(p_.seed+std::uint32_t(k)*7919u)*0x9E3779B1u; for (const std::uint32_t v:{std::uint32_t(c.face),std::uint32_t(c.x),std::uint32_t(c.y)}) { h=(h^v)*0x85EBCA77u; h^=h>>13; }
        const auto r=[&](std::uint32_t q) { return bergPart(h,q*0x9E3779B1u); }; Seat s; s.dice=h; s.u=r(1); s.v=r(2); s.up=c.at(s.u,s.v); const double much=crowded(s.up); if (much<=0) return s;
        const double thick=.30+.95*Lattice::ramp(-.25,.40,wave(s.up,13000,3)); if (r(3)>much*thick) return s;
        const double kind=r(4), big=r(5); s.rock=k<2 && kind<.55 ? Rock::Arch : kind<.62 ? Rock::Mount : kind<.76 ? Rock::Back : Rock::Stack;
        s.size=s.rock==Rock::Arch ? 700+std::floor(big*3)*260 : s.rock==Rock::Stack ? 30+45*big : sized(s.rock==Rock::Back ? 80+190*big*big : 95+390*std::pow(big,1.7)); s.room=s.rock==Rock::Arch ? s.size*1.9 : s.rock==Rock::Stack ? 260+300*r(6) : s.size*2.25+50;
        const Vec q=axis_.way(s.up*radius_-axis_.y*radius_); if (std::fabs(q.x)<6200+s.room && std::fabs(q.z)<900+s.room) return s;        // the valley with islands of its own (islesOver)
        s.on=true; return s;
    }
    void settle(std::vector<Stand>& out, const Seat& s, const Tile& cell, const IsleGround& g, double side, int crowd) const {
        const std::size_t first=out.size(); std::uint32_t n=100; const auto r=[&](double a, double b) { return a+(b-a)*bergPart(s.dice,(++n)*0x9E3779B1u); }; std::vector<IsleShape> made;
        const Vec east=isleWay(s.up,0), right=cross(east,s.up);
        const auto put=[&](Rock rock, double size, std::uint32_t seed, double x, double z, double turn, double from, double room) {
            const IsleShape q(seed,size,rock); const Vec up=normalize(s.up*radius_+east*x+right*z);
            if (rock!=Rock::Arch) for (std::size_t i=first;i<out.size();++i) { const auto& o=out[i]; const auto& p=made[i-first]; const double off=length(o.frame.y-up)*radius_, gap=6+.08*size, other=length(o.frame.at)-radius_; if (off>(q.radius()+p.radius())*1.25+gap) continue; if (from+q.bottom()>other+p.top()+gap || from+q.top()<other+p.bottom()-gap) continue; return; }
            out.push_back({{seed,size,x,z,from,rock},isleFrame(up,isleWay(up,turn),radius_+from),room,crowd}); made.push_back(q); };
        const auto within=[&](Vec d) { double a, b; const double k=double(1<<cell.level)*.5; faceOf(d,a,b); return std::array<double,2>{std::clamp((a+1)*k-cell.x,0.,1.),std::clamp((b+1)*k-cell.y,0.,1.)}; };
        const auto ground=[&](Vec d) { const auto q=within(d); return g.at(q[0],q[1]); };
        const auto under=[&](double x, double z, double wide) { const auto q=within(normalize(s.up*radius_+east*x+right*z)); return g.round(q[0],q[1],wide/side); };
        const auto block=[&](double size, double x, double z) { const std::uint32_t seed=cast(s.dice+(++n)*37u,3); const Vec up=normalize(s.up*radius_+east*x+right*z); const double from=ground(up)+size*r(.25,1.5); out.push_back({{seed,size,x,z,from,Rock::Stack},isleFrame(up,isleWay(up,r(0,2*kPi)),radius_+from),0,crowd}); made.emplace_back(seed,size,Rock::Stack); };
        if (s.rock==Rock::Arch) {
            // Two to four rings, one behind the other, each a little turned.
            const int many=2+int(r(0,2.99)); const double start=r(0,2*kPi); double turn=start, best=1e300;
            // The ring spans whatever lies lower than its feet: of eight ways the one with feet at one height and the deepest ground between.
            for (int i=0;i<8;++i) { const double t=start+i*kPi/8; const Vec w=isleWay(s.up,t); const double a=ground(normalize(s.up*radius_+w*s.size)), b=ground(normalize(s.up*radius_-w*s.size)), m=ground(s.up); if (const double bad=std::fabs(a-b)+std::max(m-std::min(a,b),0.)*2+std::min(m-std::min(a,b),0.)*.5; bad<best) { best=bad; turn=t; } }
            const Vec way=isleWay(s.up,turn), aside=cross(way,s.up);
            for (int i=0;i<many;++i) {
                const double back=(i-(many-1)*.5)*s.size*r(.50,.68), slide=r(-.45,.45)*s.size, size=s.size-std::floor(r(0,2.99))*130, own=turn+r(-.35,.35); const std::uint32_t seed=cast(s.dice+std::uint32_t(i)*77u,2); const Vec d=aside*back+way*slide, at=s.up*radius_+d, to=isleWay(s.up,own);
                const double a=ground(normalize(at+to*size)), b=ground(normalize(at-to*size)), top=ground(normalize(at)); const double from=std::min(a,b)+size*.02; if (std::fabs(a-b)>size*.55 || top>from+size*.55) continue;       // no room for a gate
                put(Rock::Arch,size,seed,dot(d,east),dot(d,right),own,from,0);
                // What has come down from it lies about the feet, the great blocks nearest.
                for (int foot=-1;foot<=1;foot+=2) for (int k=0;k<9;++k) { const double far=size*(.13+.32*std::pow(r(0,1),1.6)), t=r(0,2*kPi); const Vec o=d+to*(foot*size*.99)+east*(std::sin(t)*far)+right*(std::cos(t)*far); block(sized(std::max(size*r(.012,.055),12.)),dot(o,east),dot(o,right)); }
            }
        } else if (s.rock==Rock::Stack) {
            const int many=4+int(r(0,8)); for (int i=0;i<many;++i) { const double a=r(0,2*kPi), far=s.room*std::sqrt(r(0,.8)), x=std::cos(a)*far, z=std::sin(a)*far, size=sized(s.size*r(.45,1.15)); const std::uint32_t seed=cast(s.dice+std::uint32_t(i)*131u,3); put(Rock::Stack,size,seed,x,z,r(0,2*kPi),ground(normalize(s.up*radius_+east*x+right*z))+IsleShape(seed,size,Rock::Stack).deep()*r(.48,.72),0);
                for (int k=0;k<3;++k) { const double t=r(0,2*kPi), off=size*r(1.2,2.6); block(sized(std::max(size*r(.15,.4),12.)),x+std::cos(t)*off,z+std::sin(t)*off); } }
        } else {
            const std::uint32_t seed=cast(s.dice,4); const IsleShape q(seed,s.size,s.rock); const auto low=under(0,0,s.size*1.2); const double from=std::max(low.high+40,low.mean+90)-q.bottom()*.86+r(0,1)*r(60,1100); put(s.rock,s.size,seed,0,0,r(0,2*kPi),from,from-low.low);
            // About it smaller ones, the smaller the more, above, beside and below.
            for (int i=0;i<36;++i) { const double a=r(0,2*kPi), size=sized(std::max(s.size*(.06+.42*std::pow(r(0,1),i<22 ? 1.8 : 3.2)),12.)), far=s.size*(i<22 ? r(1.15,2.3) : r(1.9,3.4)); const Rock rock=r(0,1)<.8 ? Rock::Mount : Rock::Back; const std::uint32_t own=cast(s.dice+std::uint32_t(i)*919u,4); const double up=from+s.size*r(-2.3,.9); if (up+IsleShape(own,size,rock).bottom()<low.high+15) continue; put(rock,size,own,std::cos(a)*far,std::sin(a)*far,r(0,2*kPi),up,up-low.low); }
        }
    }
};

/// Creepers from one rock to another: where they leave the first and the second, in the axes of the first, with sags between. Nothing where the two are too far.
inline IsleMesh isleRopes(const IsleShape& a, const IsleFrame& fa, const IsleShape& b, const IsleFrame& fb, std::uint32_t seed) {
    IsleMesh m; const auto r=[&](std::uint32_t k) { return bergPart(seed,k*0x9E3779B1u); }; const Vec to=fa.in(fb.at); const double flat=std::hypot(to.x,to.z); if (flat<1) return m; const Vec way{to.x/flat,0,to.z/flat}, side{-way.z,0,way.x};
    const double small=std::min(a.radius(),b.radius()); const int many=5+int(std::min(small*.12,14.)); std::uint32_t k=1;
    for (int i=0;i<many;++i,k+=20) {
        const double at=(r(k)-.5)*1.1, ya=-a.deep()*(.02+.40*r(k+1)), yb=-b.deep()*(.02+.40*r(k+2));
        const Vec oa=way*(a.reach()*1.05)+side*(at*a.radius())+Vec{0,ya,0}; const double ta=a.drop(oa,way*-1,a.reach()*1.3); if (ta<0) continue; const Vec A=oa-way*(ta+.8);
        const Vec wb=fb.way(fa.x*-way.x+fa.z*-way.z), sb=fb.way(fa.x*side.x+fa.z*side.z); const Vec ob=wb*(b.reach()*1.05)+sb*(at*b.radius())+Vec{0,yb,0}; const double tb=b.drop(ob,wb*-1,b.reach()*1.3); if (tb<0) continue; const Vec B=fa.in(fb.out(ob-wb*(tb+.8)));
        const double span=length(B-A); if (span<4 || span>small*3.2+120) continue; const double sag=span*(.08+.22*r(k+3)), w=std::clamp(.10+small*.0022,.12,.55)*(.55+.9*r(k+4)); std::vector<Vec> line; const int parts=std::clamp(int(span/9),8,28); for (int q=0;q<=parts;++q) { const double t=double(q)/parts; Vec p=A+(B-A)*t; p.y-=sag*4*t*(1-t); p=p+side*(std::sin(t*9+r(k+5)*6)*span*.006); line.push_back(p); }
        isleRope(m,line,w,w*.8,.85); for (int q=1;q<parts;++q) for (int e=0;e<2;++e) if (const std::uint32_t h=seed*31u+std::uint32_t(i*97+q*2+e); bergPart(h,5)<.62) { const double tall=1.5+7*bergPart(h,6)*bergPart(h,7); isleStrip(m,line[std::size_t(q)]+(line[std::size_t(q+1)]-line[std::size_t(q)])*bergPart(h,8),{way.x,.3,way.z},tall,.45+tall*.07,.85,.9,h); }
    }
    return m;
}

} // namespace genesis::planet
