#pragma once
// GENESIS, what comes through a body of cells: air and light along straight lines, and warmth. It knows nothing of what the cells are. Who asks says how much each kind
// lets by, and in which box anything differs from open air over even ground; only that box is reckoned.
//
//   through::Box in{x0,x1,y0,y1,z0,z1};                           // both ends belong to it
//   through::open(kinds,nx,ny,ground,in,air,light,a,l);           // share of the sky from which air and light reach each cell
//   through::Warmth w; w.begin(nx,nx*ny,in); w.cell(x,y,z,{...}); w.settle(turns,fields);      // how warm each cell gets
//
// Why it is quick. What a cell sees along a way is what the next one sees, less what is in that, so all 17 ways that do not go down cost one product each a cell. A layer at a
// time everything stays in the nearest memory. Warmth goes by turns over cells that touch only the others, like the squares of a chess board: each half lies packed by
// itself, so that four numbers at once are four that are wanted, and groups in which nothing changes are never looked at.
// The order of all sums is fixed (build with -ffp-contract=off): a phone, a browser and a computer get the same bits. No engine, no files.
#include "Elastic.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::through {
using elastic::Four; using elastic::four; using elastic::load; using elastic::store;
struct Box { int x0=0, x1=-1, y0=0, y1=-1, z0=0, z1=-1; };

/// The 26 ways to look from a cell.
struct Ways { int d[26][3]; double len[26]; Ways() { int n=0; for (int z=-1;z<=1;++z) for (int y=-1;y<=1;++y) for (int x=-1;x<=1;++x) if (x || y || z) { d[n][0]=x; d[n][1]=y; d[n][2]=z; len[n++]=std::sqrt(double(x*x+y*y+z*z)); } } };
inline const Ways& ways() { static const Ways w; return w; }

/// The mean over the ways that do not go down of what is let by on each, from every cell of `in` to the sky; of light most comes from above. s: kinds, 0 is air; through[k]:
/// share of air and of light that kind k lets by, 1 for air. Beside the box, and over it, lie open air above layer `ground` and matter that lets nothing by below it.
inline void open(const std::uint8_t* s, int nx, int ny, int ground, const Box& in, const float* air, const float* light, float* a, float* l) {
    const auto& W=ways(); const int w=in.x1-in.x0+1, h=in.y1-in.y0+1, row=w+8; const std::size_t all=std::size_t(row)*std::size_t(h+2); const auto at=[&](int x, int y) { return std::size_t((y+1)*row+x+4); };
    // what goes on past a cell, for every way: the flat ones of this layer, the rising ones of this and of the one above; each for air and for light
    static thread_local std::vector<float> mem; mem.resize(all*(4+2*(8+2*9))); float* const pass=mem.data(); float* const sum=pass+2*all; float* const flat=sum+2*all; float* const rise=flat+16*all; std::fill(flat,rise+36*all,1.f);
    float part[26]{}, whole[2]{0,0}; for (int k=9;k<26;++k) { part[k]=float(.1+.9*W.d[k][2]/W.len[k]); whole[0]+=1; whole[1]+=part[k]; }
    int now=0; for (int z=in.z1;z>=in.z0;--z,now^=1) {
        const float rim=z<ground ? 0.f : 1.f; std::fill(pass,pass+2*all,rim); std::fill(sum,sum+2*all,0.f); if (z==ground-1) std::fill(flat,rise,0.f); if (z==ground-1 || z==ground-2) std::fill(rise+std::size_t(now)*18*all,rise+std::size_t(now+1)*18*all,0.f);
        const std::uint8_t* const layer=s+(std::size_t(z)*std::size_t(ny)+std::size_t(in.y0))*std::size_t(nx)+in.x0; for (int y=0;y<h;++y) { const std::uint8_t* k=layer+y*nx; float *p=pass+at(0,y), *q=p+all; for (int x=0;x<w;++x) { p[x]=air[k[x]]; q[x]=light[k[x]]; } }
        for (int u=9;u<26;++u) for (int side=0;side<2;++side) { const int dx=W.d[u][0], dy=W.d[u][1]; const std::ptrdiff_t next=dy*row+dx; const Four share=four(side ? part[u] : 1.f); const std::size_t half=std::size_t(side)*all; const float* const p=pass+half; float* const m=sum+half;
            float* const to=u<17 ? flat+std::size_t(2*(u-9))*all+half : rise+(std::size_t(now)*18+std::size_t(2*(u-17)))*all+half; const float* const from=u<17 ? to : rise+(std::size_t(now^1)*18+std::size_t(2*(u-17)))*all+half;
            if (u<17 && !dy) { const float f=side ? part[u] : 1.f; for (int y=0;y<h;++y) { const std::size_t i=at(0,y); float see=rim; for (int k=0;k<w;++k) { const std::size_t j=i+std::size_t(dx>0 ? w-1-k : k); m[j]+=see*f; see*=p[j]; } } continue; }
            for (int q=0;q<h;++q) { const std::size_t i=at(0,dy>0 ? h-1-q : q); for (int x=0;x<w;x+=4) { const std::size_t j=i+std::size_t(x); const Four see=load(from+std::ptrdiff_t(j)+next); store(m+j,load(m+j)+see*share); store(to+j,see*load(p+j)); } } }
        for (int y=0;y<h;++y) { const std::size_t i=at(0,y), o=(std::size_t(z)*std::size_t(ny)+std::size_t(y+in.y0))*std::size_t(nx)+std::size_t(in.x0); for (int x=0;x<w;++x) { a[o+std::size_t(x)]=sum[i+std::size_t(x)]/whole[0]; l[o+std::size_t(x)]=sum[i+all+std::size_t(x)]/whole[1]; } }
    }
}

