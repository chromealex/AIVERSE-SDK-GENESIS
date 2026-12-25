// The diver and the schools without a renderer: the camera goes through the surface both ways and never through the bed, whatever the
// length of a frame; the fish of a school turn one after another, keep apart and flee; nobody comes into being in front of the eye.
#include "Dive.h"
#include "Waterline.h"
#include "Murk.h"
#include "SeaLife.h"
#include "Silt.h"
#include "Surf.h"
#include "VentGrow.h"
#include "VentLife.h"
#include <string>
#include <chrono>
#include <cstdio>
#include <random>

using namespace genesis::world;
using genesis::planet::Vec;

namespace {
int failed=0;
void check(bool ok, const std::string& what) { std::printf("%s %s\n",ok ? "ok  " : "FAIL",what.c_str()); failed+=!ok; }

bool planet_same(Vec a, Vec b) { return genesis::planet::length(a-b)<1e-9; }
void flight() {
    constexpr double R=6371000; const Vec from=genesis::planet::direction(-16.6,145.9);
    const auto flat=[](Vec) { return -20.; };
    for (const double dt:{1/120.,1/30.,.25}) {
        Dive d; d.start(3,from,-3,0,.6); d.stroke(1,0,0,false);
        double last=d.height(), jump=0; bool up=false;
        for (double t=0;t<8;t+=dt) { d.step(dt,R,flat); jump=std::max(jump,std::fabs(d.height()-last)/dt); last=d.height(); up|=d.height()>.5; }
        check(up && d.on(),"swims up and out of the water");
        check(jump<12,"without a jump at the surface");
        d.look(0,-1.4/.0032); bool down=false; for (double t=0;t<12;t+=dt) { d.step(dt,R,flat); down|=d.height()<-2; }
        check(down,"and back into it by the same key");
        // The wheel goes through the surface both ways, by clicks and by the flood of a trackpad, at any look, and never turns the head: no stop there, no leap, no way back.
        for (const double look:{-1.5,-.7,-.2,0.,.08}) for (const bool pad:{false,true}) for (const double dt:{1/60.,1/20.}) {
            const std::string what="the wheel, look "+std::to_string(look)+(pad ? ", trackpad" : ", clicks")+", "+std::to_string(int(1/dt+.5))+" fps: "; const auto deep=[](Vec) { return -60.; };
            d.start(3,from,20,.8,look); d.step(dt,R,deep); double was=d.height(), fast=0, before=0, jerk=0; bool turned=false;
            const auto run=[&](int in, double until) {
                double t=0, next=0; for (;t<25 && (d.height()-until)*in>0;t+=dt) {
                    for (;t>=next;) { d.wheel(-in*(pad ? .02 : .16)); next+=pad ? .016 : .12; }
                    d.step(dt,R,deep); const double v=(d.height()-was)/dt; if (std::fabs(d.height())<3) { fast=std::max(fast,std::fabs(v)); if (t>.3) jerk=std::max(jerk,std::fabs(v-before)); if (t>1 && v*in>.01) turned=true; }
                    before=v; was=d.height(); }
                return t; };
            const double down=run(1,look>-.1 ? -1.5 : -4), up=run(-1,20);
            check(down<12,what+"under water, seconds "+std::to_string(down)); check(up<12,what+"and out again, seconds "+std::to_string(up));
            check(fast<22 && jerk<9,what+"at the surface "+std::to_string(fast)+" m/s, at once "+std::to_string(jerk)); check(!turned,what+"never back");
            check(d.pitch()==look && std::fabs(d.heading()-.8)<1e-4,what+"the head stays");
        }
        // A flick is no fall: the wheel comes to rest soon, near the surface.
        d.start(3,from,2,0,-.6,true,-4000); for (int k=0;k<30;++k) d.wheel(-.25); for (double t=0;t<3;t+=dt) d.step(dt,R,[](Vec) { return -4000.; }); check(d.height()<-2 && d.height()>-40,"a flick ends in sight of the surface "+std::to_string(d.height()));
        // Out of the water over a beach: no step where it gets too shallow to swim.
        { d.start(3,from,-3,0,0); d.stroke(1,0,0,false); double was=-3, most=0; const auto beach=[&](Vec v) { return Dive::shore(-5+genesis::planet::length(v-from)*R*.1); };
          for (double t=0;t<30;t+=1/60.) { d.step(1/60.,R,beach); most=std::max(most,std::fabs(d.height()-was)*60); was=d.height(); } check(d.height()>.3 && most<2.5,"up a beach, m/s "+std::to_string(most)); }
        // The button: out of any depth within seconds, straight up.
        for (const double depth:{-1.,-19.,-4000.}) {
            const auto deep=[&](Vec) { return depth-1; };
            d.start(3,from,depth,1,.9); d.lift(3,false); double t=0; for (;!d.arrived() && t<20;t+=dt) d.step(dt,R,deep);
            check(t<9 && std::fabs(d.height()-3)<.01 && d.pitch()==.9 && std::fabs(d.heading()-1)<1e-6 && planet_same(d.direction(),from),"the way to the surface ends over it");
        }
        d.start(3,from,2,1,-.9); d.lift(-500,false); for (double t=0;t<20;t+=dt) d.step(dt,R,flat);
        check(std::fabs(d.height()+20-Dive::kClear)<1e-6 && d.pitch()==-.9,"down to a depth it stops over the bed");
        // Over land below the level of a sea that is not there nothing swims.
        d.start(3,from,-3990,0,-.3,false,-4000); d.stroke(1,0,0,false); for (double t=0;t<20;t+=dt) d.step(dt,R,[](Vec) { return -4000.; });
        check(d.air() && std::fabs(d.height()+4000-Dive::kClear)<.01,"in a hollow of a dry planet it flies");
    }
    { Dive d; d.start(3,genesis::planet::direction(89.99999,10),50,.3,0); const auto a=d.axes(); d.stroke(1,0,0,true); double turn=0; auto was=a; for (int k=0;k<600;++k) { d.step(1/60.,R,flat); const auto t=d.axes(); turn=std::max(turn,genesis::planet::length(t.back-was.back)); was=t; } check(turn<1e-3,"over the pole the view does not turn"); }
    // A wall of rock across the way: a ridge ninety metres high and four metres thick, met at full speed.
    for (const double dt:{1/60.,.1,.5}) {
        const Vec north=genesis::planet::cross(from,genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},from)));
        const auto ridge=[&](Vec p) { const double y=genesis::planet::dot(p,north)*R; return y>30 && y<34 ? -10. : -100.; };
        Dive d; d.start(3,from,-60,0,0); d.stroke(1,0,0,true); double least=1e9;
        for (double t=0;t<12;t+=dt) { d.step(dt,R,ridge); least=std::min(least,d.height()-ridge(d.direction())); }
        check(least>=Dive::kScrape-1e-6,"no speed goes through rock");
        d.start(3,from,-60,0,-1.4); d.stroke(1,0,0,true); least=1e9;
        for (double t=0;t<20;t+=dt) { d.step(dt,R,ridge); least=std::min(least,d.height()-ridge(d.direction())); }
        check(least>=Dive::kScrape-1e-6 && least<Dive::kClear+.2,"straight down it stops over the bed");
    }
    // From one end of a wreck to the other: over the hull between them, to the very place, and a key takes the camera back.
    for (const double dt:{1/60.,.1}) {
        const Vec north=genesis::planet::cross(from,genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},from))), there=genesis::planet::normalize(from+north*(120/R));
        const auto hull=[&](Vec p) { const double y=genesis::planet::dot(p,north)*R; return y>30 && y<90 ? -80. : -100.; };
        Dive d; d.start(3,from,-95,3,0); d.glide(R,there,-96,-3,-.3,hull); double least=1e9, t=0, leap=0, turn=0; Vec was=d.eye(R); double facing=d.heading(), speed=0;
        for (;t<30 && d.gliding();t+=dt) {
            d.step(dt,R,hull); least=std::min(least,d.height()-hull(d.direction())); const double now=genesis::planet::length(d.eye(R)-was)/dt; leap=std::max(leap,std::fabs(now-speed)/dt); speed=now; was=d.eye(R);
            turn=std::max(turn,std::fabs(d.heading()-facing)/dt); facing=d.heading();
        }
        check(t<16.5 && least>=Dive::kClear-1e-6,"glides over what stands in the way");
        check(dt>.05 || (least>1.5 && leap<90 && turn<1.2),("smoothly: "+std::to_string(least)+" m over it, "+std::to_string(leap)+" m/s2, "+std::to_string(turn)+" rad/s").c_str());
        check(genesis::planet::length(d.direction()-there)*R<.01 && std::fabs(d.height()+96)<.01 && std::fabs(std::remainder(d.heading()+3,2*genesis::planet::kPi))<1e-6 && d.led(),"and comes to the place, the short way round");
        { Dive e; e.start(3,from,-59,0,0,true,-60); e.lead(-90); e.step(dt,R,[](Vec) { return -60.; }); const double held=e.height(); e.step(dt,R,[](Vec) { return -100.; }); const double next=e.height(); for (int i=0;i<600;++i) e.step(dt,R,[](Vec) { return -100.; }); check(held>-60 && held-next<32*(1-std::exp(-dt*2)) && std::fabs(e.height()+90)<.02 && !e.swimming(),"finer ground comes: down to the height it was sent to, not to the bed"); }
        d.glide(R,from,-95,0,0,hull); d.step(dt,R,hull); d.stroke(1,0,0,false); check(!d.gliding() && !d.led(),"a key ends the glide");
    }
    // Floating ice: a berg as a ball of forty metres, half under the water, and a floe with its keel at 1.5 m. Neither lets the camera in.
    for (const double dt:{1/60.,.1,.25}) {
        const Vec north=genesis::planet::cross(from,genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},from))), middle=from*R+north*70.; double least=1e9;
        const auto berg=[&](Vec p) { const Vec d=p-middle; const double n=genesis::planet::length(d); return n<40.5 ? middle+d*(40.5/n) : p; };
        Dive d; d.start(3,from,-12,0,0); d.stroke(1,0,0,true);
        for (double t=0;t<20;t+=dt) { d.step(dt,R,[](Vec) { return -900.; },berg); least=std::min(least,genesis::planet::length(d.eye(R)-middle)); }
        check(least>=40.5-1e-3,"no way through a berg");
        const auto floe=[&](Vec p) { const double r=genesis::planet::length(p); return r<R && r-R>-1.85 ? p*((R-1.85)/r) : p; };
        d.start(3,from,-6,0,.9); d.stroke(1,0,0,true); double top=-1e9; for (double t=0;t<10 && d.on();t+=dt) { d.wheel(.05); d.step(dt,R,[&](Vec) { return d.air() ? .4 : -900.; },floe); top=std::max(top,d.height()); }
        check(d.on() && top<=-1.849,"nor up through a floe");
    }
}

