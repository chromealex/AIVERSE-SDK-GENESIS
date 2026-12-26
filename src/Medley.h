#pragma once
// GENESIS, a village of different houses: many forms are nearly as good as the best, and nobody measures his own so closely that all build the same.
//
//   what it is worth   the hours a year that a house gives each of those who live in it (Ways.h). So a house for a pair and a house for everybody stand in one row, and which of them gets more of the people comes out of the sums.
//   who takes which    of those who cannot tell worth more closely than a part of it, so many take a form as exp(worth/part) says (Luce 1959, McFadden 1974).
//   alike              two that fill the same space are one form, found twice; it does not get twice the people for that.
//   how many           whole houses, dealt out one by one to the form that lacks them most (Webster's rule). No dice.
//
// Not reckoned: that they would rather not hear their neighbours through the wall, that sons build as their fathers did, and that somebody has to learn each form. The same on every machine.
#include "DetMath.h"
#include "Mass.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace aiverse::genesis::medley {
using ::genesis::world::mass::Mass;
struct Home { Mass mass; double worth=0; int heads=1; double each() const { return worth/std::max(heads,1); } };      // worth: hours a year of all who live there
struct Form { int home=0; double share=0; int houses=0; };      // share: of the people

// GIVEN(judging): they tell the worth of two houses apart when it differs by a twelfth: a weight in the hand is told apart from a fiftieth on, the length of a year's work far worse.
inline constexpr double kBlur=.08;
// GIVEN(alike): forms that share two thirds of the space they fill together are one.
inline constexpr double kAlike=.66;

namespace detail {
/// The space a house takes, what is under its cover too, in cubes of `c` metres about its middle.
struct Bulk { int n=0, high=0; std::vector<std::uint8_t> in; bool at(int x, int y, int z) const { return x>=0 && y>=0 && z>=0 && x<n && y<n && z<high && in[std::size_t((z*n+y)*n+x)]; } };
inline Bulk bulk(const Mass& m, double c) {
    double X=0, Y=0, all=0, wide=0; int top=0; for (int k=0;k<m.nz;++k) if (m.z(k)>0) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) if (m.get(i,j,k).stuff) { X+=m.x(i); Y+=m.y(j); ++all; top=std::max(top,int(m.z(k)/c)+1); } Bulk b; if (all<=0) return b; X/=all; Y/=all;
    for (int k=0;k<m.nz;++k) if (m.z(k)>0) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) if (m.get(i,j,k).stuff) wide=std::max({wide,std::fabs(m.x(i)-X),std::fabs(m.y(j)-Y)}); b.n=2*(int(wide/c)+1); b.high=top; b.in.assign(std::size_t(b.n)*std::size_t(b.n)*std::size_t(top),0);
    for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) for (int k=m.nz-1;k>=0;--k) if (m.z(k)>0 && m.get(i,j,k).stuff) { const int x=int((m.x(i)-X)/c+b.n*.5), y=int((m.y(j)-Y)/c+b.n*.5); for (int z=0;z<=int(m.z(k)/c) && x>=0 && y>=0 && x<b.n && y<b.n;++z) b.in[std::size_t((z*b.n+y)*b.n+x)]=1; break; }
    return b;
}
/// Share of the space of both that both fill, turned and mirrored so that it is most.
inline double alike(const Bulk& a, const Bulk& b) {
    double most=0; const int n=std::max(a.n,b.n), high=std::max(a.high,b.high), da=(n-a.n)/2, db=(n-b.n)/2; if (!n || !high) return 0;
    for (int turn=0;turn<8;++turn) { long both=0, any=0; for (int z=0;z<high;++z) for (int y=0;y<n;++y) for (int x=0;x<n;++x) { int u=turn&1 ? n-1-x : x, v=turn&2 ? n-1-y : y; if (turn&4) std::swap(u,v); const bool p=a.at(x-da,y-da,z), q=b.at(u-db,v-db,z); both+=p && q; any+=p || q; } if (any) most=std::max(most,double(both)/double(any)); } return most;
}
}

/// Which houses `people` of one village put up, the most taken first. Forms that nobody lives in are left out.
inline std::vector<Form> village(const std::vector<Home>& all, int people, double blur=kBlur) {
    std::vector<Form> o; std::vector<int> row; double best=0, wide=0; for (std::size_t i=0;i<all.size();++i) if (all[i].worth>0 && all[i].heads>0) { row.push_back(int(i)); best=std::max(best,all[i].each()); wide=std::max({wide,all[i].mass.nx*all[i].mass.cell,all[i].mass.ny*all[i].mass.cell}); } if (row.empty()) return o;
    std::stable_sort(row.begin(),row.end(),[&](int a, int b) { return all[std::size_t(a)].each()>all[std::size_t(b)].each(); }); std::vector<detail::Bulk> had; double sum=0; const double c=std::max(.3,wide/64);
    for (int i:row) { const auto& h=all[std::size_t(i)]; auto b=detail::bulk(h.mass,c); if (std::any_of(had.begin(),had.end(),[&](const detail::Bulk& a) { return detail::alike(a,b)>kAlike; })) continue; had.push_back(std::move(b)); o.push_back({i,dmath::exp((h.each()-best)/(blur*best)),0}); sum+=o.back().share; }
    for (auto& f:o) f.share/=sum; int left=people;
    while (left>0) { Form* next=nullptr; double lacks=0; for (auto& f:o) { const int heads=all[std::size_t(f.home)].heads; if (heads>=2*left && heads>people-left) continue; const double want=f.share/heads/(2*f.houses+1); if (want>lacks) { lacks=want; next=&f; } } if (!next) break; ++next->houses; left-=all[std::size_t(next->home)].heads; }
    std::erase_if(o,[](const Form& f) { return !f.houses; }); std::stable_sort(o.begin(),o.end(),[&](const Form& a, const Form& b) { return a.houses*all[std::size_t(a.home)].heads>b.houses*all[std::size_t(b.home)].heads; }); return o;
}
} // namespace aiverse::genesis::medley
