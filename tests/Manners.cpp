// How the peoples of many planets behave near by (src/SignalsOf.h, src/MoodPoses.h): nobody shows a feeling with what they have not got or what their kin cannot take in,
// and the clips of every body are whole and keep it over the ground.
#include "../src/Bestiary.h"
#include <cstdio>
#include <map>
#include <set>
#include <string>
using namespace aiverse::genesis; using namespace aiverse::genesis::manners; using P=Part;
static int failed=0;
#define CHECK(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); ++failed; } } while (0)
static const char* kSaid[]{"stance","face","ears","crest","ruff","colour","light","arms","weapon","tail","wings","feelers","voice","scent","touch","current"};
static const char* kLooks[]{"ahead","aside","sway","stalks","round","listen","nose"};
static const char* kMeets[]{"show","sniff","touch","call","beside"};
static const char* kRests[]{"sat","curled","spread","watch"};
struct Tally { std::map<std::string,int> anger, fear, greet, play, meet, gaze, rest; int n=0, face=0; void add(const Manner& m) { ++n; face+=m.face>.4; ++greet[kSaid[int(m.first[0])]]; ++anger[kSaid[int(m.first[1])]]; ++fear[kSaid[int(m.first[2])]]; ++play[kSaid[int(m.first[3])]]; ++meet[kMeets[int(m.meet)]]; ++gaze[kLooks[int(m.gaze)]]; ++rest[kRests[int(m.repose)]]; }
    void say(const char* who) const { std::printf("%s: %d, a face that moves %d\n",who,n,face); for (const auto& [t,q]:{std::pair{"greet by",&greet},{"anger by",&anger},{"fear by",&fear},{"play by",&play},{"meet",&meet},{"look",&gaze},{"rest",&rest}}) { std::printf("  %-9s",t); for (const auto& [k,v]:*q) std::printf(" %s %d",k.c_str(),v); std::printf("\n"); } } };
