#pragma once
// What one of a thinking people wears, and why: nobody chose it from a list. A garment is a few measures (how far down, how wide, how thick, of what, open or
// closed in front); the search tries them all together and keeps what serves best through the coldest morning, the working day and the hottest noon of the
// place: warmth against the heat the body makes itself, rain, sun, dust and thorns, against the weight of the cloth, the steps and arms it hinders and the hours
// it takes to make. The stuffs are those the land and the hands give. What nothing else decides is the taste of the people.
// Then comes what holds it: a front that opens where the head does not go through a hole, ties for thin cloth, toggles for thick, buckles where metal is known;
// and what is carried to the work, on a belt where there are hips to hold one, on the shoulder where the load is heavy.
#include "Creature.h"
#include "Upright.h"

namespace aiverse::genesis::attire {
using creature::V; using creature::Clothes; using creature::Piece; using creature::Stuff; using creature::Strap; using creature::Bag; using creature::Jewel; using creature::mix;

/// Who wears it and where. Shares of the height for lengths.
struct Wearer {
    double massKg=66, heightM=1.7, girth=1, fur=0, fat=0, tail=0, head=.075, neck=.03, dark=.4; int arms=1, wings=0; bool feet=true, hood=false, braids=false, sac=false;      // head: half of its width with all that stands out of it; feet: they go into a boot
    double run=0, climb=0, swim=0, dig=0, browse=0, fly=0, night=0, hunt=0;      // the work, 0..1
    double warmth=1; int guise=10; std::uint64_t people=0;      // warmth: heat the body makes against that of a grown one
};
struct Land { double gravityG=1, meanC=14, swingK=12, rainMm=800, windMps=4, uv=.4, dry=0, wet=0, dim=0, airKg=1.2; V soil{.2,.15,.1}, leaf{.05,.15,.04}; };
/// What their hands know, 0..1.
struct Skills { double sew=.5, weave=.5, tan=.5, dye=.5, metal=.5; };
/// What a people likes when it costs nothing.
struct Taste { double cover=0, length=0, flare=0, layers=0, sleeve=0, adorn=.5, bright=.5, loose=.5, trim=.5; int motif=0; V dye{.5,.2,.1}, second{.2,.3,.4}; std::array<std::array<double,6>,4> of{}; };      // of: which stuff they like next to the skin, on the legs, over all, on the feet
struct Reason { std::string trait, because; };
struct Outfit { Clothes clothes; std::vector<Reason> why; double kg=0, hours=0, score=0; };

struct Luck { std::uint64_t y; explicit Luck(std::uint64_t s):y(s) {} double roll(double a=0, double b=1) { y+=0x9e3779b97f4a7c15ull; std::uint64_t z=y; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return a+(b-a)*double((z^z>>31)>>11)*0x1p-53; } bool is(double p) { return roll()<p; } };
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }

/// One stuff of the land: how it does per millimetre, and what a square metre of it asks.
struct Ware { int kind=0; double there=1, warm=1, dense=300, tight=.2, stiff=.2, breath=1, hours=20, thinMm=.6, thickMm=3, tough=.3; V colour{.6,.55,.45}; };      // warm: clo of a millimetre; dense: kg/m3; tight: rain kept out; breath: sweat let through; there: 0 not to be had
inline std::vector<Ware> wares(const Wearer& w, const Land& l, const Skills& s) {
    const double cold=ramp(14,-6,l.meanC), herds=ramp(26,8,l.meanC)*(1-.5*w.swim)*(1-w.fly); const auto may=[](double skill, double least) { return skill<least ? 0. : .4+.6*(skill-least)/(1-least); }; std::vector<Ware> o;
    o.push_back({Stuff::Linen,may(s.weave,.18)*(1-.6*cold),.28,420,.12,.10,1.,34/(.5+s.weave),.4,1.6,.25,{.62,.55,.42}});
    o.push_back({Stuff::Wool,may(s.weave,.28)*ramp(.1,.5,herds),.34,230,.30,.30,.8,30/(.5+s.weave),1.2,3.6,.35,{.42,.34,.25}});
    o.push_back({Stuff::Felt,ramp(.2,.6,herds)*(1-.5*l.wet),.38,200,.45,.75,.6,16,2.5,7,.4,{.36,.31,.25}});
    o.push_back({Stuff::Leather,may(s.tan,.12)*(1-.5*w.fly),.10,850,.75,.90,.25,14/(.5+s.tan),1.,3.4,1.,{.27,.145,.070}});
    o.push_back({Stuff::Fur,ramp(.15,.7,cold)*(.3+.7*s.tan),.17,140,.60,.80,.35,12,9,28,.7,{.33,.23,.145}});
    o.push_back({Stuff::Film,ramp(.35,.8,w.swim)*(.4+.6*s.sew),.10,700,.97,.35,.12,26,.4,1.2,.4,{.42,.38,.27}});
    return o;
}

