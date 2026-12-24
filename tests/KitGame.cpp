// The kit's game (src/KitGame.h), headless, both numeric modes, on the land of templates/planet-game:
// a planet's reply is enough for weather, fire, a village the player can reach, quests, taming and
// riding; the same deeds give the same game; a snapshot restores to the same future; what a planet
// cannot give (a rider on a deer, a people on a barren world) is said, not silently ignored.
// Digests go to the parity file.
#include "KitGame.h"
#include "Save.h"
#include "engine/platform/Plugins.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>

using namespace aiverse;
namespace save=aiverse::genesis::save;
namespace kit=aiverse::genesis::kit;
namespace living=aiverse::genesis::living;
namespace realm=aiverse::genesis::realm;
namespace quest=aiverse::genesis::quest;
namespace weather=aiverse::genesis::weather;
namespace genesis=aiverse::genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {
using I=std::int64_t;
constexpr float kHalf=170;

kit::Planet planet(const std::string& request) {
    plugins::Result reply;
    bool done=false;
    plugins::call("genesis","world",request+",\"schema\":"+std::to_string(kit::kSchema)+"}",[&](const plugins::Result& r) { reply=r; done=true; });
    for (int i=0;i<200 && !done;++i) plugins::pump();
    CHECK(done && reply.ok);
    kit::Planet p;
    std::string why;
    CHECK(kit::read(reply.data,p,&why));
    return p;
}

// The template's rolling ground with a lake, in libm-free math (the same in every mode and on every OS).
living::Ground ground() {
    living::Ground g;
    g.height=[](float x,float z) {
        namespace m=aiverse::genesis::dmath;
        const float r=m::hypot(x,z), dip=1-std::min(r/110.f,1.f);
        return 2.2f*m::sin(x*.031f)*m::cos(z*.027f)+1.4f*m::sin((x+z)*.053f)-4.5f*dip*dip+1.2f;
    };
    g.sea=0;
    return g;
}
kit::GameOptions options(std::uint64_t seed=7) {
    kit::GameOptions o;
    o.seed=seed;
    o.world.worldM=kHalf;
    return o;
}

struct Play {
    kit::Game game;
    living::Player you;
    std::map<kit::Topic,int> heard;
    std::string last;
    bool print=false;
    explicit Play(const kit::Planet& p,kit::GameOptions o=options()) : game(p,ground(),std::move(o)) { to(60,-20); }
    void to(float x,float z) { you.x=x; you.z=z; you.y=game.world().height(x,z); }
    void step(int n=1) {
        for (int i=0;i<n;++i) {
            game.step(you);
            for (const auto& x:game.notices(game.take())) {
                ++heard[x.topic]; last=x.text;
                if (print) std::printf("    %s\n",x.text.c_str());
            }
        }
    }
    // Feed one calm animal of a species until it follows, the way a player does: crouched beside it.
    bool tame(int species) {
        const auto before=game.world().companions().size();
        std::uint64_t mine=0;
        for (int k=0;k<900 && game.world().companions().size()==before;++k) {
            const living::Instance* best=nullptr;
            const auto agents=game.world().agents();
            for (const auto& a:agents) if (a.species==species && a.act!=living::Act::flee && (a.id==mine || !best)) best=&a;
            if (!best) { step(30); continue; }
            mine=best->id;
            to(best->x+1.4f,best->z);
            you.crouch=true;
            game.act(kit::Deed::feed);
            step(10);
        }
        you.crouch=false;
        return game.world().companions().size()>before;
    }
};

void line(std::string& out,const char* what,const Play& p) {
    char s[160];
    std::snprintf(s,sizeof s,"%s digest=%016llx\n",what,(unsigned long long)p.game.digest());
    out+=s;
}

void about(const Play& p) {
    const auto& g=p.game;
    float d=0;
    const auto* v=g.village(60,-20,&d);
    std::printf("  %s: %s, %s, people %s, village %.0f m away, territory %lld m\n",g.planet().name.c_str(),g.biomeName(),
                weather::describe(g.sky()).c_str(),g.people() ? "yes" : g.realm().people().mind().reason.c_str(),v ? double(d) : -1.,
                (long long)(g.realm().people().territoryMm()/1000));
    for (std::size_t i=0;i<g.planet().animals.size();++i) {
        const auto r=g.ride(int(i));
        std::printf("    %s %.1f kg: tame %d ride %d %.1f m/s, bears %.1f kg\n",g.planet().animals[i].niche(),double(g.planet().animals[i].plan.massMg)*1e-6,
                    int(r.tameable),int(r.rideable),double(r.topMS),double(r.comfortKg));
    }
}

// A people beside the player, a storm, a fire: what a planet with life gives without any setting.
void earth(std::string& out) {
    const auto p=planet(R"({"preset":"earth","seed":7)");
    Play a(p);
    a.step(90);
    about(a);
    float away=0;
    const auto* v=a.game.village(a.you.x,a.you.z,&away);
    CHECK(a.game.people() && v && away>30 && away<kHalf && v->count(genesis::settlement::Build::hut)>0);
    CHECK(std::abs(v->xMm)<I(kHalf*1000) && std::abs(v->zMm)<I(kHalf*1000));
    CHECK(a.game.quests() && !a.game.quests()->journal().empty() && a.heard[kit::Topic::journal]>0 && a.heard[kit::Topic::task]>0);
    line(out,"earth",a);

    // The village hears a gift; a gift in the wild is refused with a reason.
    a.game.act(kit::Deed::gift); a.step();
    CHECK(a.heard[kit::Topic::hint]==1);
    const I trust=v->trust;
    a.to(float(v->xMm)*.001f+3,float(v->zMm)*.001f);
    a.step();
    a.game.act(kit::Deed::gift); a.step(2);
    CHECK(a.game.village(a.you.x,a.you.z)->trust>trust);

    // Ride: nothing tame yet, then a tame deer that is too light for a person.
    a.game.act(kit::Deed::ride); a.step();
    CHECK(a.heard[kit::Topic::hint]==2 && !a.game.riding());
    CHECK(a.game.ride(0).tameable && !a.game.ride(0).rideable);
    CHECK(a.tame(0));
    a.game.act(kit::Deed::ride); a.step(2);
    CHECK(!a.game.riding() && a.last.find("cannot carry you")!=std::string::npos);
    line(out,"tame",a);

    // Fire: a dry clear day, the player's match, smoke until it is out.
    Play f(p);
    CHECK(f.game.realm().forecast(weather::Sky::clear));
    f.step(60);
    f.to(100,60);
    for (int k=0;k<20 && !f.heard[kit::Topic::fire];++k) { f.you.vx=1; f.game.act(kit::Deed::burn); f.step(30); f.you.x+=4; }
    CHECK(f.heard[kit::Topic::fire]>0);
    line(out,"fire",f);

    // A storm: it says so, and lightning reaches the renderer.
    Play s(p);
    CHECK(s.game.realm().forecast(weather::Sky::storm));
    int strikes=0;
    for (int k=0;k<30*90 && !strikes;++k) {
        s.game.step(s.you);
        for (const auto& e:s.game.take().realm) strikes+=e.kind==realm::EventKind::strike;
    }
    CHECK(s.game.sky().sky==weather::Sky::storm && strikes>0);
    line(out,"storm",s);

    // Switched off: a plain living world with a journal.
    auto o=options();
    o.weather=o.fire=o.people=o.quests=false;
    Play bare(p,o);
    bare.step(60);
    CHECK(!bare.game.people() && !bare.game.quests() && !bare.game.village(0,0) && bare.game.world().stats().animals>50);
}

// A light rider on the six-legged grazer of a heavy, hot world.
void ride(std::string& out) {
    Play a(planet(R"({"preset":"earth","gravityMilliG":1700,"temperatureC":31,"oxygenPermille":250,"oceanPermille":500,"seed":7)"));
    a.you.massKg=60;
    a.step(90);
    about(a);
    int mount=-1;
    for (std::size_t i=0;i<a.game.planet().animals.size();++i) if (mount<0 && a.game.ride(int(i)).rideable) mount=int(i);
    CHECK(mount>=0 && a.tame(mount));
    a.game.act(kit::Deed::ride); a.step(2);
    CHECK(a.game.riding() && a.game.topSpeed()>4 && a.game.saddle()>.5f);
    std::printf("  riding at up to %.1f m/s, %.2f m up\n",double(a.game.topSpeed()),double(a.game.saddle()));
    // It goes where the player goes, and a gallop outruns a person.
    for (int k=0;k<60;++k) { a.you.vx=a.game.topSpeed(); a.to(a.you.x+a.you.vx*living::World::kDt*(a.you.x>0 ? -1.f : 1.f),a.you.z); a.step(); }
    const auto c=a.game.world().companions().front();
    CHECK(std::hypot(c.x-a.you.x,c.z-a.you.z)<2);

    // The saved game goes on as the first one does.
    const auto saved=a.game.snapshot();
    Play b(planet(R"({"preset":"earth","gravityMilliG":1700,"temperatureC":31,"oxygenPermille":250,"oceanPermille":500,"seed":7)"));
    CHECK(b.game.restore(saved) && b.game.digest()==a.game.digest() && b.game.riding()==a.game.riding());
    CHECK(b.game.player().massKg==60 && b.game.player().x==a.game.player().x);
    b.you=a.you;
    a.step(300); b.step(300);
    CHECK(a.game.digest()==b.game.digest());
    CHECK(!b.game.restore(genesis::snap::Bytes(saved.begin(),saved.begin()+std::ptrdiff_t(saved.size()/2))));
    // So does one from a file (Save.h), built from the options in it.
    save::Writer w(save::Info{});
    w.add("setup",a.game.options()); w.add("game",a.game);
    const auto bytes=w.finish();
    std::string why;
    auto file=save::File::read(bytes,&why);
    kit::GameOptions options;
    CHECK(file && file->get("setup",options,&why) && options.seed==a.game.options().seed && options.world.worldM==a.game.options().world.worldM);
    Play c2(a.game.planet(),options);
    const bool loaded=file->load("game",c2.game,&why);
    if (!loaded) std::printf("load: %s\n",why.c_str());
    CHECK(loaded && file->missing().empty() && file->lost().empty());
    CHECK(c2.game.snapshot()==a.game.snapshot());
    c2.you=a.you;
    a.step(60); c2.step(60);
    CHECK(a.game.digest()==c2.game.digest());
    a.game.act(kit::Deed::ride); a.step(2);
    CHECK(!a.game.riding() && a.game.saddle()==0);
    line(out,"ride",a);
}

// The player's health: a village set on fire strikes back, a fall is told once and heals.
void danger(std::string& out) {
    Play a(planet(R"({"preset":"earth","seed":7)"));
    a.step(60);
    const auto* v=a.game.village(a.you.x,a.you.z);
    CHECK(v);
    a.to(float(v->xMm)*.001f+3,float(v->zMm)*.001f);
    a.step();
    for (int k=0;k<4;++k) { a.game.act(kit::Deed::burn); a.step(); }
    CHECK(a.game.village(a.you.x,a.you.z)->trust<=-400);
    float lowest=1000;
    bool fell=false;
    for (int k=0;k<30*120 && !fell;++k) { a.game.step(a.you); lowest=std::min(lowest,a.game.player().health); fell=a.game.take().fell; }
    std::printf("  a hostile village: health down to %.0f, fell %d\n",double(lowest),int(fell));
    CHECK(lowest<990);
    CHECK(!fell || a.game.player().health==1000);
    line(out,"danger",a);
}

// A world with plants only: no animals to people it, and the game still runs its weather.
void empty(std::string& out) {
    Play a(planet(R"({"planet":"kepler-442b","seed":7)"));
    a.step(90);
    about(a);
    CHECK(a.game.planet().animals.empty() && !a.game.people() && !a.game.village(0,0));
    a.game.act(kit::Deed::feed); a.game.act(kit::Deed::ride); a.game.act(kit::Deed::plant); a.step(30);
    line(out,"empty",a);
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string out;
        plugins::configureGame(R"({"plugins":{"genesis":{}}})");
        earth(out);
        ride(out);
        danger(out);
        empty(out);
        // The same planet, seed and deeds: the same game.
        std::string again;
        ride(again);
        CHECK(out.find(again)!=std::string::npos);
        std::printf("%s",out.c_str());
        if (argc>1) { std::ofstream f(argv[1]); f<<out; }
        std::printf("kit game ok\n");
        return 0;
    } catch (const std::exception& e) {
        std::fprintf(stderr,"kit game failed: %s\n",e.what());
        return 1;
    }
}
