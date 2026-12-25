#pragma once
// Granulation of a star as a process, not a picture: cells of hot gas that rise, spread, split and are squeezed out by their
// neighbours. Without rendering; Star.h draws it.
//
// The surface obeys the damped Kuramoto-Sivashinsky equation h' = -h2 - h4 - |grad h|^2/2 - a h on a square that repeats.
// Its cells behave as granules do: gas flows out of the middle (velocity = grad h), streams meet in narrow lanes, a cell that
// has grown too wide breaks up, a small one is swallowed. It is a likeness of convection, not a model of its physics; the size
// of the cells and the length of their life are set by the caller to the measured ones.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace genesis::world {

class Granules {
public:
    static constexpr int kSide=256;
    static constexpr float kStep=.68f, kTime=.0062f;            // grid step and the longest stable step of time, units of the equation
    static constexpr double kCell=9.34;                        // mean distance between neighbouring cells, the same units
    static constexpr double kLife=5.5;                         // time in which the pattern forgets itself (its correlation falls e times)
    /// Cells along the side of the square.
    static constexpr double cells() { return kSide*double(kStep)/kCell; }

    explicit Granules(std::uint32_t seed=7) : h_(kSide*kSide), n_(kSide*kSide) {
        for (auto& v:h_) { seed=seed*1664525u+1013904223u; v=float(seed>>8)/float(1<<24)-.5f; }
    }
    /// Steps still needed before the first noise has turned into cells.
    int unripe() const { return std::max(0,kRipe-done_); }
    double share() const { return std::min(1.0,double(done_)/kRipe); }
    double time() const { return done_*double(kTime); }

    void step(int count=1) {
        constexpr int N=kSide, M=kSide-1; constexpr float a=1/(kStep*kStep), b=a*a, g=.125f*a;
        for (;count-->0;++done_) {
            double sum=0;
            for (int y=0;y<N;++y) {
                const float *o=&h_[std::size_t(y*N)], *u=&h_[std::size_t(((y-1)&M)*N)], *d=&h_[std::size_t(((y+1)&M)*N)], *uu=&h_[std::size_t(((y-2)&M)*N)], *dd=&h_[std::size_t(((y+2)&M)*N)];
                float* out=&n_[std::size_t(y*N)]; float row=0;
                const auto at=[&](int x, int l, int ll, int r, int rr) {
                    const float side=o[l]+o[r]+u[x]+d[x], lap=side-4*o[x], bi=20*o[x]-8*side+2*(u[l]+u[r]+d[l]+d[r])+o[ll]+o[rr]+uu[x]+dd[x], gx=o[r]-o[l], gy=d[x]-u[x];
                    out[x]=o[x]-kTime*(a*lap+b*bi+g*(gx*gx+gy*gy)+kDamp*o[x]); };
                at(0,M,M-1,1,2); at(1,0,M,2,3);
                for (int x=2;x<N-2;++x) at(x,x-1,x-2,x+1,x+2);
                at(N-2,N-3,N-4,N-1,0); at(N-1,N-2,N-3,0,1);
                for (int x=0;x<N;++x) row+=out[x];
                sum+=row;
            }
            const float mean=float(sum/(N*N)); for (auto& v:n_) v-=mean;           // the whole surface sinks evenly, which means nothing
            std::swap(h_,n_);
        }
    }
    /// Four bytes a point: height of the gas in two (high and low, both linear in the number), heat, spare. Height 0..1 is
    /// lane to top; heat 0..1 about a mean of a half.
    void pack(std::uint8_t* rgba) const {
        constexpr int N=kSide, M=kSide-1;
        for (int y=0;y<N;++y) for (int x=0;x<N;++x) {
            const auto v=[&](int i, int j) { return h_[std::size_t(((y+j)&M)*N+((x+i)&M))]; };
            const float h=v(0,0), side=v(1,0)+v(-1,0)+v(0,1)+v(0,-1), corner=v(1,1)+v(-1,1)+v(1,-1)+v(-1,-1);
            const float lap=(side*4+corner-20*h)/(6*kStep*kStep);
            const float height=std::clamp(.5f-h*kHeight,0.f,.99999f)*255, whole=std::floor(height);
            // Hot where the gas spreads (h curved up), cold where it is pressed together and sinks.
            const float s=lap*.8f-h*.055f, heat=s>0 ? .5f+.5f*s/(s+.55f) : .5f+.5f*s/(.75f-s);
            std::uint8_t* p=rgba+(y*N+x)*4; p[0]=std::uint8_t(whole); p[1]=std::uint8_t((height-whole)*255); p[2]=std::uint8_t(std::clamp(heat,0.f,1.f)*255+.5f); p[3]=255;
        }
    }
    const std::vector<float>& field() const { return h_; }
    static constexpr float kHeight=.036f;
private:
    static constexpr float kDamp=.035f;
    static constexpr int kRipe=7000;
    std::vector<float> h_, n_;
    int done_=0;
};

} // namespace genesis::world
