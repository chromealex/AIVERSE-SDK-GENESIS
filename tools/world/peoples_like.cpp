// How like the houses of all peoples are, and those of one people here and there, and for one and another user; with the habits of parents and the wish not to look like the neighbours, and without.
//   c++ -std=c++20 -O3 -march=native -pthread tools/world/peoples_like.cpp -o peoples_like && ./peoples_like [TRIALS]
#include "peoples_table.h"
#include <atomic>
#include <cstdlib>
#include <thread>
using namespace aiverse::genesis;
int main(int c, char** v) {
    const int trials=c>1 ? std::atoi(v[1]) : 4000; const auto& all=peoples::rows(); const int N=int(all.size()); constexpr int kUsers=4; std::vector<hollows::Signature> sig(std::size_t(N*kUsers)); std::vector<double> kids(std::size_t(N),-1), without(std::size_t(N),-1), near(std::size_t(N),-1); std::atomic<int> next{0}; std::vector<std::thread> T;
    for (int k=0;k<4;++k) T.emplace_back([&] { for (int j;(j=next++)<N*kUsers;) { const auto& r=all[std::size_t(j%N)]; const int user=j/N; const auto h=peoples::settle(r,std::uint64_t(7+user*101),trials); auto& me=sig[std::size_t(j)]; me=hollows::signature(h.site,h.kept.plan); if (user || h.kept.plan.all.empty()) continue;
        hollows::Desk d; hollows::judge(h.site,h.kept.plan,d); const auto habit=hollows::manner(h.site,h.kept.plan,d); const auto child=peoples::settle(r,7+5000,trials,nullptr,&habit,nullptr,&h.kept.plan), stranger=peoples::settle(r,7+5000,trials), apart=peoples::settle(r,7+5000,trials,nullptr,&habit,&habit,&h.kept.plan); kids[std::size_t(j)]=hollows::alike(me,hollows::signature(child.site,child.kept.plan)); without[std::size_t(j)]=hollows::alike(me,hollows::signature(stranger.site,stranger.kept.plan)); near[std::size_t(j)]=hollows::alike(me,hollows::signature(apart.site,apart.kept.plan)); } }); for (auto& t:T) t.join();
    double between=0, users=0, most=0; int n=0, m=0; std::string who; for (int i=0;i<N;++i) for (int j=i+1;j<N;++j) { const auto &a=sig[std::size_t(i)], &b=sig[std::size_t(j)]; if (!a.any || !b.any) continue; const double q=hollows::alike(a,b); between+=q; ++n; if (q>most) { most=q; who=std::string(all[std::size_t(i)].id)+" "+all[std::size_t(j)].id; } }
    for (int i=0;i<N;++i) for (int a=0;a<kUsers;++a) for (int b=a+1;b<kUsers;++b) { const auto &x=sig[std::size_t(a*N+i)], &y=sig[std::size_t(b*N+i)]; if (x.any && y.any) { users+=hollows::alike(x,y); ++m; } } double k=0, w=0, e=0; int s=0; for (int i=0;i<N;++i) if (kids[std::size_t(i)]>=0) { k+=kids[std::size_t(i)]; w+=without[std::size_t(i)]; e+=near[std::size_t(i)]; ++s; }
    std::printf("between peoples\t%.2f\tmost\t%.2f\t%s\nthe same people, other users\t%.2f\nparents and children\t%.2f\twithout habit\t%.2f\tbeside others who build as the parents did\t%.2f\n",between/std::max(1,n),most,who.c_str(),users/std::max(1,m),k/std::max(1,s),w/std::max(1,s),e/std::max(1,s));
}
