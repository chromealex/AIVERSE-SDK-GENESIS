// Every word the model says of a people that thinks (src/Upright.h, src/Minds.h, src/Lives.h) has its place in every language: many planets are made up and each
// reason is looked for in the tables of the page, with its numbers taken out the way examples/site/why.js takes them out.
//   genesis_people_words examples/atlas/lang
#include "../src/Bestiary.h"
#include "../src/Course.h"
#include "../src/Discoveries.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <sstream>
using namespace aiverse::genesis;

static std::string bare(const std::string& s) {
    const auto digit=[&](std::size_t i) { return i<s.size() && s[i]>='0' && s[i]<='9'; }; const std::string minus="\u2212"; std::string o; char name='a';
    for (std::size_t i=0;i<s.size();) {
        std::size_t k=i; if (s.compare(i,minus.size(),minus)==0 && digit(i+minus.size())) k+=minus.size(); if (!digit(k)) { o+=s[i++]; continue; }
        while (digit(k)) ++k; if (k<s.size() && s[k]==',' && digit(k+1)) { ++k; while (digit(k)) ++k; } o+=std::string("{")+name+++"}"; i=k; }
    return o;
}

/// A sentence with its spans of time, weights and places taken out: MEASURE in why.js.
static std::string measured(const std::string& s) {
    static const std::string units[]{" день"," дня"," дней"," месяцев"," месяца"," месяц"," года"," год"," лет"," раза"," раз"," кг"," км"," г"," т"}, places[]{"в толще воды","на дне","в земле","в воздухе","на суше"}; const auto word=[&](std::size_t i) { return i<s.size() && (static_cast<unsigned char>(s[i])==0xD0 || static_cast<unsigned char>(s[i])==0xD1); };
    const auto digit=[&](std::size_t i) { return i<s.size() && s[i]>='0' && s[i]<='9'; }; const std::string minus="\u2212"; std::string o; char name='a';
    for (std::size_t i=0;i<s.size();) { std::size_t k=i; for (const auto& p:places) if (s.compare(i,p.size(),p)==0 && !word(i+p.size())) k=i+p.size();
        if (k==i) { if (s.compare(i,minus.size(),minus)==0 && digit(i+minus.size())) k+=minus.size(); if (!digit(k)) { o+=s[i++]; continue; } while (digit(k)) ++k; if (k<s.size() && s[k]==',' && digit(k+1)) { ++k; while (digit(k)) ++k; } for (const auto& u:units) if (s.compare(k,u.size(),u)==0 && !word(k+u.size())) { k+=u.size(); break; } }
        o+=std::string("{")+name+++"}"; i=k; }
    return o;
}

