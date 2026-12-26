// Prints in snow (Prints.h): each stays where the foot was, to a millimetre and wherever the eye goes; the table finds all of them; the oldest give way.
#include "Prints.h"
#include <cstdio>

using genesis::world::Prints; using Vec=Prints::Vec; namespace gp=genesis::planet;
static int bad=0;
static void check(bool ok, const char* what, double is) { std::printf("%s %s: %.4f\n",ok ? "ok  " : "FAIL",what,is); bad+=!ok; }

int main() {
    for (const double R:{1.7e6,6.371e6,1.2e7}) for (const Vec from:{Vec{.3,.8,-.5},Vec{0,1,0},Vec{-1,0,0},Vec{.57,-.57,.57}}) {
        const Vec up=gp::normalize(from), way=gp::normalize(gp::cross(up,std::fabs(up.z)<.9 ? Vec{0,0,1} : Vec{1,0,0})), side=gp::cross(up,way); const auto at=[&](double x, double y) { return gp::normalize(up+(way*x+side*y)*(1/R)); };
        Prints p; p.step(0,1); p.add(at(0,0),way,R,.16,.11,.07);
        check(std::fabs(p.height(at(0,0),R)+.07)<1e-6,"as deep as it was pressed",p.height(at(0,0),R)); check(p.height(at(.19,0),R)>.008,"a rim round it",p.height(at(.19,0),R)); check(p.height(at(.4,0),R)==0 && p.height(at(0,.3),R)==0,"level beside it",p.height(at(.4,0),R));
        double jump=0, last=0; for (int i=-400;i<=400;++i) { const double h=p.height(at(i*.001,i*.0006),R); if (i>-400) jump=std::max(jump,std::fabs(h-last)); last=h; } check(jump<.004,"largest step in a millimetre",jump);
        // A walk of thousands of steps over the borders of the cells: each is found again where it was made, as long as there is room.
        int lost=0, kept=0; double off=0; for (int i=0;i<3000;++i) p.add(at(1+i%60*1.1,1+i/60*1.1),way,R,.3,.2,.1); for (int i=0;i<3000;++i) { const double h=p.height(at(1+i%60*1.1,1+i/60*1.1),R); lost+=h>-.0999; ++kept; off=std::max(off,std::fabs(h+.1)); } check(lost==0 && kept==3000,"prints lost out of 3000",lost);
        check(std::fabs(p.height(at(0,0),R)+.07)<1e-6,"and the first is as it was",p.height(at(0,0),R));
        for (int i=0;i<3000;++i) p.add(at(-1-i%60*1.1,1+i/60*1.1),way,R,.3,.2,.1); check(p.count()==Prints::kMost,"never more than there is room for",p.count()); check(p.height(at(0,0),R)==0,"the oldest is gone",p.height(at(0,0),R)); check(p.height(at(-1-2999%60*1.1,1+2999/60*1.1),R)<-.09,"the newest is there",0);
    }
    {   // ---- a body that nobody looks at walks by the times of its clip, one that is met has come from somewhere
        const double R=6.371e6; const Vec up=gp::normalize({.2,.9,.1}), way=gp::normalize(gp::cross(up,{0,0,1})), side=gp::cross(up,way); const auto at=[&](double x, double y) { return gp::normalize(up+(way*x+side*y)*(1/R)); };
        const std::vector<Prints::Foot> feet{{.2,.5,.08,.1,.0},{-.2,.5,.08,.1,.5},{.2,-.5,.08,.1,.75},{-.2,-.5,.08,.1,.25}}; const auto all=[](Vec) { return 1.; };
        Prints p; p.step(0,1); p.walk(7,at(0,0),way,R,1,10,1.4,.05,false,feet,all); const int trail=p.count(); check(trail>30 && trail<60,"a trail behind who is met",trail); p.walk(7,at(0,0),way,R,1,10,1.4,.05,false,feet,all); check(p.count()==trail,"who stands leaves no more",p.count()-trail);
        for (int i=1;i<=600;++i) { p.step(0,1+i/60.); p.walk(7,at(i*.014,0),way,R,1,10+i*.01,1.4,.05,false,feet,all); } check(std::abs(p.count()-trail-24)<=1,"four prints a cycle",p.count()-trail);
        check(p.height(at(1.4*3+.5,.2),R)<-.045,"where the foot stands in the middle of its time",p.height(at(1.4*3+.5,.2),R));
        const int before=p.count(); p.walk(7,at(300,0),way,R,1,11,1.4,0,false,feet,all); check(p.count()==before,"none on bare ground",p.count()-before);
        p.step(1,20); check(p.count()==0,"another planet has none",p.count()); p.walk(7,at(0,0),way,R,1,10,1.4,.05,false,feet,[](Vec) { return 0.; }); check(p.count()==0,"nor does a trail lie where no snow is",p.count());
    }
    {   // ---- how deep: an African elephant of 2635 kg on river sand left 20 to 26 mm, its foot is as a plate of .32 m [Schanz et al. 2013: PLoS One 8, e77606]
        const double area=gp::kPi*.16*.16, one=gp::Soil::dense().sinks(gp::Soil::load(2635,9.81,4,.7),area,.16)*1e3, pushed=gp::Soil::dense().sinks(360e3*area,area,.16)*1e3; check(one>10 && one<26,"an elephant in dense sand, mm",one); check(pushed>20 && pushed<40,"the same at the 360 kPa they reckoned, mm",pushed);
        const auto wades=[](double kg, double half, double leg) { return Prints::depth(gp::Soil::load(kg,9.81,4,.6),half,half*1.2,leg); }; check(wades(3,.035,.2)<wades(40,.045,.7) && wades(40,.045,.7)<=.2,"a hare stays higher in the snow than a wolf, m",wades(3,.035,.2)); check(wades(2635,.16,1.5)==.2,"an elephant treads down to the ground",wades(2635,.16,1.5));
        check(gp::Soil::loose().sinks(300,.02,.07)>gp::Soil::dense().sinks(300,.02,.07),"loose sand gives way more, mm",gp::Soil::loose().sinks(300,.02,.07)*1e3); }
    {   // ---- other ground than snow
        const double newtons=gp::Soil::load(3000,9.81,4,.65), half=.2, area=gp::kPi*half*half; const auto in=[&](gp::Bed b) { return b.sinks(newtons,area,half); }; const gp::Bed dune{1,0,0,0,0,0,true}, beach{1,0,0,0,0,.8,true}, field{0,1,0,0,0,.4,true}, soaked{0,1,0,0,0,1,true}, sod{0,1,0,1,0,.4,true}, stone{0,0,0,0,0,.4,true};
        check(in(dune)>.05 && in(dune)<.2,"three tonnes on a dune, m",in(dune)); check(in(beach)>.004 && in(beach)<in(dune)*.4,"on a wet beach",in(beach)); check(in(soaked)>in(field) && in(field)>in(sod) && in(sod)>0,"mud, a field, a meadow",in(field)); check(in(stone)==0,"none on rock",in(stone));
        check(dune.keeps(.2,half)<.06 && field.keeps(.1,half)>.0999,"dry sand runs back into the hollow",dune.keeps(.2,half));
        check(gp::blown(5,1.2,9.81)==0 && gp::blown(8,1.2,9.81)>0 && gp::blown(16,1.2,9.81)>8*gp::blown(8,1.2,9.81),"a breeze carries no sand, a storm much, m2/s",gp::blown(16,1.2,9.81)); check(gp::blown(8,1.2,9.81,917)>gp::blown(8,1.2,9.81),"snow goes sooner",gp::blown(8,1.2,9.81,917));
        const double R=6.371e6; const Vec up=gp::normalize({.2,.9,.1}), way=gp::normalize(gp::cross(up,{0,0,1})); const auto left=[&](double wind, double rain, double falls, double hours, double runs, bool snow) { Prints p; p.step(0,1); p.add(up,way,R,.2,.18,.05,runs,snow); const Prints::Weather w{gp::blown(wind,1.2,9.81),gp::blown(wind,1.2,9.81,917),rain/3600,falls/3600}; for (double t=1;t<hours*3600;t+=5) p.step(0,t,w); return -p.height(up,R)/.05; };
        check(left(3,0,0,2,1,false)>.95,"two still hours leave a print in sand",left(3,0,0,2,1,false)); check(left(11,0,0,2,1,false)<.1,"two hours of a strong breeze fill it",left(11,0,0,2,1,false)); check(left(11,0,0,2,0,false)>left(11,0,0,2,1,false)+.3,"in soil it stays longer",left(11,0,0,2,0,false));
        check(left(3,10,0,3,0,false)<.2,"three hours of rain wash it out",left(3,10,0,3,0,false)); check(left(3,0,.05,3,0,true)<.1,"and new snow covers it",left(3,0,.05,3,0,true));
    }
    std::printf(bad ? "%d failed\n" : "all good\n",bad); return bad!=0;
}
