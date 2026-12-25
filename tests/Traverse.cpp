// Animals on broken ground (src/Traverse.h through src/Living.h): leaps over gullies and ledges,
// climbing, going round cliffs, digging, on several planets' gravity; the state survives a snapshot
// taken in mid-leap. Writes the integer bodies for the parity check across numeric modes.
#include "Living.h"
#include "Behavior.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <stdexcept>
#include <string>

using namespace aiverse::genesis;
using living::World; using living::Act; using traverse::Motion; using I=std::int64_t;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {
std::vector<living::Species> planet(I gravityMg) {
    bodyplan::Environment env;
    env.gravity_mg=gravityMg;
    std::vector<living::Species> out;
    for (auto n:{bodyplan::Niche::grazer,bodyplan::Niche::predator}) {
        const auto p=bodyplan::design(n,env);
        out.push_back(living::species(p,behavior::derive(p,env),1000,gravityMg));
    }
    return out;
}
World world(I gravityMg,living::Ground g,std::uint64_t seed=5) {
    living::Config cfg;
    cfg.gravityMg=gravityMg;
    World w(cfg,planet(gravityMg),std::move(g),seed);
    living::Player p; p.y=w.height(0,0);
    w.setPlayer(p);
    return w;
}
// Dry gullies 24 m apart, `width` wide at the top, `depth` deep, with flat floors.
living::Ground gullies(float width,float depth) {
    living::Ground g;
    g.height=[=](float x,float) {
        const float d=std::fabs(x-24.f*std::floor(x/24.f+.5f));
        return 10.f-depth*std::clamp((width*.5f-d)/(width*.25f),0.f,1.f);
    };
    return g;
}

struct Seen { int leaps=0, climbs=0, digs=0, running=0; float longest=0, fastestClimb=0, steepestWalk=0; };
// Steps the world, scaring the herds now and then, and checks every animal's path.
Seen run(World& w,int ticks,bool scare) {
    struct Last { float x,y,z; Motion m; int climbing; };
    std::map<std::uint64_t,Last> last;
    Seen seen;
    for (int t=0;t<ticks;++t) {
        if (scare && t%300==60) for (int k=0;k<5;++k) w.hazard(float(k*37%90)-45.f,float(k*53%90)-45.f,60.f);
        w.step();
        std::map<std::uint64_t,Last> now;
        for (const auto& a:w.agents()) {
            const auto& b=w.species()[a.species].terrain;
            const float ground=w.height(a.x,a.z);
            if (a.motion==Motion::jump) {
                CHECK(a.motionT>=0 && a.motionT<=3);
                CHECK(b.jumpMm>0);
                CHECK(a.y+a.hop>ground-.12f*float(b.hipMm)*.001f);          // over the ground, never through it
                CHECK(a.hop<=float(b.jumpMm)*.001f*a.scale+1e-4f);
            } else CHECK(std::fabs(a.y-ground)<1e-3f);
            const auto it=last.find(a.id);
            if (it!=last.end()) {
                const float d=std::hypot(a.x-it->second.x,a.z-it->second.z);
                const float top=float(w.species()[a.species].behave.sprintMmS)*.001f*1.6f+3.f;
                CHECK(d<=top*World::kDt+1e-3f);                                 // no teleports
                const float grade=std::fabs(ground-w.height(it->second.x,it->second.z))/std::max(d,1e-3f);
                if (a.motion==Motion::jump && it->second.m!=Motion::jump) {
                    ++seen.leaps;
                    seen.running+=a.motionT>=1;
                }
                if (a.motion==Motion::climb) { seen.climbs+=it->second.m!=Motion::climb; if (it->second.climbing>15) seen.fastestClimb=std::max(seen.fastestClimb,a.speed); }
                if (a.motion==Motion::dig) { seen.digs+=it->second.m!=Motion::dig; CHECK(a.act==Act::calm); }
                if (a.motion==Motion::gait && it->second.m==Motion::gait && d>.02f) seen.steepestWalk=std::max(seen.steepestWalk,grade);
            }
            now[a.id]={a.x,a.y,a.z,a.motion,a.motion==Motion::climb ? (it!=last.end() ? it->second.climbing : 0)+1 : 0};
        }
        last=std::move(now);
    }
    return seen;
}
void show(const char* what,const Seen& s) {
    std::printf("  %-18s leaps %d (%d running), climbs %d, digs %d, fastest climb %.2f m/s, steepest walk %.2f\n",
        what,s.leaps,s.running,s.climbs,s.digs,s.fastestClimb,s.steepestWalk);
}
} // namespace

