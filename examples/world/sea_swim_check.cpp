// The new ways to swim (src/Swimming.h) against the pictures of them (Undersea.h) and the way they are carried (SeaLife.h):
//   the speed is one at which push and drag are even, a beat carries a body no farther than its wave or wing goes, each way is taken by somebody,
//   a glider goes down and up and never through the bed, the feet of a strider stand still on it.
#include "SeaLife.h"
#include "SeaMade.h"
#include <cstdio>
#include <fstream>
#include <set>
#include <sstream>

namespace { int failed=0; void check(bool ok, const std::string& what) { std::printf("%s %s\n",ok ? "ok  " : "FAIL",what.c_str()); failed+=!ok; } }

int main(int argc, char** argv) {      // [examples/world]: where Undersea.h lies
    using namespace genesis; using namespace genesis::world; namespace W=aiverse::genesis::swimming; using Way=W::Way; using Food=W::Food;
    const std::string root=argc>1 ? argv[1] : "examples/world"; const auto meshOf=[](const auto& shape) { namespace S=aiverse::genesis::waters::detail; S::Mesh m; S::build(m,S::Body{shape}); return m; };
    const W::Water earth{9.81,15,1}, light{3.7,15,1}, heavy{20,15,1};
    // Push and drag, once more from the numbers that come out.
    for (Way w:{Way::wings,Way::ribbon,Way::screw}) for (double L:{.5,1.5,3.}) {
        const auto b=W::build(w); const auto p=W::pace(w,{L,50,100,Food::hunt},earth); const double rho=W::density(earth,50), kg=b.mass*rho*L*L*L, push=b.push*kg*W::power(kg,W::warmth(earth,50)), lost=.5*rho*W::drag(b,p.reynolds)*b.area*L*L*std::pow(p.speed,3);
        if (std::fabs(push/lost-1)>.02) check(false,"push "+std::to_string(push)+" W, drag takes "+std::to_string(lost)+" W");
    }
    bool slip=true, whole=true; for (Way w:W::kWays) for (double L:{.1,.3,1.,3.,8.}) for (double z:{5.,300.,3000.}) for (Food f:{Food::hunt,Food::graze,Food::sift,Food::scavenge,Food::mire}) for (double room:{2.,60.,300.}) {
        const auto p=W::pace(w,{L,z,room,f},earth); if (!p.can) continue; const auto b=W::build(w); whole&=p.speed>.005 && p.speed<4 && std::fabs(p.beat*p.stride*L/p.speed-1)<1e-9; if (b.waves>0) slip&=p.stride*b.waves<1; }
    check(whole,"beats times strides are the speed"); check(slip,"no body goes farther in a beat than its wave runs back");
    check(W::pace(Way::strider,{1,30,2,Food::graze},heavy).speed>1.8*W::pace(Way::strider,{1,30,2,Food::graze},light).speed,"a strider is quicker where it is heavier"); check(W::pace(Way::glider,{2,300,300,Food::scavenge},heavy).speed>1.5*W::pace(Way::glider,{2,300,300,Food::scavenge},light).speed,"and so is a glider");
    check(W::ways({1.2,300,300,Food::scavenge},earth).front()==Way::glider,"a metre long and with deep water below, one glides: only the large swim cheaper on wings"); check(W::ways({1,200,1,Food::mire},earth).front()==Way::screw,"in thick silt one bores"); check(W::ways({.12,40,60,Food::sift},earth).front()==Way::comb,"the smallest row with cilia"); check(W::ways({.5,10,20,Food::graze},earth).front()==Way::ribbon,"among stones a ribbon turns best"); check(W::ways({4,60,60,Food::hunt},earth).front()==Way::wings,"the large hunt on wings"); check(W::ways({3,60,60,Food::sift},earth).front()==Way::chain,"those that strain the water go in a chain");
    // The hop of a strider, as the shader draws it from the same numbers: feet that stand keep their place, the body goes on without a jolt, and lands where the next hop begins.
    for (double L:{.5,1.5,3.}) for (const auto& w:{earth,light,heavy}) { const W::Life l{L,1500,2,Food::scavenge}; const auto p=W::pace(Way::strider,l,w); const auto h=W::hop(l,w); const double d=h.duty, c=h.carried, e=std::max(h.brake,.01);
        const auto gone=[&](double u) { const double g=(u-d)/(1-d); return u<=d ? c*u/d : c+(1-c)*std::log(1+e*g)/std::log(1+e); }; double slide=0, jolt=0; for (double u=.01;u<1;u+=.01) { if (u<d) slide=std::max(slide,std::fabs(h.stride*(u+.5*d-u)-h.stride*.5*d)); jolt=std::max(jolt,std::fabs(gone(u)-gone(u-.01))/.01); }
        if (slide>1e-9 || jolt>3 || std::fabs(gone(1)-1)>1e-9 || std::fabs(h.stride/h.seconds/p.speed-1)>.02 || h.rise<=0 || h.duty>.9) check(false,"the hop of "+std::to_string(L)+" m: "+std::to_string(h.stride)+" m in "+std::to_string(h.seconds)+" s, on the bed "+std::to_string(d)+", "+std::to_string(h.rise)+" m high");
        if (std::fabs(h.stride/L/W::kHop-1)>.1) check(false,"pace() has another hop than hop(): "+std::to_string(h.stride/L)); }
    { const auto h=W::hop({1.5,1500,2,Food::scavenge},earth); std::printf("     a strider of 1.5 m: %.2f m/s, %.2f m a hop in %.1f s, %.0f %% of it on the bed, %.1f cm high\n",h.speed,h.stride,h.seconds,100*h.duty,100*h.rise); }
    // Its leg through one hop, as the shader bends it: hip and foot move, the knee gives way, and it stays as long as it is.
    { const W::Life l{1.5,1500,2,Food::scavenge}; const auto h=W::hop(l,earth); const double L=1.5, d=h.duty, c=h.carried, e=std::max(h.brake,.01), leg=.53; double least=9, most=0, near=9, far=0;
        for (double u=0;u<1;u+=.002) { const bool on=u<=d; const double g=(u-d)/(1-d), gone=on ? c*u/d : c+(1-c)*std::log(1+e*g)/std::log(1+e), up=on ? -h.sunk/L*std::sin(u/d*planet::kPi) : 4*h.rise/L*g*(1-g), ahead=h.stride/L*(gone-u-.5*(c-d));
            const double t=u+.03<1 ? u+.03 : u-.97, k=(t-d)/(1-d), step=t<d ? .5*d-t : -.5*d+d*k*k*(3-2*k), lift=t<d ? 0 : 4*h.rise/L*k*(1-k)+.10*std::sin(k*planet::kPi);
            const double x=ahead-h.stride/L*step, y=.44+up-lift, z=.18, now=std::sqrt(x*x+y*y+z*z), bow=std::sqrt(std::max(1.5*now*(leg-now),0.)); near=std::min(near,now); far=std::max(far,now);
            double all=0; planet::Vec a{0,0,0}; const planet::Vec to=planet::Vec{x,y,z}, out=planet::normalize(planet::cross(to,planet::cross({0,.39,.92},to))); for (int i=1;i<=60;++i) { const double q=i/60.; const planet::Vec b=to*q+out*(2*q*(1-q)*bow); all+=planet::length(b-a); a=b; } least=std::min(least,all); most=std::max(most,all); }
        std::printf("     its leg: hip to foot from %.2f to %.2f of its length, along the bend from %.2f to %.2f\n",near,far,least,most); check(far<=leg && most/least<1.12,"a leg does not stretch"); check(far-near>.08,"and it bends for the hop"); }
    // A shore crab under water, 74 g, a tenth of its weight, 11.4 cm/s: it sails for 57 % of its step (+-28) [Martinez et al. 1998]. Its outline and the reach of its legs are not in the paper: 53 mm wide, a third as high, feet that go back 3 cm.
    { const auto h=W::hop({.074,.073,.0011,.0006,.03,.015},.114,1025); std::printf("     a crab of 74 g sails for %.0f %% of its step; measured 57 +- 28\n",100*(1-h.duty)); check(1-h.duty>.29 && 1-h.duty<.85,"a crab sails over the bed as long as the measured one"); }
    // Every way moves the part of the body it is about: the number of the movement and the picture belong together (a strider once hung still, for it had the movement of a chain).
    { std::ifstream f(root+"/Undersea.h"); std::stringstream all; all<<f.rdbuf(); const std::string text_=all.str(); namespace S=aiverse::genesis::waters; const int own[]{1,1,0,5,2,1,10};
        for (int i=0;i<7;++i) { const auto a=text_.find("else if(m=="+std::to_string(10+i)+".)"), b=text_.find("else if(m=="+std::to_string(11+i)+".)"); if (a==std::string::npos || b==std::string::npos) { check(false,"no movement "+std::to_string(10+i)); continue; }
            const auto branch=text_.substr(a,b-a); S::Shape s; s.form=S::Form(int(S::Form::wings)+i); s.length=1; s.deep=.2; s.wide=.25; s.arms=6; std::set<int> parts; for (const auto& p:meshOf(s).points) if (p.flex>.5) parts.insert(p.part);
            if (own[i] && (parts.count(own[i])==0 || branch.find("k=="+std::to_string(own[i]))==std::string::npos)) check(false,"movement "+std::to_string(10+i)+" does not move what such a body goes by"); } check(true,"every way moves the limbs of its own bodies"); }
    // One of each in water 200 m deep over an even bed: carried for ten minutes.
    const double R=6.371e6, bed=-200; std::string text;
    const auto line=[&](const char* file, int move, int way, double speed, double beat) { char t[256]; std::snprintf(t,sizeof t,"kind %s %d %.4g 1 %d %.4g 1 5 190 2 9000 2 0|%s|-|0\n",file,move,beat*2*planet::kPi,way,speed,file); text+=t; };
    const auto g=W::pace(Way::glider,{2,60,200,Food::scavenge},earth), r=W::pace(Way::ribbon,{1,60,100,Food::hunt},earth); line("glider",15,6,g.speed,g.beat); line("ribbon",11,0,r.speed,r.beat);
    LifeShape shape{1,2,-.2,.2,3}; SeaLife life([&](const std::string&) { return &shape; }); life.computed(text); life.seed(5);
    SeaLife::View v; v.eye={R-60,0,0}; v.radius=R; v.look={0,0,1}; v.bed=bed; v.sight=60; v.dt=1/30.; for (auto& s:v.sides) s={0,0,0};
    double low=1e9, high=-1e9, was=0, steep=0; int turns=0, way=0; float phase=0; double beats=0, gone=0; planet::Vec last{}; bool first=true;
    for (int i=0;i<30*600;++i) { v.seconds+=v.dt; std::set<std::string> had; for (const auto& lot:life.draw(v)) for (const auto& q:lot.rows) { if (!had.insert(lot.kind->file).second) continue;      // two levels of detail of one body change places
        const planet::Vec at{q.at[0],q.at[1],q.at[2]}; const double h=planet::length(at+v.eye)-R;
        if (lot.kind->file=="glider") { low=std::min(low,h); high=std::max(high,h); if (i) { const int now=h>was ? 1 : -1; turns+=way && now!=way; way=now; steep=std::max(steep,std::fabs(h-was)/v.dt); } was=h; }
        else { if (!first) { const double d=planet::length(at-last); double turn=q.phase-phase; if (d<.5 && turn>=0) { gone+=d; beats+=turn/(2*planet::kPi)*q.size; } } first=false; last=at; phase=q.phase; } } }
    std::printf("     the glider between %.1f and %.1f m, %d turns; the ribbon %.1f m in %.1f beats of its length\n",low,high,turns,gone,beats);
    check(high-low>15 && turns>=2,"a glider goes down and up"); check(low>bed && high<0,"and stays in the water"); check(beats>0 && std::fabs(gone/beats/(r.speed/r.beat)-1)<.1,"a ribbon goes as far as its beats carry it");
    // A strider and a crab on an even bed, five minutes: each hops or walks, stops to eat, goes on; the foot that stands is where it was a picture before.
    for (const bool hops:{true,false}) { const W::Life l{1.5,190,2,Food::scavenge}; const auto h=W::hop(l,earth); const double L=hops ? 1.5 : .6, speed=hops ? h.speed : .05; char t[256]; std::snprintf(t,sizeof t,"kind walker %d %.5g 1 4 %.5g 1 5 4000 0 0 %.4g 0%s|walker|-|0\n",hops ? 14 : 8,hops ? 2*planet::kPi/h.seconds : 3.,speed,L,hops ? " HOP" : ""); std::string line=t; if (hops) { char q[200]; std::snprintf(q,sizeof q,"%.5g %.5g %.5g %.5g %.5g %.5g",h.duty,h.carried,h.rise/L,h.brake,h.sunk/L,h.stride/L); line.replace(line.find("HOP"),3,q); }
        LifeShape form{L*.6,hops ? L*.7 : L,0,L*.5,3};      // the model of a strider is shorter than the life: feet once slid by the difference
        SeaLife all([&](const std::string&) { return &form; }); all.computed(line); all.seed(9); SeaLife::View e; e.eye={R-190,0,0}; e.radius=R; e.look={0,0,1}; e.bed=bed; e.sight=60; e.dt=1/30.; for (auto& q:e.sides) q={0,0,0};
        planet::Vec before{}; float was_=0; double slid=0, walked=0, full=0, stood=0; int frames=0, turns_=0; bool first_=true, still=true;
        for (int i=0;i<30*300;++i) { e.seconds+=e.dt; bool had=false; for (const auto& lot:all.draw(e)) for (const auto& q:lot.rows) { if (had) continue; had=true; const double turn=q.phase/(2*planet::kPi)+(hops ? .03 : 0), u=turn-std::floor(turn), d=hops ? h.duty : .6, A=hops ? std::floor(q.much)*.01 : 1, S=hops ? SeaLife::along(*lot.kind,form)*lot.kind->second[2] : .1*L/.6;
            const double back=hops ? S*(.5*d-u) : L*(.05-.1*u/.6); const planet::Vec foot=planet::Vec{q.at[0],q.at[1],q.at[2]}+planet::Vec{q.ahead[0],q.ahead[1],q.ahead[2]}*(back*q.size); ++frames;
            if (!first_) { const double then=was_/(2*planet::kPi)+(hops ? .03 : 0), up=then-std::floor(then); const double way=planet::length(foot-before); if (u<d && up<d && u>=up && way<.5*L) { slid=std::max(slid,way/L); walked+=way; } const bool rests=q.phase==was_; stood+=rests; if (rests!=still) { ++turns_; still=rests; } if (q.phase>was_) full+=(q.phase-was_)/(2*planet::kPi)*S*q.size; } first_=false; before=foot; was_=q.phase; } }
        std::printf("     %s: %.1f m in five minutes, stands %.0f %% of the time in %d stops; a standing foot slides %.4f of its length at most, %.3f of the way\n",hops ? "a strider" : "a crab",full,100*stood/frames,turns_/2,slid,walked/std::max(full,1e-9));
        check(full>(hops ? 15 : 2) && turns_>=4,"it goes and stops"); check(slid<.004,"and its feet stand still"); }
    return failed!=0;
}
