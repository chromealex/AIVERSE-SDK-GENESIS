#pragma once
// The skin of a thing that is known as a distance: at(x,y,z,stuff) in metres, negative inside. For what no cells can show: domes, bent walls, slopes. Whoever thinks makes one
// (src/Hollows.h), it goes into the file behind the poles and sheets (src/Raised.h), and whoever shows it thins it and lays bark, straw or blocks on it.
//   auto c=mass::cast(at,room,box,.1)       // at: the distance and the stuff there; room: below 0 in the free space of the house; box: x0 y0 z0 x1 y1 z1; the last one: metres of a cell
// Dual contouring: one point to a cell, put where the planes of the skin in it meet, so that an edge stays an edge at any angle. What is thinner than a cell is lost.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace genesis::world::mass {
struct Cast {
    struct Face { std::array<std::uint32_t,3> v{}; std::uint8_t stuff=0; }; struct Way { std::array<float,3> at{}, out{}; float wide=0; std::uint8_t what=0; };      // stuff: aiverse::genesis::fabric::Kind + 1; what: 0 a door, its sill; 1 a hole for light, its middle
    std::vector<std::array<float,3>> p; std::vector<std::uint8_t> in; std::vector<Face> face; std::vector<Way> ways; static constexpr std::uint32_t kMark=0x54534143u, kMost=2000000;       // "CAST"; in: of each point, 1 where it looks into a room
    bool empty() const { return face.empty(); }
    /// Points to a fine part of the box, faces as steps between their points: about ten bytes a point.
    void write(std::vector<std::uint8_t>& o) const {
        const auto put=[&](const auto& v) { const auto* b=reinterpret_cast<const std::uint8_t*>(&v); o.insert(o.end(),b,b+sizeof v); }; const auto step=[&](std::int64_t d) { std::uint64_t u=d<0 ? std::uint64_t(-d)*2-1 : std::uint64_t(d)*2; for (;u>127;u>>=7) o.push_back(std::uint8_t(u|128)); o.push_back(std::uint8_t(u)); };
        std::array<float,3> lo{}, wide{}; for (int a=0;a<3;++a) { float x0=1e9f, x1=-1e9f; for (const auto& q:p) { x0=std::min(x0,q[std::size_t(a)]); x1=std::max(x1,q[std::size_t(a)]); } lo[std::size_t(a)]=x0; wide[std::size_t(a)]=std::max(x1-x0,1e-3f); }
        put(kMark); put(std::uint32_t(p.size())); put(std::uint32_t(face.size())); put(std::uint32_t(ways.size())); put(lo); put(wide); for (const auto& q:p) for (std::size_t a=0;a<3;++a) put(std::uint16_t((q[a]-lo[a])/wide[a]*65535+.5f)); for (std::size_t i=0;i<p.size();i+=8) { std::uint8_t b=0; for (std::size_t k=0;k<8 && i+k<p.size();++k) b|=std::uint8_t((in[i+k]!=0)<<k); put(b); }
        std::int64_t was=0; for (std::size_t i=0;i<face.size();) { std::size_t e=i; while (e<face.size() && face[e].stuff==face[i].stuff) ++e; put(face[i].stuff); step(std::int64_t(e-i)); for (;i<e;++i) for (auto v:face[i].v) { step(std::int64_t(v)-was); was=v; } } for (const auto& w:ways) { put(w.at); put(w.out); put(w.wide); put(w.what); } }
    /// Reads one from `at` on and moves `at` behind it; false: there is none, or it is damaged, and `at` stays.
    bool read(const std::uint8_t* from, std::size_t size, std::size_t& at) {
        std::size_t q=at; bool ok=true; const auto get=[&](auto& v) { if (!ok || size-q<sizeof v) { ok=false; return; } std::memcpy(&v,from+q,sizeof v); q+=sizeof v; }; const auto step=[&] { std::uint64_t u=0; for (int s=0;s<63;s+=7) { std::uint8_t b=0; get(b); u|=std::uint64_t(b&127)<<s; if (b<128) break; } return u&1 ? -std::int64_t(u/2+1) : std::int64_t(u/2); };
        std::uint32_t mark=0, n=0, m=0, k=0; get(mark); get(n); get(m); get(k); if (!ok || mark!=kMark || n>kMost || m>2*kMost || k>10000 || size-q<std::size_t(n)*6) return false; Cast c; std::array<float,3> lo{}, wide{}; get(lo); get(wide); for (std::size_t a=0;a<3;++a) if (!std::isfinite(lo[a]+wide[a])) return false; c.p.resize(n); c.in.resize(n);
        for (auto& e:c.p) for (std::size_t a=0;a<3;++a) { std::uint16_t v=0; get(v); e[a]=lo[a]+wide[a]*float(v)/65535; } for (std::size_t i=0;i<n;i+=8) { std::uint8_t b=0; get(b); for (std::size_t j=0;j<8 && i+j<n;++j) c.in[i+j]=b>>j&1; }
        std::int64_t was=0; while (ok && c.face.size()<m) { Face f; get(f.stuff); const auto run=step(); if (!ok || run<=0 || std::size_t(run)>m-c.face.size() || !f.stuff) return false; for (std::int64_t i=0;i<run && ok;++i) { for (auto& v:f.v) { was+=step(); if (was<0 || was>=std::int64_t(n)) return false; v=std::uint32_t(was); } c.face.push_back(f); } } for (;ok && k>0;--k) { Way w; get(w.at); get(w.out); get(w.wide); get(w.what); c.ways.push_back(w); }
        if (!ok) return false; *this=std::move(c); at=q; return true; }
};

