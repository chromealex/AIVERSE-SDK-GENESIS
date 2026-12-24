// How far zoom 10 is off zoom 11 (relief.py, trim):  loss WHOLE BARE < list of "x y"    a line for each: x y, mean and largest difference in metres
#include "Shelf.h"
#include <atomic>
#include <cstdio>
#include <thread>
#include <vector>
int main(int n,char** v) {
    if (n<3) return 1; struct Tile { int x, y; float rms, worst; }; std::vector<Tile> all; for (Tile t{};std::scanf("%d %d",&t.x,&t.y)==2;) all.push_back(t);
    std::atomic<std::size_t> next{0}; std::vector<std::thread> hands; std::atomic<bool> good{true};
    for (unsigned h=std::max(1u,std::thread::hardware_concurrency());h--;) hands.emplace_back([&] {
        genesis::relief::Shelf a, b; if (!a.open(v[1]) || !b.open(v[2])) { good=false; return; }
        for (std::size_t i;(i=next.fetch_add(32))<all.size();) for (std::size_t j=i;j<std::min(all.size(),i+32);++j) {
            Tile& t=all[j]; const auto p=a.tile(11,t.x,t.y), q=b.tile(11,t.x,t.y); double s=0, w=0;
            for (std::size_t k=0;k<p->h.size();++k) { const double d=double(p->h[k])-double(q->h[k]); s+=d*d; w=std::max(w,std::fabs(d)); } t.rms=float(std::sqrt(s/double(p->h.size()))); t.worst=float(w);
        }
    });
    for (auto& h:hands) h.join(); if (!good) return 1; for (const Tile& t:all) std::printf("%d %d %.3f %.3f\n",t.x,t.y,t.rms,t.worst);
}
