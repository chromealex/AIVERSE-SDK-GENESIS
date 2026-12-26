#pragma once
// GENESIS, what somebody brings home by hand: how much at once, in what, and on which part of the body. Nothing here is called a jar, a basket or a yoke: there is a load that runs out, falls
// through or does not, a body with a back and hands of its own, a way to go, and stuffs that cost hours. What brings a kilogram home for the fewest hours stays (docs/borne.md).
//
//   const auto k=borne::seek(borne::porter(tale,year),Load::Water);      // k.any; k.b: Burden; k.hours a kilogram; k.why: what the next best way costs
//   const auto all=borne::years(tale);                                    // from which year on which burden, for every load (BorneWays.h)
//   borne::told(k,ru);
//
//   the body   a kilogram in the hands costs nearly twice what it costs on the back, on the head or on a pole; what is far from the middle of the body more; near the limit of the arms one rests
//   the load   water asks for walls without a gap and slops out of a wide mouth; earth and roots fall through nothing finer than a weave; wood holds together with a cord
//   the wall   as thick as its stuff must be to bear the load where a hand lifts it, and no thinner than hands can make it
//   the need   nobody brings more than the house uses in a day; and who has a net has pumps and carts for the rest: then it is not borne by hand any more
#include "BorneWays.h"
#include "LaterTale.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <string>