void school() {
    std::mt19937 g(1); const auto dice=[&] { return g()/4294967296.; };
    Shoal s; s.fill(420,.18,1,dice,{0,-20,0},{1,0,0},.9);
    Shoal::Around a; a.speed=.9; a.feared={1e6,0,0}; a.floor=[](double,double) { return -40.; };
    double x=0, z=0, first=0, last=0, least=1e9, worst=0;
    const auto turned=[&] { double n=0; for (const auto& f:s.fish()) n+=f.way[2]>f.way[0]; return n/double(s.fish().size()); };
    const auto far=[&] { double m=1e9; for (const auto& f:s.fish()) { double d=0; for (std::size_t c=0;c<3;++c) d+=(f.at[c]-a.feared[c])*(f.at[c]-a.feared[c]); m=std::min(m,std::sqrt(d)); } return m; };
    for (int i=0;i<60*20;++i) {
        const double t=i/60.; (t<6 ? x : z)+=.9/60;
        a.guide={x,-20,z}; a.ahead={t<6 ? 1. : 0.,0,t<6 ? 0. : 1.};
        s.step(1/60.,a);
        if (t>6) { const double k=turned(); if (!first && k>.1) first=t; if (!last && k>.9) last=t; }
        if (i%60==0) for (std::size_t p=0;p<s.fish().size();++p) for (std::size_t q=0;q<p;++q) {
            double d=0; for (std::size_t c=0;c<3;++c) d+=(s.fish()[p].at[c]-s.fish()[q].at[c])*(s.fish()[p].at[c]-s.fish()[q].at[c]); least=std::min(least,std::sqrt(d)); }
        for (const auto& f:s.fish()) worst=std::max(worst,std::hypot(f.at[0]-x,f.at[2]-z));
    }
    std::printf("a turn goes through the school in %.2f s; nearest two %.3f m; farthest from the guide %.1f m\n",last-first,least,worst);
    check(first>0 && last-first>.6,"the fish turn one after another, not as one body");
    check(last>0 && last-first<6,"and the whole school does turn");
    check(least>.03,"none swims through another");
    check(worst<9,"none is lost");
    // A diver in the middle of them.
    a.feared={x,-20,z+1}; const double near=far(); for (int i=0;i<150;++i) { z+=.9/60; a.guide={x,-20,z}; s.step(1/60.,a); }
    std::printf("from the diver: %.2f m, then %.2f m\n",near,far()); check(far()>near+.3,"they part before a diver");
}
}


