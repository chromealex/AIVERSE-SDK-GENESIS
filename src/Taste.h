#pragma once
// GENESIS, what a people finds beautiful, how much it cares, and how that changes from one generation and one town to the next.
//
// Nothing is given by hand to one people. Whom beauty is shown to decides how much it is worth (Mores, weight): a mate who chooses by looks, a rival to be
// outdone, a band to belong to. Where one mind wears many bodies there is nobody to show it to, and the weight is nought. What is liked follows from the
// senses (Senses) and from what they see all day (World): colours that THEIR eyes tell apart, shapes of their own bodies and of their craft, water's glint
// where it is rare, relief where hands are fine. Children copy their parents with small errors and go on a little the way their parents went; neighbours and
// large towns pull, the senses pull back. That alone makes styles that differ from town to town, and ages of them (Tradition, ages).
//
//   const auto folk=taste::folk(traits,taste::kinOf(traits,rainMm),world,craft);    // folk.weight: weigh::Purse::charm, 0..kMost
//   const auto old=taste::grow(folk,seats,from,to);                                 // every town, every generation; a few milliseconds
//   const auto s=old.at(town,year);                                                 // Style: what they like there and then
//   const double c=taste::form(shape,s);                                            // 0..1 for a house, thousands of times: weigh::Option::charm
//   const auto d=taste::adorn(folk,s,look,wall,paints,purse);                       // the ornament their surplus pays for: pattern, paints, relief, work, charm
//   const auto p=taste::pattern(d,x,y,edge);                                        // which paint and how high at a point of the wall, metres
//   taste::because(folk), taste::why(...)                                           // reasons in words
//
// Costs are hours of bare hands; Purse::spare is in Weigh.h's unit, what one grown one does with bare hands in a year (kYear hours); `hand` only tells how
// long it took them with what they have. The same numbers give the
// same taste on every machine. Plausible for a game, not a theory of art: every number of liking here is assumed. No engine, no pictures, no files.
#include "DetMath.h"
#include "Kindred.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace aiverse::genesis::taste {

using Rgb=std::array<double,3>;       // share of light given back, linear: red, green, blue
struct Name { const char *ru, *en; };
inline constexpr double kYear=2500, kMost=.2;      // hours of work in a year; the largest weight of beauty

/// Descent, in the order of creature::hominid::Kin. Hived: many bodies, one mind.
enum class Kin : std::uint8_t { Furred, Crested, Plumed, Hived };
inline Kin kinOf(const kindred::Traits& t, double rainMm, bool hive=false) { return hive ? Kin::Hived : t.gravity<.45 ? Kin::Plumed : rainMm<600 || t.warmC<8 ? Kin::Furred : Kin::Crested; }

/// What they have before their eyes every day.
struct World { double starK=5772, haze=1.2e-4, rainMm=900, cloud=.5; Rgb soil{.18,.12,.08}, leaf{.06,.1,.03}; };      // haze: 1/m near the ground