namespace aiverse::genesis::borne {
using goods::Make; using hollows::Moves;
/// One who brings something, as plain numbers.
struct Porter {
    Moves moves=Moves::Walks; double kg=65, highM=1.7, wideM=.45, longM=.3, mps=1.3, mostKg=22, g=9.81, watts=100, heads=6; int hands=2; double grip=1; bool fire=true, net=false; double year=0;      // mostKg: what one bears all day; heads: of a house
    std::array<goods::Stuff,goods::kMakes> stuff{}; std::array<double,goods::kMakes> hoursKg{};      // hoursKg 0: they have none
    bool stands() const { return moves==Moves::Walks && highM>2*longM; }                      // upright: a head over the middle of the body
};
struct Kept { bool any=false; Burden b; double hours=1e9, next=1e9, vesselKg=0, emptyKg=0; };      // hours: for a kilogram brought; next: by the best way of another kind; emptyKg: what is carried out

// GIVEN(bearing): what a kilogram costs who walks, against one of the own body: 1.9 in the hands, 1.05 on the back, 1.2 on the head, 1.1 on a shoulder or on a pole with two ends (Soule and Goldman 1969); hung below wings 2.2, drawn through water .3, on a level back 1. How much more than for a whole day one bears for a short way: hands .9, back 1.6, head 1.2, shoulder 1.4, pole 1.6, wings .8, water 6, a level back 1.8. Seconds to take it up and set it down: 10, 50, 40, 25, 40, 10, 20, 60.
struct Way { double costs, most, seconds; }; inline constexpr std::array<Way,int(By::count)> kWays{{{1.9,.9,10},{1.05,1.6,50},{1.2,1.2,40},{1.1,1.4,25},{1.1,1.6,40},{2.2,.8,10},{.3,6,20},{1,1.8,60}}};
// GIVEN(loads): metres to go, kilograms in a cubic metre as it lies, and how much a house of so many uses a day: water 15 litres a head of our weight, half of it to wash; wood 5 kg a head. By the places of wells and fields in the town, once Dwellers.h tells how far it was.
struct Bulk { double metres, dense; bool wet, fine; }; inline constexpr std::array<Bulk,kLoads> kBulk{{{250,1000,true,true},{900,560,false,true},{1500,330,false,false},{45,1400,false,true},{140,1500,false,false}}};
namespace detail {
// GIVEN(vessels): which stuffs can be a stiff wall, a soft one or a weave, how thin hands can make it, what share of the wall a weave fills, and that a vessel in daily use lasts a tenth of what the stuff lasts in a house, but three years at most where it is brittle.
struct Skin { Make of; In in; double thin, fills; bool fire, brittle; };
inline constexpr std::array<Skin,16> kSkins{{{Make::Timber,In::Pot,.010,1,false,false},{Make::Bone,In::Pot,.003,1,false,true},{Make::Earth,In::Pot,.0045,1,true,true},{Make::Living,In::Pot,.006,1,false,false},{Make::Glass,In::Pot,.003,1,true,true},{Make::Iron,In::Pot,.0008,1,true,false},{Make::Copper,In::Pot,.0010,1,true,false},{Make::Light,In::Pot,.0010,1,true,false},
    {Make::Hide,In::Bag,.0018,1,false,false},{Make::Film,In::Bag,.0004,1,false,false},{Make::Thread,In::Bag,.0010,.6,false,false},{Make::Reed,In::Weave,.007,.55,false,false},{Make::Timber,In::Weave,.009,.45,false,false},{Make::Thread,In::Weave,.003,.25,false,false},{Make::Iron,In::Weave,.002,.2,true,false},{Make::Carbon,In::Bag,.0004,.6,false,false}}};
inline double cube(double x) { return x>0 ? dmath::pow(x,1/3.) : 0; }
}

/// The best way to bring this load, or none.
inline Kept seek(const Porter& p, Load load) {
    using namespace detail; Kept best; const auto& L=kBulk[std::size_t(load)]; const bool sea=p.moves==Moves::Swims, air=p.moves==Moves::Flies || p.moves==Moves::Floats; const auto has=[&](Make k) { return p.hoursKg[std::size_t(k)]>0; }; const auto price=[&](Make k) { return p.hoursKg[std::size_t(k)]; }; const auto of=[&](Make k) -> const goods::Stuff& { return p.stuff[std::size_t(k)]; };
    if (p.moves==Moves::Stays || (load==Load::Water && sea) || (load==Load::Fuel && (!p.fire || sea))) return best; if (p.net && load!=Load::Food) return best;      // GIVEN(pumps): with a net water, fuel and building stuff come by pump and cart; food is still brought from the store
    const double small=dmath::pow(p.kg/65,.75), need=load==Load::Water ? 15*small*p.heads : load==Load::Food ? p.watts*86400/6e6*p.heads : load==Load::Fuel ? 5*small*p.heads : 1e9;
    // What a house is made of: wood where it grows, otherwise what is dug.
    const Make holds=load==Load::Fuel ? has(Make::Timber) ? Make::Timber : Make::Reed : load==Load::Build ? has(Make::Timber) ? Make::Timber : has(Make::Reed) ? Make::Reed : Make::Flint : load==Load::Food ? Make::Reed : Make::Earth; if ((load==Load::Fuel || (load==Load::Build && holds!=Make::Flint)) && !has(holds)) return best; const bool longs=load==Load::Fuel || (load==Load::Build && holds!=Make::Flint);
    const double dense=load==Load::Build && longs ? of(holds).dense*.6 : L.dense, away=air ? 2*L.metres : L.metres, there=away/std::max(p.mps,.1)/3600, H=p.highM; Make cord=Make::Thread; double tie=1e9; for (Make k:{Make::Reed,Make::Hide,Make::Thread,Make::Living}) if (has(k) && price(k)<tie) { tie=price(k); cord=k; }
    const auto weigh=[&](By by, In in, Make m, double kg, double r, double h, double wall, double neck, double own, double make, double lasts, double pole, int many) {
        const auto& w=kWays[std::size_t(by)]; const double all=kg+own, out=by==By::Back ? r/(.2*H) : by==By::Hands ? r/(.12*H) : 0, load_=all/(p.mostKg*w.most*(by==By::Hands ? p.grip : 1)), top=by==By::Head ? 1+h/(.35*H) : 1; if (load_>2) return;
        const double lost=L.wet ? .20*neck*neck*(by==By::Head || by==By::Back ? .7 : 1) : 0, fill=L.wet ? 1+.25/(neck*neck) : 1, walk=there*(1+(1+w.costs*all/p.kg*(1+.5*out)*top)*(1+load_*load_*load_)+w.costs*own/p.kg), hours=(walk+(w.seconds*fill+(in==In::Tied ? 60 : 20))/3600+make/(lasts*365*2))/(kg*(1-lost));
        const bool other=best.any && (best.b.by!=std::uint8_t(by) || best.b.in!=std::uint8_t(in)); if (hours<best.hours) { if (other) best.next=best.hours; best.any=true; best.hours=hours; best.vesselKg=own; best.emptyKg=own; best.b={float(p.year),float(kg),float(r),float(h),float(wall),float(pole),std::uint8_t(load),std::uint8_t(by),std::uint8_t(in),std::uint8_t(m),1,std::uint8_t(std::clamp(neck*100,1.,100.)),std::uint8_t(std::clamp(many,1,255)),std::uint8_t(holds)}; } else if (hours<best.next && (best.b.by!=std::uint8_t(by) || best.b.in!=std::uint8_t(in))) best.next=hours; };
    const bool hands=p.hands>0; for (int b=0;b<int(By::count);++b) { const By by=By(b); if (sea!=(by==By::Tow) || air!=(by==By::Under)) continue; if ((by==By::Hands || by==By::Shoulder || by==By::Yoke) && !hands) continue; if ((by==By::Head || by==By::Shoulder || by==By::Yoke || by==By::Back) && !p.stands()) continue; if (by==By::Top && p.stands()) continue; const bool strap=by!=By::Hands && by!=By::Head && by!=By::Shoulder; if (strap && tie>1e8) continue;
        double beam=0, beamKg=0; Make stick=Make::Timber; if (by==By::Yoke) { double least=1e9; for (Make k:{Make::Timber,Make::Bone,Make::Living,Make::Light}) if (has(k) && price(k)<least) { least=price(k); stick=k; } if (least>1e8) continue; beam=.8*H; }
        for (double part:{.12,.2,.3,.45,.65,.9,1.2,1.6,2.2,4.,8.}) { const double kg=std::min(p.mostKg*part,need); const int two=by==By::Yoke ? 2 : 1;
            if (beam>0) { const auto& s=of(stick); const double M=kg*p.g*beam/8*3, r=cube(4*M/(shelter::kPi*std::max(s.pa,1e6))); beamKg=shelter::kPi*r*r*beam*s.dense; }
            const double extra=beam>0 ? beamKg*price(stick)+.5 : 0, belt=strap ? .15*H*tie : 0;
            // Sticks of a length one can go with, bound together.
            if (longs && by!=By::Head && tie<1e8 && by!=By::Yoke) for (double l:{.45,.7,1.1}) { if (by==By::Back && l>.8) continue; if (by==By::Hands && l>.8) continue; if (by==By::Shoulder && l<1) continue; const double h=l*H, r=std::sqrt(kg/dense/h/shelter::kPi); if (r>.16*H && by!=By::Tow) continue; const double one=load==Load::Fuel ? .018*H : .035*H; weigh(by,In::Tied,cord,kg,r,h,0,1,.1,belt+.1*tie,.5,0,std::max(1,int(r*r*.6/(one*one)))); }
            if (load==Load::Build && !longs && (by==By::Hands || by==By::Head)) { const double r=.62*cube(kg/2500); if (r<.2*H) weigh(by,In::Bare,Make::Flint,kg,r,1.6*r,0,1,0,0,1,0,1); }
            if (longs && load==Load::Build) continue;
            for (const auto& s:kSkins) { if (!has(s.of) || (s.fire && !p.fire) || (L.wet && (s.in==In::Weave || s.fills<1))) continue; const auto& q=of(s.of); if (s.in==In::Bag && by==By::Head) continue;
                for (double tall:{.35,.6,1.,1.6,2.4}) for (double neck:{1.,.55,.3}) { if (!L.wet && neck<1) continue; const double V=kg/dense/two*1.06, r=cube(V/(1.7*shelter::kPi*tall)), h=2*r*tall; if (h>(by==By::Back ? .46 : by==By::Tow ? 1 : .36)*H || (by==By::Back && 2*r>1.25*p.wideM) || ((by==By::Hands || by==By::Yoke) && 2*r>.30*H) || (by==By::Head && (tall>1 || 2*r>.36*H))) continue;
                    const double W=kg/two*p.g, wall=std::max(s.thin,s.in==In::Pot ? 3*std::sqrt(1.5*W/std::max(q.pa,1e5)) : 4*W/(2*shelter::kPi*r*std::max(q.pa,1e5)*s.fills)); if (wall>.3*r) continue; const double face=shelter::kPi*r*r*(1+(1-neck*neck)*.8)+2*shelter::kPi*r*h*.92, own=face*wall*s.fills*q.dense*two+beamKg, lasts=std::min(std::max(.3,q.lasts*.1),s.brittle ? 3. : 1e9);
                    weigh(by,s.in,s.of,kg,r,h,wall,neck,own,(own-beamKg)*price(s.of)*(neck<1 && s.in==In::Pot ? 1.15 : 1)+.4*face/.3+extra+belt,lasts,beam,1); } } } }
    return best; }

inline Porter porter(const later::Tale& t, double year) {
    Porter p; const auto f=later::folk(t,year); const auto then=t.years->at(year); p.moves=f.who.moves; p.kg=std::max(1.,f.kg/std::max(1,f.who.minds)); p.highM=f.who.highM; p.wideM=f.who.wideM; p.longM=f.who.longM; p.mps=p.moves==Moves::Flies && f.flyMps>0 ? f.flyMps : f.walkMps; p.mostKg=std::max(.05,t.frame.loadKg); p.g=f.place.gravity; p.watts=f.watts/std::max(1,f.who.minds); p.heads=f.kin; p.hands=t.frame.hands; p.grip=t.frame.grip; p.fire=t.fire && f.hotK>0; p.net=then.net && f.hand>=3; p.year=year; p.stuff=then.stuff; p.hoursKg=f.hoursKg; return p; }

inline bool same(const Kept& a, const Kept& b) { return a.any==b.any && (!a.any || (a.b.by==b.b.by && a.b.in==b.b.in && a.b.of==b.b.of && a.b.holds==b.b.holds && std::fabs(a.b.radius/b.b.radius-1)<.25f && std::fabs(a.b.high/b.b.high-1)<.3f)); }
/// A new entry where anything one can see has changed and stays so for another century.
inline std::vector<Burden> years(const later::Tale& t, double step=100) {
    std::vector<std::array<Kept,kLoads>> all; for (double y=-9900;y<=t.until;y+=step) { const auto p=porter(t,y); auto& o=all.emplace_back(); for (int k=0;k<kLoads;++k) o[std::size_t(k)]=seek(p,Load(k)); }
    std::vector<Burden> o; for (int k=0;k<kLoads;++k) { const Kept* was=nullptr; for (std::size_t i=0;i<all.size();++i) { const auto& a=all[i][std::size_t(k)]; if (was ? same(*was,a) : !a.any) continue; if (i+1<all.size() && !same(a,all[i+1][std::size_t(k)])) continue; Burden b=a.b; b.year=float(-9900+step*double(i)); b.load=std::uint8_t(k); b.any=a.any; o.push_back(b); was=&a; } } return o; }

inline std::string told(const Burden& b, bool ru) {
    static constexpr const char* L[2][kLoads]{{"water","food","fuel","earth","for a house"},{"вода","еда","топливо","земля","для дома"}}; static constexpr const char* B[2][int(By::count)]{{"in the hands","on the back","on the head","on a shoulder","at both ends of a pole","hung below","drawn along","on top of the back"},{"в руках","на спине","на голове","на плече","на двух концах жерди","под собой","за собой","сверху на спине"}}; static constexpr const char* I[2][int(In::count)]{{"as it is","bound with","in stiff walls of","in a bag of","in a weave of"},{"как есть","связано, вещество:","в жёстких стенках, вещество:","в мешке, вещество:","в плетёнке, вещество:"}};
    if (!b.any) return std::string(L[ru][b.load])+(ru ? ": в руках не носят" : ": not borne by hand"); const Make m=Make(b.of); const auto name=int(m)<goods::kRaw ? goods::kLies[std::size_t(m)].name : phenomena::kBody[std::size_t(int(m)-goods::kRaw)].name; char o[300]; std::snprintf(o,sizeof o,ru ? "%s, %.1f кг %s, %s %s, %.0f см в ширину, %.0f см в длину" : "%s, %.1f kg %s, %s %s, %.0f cm wide, %.0f cm long",L[ru][b.load],double(b.kg),B[ru][b.by],I[ru][b.in],b.in ? ru ? name.ru : name.en : "",200.*double(b.radius),100.*double(b.high)); return o; }
} // namespace aiverse::genesis::borne
