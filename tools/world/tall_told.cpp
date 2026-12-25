// Grows the quarters of a city by the model (src/Tall.h) and writes them down for the scene (examples/world/AbodeTallGrown.h, docs/tall.md). Some minutes on four cores.
//   c++ -std=c++20 -O3 -ffp-contract=off -Isrc tools/world/tall_told.cpp -lpthread -o tall_told && ./tall_told examples/world/AbodeTallGrown.h [SEEDS] [ONLY-LEVEL]
// GIVEN(verna-numbers): what is known of Verna and her people in the year 1100, below; src/Means.h will tell it for any people.
#include "Tall.h"
#include <atomic>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <thread>

using namespace aiverse::genesis;
int main(int argc, char** argv) {
    if (argc<2) return 2; const int seeds=argc>2 ? std::atoi(argv[2]) : 3; using K=fabric::Kind;
    tall::Site s; s.gravity=.905*9.81; s.tallM=1.75; s.kg=70; s.airDense=1.23; for (const K k:{K::Concrete,K::Reinforced,K::Metal,K::Carbon}) s.have.push_back(tall::stuff(k,.002)); s.cover=tall::stuff(K::Reinforced,.002); s.liftMps=15; s.dark=.2; s.liftHoursJ=1e-9; s.roomM2=40; s.rim=2; s.c=5; s.wide=s.deep=26; s.high=100; s.landHours=tall::land(3e7,40,30);
    // Fast ways stop every kilometre: a ride of ten loses some fifty seconds at each stop, and who gets off walks half the way between two. The nearer to a stop, the less a day is spent on the way,
    // and that is what a floor is worth there. Every other stop saves a change to a faster line, some a second one.
    const double step=3*365*(100/1.2)/3600/s.roomM2, base=6; struct Level { double worth; }; std::vector<Level> levels; for (int k=0;k<8;++k) levels.push_back({base+k*1.7}); std::printf("a hundred metres nearer: %.2f h a year for a m2\n",step);
    struct Job { int level, seed; tall::Tall got; double took=0; }; std::vector<Job> jobs; for (int l=0;l<int(levels.size());++l) for (int k=0;k<seeds;++k) if (argc<4 || std::atoi(argv[3])==l) jobs.push_back({l,k,{},0});
    std::atomic<int> next{0}; std::vector<std::thread> hands; for (int h=0;h<4;++h) hands.emplace_back([&] { for (int j;(j=next++)<int(jobs.size());) { auto a=s; a.floorHours=levels[std::size_t(jobs[std::size_t(j)].level)].worth; const auto t=std::chrono::steady_clock::now(); auto& job=jobs[std::size_t(j)];
        for (int k=0;k<2;++k) { auto m=tall::grow(a,std::uint64_t(job.level*97+job.seed*13+k*1009+1),30,1500); const bool stands=m.sum.worst<1.15 && m.sum.leans<1.1 && m.sum.cells>0, before=job.got.sum.cells>0 && job.got.sum.worst<1.15 && job.got.sum.leans<1.1; if (!k || (stands && (!before || m.sum.net>job.got.sum.net))) job.got=std::move(m); }
        job.took=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count(); } }); for (auto& h:hands) h.join();
    const auto big=tall::hall(s,9400); std::printf("hall for %d: %.0f m across, foot %.1f, rise %.1f, %.2f m thick, hoop %.3f m2, %.0f t, %d doors\n",big.seats,big.radius*2,big.foot,big.rise,big.thick,big.hoop,big.kg/1000,big.doors);
    std::ofstream out(argv[1]); out<<"#pragma once\n// Written by tools/world/tall_told.cpp out of src/Tall.h: quarters that the model has grown for Verna. Not to be edited by hand.\n// Cell after cell along x, then y, then up: how many, what. What: 0 air, else 1..15 the root of the share that is matter, 16 more where a box goes up.\n#include <array>\n#include <cstdint>\n#include <vector>\nnamespace genesis::world::abode::grown {\ninline constexpr double kCell="<<s.c<<"; inline constexpr int kWide="<<s.wide<<", kLevels="<<levels.size()<<", kEach="<<seeds<<";\ninline constexpr double kBase="<<base<<", kStep=1.7, kNear="<<step/100<<";      // what a m2 is worth at level 0, from level to level, for a metre nearer to a stop\nstruct Hall { double radius, foot, rise, thick; int doors; }; inline constexpr Hall kHall{"<<big.radius<<","<<big.foot<<","<<big.rise<<","<<big.thick<<","<<big.doors<<"};\nstruct Quarter { int high; std::vector<std::uint8_t> cells; };\ninline const std::vector<Quarter>& quarters() { static const std::vector<Quarter> all{\n";
    int bad=0; for (const auto& j:jobs) { const auto& m=j.got; const auto& o=m.sum; const double plot=s.wide*s.deep*s.c*s.c; std::printf("level %d seed %d: %.0f s, %4.0f m high, floors %.2f of the ground, covers %.2f, %.0f kg/m2, load %.2f, leans %.2f, %zu ways across\n",j.level,j.seed,j.took,o.high,o.m2/plot,o.foot/plot,o.kg/std::max(o.m2,1.),o.worst,o.leans,m.links.size()); bad+=o.worst>1.15 || o.leans>1.1 || !o.cells;
        int top=0; for (std::size_t i=0;i<m.use.size();++i) if (m.use[i]) top=int(i)/(m.nx*m.ny)+1; out<<"{"<<top<<",{"; const auto what=[&](int i) { return m.use[std::size_t(i)] ? std::clamp(int(std::ceil(std::sqrt(double(m.fill[std::size_t(i)]))*15)),1,15)+(m.box[std::size_t(i)] ? 16 : 0) : 0; }; const int all=top*m.nx*m.ny; for (int i=0;i<all;) { int n=1; const int v=what(i); while (i+n<all && n<255 && what(i+n)==v) ++n; out<<n<<","<<v<<(i+n<all ? "," : ""); i+=n; } out<<"}},\n"; }
    out<<"}; return all; }\n} // namespace genesis::world::abode::grown\n"; std::printf("%d of %zu do not stand\n",bad,jobs.size()); return bad!=0;
}
