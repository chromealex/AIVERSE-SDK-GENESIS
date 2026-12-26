#pragma once
// GENESIS, who of a people wears what of it, and why (docs/selves.md). Attire.h finds the dress that suits a people best and Tailor.h sews all of it once; here each of them takes from that one dress what they
// can pay for, what the hour asks for and what their work bears. No engine and no meshes here: out come which pieces are off, how high a hem is, what colour each piece has and how worn it is.
//
//   1. Heat. A body gives off as much as it makes: skin of 33.5 degrees through cloth, own fat and hair and the still air round it (the balance of Attire.h). Who digs makes twice the heat of who sits, so the cape
//      comes off first; the old make less and feel cold first; no two feel the same air alike.
//   2. Rain. What keeps it out goes over all.
//   3. Work. A long hem catches the step and the spade: it is tucked up.
//   4. Means. Cloth is hours of work, so many of them wear out every year. A house has its share of such hours, as unequal as peoples of that kind are; who has less wears it longer, till it fades and is patched,
//      then goes without the dye, then without the finery, last without the cape. So the poor differ from the rich without a word about rank.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace aiverse::genesis::wardrobe {

/// The number every worn sheet of a body carries in the low digits of the alpha of its points (CreatureFile.h): the piece, 8 and more for what is sewn to it.
enum Role { Under, Legs, Skirt, Over, Cowl, Boots, kRoles, Sleeve=6, Fast=7, Sewn=8, Jewels=14, Edged=15, kNumbers=16 };      // Sleeve: of Under, Edged: what is sewn to its end; Fast: belts, cuffs and whatever never comes off
inline constexpr int kHangs=14;      // steps of how loose a point hangs
/// Alpha of a point that is worn, 14...253; 255 is skin.
inline int alpha(int number, double loose) { return 253-int(std::lround(std::clamp(loose,0.,1.)*kHangs))*kNumbers-std::clamp(number,0,kNumbers-1); }

/// Alphas no piece has: what is only there on bare feet, and the foot itself, which has the colour of the boot while one is on it.
inline constexpr int kToes=1, kFoot=2;

struct Garment {
    bool on=false, fixed=false, dyes=false, spare=false;      // fixed: it stays; spare: the wearer has a coat of its own all over and may go without
    float clo=0, tight=0, hours=0;               // clo: over the whole skin; tight: rain kept out; hours: of work a year to keep it whole
    float low=0, high=0;                         // metres of the body at rest: its hem, and how far up it may be taken
    std::array<float,3> made{1,1,1}, other{1,1,1}, plain{1,1,1};      // its colour on the body, in the other dye of the people, before the pot
};
/// All that the bodies of one kind have on.
/// A sleeve is measured along the arm: up is the way from wrist to shoulder of the arm on the side of x>0, the other one is its mirror. low, high: where it ends and where the elbow stops it, metres that way.
struct Arm { bool on=false; float low=0, high=0; std::array<float,3> up{0,1,0}; };
struct Wardrobe { bool any=false; float heat=53, own=.7f; std::array<Garment,kRoles> of; Arm sleeve; };      // heat: watts of a square metre at rest; own: clo of still air, fat and hair

/// As the name of a material of the model, the way the scene is told of dyes and hides.
inline std::string say(const Wardrobe& w) {
    if (!w.any) return {}; std::string o="wear"; const auto put=[&](double v) { char t[24]; std::snprintf(t,sizeof t," %.4g",std::isfinite(v) ? v : 0.); o+=t; }; put(w.heat); put(w.own);
    for (int i=0;i<kRoles;++i) if (const auto& g=w.of[std::size_t(i)];g.on) { put(i); put(g.fixed+2*g.dyes+4*g.spare); for (double v:{g.clo,g.tight,g.hours,g.low,g.high}) put(v); for (const auto* c:{&g.made,&g.other,&g.plain}) for (float v:*c) put(v); } if (const auto& a=w.sleeve;a.on) { put(Sleeve); put(0); put(a.low); put(a.high); for (float v:a.up) put(v); } return o;
}
inline bool read(const std::string& name, Wardrobe& w) {
    if (name.rfind("wear ",0)!=0) return false; const char* at=name.c_str()+5; bool good=true; const auto next=[&] { char* end=nullptr; const float v=std::strtof(at,&end); good=good && end!=at && std::isfinite(v); at=end; return v; };
    Wardrobe o; o.heat=next(); o.own=next(); while (good && *at) { const int i=int(next()), how=int(next()); if (!good || i<0 || i>Sleeve) return false; if (i==Sleeve) { auto& a=o.sleeve; a.on=true; a.low=next(); a.high=next(); for (float& v:a.up) v=next(); continue; } auto& g=o.of[std::size_t(i)]; g.on=true; g.fixed=how&1; g.dyes=how&2; g.spare=how&4; for (float* v:{&g.clo,&g.tight,&g.hours,&g.low,&g.high}) *v=next(); for (auto* c:{&g.made,&g.other,&g.plain}) for (float& v:*c) v=next(); }
    if (!good || !(o.heat>0) || !(o.own>0)) return false; o.any=true; w=o; return true;
}