// Ten minutes of swimming with turns of the head: whoever is in the picture was at its edge or in the haze a moment ago.
void arrivals(double depth, double sst, bool dark, std::uint32_t luck=7) {
    constexpr double R=6371000; std::map<std::string,LifeShape> sizes; std::map<std::string,double> comes; double clock=0;      // half sizes of the models, metres
    SeaLife life([&](const std::string& f) { static const std::map<std::string,double> half{{"amphipod",.03},{"anglerfish",.12},{"atolla",.42},{"blueshark",1.8},{"bluetang",.17},{"clownfish",.07},{"cod",.5},{"crownjelly",.34},{"dolphin",1.5},
        {"dumbo",.21},{"hatchetfish",.05},{"humpback",7.7},{"idol",.15},{"isopod",.17},{"lanternfish",.06},{"manta",3},{"moonjelly",.17},{"oarfish",2.5},{"rattail",.35},{"reefshark",1.1},{"sardine",.13},{"seapig",.09},{"sergeant",.12},
        {"snailfish",.11},{"spermwhale",8.5},{"squid",4.3},{"tripodfish",.33},{"tuna",.83},{"turtle",.85},{"vampire",.14},{"ventshrimp",.03}};
        const auto i=half.find(f); const double h=i==half.end() ? .5 : i->second; auto& q=sizes[f]; q={h,h*2,-h*.4,h*.4,3};
        const double due=comes.try_emplace(f,2+3*double(comes.size())).first->second; return clock<due ? nullptr : &q; });      // the files come one by one, as on the page
    life.earth(); life.seed(luck);
    SeaLife::View v; v.radius=R; v.sst=sst; v.sight=dark ? 45 : 70; v.dark=dark; v.bed=-depth-6; v.dt=1/20.;
    Vec eye=genesis::planet::direction(-16.6,145.9)*(R-depth); double heading=0; std::map<std::string,std::vector<Vec>> before; int late=0, seen=0, frames=0; double nearest=1e9; std::string who; double jump=0;
    for (double t=0;t<600;t+=v.dt,++frames) {
        const Vec up=genesis::planet::normalize(eye), east=genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},up)), north=genesis::planet::cross(up,east);
        heading+=(std::fmod(t,40)<3 ? .5 : 0)*v.dt; const Vec look=north*std::cos(heading)+east*std::sin(heading), right=genesis::planet::cross(look,up);
        eye=genesis::planet::normalize(eye+look*(std::fmod(t,60)<30 ? 1.2*v.dt : 0))*(R-depth); v.eye=eye; v.look=look; v.seconds=clock=t;
        const auto side=[&](Vec a, double k) { return genesis::planet::normalize(a+look*k); }; v.sides={side(right,.95),side(right*-1,.95),side(up,.53),side(up*-1,.53)};
        std::map<std::string,std::vector<Vec>> now; std::map<std::string,double> grains;
        for (const auto& lot:life.draw(v)) for (const auto& r:lot.rows) {
            const Vec at{r.at[0],r.at[1],r.at[2]}; now[lot.kind->file].push_back(at+eye); ++seen; if (t<1.2) continue;
            const double d=genesis::planet::length(at), body=std::max(lot.half*r.size,.02); bool inside=true; for (const Vec& p:v.sides) inside&=genesis::planet::dot(p,at)>body*1.2+d*.06;      // well inside the picture
            if (!inside || d>v.sight*(dark ? .35 : .9)) continue;
            double least=1e9; for (const Vec& q:before[lot.kind->file]) least=std::min(least,genesis::planet::length(q-(at+eye))); if (least>.6+body) { ++late; if (d<nearest) { nearest=d; who=lot.kind->file; jump=least; } }
        }
        before.swap(now);
    }
    std::printf("%.0f m down: %d bodies in %d frames, %d out of nothing",depth,seen,frames,late); if (late) std::printf(", the nearest %s at %.1f m",who.c_str(),nearest); std::printf("\n"); (void)jump;
    check(seen>frames/5,"there is life around"); check(!late,"none appears before the eye");
}

