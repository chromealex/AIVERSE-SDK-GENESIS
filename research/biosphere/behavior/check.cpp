#include "../../../src/biosphere/Behavior.h"
#include <cassert>
#include <climits>
#include <iostream>
#include <random>
#include <string_view>

using namespace aiverse::genesis::biosphere::behavior;

template<class Exception=std::invalid_argument, class F>
void rejects(F f) {
    try { f(); } catch (const Exception&) { return; }
    throw std::logic_error("Expected rejection");
}

void checks() {
    const auto declined=settle(2,{3},100);
    assert(!declined.executed && declined.remaining==2 && !declined.received);
    const auto full=settle(28,{1,2,3,4,5,6,7},13);
    assert(full.executed && full.remaining==13 && full.paid==28);
    assert(settle(INT_MAX,{},INT_MAX).remaining==2LL*INT_MAX);
    assert(!settle(INT_MAX,{INT_MAX,1},0).executed);
    assert(!allocate(0,0,20).packets && !allocate(34,20,15).packets);
    auto a=allocate(35,20,15);
    assert(a.packets==1 && a.spent==15 && a.remaining==20);
    rejects([]{settle(0,{1,-1},0);});
    rejects([]{settle(0,{},-1);});
    rejects([]{allocate(1,1,0);});
    Associations m;
    rejects<std::out_of_range>([&]{m.choose(16,false);});
    for (bool target:{false,true}) for (bool choice:{false,true}) {
        m.observe(1,choice,choice==target);
        assert(m.choose(1,!target)==target);
    }
    assert(m.size()==1 && m.choose(2,true) && !m.choose(2,false));
}

void trial(unsigned seed,bool noise,std::string_view policy) {
    // All strategies see the same draws, including the same fallback decisions.
    std::mt19937 draws(seed);
    const auto rules=draws();
    Associations memory;
    for (int cohort=1;cohort<=5;++cohort) {
        const bool learns=policy!="blind";
        if (policy=="reset") memory={};
        const int taught=policy=="relay" ? memory.size() : 0;
        constexpr int initial=128;
        const auto relay=settle(initial,{0,0,0,0,0,taught},0);
        assert(relay.executed);
        int reserve=int(relay.remaining), hits=0, earned=0, paid=int(relay.paid);
        for (int t=0;t<12;++t) {
            const unsigned cue=draws()%16;
            const bool fallback=draws()%2;
            const Spending bill{2,3,learns,learns,learns};
            assert(bill.total()<=reserve);
            const bool choice=learns ? memory.choose(cue,fallback) : fallback;
            const bool randomTarget=draws()%2;
            const bool target=noise ? randomTarget : (rules>>cue)&1u;
            const bool success=choice==target;
            const auto outcome=settle(reserve,bill,success ? 16 : 0);
            assert(outcome.executed);
            if (learns) memory.observe(cue,choice,success);
            reserve=int(outcome.remaining);
            hits+=success;
            paid+=int(outcome.paid);
            earned+=int(outcome.received);
        }
        const auto a=allocate(reserve,initial,16);
        assert(initial+earned==paid+a.spent+a.remaining);
        std::cout<<seed<<','<<(noise ? "noise" : "stable")<<','<<policy<<','<<cohort
                 <<','<<taught<<','<<memory.size()<<','<<hits<<','<<earned<<','<<paid
                 <<','<<earned-paid<<','<<a.packets<<','<<a.remaining<<'\n';
    }
}

int main() {
    checks();
    std::cout<<"seed,signal,policy,cohort,taught,known,hits,earnedU,paidU,netU,packets,remainingU\n";
    for (unsigned seed:{42,1,2,3,4,5,6,7,8})
        for (bool noise:{false,true})
            for (auto policy:{"blind","reset","relay","retain"}) trial(seed,noise,policy);
}
