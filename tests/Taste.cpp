// What peoples find beautiful (src/Taste.h): the weight follows from how they live and is nought for one mind, the eye decides which paints can be told apart,
// the rich adorn more than the poor, towns and generations part from one another, and the same numbers give the same taste.
//   taste out.txt      writes what both numeric modes must agree on
#include "Taste.h"
#include <cstdio>
#include <fstream>
#include <set>

using namespace aiverse::genesis;
namespace {
int bad=0;
void check(bool ok, const std::string& what) { if (!ok) { ++bad; std::printf("FAIL %s\n",what.c_str()); } }
taste::Palette paints() {
    taste::Palette p; p[0]={"hematite",{"гематит","hematite"},{.22,.045,.03},.8,0}; p[1]={"ochre",{"охра","ochre"},{.48,.27,.055},.7,0}; p[2]={"chalk",{"мел","chalk"},{.74,.71,.63},.8,0}; p[3]={"soot",{"сажа","soot"},{.03,.027,.025},.6,0}; p[5]={"malachite",{"малахит","malachite"},{.045,.27,.17},.3,0}; p[6]={"azurite",{"азурит","azurite"},{.045,.13,.36},.2,0}; return p;
}
kindred::Traits body(std::uint64_t seed, double gravity=1) { kindred::Traits t; t.present=t.settled=true; t.seed=seed; t.gravity=gravity; t.band=40; return t; }
std::vector<taste::Seat> towns(int n) { std::vector<taste::Seat> o; for (int i=0;i<n;++i) { const double a=i*2.4, r=.004*std::sqrt(double(i)), y=std::sqrt(1-r*r); taste::Seat s; s.id=std::uint32_t(i+1); s.founded=i*120.; s.mother=i ? (i-1)/2 : -1; s.x=r*dmath::cos(a); s.y=y; s.z=r*dmath::sin(a); s.people=i ? 900 : 20000; o.push_back(s); } return o; }
}
int main(int argc, char** argv) {
    using namespace taste; const auto p=paints(); const World land; const Wall wall; std::string told; const auto put=[&](double v) { char b[40]; std::snprintf(b,sizeof b,"%.17g ",v); told+=b; };
    // How much they care.
    for (std::uint64_t s=1;s<200;++s) for (Kin k:{Kin::Furred,Kin::Crested,Kin::Plumed}) { const double w=weight(mores(body(s),k)); check(w>.01 && w<=kMost,"a people of many minds cares, within bounds"); }
    { auto lone=body(5), many=body(5); lone.band=3; check(weight(mores(lone,Kin::Crested))<weight(mores(many,Kin::Crested)),"who lives alone cares less"); Mores m; m.court=0; const double dull=weight(m); m.court=1; check(weight(m)>dull,"who chooses mates by looks cares more"); }
    const auto hive=folk(body(9),Kin::Hived,land); check(hive.weight==0,"one mind sees no beauty"); { const auto l=look(hive,hive.innate,p,wall.colour); const auto d=adorn(hive,hive.innate,l,wall,p,{5,300,23,1}); check(d.hours==0 && d.colours==0 && d.charm==d.plain,"and does not pay for it, however rich"); check(because(hive).size()==1,"and says why"); }
    // The eye.
    { Senses two; two.cones=2; two.nm={440,555}; Senses four; four.cones=4; four.nm={370,450,510,575}; const Rgb red{.30,.10,.06}, green{.10,.19,.06}; check(apart(two,see(two,red),see(two,green))<.5*apart(four,see(four,red),see(four,green)),"two kinds of cells part red from green badly"); check(apart(four,see(four,red),see(four,red))==0,"a colour is itself"); }
    // Style by town and generation.
    for (Kin k:{Kin::Furred,Kin::Crested,Kin::Plumed}) {
        const auto f=folk(body(77,k==Kin::Plumed ? .33 : .8),k,land,int(k)); const auto t=grow(f,towns(24),0,9000), again=grow(f,towns(24),0,9000); bool same=true; double move=0, apart_=0; int n=0; for (std::size_t i=0;i<24;++i) { same&=t.of[i].size()==again.of[i].size(); for (std::size_t g=0;g<t.of[i].size();++g) { same&=t.of[i][g].trait==again.of[i][g].trait && t.of[i][g].motif==again.of[i][g].motif && t.of[i][g].hue==again.of[i][g].hue; for (float v:t.of[i][g].trait) same&=v>=0 && v<=1; if (g) for (std::size_t q=0;q<kTraits;++q) { move=std::max(move,std::fabs(double(t.of[i][g].trait[q])-double(t.of[i][g-1].trait[q]))); } } }
        check(same,"the same numbers, the same taste"); check(move<.35,"no generation turns everything over"); for (std::size_t i=1;i<24;++i) for (std::size_t q=0;q<kTraits;++q) { apart_+=std::fabs(double(t.at(i,8900).trait[q])-double(t.at(0,8900).trait[q])); ++n; } check(apart_/n>.04 && apart_/n<.4,"towns differ, yet are one people: "+std::to_string(apart_/n));
        const auto a=ages(t,0,wall.colour,[&](double) { return p; }); double longest=0; std::set<int> motifs; for (const auto& q:a) { longest=std::max(longest,q.to-q.from); motifs.insert(q.look.motif); } check(a.size()>=5 && a.size()<=150,"ages of style: "+std::to_string(a.size())); check(motifs.size()>=2 && longest>=100,"ages last and patterns change"); check(a.front().from==0 && std::fabs(a.back().to-9000)<=2*t.years,"ages cover the history");
        // The surplus.
        double before=-1; Dress poor, rich; const Style& s=t.at(0,5000); const Look l=lookAt(a,5000); for (double spare:{.0001,.02,.1,1.,20.,300.}) { const auto d=adorn(f,s,l,wall,p,{5,spare,23,1}); check(d.hours>=before,"more to spare, no less ornament"); check(d.charm>=d.plain && d.charm<=1,"ornament is liked"); before=d.hours; (spare<.001 ? poor : rich)=d; put(d.hours); put(d.charm); } check(poor.hours<1 && rich.hours>50 && rich.whole,"the poor leave it bare, the rich cover the wall"); check(!why(f,s,rich,p,{}).empty() && because(f).size()>=2,"reasons are given");
        int marked=0, out=0; for (int i=0;i<4000;++i) { const auto q=pattern(rich,(i%80)*.07-2.8,(i/80)*.07,1); marked+=q.paint>=0; out+=q.paint>=rich.colours || q.high<0 || q.high>rich.relief+1e-12; } check(marked>200 && marked<3900 && !out,"a pattern leaves some of the wall, "+std::to_string(marked)); for (float v:s.trait) put(v); for (int m=0;m<kMotifs;++m) for (int i=0;i<400;++i) { const double g=taste::detail::field(m,i*.137,i*.091); if (!(g>=0 && g<=1.0000001)) { check(false,std::string("field of ")+kMotifSaid[std::size_t(m)].en); break; } }
        // A house.
        Form box, dome; dome.round=dome.curve=1; Style curved=s, straight=s; curved.trait[Curve]=1; straight.trait[Curve]=0; check(form(dome,curved)>form(box,curved) && form(box,straight)>form(dome,straight),"round for those who like it round"); put(form(box,s)); put(form(dome,s)); check(form(box,s)>=0 && form(box,s)<=1 && !whyForm(box,s).ru.empty(),"a mark from 0 to 1"); std::printf("%d: weight %.3f, %zu ages\n",int(k),f.weight,a.size());
    }
    { const auto f=folk(body(3),Kin::Crested,land); const auto t=grow(f,{},0,100); check(t.of.empty(),"no towns"); Palette none; const auto l=look(f,f.innate,none,wall.colour); check(l.paint[0]<0 && adorn(f,f.innate,l,wall,none,{5,300,23,1}).colours==0,"no paint, no colour, relief alone"); }
    if (argc>1) std::ofstream(argv[1])<<told; std::printf("%s\n",bad ? "FAILED" : "ok"); return bad!=0;
}