int main() {
    std::uint64_t x=77; const auto roll=[&](double a, double b) { x+=0x9e3779b97f4a7c15ull; std::uint64_t z=x; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; };
    Tally like, unlike, kin; int bodies=0; const auto sane=[&](const Manner& m, const signals::Body& b) {
        CHECK(m.known && m.face>=0 && m.face<=1 && m.shy>=0 && m.shy<=1 && m.meetM>.2*b.tall && m.meetM<6*b.tall && m.roomM>m.meetM); const auto uses=[&](P p) { for (int k=0;k<kMoods;++k) if (m.use(Mood(k),p)>0) return true; return false; };
        if (!b.eyes) for (P p:{P::Face,P::Ears,P::Crest,P::Ruff,P::Colour,P::Light,P::Tail,P::Wings}) CHECK(!uses(p)); if (!b.warm || !b.soft) CHECK(!uses(P::Face) && m.face==0); if (b.crest<=0) CHECK(!uses(P::Crest)); if (b.ruff<=0) CHECK(!uses(P::Ruff)); if (b.ears<=0) CHECK(!uses(P::Ears)); if (b.arms<=0) CHECK(!uses(P::Arms) && m.strike!=Strike::Arms); if (b.paint<=0) CHECK(!uses(P::Colour)); if (b.field<=0) CHECK(!uses(P::Current)); if (!b.voice) CHECK(!uses(P::Voice)); CHECK((m.gaze==Gaze::Listen || m.gaze==Gaze::Nose)==(b.eyes==0)); };
    const auto clips=[&](const creature::Genome& g, bool one) {
        const auto b=creature::make(g,false); ++bodies; const double H=g.trunk; std::set<std::string> have; for (const auto& c:b.clips) { CHECK(have.insert(c.name).second); CHECK(c.turns.size()==b.bones.size() && c.root.size()==std::size_t(creature::kKeys)); for (const auto& t:c.turns) for (const auto& q:t) CHECK(std::fabs(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w-1)<1e-6); for (const auto& r:c.root) CHECK(std::fabs(r.x)+std::fabs(r.y)+std::fabs(r.z)<2*H); for (double z:c.size) CHECK(z>0 && z<2); } if (one) for (const char* n:{"Greet","Threat","Fear","Play","Rest"}) CHECK(have.count(n));
        // Nothing sinks into the ground, and what moves joins up at the end.
        for (const auto& c:b.clips) { if (c.name!="Greet" && c.name!="Threat" && c.name!="Fear" && c.name!="Play" && c.name!="Rest") continue; double low=1e9, leap=0; for (int k=0;k<creature::kKeys;k+=4) { std::vector<creature::V> at(b.bones.size()); std::vector<creature::Q> q(b.bones.size()); for (std::size_t i=0;i<b.bones.size();++i) { const int p=b.bones[i].parent; const auto own=c.turns[i][std::size_t(k)]; if (p<0) { at[i]=b.bones[i].at+(i ? creature::V{} : c.root[std::size_t(k)]); q[i]=own; } else { at[i]=at[std::size_t(p)]+creature::hominid::Maker::turned(b.bones[i].at-b.bones[std::size_t(p)].at,q[std::size_t(p)]); q[i]=q[std::size_t(p)]*own; } if (i && b.bones[i].name.rfind("tool",0)!=0) low=std::min(low,at[i].y/H); } } for (const auto& t:c.turns) for (int k=0;k<creature::kKeys;++k) { const auto &a=t[std::size_t(k)], &e=t[std::size_t((k+1)%creature::kKeys)]; leap=std::max(leap,2*std::acos(std::min(1.,std::fabs(a.x*e.x+a.y*e.y+a.z*e.z+a.w*e.w)))); }
            if (low<-.05 || leap>1.2) { std::printf("%s of %llu (kind %d, sort %d): lowest joint %.3f of the height, largest turn between two keys %.2f\n",c.name.c_str(),static_cast<unsigned long long>(g.seed),g.face.kin,g.face.form.armKind,low,leap); ++failed; } } };
    minds::Forebear walker; walker.kind=minds::Forebear::walker; walker.legs=2;
    for (int i=0;i<700;++i) {
        bestiary::Input in; auto& e=in.planet.env; const double bar=std::exp(roll(std::log(.4),std::log(6.))), g=std::exp(roll(std::log(.25),std::log(2.6))), T=roll(-12,46); e.gravity_mg=std::llround(g*1000); e.temperature_C=std::llround(T); e.pressure_Pa=std::llround(bar*1e5); e.oxygen_permille=std::llround(std::clamp(roll(.12,.4)/bar*1000,40.,600.)); e.light_permille=std::llround(std::exp(roll(std::log(80.),std::log(1800.)))); e.ocean_permille=std::llround(roll(0,1000)); e.rain_mm=std::llround(roll(80,2600)); e.carbon_ppm=400; in.planet.dayHours=roll(9,60); in.planet.nightPermille=std::llround(roll(30,2500)); in.airKg=1.2*bar; in.starK=roll(3000,6800); in.ageGyr=6; in.seed=std::uint64_t(i+1)*104729; in.who="test"; in.strange=true;
        const auto at=upright::ground(in.planet,in.airKg); const auto seed=own::seed(in.seed,in.who); const auto u=upright::look(in.planet,seed,in.starK,in.ageGyr,in.airKg); const auto m=minds::look(in.planet,seed,in.starK,in.ageGyr,in.airKg,i%2 ? std::vector<minds::Forebear>(4,walker) : std::vector<minds::Forebear>{},in.world);
        if (u.present) { const auto b=signals::bodyOf(u,at); const auto q=signals::manner(b); sane(q,b); like.add(q); if (i%35==0) clips(bestiary::uprightOf(in,u,creature::hominid::Man+i/35%4).genome,true); }
        if (m.present) { const auto b=signals::bodyOf(m,at); const auto q=signals::manner(b); sane(q,b); unlike.add(q); if (i%14==0) clips(bestiary::strangeOf(in,m,u,creature::hominid::Man).genome,m.swarm<=1 && m.wits==minds::Wits::one); }
        const auto t=kindred::look(in.planet,seed,in.starK,in.ageGyr); if (t.present) { const bool bird=t.gravity<.45, fur=!bird && (e.rain_mm<600 || t.warmC<8); const auto b=signals::bodyOf(t,fur,bird,at); const auto q=signals::manner(b); sane(q,b); kin.add(q); if (i%70==0) clips(bestiary::kindredOf(in,t,creature::hominid::Man).genome,true); }
    }
    like.say("stand as we do"); unlike.say("nothing like us"); kin.say("kin"); CHECK(like.n>200 && unlike.n>200 && unlike.meet.size()>=3 && unlike.anger.size()>=4 && like.face>0 && unlike.gaze.size()>=4);
    std::printf("manners: %d bodies made, %d faults\n",bodies,failed); return failed!=0;
}
