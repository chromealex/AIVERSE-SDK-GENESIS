#pragma once
// A body that moves, taken apart into what moves as a whole (docs/labour.md): the maker of a body is asked for it at some moments of its work and of its way, and from where its
// points are then follows which of its pieces stand still, which turn about an axle, which go to and fro, and which change their shape. No renderer, no name of a part.
//   const Model m=split([&](double turn, double rolled) { return body(machine, form, task, tall, turn, rolled); }, strideOf(machine, form));
#include "LabourPost.h"
#include "WainForm.h"
#include "Wares.h"
#include <functional>
#include <numeric>
#include <tuple>

namespace genesis::world::works {

inline Model split(const std::function<wain::Mesh(double turn, double rolled)>& make, double stride) {
    constexpr int F=Piece::kFrames; constexpr double kTau=2*planet::kPi, small=.02; Model o; o.stride=stride; auto base=make(0,0); const std::size_t N=base.points.size(); if (!N) return o; const auto P=[](const wain::Mesh& m, std::size_t i) { const auto& p=m.points[i]; return wain::V{p.x,p.y,p.z}; };
    // Pieces that hang together: every bar and wheel has points of its own.
    std::vector<std::uint32_t> up(N); std::iota(up.begin(),up.end(),0u); const auto root=[&](std::uint32_t i) { while (up[i]!=i) i=up[i]=up[up[i]]; return i; }; for (std::size_t t=0;t+2<base.index.size();t+=3) { const auto a=root(base.index[t]); up[root(base.index[t+1])]=a; up[root(base.index[t+2])]=root(a); }
    std::map<std::uint32_t,std::vector<std::uint32_t>> own; for (std::uint32_t i=0;i<N;++i) own[root(i)].push_back(i);
    std::array<std::vector<wain::Mesh>,2> film; std::array<wain::Mesh,2> soon; for (int w=0;w<2;++w) { const double whole=w ? (stride>0 ? stride : 1) : kTau; for (int k=0;k<F;++k) film[std::size_t(w)].push_back(w ? make(0,whole*k/F) : make(whole*k/F,0)); soon[std::size_t(w)]=w ? make(0,small*.2) : make(small,0); }
    wain::Mesh gone; using Key=std::tuple<int,int,int,std::array<int,4>,std::vector<int>>; std::map<Key,std::pair<Piece,std::vector<std::uint32_t>>> groups; std::vector<std::pair<Piece,std::vector<std::uint32_t>>> order; const auto rough=[](double v, double s) { return int(std::lround(v/s)); };
    std::map<std::uint32_t,Key> keyOf; for (const auto& [r,all]:own) {
        Piece best; Key key{0,0,0,{},{}}; for (int w=0;w<2;++w) { const auto& f=film[std::size_t(w)]; const auto same=[&](const wain::Mesh& m) { return m.points.size()==N; }; if (!std::all_of(f.begin(),f.end(),same) || !same(soon[std::size_t(w)])) continue; const auto off=[&](const wain::Mesh& m, std::size_t i) { using namespace camp; return P(m,i)-P(base,i); };
            double most=0; for (const auto& m:f) for (const auto i:all) { const auto d=off(m,i); most=std::max(most,camp::dot(d,d)); } for (const auto i:all) { const auto d=off(soon[std::size_t(w)],i); most=std::max(most,camp::dot(d,d)); } if (most<1e-10) continue;
            best.way=w; bool done=false; double miss=1e9;
            // Does it turn about an axle along x, y or z? The turn of a moment tells rate and place, the film whether it goes on like that.
            for (int ax=0;ax<3;++ax) { const int u=(ax+1)%3, v=(ax+2)%3; const auto c=[](wain::V p, int k) { return k==0 ? p.x : k==1 ? p.y : p.z; }; const auto& m=soon[std::size_t(w)]; double pu=0, pv=0, qu=0, qv=0; for (const auto i:all) { const auto p=P(base,i), q=P(m,i); pu+=c(p,u); pv+=c(p,v); qu+=c(q,u); qv+=c(q,v); } const double n=double(all.size()); pu/=n; pv/=n; qu/=n; qv/=n; double re=0, im=0; for (const auto i:all) { const auto p=P(base,i), q=P(m,i); const double a=c(p,u)-pu, b=c(p,v)-pv, d=c(q,u)-qu, e=c(q,v)-qv; re+=a*d+b*e; im+=a*e-b*d; }
                const double turn=std::atan2(im,re); if (std::fabs(turn)<1e-4) continue; double rate=turn/(w ? small*.2 : small); if (!w) { if (std::fabs(rate)<.02) continue; if (std::fabs(std::fabs(rate)-1)<.004) rate=rate>0 ? 1 : -1; else { re=im=0; const auto& far=f[1]; double mu=0, mv=0; for (const auto i:all) { const auto q=P(far,i); mu+=c(q,u); mv+=c(q,v); } mu/=n; mv/=n; for (const auto i:all) { const auto p=P(base,i), q=P(far,i); re+=(c(p,u)-pu)*(c(q,u)-mu)+(c(p,v)-pv)*(c(q,v)-mv); im+=(c(p,u)-pu)*(c(q,v)-mv)-(c(p,v)-pv)*(c(q,u)-mu); } const double step=kTau/F, near=rate*step, seen=std::atan2(im,re); rate=(seen+kTau*std::round((near-seen)/kTau))/step; } }      // the middle of the turn: where p goes to q by it
                const double s=std::sin(rate*(w ? small*.2 : small)), k=1-std::cos(rate*(w ? small*.2 : small)), du=qu-pu, dv=qv-pv, det=k*k+s*s, eu=(k*du-s*dv)/det, ev=(s*du+k*dv)/det, cu=pu+eu, cv=pv+ev;
                bool holds=true; double err=0; if (w && stride<=0) { if (gone.points.empty()) gone=make(0,.37); const auto& far=gone; const double a=rate*.37; for (const auto i:all) { const auto p=P(base,i), q=P(far,i); const double x=c(p,u)-cu, y=c(p,v)-cv; const double e=std::hypot(cu+x*std::cos(a)-y*std::sin(a)-c(q,u),cv+x*std::sin(a)+y*std::cos(a)-c(q,v))+std::fabs(c(p,ax)-c(q,ax)); err=std::max(err,e); if (e>.02+.03*std::hypot(x,y)) { holds=false; break; } } }
                else if (w) holds=false; else for (int h=1;h<F && holds;h+=2) { const double a=rate*kTau*h/F; for (const auto i:all) { const auto p=P(base,i), q=P(f[std::size_t(h)],i); const double x=c(p,u)-cu, y=c(p,v)-cv; const double e=std::hypot(cu+x*std::cos(a)-y*std::sin(a)-c(q,u),cv+x*std::sin(a)+y*std::cos(a)-c(q,v))+std::fabs(c(p,ax)-c(q,ax)); err=std::max(err,e); if (e>.006) { holds=false; break; } } }
                if (!holds || err>=miss) continue; miss=err; best.at[0]=best.at[1]=best.at[2]=0; best.how=Piece::Turns; best.axis=ax; best.rate=float(rate); best.at[u]=float(cu); best.at[v]=float(cv); key={1,w,ax,{rough(cu,.02),rough(cv,.02),rough(rate,.02),0},{}}; for (const auto& [other,g]:groups) { const auto& p=g.first; if (std::get<0>(other)==1 && p.way==w && p.axis==ax && std::hypot(p.at[u]-cu,p.at[v]-cv)<.03 && std::fabs(p.rate-rate)<.02*std::fabs(rate)+.004) { key=other; break; } } done=true; }
            if (done) break; bool alike=true; std::vector<int> told; for (int h=0;h<F && alike;++h) { const auto d=off(f[std::size_t(h)],all.front()); for (const auto i:all) { const auto e=off(f[std::size_t(h)],i); if (std::fabs(d.x-e.x)+std::fabs(d.y-e.y)+std::fabs(d.z-e.z)>.002) { alike=false; break; } } best.shift[h][0]=float(d.x); best.shift[h][1]=float(d.y); best.shift[h][2]=float(d.z); for (const double q:{d.x,d.y,d.z}) told.push_back(rough(q,.002)); }
            if (alike) { best.how=Piece::Shifts; key={2,w,0,{},told}; } else { best.how=Piece::Flips; key={3,w,0,{},{}}; } break; }
        groups.try_emplace(key,std::pair{best,std::vector<std::uint32_t>{}}); keyOf[r]=key; }
    for (std::size_t t=0;t+2<base.index.size();t+=3) { auto& g=groups[keyOf[root(base.index[t])]].second; g.insert(g.end(),base.index.begin()+std::ptrdiff_t(t),base.index.begin()+std::ptrdiff_t(t)+3); }
    const auto wide=[&] { double r=0; for (const auto& p:base.points) r=std::max(r,std::sqrt(double(p.x)*p.x+double(p.y)*p.y+double(p.z)*p.z)); return r; }; o.reach=wide();
    static constexpr double cells[Piece::kLevels]{0,60,18}; { const ware::Shut all(base); ware::shut(base,all,1.1,12); } auto kept=base; o.points=base.packed();
    for (auto& [key,g]:groups) { auto p=g.first; if (g.second.empty()) continue;
        if (p.how!=Piece::Flips) { kept.index=g.second; for (int l=0;l<Piece::kLevels;++l) { const auto part=l ? wain::coarse(kept,o.reach/cells[l]) : g.second; p.from[l]=std::uint32_t(o.index.size()); p.count[l]=std::uint32_t(part.size()); o.index.insert(o.index.end(),part.begin(),part.end()); } }
        else { std::map<std::uint32_t,std::uint32_t> to; for (const auto i:g.second) to.try_emplace(i,0u); p.from[0]=std::uint32_t(o.index.size()); p.count[0]=std::uint32_t(g.second.size()); for (int h=0;h<F;h+=F/Piece::kFlips) { film[std::size_t(p.way)][std::size_t(h)].settle(); film[std::size_t(p.way)][std::size_t(h)].light=base.light; auto m=film[std::size_t(p.way)][std::size_t(h)].packed(); for (auto& [i,j]:to) { j=std::uint32_t(o.points.size()); o.points.push_back(m[i]); } for (const auto i:g.second) o.index.push_back(to[i]); } for (int l=1;l<Piece::kLevels;++l) { p.from[l]=p.from[0]; p.count[l]=p.count[0]; } }
        o.pieces.push_back(p); }
    return o;
}
} // namespace genesis::world::works