void levels() {
    for (const double s:{1.,.3,-.3,.02,-.98}) { const float w=LifeRow::packed(1.27,s); const double back=(w-std::floor(w))/.49-1; if (std::fabs(back-s)>.01 || std::floor(w)!=127) { check(false,"the share of a level survives"); return; } }
    check(true,"the share of a level survives");
}

// What a swimmer raises: more when low and fast, next to nothing over rock, sand down again in seconds and mud not.
void clouds() {
    constexpr double R=6371000; const Vec from=genesis::planet::direction(20,-50), up=genesis::planet::normalize(from), way=genesis::planet::normalize(genesis::planet::cross(Vec{0,1,0},up));
    struct End { double mass=0, high=0, later=0; bool sound=true; };
    const auto swim=[&](double gap, double pace, SiltBed kind, double wait) {
        Silt s; kind.height=-20; const auto bed=[&](Vec) { return kind; }; Silt::Sea sea; sea.bed=[](Vec) { return -20.; }; End e; double t=0; Vec eye=up*(R-20+gap);
        const auto all=[&] { double m=0; for (const auto& g:s.grains()) m+=g.mass*(1-g.age/g.life); return m; };
        for (;t<4;t+=1/60.) { eye=genesis::planet::normalize(eye+way*(pace/60))*(R-20+gap); s.swimmer(eye,way,R,1/60.,bed); sea.seconds=t; s.step(1/60.,sea,R); }
        e.mass=all(); for (const auto& g:s.grains()) { e.high=std::max(e.high,double(g.at.y-g.floor)); e.sound&=std::isfinite(g.at.x+g.at.y+g.at.z) && g.at.y>=g.floor-.01; }
        for (;t<4+wait;t+=1/60.) { s.swimmer(eye,way,R,1/60.,bed); sea.seconds=t; s.step(1/60.,sea,R); } e.later=all(); return e; };
    const End sand=swim(.6,1.6,{},15), high=swim(2.5,1.6,{},0), slow=swim(.6,.4,{},0), rock=swim(.6,1.6,{0,1,0},0), mud=swim(.6,1.6,{0,0,1},15), still=swim(.6,0,{},0);
    std::printf("raised over sand %.0f (%.1f m high, %.0f after 15 s), from 2.5 m %.0f, slowly %.0f, over rock %.0f, over mud %.0f (%.0f after 15 s)\n",sand.mass,sand.high,sand.later,high.mass,slow.mass,rock.mass,mud.mass,mud.later);
    check(sand.mass>50 && sand.sound && mud.sound,"sand rises after a swimmer and never lies under the bed"); check(sand.high>.3 && sand.high<4,"to about the height of a man");
    check(high.mass<sand.mass*.15 && slow.mass<sand.mass*.5 && still.mass==0,"the nearer and the faster, the more"); check(rock.mass<sand.mass*.15,"next to nothing over rock");
    check(sand.later<sand.mass*.25 && mud.later>mud.mass*.4,"sand lies down in seconds, mud hangs");
    // Whichever way one swims, nothing is born before the eyes: ahead, back, to a side, up from the bed, down onto it, a stop and a turn, the jerks of the wheel.
    { const Vec side=genesis::planet::cross(up,way); struct Way { const char* name; double ahead, aside, rise; bool jerk, turn; };
      for (const Way w:{Way{"ahead",1.6,0,0,false,false},{"fast",8,0,0,false,false},{"back",-1.6,0,0,false,false},{"aside",0,1.6,0,false,false},{"up",.3,0,.8,false,false},{"down",.2,0,-.6,false,false},{"stop and turn",1.6,0,0,false,true},{"by the wheel",2,0,0,true,false}}) {
        Silt a; const auto bed=[&](Vec) { SiltBed b; b.height=-20; b.mud=1; return b; }; Silt::Sea sea; sea.bed=[](Vec) { return -20.; }; Vec eye=up*(R-19.4+(w.rise<0 ? 1.6 : 0)), look=way; double high=0, most=-1e9, front=-1e9; std::size_t born=0;
        for (int i=0;i<240;++i) { const double t=i/60., go=w.turn && t>2 ? 0 : w.jerk ? (i%30<6 ? 4 : 0) : 1; if (w.turn && t>2) { const double b=std::min((t-2)*1.5,3.1); look=way*std::cos(b)+side*std::sin(b); }
            const double h=genesis::planet::length(eye); eye=genesis::planet::normalize(eye+(way*w.ahead+side*w.aside)*(go/60))*std::max(h+w.rise/60,R-19.6);
            a.swimmer(eye,look,R,1/60.,bed); const Vec f=look-genesis::planet::normalize(eye)*genesis::planet::dot(look,genesis::planet::normalize(eye)); const auto e=a.in(eye); const auto x=a.axes();
            for (const auto& g:a.grains()) { const Vec d=x[0]*double(g.at.x-e.x)+x[2]*double(g.at.z-e.z); const double before=genesis::planet::dot(d,f); if (g.age==0) { ++born; most=std::max(most,before); } if (!w.turn) front=std::max(front,before); high=std::max(high,double(g.at.y-g.floor)); }
            sea.seconds=t; a.step(1/60.,sea,R); }
        std::printf("swims %s: %zu grains born, the foremost %.2f m; any of them ever %.2f m before the eyes, %.1f m high\n",w.name,born,most,front,high);
        check(born>20 && most<0,"born behind the eyes"); check(high<2.2,"and no pillar"); if (w.ahead>1 && !w.turn) check(front<0,"nor does it overtake"); } }
    Silt s; Silt::Stir q; q.at=from*R; q.amount=60; for (int i=0;i<200;++i) s.stir(q); Silt::Sea sea; sea.bed=[](Vec) { return 0.; }; s.step(1/60.,sea,R);
    Silt::Box b; b.corner={-6,-1,-6}; std::vector<std::uint16_t> cells; const auto t0=std::chrono::steady_clock::now(); for (int i=0;i<20;++i) s.pack(b,cells); const auto t1=std::chrono::steady_clock::now(); for (int i=0;i<20;++i) s.step(1/60.,sea,R); const auto t2=std::chrono::steady_clock::now();
    const auto ms=[](auto d) { return std::chrono::duration<double,std::milli>(d).count()/20; }; std::printf("%zu grains: lattice %.2f ms, step %.2f ms\n",s.grains().size(),ms(t1-t0),ms(t2-t1));
}

