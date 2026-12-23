#pragma once
// Heights of a map tile, 256 x 256, as the difference to what its wider neighbour already says (docs/desktop.md).
//
// A tile is grown from the one a zoom wider by a smooth curve; what is missing goes through wavelets (CDF 9/7), is rounded to a share of the pixel
// and coded by its neighbours. Where the difference would not be seen no tile is kept at all: the application grows it.
// What a tile grows to decides how its code is read, so every machine has to come to the same numbers to the last bit: compile everything that includes
// this with -ffp-contract=off. A sum and a product joined into one step round otherwise, and a coast falls to pieces.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::relief {

constexpr int N=256, kLevels=5;
using Field=std::vector<float>;

// ---- a bit goes by the share of its likes so far, told by a quick and a slow memory; carries as in LZMA ----------------------------------------
struct Bit { std::uint16_t a=32768, b=32768; unsigned p() const { return std::clamp((unsigned(a)+b)>>5,32u,4064u); } void see(int v) { a=std::uint16_t(v ? a-(a>>4) : a+((65535-a)>>4)); b=std::uint16_t(v ? b-(b>>7) : b+((65535-b)>>7)); } };   // p: of a zero, of 4096

class Writer {
public:
    void bit(Bit& c,int v) { const auto r=(range>>12)*c.p(); if (v) low+=r, range-=r; else range=r; c.see(v); push(); }
    void plain(unsigned v,int n) { while (n--) { range>>=1; if (v>>n&1) low+=range; push(); } }
    std::vector<std::uint8_t> end() { for (int i=0;i<5;++i) shift(); while (!out.empty() && !out.back()) out.pop_back(); return std::move(out); }
private:
    void push() { while (range<(1u<<24)) { range<<=8; shift(); } }
    void shift() {
        if (std::uint32_t(low)<0xff000000u || low>>32) { if (first) first=false; else out.push_back(std::uint8_t(held+(low>>32))); for (;more;--more) out.push_back(std::uint8_t(0xff+(low>>32))); held=std::uint8_t(low>>24); } else ++more;
        low=(low&0x00ffffff)<<8;
    }
    std::uint64_t low=0; std::uint32_t range=0xffffffff; std::uint8_t held=0; std::uint64_t more=0; bool first=true; std::vector<std::uint8_t> out;
};
class Reader {
public:
    Reader(const std::uint8_t* p,std::size_t n) : at(p), end(p+n) { for (int i=0;i<4;++i) code=code<<8|next(); }
    int bit(Bit& c) { const auto r=(range>>12)*c.p(); int v; if (code<r) range=r, v=0; else code-=r, range-=r, v=1; c.see(v); pull(); return v; }
    unsigned plain(int n) { unsigned v=0; while (n--) { range>>=1; const int q=code>=range; if (q) code-=range; v=v<<1|unsigned(q); pull(); } return v; }
private:
    unsigned next() { return at<end ? *at++ : 0u; }
    void pull() { while (range<(1u<<24)) { range<<=8; code=code<<8|next(); } }
    const std::uint8_t *at, *end; std::uint32_t range=0xffffffff, code=0;
};

// ---- wavelets ------------------------------------------------------------------------------------------------------------------------------------
inline constexpr float kLift[4]={-1.586134342f,-.052980118f,.882911075f,.443506852f}, kLow=1.149604398f;      // low band times kLow: a level keeps the squares
inline void lines(float* v,int n,int step,int count,int next,bool back) {      // `count` lines of n numbers, side by side
    static thread_local std::vector<float> t; t.resize(std::size_t(n*count)); const int h=n/2;
    const auto row=[&](int i) { return t.data()+std::ptrdiff_t(i)*count; };
    const auto lift=[&](int odd,float k) { for (int i=odd;i<n;i+=2) { const float *a=row(i ? i-1 : 1), *b=row(i+1<n ? i+1 : n-2); float* o=row(i); for (int c=0;c<count;++c) o[c]+=k*(a[c]+b[c]); } };
    if (!back) {
        for (int i=0;i<n;++i) for (int c=0;c<count;++c) row(i)[c]=v[i*step+c*next];
        lift(1,kLift[0]); lift(0,kLift[1]); lift(1,kLift[2]); lift(0,kLift[3]);
        for (int i=0;i<h;++i) for (int c=0;c<count;++c) { v[i*step+c*next]=row(2*i)[c]*kLow; v[(h+i)*step+c*next]=row(2*i+1)[c]/kLow; }
    } else {
        for (int i=0;i<h;++i) for (int c=0;c<count;++c) { row(2*i)[c]=v[i*step+c*next]/kLow; row(2*i+1)[c]=v[(h+i)*step+c*next]*kLow; }
        lift(0,-kLift[3]); lift(1,-kLift[2]); lift(0,-kLift[1]); lift(1,-kLift[0]);
        for (int i=0;i<n;++i) for (int c=0;c<count;++c) v[i*step+c*next]=row(i)[c];
    }
}
inline void waves(Field& f,bool back) {
    if (!back) for (int l=0,n=N;l<kLevels;++l,n/=2) { lines(f.data(),n,1,n,N,false); lines(f.data(),n,N,n,1,false); }
    else for (int l=kLevels-1,n=N>>l;l>=0;--l,n*=2) { lines(f.data(),n,N,n,1,true); lines(f.data(),n,1,n,N,true); }
}