int main(int c, char** v) {
    if (c<2) return 2; std::mt19937_64 r(5); const auto from=[&](double a, double b) { return a+(b-a)*double(r()>>11)*0x1p-53; }; const auto wide=[&](double a, double b) { return std::exp(from(std::log(a),std::log(b))); };
    std::set<std::string> said, lived; const auto hear=[&](const std::vector<upright::Reason>& all) { for (const auto& q:all) { said.insert(bare(q.trait)); said.insert(bare(q.reason)); } };
    const auto live=[&](const std::string& all) { for (std::size_t at=0;;) { const auto to=all.find(". ",at); lived.insert(measured(all.substr(at,to==std::string::npos ? to : to-at))); if (to==std::string::npos) break; at=to+2; } };
    for (int k=0;k<40000;++k) {
        biome::Planet p; auto& e=p.env; const double air=wide(.35,9); e.gravity_mg=std::llround(wide(200,3200)); e.temperature_C=std::llround(from(-60,60)); e.pressure_Pa=std::llround(1e5*air*wide(.74,1.35)); e.oxygen_permille=std::llround(from(110,450)/std::max(1.,air*.6));
        e.light_permille=std::llround(wide(20,2000)); e.red_permille=std::llround(from(0,1000)); const double sea=from(0,1); e.ocean_permille=std::llround(sea<.2 ? from(850,1000) : sea<.36 ? 0 : from(0,900)); e.rain_mm=std::llround(from(20,3200)); e.carbon_ppm=400; e.locked=from(0,1)<.2; p.dayHours=std::llround(from(8,60));
        using K=minds::Forebear; std::vector<K> beasts(r()%8); for (auto& q:beasts) { q.kind=std::array{K::walker,K::radial,K::serpent,K::flyer,K::floater}[r()%5]; q.legs=1+int(r()%4); q.eyes=1+int(r()%8); q.hard=r()%3==0; q.shield=r()%3==0; q.stalk=r()%5==0; }
        const auto seed=r(); const double star=from(2600,8200), age=from(4.1,9); hear(upright::look(p,seed,star,age,1.2*air).why); hear(minds::look(p,seed,star,age,1.2*air,beasts).why);
        // What they wear (src/Attire.h), from the hot deserts to the ice; every other people tells how far its hands have come.
        if (k%40==0) { bestiary::Input in; in.planet=p; in.seed=seed; in.starK=star; in.airKg=1.2*air; if (k%80==0) in.craft.fill(double(k/80%10)); const auto u=upright::look(p,seed,star,age,1.2*air); if (u.present) for (int guise:{creature::hominid::Man,creature::hominid::Elder}) hear(bestiary::uprightOf(in,u,guise).why);
            const auto m=minds::look(p,seed,star,age,1.2*air,beasts); if (m.present) for (int guise:{creature::hominid::Man,creature::hominid::Elder}) hear(bestiary::strangeOf(in,m,u,guise).why); const auto t=kindred::look(p,seed,star,age); if (t.present) hear(bestiary::kindredOf(in,t,creature::hominid::Man).why); }
        // Oceans under the ice of a moon and the clouds of a giant raise peoples too (src/Abodes.h).
        if (k%8==0) { minds::World w; biome::Planet q=p; const bool shell=k%16==0; w.kind=shell ? minds::World::shell : minds::World::giant; w.heatWm2=wide(.02,1); w.fallsMol=wide(1e-4,.02); w.waterKm=wide(1,200); w.barK=wide(8,300); w.mu=from(2.2,2.8); q.env.gravity_mg=std::llround(shell ? wide(10,700) : wide(600,2600)); q.env.temperature_C=std::llround(shell ? from(-190,-60) : from(-170,20)); if (shell) q.env.pressure_Pa=100; hear(minds::look(q,seed,star,age,shell ? 0 : 1.2*air,beasts,w).why); if (k%80==0 || k%80==8) { bestiary::Input in; in.planet=q; in.seed=seed; in.starK=star; in.airKg=1.2*air; in.world=w; const auto m=minds::look(q,seed,star,age,shell ? 0 : 1.2*air,beasts,w); if (m.present) hear(bestiary::strangeOf(in,m,upright::look(minds::felt(q,w),seed,star,age,1.2*air),creature::hominid::Man).why); } }
        if (k%1600==0) { p.tiltTenths=std::llround(from(0,900)); p.eccentricityPermille=std::llround(from(0,300)); p.orbitMilliAU=std::llround(wide(60,6000)); const auto map=biome::atlas(p);      // how they live hangs on the seasons of a planet, long to reckon: few planets, many peoples on each
            for (int i=0;i<600;++i) { lives::Grown g; g.massKg=wide(9,900); g.place=std::array{lives::Place::ground,lives::Place::ground,lives::Place::air,lives::Place::seabed}[r()%4]; g.still=r()%5==0; g.shore=r()%4==0; g.many=r()%9==0; for (const auto& q:lives::look(p,map,r(),star,1.2*air,g).why) { live(q.what); live(q.why); } } } }
    // Who comes to think, and why nobody does (src/Thought.h).
    { using namespace thought; Tree t; Kind k; k.limbs.assign(4,soma::Limb{}); for (auto& l:k.limbs) l.bears=true; for (auto at:{Realm::crowns,Realm::air,Realm::bed,Realm::ground}) for (int legs:{4,6}) { k.realm=at; k.limbs.resize(std::size_t(legs),k.limbs[0]); t.kinds={k}; Mind m; m.present=true; m.kind=0; m.line={0}; for (const auto& [a,b]:words(t,m)) { said.insert(bare(a)); said.insert(bare(b)); } Kind up=k; up.realm=Realm::crowns; t.kinds={up,k}; m.kind=1; m.line={0,1}; for (const auto& [a,b]:words(t,m)) { said.insert(bare(a)); said.insert(bare(b)); } k.limbs.resize(4); }
      for (auto n:{No::nobody,No::hands,No::food,No::brain,No::lonely,No::brief,No::air}) { Mind m; m.no=n; for (const auto& [a,b]:words(t,m)) { said.insert(bare(a)); said.insert(bare(b)); } } }
    for (const auto& s:lived) said.insert(s);
    // The stages of a history (src/Course.h): every answer to every question.
    { using course::Side; const auto say=[&](Side side, int lead) { for (const auto& q:course::said(side,lead)) said.insert(q.ru); }; say(Side::Food,-1); for (int way=0;way<fare::kWays;++way) for (int place=0;place<2;++place) say(Side::Food,(int(choice::Kind::Food)<<9)|way<<5|place);
      for (int i=0;i<3;++i) say(Side::Work,i); for (int i=0;i<(phenomena::kSources+1)*phenomena::kForms;++i) say(Side::Work,16+i); for (int i=0;i<4;++i) say(Side::Home,i); for (int i=0;i<2;++i) { say(Side::Lore,i); say(Side::Mind,i); } }
    for (const char* w:{"{x} день","{x} дней","{x} месяц","{x} месяцев","{x} год","{x} лет","{x} раз","{x} г","{x} кг","{x} т","{x} км","в толще воды","на дне","в земле","в воздухе","на суше"}) said.insert(w);
    // The tree of discoveries (src/Discoveries.h): the parts its words are joined of, as finds.js takes them apart.
    { namespace ph=phenomena; const auto all=[&](const auto& list) { for (const auto& s:list) said.insert(s.ru); }; for (int i=0;i<ph::kTurns;++i) for (bool under:{false,true}) said.insert(ph::lawSaid(ph::Turn(i),under).ru); for (const auto& b:ph::kBody) said.insert(b.name.ru); all(ph::kSourceSaid); said.insert(ph::kCurrent.ru); all(ph::kFormSaid); said.insert("запас на ночь");
      for (const auto& w:devise::kWant) said.insert(w.name.ru); all(devise::kFromSaid); all(devise::kPairSaid); all(devise::kTieSaid); all(devise::kLawSaid); for (const char* w:{"толчки","ход по прямой","вращение","поток","удары"}) said.insert(w);
      for (int i=0;i<automat::kPulls;++i) said.insert(automat::told({0,0,i},true)); for (int i=0;i<automat::kGates;++i) said.insert(automat::told({0,1,i},true)); for (int i=0;i<automat::kSenses;++i) said.insert(automat::told({0,2,i},true)); for (int i=3;i<6;++i) said.insert(automat::told({0,i,0},true));
      for (const auto& w:{discoveries::kUnfelt,discoveries::kUnseen,discoveries::kSoon,discoveries::kUntried,discoveries::kLacking,weigh::kNoSaid[int(weigh::No::Absent)],weigh::kNoSaid[int(weigh::No::Heat)],weigh::kNoSaid[int(weigh::No::Learn)]}) said.insert(w.ru); for (int way=0;way<fare::kWays;++way) for (int place=0;place<2;++place) said.insert(choice::told((int(choice::Kind::Food)<<9)|way<<5|place,true));
      for (const char* w:{"порох","спирт с кислородом","масло с кислородом","болотный газ с кислородом","водород с кислородом","лёгкий металл с кислородом","вода, нагретая лучом с земли","водород, нагретый лучом с земли","вода, нагретая распадом ядер","водород, нагретый распадом ядер","поле разгоняет по склону горы","пар толкает по трубе на склоне горы","подъём на пузыре лёгкого газа","разгон на крыльях","старт с высокой опоры","поле разгоняет по дороге, которую держит поток железа","старт с опоры, которую держит поток железа","подъём по нити, которую натягивает груз за стоячей орбитой","отдача газа","дальше отдача газа"}) said.insert(w); }
    int lost=0, languages=0; for (const auto& f:std::filesystem::directory_iterator(v[1])) if (f.path().extension()==".js") {
        std::ifstream in(f.path()); std::stringstream text; text<<in.rdbuf(); const auto all=text.str(); ++languages; for (const auto& s:said) if (all.find("\n\""+s+"\":")==std::string::npos) { ++lost; std::printf("%s: no words for \"%s\"\n",f.path().filename().string().c_str(),s.c_str()); } }
    std::printf("people: %zu phrases in %d languages, %d missing\n",said.size(),languages,lost); return lost || languages<7 || said.size()<200;
}