/// Who dresses, and for what.
struct Need {
    bool on=false; float airC=15, rain=0;        // the hour they went out
    float work=.4f, life=.4f;                    // work: 0 sits, 1 digs; life: age as a share of a whole one
    float means=1; bool child=false;             // hours of cloth their house can give, of what one house has in the mean
    std::uint32_t house=0, self=0;
    bool operator==(const Need&) const=default;
};
/// What is on. off: a bit for every number of Role that is not to be seen; hem: metres at rest below which a piece ends; tint: what the colours of the body are multiplied by; worn: 0 new, 1 threadbare.
struct Worn { std::uint32_t off=0; std::array<float,4> hem{-1e3f,-1e3f,-1e3f,-1e3f}; float sleeve=-1e3f; std::array<std::array<float,3>,kRoles> tint; float worn=0, dirt=0, clo=0, lasts=1; Worn() { for (auto& t:tint) t={1,1,1}; } bool has(int role) const { return !(off>>role&1); } };

inline double dice(std::uint32_t a, std::uint32_t b) { std::uint64_t z=(std::uint64_t(a)<<32|b)+0x9e3779b97f4a7c15ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return (double((z^z>>31)>>11)+.5)*0x1p-53; }
inline double bell(std::uint32_t a, std::uint32_t b) { return std::clamp(std::sqrt(-2*std::log(dice(a,2*b)))*std::cos(2*3.14159265358979*dice(a,2*b+1)),-3.,3.); }

/// How far the logarithms of what houses own lie apart, from how unequal they are: a bell curve of logarithms with that index of Gini.
inline double apart(double gini) { double lo=0, hi=4; for (int i=0;i<40;++i) { const double m=(lo+hi)/2; (std::erf(m/2)<gini ? lo : hi)=m; } return lo; }
// GIVEN(unequal): the index of Gini of 21 small peoples, Borgerhoff Mulder and others 2009, table 2: .25 who gather, .27 who garden, .42 who herd, .48 who plough.
inline constexpr double kGathers=.25, kGardens=.27, kPloughs=.48;
/// Means of a house from its place among the others, 0 the poorest, 1 the richest. The mean of all is 1.
inline double means(double place, double gini) { const double s=apart(gini), p=std::clamp(place,.004,.996); double lo=-3, hi=3; for (int i=0;i<30;++i) { const double m=(lo+hi)/2; (.5*(1+std::erf(m/std::sqrt(2.)))<p ? lo : hi)=m; } return std::exp(s*lo-s*s/2); }

// GIVEN(dye-hours): gathering, boiling and dipping cost three tenths of what the cloth has cost, borders and beads two tenths of a dress. GIVEN(threadbare): mended cloth holds two and a half times as long as cloth worn whole.
inline constexpr double kDye=.30, kFinery=.20, kThreadbare=2.5;

