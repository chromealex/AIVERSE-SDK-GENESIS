#pragma once
// A known flaw of the model: a number that is still worse than its goal. It is printed at every run, so that nobody takes it for reached. A test fails when it gets worse than it was, and says so when the goal is met.
// Every one of them is told in docs/flaws.md.
#include <cstdio>
namespace known {
/// was: the number when the flaw was written down; a greater number is worse when goal<was, a smaller one when goal>was. True: no worse than it was.
inline bool flaw(const char* name, double now, double goal, double was) {
    const bool up=goal>was, met=up ? now>=goal : now<=goal, holds=up ? now>=was : now<=was;
    if (met) std::printf("GOAL REACHED %s: %g, the goal was %g. Turn this into a plain check and strike it out in docs/flaws.md\n",name,now,goal);
    else std::printf("KNOWN FLAW (not passed) %s: %g, the goal is %g, it was %g; see docs/flaws.md\n",name,now,goal,was);
    return met || holds;
}
}
