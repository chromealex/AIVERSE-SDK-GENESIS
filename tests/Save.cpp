// Saved games (src/Save.h), both numeric modes: a world with weather, villages and quests is
// saved, a new process builds it again from the save alone and lives on tick for tick; a struct
// changes between versions and the old save still reads; damaged files are refused and leave the
// running world as it was; the saves of older builds in tests/data/saves load and play on.
//
//   save0 <tests/data/saves> <scratch folder>       the checks
//   save0 --write <file>                            a new sample, when the state has changed a lot:
//                                                   add it beside the old ones, never replace those
#include "Kit.h"
#include "Quest.h"
#include "Save.h"
#include "Sync.h"
#include "engine/platform/Plugins.h"
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace aiverse;
using namespace aiverse::genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {
using I=std::int64_t;
using save::Bytes;

// ---------------------------------------------------------------- saved enums are append-only

static_assert(int(living::Tier::hot)==1 && int(living::Order::guard)==2 && int(living::CommandKind::pack)==7);
static_assert(int(living::Act::calm)==0 && int(living::Act::follow)==4 && int(living::Act::dead)==9 && int(living::Act::charge)==12);
static_assert(int(traverse::Motion::gait)==0);
static_assert(int(bodyplan::Niche::grazer)==0 && int(bodyplan::Niche::predator)==1 && int(bodyplan::Niche::flyer)==2 &&
              int(bodyplan::Niche::crawler)==3 && int(bodyplan::Niche::swimmer)==4);
static_assert(int(realm::Change::grazersBack)==6 && int(realm::Cause::recovery)==9 && int(realm::ActionKind::gift)==2);

// ---------------------------------------------------------------- a struct through versions

enum class Mood : std::uint8_t { calm, angry };
struct Beast1 {
    int age=0; float weight=0; std::string name; std::array<int,4> genes{}; bool old=false;
    template<class A> void io(A& a) { a("age",age); a("weight",weight); a("name",name); a("genes",genes); a("old",old); }
};
struct Zoo1 {
    I day=0; std::vector<Beast1> beasts; std::map<std::uint64_t,Beast1> named; std::vector<bool> open; std::vector<std::vector<int>> paths; std::vector<Mood> moods; Beast1 king;
    template<class A> void io(A& a) {
        a("day",day);
        a.list("beasts",beasts,[](A& a,Beast1& b) { b.io(a); });
        a.map("named",named,[](A& a,Beast1& b) { b.io(a); });
        a("open",open); a("paths",paths); a("moods",moods); a("king",king);
    }
};
// Later: reordered, age wider, weight renamed and more precise, genes shorter, `old` gone, `trust` new.
struct Beast2 {
    std::int64_t trust=7; std::string name; double kilos=0; I age=0; std::array<int,2> genes{};
    template<class A> void io(A& a) { a("name",name); a("trust",trust); a("kilos|weight",kilos); a("genes",genes); a("age",age); }
};
struct Zoo2 {
    float day=0; std::vector<Beast2> beasts; std::unordered_map<std::uint64_t,Beast2> named; std::vector<std::vector<int>> paths; Beast2 king; std::vector<int> fresh{1,2};
    template<class A> void io(A& a) {
        a("king",king); a("paths",paths);
        a.map("named",named,[](A& a,Beast2& b) { b.io(a); });
        a.list("beasts",beasts,[](A& a,Beast2& b) { b.io(a); });
        a("fresh",fresh); a("day",day);
    }
};
struct Narrow { std::uint8_t day=0; template<class A> void io(A& a) { a("day",day); } };
struct WrongKind { std::string day; template<class A> void io(A& a) { a("day",day); } };
struct Uneven {
    std::vector<int> v{1,2,3};
    template<class A> void io(A& a) { a.list("v",v,[](A& a,int& x) { a("x",x); if (x==2) a("two",x); }); }
};

void versions() {
    Zoo1 z;
    z.day=300;
    for (int i=0;i<5;++i) {
        Beast1 b; b.age=-i; b.weight=.5f*float(i); b.name=std::string(std::size_t(i),'x'); b.genes={i,i+1,i+2,i+3}; b.old=i%2!=0;
        z.beasts.push_back(b); z.named[std::uint64_t(i)*1000]=b;
        z.open.push_back(i%3==0); z.paths.push_back(std::vector<int>(std::size_t(i),i)); z.moods.push_back(Mood(i%2));
    }
    z.king.name="Leo"; z.king.age=9;
    save::Info info;
    info.game["slot"]="first"; info.world="{}"; info.seed=5;
    save::Writer w(info);
    w.add("zoo",z);
    w.add("number",42);
    const auto bytes=w.finish();

    std::string why;
    auto f=save::File::read(bytes,&why);
    CHECK(f && f->info().game.at("slot")=="first" && f->info().seed==5 && f->info().build==save::build());
    int number=0;
    CHECK(f->get("number",number) && number==42);
    CHECK(!f->get("nothing",number,&why) && number==42);
    // The same version: everything comes back, nothing is missing or lost.
    Zoo1 same;
    CHECK(f->get("zoo",same) && f->missing().empty() && f->lost().empty());
    save::Writer again(info);
    again.add("zoo",same); again.add("number",42);
    CHECK(again.finish()==bytes);

    Zoo2 n;
    CHECK(f->get("zoo",n,&why));
    CHECK(n.day==300 && n.beasts.size()==5 && n.named.size()==5 && n.paths==z.paths && n.fresh.size()==2);
    for (int i=0;i<5;++i) for (const auto* b:{&n.beasts[std::size_t(i)],&n.named.at(std::uint64_t(i)*1000)})
        CHECK(b->age==-i && b->kilos==.5*i && int(b->name.size())==i && b->genes[0]==i && b->genes[1]==i+1 && b->trust==7);
    CHECK(n.king.name=="Leo" && n.king.age==9);
    CHECK(f->missing().size()==4);   // trust in beasts, named and king, and fresh
    CHECK(f->lost().size()==5);      // old three times, open and moods
    // What does not fit is refused, and the value stays.
    Narrow small; small.day=3;
    CHECK(!f->get("zoo",small,&why) && small.day==3 && why.find("day")!=std::string::npos);
    WrongKind wrong;
    CHECK(!f->get("zoo",wrong,&why));
    // A field written for some elements only is a mistake in the code, found when saving.
    bool threw=false;
    try { save::Writer u(info); u.add("u",Uneven{}); u.finish(); } catch (const std::logic_error&) { threw=true; }
    CHECK(threw);

    // Damage: every shorter file and every flipped byte is refused.
    for (std::size_t k=0;k<bytes.size();++k) {
        CHECK(!save::File::read(Bytes(bytes.begin(),bytes.begin()+std::ptrdiff_t(k)),&why) && !why.empty());
        auto b=bytes; b[k]^=std::uint8_t(1+k%255);
        CHECK(!save::File::read(b,&why));
    }
    // With the sum made right again: read or refused, never a crash.
    int read=0;
    for (std::size_t k=28;k<bytes.size();++k) for (int v:{0,1,127,255}) {
        auto b=bytes; b[k]=std::uint8_t(v);
        const auto sum=save::detail::sum(b.data()+28,b.size()-28);
        for (int i=0;i<8;++i) b[std::size_t(20+i)]=std::uint8_t(sum>>(8*i));
        if (auto g=save::File::read(b)) { Zoo1 x; Zoo2 y; g->get("zoo",x); g->get("zoo",y); ++read; }
    }
    std::printf("versions: %zu bytes, %d damaged files with a right sum still had a structure\n",bytes.size(),read);
    auto later=bytes; later[8]=99;
    CHECK(!save::File::read(later,&why) && why.find("update")!=std::string::npos);
}

// ---------------------------------------------------------------- a game

const char* const kRequest=R"({"preset":"earth","creatures":[{"role":"producer"},{"role":"grazer"},{"role":"predator"}]})";

std::string ask(const std::string& args) {
    plugins::Result result;
    plugins::call("genesis","world",args,[&](const auto& r){ result=r; });
    plugins::pump();
    plugins::pump();
    CHECK(result.ok);
    return result.data;
}
living::Ground ground() {
    living::Ground g;
    // Rolling hills by a sea, from exact operations only: the same on every platform.
    g.height=[](float x,float z) {
        const auto wave=[](float v,float period) { const float p=v/period-std::floor(v/period); return p<.5f ? p*4-1 : 3-p*4; };
        return 14.f+9.f*wave(x+.3f*z,460)+6.f*wave(z-.2f*x,330);
    };
    g.sea=2;
    return g;
}
struct Setup {
    living::Config world;
    I densityPermille=1000;
    template<class A> void io(A& a) { a("world",world); a("densityPermille",densityPermille); }
};
struct Game {
    kit::Planet planet;
    std::unique_ptr<living::World> world;
    std::unique_ptr<realm::Realm> realm;
    std::unique_ptr<quest::Quests> quests;
    quest::Play play() { return {*realm,*quests}; }
    // Everything the state stands on, from what a save holds: the reply, the setup and the seed.
    Game(const std::string& reply,const Setup& setup,std::uint64_t seed) {
        std::string why;
        if (!kit::read(reply,planet,&why)) throw std::runtime_error(why);
        world=std::make_unique<living::World>(setup.world,kit::species(planet,setup.densityPermille),ground(),seed);
        std::array<bodyplan::Plan,bodyplan::niches.size()> plans{};
        for (const auto& a:planet.animals) plans[std::size_t(a.plan.niche)]=a.plan;
        realm::Config rc;
        rc.folk.startPeople=40; rc.startVillages=3; rc.historyYears=5;
        realm=std::make_unique<realm::Realm>(*world,weather::climate(planet.env),
            settlement::awaken(plans,planet.env,seed,sapience::Minds::always,sapience::Stage::settler),planet.env,rc,seed);
        quests=std::make_unique<quest::Quests>(*realm,quest::Config{},seed);
    }
    void step(int n) {
        for (int i=0;i<n;++i) {
            // The player walks a long way round, so regions load and unload.
            auto p=world->player();
            const int leg=int(world->tick()/600%4);
            p.vx=leg==0 ? 14.f : leg==2 ? -14.f : 0.f; p.vz=leg==1 ? 14.f : leg==3 ? -14.f : 0.f;
            p.x+=p.vx*living::World::kDt; p.z+=p.vz*living::World::kDt; p.y=world->height(p.x,p.z);
            world->setPlayer(p);
            play().step();
            quests->takeEvents(); realm->takeEvents(); realm->takeWorldEvents();
        }
    }
};
Bytes pack(Game& g,const std::string& reply,const Setup& setup,std::uint64_t seed) {
    save::Info info;
    info.numeric=AIVERSE_NUMERIC_FLOAT; info.world=kRequest; info.reply=reply; info.seed=seed; info.game["name"]="sample";
    save::Writer w(info);
    w.add("setup",setup);
    w.add("play",g.play());
    return w.finish();
}
// The whole way back: build from the save alone, then put the state in.
Game open(save::File& f,Setup& setup) {
    std::string why;
    if (!f.get("setup",setup,&why)) throw std::runtime_error(why);
    Game g(f.info().reply,setup,f.info().seed);
    if (!f.load("play",g.play(),&why)) throw std::runtime_error(why);
    return g;
}
Game sample(std::string& reply,Setup& setup,std::uint64_t seed) {
    reply=ask(kRequest);
    kit::Planet p;
    CHECK(kit::read(reply,p));
    setup.world=kit::config(p);
    setup.world.loadM=200; setup.world.unloadM=250; setup.world.yearS=240; setup.world.crowdM=160;
    Game g(reply,setup,seed);
    for (int i=0;i<200;++i) g.world->step();
    husbandry::Animal a; a.id=0xabc0001;
    for (int i=0;i<int(g.world->species().size());++i) if (g.world->species()[std::size_t(i)].niche==bodyplan::Niche::grazer) a.species=i;
    for (auto& v:a.genes) v=128;
    g.world->adopt(a,3,0);
    // A hunt, so the land the player leaves behind has something to remember.
    for (int k=0;k<60 && g.world->stats().kills<4;++k) {
        for (const auto& x:g.world->agents()) if (x.species==a.species && x.act!=living::Act::follow) {
            auto p=g.world->player(); p.x=x.x+1; p.z=x.z; g.world->setPlayer(p); break;
        }
        living::Command strike; strike.kind=living::CommandKind::strike; strike.reachM=8;
        g.world->command(strike);
        g.step(10);
    }
    g.step(300);
    for (float r:{0.f,150.f,300.f}) g.world->cullCell('g',g.world->player().x+r,g.world->player().z,900);
    g.step(2400);
    // Saved in the middle of things: a fire, a gift and a command under way.
    g.realm->act({realm::ActionKind::burn,0,g.world->player().x+30,g.world->player().z,20});
    g.step(60);
    g.realm->act({realm::ActionKind::gift,0,g.world->player().x,g.world->player().z,20});
    living::Command call; call.kind=living::CommandKind::order; call.order=living::Order::stay;
    g.world->command(call);
    return g;
}

void roundTrip(const std::filesystem::path& dir) {
    std::string reply, why;
    Setup setup;
    auto g=sample(reply,setup,71);
    const auto bytes=pack(g,reply,setup,71);
    CHECK(g.world->stats().unloaded>0 && !g.realm->people().villages().empty());

    std::filesystem::create_directories(dir);
    const auto file=dir/"slot.gsave";
    CHECK(save::store(file,Bytes{1,2,3}) && save::store(file,bytes,&why));   // over an older one
    CHECK(!std::filesystem::exists(dir/"slot.gsave.part"));
    const auto disk=save::fetch(file);
    CHECK(disk && *disk==bytes);
    CHECK(!save::fetch(dir/"none.gsave") && !save::store(dir/"none"/"x.gsave",bytes,&why));

    auto f=save::File::read(*disk,&why);
    CHECK(f && !f->foreign());
    Setup back;
    auto h=open(*f,back);
    CHECK(f->missing().empty() && f->lost().empty());
    CHECK(h.play().digest()==g.play().digest() && h.play().snapshot()==g.play().snapshot());
    CHECK(pack(h,reply,back,71)==bytes);
    std::printf("round trip: %zu bytes (reply %zu), snapshot %zu, tick %lld\n",bytes.size(),reply.size(),g.play().snapshot().size(),(long long)g.world->tick());

    // A refused load leaves the running game as it was.
    auto other=std::make_unique<Game>(reply,setup,72);
    other->step(300);
    const auto before=other->play().snapshot();
    CHECK(!f->load("play",other->play(),&why) && why.find("seed")!=std::string::npos);
    CHECK(other->play().snapshot()==before);
    auto wide=setup;
    wide.world.regionM=96;
    other=std::make_unique<Game>(reply,wide,71);
    CHECK(!f->load("play",other->play(),&why) && why.find("size")!=std::string::npos);

    g.step(900); h.step(900);
    CHECK(h.play().digest()==g.play().digest());
}

// ---------------------------------------------------------------- saves of older builds

void older(const std::filesystem::path& dir) {
    int n=0;
    std::vector<std::filesystem::path> files;
    for (const auto& e:std::filesystem::directory_iterator(dir)) if (e.path().extension()==".gsave") files.push_back(e.path());
    std::sort(files.begin(),files.end());
    for (const auto& p:files) {
        const auto name=p.filename().string();
        std::string why;
        const auto b=save::fetch(p);
        auto f=b ? save::File::read(*b,&why) : std::nullopt;
        if (!f) throw std::runtime_error(name+": "+why);
        Setup setup;
        auto g=open(*f,setup);
        // A field of an old save that nobody reads any more is progress a player loses. Give the new
        // field the old name as well ("new|old"), or list the field here with the reason.
        for (const auto& x:f->lost()) std::printf("  %s: %s is no longer read\n",name.c_str(),x.c_str());
        CHECK(f->lost().empty());
        const auto t=g.world->tick();
        CHECK(t>0 && !g.world->agents().empty() && g.world->stats().tamed+I(g.world->species().size())>0);
        g.step(900);
        CHECK(g.world->tick()==t+900);
        std::printf("older: %s of build %s, %zu bytes, %zu new fields, plays on from tick %lld\n",name.c_str(),f->info().build.c_str(),b->size(),f->missing().size(),(long long)t);
        ++n;
    }
    CHECK(n>0);
}

// ---------------------------------------------------------------- builds

void oldBuilds() {
    CHECK(save::stamped());   // this repository's CMake stamps what it builds
    CHECK(save::build().rfind(api::sdkVersion,0)==0);
    sync::Ticket t;
    t.numeric=AIVERSE_NUMERIC_FLOAT;
    CHECK(sync::accept(t,AIVERSE_NUMERIC_FLOAT).empty());
    t.version=std::string(api::sdkVersion)+"+000000000000";   // the same SDK version, other sources
    CHECK(!sync::accept(t,AIVERSE_NUMERIC_FLOAT).empty());
    std::printf("build %s\n",save::build().c_str());
}
} // namespace

int main(int argc,char** argv) {
    try {
        CHECK(argc==3);
        if (std::string(argv[1])=="--write") {
            std::string reply;
            Setup setup;
            auto g=sample(reply,setup,71);
            CHECK(save::store(argv[2],pack(g,reply,setup,71)));
            return 0;
        }
        oldBuilds();
        versions();
        roundTrip(argv[2]);
        older(argv[1]);
    } catch (const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
    return 0;
}