/// The record of the smoke and the list of who lives at the springs.
void springs() {
    using R=GasRecord;
    std::vector<std::uint8_t> a; growGas(a); check(a.size()==R::kCells*R::kFrames,"the record of the smoke has its size"); if (a.size()!=R::kCells*R::kFrames) return;
    const auto at=[&](int f, int x, int y, int z) { return double(a[std::size_t(f)*R::kCells+std::size_t((z*R::kSide+y)*R::kSide+x)]); };
    const auto apart=[&](int f, int g) { double o=0; for (std::size_t i=0;i<R::kCells;++i) o+=std::fabs(double(a[std::size_t(f)*R::kCells+i])-a[std::size_t(g)*R::kCells+i]); return o/double(R::kCells); };
    double step=0, core=0, edge=0; for (int f=0;f+1<R::kFrames;++f) step=std::max(step,apart(f,f+1));
    for (int f=0;f<R::kFrames;++f) { core+=at(f,24,8,24); edge+=at(f,1,8,1); }
    check(step>0,"the smoke moves"); check(apart(R::kFrames-1,0)<step*1.6,"and its end meets its beginning"); check(core>edge*8+100,"it is thick over the mouth and gone at the walls");
    bool known=true, sane=true;
    for (const auto& k:kVentLife) { bool here=false; for (const auto& v:genesis::planet::kEarthVolcanoes) here|=std::string_view(v.id)==std::string_view(k.place); known&=here; sane&=k.size.from>0 && k.size.from<=k.size.to && k.high.from<k.high.to && k.onChimney+k.around>0; }
    check(known,"everyone at the springs lives at a volcano of the list"); check(sane,"and has a size and a place");
}

