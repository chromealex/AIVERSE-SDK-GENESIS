// What the years take from a people (src/Decline.h) and how lore outlives those who have it (src/Lore.h). `decline Earth` tells the life of one.
#include "../src/Decline.h"
#include "Known.h"
#include "Peoples.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>
using namespace aiverse::genesis; using weigh::Skill; using weigh::Stuff;
namespace {
struct Told { choice::Story story; decline::Tale tale; };
Told tell(const peoples::People& p, double to, const decline::Trial& t={}, std::uint64_t other=0) { Told o; o.story=choice::live(decline::with(phenomena::with(p.home,p.seed),p.seed+other,&o.tale,t),-10000,to); return o; }
int count(const decline::Tale& t, decline::What w) { int n=0; for (const auto& e:t.events) n+=e.what==w; return n; }
double first(const decline::Tale& t, decline::What w) { for (const auto& e:t.events) if (e.what==w) return e.year; return 1e9; }
void print(const char* name, const Told& t) {
    std::printf("== %s: off the planet %.0f, marks %.0f, words %.0f, towns fell %d, forgotten %d, died of hunger %.2g\n",name,choice::upYear(t.story),first(t.tale,decline::What::Marks),first(t.tale,decline::What::Words),count(t.tale,decline::What::Fell),count(t.tale,decline::What::Lost),t.tale.hunger);
}
}
int main(int argc, char** argv) {
    const auto all=peoples::all(); int bad=0; const auto need=[&](bool ok, const char* who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who,what); } };
    if (argc>1) { for (const auto& p:all) if (!std::strcmp(argv[1],p.name)) { const auto t=tell(p,3000); print(p.name,t); for (const auto& e:t.tale.events) { std::printf("%7.0f  земля %2d  %s",e.year,e.land,decline::kWhatSaid[std::size_t(e.what)].ru); if (e.what==decline::What::Fell) std::printf(": %s; до того %s",decline::kWhySaid[std::size_t(e.why)].ru,decline::kWhySaid[std::size_t(e.worn)].ru); if (e.what==decline::What::Lost) std::printf(": %s, %.1f ступени",weigh::kSkillSaid[std::size_t(e.skill)].ru,e.levels); if (e.stuff>=0) std::printf(", из %s",weigh::kMatter[e.stuff].name.ru); std::printf("; жителей %.0f\n",e.people); } } return 0; }
    // From head to head: whoever has keepers enough loses nothing, and nobody falls below what so few can hold.
    need(lore::fades(3,3.2,500,25)==0,"lore","lost with keepers enough"); need(lore::fades(5,3,25,25)>lore::fades(5,4,25,25) && lore::fades(5,3,1e6,25)<=2.0001,"lore","how much is lost");
    // Marks: clay lasts, leaves rot where it is warm and wet; a stamp is cut only when many want the same words; without any stuff there are none.
    { lore::Desk d; d.kg[std::size_t(Stuff::Earth)]=.0004; d.fine=1; const auto clay=lore::marks(d); need(clay.stuff==int(Stuff::Earth) && clay.lasts>=1000 && !clay.pressed,"marks","clay"); need(lore::pays(2e4,clay,23) && !lore::pays(300,clay,23),"marks","who needs them");
      d.kg={}; d.kg[std::size_t(Stuff::Thread)]=.006; d.fine=4; d.wet=0; d.warmC=5; const double dry=lore::marks(d).lasts; d.wet=1; d.warmC=25; need(lore::marks(d).lasts<dry*.2,"marks","leaves in a warm wet land"); need(!lore::marks(d).pressed,"marks","a stamp for one"); d.copies=1e4; need(lore::marks(d).pressed,"marks","a stamp for many"); d.kg={}; need(lore::marks(d).stuff<0,"marks","of nothing"); }
    // Eight lives side by side, four at a time.
    Told t[8]; const decline::Trial fall{300,.03,false}, hush{300,.03,true};
    for (int half=0;half<2;++half) { std::thread crew[4]; for (int i=0;i<4;++i) crew[i]=std::thread([&,i,half] { const int k=half*4+i; if (k<4) t[k]=tell(all[std::size_t(k)],6000); else if (k==4) t[k]=tell(all[3],6000); else if (k==5) t[k]=tell(all[3],8000,fall); else if (k==6) t[k]=tell(all[3],8000,hush); else t[k]=tell(all[3],2500,{},7); }); for (auto& c:crew) c.join(); }
    for (int i=0;i<4;++i) { const char* who=all[std::size_t(i)].name; const auto& q=t[i]; print(who,q); bool sane=!q.tale.rows.empty(); for (const auto& r:q.tale.rows) sane=sane && std::isfinite(r.people+r.bounty+r.soilM+r.warmK) && r.people>1 && r.bounty>0 && r.bounty<2 && r.hungry>=0 && r.hungry<=1.0001 && r.written>=0 && r.written<=1.0001 && r.soilM>0; need(sane,who,"numbers");
        need(count(q.tale,decline::What::Town)>0 && count(q.tale,decline::What::Fell)>0 && count(q.tale,decline::What::Again)>0,who,"no town rises, falls and rises again"); // The Earth forgets in about eight lives of ten: one of its two here must.
        need(count(q.tale,decline::What::Lost)+(i==3 ? count(t[7].tale,decline::What::Lost) : 0)>0,who,"nothing is ever forgotten"); need(first(q.tale,decline::What::Marks)<=first(q.tale,decline::What::Words),who,"words before counting"); }
    // The Earth: clay marks for counting some thousands of years before writing, writing about -3300, orbit about 1950.
    { const auto& e=t[3]; const double marks=first(e.tale,decline::What::Marks), words=first(e.tale,decline::What::Words), up=choice::upYear(e.story); need(words>-5200 && words<-2300,"Earth","writing"); need(marks<words && marks>-9000,"Earth","counting"); need(up>1900 && up<2000,"Earth","off the planet"); for (const auto& x:e.tale.events) if (x.what==decline::What::Words) { /* clay or leaves is theirs to weigh (Egypt and China did not write on clay): what they write on must be at hand and outlast a generation, so that the next can copy it, as palm leaves are copied in India */ const auto& y=*std::lower_bound(e.story.years.begin(),e.story.years.end(),x.year,[](const auto& a, double b) { return a.year<b; }); lore::Desk d; if (x.stuff>=0) d.kg[std::size_t(x.stuff)]=y.kg[std::size_t(x.stuff)]; const decline::Life earth(all[3].home,all[3].seed,nullptr); const auto& l=earth.lands[std::size_t(std::clamp(x.land,0,decline::kLands-1))]; d.wet=l.wet; d.warmC=l.warm; d.fine=y.skill[std::size_t(Skill::Fine)]; const auto m=lore::marks(d); std::printf("the Earth writes on %s in a land of %.0f degrees and %.0f mm of rain, which keeps %.0f years\n",x.stuff>=0 ? weigh::kMatter[x.stuff].name.en : "nothing",l.warm,l.rain,m.lasts); need(m.stuff>=0 && m.lasts>all[3].home.folk.grown*1.5,"Earth","writes on what is not at hand or does not keep"); break; } }
    { bool same=t[3].story.years.size()==t[4].story.years.size(); for (std::size_t i=0;same && i<t[3].story.years.size();++i) same=t[3].story.years[i].people==t[4].story.years[i].people; need(same && t[3].tale.events.size()==t[4].tale.events.size(),"Earth","not the same twice"); }
    need(t[7].story.years[1500].people!=t[3].story.years[1500].people,"Earth","another seed, the same weather");
    // Three in a hundred are left in the year 300. All are set back; who never made marks is set back by far more, and is slower even without a fall.
    { const double calm=choice::upYear(t[3].story), wrote=choice::upYear(t[5].story), mute=choice::upYear(t[6].story); std::printf("three in a hundred left in 300: off the planet %.0f instead of %.0f; without marks %.0f\n",wrote,calm,mute); need(wrote>calm+100,"fall","does not set them back"); need(known::flaw("years lost when three in a hundred are left",wrote-calm,2000,2445),"fall","sets them back by more than it did"); need(mute>wrote+300,"marks","of no help"); }
    // Steep land without rest washes off, flat land does not: the same people, the same rain.
    { auto h=all[3].home; decline::Life life(h,1,nullptr); choice::Strain in; in.people=1e8; in.feeds=1.2e8; in.hand=1.5; in.tilled=1; in.met=1e5; in.level={0,3,4,0,1,0}; in.kg[0]=.0004; for (int i=0;i<400;++i) { in.year=i*5; in.people=life.step(in).people; } const decline::Land *steep=nullptr, *flat=nullptr; for (const auto& l:life.lands) if (l.wet>.7) { if (!steep || l.slope>steep->slope) steep=&l; if (!flat || l.slope<flat->slope) flat=&l; } need(steep && flat && steep->soil/steep->soil0<flat->soil/flat->soil0*.7,"soil","steep land holds as well as flat"); }
    std::puts(bad ? "decline: FAILED" : "decline: ok"); return bad ? 1 : 0;
}