int main(int argc,char** argv) try {
    std::string text;
    for (I g:{160,380,1000,2000,3000}) for (const auto& s:planet(g))
        text+=std::to_string(g)+" "+bodyplan::name(s.niche)+" "+traverse::describe(s.terrain)+"\n";
    std::printf("%s",text.c_str());
    if (argc>1) std::ofstream(argv[1])<<text;

    // One leap by hand: a 1.6 m gully at a run is cleared, a 9 m one is not, a wall is not.
    {
        const auto b=planet(1000)[0].terrain;
        const auto j=traverse::spring(b,1);
        CHECK(b.jumpMm==500 && std::fabs(j.air-.6386f)<.002f);
        auto trench=[](float from,float to) { return [=](float d) { return d>from && d<to ? -2.f : 0.f; }; };
        const auto yes=[](float) { return true; };
        const auto run=traverse::leap(b,j,.8f,6,trench(.8f,2.4f),yes);
        CHECK(run.found && run.running && run.distance>2.4f);
        CHECK(!traverse::leap(b,j,.8f,6,trench(.8f,9.8f),yes).found);
        CHECK(!traverse::leap(b,j,.8f,6,[](float d) { return d>.8f ? 3.f : 0.f; },yes).found);
        CHECK(!traverse::leap(b,j,.8f,6,trench(.8f,2.4f),[](float) { return false; }).found);
        const auto up=traverse::leap(b,j,.8f,1,[](float d) { return d>.5f ? .3f : 0.f; },yes);
        CHECK(up.found && !up.running && std::fabs(up.rise-.3f)<1e-4f);
    }
    // Gullies: fleeing animals leap them.
    {
        auto w=world(1000,gullies(2.f,1.f));
        const auto s=run(w,1800,true);
        show("gullies",s);
        CHECK(s.leaps>20 && s.running>10 && w.stats().leaps>=s.leaps);
    }
    // The same on a heavy planet: lower and shorter leaps, or none.
    {
        auto w=world(3000,gullies(2.f,1.f));
        const auto s=run(w,900,true);
        show("gullies at 3 g",s);
        CHECK(s.climbs>0);
    }
    // Steep hills: climbed slowly, never walked.
    {
        living::Ground g; g.height=[](float x,float z) { return 12.f*std::sin(x*.09f)*std::cos(z*.09f)+40.f; };
        auto w=world(1000,g);
        const auto s=run(w,1500,true);
        show("steep hills",s);
        CHECK(s.climbs>10 && s.leaps*5<s.climbs);
        CHECK(s.fastestClimb<1.6f && s.steepestWalk<.8f);
    }
    // Herds away from the player on hills with steep bands: their paths keep to easier ground, and
    // whoever still stands on a slope too steep to walk is drawn climbing it, not walking.
    {
        living::Ground g; g.height=[](float x,float z) {
            const float d=x+.4f*z, u=d-70.f*std::floor(d/70.f);
            return 40.f+16.f*(std::clamp(u/12.f,0.f,1.f)-std::clamp((u-35.f)/12.f,0.f,1.f));
        };
        const auto steep=[&](float x,float z) {
            return std::hypot(g.height(x+1,z)-g.height(x-1,z),g.height(x,z+1)-g.height(x,z-1))*.5f;
        };
        living::Config cfg;
        cfg.hotM=0; cfg.coolM=1;
        World w(cfg,planet(1000),g,5);
        living::View v; v.y=60; v.lodPx={0,0,0,0};
        std::vector<living::Instance> seen;
        int total=0, onSteep=0, climbing=0, ground=0, bands=0;
        for (int t=0;t<3000;++t) {
            w.step();
            if (t%100) continue;
            w.collect(v,seen);
            for (const auto& i:seen) {
                const float walk=float(w.species()[i.species].terrain.walkPermille)*.001f;
                ++total; onSteep+=steep(i.x,i.z)>walk;
                const float c=std::cos(i.yaw), n=std::sin(i.yaw);
                const float grade=(g.height(i.x+c,i.z+n)-g.height(i.x-c,i.z-n))*.5f;
                if (i.motion==Motion::climb) { ++climbing; CHECK(std::fabs(i.grade)>walk*.7f && i.grade*grade>0); }
                else CHECK(i.motion==Motion::gait && std::fabs(grade)<walk*1.35f);
            }
        }
        for (float x=-200;x<200;x+=5) for (float z=-200;z<200;z+=5) { ++ground; bands+=steep(x,z)>.65f; }
        std::printf("  warm herds: %d of %d on steep ground (%.0f %% of the land), %d climbing\n",onSteep,total,100.*bands/ground,climbing);
        CHECK(total>1000 && climbing>0 && double(onSteep)/total<.6*double(bands)/ground);
        for (const auto& a:w.agents()) CHECK(a.id==0);   // nobody was promoted
    }
    // Turning: no faster than the legs can step round, and slower for the big and on light worlds.
    {
        using traverse::turnLimit;
        CHECK(turnLimit(1000,1000)==1879 && turnLimit(1000,250)>3700 && turnLimit(160,1000)<800);
        auto w=world(1000,gullies(0.1f,0));
        std::map<std::uint64_t,float> yaw;
        float fastest=0;
        for (int t=0;t<900;++t) {
            if (t%200==60) for (int k=0;k<5;++k) w.hazard(float(k*37%90)-45.f,float(k*53%90)-45.f,60.f);
            w.step();
            for (const auto& a:w.agents()) {
                const float rate=traverse::turnRate(w.species()[a.species].terrain,a.scale);
                if (auto it=yaw.find(a.id);it!=yaw.end()) {
                    const float d=std::fabs(std::remainder(a.yaw-it->second,6.2831853f))*30.f;
                    fastest=std::max(fastest,d/rate);
                }
                yaw[a.id]=a.yaw;
            }
        }
        std::printf("  fastest turn: %.2f of the limit\n",fastest);
        CHECK(fastest>.5f && fastest<1.02f);
    }
    // A cliff nobody can climb: herds stay on their side.
    {
        living::Ground g; g.height=[](float x,float) { return 10.f+30.f*std::clamp((x-20.f)/3.f,0.f,1.f); };
        int crossed=0, watched=0;
        for (std::uint64_t seed:{5,6,7,8}) {
            auto w=world(1000,g,seed);
            for (int t=0;t<200;++t) w.step();
            std::map<std::uint64_t,bool> low;
            for (const auto& a:w.agents()) low[a.id]=a.x<20;
            for (int t=0;t<600;++t) {
                if (t%200==0) w.hazard(-20,0,60);   // toward the wall
                w.step();
            }
            for (const auto& a:w.agents()) if (auto it=low.find(a.id);it!=low.end() && it->second) { ++watched; crossed+=a.x>23; }
        }
        std::printf("  cliff: %d of %d crossed\n",crossed,watched);
        CHECK(watched>10 && crossed*10<=watched);
    }
    // Digging: on deep soil, not on rock.
    {
        living::Ground soft; soft.height=[](float,float) { return 5.f; };
        auto w=world(1000,soft); w.setPlayer([]{ living::Player p; p.active=false; return p; }());
        const auto s=run(w,3600,false);
        show("level soil",s);
        CHECK(s.leaps==0 && s.climbs==0);
        w.cull('v',0,0,200,900);     // the plants go: grazers dig for roots
        const auto bare=run(w,3600,false);
        show("grazed bare",bare);
        CHECK(bare.digs>s.digs && bare.digs>5);
        living::Ground rock=soft; rock.soil=[](float,float)->I { return 0; };
        auto r=world(1000,rock); r.setPlayer(w.player()); r.cull('v',0,0,200,900);
        CHECK(run(r,1800,false).digs==0);
    }
    // A snapshot in mid-leap continues bit for bit.
    {
        auto a=world(1000,gullies(2.f,1.f)), b=world(1000,gullies(2.f,1.f));
        a.hazard(0,0,100);
        int t=0;
        for (bool air=false;!air && t<3000;++t) {
            if (t%200==199) a.hazard(float(t%7),float(t%5),100);
            a.step();
            for (const auto& i:a.agents()) air|=i.motion==Motion::jump && i.motionT>1.2f && i.motionT<1.8f;
        }
        CHECK(t<3000 && b.restore(a.snapshot()) && a.digest()==b.digest());
        for (int k=0;k<300;++k) { a.step(); b.step(); }
        CHECK(a.digest()==b.digest());
    }
    std::puts("traverse ok");
    return 0;
} catch (const std::exception& e) { std::fprintf(stderr,"traverse: %s\n",e.what()); return 1; }
