#pragma once
// Several searches side by side, and the best that the elastic body (src/LaterProof.h) does not refute.
#include "../../src/LaterProof.h"
#include <thread>
namespace peoples {
using namespace aiverse::genesis; using later::Asked; using later::ask;
/// The best of several searches that the elastic body does not refute: it sways less than a seventy-fifth in the storm and nothing in it is pressed or pulled a tenth beyond what it may bear.
/// The quick reckoning of Later.h does not see everything: a stack of flat swellings, for one, bends at its waists more than it says. tried, held: how many were asked and how many stood; all_ false: the first that stands is enough.
/// If none stands, they build again and count on less: every stuff is taken for as much weaker and softer as the body said the best of them was overcharged (it is the shape that was misjudged, so another stuff would be too), and what is found then is asked with its true strength. fell, broke: the best of the last that did not stand, and what the body said of it.
struct Proof { later::Kept kept, fell; Asked asked, broke; int tried=0, held=0, rounds=0; };
inline Proof proved(const later::Site& s, std::uint64_t seed, int trials, int searches=8, bool all_=true) { Proof o; auto less=s;
    for (;o.rounds<4 && !o.held;++o.rounds) { std::vector<later::Kept> all(static_cast<std::size_t>(searches)); { std::vector<std::thread> t; for (int w=0;w<searches;++w) t.emplace_back([&,w] { all[std::size_t(w)]=later::live(less,seed+std::uint64_t(w)*101,trials); }); for (auto& q:t) q.join(); } std::sort(all.begin(),all.end(),[](const later::Kept& a, const later::Kept& b) { return a.sum.net>b.sum.net; });
        std::erase_if(all,[](const later::Kept& k) { return !k.any; }); if (all.empty()) break; constexpr std::size_t four=4; later::Verdict last;      // side by side, four at a time, the best first; last: what was said of the first of them
        for (std::size_t i=0;i<all.size();i+=four) { std::array<Asked,four> said; { std::vector<std::thread> t; for (std::size_t k=i;k<std::min(all.size(),i+four);++k) t.emplace_back([&,k] { const later::Body b(s,all[k].plan,all[k].sum); said[k-i]=ask(s,all[k].plan,all[k].sum,b); }); for (auto& q:t) q.join(); }
            for (std::size_t k=i;k<std::min(all.size(),i+four);++k) { const auto& a=said[k-i]; ++o.tried; if (a.cells<=50) continue; const auto v=later::verdict(a); if (!v.stands) { if (last.weak<=0) { o.fell=all[k]; o.broke=a; last=v; } continue; } if (!o.held++) { o.kept=all[k]; o.asked=a; } } if (o.held && !all_) break; }
        if (o.held || last.weak<=0 || (last.weak>=1 && last.soft>=1)) { ++o.rounds; break; } later::doubt(less,last); } return o; }
} // namespace peoples