/// A whole dress as numbers: what the search turns.
struct Cut {
    struct One { bool on=false; int ware=0; double mm=1, hem=2, sleeve=0, ease=.2, flare=0; }; One shirt, legs, over, boots; bool cape=false, cowl=false; double cowlMm=2; int cowlWare=0;
};
struct Weigher {
    const Wearer& w; const Land& l; const Skills& s; const Taste& t; const std::vector<Ware>& a; double area;
    Weigher(const Wearer& w_, const Land& l_, const Skills& s_, const Taste& t_, const std::vector<Ware>& a_):w(w_),l(l_),s(s_),t(t_),a(a_),area(1.85*std::pow(w_.massKg/66,.67)) {}
    /// Shares of the skin: the trunk above and below the waist, upper and lower arms, thighs, shins, feet, neck and head.
    enum Part { Chest, Hips, Upper, Fore, Thigh, Shin, Foot, Head, kParts }; static constexpr double share[kParts]{.21,.15,.09,.08,.19,.13,.06,.09};
    struct Over { std::array<double,kParts> clo{}, tight{}, open{}; double kg=0, hours=0; };
    static double upTo(double hem, double from, double to) { return std::clamp((from-hem)/(from-to),0.,1.); }      // how much of a part between two heights a hem at that height covers
    Over wrap(const Cut& c, bool outer) const {
        Over o; o.open.fill(1); const auto put=[&](int part, double cover, const Ware& q, double mm, double loose) { if (cover<=0) return; auto i=std::size_t(part); o.clo[i]+=cover*q.warm*mm*(1+.25*loose); o.tight[i]=std::max(o.tight[i],cover*q.tight); o.open[i]*=1-cover*(1-q.breath*(.55+.45*loose)); const double m2=area*share[i]*cover*(1.15+.6*loose); o.kg+=m2*mm*1e-3*q.dense; o.hours+=m2*q.hours; };
        const auto one=[&](const Cut::One& g, bool cape) { if (!g.on) return; const auto& q=a[std::size_t(g.ware)]; put(Chest,1,q,g.mm,g.ease); put(Hips,upTo(g.hem,3,2.1),q,g.mm,g.ease+g.flare*.5); put(Thigh,upTo(g.hem,2.1,1),q,g.mm,.4+g.flare); put(Shin,upTo(g.hem,1,.1),q,g.mm,.4+g.flare); if (cape) { put(Upper,upTo(g.hem,3.9,3.2),q,g.mm,1); put(Fore,.6*upTo(g.hem,3.2,2.4),q,g.mm,1); } else { put(Upper,std::min(1.,g.sleeve/.45),q,g.mm,g.ease); put(Fore,std::clamp((g.sleeve-.45)/.5,0.,1.),q,g.mm,g.ease); } };
        one(c.shirt,false); if (c.legs.on) { const auto& q=a[std::size_t(c.legs.ware)]; put(Hips,1,q,c.legs.mm,c.legs.ease); put(Thigh,upTo(c.legs.hem,2,1),q,c.legs.mm,c.legs.ease); put(Shin,upTo(c.legs.hem,1,.05),q,c.legs.mm,c.legs.ease); } if (c.boots.on) { const auto& q=a[std::size_t(c.boots.ware)]; put(Foot,1,q,c.boots.mm,.1); put(Shin,c.boots.hem,q,c.boots.mm,.1); } if (outer) { one(c.over,c.cape); if (c.cowl) put(Head,.55,a[std::size_t(c.cowlWare)],c.cowlMm,.8); } return o;
    }
    /// How far the body is from its balance at that warmth of the air and that work, watts of a square metre; above 0 it freezes.
    double off(const Over& o, double airC, double work, double wind) const {
        const double air=.62/(1+.16*wind)*std::pow(1.2/std::clamp(l.airKg,.3,6.),.35); double lost=0, wetted=0; for (std::size_t i=0;i<kParts;++i) { const double own=(i==Head ? 1.0 : w.fur)*1.1+.55*w.fat; lost+=share[i]*(33.5-airC)/(.155*(air+own+o.clo[i])); wetted+=share[i]*o.open[i]; }
        const double made=62*w.warmth*work*.86, sweat=(1-.75*l.wet)*wetted*std::clamp(8+9*(airC-14),0.,260.); const double d=lost-made; return d>0 ? d : std::min(0.,d+sweat);
    }
    double score(const Cut& c, std::array<double,8>* told=nullptr) const {
        const Over all=wrap(c,true), less=wrap(c,false); const double busy=1.7+.8*std::max({w.run,w.climb,w.dig,w.swim})+.35*std::max(0.,l.gravityG-1), wind=l.windMps*(1-.4*std::max(w.climb,w.browse)); const double half=l.swingK;
        const auto pain=[](double d) { return d>0 ? std::pow(d/42,1.5) : std::pow(-d/65,1.5); }; const double cold=pain(off(all,l.meanC-half,1.15,wind*.5)), day=pain(off(all,l.meanC,busy*.8,wind)), noon=std::min(pain(off(less,l.meanC+half*.8,busy,wind)),pain(off(all,l.meanC+half*.8,busy,wind)));
        double wetness=0, burnt=0, scratched=0; for (std::size_t i=0;i<kParts;++i) { const double up=i==Head ? 1.6 : i==Chest || i==Upper ? 1.3 : .7, bare=std::exp(-2.2*all.clo[i]-(all.tight[i]>0 ? 1.2 : 0)); wetness+=share[i]*up*(all.clo[i]>.02 ? 1-all.tight[i] : ramp(24,8,l.meanC)*.9); burnt+=share[i]*up*bare*(1-.6*w.fur); scratched+=share[i]*(i==Shin || i==Foot || i==Thigh ? 2 : i==Fore ? 1.5 : .5)*(1-std::min(1.,.45*all.clo[i]+all.tight[i])); }
        const double rain=1.5*ramp(300,2600,l.rainMm)*wetness*(1-.7*w.swim)*(.4+.6*ramp(27,12,l.meanC)), sun=1.5*l.uv*(1-.55*w.dark)*burnt*ramp(5,28,l.meanC+half*.5), rough=.55*(.35+.65*std::max({w.run*.8,w.climb,w.dig,w.hunt}))*(1-.5*w.fur)*scratched;
        const double dust=.55*l.dry*((c.cowl || w.hood ? 0 : 1)*.7+(c.legs.on || (c.shirt.on && c.shirt.hem<.8) ? 0 : .3));
        // Long skirts catch the step, sleeves the hand, everything the swimmer; four arms want four sleeves, wings a back that is free.
        const auto hinder=[&](const Cut::One& g, bool cape) { if (!g.on) return 0.; const double low=ramp(1.7,.3,g.hem)*(1-.35*std::min(1.,g.flare)); return low*(.16+.95*w.run+1.3*w.climb+.7*w.dig+.45*w.hunt)+g.sleeve*(.10+.22*(w.arms-1))*(1-.5*g.ease)+(cape ? .10+ramp(3.2,2.2,g.hem)*(.42+.4*(w.climb+w.dig+w.hunt)+.35*(w.arms-1)) : 0)+a[std::size_t(g.ware)].stiff*g.mm*.030*(1+g.sleeve)+(w.wings ? .35*ramp(3.2,2.4,g.hem)+.30*g.sleeve : 0)+.30*w.tail*ramp(2.4,1.6,g.hem); };
        const double hind=hinder(c.shirt,false)+.7*hinder(c.over,c.cape)+(c.legs.on ? .10+.25*w.tail+.22*(w.wings>0) : 0)+(c.boots.on ? .12+.5*w.climb+.6*w.swim+(w.feet ? 0 : 1.2) : 0)+w.swim*1.1*all.kg/(area*1.2), load=.055*all.kg*l.gravityG*l.gravityG/std::pow(w.massKg/66,.67)*(1+w.fly*3)*(1+w.run*.4);
        const double work=.0030*all.hours*(1.25-.5*s.sew)+.05*((c.shirt.on)+(c.over.on)+(c.legs.on)+(c.cowl)+(c.boots.on));
        double wants=0; const auto near=[](double x, double at, double wide) { const double d=(x-at)/wide; return std::exp(-d*d); }; if (c.shirt.on) wants+=.42*t.cover+.30*near(c.shirt.hem,.2+2.2*t.length,.55)+.16*near(c.shirt.flare,1.1*t.flare,.35)+.12*near(c.shirt.sleeve,t.sleeve,.3)+.10*near(c.shirt.ease,.15+.6*t.loose,.25); if (c.legs.on) wants+=.16*t.cover+.10*near(c.legs.ease,.15+.6*t.loose,.25); if (c.over.on) wants+=.34*t.layers+.14*near(c.over.hem,1.2+2.2*t.length,.6)+(c.cape ? .12*t.flare : 0); if (c.cowl) wants+=.22*t.layers; if (!c.shirt.on && !c.over.on) wants+=.12*(1-t.cover);
        { int r=0; for (const auto* g:{&c.shirt,&c.legs,&c.over,&c.boots}) { if (g->on) wants+=t.of[std::size_t(r)][std::size_t(g->ware)]; ++r; } }
        if (w.sac && (c.over.on || c.cowl)) return -50;      // a throat that swells wants nothing round it
        double have=0; for (const auto* g:{&c.shirt,&c.legs,&c.over,&c.boots}) if (g->on) have+=.8*(1-std::min(1.,a[std::size_t(g->ware)].there))+(a[std::size_t(g->ware)].there<=0 ? 9 : 0); if (c.cowl) have+=.5*(1-a[std::size_t(c.cowlWare)].there)+(a[std::size_t(c.cowlWare)].there<=0 ? 9 : 0);
        if (c.shirt.on && a[std::size_t(c.shirt.ware)].stiff>.7) have+=.45; if (c.legs.on && c.shirt.on && c.shirt.hem<.9) have+=.20;      // hide on the bare skin rubs; breeches under a long robe are seldom needed
        if (told) *told={cold,day,noon,rain,sun,rough,dust,hind+load}; return wants-(1.1*cold+.8*day+.8*noon+rain+sun+rough+dust+hind+load+work+have);
    }
};