/// The skin. at(x,y,z,stuff&) may be off by half where it is far from the skin, but never have the wrong sign.
template <class At, class Room> inline Cast cast(At&& at, Room&& room, const std::array<double,6>& box, double cell) {
    Cast o; const int X=int((box[3]-box[0])/cell)+2, Y=int((box[4]-box[1])/cell)+2, Z=int((box[5]-box[2])/cell)+2; if (X<2 || Y<2 || Z<2 || double(X)*Y*Z>6e7) return o; using Stuff=std::uint8_t; const auto id=[&](int i, int j, int k) { return (std::size_t(k)*std::size_t(Y)+std::size_t(j))*std::size_t(X)+std::size_t(i); };
    const auto x=[&](double i) { return box[0]+i*cell; }; const auto y=[&](double j) { return box[1]+j*cell; }; const auto z=[&](double k) { return box[2]+k*cell; }; Stuff none=0; std::vector<float> d(std::size_t(X)*std::size_t(Y)*std::size_t(Z),1e3f);
    // Blocks whose middle is far from any skin are of one side.
    constexpr int B=4; const double far=B*cell*1.8; for (int k=0;k<Z;k+=B) for (int j=0;j<Y;j+=B) for (int i=0;i<X;i+=B) { const double m=at(x(i+1.5),y(j+1.5),z(k+1.5),none); const bool all=std::fabs(m)<far; for (int c=k;c<std::min(Z,k+B);++c) for (int b=j;b<std::min(Y,j+B);++b) for (int a=i;a<std::min(X,i+B);++a) d[id(a,b,c)]=float(all ? at(x(a),y(b),z(c),none) : m); }
    const auto slope=[&](double a, double b, double c) { constexpr double e=.004; std::array<double,3> n{at(a+e,b,c,none)-at(a-e,b,c,none),at(a,b+e,c,none)-at(a,b-e,c,none),at(a,b,c+e,none)-at(a,b,c-e,none)}; const double l=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]); if (l<1e-9) return std::array<double,3>{0,0,1}; for (auto& v:n) v/=l; return n; };
    // Where the skin crosses the lines between the nodes, and which way it looks there.
    struct Cross { float at[3], n[3]; Stuff stuff; }; std::vector<Cross> cross; std::array<std::vector<std::int32_t>,3> on; for (auto& v:on) v.assign(d.size(),-1);
    for (int k=0;k<Z;++k) for (int j=0;j<Y;++j) for (int i=0;i<X;++i) for (int a=0;a<3;++a) { const int I=i+(a==0), J=j+(a==1), K=k+(a==2); if (I>=X || J>=Y || K>=Z) continue; double u=d[id(i,j,k)], v=d[id(I,J,K)]; if ((u<0)==(v<0)) continue; double lo=0, hi=1, t=.5; for (int s=0;s<7;++s) { t=s<3 ? std::clamp(lo+(hi-lo)*u/(u-v),lo+.05*(hi-lo),hi-.05*(hi-lo)) : .5*(lo+hi); const double w=at(x(i+(a==0)*t),y(j+(a==1)*t),z(k+(a==2)*t),none); if ((w<0)==(u<0)) { lo=t; u=w; } else { hi=t; v=w; } } t=.5*(lo+hi);
        const double px=x(i+(a==0)*t), py=y(j+(a==1)*t), pz=z(k+(a==2)*t); const auto n=slope(px,py,pz); Stuff s=0; at(px-n[0]*.012,py-n[1]*.012,pz-n[2]*.012,s); on[std::size_t(a)][id(i,j,k)]=std::int32_t(cross.size()); cross.push_back({{float(px),float(py),float(pz)},{float(n[0]),float(n[1]),float(n[2])},s}); }
    // One point to a cell: where the planes meet, but not outside it.
    std::vector<std::int32_t> spot(d.size(),-1); for (int k=0;k+1<Z;++k) for (int j=0;j+1<Y;++j) for (int i=0;i+1<X;++i) { int m=0; std::array<const Cross*,12> q{}; for (int a=0;a<3;++a) for (int e=0;e<4;++e) { const int b=(a+1)%3, c=(a+2)%3; int g[3]{i,j,k}; g[b]+=e&1; g[c]+=e>>1; const auto r=on[std::size_t(a)][id(g[0],g[1],g[2])]; if (r>=0) q[std::size_t(m++)]=&cross[std::size_t(r)]; } if (!m) continue;
        double mid[3]{}; for (int e=0;e<m;++e) for (int a=0;a<3;++a) mid[a]+=q[std::size_t(e)]->at[a]/m; double A[3][3]{}, r[3]{}; for (int e=0;e<m;++e) { const auto& c=*q[std::size_t(e)]; double h=0; for (int a=0;a<3;++a) h+=c.n[a]*(c.at[a]-mid[a]); for (int a=0;a<3;++a) { r[a]+=c.n[a]*h; for (int b=0;b<3;++b) A[a][b]+=double(c.n[a])*c.n[b]; } } for (int a=0;a<3;++a) A[a][a]+=.04*m;
        const double D=A[0][0]*(A[1][1]*A[2][2]-A[1][2]*A[2][1])-A[0][1]*(A[1][0]*A[2][2]-A[1][2]*A[2][0])+A[0][2]*(A[1][0]*A[2][1]-A[1][1]*A[2][0]); double s[3]{}; for (int a=0;a<3;++a) { double M[3][3]; std::memcpy(M,A,sizeof M); for (int b=0;b<3;++b) M[b][a]=r[b]; s[a]=(M[0][0]*(M[1][1]*M[2][2]-M[1][2]*M[2][1])-M[0][1]*(M[1][0]*M[2][2]-M[1][2]*M[2][0])+M[0][2]*(M[1][0]*M[2][1]-M[1][1]*M[2][0]))/D; }
        const double lo[3]{x(i),y(j),z(k)}; std::array<float,3> p; double n[3]{}; for (int a=0;a<3;++a) p[std::size_t(a)]=float(std::clamp(mid[a]+s[a],lo[a]-.1*cell,lo[a]+1.1*cell)); for (int e=0;e<m;++e) for (int a=0;a<3;++a) n[a]+=q[std::size_t(e)]->n[a]; const double l=std::max(1e-9,std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2])); spot[id(i,j,k)]=std::int32_t(o.p.size()); o.p.push_back(p); o.in.push_back(std::uint8_t(room(p[0]+n[0]/l*.1,p[1]+n[1]/l*.1,p[2]+n[2]/l*.1)<0)); }
    for (int k=0;k<Z;++k) for (int j=0;j<Y;++j) for (int i=0;i<X;++i) for (int a=0;a<3;++a) { const auto c=on[std::size_t(a)][id(i,j,k)]; if (c<0) continue; const int g[3]{i,j,k}, b=(a+1)%3, e=(a+2)%3; if (g[b]<1 || g[e]<1) continue; std::array<std::uint32_t,4> v{}; bool ok=true; for (int s=0;s<4;++s) { int q[3]{i,j,k}; q[b]-=s==0 || s==3; q[e]-=s<2; const auto w=spot[id(q[0],q[1],q[2])]; ok&=w>=0; v[std::size_t(s)]=std::uint32_t(w); } if (!ok || !cross[std::size_t(c)].stuff) continue;
        if (d[id(i,j,k)]>=0) std::swap(v[1],v[3]); const auto far2=[&](int s, int t) { double r=0; for (std::size_t q=0;q<3;++q) { const double w=o.p[v[std::size_t(s)]][q]-o.p[v[std::size_t(t)]][q]; r+=w*w; } return r; }; const auto st=cross[std::size_t(c)].stuff; if (far2(0,2)<=far2(1,3)) { o.face.push_back({{v[0],v[1],v[2]},st}); o.face.push_back({{v[0],v[2],v[3]},st}); } else { o.face.push_back({{v[1],v[2],v[3]},st}); o.face.push_back({{v[1],v[3],v[0]},st}); } }
    return o;
}
} // namespace genesis::world::mass
