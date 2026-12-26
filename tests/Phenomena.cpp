#include "../src/Phenomena.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace aiverse::genesis; using namespace aiverse::genesis::choice;
namespace {
namespace ph=phenomena;
Rock moon(const char* name, double km, double g, double farKm, double earths, bool icy=true) { Rock r; r.name=name; r.radiusM=km*1000; r.icy=icy; r.kg=g*9.80665*r.radiusM*r.radiusM/6.6743e-11; r.liftJkg=g*9.80665*r.radiusM+earths*3.986004e14/(farKm*1000)/2; return r; }
Rock world(const char* name, double earthR, double earths, bool giant) { Rock r; r.name=name; r.radiusM=earthR*6.371e6; r.kg=earths*5.972e24; r.liftJkg=6.6743e-11*r.kg/r.radiusM; r.giant=giant; return r; }
struct People { const char* name; Home home; std::uint64_t seed=1; };
std::vector<People> peoples() {
    std::vector<People> o(4); const auto ground=[](double G, double R, double age, double pa, double o2, double C, double rain, double cloud, double flux, double day, double red, double shore, double haze, bool ember, double kg) { nation::Ground g; g.gravityG=G; g.radius=R; g.ageGyr=age; g.airPa=pa; g.molar=.028968; g.oxygenPermille=o2; g.warmC=C; g.rainMm=rain; g.cloud=cloud; g.flux=flux; g.dayHours=day; g.red=red; g.mats=1; g.ice=0; g.shore=shore; g.sea=.5; g.haze=haze; g.moons=1; g.ember=ember; g.bodyKg=kg; g.of(); return g; };
    const auto folk=[](double kg, double lives, double food, double grown, int band, double G, double rain, double warm) { kindred::Traits t; t.massKg=kg; t.lifeYears=lives; t.foodKgDay=food; t.grownYears=grown; t.band=band; t.gravity=G; t.warmC=warm; t.loadKg=22*std::pow(kg/66,.67)/G; return folkOf(t,rain); };
    o[0]={"Vihor",{ground(.744,5.22422e6,5,80000,200,17,361,.31067,1.004,19,4.23529,.5037,1.27e-4,true,33.3),folk(33.3,65.7,1.018,15.44,41,.744,361,17),starswarm::sunOf(5600,.93,.96),.92,.918,{moon("d1",958,.0819,534800,210),moon("d2",1040,.0889,1075000,210),moon("d3",1180,.1009,1717000,210),moon("d4",1138,.0973,2743000,210),moon("d5",1162,.0994,6096000,210),moon("e1",585,.05,229400,19),moon("e2",703,.0601,332500,19),moon("e3",515,.044,524700,19),world("d",12.1,210,true)}}};
    o[1]={"Aera",{ground(.579,4.58712e6,6,220000,220,23,769,.453429,.857,31,2,.493,1.72e-4,false,117.1),folk(117.1,75.3,2.614,17.69,36,.579,769,23),starswarm::sunOf(4900,.81,.78),.63,.554,{moon("d1",669,.0572,461400,60),moon("d2",663,.0567,781500,60),moon("d3",642,.0549,1248000,60),moon("d4",1141,.0976,1994000,60),moon("e1",558,.0477,208400,14),moon("e2",686,.0587,291700,14),moon("e3",556,.0476,458200,14),moon("e4",272,.0233,2078000,14),world("d",8.6,60,true)}}};
    o[2]={"Lethe",{ground(.333,3.8226e6,4,90000,350,16,693,.43044,.859,40,1.32,.3013,9.9e-5,false,120.9),folk(120.9,74.4,2.677,17.48,43,.333,693,16),starswarm::sunOf(5200,.85,.88),.8,.51,{moon("d1",1277,.1092,466500,95),moon("d2",884,.0756,735800,95),moon("d3",995,.0851,1173000,95),moon("d4",1014,.0867,1875000,95),world("d",9.4,95,true)}}};
    o[3]={"Earth",{ground(1,6.371e6,4.57,101325,210,15,900,.6,1,24,2,.3,1.2e-4,true,65),folk(65,70,1.7,16,40,1,900,15),{},1,.29,{moon("Moon",1737,.1654,384400,1,false),world("Mercury",.383,.0553,false),world("Mars",.532,.107,false),moon("Callisto",2410,.126,1883000,318),moon("Ganymede",2634,.146,1070000,318),moon("Europa",1561,.134,671000,318),moon("Titania",788,.0385,436000,14.5),moon("Rhea",764,.027,527000,95),world("Jupiter",10.97,318,true)}}};
    { auto& g=o[3].home.ground; g.trees=.4; g.mats=0; g.grass=.5; g.sea=.71; g.of(); }
    const std::uint64_t seeds[]{4468190397735251018ull,3494234200859727643ull,13215072922352740745ull,1}; for (int i=0;i<4;++i) { o[std::size_t(i)].seed=seeds[i]; ores(o[std::size_t(i)].home,seeds[i]); } return o;
}
void tell(const People& p, const ph::Tale& t) {
    std::printf("== %s\n",p.name); std::size_t k=0; const auto net=[](const ph::Net& n, const char* mark) { std::printf("   %s %s\n      eff %.4f cost %.3g (%.3g %.3g %.3g) km %.1f reach %.0f loss %.2f kg/W/km %.2g no %d\n",mark,ph::told(n,true).c_str(),n.eff,n.cost,n.needCost[0],n.needCost[1],n.needCost[2],n.km,n.reachKm,n.lineLoss,n.lineKgKm,int(n.no)); for (int i=0;i<3;++i) { std::printf("      %d:",i); for (auto s:n.after[std::size_t(i)]) std::printf(" > %s (%s)",s.turn<0 ? "запас" : ph::kLaw[std::size_t(s.turn)].name.ru,s.body<0 ? "" : ph::kBody[std::size_t(s.body)].name.ru); std::puts(""); } };
    const auto met=[&](double year) { for (;k<t.met.size() && t.met[k].year<=year;++k) std::printf("  %6.0f met: %s\n",t.met[k].year,ph::kLaw[std::size_t(t.met[k].turn)].name.ru); };
    for (const auto& q:t.turns) { met(q.year); std::printf("  %6.0f TURN people %.3g W %.3g craft %.1f\n",q.year,q.people,q.watts,q.craft); net(q.net,"+"); if (q.hasSecond) net(q.second,"-"); } met(1e9);
}
}
int main(int argc, char** argv) {
    const auto all=peoples(); int bad=0; const auto need=[&](bool ok, const char* who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who,what); } }; std::vector<ph::Tale> tales, later;
    for (const auto& p:all) {
        const auto home=ph::with(p.home,p.seed); const auto s=live(home,-10000,9000); const double up=upYear(s); auto t=ph::unfold(home,s,p.seed,up+100); if (argc>1) { if (!std::strcmp(argv[1],p.name) || !std::strcmp(argv[1],"all")) { std::printf("%s: off the planet %.0f\n",p.name,up); tell(p,t); } continue; }
        need(!t.turns.empty(),p.name,"nothing leads their force"); if (t.turns.empty()) return 1;
        const auto twice=ph::unfold(home,s,p.seed,up+100); need(twice.turns.size()==t.turns.size() && twice.turns.back().net.cost==t.turns.back().net.cost,p.name,"not the same twice");
        const auto when=[&](int turn) { for (const auto& m:t.met) if (int(m.turn)==turn) return m.year; return -1e9; };
        for (const auto& q:t.turns) {
            need(q.net.no==No::None && q.net.cost>0 && std::isfinite(q.net.cost) && q.net.eff>0 && q.net.eff<1 && q.net.lineLoss>=0 && q.net.lineLoss<1,p.name,"numbers"); need(q.net.id()>=100 && q.net.id()<1000,p.name,"number of a net"); need(!ph::told(q.net,true).empty() && !ph::told(q.net,false).empty(),p.name,"no words for it");
            for (const auto& step:q.net.before) if (step.turn>=0) need(when(step.turn)<=q.year,p.name,"uses what it has not met");
        }
        const auto n=ph::nets(t.last); double most=1e300; for (const auto& q:n) if (q.no==No::None) { const double g=ph::gain(q,t.last.patience,false); need(g<=most*(1+1e-9)+1e-12,p.name,"order"); most=g; } const auto o=ph::option(n.front()); weigh::Purse purse; purse.patience=t.last.patience; const auto w=weigh::worth(o,purse); need(std::fabs(w.net-ph::gain(n.front(),t.last.patience,false))<1e-9,p.name,"Weigh.h counts it otherwise");
        { const auto of=ph::offers(t.last); need(!of.empty(),p.name,"offers"); for (const auto& q:of) need(q.option.id<1000 && q.mostW>0 && q.option.cost>0,p.name,"an offer without a number"); } need(t.at(-1e6)==nullptr && t.at(1e6)==&t.turns.back() && t.knew(ph::Turn::Leaf,-1e6),p.name,"asked by the year");
        tales.push_back(std::move(t)); later.push_back(ph::unfold(home,s,p.seed,up+300));
    }
    if (argc>1) return 0;
    const auto led=[](const ph::Tale& t, ph::Form f) { for (const auto& q:t.turns) if (q.net.carrier==f) return true; return false; }; const auto knows=[](const ph::Tale& t, ph::Turn k) { return t.last.known[std::size_t(k)]; };
    // The Earth is the measure: falling water and ropes first, a current from magnets before they leave the planet.
    need(led(tales[3],ph::Form::Motion) && tales[3].turns.back().net.carrier==ph::Form::Current && knows(tales[3],ph::Turn::Induce),"Earth","does not come to electricity");
    // The three go their own ways, each for a reason of its planet.
    /* looked for in the 300 years after the first flight: the hundred asked before was a guess, and force changes only as the old works wear out */ const auto gathers=[](const ph::Tale& t) { for (const auto& q:t.turns) if (q.net.source==ph::Source::Sun && q.net.carrier!=ph::Form::Current) return true; return false; }; for (std::size_t i=0;i<3;++i) need(gathers(later[i]),all[i].name,"a clear sky and nobody gathers its light"); need(!gathers(later[3]),"Earth","lives off gathered light under its clouds"); need(!knows(tales[2],ph::Turn::Induce) && !knows(tales[2],ph::Turn::Mirror),"Lethe","magnets and metal bowls without metal");
    for (std::size_t a=0;a<4;++a) for (std::size_t b=0;b<a;++b) { bool same=tales[a].turns.size()==tales[b].turns.size(); for (std::size_t i=0;same && i<tales[a].turns.size();++i) same=tales[a].turns[i].net.id()==tales[b].turns[i].net.id(); need(!same,"all","two peoples go one way"); }
    // Choice.h decides over chains instead of its own list: they still learn, build and leave their planet, and what stands at home comes from here.
    for (const auto& p:all) { const auto home=ph::with(p.home,p.seed); const auto s=live(home,-10000,9000); need(upYear(s)<9000,p.name,"goes nowhere with chains of phenomena"); if (!std::strcmp(p.name,"Earth")) { Year y; for (const auto& q:s.years) if (q.year<=2000) y=q; need(upYear(s)>1850 && upYear(s)<2050 && y.people>1.5e9 && y.people<2e10 && y.homeW/y.people>600 && y.homeW/y.people<2e4,"Earth","far from what was"); for (const auto& c:s.choices) if (!c.learnt && c.what.kind==Kind::Rise) std::printf("Earth rises on: %s\n",told(s,c.what.key(),false).c_str()); } int ours=0; for (const auto& q:s.choices) if (q.what.kind==Kind::Power && q.what.place<Place::Orbit) { need(q.what.own>0 && !told(s,q.what.key(),true).empty(),p.name,"a machine out of the list"); ours+=!q.learnt; } need(ours>=2,p.name,"builds none of it"); const auto& e=s.years.back(); need(e.homeW>500*std::max(e.people-e.away,1.),p.name,"goes dark at home once most live elsewhere"); }
    // One river is one river, however many ways there are to lead its force; two rivers are two.
    { const auto most=[&](int second) { auto h=all[3].home; h.sources=[second](const weigh::Purse&) { std::vector<choice::Source> o; for (int i=0;i<2;++i) { choice::Source q; q.option.id=std::uint32_t(i+1); q.option.ru=q.option.en="river"; q.option.no=No::None; q.option.cost=1e-6; q.option.lasts=30; q.mostW=1e9; q.stock=i ? second : 1; o.push_back(q); } return o; }; double w=0; for (const auto& y:live(h,-10000,0).years) w=std::max(w,y.homeW); return w; }; const double one=most(1), two=most(2); need(one>5e8 && one<1.05e9,"Earth","two ways take one river twice"); need(two>1.5e9 && two<2.1e9,"Earth","two rivers are not two"); }
    // Who only warms cannot stand in for who turns; a life begins with an empty memory, however often its home is copied.
    { auto h=all[3].home; h.sources=[](const weigh::Purse&) { choice::Source q; q.option.id=1; q.option.ru=q.option.en="warmth"; q.option.no=No::None; q.option.cost=1e-6; q.option.lasts=30; q.mostW=1e15; q.serves=2; return std::vector<choice::Source>{q}; }; for (const auto& y:live(h,-10000,1000).years) need(y.homeW<=200*std::max(y.people,1.),"Earth","warmth stands in for motion"); }
    { const auto h=ph::with(all[3].home,1); const auto other=h; const auto a=live(h,-10000,2000), b=live(other,-10000,2000), c=live(h,-10000,2000); need(a.years.back().people==b.years.back().people && a.years.back().homeW==c.years.back().homeW && a.choices.size()==c.choices.size(),"Earth","a life remembers another"); }
    // When a thing is noticed goes by the body: a skin that feels a current meets the magnet's current sooner, who has no eyes meets lights later, and a plain mark asks for no instrument.
    { const auto met=[&](senses::Senses q, ph::Turn t) { auto h=ph::with(all[3].home,all[3].seed); h.folk.senses=q; const auto s=live(h,-10000,3000); for (const auto& m:ph::unfold(h,s,all[3].seed).met) if (m.turn==t) return m.year; return 1e9; }; senses::Senses ours, felt, blind; felt.volt=1e-4; blind.light=0;
      const double a=met(ours,ph::Turn::Induce), b=met(felt,ph::Turn::Induce); need(b<a-50,"a skin that feels a current","no sooner with a magnet"); need(met(blind,ph::Turn::Alight)>met(ours,ph::Turn::Alight),"without eyes","lights as soon");
      need(senses::asks(ours,{.newton=1})==0 && senses::asks(ours,{.volt=.01})>3.9 && senses::asks(blind,{.light=5,.warmK=5})==0,"marks","a wrong level"); }
    // What nature does not allow is never offered.
    { auto s=tales[0].last; s.ground.oxygenPermille=80; s.ground.of(); for (const auto& q:ph::nets(s)) for (const auto& step:q.before) need(step.turn!=int(ph::Turn::Burn) && step.turn!=int(ph::Turn::BurnGas),"no oxygen","burns"); }
    { auto s=tales[0].last; s.ironWork=s.copperWork=s.lightWork=0; for (const auto& q:ph::nets(s)) if (q.no==No::None) for (const auto& step:q.before) need(step.turn!=int(ph::Turn::Induce) && step.turn!=int(ph::Turn::Mirror),"no metal","a magnet or a metal bowl"); }
    { auto s=tales[1].last; s.ground.air=.05; for (const auto& q:ph::nets(s)) need(q.source!=ph::Source::Wind || q.no!=No::None,"no air","wind"); }
    std::puts(bad ? "phenomena: FAILED" : "phenomena: ok"); return bad ? 1 : 0;
}