inline Cut best(const Weigher& q, std::uint64_t seed, double& score) {
    Cut top; double high=-1e9; const int n=int(q.a.size()); for (int start=0;start<4;++start) { Luck d(seed^(0x9e11ull*std::uint64_t(start+1))); Cut c; double now=q.score(c); double heat=.6; const int steps=900;
        for (int k=0;k<steps;++k) { Cut o=c; heat=.6*std::pow(.004,double(k)/steps); const int what=int(d.roll(0,11)); Cut::One* g=what<3 ? &o.shirt : what<5 ? &o.legs : what<8 ? &o.over : what<9 ? &o.boots : nullptr; if (what==9) { o.cape=!o.cape; if (o.cape) o.over.sleeve=0; } else if (what==10) { if (d.is(.5)) o.cowl=!o.cowl; else { o.cowlWare=int(d.roll(0,n)); o.cowlMm=d.roll(1,4); } } else { const int turn=int(d.roll(0,7)); const double big=d.roll(-1,1)*(.15+heat); switch (turn) { case 0: g->on=!g->on; break; case 1: g->ware=int(d.roll(0,n)); g->mm=d.roll(q.a[std::size_t(g->ware)].thinMm,q.a[std::size_t(g->ware)].thickMm); break; case 2: g->mm+=big*2; break; case 3: g->hem+=big*2; break; case 4: g->sleeve+=big; break; case 5: g->ease+=big*.6; break; default: g->flare+=big; } }
            for (Cut::One* e:{&o.shirt,&o.legs,&o.over,&o.boots}) { const auto& w=q.a[std::size_t(e->ware)]; e->mm=std::clamp(e->mm,w.thinMm,w.thickMm); e->ease=std::clamp(e->ease,.08,.80); e->flare=std::clamp(e->flare,0.,1.3); e->sleeve=std::clamp(e->sleeve,0.,1.); } o.shirt.hem=std::clamp(o.shirt.hem,q.w.guise==12 ? .20 : .30,2.95); o.over.hem=std::clamp(o.over.hem,o.cape ? .70 : .35,o.cape ? 3.45 : 2.9); o.legs.hem=std::clamp(o.legs.hem,.04,1.5); o.boots.hem=std::clamp(o.boots.hem,.08,.95); if (o.cape) o.over.sleeve=0;
            const double e=q.score(o); if (e>now || d.roll()<std::exp((e-now)/std::max(1e-4,heat))) { c=o; now=e; if (now>high) { high=now; top=c; } } } }
    score=high; return top;
}

