#pragma once
// GENESIS, what a town needs beyond houses, and why: where all meet, where strangers come to trust one another, who judges, who takes the part of the store that is the ruler's, whom they wall themselves off from,
// and who lives apart from whom. No list of buildings is written here: every place answers a cost that grows with the number of those who do not know one another. docs/civic.md
//
//   civic::Town t; t.heads=12000; t.knows=149; t.house=5; t.hand=2.5; t.idle=.64; t.words=true; ...;      or civic::town(who,ground,side,heads)
//   for (const auto& p:civic::places(t)) ...      p.what, p.per: heads to one of them, p.times a year, p.hours each, p.share: of the heads who come at a time, p.m2 for each who comes, p.near, p.why
//   const auto r=civic::raids(t,row);  r.year, r.why      const auto a=civic::apart(t);  a.kin, a.faith, a.rich: 0..1
//
//   meeting   what is done in common (walls, water, order) goes wrong while nobody has agreed on it; to meet costs hours. So often that one more meeting costs as much as it mends.
//   rites     strangers cheat one another; who has shown before those who know his face what he holds to is trusted by all who hold to it, for a while. A congregation is as large as it can be while everybody who comes knows the others.
//   judge     kin make peace among those they know; between strangers somebody else has to. A house of its own once it is full half of the days.
//   store     a ruler lives off what he can see in barns (Among.h); his part has to lie somewhere, and be guarded.
//   apart     where the judge cannot reach, kin live together to be safe; who can take more than bread from others has more, no more than there is above bread.
// No dice, no engine, no files. Marked GIVEN: docs/given.md.
#include "Among.h"
#include <vector>