inline Worn dress(const Wardrobe& w, const Need& n) {
    Worn o; if (!w.any || !n.on) return o; const auto G=[&](int i) -> const Garment& { return w.of[std::size_t(i)]; }; std::array<bool,kRoles> has{}, dyed{}; for (int i=0;i<kRoles;++i) { has[std::size_t(i)]=G(i).on; dyed[std::size_t(i)]=G(i).on && G(i).dyes; } bool fine=true;
    // ---- what the house can pay for: every year as many hours as wear out
    const auto cost=[&] { double c=0; for (std::size_t i=0;i<kRoles;++i) if (has[i]) c+=w.of[i].hours*(1+kDye*dyed[i]); return c*(1+kFinery*fine); }; const double funds=std::max(cost()*double(n.means),1e-6); const auto lasts=[&] { return cost()/funds; };
    static constexpr int last[]{Boots,Legs,Cowl,Under,Skirt,Over}; if (lasts()>1.6) fine=false; for (int i:last) if (lasts()>1.35) dyed[std::size_t(i)]=false;      // the dye is saved first where nobody sees it
    const bool below=has[Under] || has[Legs] || has[Skirt]; for (int i:{Cowl,Over}) if (lasts()>kThreadbare && !G(i).fixed && (i!=Over || below)) has[std::size_t(i)]=false; o.lasts=float(std::clamp(lasts(),.35,kThreadbare));
    // ---- what the hour asks for
    // GIVEN(own-warmth): two of three feel the air within two degrees of the mean, nobody more than the 3.5 degrees that are taken for the edge of comfort (ASHRAE 55).
    const double feels=n.airC+std::clamp(2*bell(n.self,1),-3.5,3.5), made=w.heat*(1.15+1.3*n.work)*(1-.25*std::clamp((n.life-.6)/.4,0.,1.)), asks=(33.5-feels)/(.155*std::max(made,10.)); double have=w.own; std::array<bool,kRoles> on=has;
    for (int i:{Under,Legs,Skirt,Boots}) if (on[std::size_t(i)]) have+=G(i).clo; if (on[Legs] && on[Skirt] && !G(Skirt).fixed && (have-asks>.35 || n.work>.8)) { on[Skirt]=false; have-=G(Skirt).clo; }      // over breeches it is for warmth
    // Whom their own fur keeps warm wears cloth to be seen in: the more of it the more hours it has cost, the less the harder the work and the warmer it is.
    const auto shown=[&](int i) { return dice(n.self,15+unsigned(i))<std::min(.15+.35*double(n.means),.85)*(1-.6*n.work)*std::exp(-G(i).clo*std::max(0.,have+G(i).clo-asks)/.12); };
    const bool wet=n.rain>.15; if (on[Over] && !G(Over).fixed && below) on[Over]=asks>have+.5*G(Over).clo || (wet && G(Over).tight>.3 && n.work<.95) || shown(Over); if (on[Over]) have+=G(Over).clo;
    if (on[Cowl] && !G(Cowl).fixed) on[Cowl]=asks>have || wet || shown(Cowl); if (on[Cowl]) have+=G(Cowl).clo; o.clo=float(have-w.own);
    // GIVEN(barefoot): on warm dry ground a third of those of middling means walk in boots, more where they dig; by how hard their soles are.
    if (on[Boots] && !G(Boots).fixed && have-asks>.1 && !wet && dice(n.self,19)>=std::clamp(.35*double(n.means)+.4*(n.work-.4),.05,.95)*(n.child ? .3 : 1)) { on[Boots]=false; have-=G(Boots).clo; o.clo=float(have-w.own); }
    if (on[Under] && G(Under).spare) { have-=G(Under).clo; on[Under]=asks>have+.5*G(Under).clo || (wet && G(Under).tight>.3) || shown(Under); if (on[Under]) have+=G(Under).clo; o.clo=float(have-w.own); }
    const bool beads=fine && !n.child && dice(n.self,11)<.25+.35*n.means && n.work<.85;
    // ---- hems: out of the way of work and heat, short where cloth is dear, a child's as long as it was last year
    const double tuck=.55*std::clamp((n.work-.5)/.4,0.,1.)+.35*std::clamp(std::min(have-asks,have-w.own)/.8,0.,1.), dear=.35*std::clamp((o.lasts-1.2)/1.3,0.,1.), grown=n.child ? .30*dice(n.self,12) : 0; for (int i:{Under,Legs,Skirt,Over}) { const auto& g=G(i); if (!on[std::size_t(i)] || g.fixed || g.high<=g.low) continue; const double up=std::clamp((i==Legs ? .6 : 1)*(tuck*(.7+.6*dice(n.self,20+unsigned(i)))+dear+grown)+.10*bell(n.self,30+unsigned(i)),0.,.85); if (up>.03) o.hem[std::size_t(i)]=float(g.low+(g.high-g.low)*up); }
    // Sleeves are rolled up for the same reasons, by whole turns of a hand's breadth: nobody rolls up a finger.
    if (const auto& a=w.sleeve;a.on && on[Under] && a.high>a.low) { const double up=std::clamp((.55*std::clamp((n.work-.5)/.4,0.,1.)+.60*std::clamp((have-asks)/.5,0.,1.))*(.6+.8*dice(n.self,26))+.6*dear+grown+.12*bell(n.self,36),0.,1.); if (up>.2) { o.sleeve=float(a.low+(a.high-a.low)*std::round(up*4)/4); o.off|=1u<<Edged; } }
    // ---- colours: every dip takes the same share of the light (Beer and Lambert), so deep is how often it went into the pot. Cloth of a house comes out of one pot, and the wool of its own beasts. A people has two dyes; one after the other they make a third, and iron in the water makes the first dull and dark
    for (unsigned i=0;i<kRoles;++i) { const auto& g=w.of[i]; if (!g.on) continue; const bool own=dice(n.self,40+i)<.35; const std::uint32_t who=own ? n.self : n.house; const double age=o.lasts*dice(n.self,50+i), fade=1-std::exp(-1.1*age); if (i==Under || (i==Over && on[Over])) o.worn=float(std::clamp(age/kThreadbare,0.,1.)*std::clamp(o.lasts-.4,0.,1.));
        // GIVEN(fleece): undyed cloth of one land goes from less than half as bright to twice: bast bleached or not, beasts white, grey and brown.
        const double pale=std::exp(.42*bell(who,60+i)+.05*bell(n.self,70+i)), warm=.06*bell(who,80+i); const int pot=int(6*dice(who,90+i)); const double deep=std::clamp((.55+.45*n.means)*(.6+.8*dice(who,100+i)),.35,2.4);
        for (std::size_t c=0;c<3;++c) { const double plain=std::min(.80,g.plain[c]*pale*(c==0 ? 1+warm : c==2 ? 1-warm : 1)), a=g.made[c], b=g.other[c]; double k=plain; if (g.dyes && dyed[i]) { const double grey=.3*a+.7*(.3*g.made[0]+.6*g.made[1]+.1*g.made[2]), dye=pot<2 ? b : pot==2 ? a*b/std::max(.05,double(g.plain[c])) : pot==3 ? .42*grey : a; k=plain*std::pow(std::min(dye/std::max(plain,.02),1.6),deep); k+=(plain*1.08-k)*.55*fade; } else if (g.dyes) k*=1+.15*fade; else k=a*std::exp(.22*bell(who,60+i)+.04*bell(n.self,70+i))*(1+.2*fade);
            o.tint[i][c]=float(std::clamp(std::max(k,.012)/std::max(double(g.made[c]),.012),.05,4.)); } }
    for (unsigned i=0;i<kRoles;++i) { if (!on[i]) o.off|=1u<<i|1u<<(Sewn+i); } if (!on[Under]) o.off|=1u<<Sleeve|1u<<Edged; if (!beads) o.off|=1u<<Jewels;
    o.dirt=float(std::clamp(.10+.55*n.work*(.6+.8*n.rain)+.25*n.child*dice(n.self,13)+.15*(o.lasts-1),0.,1.)); return o;
}
/// Three numbers of 0...4 as one that a float holds whole.
inline float packed(const std::array<float,3>& c) { std::uint32_t v=0; for (float x:c) v=v<<8|std::uint32_t(std::lround(std::sqrt(std::clamp(x,0.f,4.f)/4)*255)); return float(v); }

/// A direction as one number that a float holds whole.
inline float pointed(const std::array<float,3>& d) { std::uint32_t v=0; for (float x:d) v=v<<8|std::uint32_t(std::lround((std::clamp(x,-1.f,1.f)*.5f+.5f)*254)); return float(v); }

} // namespace aiverse::genesis::wardrobe