// ---- what is said about a coefficient: how large those around it and the one above it are ------------------------------------------------------------
struct Model { std::array<Bit,6*3*10> none; std::array<Bit,10*12> more; std::array<Bit,1024> sea; };
template<class Code> void band(Code&& code,std::vector<int>& q,int x0,int y0,int n,int level,Model& m) {      // code(contexts.., value) reads or writes
    for (int y=0;y<n;++y) for (int x=0;x<n;++x) {
        const int at=(y0+y)*N+x0+x, w=x ? std::abs(q[std::size_t(at-1)]) : 0, u=y ? std::abs(q[std::size_t(at-N)]) : 0, a=x&&y ? std::abs(q[std::size_t(at-N-1)]) : 0, b=y&&x+1<n ? std::abs(q[std::size_t(at-N+1)]) : 0;
        const int up=level<kLevels ? std::min(std::abs(q[std::size_t((y0+y)/2*N+(x0+x)/2)]),2) : 0, s=2*(w+u)+a+b, k=s<5 ? s : s<7 ? 5 : s<11 ? 6 : s<18 ? 7 : s<36 ? 8 : 9;
        code(m.none[std::size_t((std::min(level,5)*3+up)*10+k)],&m.more[std::size_t(k*12)],q[std::size_t(at)]);
    }
}
template<class Code> void all(Code&& code,std::vector<int>& q,Model& m) {
    band(code,q,0,0,N>>kLevels,kLevels,m);
    for (int l=kLevels-1;l>=0;--l) { const int n=N>>(l+1); band(code,q,n,0,n,l,m); band(code,q,0,n,n,l,m); band(code,q,n,n,n,l,m); }
}
/// The contexts of the sea: seven pixels before this one and what the wider tile says.
inline int seaAt(const std::vector<std::uint8_t>& s,const std::vector<std::uint8_t>& g,int x,int y) {
    const auto v=[&](int i,int j) { return i<0 || i>=N || j<0 ? 0 : int(s[std::size_t(j*N+i)]); }; const auto w=[&](int i,int j) { return int(g[std::size_t(std::min(j,N-1)*N+std::min(i,N-1))]); };
    return v(x-1,y)|v(x-2,y)<<1|v(x-1,y-1)<<2|v(x,y-1)<<3|v(x+1,y-1)<<4|v(x+2,y-1)<<5|v(x,y-2)<<6|w(x,y)<<7|w(x+1,y+1)<<8|w(std::max(x-1,0),y+1)<<9;
}

