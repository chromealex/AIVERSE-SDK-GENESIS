// What sticks to a hide (src/Grime.h, docs/grime.md): where, how much, and what takes it off again.
#include "../src/Grime.h"
#include <cstdio>
using namespace aiverse::genesis::grime;
namespace {
int bad=0; void check(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what); } }
struct Mean { Coat c; double least=1, most=0; };
Mean herd(Body b, Land l) { Mean m; m.c={}; m.c.high=0; constexpr int n=400; for (int i=0;i<n;++i) { b.id=std::uint32_t(i*977+5); l.seed=std::uint32_t(i/8); const auto c=coat(b,l); m.c.feet+=c.feet/n; m.c.high+=c.high/n; m.c.back+=c.back/n; m.c.under+=c.under/n; m.c.mud+=c.mud/n; m.c.mire+=c.mire/n; m.least=std::min(m.least,c.back); m.most=std::max(m.most,c.back); for (double x:{c.feet,c.back,c.under,c.mud}) check(x>=0 && x<=1 && std::isfinite(x),"a share that is none"); } return m; }
void say(const char* n, const Mean& m) { std::printf("%-26s feet %.2f to %.2f m, back %.2f (%.2f..%.2f), under %.2f, mud %.2f to %.2f m\n",n,m.c.feet,m.c.high,m.c.back,m.least,m.most,m.c.under,m.c.mud,m.c.mire); }
}
int main() {
    const Body zebra{300,.8,.035,1.2,14,.008}, bison{700,.7,.075,1.2,12,.12}, elephant{4000,1.6,.5,1.1,6,0}, person{70,.9,.045,1.3,5,0,false,true,false,false,true}, frog{.05,.03,.002,.1,1,0,true}, crow{.5,.1,.002,.4,0,.03,false,false,true};
    const Land dunes{9.81,60,1}, savanna{9.81,700,.35,0,0,.5}, marsh{9.81,1500,.1,.6,.5,.3}, rain{9.81,700,.35,1,0,.5}, ice{9.81,200,0,0,0,0,1}; Land moon=dunes; moon.g=1.62;
    const auto a=herd(bison,dunes), z=herd(zebra,dunes), s=herd(zebra,savanna), m=herd(zebra,marsh), r=herd(zebra,rain), i=herd(bison,ice), e=herd(elephant,savanna), f=herd(frog,savanna), c=herd(crow,savanna), w=herd(bison,moon), p=herd(person,savanna);
    say("bison in dunes",a); say("zebra in dunes",z); say("zebra in the savanna",s); say("zebra in a marsh",m); say("zebra in the rain",r); say("bison on ice",i); say("elephant in the savanna",e); say("frog in the savanna",f); say("crow in the savanna",c); say("bison in dunes, moon",w); say("somebody with hands",p); check(p.c.back<.6*s.c.back,"who washes is as dusty as a beast");
    check(a.c.feet>.6 && a.c.feet>a.c.back+.2,"a coat is not dustiest at the feet"); check(a.c.feet>z.c.feet,"a long coat holds no more sand than a short one"); check(a.c.mud<.05,"sand bakes to a crust"); check(m.c.mud>.4 && m.c.mud>3*z.c.mud,"no mud in a marsh");
    check(r.c.feet<s.c.feet && r.c.back<.3*s.c.back,"rain washes no dust off"); check(i.c.feet<.05 && i.c.mud<.05,"dirty on ice"); check(f.c.feet<s.c.feet,"a wet skin is as dusty as a dry one"); check(c.c.feet<.01,"a bird on the wing has dusty feet"); check(w.c.high>4*a.c.high,"dust flies no higher where the pull is weak"); check(s.most-s.least>.2,"all of a herd are alike");
    check(clings(9.81)>60e-6 && clings(9.81)<120e-6,"grains that cling"); check(sinks(zebra,9.81)>.03 && sinks(elephant,9.81)<.25,"how deep a foot goes"); std::printf("%d faults\n",bad); return bad!=0;
}
