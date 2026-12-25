#include "../src/Choice.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace aiverse::genesis; using namespace aiverse::genesis::choice;
namespace {
Rock moon(const char* name, double km, double g, double farKm, double earths, bool icy=true) { Rock r; r.name=name; r.radiusM=km*1000; r.icy=icy; r.kg=g*9.80665*r.radiusM*r.radiusM/6.6743e-11; r.liftJkg=g*9.80665*r.radiusM+earths*3.986004e14/(farKm*1000)/2; return r; }
Rock world(const char* name, double earthR, double earths, bool giant) { Rock r; r.name=name; r.radiusM=earthR*6.371e6; r.kg=earths*5.972e24; r.liftJkg=6.6743e-11*r.kg/r.radiusM; r.giant=giant; return r; }
struct People { const char* name; Home home; };
std::vector<People> peoples() {
    std::vector<People> o(4); const auto ground=[](double G, double R, double age, double pa, double o2, double C, double rain, double cloud, double flux, double day, double red, double shore, double haze, bool ember, double kg) { nation::Ground g; g.gravityG=G; g.radius=R; g.ageGyr=age; g.airPa=pa; g.molar=.028968; g.oxygenPermille=o2; g.warmC=C; g.rainMm=rain; g.cloud=cloud; g.flux=flux; g.dayHours=day; g.red=red; g.mats=1; g.ice=0; g.shore=shore; g.sea=.5; g.haze=haze; g.moons=1; g.ember=ember; g.bodyKg=kg; g.of(); return g; };
    const auto folk=[](double kg, double lives, double food, double grown, int band, double G, double rain, double warm) { kindred::Traits t; t.massKg=kg; t.lifeYears=lives; t.foodKgDay=food; t.grownYears=grown; t.band=band; t.gravity=G; t.warmC=warm; t.loadKg=22*std::pow(kg/66,.67)/G; return folkOf(t,rain); };
    o[0]={"Vihor",{ground(.744,5.22422e6,5,80000,200,17,361,.31067,1.004,19,4.23529,.5037,1.27e-4,true,33.3),folk(33.3,65.7,1.018,15.44,41,.744,361,17),starswarm::sunOf(5600,.93,.96),.92,.918,{moon("d1",958,.0819,534800,210),moon("d2",1040,.0889,1075000,210),moon("d3",1180,.1009,1717000,210),moon("d4",1138,.0973,2743000,210),moon("d5",1162,.0994,6096000,210),moon("e1",585,.05,229400,19),moon("e2",703,.0601,332500,19),moon("e3",515,.044,524700,19),world("d",12.1,210,true)}}};
    o[1]={"Aera",{ground(.579,4.58712e6,6,220000,220,23,769,.453429,.857,31,2,.493,1.72e-4,false,117.1),folk(117.1,75.3,2.614,17.69,36,.579,769,23),starswarm::sunOf(4900,.81,.78),.63,.554,{moon("d1",669,.0572,461400,60),moon("d2",663,.0567,781500,60),moon("d3",642,.0549,1248000,60),moon("d4",1141,.0976,1994000,60),moon("e1",558,.0477,208400,14),moon("e2",686,.0587,291700,14),moon("e3",556,.0476,458200,14),moon("e4",272,.0233,2078000,14),world("d",8.6,60,true)}}};
    o[2]={"Lethe",{ground(.333,3.8226e6,4,90000,350,16,693,.43044,.859,40,1.32,.3013,9.9e-5,false,120.9),folk(120.9,74.4,2.677,17.48,43,.333,693,16),starswarm::sunOf(5200,.85,.88),.8,.51,{moon("d1",1277,.1092,466500,95),moon("d2",884,.0756,735800,95),moon("d3",995,.0851,1173000,95),moon("d4",1014,.0867,1875000,95),world("d",9.4,95,true)}}};
    o[3]={"Earth",{ground(1,6.371e6,4.57,101325,210,15,900,.6,1,24,2,.3,1.2e-4,true,65),folk(65,70,1.7,16,25,1,900,15),{},1,.29,{moon("Moon",1737,.1654,384400,1,false),world("Mercury",.383,.0553,false),world("Mars",.532,.107,false),moon("Callisto",2410,.126,1883000,318),moon("Ganymede",2634,.146,1070000,318),moon("Europa",1561,.134,671000,318),moon("Titania",788,.0385,436000,14.5),moon("Rhea",764,.027,527000,95),world("Jupiter",10.97,318,true)}}};
    { auto& g=o[3].home.ground; g.trees=.4; g.mats=0; g.grass=.5; g.sea=.71; g.of(); }
    const std::uint64_t seeds[]{4468190397735251018ull,3494234200859727643ull,13215072922352740745ull,1}; for (int i=0;i<4;++i) ores(o[std::size_t(i)].home,seeds[i]); return o;
}
void tell(const char* name, const Story& s, int every) {
    std::printf("== %s: ends: %s; weighed %ld\n",name,kHeldSaid[int(s.ends)].ru,s.weighed); std::size_t c=0; double next=-1e9;
    for (const auto& y:s.years) { for (;c<s.choices.size() && s.choices[c].year<=y.year;++c) { const auto& q=s.choices[c]; std::printf("  %6.0f %s %s  pays %.3g toll %.2g cost %.2g (%d/%d)",q.year,q.learnt ? "ЦЕЛЬ " : "СТРОЯТ",told(s,q.what.key(),true).c_str(),q.what.pays,q.what.toll,q.what.cost,q.could,q.looked); for (std::size_t i=0;i<q.others.size() && i<2;++i) std::printf(" | %s %.2g %s",told(s,q.others[i].key,true).c_str(),q.others[i].pays,kNoSaid[int(q.others[i].no)].ru); std::puts(""); }
        if (y.year>=next) { next=y.year+every; std::printf("  %6.0f people %.3g fed %.3g away %.3g home %.3g W away %.3g W cover %.3g spare %.2g skills",y.year,y.people,y.fed,y.away,y.homeW,y.awayW,y.cover,y.spare); for (float v:y.skill) std::printf(" %.1f",v); std::printf(" %s\n",y.force>=0 ? told(s,y.force,true).c_str() : "-"); } }
}
}
int main(int argc, char** argv) {
    const auto all=peoples(); if (argc>1) { for (const auto& p:all) if (argc<3 || !std::strcmp(argv[2],p.name)) tell(p.name,live(p.home,-10000,argc>3 ? std::atoi(argv[3]) : 9000),std::atoi(argv[1])); return 0; }
    int bad=0; bool sound=true; const auto need=[&](bool ok, const char* who, const char* what) { if (!ok) { ++bad; std::printf("FAILED %s: %s\n",who,what); } };
    struct Marks { double garden=1e9, force=1e9, up=1e9, star=1e9, wide=1e9; }; const auto marks=[](const Story& s) { Marks m; for (const auto& c:s.choices) if (!c.learnt) { if (c.what.kind==Kind::Food && c.what.form==1) m.garden=std::min(m.garden,c.year); if (c.what.kind==Kind::Power) (c.what.place==Place::Star ? m.star : m.force)=std::min(c.what.place==Place::Star ? m.star : m.force,c.year); if (c.what.kind==Kind::Rise) m.up=c.year; } for (const auto& y:s.years) if (y.cover>.1) { m.wide=y.year; break; } return m; };
    const auto at=[](const Story& s, double year) { Year o; for (const auto& y:s.years) if (y.year<=year) o=y; return o; };
    for (const auto& p:all) {
        const auto s=live(p.home,-10000,12500); const auto m=marks(s); std::printf("%-6s gardens %6.0f, force %6.0f, off the planet %6.0f, round the star %6.0f, a tenth of its light %6.0f; %s\n",p.name,m.garden,m.force,m.up,m.star,m.wide,kHeldSaid[int(s.ends)].en);
        need(m.garden<m.up && m.force<m.up && m.up<m.star,p.name,"steps out of order"); const bool ours=!std::strcmp(p.name,"Earth");
        // Three of them go on growing in ease and need the light of their star; a people of our own temper does not, and nobody pushes it.
        if (ours) need(s.ends==Held::Content && s.years.back().cover<1e-6,p.name,"a sphere without the need of it"); else { need(m.star<m.wide && m.wide<1e8,p.name,"does not come to a sphere by itself"); need(s.ends==Held::Light && s.years.back().cover<.31,p.name,"darkens its own planet"); }
        bool sane=true, room=true; for (const auto& y:s.years) { sane=sane && std::isfinite(y.people+y.homeW+y.awayW+y.cover+y.spare+y.hand) && y.people>1 && y.away>=0 && y.away<=y.people*1.0001 && y.homeW>=0; const auto& g=p.home.ground; room=room && y.homeW<4*3.1416*g.radius*g.radius*(2.4+.2*.7*1361*g.flux/4)*1.05; } need(sane,p.name,"numbers"); need(room,p.name,"makes more heat than the planet sheds");
        for (const auto& c:s.choices) { need(!told(s,c.what.key(),true).empty() && !told(s,c.what.key(),false).empty(),p.name,"a choice without a name"); if (!c.learnt) need(c.what.no==No::None || c.what.no==No::Full || c.what.kind==Kind::Room,p.name,"built what cannot be"); for (const auto& o:c.others) need(o.key!=c.what.key(),p.name,"weighed against itself"); }
        for (double y:{-9000.,0.,2000.}) { const auto q=purse(s,y,p.home.folk); need(q.people>0 && q.spare>=0 && q.hand>=.8 && q.has(Stuff::Earth),p.name,"purse"); } need(purse(s,12000,p.home.folk).spare>purse(s,-9000,p.home.folk).spare*3,p.name,"no richer at the end");
        if (ours) { need(p.home.folk.calms>.95 && p.home.folk.calms<1.05,p.name,"temper"); const auto now=at(s,2000); need(m.garden>-9000 && m.garden<-4000,p.name,"gardens"); need(m.up>1600 && m.up<2150,p.name,"off the planet"); need(now.people>1e9 && now.people<2e10,p.name,"people in 2000"); need(now.homeW/now.people>1e3 && now.homeW/now.people<3e4,p.name,"force a head in 2000"); }
    }
    // What must keep them from it. Nobody tells them: the numbers of the planet or of the people are other, the rest is the same.
    const auto& v=all[0].home; { const auto a=live(v,-10000,3000), b=live(v,-10000,3000); bool same=a.choices.size()==b.choices.size() && a.years.size()==b.years.size(); for (std::size_t i=0;same && i<a.years.size();++i) same=a.years[i].people==b.years[i].people && a.years[i].cover==b.years[i].cover; need(same,"Vihor","not the same twice"); }
    { auto a=live(v,-10000,0); const double up=upYear(a); move(a,-2000); need(up<1e8 && upYear(a)==up-2000 && a.years.front().year==-12000,"Vihor","calendar"); }
    { auto h=v; h.folk.calms=1; const auto s=live(h,-10000,9000); need(s.years.back().cover<1e-6 && s.ends==Held::Content,"calm","a people that stops growing in ease needs no sphere"); }
    { auto h=all[2].home; h.folk.calms=.9; need(live(h,-10000,12500).years.back().cover<1e-3,"calmer Lethe","a sphere without the need of it"); }      // a fifth of a percent a year is not enough for them
    need(all[0].home.ironWork>0 && all[2].home.ironWork==0 && all[0].home.lightWork>all[0].home.ironWork,"metals","what lies in the ground");
    { auto h=v; h.ironWork=h.lightWork=0; const auto s=live(h,-10000,3000); for (const auto& c:s.choices) need(c.learnt || c.what.kind==Kind::Room || c.what.place>=Place::Orbit || (c.what.stuff!=Stuff::Iron && c.what.stuff!=Stuff::Light),"no ore","builds at home of what does not lie there"); }
    // All who have come to such science know that one world can be lost, and give a little for ships to other stars, with a sphere or without.
    for (const auto& p:all) { const auto s=live(p.home,-10000,12500); bool ships=false; for (const auto& c:s.choices) ships=ships || (!c.learnt && c.what.kind==Kind::Room && c.what.form==1); need(s.knew<1e8 && ships,p.name,"stays round one star"); const auto y=at(s,s.knew+500); need(y.dread[0]>y.dread[1] && y.dread[1]>y.dread[2] && y.urge>=1e-4f && y.urge<.03f,p.name,"what they fear"); }
    // A colony of ten thousand with all that Vihor knows, on the world of Aera: sooner in space than Aera itself, later than it would be with nothing forgotten.
    { const auto a=live(v,-10000,3000); const auto c=live(all[1].home,3000,9000,of(a,2995,1e4)); need(upYear(c)>3000 && upYear(c)<3000+8000*.5,"colony","what they brought is of no use"); std::printf("colony off its planet %.0f years after landing\n",upYear(c)-3000); }
    // Ways to have force that somebody else thought up take the place of ours, on land and at sea, and are weighed the same way.
    { auto h=v; h.sources=[&sound](const weigh::Purse& p) { std::vector<Source> o(3); auto& a=o[0]; a.option.id=7; a.option.ru="поршни на паре"; a.option.en="pistons of steam"; a.option.cost=.05; a.mostW=1e13; a.option.asks[1]=2; auto& b=o[1]; b=a; b.option.id=8; b.option.en="dear"; b.option.cost=50; auto& c=o[2]; c=a; c.option.id=9; c.option.en="cannot be"; c.option.no=No::Weak; sound=sound && p.people>0 && p.has(Stuff::Earth); return o; };
      const auto s=live(h,-10000,2000); bool built=false; for (const auto& c:s.choices) if (!c.learnt && c.what.kind==Kind::Power && c.what.place<Place::Orbit) { built=true; need(c.what.own==7 && told(s,c.what.key(),false)=="pistons of steam","sources","builds another thing than the one that pays"); } need(built && sound,"sources","never asked, or nothing built"); for (const auto& y:s.years) need(y.homeW<=1.05e13,"sources","more than the planet has"); }
    { auto h=v; h.bodies.clear(); const auto s=live(h,-10000,9000); need(s.years.back().cover<1e-9 && s.ends==Held::Matter,"no bodies","made of nothing"); }
    { auto h=v; h.ground.gravityG=2.5; h.ground.radius*=1.8; h.ground.of(); const auto s=live(h,-10000,9000); need(marks(s).up>1e8 && s.ends==Held::Bound,"heavy","leaves a planet that cannot be left"); }
    { auto h=all[1].home; h.ground.grow=.05; const auto s=live(h,-10000,9000); need(marks(s).up>1e8 && s.years.back().people<1e7,"bare","rich where nothing grows"); }
    { auto h=all[1].home; h.folk.patience=5; need(live(h,-10000,9000).ends==Held::Dark,"hasty","builds what gives back too late"); }
    std::puts(bad ? "choice: FAILED" : "choice: ok"); return bad ? 1 : 0;
}