/// How warm it gets where heat goes from cell to cell. Five fields at once, each begun from what it was: `mean`, what is felt of the season outside; `warm` and `sun`, of
/// heat given off inside and of what falls in; `re` and `im`, the swing of the day, which lags behind.
///   w.begin(nx,sheet,in); for the cells inside, not on the faces of the box, row by row: w.cell(x,y,z,{...}); w.settle(turns,f);
/// What gets no cell() keeps the numbers it has.
struct Warmth {
    struct Cell { float to[6]{}, out=0, lag=0, whole=0, over=0, day=0, rest=0, gives=0; double stores=0; int hollow=0; };      // to: W/K towards x-1, x+1, y-1, y+1, z-1, z+1; out: W/K straight to the open air; lag: of its own heat; whole: 1/all of these; over: the same with the lag; day, rest, gives: what drives re, sun and warm; stores: W/K of its own heat in the swing; hollow: air of one number that touches is one hollow, 0: none
    struct Fields { float *mean, *warm, *sun, *re, *im; };
    void begin(int nx, int sheet, const Box& in) { nx_=nx; sheet_=sheet; in_=in; tall_=in.y1-in.y0+1; row_=(in.x1-in.x0+2)/2+8; half_=std::size_t(row_)*std::size_t(tall_)*std::size_t(in.z1-in.z0+1); for (auto& g:groups_) g.clear(); held_.clear(); last_[0]=last_[1]=-1; }
    /// Cells of one row one after another.
    void cell(int x, int y, int z, const Cell& c) {
        const int side=(x+y+z)&1, X=x-in_.x0, h=X>>1; const std::ptrdiff_t at=std::ptrdiff_t(row_)*(tall_*(z-in_.z0)+y-in_.y0)+4+(h&~3); auto& g=groups_[side]; if (last_[side]!=at) { last_[side]=at; g.emplace_back(); g.back().at=at; g.back().odd=X&1; }
        if (c.hollow) held_.push_back({c,x,y,z}); auto& q=g.back(); const int k=h&3; for (int d=0;d<6;++d) q.v[d][k]=c.to[d]; const float all[]{c.out,c.lag,c.whole,c.over,c.day,c.rest,c.gives,1.5f}; for (int d=0;d<8;++d) q.v[6+d][k]=all[d];
    }
    // Each goes a little past where its neighbours pull it, which gets there sooner; what lags must not go far past: over 1.33 it would never come to rest.
    void settle(int turns, const Fields& f) {
        float* const of[5]{f.mean,f.warm,f.sun,f.re,f.im}; packed_.assign(half_*10,0.f); float* v[2][5]; for (int s=0;s<2;++s) for (int k=0;k<5;++k) v[s][k]=packed_.data()+half_*std::size_t(5*s+k); carry(of,v,false); pools();
        for (int t=0;t<turns;++t) { if (t%4==1) lift(v); for (int side=0;side<2;++side) for (const auto& g:groups_[side]) { const std::ptrdiff_t I=g.at, lo=I-(g.odd ? 0 : 1), hi=lo+1, up=std::ptrdiff_t(row_)*tall_; Four c[14]; for (int k=0;k<14;++k) c[k]=load(g.v[k]);
            const auto round=[&](const float* w) { return c[0]*load(w+lo)+c[1]*load(w+hi)+c[2]*load(w+I-row_)+c[3]*load(w+I+row_)+c[4]*load(w+I-up)+c[5]*load(w+I+up); }; const auto set=[&](float* w, const Four& to, const Four& far) { const Four was=load(w+I); store(w+I,was+far*(to-was)); };
            float* const* a=v[side]; float* const* o=v[side^1]; const Four m=c[13], less=m*four(.8f), re=c[10]+round(o[3]), im=round(o[4]);
            set(a[2],(c[11]+round(o[2]))*c[8],m); set(a[0],(c[6]+round(o[0]))*c[8],m); set(a[1],(c[12]+round(o[1]))*c[8],m); set(a[3],(re+im*c[7])*c[9],less); set(a[4],(im-re*c[7])*c[9],less); } }
        carry(of,v,true);
    }
private:
    struct Group { std::ptrdiff_t at=0; int odd=0; float v[14][4]{}; }; std::vector<Group> groups_[2]; std::vector<float> packed_; Box in_; int nx_=0, sheet_=0, row_=0, tall_=0; std::size_t half_=0; std::ptrdiff_t last_[2]{-1,-1};
    struct Held { Cell c; int x, y, z; }; struct Side { double g; int side; std::ptrdiff_t at; }; struct Member { int cell, side; std::ptrdiff_t at; int sides; }; std::vector<Held> held_; std::vector<int> where_, heads_; std::vector<Member> pool_; std::vector<Side> skin_;
    int side(int x, int y, int z) const { return (x+y+z)&1; } std::ptrdiff_t place(int x, int y, int z) const { return std::ptrdiff_t(row_)*(tall_*(z-in_.z0)+y-in_.y0)+4+((x-in_.x0)>>1); }
    // Air of one hollow is nearly as warm all over, and that comes to rest slowest of all, cell by cell. So now and then each hollow is moved as a whole by what its skin still owes it.
    void pools() {
        pool_.clear(); heads_.clear(); skin_.clear(); if (held_.empty()) return; const int w=in_.x1-in_.x0+1, up=w*tall_; const auto at=[&](int x, int y, int z) { return std::size_t((z-in_.z0)*up+(y-in_.y0)*w+x-in_.x0); }; where_.assign(std::size_t(up)*std::size_t(in_.z1-in_.z0+1),-1); for (std::size_t i=0;i<held_.size();++i) where_[at(held_[i].x,held_[i].y,held_[i].z)]=int(i);
        const int step[6][3]{{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}}; static constexpr int kDone=1<<30; const auto add=[&](int i) { const auto& h=held_[std::size_t(i)]; where_[at(h.x,h.y,h.z)]|=kDone; pool_.push_back({i,side(h.x,h.y,h.z),place(h.x,h.y,h.z),0}); };
        for (std::size_t i=0;i<held_.size();++i) { if (where_[at(held_[i].x,held_[i].y,held_[i].z)]&kDone) continue; const std::size_t head=pool_.size(), skin=skin_.size(); add(int(i)); for (std::size_t q=head;q<pool_.size();++q) { const auto& h=held_[std::size_t(pool_[q].cell)]; for (int d=0;d<6;++d) { const int x=h.x+step[d][0], y=h.y+step[d][1], z=h.z+step[d][2], j=where_[at(x,y,z)]; if (j>=0 && held_[std::size_t(j&~kDone)].c.hollow==h.c.hollow) { if (!(j&kDone)) add(j); } else { skin_.push_back({h.c.to[d],side(x,y,z),place(x,y,z)}); ++pool_[q].sides; } } }
            if (pool_.size()-head<4) { pool_.resize(head); skin_.resize(skin); } else heads_.push_back(int(head)); }
        heads_.push_back(int(pool_.size()));
    }
    void lift(float* const (&v)[2][5]) const {
        const Side* skin=skin_.data(); for (std::size_t r=0;r+1<heads_.size();++r) { double owes[5]{}, all=0, holds=0; for (int k=heads_[r];k<heads_[r+1];++k) { const auto& m=pool_[std::size_t(k)]; const Cell& c=held_[std::size_t(m.cell)].c; float is[5]; for (int f=0;f<5;++f) is[f]=v[m.side][f][m.at]; all+=c.out; holds+=c.stores;
                owes[0]+=c.out*(1-is[0]); owes[1]+=c.gives-c.out*is[1]; owes[2]+=c.rest-c.out*is[2]; owes[3]+=c.day-c.out*is[3]+c.stores*is[4]; owes[4]+=-c.out*is[4]-c.stores*is[3]; for (int d=0;d<m.sides;++d, ++skin) { all+=skin->g; for (int f=0;f<5;++f) owes[f]+=skin->g*(v[skin->side][f][skin->at]-is[f]); } }
            if (!(all>0)) continue; const double much=all*all+holds*holds; const float by[5]{float(owes[0]/all),float(owes[1]/all),float(owes[2]/all),float((owes[3]*all+owes[4]*holds)/much),float((owes[4]*all-owes[3]*holds)/much)}; for (int k=heads_[r];k<heads_[r+1];++k) for (int f=0;f<5;++f) v[pool_[std::size_t(k)].side][f][pool_[std::size_t(k)].at]+=by[f]; }
    }
    void carry(float* const (&of)[5], float* const (&v)[2][5], bool back) const {
        for (int z=in_.z0;z<=in_.z1;++z) for (int y=in_.y0;y<=in_.y1;++y) { const std::size_t from=std::size_t(z)*std::size_t(sheet_)+std::size_t(y)*std::size_t(nx_)+std::size_t(in_.x0), to=std::size_t(row_)*std::size_t(tall_*(z-in_.z0)+y-in_.y0)+4; const int w=in_.x1-in_.x0+1, first=(in_.x0+y+z)&1;
            for (int k=0;k<5;++k) { float* p=of[k]+from; float *q=v[first][k]+to, *r=v[first^1][k]+to; int x=0; if (back) { for (;x+1<w;x+=2) { p[x]=q[x>>1]; p[x+1]=r[x>>1]; } if (x<w) p[x]=q[x>>1]; } else { for (;x+1<w;x+=2) { q[x>>1]=p[x]; r[x>>1]=p[x+1]; } if (x<w) q[x>>1]=p[x]; } } }
    }
};
} // namespace aiverse::genesis::through