namespace detail {
inline std::uint64_t mix(std::uint64_t z) { z+=0x9e3779b97f4a7c15ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return z^z>>31; }
inline double chance(std::uint64_t a, std::uint64_t b=0, std::uint64_t c=0) { return double(mix(mix(mix(a)^b)^c)>>11)*0x1p-53; }
/// About a normal number: mean 0, spread 1.
inline double bell(std::uint64_t a, std::uint64_t b, std::uint64_t c) { double s=-3; for (std::uint64_t i=0;i<6;++i) s+=chance(a,b,c*8+i); return s*1.41421356237309505; }
inline double ramp(double a, double b, double v) { const double t=std::clamp((v-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline double one(double v) { return std::clamp(v,0.,1.); }
inline double wrap(double v) { return v-std::floor(v); }
inline double tri(double v) { return 2*std::fabs(wrap(v)-.5); }        // 0 in the middle of every unit, 1 at its ends
inline constexpr double kPi=3.14159265358979323846;
}

// ----- how they live ------------------------------------------------------------------------------------------------------------------------------------------------
/// 0..1 each. bond: life in a band; court: mates are chosen by looks; rival: they vie with one another; memory: how long one lives to teach and remember;
/// novelty: how gladly the young leave what they grew up with. years: from one generation to the next.
struct Mores { double bond=.5, court=.5, rival=.5, memory=.5, novelty=.5, years=17; bool oneMind=false; };
inline Mores mores(const kindred::Traits& t, Kin kin) {
    using namespace detail; Mores m; m.years=std::max(4.,t.grownYears*1.1); m.bond=ramp(3,45,t.band); m.memory=ramp(15,95,t.lifeYears); if (kin==Kin::Hived) { m.oneMind=true; m.bond=1; m.court=m.rival=m.novelty=0; return m; }
    // Of the beasts of the Earth birds and lizards choose with their eyes, most furred ones with the nose and by strength. The rest is drawn: the model does not know it.
    const auto drawn=[&](std::uint64_t k, double each) { return each*(2*chance(t.seed,7100,k)-1); };
    m.court=one((kin==Kin::Plumed ? .78 : kin==Kin::Crested ? .62 : .36)*(t.day ? 1 : .6)+drawn(1,.18));
    m.rival=one((t.food==kindred::Food::meat ? .62 : t.food==kindred::Food::plants ? .30 : .46)+drawn(2,.18)); m.novelty=one(.25+.35*m.rival+.25*m.court+.15*(1-m.memory)); return m;
}
/// What of their surplus they would give for a thing they find altogether lovely: weigh::Purse::charm.
inline double weight(const Mores& m) { return m.oneMind ? 0 : kMost*(1-(1-.75*m.court)*(1-.55*m.rival*m.bond)*(1-.35*m.bond))*(.6+.4*m.memory); }

// ----- what they sense ---------------------------------------------------------------------------------------------------------------------------------------------
/// nm: where the kinds of cells for colour in the eye catch best; sharp: finest stripes told apart, pairs in one degree; touch, hear: 0..1.
struct Senses { int cones=3; std::array<double,4> nm{}; double sharp=40, touch=.5, hear=.5; };
inline Senses senses(const kindred::Traits& t, Kin kin, double starK) {
    using namespace detail; Senses s; const double shift=dmath::pow(5772/std::clamp(starK,2500.,9000.),.35); s.cones=kin==Kin::Furred ? (chance(t.seed,7200)<.5 ? 2 : 3) : kin==Kin::Hived ? 3 : 4; if (!t.day) s.cones=std::max(1,s.cones-1);
    static constexpr double at[5][4]{{},{520},{440,555},{430,530,570},{370,450,510,575}}; for (int i=0;i<s.cones;++i) s.nm[std::size_t(i)]=at[s.cones][i]*shift;
    s.sharp=(kin==Kin::Plumed ? 80 : kin==Kin::Crested ? 26 : kin==Kin::Hived ? 14 : 34)*std::sqrt(t.heightM/1.7)*t.bigEyes*(t.day ? 1 : .35); s.touch=one(.25+.10*t.fingers-.35*t.fur+(t.day ? 0 : .2)); s.hear=one(.3+.4*t.longEars+(t.day ? 0 : .2)+(kin==Kin::Plumed ? .25 : 0)); return s;
}
/// A colour as their eye has it: how much each kind of cell catches, and all of them together. From three numbers the light between them is guessed.
struct Seen { std::array<double,4> cell{}; double light=0; };
inline Seen see(const Senses& s, const Rgb& c) {
    const auto back=[&](double nm) { constexpr double at[]{450,545,620}; const double v[]{c[2],c[1],c[0]}; if (nm<=at[0]) return v[0]; for (int i=1;i<3;++i) if (nm<=at[i]) return v[i-1]+(v[i]-v[i-1])*(nm-at[i-1])/(at[i]-at[i-1]); return v[2]; };
    static constexpr double w[]{.135,.607,1,.607,.135}; Seen o; for (int i=0;i<s.cones;++i) { double q=0; for (int k=0;k<5;++k) q+=w[k]*back(s.nm[std::size_t(i)]+36*(k-2)); o.cell[std::size_t(i)]=std::max(q/2.484,.004); o.light+=o.cell[std::size_t(i)]/s.cones; } return o;
}
/// How far apart two colours are to them, 0..1: by hue, and by lightness, which tells less. After the way noise in the cells limits the eye (Vorobyev and Osorio, 1998), much simplified.
inline double apart(const Senses& s, const Seen& a, const Seen& b) {
    double mean=0, hue=0; std::array<double,4> d{}; for (int i=0;i<s.cones;++i) mean+=(d[std::size_t(i)]=dmath::log(a.cell[std::size_t(i)]/b.cell[std::size_t(i)]))/s.cones; for (int i=0;i<s.cones;++i) hue+=(d[std::size_t(i)]-mean)*(d[std::size_t(i)]-mean)/s.cones; return 1-dmath::exp(-1.25*std::sqrt(hue)-.60*std::fabs(mean));
}

// ----- what can be liked -------------------------------------------------------------------------------------------------------------------------------------------
/// Mirror: left as right; Turn: the same from all sides; Cover: much of the wall; Fine: small parts; Layers: patterns within patterns; Tall: upright shapes.
enum Trait { Mirror, Turn, Repeat, Curve, Cover, Fine, Layers, Relief, Gloss, Contrast, Tall, kTraits };
/// What of a whole outline is liked. Flare: wider above than below; Hang: parts with air under them; Crowd: many tops, not one; Point: tops that end sharp.
enum Shape { Flare, Hang, Crowd, Point, kShapes };
enum class Motif : std::uint8_t { Bands, Chevrons, Steps, Rays, Spirals, Waves, Scales, Net, Plait, Eyes, Fronds, count }; inline constexpr int kMotifs=int(Motif::count);
inline constexpr std::array<Name,kMotifs> kMotifSaid{{{"полосы","bands"},{"ёлочка","chevrons"},{"ступени","steps"},{"лучи","rays"},{"завитки","spirals"},{"волны","waves"},{"чешуя","scales"},{"сеть","net"},{"плетёнка","plait"},{"глазки","eyes"},{"ветви","fronds"}}};
inline constexpr double kMotif[kMotifs][4]{{.9,.1,.9,0},{1,.1,.9,.05},{.4,.2,.8,0},{1,1,.4,.25},{.2,.6,.5,1},{.5,.1,.9,.9},{1,.1,1,.8},{1,.6,1,.1},{.6,.3,1,.7},{1,1,.6,1},{1,.1,.4,.7}};      // Mirror, Turn, Repeat, Curve of each
/// The paints there can be, in the order of fabric::Paint (Fabric.h), and one more place for what a caller has besides.
inline constexpr int kPaints=12;
struct Paint { const char* id=""; Name name{"",""}; Rgb colour{}; double there=0, gloss=0, fades=0; };      // there: 0 not to be had, 1 lies about; fades: years in the sun, 0: as long as the wall under it, as earths do
using Palette=std::array<Paint,kPaints>;
/// The craft of a people leaves its marks on all it makes, in the order of nation::Craft.
inline constexpr double kCraft[6][kMotifs]{{0,0,.3,1,0,0,0,0,0,.3,0},{0,0,0,0,.8,0,0,0,0,0,1},{0,.3,0,0,0,0,0,1,.9,0,0},{0,0,0,.6,0,0,0,1,0,0,.4},{.7,0,1,0,0,0,0,0,0,0,0},{0,0,0,0,.4,.9,1,0,0,0,0}};
inline constexpr double kKin[4][kMotifs]{{1,.9,.2,0,0,0,0,0,.7,0,0},{0,0,0,0,.7,.6,.3,0,0,.8,1},{0,.6,0,.2,0,0,1,.5,0,.9,0},{0,0,0,0,0,0,0,0,0,0,0}};

struct Style { std::array<float,kTraits> trait{}; std::array<float,kMotifs> motif{}; std::array<float,kPaints> hue{}; std::array<float,kShapes> shape{}; };       // 0..1 each: how much it is liked
struct Folk { kindred::Traits body; Kin kin=Kin::Furred; World world; Mores mores; Senses senses; int craft=-1; double weight=0; Style innate; Seen soil, leaf; std::uint64_t seed=0; };

/// What a people is born to like. Paints: what stands out from their soil and plants, as THEY see it, for signs of a body and ripe food do the same. craft: nation::Craft or -1.
inline Folk folk(const kindred::Traits& t, Kin kin, const World& w, int craft=-1) {
    using namespace detail; Folk f; f.body=t; f.kin=kin; f.world=w; f.mores=taste::mores(t,kin); f.senses=taste::senses(t,kin,w.starK); f.craft=craft; f.weight=taste::weight(f.mores); f.seed=mix(t.seed^0x7a57eull); f.soil=see(f.senses,w.soil); f.leaf=see(f.senses,w.leaf);
    const auto& m=f.mores; const double clear=ramp(.65,.25,w.cloud), dry=ramp(800,300,w.rainMm), mist=ramp(1e-4,2e-4,w.haze); auto& a=f.innate.trait; const auto own=[&](std::uint64_t k) { return .16*(chance(f.seed,1,k)-.5); };
    const double want[kTraits]{.35+.5*m.court,.25+.35*ramp(.6,.3,t.gravity),.30+.40*m.bond+.15*f.senses.hear,kin==Kin::Furred ? .30 : kin==Kin::Crested ? .75 : .55,.25+.30*m.rival+.20*m.court,ramp(10,85,f.senses.sharp)*.8+.1,.2+.5*m.memory,.10+.60*f.senses.touch+.15*clear,.15+.35*clear+.30*dry,.25+.35*mist+.30*(1-f.senses.cones/4.),.5+.5*dmath::log(t.limbs/std::max(t.girth,.3))};
    for (std::size_t k=0;k<kTraits;++k) a[k]=float(one(want[k]+own(k)));
    for (std::size_t k=0;k<std::size_t(kMotifs);++k) { double off=0; for (std::size_t j=0;j<4;++j) off+=std::fabs(kMotif[k][j]-a[j])/4; f.innate.motif[k]=float(one(.45*(1-off)+.25*kKin[int(kin)][k]+(craft>=0 && craft<6 ? .25*kCraft[craft][k] : 0)+own(40+k)*.7)); }
    for (std::size_t k=0;k<std::size_t(kPaints);++k) f.innate.hue[k]=float(.5+own(80+k));
    // Of outlines: a crest or a fan of feathers opens upward, who is light under a small weight likes what hangs, a band is many heads side by side. Luck counts for as much as all that.
    static constexpr double works[6][kShapes]{{.1,-.1,.1,-.1},{.2,.05,.1,-.1},{0,.25,.1,.1},{-.05,0,.1,.3},{-.05,.1,-.1,0},{.15,0,.25,0}}; const double light=ramp(.8,.3,t.gravity), like[kShapes]{(kin==Kin::Crested ? .55 : kin==Kin::Plumed ? .5 : .25)+.15*light,.15+.4*light,.2+.45*m.bond,.25+.3*m.rival};
    for (std::size_t k=0;k<kShapes;++k) f.innate.shape[k]=float(one(like[k]+(craft>=0 && craft<6 ? works[craft][k] : 0)+3*own(120+k))); return f;
}
inline double hueLiked(const Folk& f, const Style& s, const Palette& p, int k) { const auto c=see(f.senses,p[std::size_t(k)].colour); return .6*std::sqrt(apart(f.senses,c,f.soil)*apart(f.senses,c,f.leaf))+.4*double(s.hue[std::size_t(k)]); }

// ----- from parents to children ------------------------------------------------------------------------------------------------------------------------------------
/// A town: where it stands (a unit vector), who founded it (an index before its own, or -1), how many live there at their height.
struct Seat { std::uint32_t id=0; double founded=0, ended=1e9; int mother=-1; double x=0, y=1, z=0, people=1000; };
struct Tradition {
    Folk folk; std::vector<Seat> seats; double from=0, years=17; std::vector<int> first; std::vector<std::vector<Style>> of;       // first: the generation of the founding; of: by town and generation
    int generation(double year) const { return int(std::floor((year-from)/years)); }
    /// What is liked in a town in a year; before its founding and after its end the nearest it has.
    const Style& at(std::size_t town, double year) const { const auto& s=of[town]; return s[std::size_t(std::clamp(generation(year)-first[town],0,int(s.size())-1))]; }
};
/// reachKm: how far word goes in a year; radiusKm: of the planet. seats: in the order of their founding.
inline Tradition grow(const Folk& f, std::vector<Seat> seats, double from, double to, double radiusKm=6371, const std::function<double(double)>& reachKm={}) {
    using namespace detail; Tradition o; o.folk=f; o.from=from; o.years=f.mores.years; o.seats=std::move(seats); const std::size_t n=o.seats.size(); o.first.resize(n); o.of.resize(n); if (!n) return o;
    constexpr int kAll=kTraits+kMotifs+kPaints+kShapes; using All=std::array<double,kAll>; const auto pack=[&](const Style& s) { All a{}; std::size_t k=0; for (float v:s.trait) a[k++]=v; for (float v:s.motif) a[k++]=v; for (float v:s.hue) a[k++]=v; for (float v:s.shape) a[k++]=v; return a; }; const auto unpack=[&](const All& a) { Style s; std::size_t k=0; for (float& v:s.trait) v=float(a[k++]); for (float& v:s.motif) v=float(a[k++]); for (float& v:s.hue) v=float(a[k++]); for (float& v:s.shape) v=float(a[k++]); return s; };
    const All born=pack(f.innate); std::vector<All> now(n), go(n), next; std::vector<std::vector<std::pair<int,double>>> near(n);
    // Whom a town listens to: the five nearest and the largest of all.
    std::size_t big=0; for (std::size_t i=0;i<n;++i) { o.first[i]=std::max(0,o.generation(o.seats[i].founded)); if (o.seats[i].people>o.seats[big].people) big=i; }
    for (std::size_t i=0;i<n;++i) { std::vector<std::pair<double,int>> d; for (std::size_t j=0;j<n;++j) if (j!=i) { const auto &a=o.seats[i], &b=o.seats[j]; const double c=std::sqrt((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y)+(a.z-b.z)*(a.z-b.z)); d.push_back({c*radiusKm,int(j)}); } std::sort(d.begin(),d.end()); for (std::size_t k=0;k<d.size();++k) if (k<5 || std::size_t(d[k].second)==big) near[i].push_back({d[k].second,d[k].first}); }
    const int last=std::max(0,o.generation(to)); const double err=.020+.030*f.mores.novelty, on=.55+.25*f.mores.novelty;       // on: how much of their parents' way the young go on
    for (int g=0;g<=last;++g) { const double year=o.from+g*o.years, reach=reachKm ? std::max(reachKm(year),1.) : 60; next=now; const auto lives=[&](std::size_t i, int at) { return o.first[i]<=at && (at==o.first[i] || o.from+at*o.years<o.seats[i].ended); };
        for (std::size_t i=0;i<n;++i) { if (!lives(i,g)) continue; const std::uint64_t who=mix(f.seed^o.seats[i].id*0x51ull);
            if (g==o.first[i]) { const int m=o.seats[i].mother; const bool has=m>=0 && std::size_t(m)<n && o.first[std::size_t(m)]<g; const All& from_=has ? now[std::size_t(m)] : born; for (std::size_t k=0;k<kAll;++k) { next[i][k]=one(from_[k]+(has ? 2.2 : 1)*err*bell(who,std::uint64_t(g),k)); go[i][k]=has ? go[std::size_t(m)][k]*.5 : 0; } }      // few set out, and they are not the average of those who stay
            else { All heard{}; double all=0; for (const auto& [j,km]:near[i]) if (o.first[std::size_t(j)]<g && lives(std::size_t(j),g-1)) { const double w=dmath::exp(-km/reach)*std::min(3.,std::sqrt(o.seats[std::size_t(j)].people/std::max(o.seats[i].people,1.))); all+=w; for (std::size_t k=0;k<kAll;++k) heard[k]+=w*now[std::size_t(j)][k]; }
                const double open=.16*all/(1+all), loose=err*(1+.5*ramp(3000,200,o.seats[i].people)); for (std::size_t k=0;k<kAll;++k) { double& v=go[i][k]; v=on*v+.030*(born[k]-now[i][k])+(all>0 ? open*(heard[k]/all-now[i][k]) : 0)+loose*bell(who,std::uint64_t(g),k); double x=now[i][k]+v; if (x<0 || x>1) { v=0; x=one(x); } next[i][k]=x; } }
            o.of[i].push_back(unpack(next[i])); }
        now.swap(next); }
    for (std::size_t i=0;i<n;++i) if (o.of[i].empty()) { o.first[i]=last; o.of[i].push_back(f.innate); }
    return o;
}

/// What leads in a style: the pattern, the one for borders, three paints (-1: none to be had). Habit holds the old until something is clearly liked better.
struct Look { int motif=0, border=1; std::array<int,3> paint{-1,-1,-1}; bool operator==(const Look& o) const { return motif==o.motif && border==o.border && paint==o.paint; } };
inline Look look(const Folk& f, const Style& s, const Palette& p, const Rgb& wall, const Look* before=nullptr) {
    Look o; double top=-1, second=-1; constexpr double habit=.10; for (int k=0;k<kMotifs;++k) if (const double v=double(s.motif[std::size_t(k)])+(before && before->motif==k ? habit : 0); v>top) { top=v; o.motif=k; } for (int k=0;k<kMotifs;++k) if (k!=o.motif) if (const double v=double(s.motif[std::size_t(k)])+(before && before->border==k ? habit : 0); v>second) { second=v; o.border=k; }
    // The first paint has to be told from the wall, the others from the wall and from one another.
    std::vector<Seen> lies{see(f.senses,wall)}; for (std::size_t i=0;i<3;++i) { double best=.05; for (int k=0;k<kPaints;++k) { if (p[std::size_t(k)].there<.12 || k==o.paint[0] || k==o.paint[1]) continue; const auto c=see(f.senses,p[std::size_t(k)].colour); double off=1; for (const auto& l:lies) off=std::min(off,apart(f.senses,c,l)); const double v=hueLiked(f,s,p,k)*(.55+.45*std::min(p[std::size_t(k)].there,1.))*detail::ramp(.05,.28+.40*double(s.trait[Contrast]),off)+(before && before->paint[i]==k ? habit*.7 : 0); if (v>best) { best=v; o.paint[i]=k; } } if (o.paint[i]<0) break; lies.push_back(see(f.senses,p[std::size_t(o.paint[i])].colour)); }
    return o;
}
/// Ages of style in one town: an age ends when its pattern or its first paint gives way. paints: what can be had in a year.
struct Age { double from=0, to=0; Look look; };
inline std::vector<Age> ages(const Tradition& t, std::size_t town, const Rgb& wall, const std::function<Palette(double)>& paints) {
    std::vector<Age> o; Look last; for (std::size_t g=0;g<t.of[town].size();++g) { const double year=t.from+(t.first[town]+int(g))*t.years; const Look l=look(t.folk,t.of[town][g],paints(year),wall,g ? &last : nullptr); if (o.empty() || l.motif!=last.motif || l.paint[0]!=last.paint[0]) { if (!o.empty()) o.back().to=year; o.push_back({year,year,l}); } last=l; o.back().look=l; o.back().to=year+t.years; } return o;
}
inline Look lookAt(const std::vector<Age>& a, double year) { for (const auto& q:a) if (year<q.to) return q.look; return a.empty() ? Look{} : a.back().look; }

// ----- a house without ornament ------------------------------------------------------------------------------------------------------------------------------------
/// round: its plan, 0 straight, 1 round; slender: height over width; open: share of openings; curve: of the roof, 0 flat, 1 a vault or a hanging one; even: left as right; joined: walls shared with neighbours; stuffs: different ones in sight.
struct Form { double round=0, slender=1; int storeys=1; double open=.1, curve=0, even=1, joined=0; int stuffs=1; double gloss=0; };
inline std::array<double,6> formParts(const Form& h, const Style& s) {
    const auto near=[](double a, double b, double wide) { const double d=(a-b)/wide; return 1/(1+d*d); }; const auto& t=s.trait; const double curve=.6*h.round+.4*h.curve, tall=dmath::log(std::clamp(h.slender,.1,20.)), like=-.9+2.2*double(t[Tall]);
    return {near(curve,t[Curve],.35),1-double(t[Mirror])*(1-h.even),near(tall,like,.8),near(double(std::min(h.storeys,8))/8*.5+h.joined*.5,double(t[Repeat]),.5),near(std::min(h.stuffs,4)/4.,.25+.6*double(t[Layers]),.4),near(h.gloss,double(t[Gloss])*.8,.4)};
}
inline constexpr std::array<double,6> kForm{.26,.20,.22,.12,.10,.10};
inline constexpr std::array<Name,6> kFormSaid{{{"линии","lines"},{"симметрия","symmetry"},{"стройность","slenderness"},{"ряд и повтор","rows and repeats"},{"разные вещества","different stuffs"},{"блеск","gloss"}}};
inline double form(const Form& h, const Style& s) { const auto p=formParts(h,s); double v=0; for (std::size_t i=0;i<p.size();++i) v+=kForm[i]*p[i]; return v; }

// ----- ornament ----------------------------------------------------------------------------------------------------------------------------------------------------
/// carve: hours to take a cubic metre out of it, or to mould it; polish: hours for a square metre; lasts: years an ornament on it is good for.
struct Wall { double area=60; Rgb colour{.3,.2,.12}; double gloss=0, carve=250, polish=2, lasts=25; };
/// heads: whose house it is; spare, patience and hand as in weigh::Purse. share: how much of what beauty is worth to them goes to their walls; bodies, clothes, feasts and the common house take the rest.
struct Purse { double heads=5, spare=.1, patience=23, hand=1, share=.15; };
/// whole: over all the wall, else only round openings and edges; cover: share of that; unit: metres of one repeat; layers 1..3; colours 0..3; relief: metres; gloss 0..1.
struct Dress { Look look; bool whole=false, mirror=true; double cover=0, unit=.6; int layers=1, colours=0; double relief=0, gloss=0; double hours=0, charm=0, plain=0; };      // hours: for the whole wall; charm: with it, plain: without
enum Part { Order, Colour, Fill, Grain, Depth, Touch, Shine, kParts };
inline constexpr std::array<double,kParts> kPart{.22,.26,.14,.09,.08,.12,.09};
inline constexpr std::array<Name,kParts> kPartSaid{{{"порядок","order"},{"цвет","colour"},{"заполнение","filling"},{"размер узора","size of the pattern"},{"узор в узоре","pattern in pattern"},{"рельеф","relief"},{"блеск","gloss"}}};
inline constexpr double kEdge=.22;       // what of a wall lies round its openings and edges
/// How much a wall with that ornament is liked, by parts, 0..1 each. seenAs: how the paints of the look do on this wall, from paintsDo().
struct PaintsDo { std::array<double,3> v{}; };
inline PaintsDo paintsDo(const Folk& f, const Style& s, const Look& l, const Palette& p, const Wall& w) {
    PaintsDo o; const auto wall=see(f.senses,w.colour); for (std::size_t i=0;i<3;++i) if (const int k=l.paint[i]; k>=0) { const double off=apart(f.senses,see(f.senses,p[std::size_t(k)].colour),wall), want=.15+.6*double(s.trait[Contrast]); o.v[i]=(.45+.55*hueLiked(f,s,p,k))*std::min(1.,off/want); } return o;
}
inline std::array<double,kParts> parts(const Folk& f, const Style& s, const Dress& d, const PaintsDo& c, const Wall& w) {
    using detail::one; std::array<double,kParts> o{}; const auto& t=s.trait; const double shine=std::max(d.gloss,w.gloss), wantShine=.1+.8*double(t[Gloss]); o[Shine]=double(t[Gloss])*one(1-std::fabs(shine-wantShine)/wantShine); const bool marked=d.colours>0 || d.relief>0; if (!marked || d.cover<=0) return o;
    // What the eye cannot part from eight metres away is only seen from close by.
    const double degrees=d.unit*.25/8*57.3, clear=std::min(1.,degrees*2*f.senses.sharp/3), place=d.whole ? 1 : .5, mark=d.colours>0 ? 1 : .55; double off=0; for (std::size_t j=0;j<4;++j) off+=std::fabs(kMotif[d.look.motif][j]-double(t[j]))/4; const double vis=place*mark*(.35+.65*clear);
    o[Order]=vis*(.55*(1-off)+.45*double(s.motif[std::size_t(d.look.motif)])); double hue=0; static constexpr double more[]{.62,.24,.14}; for (int i=0;i<d.colours;++i) hue+=more[i]*c.v[std::size_t(i)]; o[Colour]=place*hue; const double want=.12+.6*double(t[Cover]); o[Fill]=place*one(1-std::fabs(d.cover-want)/std::max(want,.3));
    const double wide=dmath::log(1.1)+double(t[Fine])*(dmath::log(.10)-dmath::log(1.1)); o[Grain]=vis*one(1-std::fabs(dmath::log(d.unit)-wide)/1.8); o[Depth]=vis*one(1-std::fabs(d.layers-1-2*double(t[Layers]))/1.6); const double deep=.008+.055*double(t[Relief]); o[Touch]=place*double(t[Relief])*one(1-std::fabs(d.relief-deep)/deep); return o;
}
inline double total(const std::array<double,kParts>& p) { double v=.06; for (std::size_t i=0;i<kParts;++i) v+=.94*kPart[i]*p[i]; return v; }
/// Hours of hands for the whole wall: it has to be smoothed, every line drawn, every paint ground and laid, every hollow cut.
inline double hours(const Dress& d, const Wall& w) { const double share=d.whole ? 1 : kEdge, lines=d.colours>0 || d.relief>0 ? 2.2*d.cover/d.unit*(1+1.6*(d.layers-1)) : 0; return w.area*(share*(.30*lines+(lines>0 ? .8 : 0)+3*d.colours*d.cover+d.relief*d.cover*w.carve*(1+.05/d.unit))+std::max(0.,d.gloss-w.gloss)*w.polish); }

/// The ornament a household or a town takes for a wall: the one that leaves most when its work is taken off; nothing if nothing is worth it. The same reckoning as weigh::worth.
inline Dress adorn(const Folk& f, const Style& s, const Look& l, const Wall& w, const Palette& p, const Purse& q) {
    Dress best; best.look=l; best.mirror=double(s.trait[Mirror])>.5; best.gloss=w.gloss; const auto c=paintsDo(f,s,l,p,w); best.plain=best.charm=total(parts(f,s,best,c,w)); const double worth=f.weight*q.spare*q.heads*q.share, year=(1/std::max(w.lasts,.1)+1/std::max(q.patience,.1))/kYear; if (worth<=0) return best;
    const int most=int(std::count_if(l.paint.begin(),l.paint.end(),[](int k) { return k>=0; })); double top=worth*best.charm; Dress d=best;
    for (bool whole:{false,true}) for (double cover:{.15,.3,.45,.65}) for (double unit:{1.2,.7,.4,.22,.12}) for (int layers=1;layers<=3;++layers) for (int colours=0;colours<=most;++colours) for (double relief:{0.,.008,.02,.045}) for (double gloss:{0.,.35,.7}) {
        if (!colours && relief<=0 && (whole || layers>1 || cover>.15 || unit<1.2)) continue; d.whole=whole; d.cover=!colours && relief<=0 ? 0 : cover; d.unit=unit; d.layers=layers; d.colours=colours; d.relief=relief; d.gloss=std::max(gloss,w.gloss); const double h=hours(d,w), v=total(parts(f,s,d,c,w)), net=worth*v-h*year; if (net>top+1e-15) { top=net; best=d; best.hours=h; best.charm=v; } }
    return best;
}

/// A point of an ornamented wall: which of the paints of its look lies there (-1: the bare wall), and how far it stands out, metres.
struct Spot { int paint=-1; double high=0; };
namespace detail {
/// Every motif as a number from 0 to 1 over the plane; where it is less than the cover there is a mark. One repeat is 1 by 1.
inline double field(int motif, double x, double y) {
    const double a=wrap(x)-.5, b=wrap(y)-.5; switch (Motif(motif)) {
        case Motif::Bands: return tri(y); case Motif::Chevrons: return tri(y+.55*tri(x)); case Motif::Waves: return tri(y+.16*dmath::sin(2*kPi*x));
        case Motif::Steps: { const double q=std::floor(wrap(x)*6)/6; return tri(y+(q<.5 ? q : 1-q)); }
        case Motif::Rays: { const double r=std::sqrt(a*a+b*b); return r>.49 ? 1 : r<.09 ? 0 : tri(dmath::atan2(b,a)/(2*kPi)*12)*.9+.1; }
        case Motif::Spirals: { const double r=std::sqrt(a*a+b*b), hand=int(std::floor(x)+std::floor(y))&1 ? -1 : 1; return r>.48 ? 1 : tri(r*4.2+hand*dmath::atan2(b,a)/(2*kPi)); }
        case Motif::Scales: { double low=1; for (int k=0;k<2;++k) { const double u=wrap(x+k*.5)-.5, v=wrap(y+k*.5); const double r=std::sqrt(u*u+v*v)/.56; if (r<=1) { low=(1-r)*2.2; break; } } return std::min(1.,low); }
        case Motif::Net: return std::min(tri(x+y+.5),tri(x-y+.5))*1.25<1 ? std::min(tri(x+y+.5),tri(x-y+.5))*1.25 : 1;
        case Motif::Plait: { const double s=.24*dmath::sin(2*kPi*x), p=std::fabs(b-s), q=std::fabs(b+s); const bool over=int(std::floor(2*x+.5))&1; const double m=over ? p : q, n=over ? q : p; return m<.10 ? m*2.5 : m<.14 ? 1 : std::min(1.,n<.10 ? n*2.5 : .3+n); }
        case Motif::Eyes: { const double r=std::sqrt(a*a+b*b); return r<.055 ? 0 : r>.47 ? 1 : tri((r-.12)*3.4+.5*(r<.12)); }
        case Motif::Fronds: { const double stem=std::fabs(a), way=b+.5; const double leaf=stem>.10+.36*(1-way) ? 1 : tri((way-1.1*stem)*5); return std::min({1.,stem*7,leaf}); }
        default: return 1; }
}
}
/// x, y: metres on the wall from the foot of its middle axis; edge: metres to the nearest opening or edge of the wall.
inline Spot pattern(const Dress& d, double x, double y, double edge) {
    using namespace detail; Spot o; if (d.cover<=0) return o; if (d.mirror) x=std::fabs(x); const double rim=std::clamp(.5*d.unit,.16,.4); const bool border=edge<rim; if (!border && !d.whole) return o; const double unit=border ? rim : d.unit; const int motif=border ? d.look.border : d.look.motif; double cover=border ? std::clamp(d.cover*1.25,.3,.6) : d.cover;
    if (border && (edge<rim*.10 || edge>rim*.90)) return {d.colours>0 ? 0 : -1,d.relief}; const double g=field(motif,x/unit,y/unit); if (g<cover) { o={d.colours>0 ? 0 : -1,d.relief*std::min(1.,(cover-g)/cover*3)}; if (d.layers>1 && d.colours>1 && g<cover*.32) o.paint=1; return o; }
    if (d.colours>1 && d.layers<2 && g<cover+.10) o.paint=1; if (d.layers>1) { const double small=field(d.look.border,x/unit*4,y/unit*4); if (g>cover+.14 && small<cover*.7) { o.paint=d.colours>2 ? 2 : d.colours>0 ? 0 : -1; o.high=d.relief*.4; if (d.layers>2 && small<cover*.25) o.paint=d.colours>1 ? 1 : o.paint; } } return o;
}

// ----- in words ----------------------------------------------------------------------------------------------------------------------------------------------------
struct Reason { std::string ru, en; double value=0; };      // value: how much it counts
/// Why this people cares for beauty as much as it does, and what it is born to like; the strongest first.
inline std::vector<Reason> because(const Folk& f) {
    std::vector<Reason> o; const auto& m=f.mores; const auto say=[&](bool is, const char* ru, const char* en, double v) { if (is) o.push_back({ru,en,v}); };
    if (m.oneMind) { say(true,"Один разум на всех: некому показывать, не с кем соперничать, пару не выбирают. Красота ничего не стоит, строят только нужное.","One mind for all: nobody to show it to, no rival, no mate to choose. Beauty is worth nothing, they build only what serves.",1); return o; }
    say(m.court>.5,"Пару выбирают по виду, поэтому красоту ценят и в вещах","Mates are chosen by looks, so looks count in things too",m.court); say(m.court<=.5,"Пару выбирают больше по силе и запаху, вид значит меньше","Mates are chosen more by strength and smell, looks count for less",.55-m.court*.5); say(m.rival>.45,"Соперничают: дом должен быть не хуже соседского","They vie: a house must not be worse than the next one",m.rival*m.bond); say(m.bond>.6,"Живут большой стаей: узор говорит, чей это дом","They live in a large band: a pattern tells whose house it is",.5*m.bond);
    const auto& t=f.innate.trait; const auto& w=f.world; say(f.senses.cones==2,"Глаз различает мало цветов: красное и зелёное для них похожи, важнее светлое и тёмное","Their eyes part few colours: red and green look alike, light and dark matter more",.6); say(f.senses.cones==4,"Глаз видит четыре основных цвета, оттенков больше, чем у нас","Their eyes have four basic colours, more shades than ours",.6);
    say(t[Gloss]>.45 && w.rainMm<600,"Воды мало, и блеск, похожий на воду, радует","Water is rare, and a glint like water pleases",t[Gloss]); say(t[Gloss]>.45 && w.rainMm>=600,"Небо часто ясное, блеск виден издалека","The sky is often clear and gloss is seen from afar",t[Gloss]*.8); say(t[Curve]>.6 && f.kin==Kin::Crested,"Любят круглое: такие у них самих гребни и всё живое вокруг","They like round lines: such are their own crests and all that lives around",t[Curve]*.8); say(t[Curve]>.6 && f.kin!=Kin::Crested,"Любят круглые линии больше прямых","They like round lines better than straight ones",t[Curve]*.6); say(t[Curve]<.4,"Любят прямое и острое: полосы, углы","They like what is straight and sharp: stripes, corners",.6-t[Curve]*.5);
    say(t[Fine]>.65,"Очень острый глаз: мелкий узор виден издали","Very sharp eyes: a fine pattern is seen from afar",t[Fine]*.8); say(t[Fine]<.3,"Глаз не острый: узор крупный","Their eyes are not sharp: patterns are large",.6-t[Fine]); say(t[Relief]>.5,"Чуткие пальцы: рельеф гладят рукой","Fine fingers: relief is there to be touched",t[Relief]*.7); say(t[Tall]>.6,"Сами высокие и тонкие, такие же линии нравятся в доме","Tall and thin themselves, they like such lines in a house",t[Tall]*.6);
    std::stable_sort(o.begin(),o.end(),[](const Reason& a, const Reason& b) { return a.value>b.value; }); return o;
}
/// Why a wall looks as it does: what the surplus allows, what the pattern and the paint are chosen for. before: the look of the age before, if there was one.
inline std::vector<Reason> why(const Folk& f, const Style& s, const Dress& d, const Palette& p, const Purse& q, const Look* before=nullptr) {
    std::vector<Reason> o; if (f.weight<=0) return because(f); const auto num=[](double v, bool ru) { char b[32]; std::snprintf(b,sizeof b,v<10 ? "%.1f" : "%.0f",v); std::string t=b; if (ru) std::replace(t.begin(),t.end(),'.',','); return t; }; const double own=d.hours/std::max(q.heads,1.)/std::max(q.hand,.01);
    if (d.hours<=0) { o.push_back({"Лишнего времени почти нет, стену оставили голой","There is hardly any time to spare, the wall is left bare",1}); return o; }
    const double bare=d.hours/std::max(q.heads,1.); const bool helped=q.hand>1.5; o.push_back({"Украшение стоило "+num(bare,true)+" ч ручной работы на жителя"+(helped ? ", с их орудиями это "+num(own,true)+" ч" : "")+(d.whole ? "" : "; хватило только на края и проёмы"),"The ornament is "+num(bare,false)+" h of bare hands for each of them"+(helped ? ", "+num(own,false)+" h with their tools" : "")+(d.whole ? "" : "; enough only for edges and openings"),1});
    const auto& m=kMotifSaid[std::size_t(d.whole ? d.look.motif : d.look.border)]; const int k=d.whole ? d.look.motif : d.look.border; const bool craft=f.craft>=0 && f.craft<6 && kCraft[f.craft][k]>.5, body=kKin[int(f.kin)][k]>.5, drift=double(s.motif[std::size_t(k)])-double(f.innate.motif[std::size_t(k)])>.12;
    o.push_back({std::string("Узор: ")+m.ru+(drift ? ", мода этих поколений" : body ? ", как на их собственном теле" : craft ? ", пришёл из их ремесла" : ", ближе всего к их вкусу"),std::string("Pattern: ")+m.en+(drift ? ", the fashion of these generations" : body ? ", as on their own bodies" : craft ? ", out of their craft" : ", nearest to their taste"),.9});
    if (d.colours>0 && d.look.paint[0]>=0) { const auto& c=p[std::size_t(d.look.paint[0])]; const double off=std::sqrt(apart(f.senses,see(f.senses,c.colour),f.soil)*apart(f.senses,see(f.senses,c.colour),f.leaf)); const auto own_=see(f.senses,c.colour); const double most=std::max(f.soil.light,f.leaf.light), least=std::min(f.soil.light,f.leaf.light); const int how=off<=.45 ? 0 : own_.light>2.5*most ? 1 : own_.light<.4*least ? 2 : 3; static constexpr Name said[]{{", из того, что есть рядом, нравится больше",", the best liked of what is at hand"},{", намного светлее земли и растений",", far lighter than soil and plants"},{", намного темнее земли и растений",", far darker than soil and plants"},{", такого оттенка нет ни у земли, ни у растений",", a hue that neither soil nor plants have"}};
        o.push_back({std::string("Цвет: ")+c.name.ru+said[how].ru,std::string("Colour: ")+c.name.en+said[how].en,.8}); }
    if (before && before->motif!=d.look.motif) o.push_back({std::string("Прежний узор, ")+kMotifSaid[std::size_t(before->motif)].ru+", приелся",std::string("They have tired of the ")+kMotifSaid[std::size_t(before->motif)].en+" of old",.7}); return o;
}
inline Reason whyForm(const Form& h, const Style& s) { const auto p=formParts(h,s); std::size_t hi=0, lo=0; for (std::size_t i=1;i<p.size();++i) { if (kForm[i]*p[i]>kForm[hi]*p[hi]) hi=i; if (kForm[i]*(1-p[i])>kForm[lo]*(1-p[lo])) lo=i; } return {std::string("нравится: ")+kFormSaid[hi].ru+"; не нравится: "+kFormSaid[lo].ru,std::string("liked: ")+kFormSaid[hi].en+"; not liked: "+kFormSaid[lo].en,form(h,s)}; }
} // namespace aiverse::genesis::taste