/// The eye at the skin of the water (Waterline.h): the waves carry it, so nothing but the hand takes it through the surface, and once each way.
void skin() {
    const Waterline::Sides level{0,.32,0};
    for (const double tall:{.05,.5,3.}) for (const double rate:{60.,25.,8.}) {
        const auto sea=[&](double t) { return tall*(.7*std::sin(t*1.1)+.3*std::sin(t*2.7+1)); }; const double dt=1/rate; const std::string name="waves of "+std::to_string(tall)+" m, "+std::to_string(int(rate))+" pictures a second";
        Waterline w; int turns=0, off=0, wrong=0; double low=1e9, deep=-1e9; bool was=false;
        for (int k=0;k<int(60*rate);++k) { const double t=k*dt; w.step(.01,sea(t-dt),-20,level,dt); if (t<8) { was=w.under(); continue; } turns+=w.under()!=was; was=w.under(); off+=!w.split(); (w.under() ? deep : low)=w.under() ? std::max(deep,w.eye()-sea(t)) : std::min(low,w.eye()-sea(t)); }
        check(turns==0 && off==0,name+": at rest a hand over the water the line stays on the glass, pictures without it"+std::string(": ")+std::to_string(off)); check(low>0,name+": and the sea sees the eye on the same side, m"+std::string(": ")+std::to_string(low));
        // Down through the surface in ten seconds and up again.
        w={}; turns=0; was=false; for (int k=0;k<int(50*rate);++k) { const double t=k*dt, h=t<20 ? 2.5*std::max(.6,tall*1.5) : 0, a=2.5*std::max(.6,tall*1.5), at=t<20 ? h : t<30 ? a-(t-20)*a*.2 : t<40 ? -a+(t-30)*a*.2 : a; w.step(at,sea(t-dt),-20,level,dt); turns+=w.under()!=was; was=w.under(); if (t>20) wrong+=(w.eye()<sea(t))!=w.under(); }
        check(turns==2,name+": down and up again, times the picture changes sides"+std::string(": ")+std::to_string(turns)); check(wrong==0,name+": pictures in which scene and sea disagree"+std::string(": ")+std::to_string(wrong));
    }
    // Out of the air into a crest: over it from the first picture on. And the engine's sea, that takes the water to stand lower or higher than it does, agrees on the side.
    { Waterline c; int wet=0; for (int k=0;k<60;++k) { c.step(.05,.12+.05*std::sin(k*.1),-.5,level,1/30.,false,-.11); wet+=c.under() || c.eye()<=c.water(); } check(wet==0,"who comes from the air under a crest is not in the water: "+std::to_string(wet)); }
    for (const double apart:{-.12,.06}) for (const double h:{.02,-.25}) { Waterline c; for (int k=0;k<90;++k) c.step(h,.1,-.5,level,1/30.,false,apart); check(c.under()==(h<0) && (c.eye()<.1+apart)==c.under(),"the engine's sea sees the eye on the same side, "+std::to_string(apart)+" m apart, hand at "+std::to_string(h)); }
    Waterline w; const auto at=[&](double h, Waterline::Sides g) { w={}; for (int k=0;k<90;++k) w.step(h,0,-5,g,1/60.); return w.plane(); };
    auto p=at(0,level); check(std::fabs(p.x+p.z*.5)<1e-6 && w.split(),std::string("an eye in the surface has the line through the middle of the picture")+std::string(": ")+std::to_string(p.x+p.z*.5));
    at(.05,{0,.05,-.9}); check(w.under(),std::string("who looks down has the glass in the water before the eye")+std::string(": ")+std::to_string(w.over())); at(-.05,{0,.05,.9}); check(!w.under(),std::string("who looks up has it in the air")+std::string(": ")+std::to_string(w.over()));
}

