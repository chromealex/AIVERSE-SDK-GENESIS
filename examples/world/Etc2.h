#pragma once
// Pictures packed on the page for a phone: ETC2 with eight bits of alpha, sixteen bytes for four by four texels, a quarter of the memory. Cards of phones do not
// know BC7 (Bc7.h). Two halves with a shade of their own each, or a plane where the colours run evenly; no search over the ends, so it is as quick as Bc7::block().
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace genesis::world::etc2 {

inline constexpr int kShades[8][2]={{2,8},{5,17},{9,29},{13,42},{18,60},{24,80},{33,106},{47,183}};
inline constexpr int kSteps[16][8]={{-3,-6,-9,-15,2,5,8,14},{-3,-7,-10,-13,2,6,9,12},{-2,-5,-8,-13,1,4,7,12},{-2,-4,-6,-13,1,3,5,12},{-3,-6,-8,-12,2,5,7,11},{-3,-7,-9,-11,2,6,8,10},{-4,-7,-8,-11,3,6,7,10},{-3,-5,-8,-11,2,4,7,10},
    {-2,-6,-8,-10,1,5,7,9},{-2,-5,-8,-10,1,4,7,9},{-2,-4,-8,-10,1,3,7,9},{-2,-5,-7,-10,1,4,6,9},{-3,-4,-7,-10,2,3,6,9},{-1,-2,-3,-10,0,1,2,9},{-4,-6,-8,-9,3,5,7,8},{-3,-5,-7,-9,2,4,6,8}};
inline int clamp8(int v) { return std::clamp(v,0,255); }
inline int near(float v, int most) { return std::clamp(int(v*float(most)/255.f+.5f),0,most); }
inline void write(std::uint64_t v, std::uint8_t* out) { for (int i=0;i<8;++i) out[i]=std::uint8_t(v>>(56-8*i)); }

/// The alpha of a square, eight bytes.
inline std::uint64_t alpha(const std::uint8_t* p) {
    int low=255, high=0; for (int i=0;i<16;++i) { low=std::min(low,int(p[i*4+3])); high=std::max(high,int(p[i*4+3])); }
    // One value for all: the table with a step of nothing, its fifth.
    if (low==high) { std::uint64_t v=std::uint64_t(low)<<56|1ull<<52|13ull<<48; for (int n=0;n<16;++n) v|=4ull<<(45-3*n); return v; }
    int best=1<<30, base=0, times=1, table=0; std::uint64_t steps=0;
    for (int t=0;t<16 && best;++t) {
        const int down=kSteps[t][3], up=kSteps[t][7], m=std::clamp((high-low+(up-down)/2)/(up-down),1,15);
        for (int k=m;k<=std::min(m+1,15);++k) {
            const int b=clamp8((low+high-(up+down)*k)/2); int wrong=0; std::uint64_t s=0;
            for (int n=0;n<16 && wrong<best;++n) {
                const int a=p[((n&3)*4+(n>>2))*4+3]; int least=1<<30, at=0;
                for (int i=0;i<8;++i) { const int d=clamp8(b+kSteps[t][i]*k)-a; if (d*d<least) { least=d*d; at=i; } }
                wrong+=least; s|=std::uint64_t(at)<<(45-3*n);
            }
            if (wrong<best) { best=wrong; base=b; times=k; table=t; steps=s; }
        }
    }
    return std::uint64_t(base)<<56|std::uint64_t(times)<<52|std::uint64_t(table)<<48|steps;
}

/// The colour of a square, eight bytes.
inline std::uint64_t colour(const std::uint8_t* p) {
    std::uint64_t made=0; int least=1<<30;
    for (int flip=0;flip<2 && least;++flip) {
        float mean[2][3]{}; const auto half=[&](int x, int y) { return flip ? y>>1 : x>>1; };
        for (int y=0;y<4;++y) for (int x=0;x<4;++x) for (int c=0;c<3;++c) mean[half(x,y)][c]+=p[(y*4+x)*4+c]/8.f;
        int fine[2][3], base[2][3]; bool close=true; for (int s=0;s<2;++s) for (int c=0;c<3;++c) fine[s][c]=near(mean[s][c],31);
        for (int c=0;c<3;++c) { const int d=fine[1][c]-fine[0][c]; close&=d>=-4 && d<=3; }
        std::uint64_t v=std::uint64_t(flip)<<32;
        if (close) { v|=1ull<<33; for (int c=0;c<3;++c) { v|=std::uint64_t(fine[0][c])<<(59-8*c)|std::uint64_t((fine[1][c]-fine[0][c])&7)<<(56-8*c); for (int s=0;s<2;++s) base[s][c]=fine[s][c]<<3|fine[s][c]>>2; } }
        else for (int c=0;c<3;++c) for (int s=0;s<2;++s) { const int q=near(mean[s][c],15); base[s][c]=q*17; v|=std::uint64_t(q)<<(60-4*s-8*c); }
        int wrong=0;
        for (int s=0;s<2;++s) {
            // The shade is the same for all three colours, so the way along grey says which table fits.
            int way[8], at[8], many=0; for (int n=0;n<16;++n) { const int x=n>>2, y=n&3; if (half(x,y)!=s) continue; const std::uint8_t* q=p+(y*4+x)*4; at[many]=n; way[many++]=q[0]+q[1]+q[2]-base[s][0]-base[s][1]-base[s][2]; }
            int best=1<<30, table=0; for (int t=0;t<8;++t) { int w=0; for (const int d:way) { const int a=std::abs(d), e=std::min(std::abs(a-3*kShades[t][0]),std::abs(a-3*kShades[t][1])); w+=e*e; } if (w<best) { best=w; table=t; } }
            v|=std::uint64_t(table)<<(37-3*s);
            for (int i=0;i<8;++i) {
                const int n=at[i], a=std::abs(way[i]); const bool minus=way[i]<0, far=std::abs(a-3*kShades[table][1])<std::abs(a-3*kShades[table][0]); const int k=kShades[table][far]*(minus ? -1 : 1);
                v|=std::uint64_t(minus)<<(16+n)|std::uint64_t(far)<<n; const std::uint8_t* q=p+((n&3)*4+(n>>2))*4; for (int c=0;c<3;++c) { const int d=clamp8(base[s][c]+k)-q[c]; wrong+=d*d; }
            }
        }
        if (wrong<least) { least=wrong; made=v; }
    }
    if (least<48) return made;
    // A plane through the square: three colours, of its corner and of the ones four texels to the right and below.
    int o[3], h[3], w[3], O[3], H[3], W[3];
    for (int c=0;c<3;++c) {
        float m=0, gx=0, gy=0; for (int y=0;y<4;++y) for (int x=0;x<4;++x) { const float a=p[(y*4+x)*4+c]; m+=a/16; gx+=(float(x)-1.5f)*a/20; gy+=(float(y)-1.5f)*a/20; }
        const int most=c==1 ? 127 : 63; const float a=m-1.5f*(gx+gy); const auto wide=[&](int q) { return c==1 ? q<<1|q>>6 : q<<2|q>>4; };
        o[c]=near(a,most); h[c]=near(a+4*gx,most); w[c]=near(a+4*gy,most); O[c]=wide(o[c]); H[c]=wide(h[c]); W[c]=wide(w[c]);
    }
    int wrong=0; for (int y=0;y<4 && wrong<least;++y) for (int x=0;x<4;++x) for (int c=0;c<3;++c) { const int d=clamp8((x*(H[c]-O[c])+y*(W[c]-O[c])+4*O[c]+2)>>2)-p[(y*4+x)*4+c]; wrong+=d*d; }
    if (wrong>=least) return made;
    const auto u=[](int q) { return std::uint64_t(q); };
    std::uint64_t v=u(o[0])<<57|u(o[1]>>6)<<56|u(o[1]&63)<<49|u(o[2]>>5)<<48|u(o[2]>>3&3)<<43|u(o[2]&7)<<39|u(h[0]>>1)<<34|1ull<<33|u(h[0]&1)<<32|u(h[1])<<25|u(h[2])<<19|u(w[0])<<13|u(w[1])<<6|u(w[2]);
    // It is told from the others by blue that runs over; red and green must not.
    if (v>>58&1) v|=1ull<<63;
    if (v>>50&1) v|=1ull<<55;
    if ((v>>43&3)+(v>>40&3)>=4) v|=7ull<<45; else v|=1ull<<42;
    return v;
}

/// One square of 4 by 4, RGBA8, sixteen bytes out.
inline void block(const std::uint8_t* p, std::uint8_t* out) { write(alpha(p),out); write(colour(p),out+8); }

} // namespace genesis::world::etc2