inline double luma(V c) { return .3*c.x+.6*c.y+.1*c.z; }
/// A stuff in a dye: what it takes up depends on the hands and on how pale it was.
inline V dyed(V plain, V dye, double full) { const double k=luma(plain)/std::max(.05,luma(dye)); const V strong=dye*std::min(mix(k,1,.62),.62/std::max({dye.x,dye.y,dye.z,.05})); return creature::mix(plain,strong,full); }

inline Outfit dress(const Wearer& w, const Land& l) {
    Outfit out; Clothes& c=out.clothes; const auto num=[](double v, int places=0) { const double k=std::pow(10.,places); const long n=std::lround(std::fabs(v)*k), whole=n/long(k), part=n%long(k); std::string s=(v<0 && n ? "−" : "")+std::to_string(whole); if (places && part) s+=","+std::to_string(part); return s; }; const auto say=[&](std::string a, std::string b) { out.why.push_back({std::move(a),std::move(b)}); };
    // ---- the people: what it knows and likes; one for all its members
    Skills s; { Luck d(w.people^0x5c1115ull); s.sew=d.roll(.25,1); s.weave=d.roll(.0,1); s.tan=d.roll(.15,1); s.dye=d.roll(.1,1); s.metal=d.roll(0,1); if (w.swim>.6) { s.weave*=.7; s.metal*=.6; } if (l.dim>.6) s.weave*=.8; }
    Taste t; { Luck d(w.people^0x7a57e5ull); t.cover=d.roll(.1,1); t.length=d.roll(); t.flare=d.roll(); t.layers=d.roll(); t.sleeve=d.roll(); t.adorn=d.roll(); t.bright=d.roll(); t.loose=d.roll(); t.trim=d.roll(); t.motif=int(d.roll(0,8)); const double hue=d.roll(0,6.2832), apart=d.roll(1.2,3.6); const auto paint=[](double h, double sat, double v) { return V{v*(1-sat+sat*(.5+.5*std::cos(h))),v*(1-sat+sat*(.5+.5*std::cos(h-2.0944))),v*(1-sat+sat*(.5+.5*std::cos(h+2.0944)))}; }; const double sat=d.roll(.45,.90), sat2=d.roll(.35,.85); const double deep=d.roll(.16,.62), deep2=d.roll(.14,.58); t.dye=paint(hue,sat,deep); t.second=paint(hue+apart,sat2,deep2); for (auto& r:t.of) for (double& v:r) v=std::pow(d.roll(),2.)*.55; }
    // ---- the one of them who wears it
    const bool child=w.guise==13, old=w.guise==12, woman=w.guise==11; { Luck d(w.people^(0x51feull*std::uint64_t(w.guise))); const auto lean=[&](double& v, double by) { v=std::clamp(v+d.roll(-by,by),0.,1.); }; lean(t.length,.30); lean(t.flare,.30); lean(t.layers,.30); lean(t.sleeve,.25); lean(t.loose,.2); if (woman) { t.flare=std::min(1.,t.flare+.12); t.adorn=std::min(1.,t.adorn+.12); } if (old) { t.cover=std::min(1.,t.cover+.35); t.length*=.35; t.layers=std::min(1.,t.layers+.35); t.adorn=std::min(1.,t.adorn+.15); } if (child) { t.layers*=.4; t.length=std::max(t.length,.55); t.adorn*=.4; } }
    const auto have=wares(w,l,s); const Weigher q(w,l,s,t,have); const Cut cut=best(q,w.people^(0xc07ull*std::uint64_t(w.guise)),out.score); std::array<double,8> bare{}, worn{}; (void)q.score(Cut{},&bare); (void)q.score(cut,&worn); const auto all=q.wrap(cut,true); out.kg=all.kg; out.hours=all.hours;

    // ---- colours: what the stuff is by itself, and what the dye pot makes of it
    Luck dye(w.people^0xd1ea5ull), own(w.people^(0x0d9eull*std::uint64_t(w.guise+3))); const double pale=dye.roll(.85,1.25), brown=dye.roll(.7,1.35), full=std::clamp((.30+.70*s.dye)*(.45+.55*t.bright),.25,.92)*(l.dim>.6 ? .6 : 1); const int which=int(dye.roll(0,3)); const bool swap_=own.is(.45);
    const auto stuff=[&](int ware, double mm, int role) { const Ware& a=have[std::size_t(ware)]; Stuff o; o.kind=a.kind; o.thick=mm*1e-3; o.weight=mm*1e-3*a.dense; o.stiff=std::clamp(a.stiff*(.55+.45*mm/std::max(.1,.5*(a.thinMm+a.thickMm))),.05,1.); o.warm=a.warm*mm; o.tight=a.tight; const bool hide=a.kind==Stuff::Leather || a.kind==Stuff::Fur || a.kind==Stuff::Film; V k=a.colour*(hide ? brown : pale); k=k*own.roll(.90,1.08); const double most=std::max({k.x,k.y,k.z}); if (most>.74) k=k*(.74/most); if (!hide) { const bool strong=role==which || (role==3 && t.bright>.35); k=dyed(k,(role+int(swap_))%2 ? t.second : t.dye,strong ? full : full*.52); } o.colour=k; return o; };
    const V trim=dyed({.62,.55,.42},t.dye,std::max(.55,full)), second=dyed({.55,.48,.36},t.second,std::max(.45,full)); c.trim=trim; c.leather=V{.27,.145,.070}*brown*.92; c.cloth=dyed({.62,.55,.42},t.second,full*.3); c.motif=t.motif; if (s.metal>.42) c.metal=s.metal>.80 ? V{.60,.61,.64} : s.metal>.60 ? V{.68,.50,.22} : V{.62,.34,.20};
    // ---- how the head gets in, and what holds the front
    const bool narrow=w.head>.092, metal=s.metal>.42; const auto fasten=[&](Piece& p, bool open) { const auto& of=p.of; int way=of.kind==Stuff::Linen || of.kind==Stuff::Film ? (metal && t.adorn>.55 ? 3 : 1) : of.kind==Stuff::Leather ? (metal && s.metal>.6 ? 5 : t.trim>.5 ? 4 : 2) : 2; if (way==3) way=1; p.close=way; p.closes=way==4 ? 5 : way==1 ? 3 : 3+int(t.trim*2.99); if (!open) { p.closes=way==4 ? 4 : 2; } };
    const double waistHeld=l.gravityG>1.6 || w.fat>.6 ? .6 : 1;
    Piece shirt, legs, over, boot;
    if (cut.boots.on) { boot.part=Piece::Shank; boot.layer=-1; boot.of=stuff(cut.boots.ware,cut.boots.mm,4); boot.of.stiff=.8; boot.top=cut.boots.hem; boot.hem=.0; boot.ease=.22; boot.trim=trim; c.boots=w.feet; c.pieces.push_back(boot); }
    if (cut.shirt.on) { shirt.of=stuff(cut.shirt.ware,cut.shirt.mm,0); shirt.trim=trim; shirt.hem=cut.shirt.hem; shirt.sleeve=cut.shirt.sleeve<.12 ? 0 : std::min(.97,cut.shirt.sleeve); shirt.ease=cut.shirt.ease; shirt.flare=cut.shirt.flare*ramp(2.6,1.2,cut.shirt.hem)+.10; shirt.sleeveEase=cut.shirt.ease*(.7+.5*t.loose); shirt.cuff=shirt.sleeve>.8 && t.flare<.62; shirt.sleeveFlare=shirt.cuff ? 0 : t.flare*1.1*ramp(.3,.9,shirt.sleeve); shirt.scoop=l.meanC>18 ? .02+.03*t.trim : .008; shirt.neck=.040; shirt.stitch=t.trim>.45 && shirt.of.kind!=Stuff::Leather; shirt.band=!shirt.stitch && t.trim>.30 ? 1+int(t.trim*4) : 0;
        if (w.sac) { shirt.top=3.55; shirt.sleeve=0; } else if (narrow) { shirt.open=.05; fasten(shirt,true); } else if (t.trim>.35) fasten(shirt,false); if (cut.legs.on && shirt.hem>2.15) { shirt.hem=2.55; shirt.stitch=shirt.band=0; } }
    if (cut.legs.on) { legs.part=Piece::Legs; legs.layer=1; legs.of=stuff(cut.legs.ware,cut.legs.mm,1); legs.of.stiff*=.7; legs.trim=trim; legs.top=3; legs.hem=cut.legs.hem; legs.ease=.10+.60*cut.legs.ease; legs.flare=t.flare>.75 ? .4 : 0; legs.taper=legs.flare>0 ? 0 : .7; legs.cuff=t.loose>.45 || cut.boots.on; if (cut.boots.on) legs.hem=std::max(legs.hem,cut.boots.hem-.04); legs.band=!legs.cuff && t.trim>.6 ? 2 : 0; }
    if (cut.shirt.on) { shirt.layer=cut.legs.on && shirt.hem==2.55 ? 0 : 2; if (shirt.layer==2 || !cut.legs.on) shirt.girt=waistHeld>.8 ? 3 : -1; c.pieces.push_back(shirt); } if (cut.legs.on) c.pieces.push_back(legs);
    if (cut.over.on) { over.layer=3; over.of=stuff(cut.over.ware,cut.over.mm,2); over.trim=trim; over.hem=cut.over.hem; over.ease=.10+cut.over.ease*.45; over.flare=cut.over.flare*.7; over.neck=.046; if (cut.cape) { over.part=Piece::Cape; over.ease=.14+.3*cut.over.ease; if (t.layers>.35 || narrow || cut.over.hem<2.9) { over.open=t.trim>.6 && l.rainMm>1200 ? .08 : .25+.3*t.loose; over.close=metal ? 5 : 2; over.closes=1; } over.fringe=over.of.kind==Stuff::Wool && t.trim>.4; } else { over.open=l.meanC<4 || w.guise==12 ? .05 : .05+.33*t.loose; over.sleeve=cut.over.sleeve<.25 ? 0 : cut.over.sleeve; over.sleeveEase=.35; over.scoop=.02; fasten(over,true); if (over.open>.22) over.closes=std::min(over.closes,2); if (over.hem<2.9 && over.open<.22) over.girt=3; } over.stitch=over.of.kind!=Stuff::Leather && over.of.kind!=Stuff::Fur && t.trim>.55; c.pieces.push_back(over); }
    if (cut.cowl && !w.braids && !w.sac) { Piece k; k.part=Piece::Cowl; k.layer=5; k.of=stuff(cut.cowlWare,std::min(3.,cut.cowlMm),3); k.of.stiff*=.6; k.trim=second; k.ease=.2+.4*t.loose; k.length=.10+.06*t.layers; k.scoop=t.layers>.5 ? 1 : 0; k.fringe=t.trim>.55 && k.of.kind==Stuff::Wool; c.pieces.push_back(k); }
    // A cloth round the hips where nothing else is worn there: the belt and what it carries would rub.
    const bool below=cut.legs.on || (cut.shirt.on && cut.shirt.hem<2.2) || (cut.over.on && !cut.cape && cut.over.hem<2.0); if (!below && t.cover>.22) { Piece k; k.part=Piece::Skirt; k.layer=1; int i=w.swim>.5 && have[5].there>.2 ? 5 : have[3].there>.3 && (w.dig+w.hunt+l.gravityG>1.3) ? 3 : have[0].there>0 ? 0 : 3; k.of=stuff(i,std::min(2.,.5*(have[std::size_t(i)].thinMm+have[std::size_t(i)].thickMm)),1); k.trim=trim; k.top=3; k.hem=1.15+.75*t.length; k.ease=.16+.2*t.loose; k.flare=.35+.8*t.flare; k.stitch=t.trim>.4 && i!=3; k.fringe=t.trim>.65 && i!=3; k.girt=3; c.pieces.push_back(k); }

    // ---- what is carried: worth to the work against its weight, as long as the back bears it
    struct Thing { int kind; double worth, kg; int back; V colour; }; Luck g(w.people^(0x6ea2ull*std::uint64_t(w.guise+1))); const double thirst=ramp(8,30,l.meanC)*(.5+.5*l.dry)+.5*l.dry; const V hide=c.leather*1.15; std::vector<Thing> things{
        {4,.35+.7*w.hunt+.35*w.climb+.3*w.dig,.45,0,c.leather*.8},{1,.25+.5*w.dig+.7*w.browse+.2*w.night,1.0,0,hide},{0,.30+.3*w.fly+.2*w.night+.2*t.adorn,.3,0,hide*1.1},{0,.22+.25*w.dig,.3,0,c.leather},{have[3].there>.3 ? 2 : 3,.15+1.0*thirst*(1-.8*w.swim),1.4,0,have[3].there>.3 ? hide*1.2 : V{.66,.46,.22}},{6,.05+.95*w.climb+.35*w.dig,1.1,0,{.6,.5,.3}},{5,.05+.75*w.run*(l.meanC<20 ? 1. : .5)+.3*l.dry,1.6,1,dyed({.45,.38,.28},t.second,full)},{7,.02+.75*w.hunt+.6*w.night*l.dim+.2*s.metal,.35,2,c.leather},{8,.02+.55*w.night+.35*s.metal*w.dig+.45*w.fly,.8,2,hide*.9}};
    for (auto& k:things) k.worth*=g.roll(.55,1.45); std::stable_sort(things.begin(),things.end(),[](const Thing& a, const Thing& b) { return a.worth/std::sqrt(a.kg)>b.worth/std::sqrt(b.kg); }); const double may=(child ? .25 : old ? .55 : 1)*w.massKg*.052/std::max(.4,l.gravityG)*(w.fly>0 ? .5 : 1); double kg=0; const double at[]{-.95,1.08,-1.75,1.85,-.35}; std::size_t place=own.is(.5) ? 1 : 0; int hung=0, crossed=0; bool chestTaken=false, backTaken=w.tail>.12 || w.wings>0; std::vector<Bag> bags;
    for (const auto& k:things) { if (kg+k.kg>may || k.worth<.26) continue; if (k.back==1) { if (backTaken) continue; backTaken=true; bags.push_back({k.kind,3.14159,1,0,k.colour}); ++crossed; } else if (k.back==2) { if (chestTaken || cut.cowl) continue; chestTaken=true; bags.push_back({k.kind,k.kind==8 ? .0 : 0,.95,0,k.colour}); ++crossed; } else { if (hung>=4) continue; bags.push_back({k.kind,at[(place+std::size_t(hung))%5],g.roll(.88,1.12),0,k.colour}); ++hung; } kg+=k.kg; }
    c.bags=bags; const double wide=std::clamp(.011+.012*std::sqrt(kg*l.gravityG/4)+.006*t.trim,.013,.034); const bool plait=!metal && t.trim>.45; const bool belted=cut.shirt.on || below || hung || t.cover>.22; if (belted) c.straps.push_back({0,wide,metal,plait,plait ? second : c.leather*.85}); if (crossed || kg*l.gravityG>3.2 || waistHeld<.8 || (w.sac && cut.shirt.on)) { c.straps.push_back({1,std::max(.014,wide*.85),metal,false,c.leather*.95}); if (kg*l.gravityG>6 || waistHeld<.8 || (w.sac && cut.shirt.on)) c.straps.push_back({2,std::max(.014,wide*.85),metal,false,c.leather*.95}); } if (w.climb>.7 && !child && cut.legs.on) { c.straps.push_back({4,.013,false,false,c.leather}); c.straps.push_back({5,.013,false,false,c.leather}); }
    // ---- what is only for the eyes of others
    if (!child && !w.sac && t.adorn>.30 && (!cut.cowl || w.braids)) c.jewels.push_back({0,t.adorn,.8+.4*t.adorn,24+int(t.adorn*22),creature::mix(V{.74,.66,.48},second,t.bright*.5),trim}); if (!child && t.adorn>.62 && !chestTaken && (old || own.is(.5))) c.jewels.push_back({1,0,.7+.5*t.adorn,1,{.6,.5,.3},second}); if (cut.over.on && metal && t.adorn>.4 && !cut.cowl) c.jewels.push_back({5,own.is(.5) ? 1. : -1.,1,1}); if (!child && cut.shirt.sleeve<.6 && t.adorn>.45) c.jewels.push_back({2,0,1,1+int(t.adorn*3.5),c.metal.x>0 ? c.metal : trim,second}); if ((w.climb>.5 || w.dig>.5) && cut.shirt.sleeve<.5 && have[3].there>.3) { Piece k; k.part=Piece::Cuff; k.layer=1; k.of=stuff(3,1.6,2); k.top=.95; k.hem=.62; k.ease=.10; c.pieces.push_back(k); }

    // ---- why
    const auto cloth=[&](int ware) { static const char* n[]{"ткань из стеблей","шерстяная ткань","войлок","кожа","мех","рыбья кожа"}; return std::string(n[ware]); }; const double morning=l.meanC-l.swingK, noon=l.meanC+.8*l.swingK;
    if (!cut.shirt.on && !cut.over.on && !cut.legs.on) say("Одежды почти нет",w.fur>.5 ? "своей шерсти хватает и в самое холодное утро, "+num(morning)+" °C" : w.swim>.5 ? "мокрая ткань тянет вниз и не сохнет" : "утром здесь "+num(morning)+" °C, и работа греет сама");
    else if (bare[0]>1.2*worn[0]+.3) say(cut.over.on && cut.shirt.on ? "Одежда в два слоя" : "Тёплая одежда","утром бывает "+num(morning)+" °C; верхнее снимают, когда работа согреет");
    if (cut.shirt.on && cut.shirt.hem<1 && bare[4]>worn[4]*1.5+.1) say("Длинное свободное платье","звезда жжёт, а под широкой тканью ходит воздух");
    else if (cut.legs.on && w.run+w.climb+w.dig>.6) say("Штаны","длинный подол мешал бы шагу");
    if (cut.over.on && have[std::size_t(cut.over.ware)].tight>.5 && bare[3]>.35) say("Верхнее из плотного","дождя выпадает "+num(l.rainMm)+" мм в год"); if (cut.cowl && l.dry>.4) say("Платок на шее","им закрывают лицо, когда ветер несёт пыль"); if (narrow && (cut.shirt.on || cut.over.on)) say("Одежда застёгивается спереди","через ворот такая голова не пройдёт");
    if (w.sac && cut.shirt.on) say("Горло и плечи открыты","горловой мешок раздувается, когда они говорят");
    if (w.arms>1 && cut.shirt.on && shirt.sleeve>0) say("Четыре рукава","по одному на каждую руку"); if (crossed && kg>.5) say("Ремень через плечо","на себе носят "+num(kg,1)+" кг, и плечо держит их лучше пояса"); else if (waistHeld<.8 && !c.straps.empty()) say("Ремни крест-накрест","на широком животе пояс не держится"); if (cut.boots.on && l.meanC<8) say("Сапоги","земля холодная большую часть года"); if (t.trim>.45) say("Узор по краю","его ткут отдельно, и по нему узнают своих"); (void)noon; (void)cloth;
    return out;
}
} // namespace aiverse::genesis::attire