/// What floats in the water (Murk.h): the less one sees the more of it, nothing in clear water.
void murk() {
    check(Murk{}.dense()==0 && Murk{45,1,1,1}.dense()==0,"clear water is clean"); check(Murk{1,0,0,0}.dense()==0,"dark for no reason: nothing floats");
    double was=2; bool falls=true; for (double s=.2;s<42;s+=.2) { const double d=Murk{s,.8,.2,0}.dense(); falls&=d<=was && d>=0 && d<=1; was=d; } check(falls && Murk{.8,1,0,0}.dense()>.9 && Murk{8,1,0,0}.dense()>.1,"the farther one sees the less floats");
}

/// The fronts of the surf on a level shoal (Surf.h): the eye floats over them, so they come as smoothly as the waves do and no higher than the water allows.
void surf() {
    check(std::fabs(seaWind(1,101325,15)-7)<.01,"the wind of our seas"); { const double t=seaWind(.011,146700,-179); check(t>.5 && t<1,"on Titan next to none: "+std::to_string(t)); }
    check(seaWind(1,30000,15)>9 && seaWind(1,5e5,15)<4.5 && seaWind(1,0,15)==0,"thin air blows harder, thick air slower, none not at all");
    Surf s; const Vec eye=genesis::planet::normalize({.2,.978,.05})*8e6; double low=1e9, high=-1e9, step=0, was=0;
    for (int k=0;k<60*90;++k) { s.settle(eye,300+k/60.); const double h=s.height(eye,.5,1,12.8); low=std::min(low,h); high=std::max(high,h); if (k) step=std::max(step,std::fabs(h-was)); was=h; }
    check(high>.1 && high<.35,"a front over half a metre of water goes a hand or two over it: "+std::to_string(high)); check(low>-.1,"and leaves no pit: "+std::to_string(low));
    check(step<.02,"it comes without a jump: "+std::to_string(step)); check(s.height(eye,20,1,12.8)==0 && s.height(eye,.5,0,12.8)==0,"there is none over the deep, nor where no waves come");
}

int main() { springs(); skin(); surf(); murk(); flight(); school(); levels(); clouds(); arrivals(8,27,false); arrivals(40,26,false); arrivals(600,24,true); arrivals(3000,20,true); return failed ? 1 : 0; }