// ---- one zoom to the next ---------------------------------------------------------------------------------------------------------------------------
inline std::array<float,4> weights(float t) { return {((2-t)*t-1)*t/2,((3*t-5)*t*t+2)/2,((4-3*t)*t+1)*t/2,(t-1)*t*t/2}; }
/// `at(i,j)`: heights of the wider zoom around the quarter (i, j) of its tile, i and j from -2 to 257. Zoom 11 and on: the sea is zero.
template<class At> Field grow(const At& at,int i,int j,int z) {
    static thread_local std::vector<float> t; const int w=132; t.resize(std::size_t(w*N)); Field o(N*N); const auto a=weights(.75f), b=weights(.25f);
    // Pixel p of the finer tile lies at p/2-1/4 of the wider: between the pixels p/2-1 and p/2 where p is even, else p/2 and p/2+1.
    for (int y=0;y<w;++y) for (int x=0;x<N;++x) { const int c=i*128+(x>>1)-(x&1 ? 0 : 1); const auto& k=x&1 ? b : a; const int r=j*128-2+y; t[std::size_t(y*N+x)]=k[0]*at(c-1,r)+k[1]*at(c,r)+k[2]*at(c+1,r)+k[3]*at(c+2,r); }
    for (int y=0;y<N;++y) { const int c=2+(y>>1)-(y&1 ? 0 : 1); const auto& k=y&1 ? b : a; const float *p=&t[std::size_t((c-1)*N)], *q=p+N, *r=q+N, *s=r+N; float* v=&o[std::size_t(y*N)]; for (int x=0;x<N;++x) v[x]=k[0]*p[x]+k[1]*q[x]+k[2]*r[x]+k[3]*s[x]; }
    if (z>10) for (int y=0;y<N;++y) for (int x=0;x<N;++x) { const float near=at(i*128+(x>>1),j*128+(y>>1)); float& v=o[std::size_t(y*N+x)]; if (z==11 ? near<=0 : near==0) v=0; else if (near>0 && v<.25f) v=.25f; }
    return o;
}
inline bool wet(float h,int z) { return z>10 ? h==0 : h<=0; }
/// Bytes: the rounding (metres, float), 0 no sea, 1 all sea, 2 a coast; then the code.
inline std::vector<std::uint8_t> write(const Field& h,const Field& g,int z,float step,Model m) {
    std::vector<std::uint8_t> s(N*N), w(N*N); int seas=0; for (std::size_t i=0;i<s.size();++i) seas+=s[i]=wet(h[i],z), w[i]=wet(g[i],z);
    const std::uint8_t kind=!seas ? 0 : seas==N*N ? 1 : 2; std::vector<std::uint8_t> o(5); std::copy_n(reinterpret_cast<const std::uint8_t*>(&step),4,o.data()); o[4]=kind;
    if (kind==1 && z>10) return o;
    Writer to; if (kind==2) for (int y=0;y<N;++y) for (int x=0;x<N;++x) to.bit(m.sea[std::size_t(seaAt(s,w,x,y))],s[std::size_t(y*N+x)]);
    Field r(N*N); for (std::size_t i=0;i<r.size();++i) r[i]=(s[i] ? z>10 ? 0.f : z>8 ? std::min(g[i],-.25f) : h[i] : h[i])-g[i];
    waves(r,false); std::vector<int> q(N*N); for (std::size_t i=0;i<q.size();++i) { const float a=std::fabs(r[i])/step; const int n=int(a+.36f); q[i]=r[i]<0 ? -n : n; }
    all([&](Bit& none,Bit* more,int v) {
        const int a=std::abs(v); to.bit(none,a>0); if (!a) return; to.plain(v<0,1);
        int i=0; for (;i<12;++i) { to.bit(more[i],a-1>i); if (a-1<=i) return; }
        const unsigned e=unsigned(a-13)+1; int n=0; while (e>>(n+1)) ++n; to.plain((1u<<n)-1,n); to.plain(0,1); to.plain(e&((1u<<n)-1),n);
    },q,m);
    const auto b=to.end(); o.insert(o.end(),b.begin(),b.end()); return o;
}
inline Field read(const std::uint8_t* p,std::size_t n,const Field& g,int z,Model m) {
    float step; std::copy_n(p,4,reinterpret_cast<std::uint8_t*>(&step)); const int kind=p[4]; if (kind==1 && z>10) return Field(N*N,0.f);
    Reader in(p+5,n-5); std::vector<std::uint8_t> s(N*N,std::uint8_t(kind==1)), w(N*N); if (kind==2) { for (std::size_t i=0;i<w.size();++i) w[i]=wet(g[i],z); for (int y=0;y<N;++y) for (int x=0;x<N;++x) s[std::size_t(y*N+x)]=std::uint8_t(in.bit(m.sea[std::size_t(seaAt(s,w,x,y))])); }
    std::vector<int> q(N*N); all([&](Bit& none,Bit* more,int& v) {
        if (!in.bit(none)) { v=0; return; } const bool less=in.plain(1); int a=1, i=0; for (;i<12 && in.bit(more[i]);++i) ++a;
        if (i==12) { int k=0; while (in.plain(1)) ++k; a+=int((1u<<k|in.plain(k))-1); } v=less ? -a : a;
    },q,m);
    Field r(N*N); for (std::size_t i=0;i<r.size();++i) r[i]=q[i] ? (std::fabs(float(q[i]))-(std::abs(q[i])<3 ? .06f : 0.f))*step*(q[i]<0 ? -1.f : 1.f) : 0.f; waves(r,true);
    for (std::size_t i=0;i<r.size();++i) { r[i]+=g[i]; if (s[i]) r[i]=z>10 ? 0.f : std::min(r[i],-.25f); else if (z<=10) r[i]=std::max(r[i],.25f); else if (std::fabs(r[i])<.25f) r[i]=r[i]<0 ? -.25f : .25f; }
    return r;
}
/// Holes and needles of the archive, as planet/Heights.h mends them: they must not be coded.
inline void mend(Field& h,double pixel) {
    const float deep=float(std::max(40.,2.5*pixel)); std::vector<std::pair<std::size_t,float>> found;
    for (int turn=0;turn<3;++turn) {
        found.clear();
        for (int j=0;j<N;++j) for (int i=0;i<N;++i) {
            const std::size_t at=std::size_t(j*N+i); const float v=h[at], side=h[i<255 ? at+1 : at-1], other=h[i ? at-1 : at+1]; if (std::fabs(side-v)<deep && std::fabs(other-v)<deep) continue;
            const float above=h[j ? at-N : at+N], below=h[j<255 ? at+N : at-N]; if (std::fabs(above-v)<deep && std::fabs(below-v)<deep) continue;
            float sum=0; int far=0, every=0; for (int b=std::max(j-1,0);b<=std::min(j+1,255);++b) for (int a=std::max(i-1,0);a<=std::min(i+1,255);++a) { if (a==i && b==j) continue; ++every; const float q=h[std::size_t(b*N+a)]; if (std::fabs(q-v)>=deep) sum+=q, ++far; }
            if (far*8>=every*5) found.push_back({at,sum/float(far)});
        }
        if (found.empty()) return;
        for (const auto& [at,v]:found) h[at]=v;
    }
}

} // namespace genesis::relief