namespace aiverse::genesis::civic {
struct Said { const char *ru, *en; };
enum class What : std::uint8_t { Meet, Rite, Feast, Court, Store, Seat, Market }; inline constexpr int kWhats=7;
enum class Near : std::uint8_t { Middle, Market, Homes, Hall, Edge }; 
/// knows, hearsM: Society.h; house: heads of one; hand, idle: as in Strife.h; stored: 0..1, how much of the year is lived out of barns; landHeads, landKm2: whom the town's ruler rules; lives: years; rules: whether it is ruled from here, else only what lies around it is.
struct Town { double heads=1000, knows=149, house=5, hearsM=150, bodyM2=.6, hand=2, idle=.5, stored=1, landHeads=1e5, landKm2=1e4, lives=60, fightM=.25; bool words=true, home=true, rules=true; };
struct Place { What what=What::Meet; double per=1e4, times=1, hours=1, share=1, m2=1; Near near=Near::Middle; bool own=true; Said name{"",""}, why{"",""}; double areaM2() const { return m2*per*share; } };      // m2: for each who is there at a time; own: false: there is one, but it needs no house of its own yet and sits where `near` says

// GIVEN(civic): 3000 hours of work in a year; a tenth of the free ones go to what is common, as Among.h has it for a ruler; while nobody has agreed on it half of that is lost; what has been vowed is believed for a month; of what strangers deal a sixteenth is lost where nobody trusts;
// one quarrel in a year for twenty heads that a stranger has to hear to its end, three hours each: in the towns of England about 1600 there were 2.6 suits a household (Muldrew 1996), and of ten one is taken to be heard out; to come together costs half an hour of getting there and waiting.
inline constexpr double kHours=3000, kCommon=.1, kMuddled=.5, kVow=12, kCheated=1./16, kCases=1./20, kCase=3, kAway=.5, kDay=8, kCart=30;
/// Share of the town whom one of them does not know.
inline double strangers(const Town& t) { return std::max(0.,1-t.knows/std::max(t.heads,1.)); }
/// How far a judge's word holds in the town: men who see to it against the grown men of a kindred.
inline double law(const Town& t) { const double men=t.landHeads*t.idle*.003*(t.words ? 1 : std::min(1.,t.stored)/3); return std::min(1.,men*std::min(1.,.2+t.heads/std::max(t.landHeads,1.))/(t.knows*t.fightM)); }
/// So many times a year is best when each costs `each` hours and what goes wrong between two of them falls with their number: lost/times.
inline double often(double lost, double each) { return std::sqrt(std::max(lost,0.)/std::max(each,1e-6)); }

inline std::vector<Place> places(const Town& t) {
    std::vector<Place> o; const double far=strangers(t), free=kHours*t.idle, hears=3.1416*t.hearsM*t.hearsM/std::max(t.bodyM2,.05)*.5 /* half a circle before the speaker, at half of what the voice reaches */ *.25;
    if (t.heads<t.house*3) return o;
    {   // One of every house comes. More than can hear a speaker cannot agree on anything, then each quarter sends somebody.
        Place p; p.what=What::Meet; const double each=1.5+kAway; p.hours=1.5; p.times=often(free*kCommon*kMuddled*t.house,each); p.share=1/t.house; p.per=std::min(t.heads,std::max(t.house*3,hears*t.house)); p.m2=t.bodyM2; p.near=Near::Middle; p.own=t.heads>t.knows; p.name={"место схода","a place to meet"}; p.why={"общие работы портятся, пока о них не договорились; больше людей, чем слышат говорящего, вместе решать не могут","common work goes wrong until it is agreed on; more than can hear a speaker cannot decide together"}; o.push_back(p); }
    if (far>0) {
        const double lost=free*far*kCheated;      // hours a head
        Place p; p.what=What::Rite; p.hours=1; p.times=std::min(365.,often(lost*kVow*.5,p.hours+kAway)); p.share=.6; p.per=std::min(t.heads,t.knows/p.share); p.m2=t.bodyM2; p.near=Near::Homes; p.name={"обрядовое место квартала","a house of rites for the quarter"}; p.why={"чужому верят, если он при знакомых показал, чего держится; в общине столько, сколько пришедших ещё знают друг друга","a stranger is trusted once he has shown before those who know him what he holds to; as many as still know one another"}; o.push_back(p);
        if (t.heads>2*p.per) { Place f=p; f.what=What::Feast; f.hours=6; f.times=often(lost*.5,f.hours+kAway); f.share=.5; f.per=t.heads; f.near=Near::Middle; f.name={"главный обряд города","the great rite of the town"}; f.why={"общины одного города тоже чужие друг другу","the congregations of one town are strangers to one another too"}; o.push_back(f); }
        const double cases=t.heads*far*kCases, days=cases*kCase/kDay; if (law(t)>.3) { Place c; c.what=What::Court; const double holds=250/std::max(far*kCases*kCase/kDay,1e-9); c.per=std::min(t.heads,holds); c.times=far*kCases; c.hours=kCase; c.share=12/std::max(c.per,12.); c.m2=5; c.own=days>125; c.near=t.idle*far>.3 ? Near::Market : Near::Hall; c.name={"суд","a court"}; c.why={"между чужими некому мирить, а кто-то должен; ссорятся там, где меняются","nobody makes peace between strangers unless it is his work; they quarrel where they deal"}; o.push_back(c); } }
    // Grain is not carted farther than thirty kilometres: what is taken beyond that lies in other towns.
    const double around=std::min(t.landHeads,std::max(t.heads,t.landHeads/std::max(t.landKm2,1.)*3.1416*kCart*kCart)), rules=t.home ? (t.words ? 1 : std::min(1.,t.stored)) : 0; if (rules>.1 && t.landHeads>t.knows*t.knows*.05) {
        Place s; s.what=What::Store; s.per=t.heads; s.times=t.stored>.1 ? 12 : 0; s.hours=1; s.share=.02; s.m2=around*kCommon*300*t.stored/600/2/std::max(.02*t.heads,1.); s.near=Near::Hall; s.name={"казна и амбар правителя","the ruler's barn and treasury"}; s.why={"правитель живёт долей от запаса; она где-то лежит, и её стерегут","a ruler lives off a part of the store; it lies somewhere and is guarded"}; if (t.stored>.1) o.push_back(s);
        const double men=(t.rules ? t.landHeads : around)*t.idle*.003*rules; Place g; g.what=What::Seat; g.per=t.heads; g.times=365; g.hours=kDay; g.share=men*.2/std::max(t.heads,1.); g.m2=12; g.own=men*.2>t.house*2; g.near=Near::Hall; g.name={"двор власти","the seat of power"}; g.why={"те, кто следит за порядком, живут у казны, из которой их кормят","those who keep order live by the barn that feeds them"}; o.push_back(g); }
    return o;
}
/// How often such a town is raided, by what a village of that land suffers: robbers who dare a village do not dare a town. siege: the chance in a year that it is burnt in a war between lands.
struct Raids { double year=0, siege=0; Said why{"",""}; };
inline Raids raids(const Town& t, const among::Got& g, double dt=5, double village=100) {
    const double band=std::max(g.band,1.), dares=strife::wins(band,t.heads*t.fightM)/std::max(strife::wins(band,village*t.fightM),1e-9); static constexpr std::array<Said,4> k{{{"никто не грабит","nobody robs"},{"за едой и скотом","for food and beasts"},{"за вещами","for goods"},{"за людьми","for people"}}}; return {g.raids*std::min(dares,1.),g.burnt/std::max(dt,1e-9),k[std::size_t(g.raids>0 ? g.what : 0)]};
}
/// The same from a year of a history (Decline.h, Tale::met.rows): the middle of all lands.
inline Raids raids(const Town& t, const among::Row& r, double village=100) { among::Got g; g.raids=r.village; g.band=r.band; g.what=r.what; g.burnt=r.burnt; return raids(t,g,1,village); }
/// 0: they live as it comes, 1: nobody lives among the others. kin: for safety where no judge reaches; faith: with those who hold to the same, for help and trust where strangers are many; rich: how unlike what they have is (Gini), three quarters of the most there can be above bread (Milanovic, Lindert and Williamson 2011).
struct Apart { double kin=0, faith=0, rich=0; };
inline Apart apart(const Town& t) { const double l=law(t), far=strangers(t); return {far*(1-l),far*(.5+.5*(1-l))*.5,.75*(1-1/std::max(t.hand,1.))*(t.home ? 1 : .5)}; }
inline Town town(const society::Body& b, const among::Side& s, double heads, double km2, double leanDays, bool home=true, double house=5) { Town t; t.heads=heads; t.knows=b.knows; t.hearsM=b.hearsM; t.house=house; t.bodyM2=.6*barter::pow(b.kg/65,2./3); t.hand=s.hand; t.idle=s.idle; t.stored=std::min(1.,leanDays/120); t.landHeads=s.people; t.landKm2=km2; t.lives=b.lives; t.words=s.words; t.home=home; return t; }
} // namespace aiverse::genesis::civic
