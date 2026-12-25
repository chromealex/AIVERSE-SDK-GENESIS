// What the lands of a planet do to one another (src/Among.h): dealing (src/Barter.h), illness (src/Plague.h), war and joining (src/Strife.h). `among Earth` tells the life of one.
#include "../src/Decline.h"
#include "Peoples.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>
using namespace aiverse::genesis;
namespace {
struct Told { choice::Story story; decline::Tale tale; };
Told tell(const peoples::People& p, std::uint64_t other, double to=3000) { Told o; o.story=choice::live(decline::with(phenomena::with(p.home,p.seed),p.seed+other,&o.tale,{},true),-10000,to); return o; }
int count(const among::Met& m, among::What w) { int n=0; for (const auto& e:m.events) n+=e.what==w; return n; }
}
int main(int argc, char** argv) {
    const auto all=peoples::all(); int bad=0; const auto need=[&](bool ok, const char* who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who,what); } };
    if (argc>1) { for (const auto& p:all) if (!std::strcmp(argv[1],p.name)) { const auto t=tell(p,0); std::printf("%s: с планеты в %.0f; от болезней умерло %.2g, в войнах %.2g\n",p.name,choice::upYear(t.story),t.tale.met.ill,t.tale.met.fought);
        for (const auto& e:t.tale.met.events) { std::printf("%7.0f  земля %2d",e.year,e.land); if (e.other>=0) std::printf(" и %2d",e.other); std::printf("  %s",among::kWhatSaid[std::size_t(e.what)].ru); if (e.what==among::What::Plague) std::printf(" %s, номер %d",plague::kMediaSaid[std::size_t(e.medium)].ru,e.germ); if (e.lost>0) std::printf(": умерло %.1f%%",e.lost*100); if (e.theirs>0) std::printf(" и %.1f%%",e.theirs*100); std::puts(""); } } return 0; }
    // Ways: water carries what a back cannot; nobody crosses what he cannot find his way over; whoever has more force carries more.
    { barter::Border land{0,1,1000,0,false}, coast{0,1,1000,0,true}, sea{0,1,4000,3000,false}; const barter::Means bare{20,1,0,1}, late{20,1,6,20}; need(barter::way(coast,bare).work<barter::way(land,bare).work/20,"ways","water no better than a back"); need(!barter::way(sea,bare).open && barter::way(sea,late).open,"ways","the open sea"); need(barter::way(land,late).work<barter::way(land,bare).work/20,"ways","force carries nothing"); }
    // Dealing: goods go from where they are cheap, through whoever is between; where all is alike nothing goes; a dear way ends it; what goes on is never dearer than at home.
    { std::vector<barter::Border> b{{0,1,100,0,true},{1,2,100,0,true}}; std::vector<barter::Way> w; for (const auto& q:b) w.push_back(barter::way(q,{20,1,3,2})); std::vector<double> risk{1,1}; std::vector<barter::Shop> s(3); for (auto& q:s) { q.free=1e5; q.own[0]=.01; } const auto still=barter::settle(s,b,w,risk); need(still.roads[0].kg==0 && still.deals[0].gain==0,"dealing","goods go where nothing differs"); s[0].own[0]=.001; const auto goes=barter::settle(s,b,w,risk); need(goes.roads[0].kg>goes.roads[1].kg && goes.roads[1].kg>0,"dealing","nothing goes on through the middle"); need(goes.deals[2].price[0]<.01 && goes.deals[2].price[0]>goes.deals[1].price[0],"dealing","prices along the way"); need(goes.deals[0].gain>0 && goes.deals[2].gain>0,"dealing","one side has nothing of it"); risk={1e4,1e4}; need(barter::settle(s,b,w,risk).roads[0].kg==0,"dealing","goes at any price"); }
    // Illness: a wave needs more than one for one; children only where many are born; a germ of breath grows mild, one of water does not.
    { need(plague::wave(.9)==0 && plague::wave(1.5)>.5 && plague::wave(1.5)<.65 && plague::wave(3)>.9,"illness","how many a wave reaches"); plague::Germ g; g.goes={8,0,0}; g.ill=.04; need(plague::stays(g,6,1e6,.03) && !plague::stays(g,6,2e4,.03),"illness","how many keep it"); auto wet=g; wet.goes={0,8,0}; need(plague::settles(g)<plague::settles(wet)*.3,"illness","what it comes to kill");
      const auto band=plague::meets({.1,0,0,0,15,.5}), town=plague::meets({50,.3,1e5,0,15,.5}); need(town[0]>band[0] && town[1]>band[1]*5,"illness","towns as safe as bands"); need(plague::meets({5,0,0,0,2,.5})[2]<plague::meets({5,0,0,0,28,.5})[2]*.2,"illness","bites in the cold"); }
    // War: no quarrel without a prize, none where both see the same; the weaker pays; the more force in hand, the more is burnt.
    { using namespace strife; need(judge({0,1,1,.9,.1}).ends==Ends::Peace,"war","for nothing"); need(judge({100,10,10,.8,.8}).ends==Ends::Gives,"war","the weaker does not pay"); need(judge({100,10,10,.8,.4}).ends==Ends::War,"war","no war over who is stronger"); need(judge({100,60,60,.8,.4}).ends!=Ends::War && judge({100,90,1,.8,.4}).ends==Ends::Peace,"war","at any cost"); Host h{1e6,.5,3,.5,1,100}, now=h; now.watts=5000; need(burns(now,1,1e6)>burns(h,1,1e6)*5,"war","force burns nothing"); need(often(10,1,1)>often(10,4,1),"war","cost keeps nobody"); auto torn=h; torn.split=9; need(strength(torn)<strength(h)*.5,"war","those who obey nobody are as strong"); }
    // A land that a sea has kept apart has neither the safe nor the hard: the same germ kills there most.
    { auto earth=all[3]; among::Met met; among::Lands l(earth.home,1,&met); among::Lands::Alive a; a.g.goes={6,0,0}; a.g.kills=.3; a.g.safe=1e9; a.safeNot.fill(1); a.never.fill(1); a.hard[0]=1; a.never[0]=a.safeNot[0]=.4; a.last[0]=-1; a.last[1]=-1; l.germs.push_back(a); among::Asked in; for (auto& s:in.lands) { s.people=1e6; s.eats=1.3e6; s.hand=1.3; s.idle=.3; s.urban=1e5; s.town=3e4; } const auto got=l.step(in); need(got[1].dead>got[0].dead*4 && got[1].dead>.1,"illness","strangers die no more than those who know it"); }
    // Seven Earths and the three peoples side by side.
    std::vector<Told> t(11); { std::vector<std::thread> crew; for (int k=0;k<4;++k) crew.emplace_back([&,k] { for (std::size_t i=std::size_t(k);i<t.size();i+=4) t[i]=i<7 ? tell(all[3],i) : i<10 ? tell(all[i-7],0) : tell(all[3],0); }); for (auto& c:crew) c.join(); }
    std::vector<double> ups; double ill=0, fought=0, lived=0, old=0; for (std::size_t i=0;i<10;++i) { const auto& q=t[i]; const char* who=i<7 ? "Earth" : all[i-7].name; const auto& m=q.tale.met; const double up=choice::upYear(q.story); std::printf("%s: off the planet %.0f, wars %d, lands taken %d, joined %d, broke away %d, illnesses %zu, great plagues %d, realms in the end %d\n",who,up,count(m,among::What::War),count(m,among::What::Taken),count(m,among::What::Joined),count(m,among::What::Parted),m.germs.size(),count(m,among::What::Plague),m.rows.back().realms);
        bool sane=!m.rows.empty(); for (const auto& r:m.rows) sane=sane && std::isfinite(r.goers+r.spent) && r.bought>=0 && r.bought<=1.0001 && r.ill>=0 && r.ill<.2 && r.fought>=0 && r.fought<.2 && r.realms>0 && r.realms<=among::kLands; need(sane,who,"numbers"); need(m.fought>0,who,"nobody ever fights"); need(m.rows.back().bought>m.rows.front().bought,who,"deal no more than at first");
        if (i<7) { ups.push_back(up); for (std::size_t k=0;k<m.rows.size() && m.rows[k].year<1700;++k) if (m.rows[k].year>-1000) { const double p=q.tale.rows[k].people; lived+=p; ill+=m.rows[k].ill*p; fought+=m.rows[k].fought*p; ++old; } } }
    std::sort(ups.begin(),ups.end()); std::printf("Earth, 1000 before to 1700 after: %.3f%% a year die in wars, %.3f%% of new illnesses; off the planet %.0f to %.0f, the middle one %.0f\n",fought/lived*100,ill/lived*100,ups.front(),ups.back(),ups[3]);
    // Counts of the Earth: between one in ten thousand and one in a thousand a year in war (before engines, over whole lands); all differ by a factor of some.
    need(fought/lived>5e-5 && fought/lived<1e-3,"Earth","dead in wars"); need(ill/lived>1e-4 && ill/lived<1e-2,"Earth","dead of illness"); need(ups[3]>1880 && ups[3]<2050,"Earth","off the planet"); 
    { const auto &a=t[0], &b=t[10]; bool same=a.story.years.size()==b.story.years.size() && a.tale.met.events.size()==b.tale.met.events.size(); for (std::size_t i=0;same && i<a.story.years.size();++i) same=a.story.years[i].people==b.story.years[i].people; need(same,"Earth","not the same twice"); }
    std::puts(bad ? "among: FAILED" : "among: ok"); return bad ? 1 : 0;
}
