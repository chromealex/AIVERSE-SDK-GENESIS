#pragma once
// GENESIS, why no two of one people look alike (docs/selves.md): how old each of them is and how far grown, what came down from the parents, what a life of work, food and wounds has added.
// No engine and no pictures here: out come lengths and widths against the body of the people, which the scene lays on the bones of one mesh (examples/world/Herd.h).
//
//   1. Age. In a people that neither grows nor dwindles there are as many of an age as live to see it: the law of deaths (Siler 1979), measured on those who live by their own hands
//      (Gurven and Kaplan 2007) and stretched by how long this people lives.
//   2. Growth. A body spends as its weight to the 3/4, what is left builds flesh (West, Brown and Enquist 2001); a brain nearly full grown in a small body eats first (Kuzawa and others 2014).
//      Why a child of a thinking people stays small for years and shoots up at the end is not told here, it comes out.
//   3. Descent. A child is the mean of its parents and a throw as wide as half of what is inherited (Fisher 1918); the rest comes of its own life. So those of one house are alike, and a
//      small village that seldom weds out, or a house with one mother, has a face of its own.
//   4. Faces. Who has to be known by many must differ from them (Sheehan and Nachman 2014): the spread of faces is as wide as it takes to tell apart as many as one knows, by eyes that err.
//   5. Life. Hard work makes arms thicker, plenty the trunk, age takes flesh away; wounds come by chance, more to who hunts, and their scars stay.
#include "Kindred.h"
#include "Self.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace aiverse::genesis::selves {

/// What of a body differs on its own: the whole of it, the length of what it stands on, of what it does not, of neck, the size of the head, how thick the trunk and the limbs are. All but the first against the first.
enum Measure : int { Size, Leg, Arm, Neck, Head, Trunk, Limbs, kMeasures };
inline constexpr int kSway=kMeasures*(kMeasures+1)/2;

/// What of a people decides how its people differ. Plain numbers: goes from the worker to the scene as it lies.
struct People {
    std::uint64_t seed=0; double lifeYears=70, grownYears=16, brain=.2;      // brain: share of all a grown one spends
    double knows=150; bool sees=true, oneMother=false;                        // knows: how many each of them tells apart
    double heads=300;                                                         // of this town
    std::array<double,3> work{1,0,0};                                         // of a house with one mother: shares of who digs, guards, nurses
    double plenty=.5;                                                         // 0 hunger, 1 more than they can eat
    // Of a people whose genes are known (BecomingSelves.h). sway: lower triangle that turns seven throws into the ln of the seven measures, so that what one gene does to several goes together; apart: ln of his height over hers.
    bool own=false; std::array<float,kSway> sway{}; float apart=0;
    std::array<float,33> grows{};                                             // height against a grown one at 0, 1/32 ... 1 of the years it grows
};

inline constexpr double kChild=.60;       // height of the body made for a child (Bestiary.h), of a grown one
// GIVEN(afoot): who weighs less than a fifth of a grown one is carried or stays in the house: nobody's own way is drawn for it. A human child of three.
inline constexpr double kAfoot=.20;
// GIVEN(heritable): share of the spread of a shape that is inherited, about the mean of measured ones as Mousseau and Roff 1987 gather them; told from memory, the paper itself was not at hand.
inline constexpr double kHeritable=.46;
// GIVEN(wed-out): one in ten takes a mate of another village.
inline constexpr double kWedOut=.10;

namespace detail {
inline std::uint64_t mix(std::uint64_t z) { z+=0x9e3779b97f4a7c15ull; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return z^z>>31; }
inline double even(std::uint64_t key, unsigned lane) { return (double(mix(key^mix(lane+0x5e1full))>>11)+.5)*0x1p-53; }
/// A throw of the bell curve; nobody farther out than one in four hundred.
inline double bell(std::uint64_t key, unsigned lane) { return std::clamp(std::sqrt(-2*std::log(even(key,2*lane)))*std::cos(2*3.14159265358979*even(key,2*lane+1)),-3.,3.); }
/// The brain of one that weighs x of a grown one, against a grown brain: a quarter at birth, whole when the body is not yet a third.
inline double brainAt(double x) { return std::min(1.,std::pow(std::max(x,0.)/.28,.8)); }
/// How high the head is against a grown one's: the skull goes with the brain, the face with the body.
inline double headAt(double size) { return .6*std::cbrt(brainAt(size*size*size))+.4*size; }
}

/// Share of those born who are alive at an age, by the mean law of those who gather and hunt, told in years of a people that lives 68 as they do.
inline double alive(double age, double lifeYears) {
    // GIVEN(deaths): Gurven and Kaplan 2007, table 2; every age stretched alike, as the ages of living things are (Charnov 1993).
    constexpr double a1=.422, b1=1.131, a2=.013, a3=1.47e-4, b3=.086; const double x=std::max(age,0.)*68/std::max(lifeYears,1.); return std::exp(-a1/b1*(1-std::exp(-b1*x))-a2*x-a3/b3*(std::exp(b3*x)-1));
}

/// Height against a grown one at an age.
inline double height(const People& p, double age) { const double at=std::clamp(age/std::max(p.grownYears,.1),0.,1.)*32; const int i=std::min(int(at),31); return p.grows[std::size_t(i)]+(p.grows[std::size_t(i+1)]-p.grows[std::size_t(i)])*(at-i); }

/// born: weight at birth against a grown one.
inline void grow(People& p, double born=.05) {
    // What the food of one day leaves: x to the 3/4, less the brain, less keeping up what is there. The pace is the one that ends in time.
    // GIVEN(fed-young): three tenths of the price of a child's brain are brought by its parents over what a body of that weight finds. And no brain so dear that nothing is left to grow by at the worst age: one more tenth and the body never ends.
    const double brain=std::min(.7*p.brain,.142); const auto run=[&](double k, bool keep) { double x=born; constexpr int n=640; for (int i=0;i<=n;++i) { if (keep && i%(n/32)==0) p.grows[std::size_t(i/(n/32))]=float(std::cbrt(x)); x+=k/n*std::max(0.,std::pow(x,.75)-brain*detail::brainAt(x)-(1-brain)*x); } return x; };
    double lo=.1, hi=400; for (int i=0;i<40;++i) { const double k=std::sqrt(lo*hi); (run(k,false)<.97 ? lo : hi)=k; } run(hi,true); const double last=p.grows[32]; for (auto& h:p.grows) h=float(h/last);
}

// GIVEN(small-parts): nose, muzzle and brow differ twice as much as the breadth and length of a face: of 2544 men 4.8 and 5.7 parts in a hundred against 8 to 13 (Zhuang and Bradtmiller 2004, table 8).
inline constexpr double kSmall=2;

/// How far a face goes from the mean one, share of its own measure.
inline double faces(const People& p) {
    constexpr double kBase=.030;      // GIVEN(face-base): what skulls differ by where nobody looks at them
    if (!p.sees || p.oneMother) return kBase;      // told by voice and smell; and in a great house by the smell of the house alone
    constexpr double kErrs=.020, kParts=8;      // GIVEN(glance): an eye is wrong by a fiftieth, and a face has eight measures that do not go together
    const double bits=std::log2(std::max(p.knows,2.))+3;      // three more than it takes to number them: one mistake in eight meetings with all of them before the eye
    return std::max(kBase,kErrs*std::sqrt(std::pow(4.,bits/kParts)-1));
}

inline People people(const kindred::Traits& t, double heads, double plenty=.5) {
    People p; p.seed=t.seed; p.lifeYears=std::max(t.lifeYears,1.); p.grownYears=std::clamp(t.grownYears,.05*p.lifeYears,.6*p.lifeYears); p.heads=std::max(heads,2.); p.plenty=std::clamp(plenty,0.,1.); p.oneMother=t.oneMother || t.hive; p.sees=t.senses.light>0; if (p.oneMother) p.work={.62,.13,.24};      // the shares that feed and guard such a house, Lives.h
   
    // GIVEN(brain): a fifth of what a human of 66 kg spends at rest; by the size of the head against the weight.
    p.brain=std::clamp(.2*std::pow(t.headM/.23,3)/std::pow(std::max(t.massKg,1.)/66,.75),.03,.40);
    grow(p); return p;
}

/// Who it is, as the scene knows it. house: those who grew up together; key: this one; work: 0..1 how heavy; risk: wounds against who stays at home.
struct Born { std::uint64_t key=0, house=0, town=0; double work=.4, risk=1; };

/// How many there are of every age, of those afoot; made once for a people.
class Ages {
public:
    explicit Ages(const People& p) { double a=0, b=p.grownYears; for (int i=0;i<30;++i) { const double m=(a+b)/2; (std::pow(height(p,m),3)<kAfoot ? a : b)=m; } from_=b; step_=(1.5*p.lifeYears-from_)/kSteps; double all=0; for (int i=0;i<kSteps;++i) sum_[std::size_t(i)]=all+=alive(from_+(i+.5)*step_,p.lifeYears); }
    double of(std::uint64_t key) const { const double left=detail::even(key,90)*sum_.back(); const auto i=std::size_t(std::min(std::lower_bound(sum_.begin(),sum_.end(),left)-sum_.begin(),std::ptrdiff_t(kSteps-1))); const double before=i ? sum_[i-1] : 0; return from_+(double(i)+(left-before)/std::max(sum_[i]-before,1e-12))*step_; }
private:
    static constexpr int kSteps=96; double from_=0, step_=1; std::array<double,kSteps> sum_{};
};

/// One measure of somebody in spreads from the mean of the people: half from the house, a throw of its own, the rest from its life.
inline double inherited(const People& p, const Born& b, unsigned lane) {
    using detail::bell; const double F=p.oneMother ? .25 : 1/(1+4*p.heads*kWedOut), town=std::sqrt(2*F)*bell(p.seed^b.town*0x9e3779b97f4a7c15ull,lane+100), parents=(bell(b.house^p.seed,lane+200)+bell(b.house^p.seed,lane+300))/2;
    return std::sqrt(kHeritable)*(town+std::sqrt(1-F)*(parents+std::sqrt(.5)*bell(b.key^p.seed,lane+400)))+std::sqrt(1-kHeritable)*bell(b.key^p.seed,lane+500);
}

inline bool male(const People& p, std::uint64_t key) { return detail::even(key^p.seed,63)<.5; }

/// made: height of the body it is laid on, of a grown one: 1, or kChild.
inline Self self(const People& p, const Born& b, double years, double made=1) {
    Self o; o.on=true; const auto z=[&](unsigned lane) { return std::clamp(inherited(p,b,lane),-2.6,2.6); }; std::array<double,kMeasures> x{}; if (p.own) for (int i=0;i<kMeasures;++i) for (int j=0;j<=i;++j) x[std::size_t(i)]+=p.sway[std::size_t(i*(i+1)/2+j)]*z(unsigned(j)); const auto of=[&](Measure m, double else_) { return p.own ? x[std::size_t(m)] : else_; };
    const double grown=height(p,years), life=years/p.lifeYears, worn=std::clamp((life-.65)/.35,0.,1.), full=std::clamp((grown-.8)/.2,0.,1.);
    // GIVEN(spread): of a height 4 parts in a hundred, as in people; of the shares of limbs, head and neck less, of thickness more.
    // He is as much larger than she as the people has it; what sets them apart comes with the end of growing.
    const double sex=(o.male=p.apart!=0 && male(p,b.key)) ? .5 : -.5, more=p.apart*sex*full; o.size=float(grown*std::exp(of(Size,.040*z(0))+more)*(1-.03*worn)); const double lean=.022*z(1); o.leg=float(std::exp(of(Leg,lean))); o.arm=float(std::exp(of(Arm,.5*lean+.022*z(2)))); o.neck=float(std::exp(of(Neck,.05*z(3)))); o.ear=float(std::exp(.06*z(4)));
    o.head=float(std::clamp(detail::headAt(grown)/std::max(grown,.1)/(detail::headAt(made)/made),.8,1.3)*std::exp(of(Head,.022*z(5))));
    // Bones first, then food on the trunk and work on the limbs; the old lose flesh. GIVEN(flesh): a tenth more of the trunk between hunger and plenty, the same of an arm between a scholar and a smith.
    const double bone=of(Trunk,.035*z(6)), limb=of(Limbs,bone)+more, fed=.10*(p.plenty-.5)+.035*detail::bell(b.key^p.seed,20)*(.4+1.2*p.plenty), toil=.10*(b.work-.4)*full-.09*worn; o.trunk=float(std::exp(bone+fed*(1-.4*worn))); o.arms=float(std::exp(limb+toil+.3*fed)); o.legs=float(std::exp(limb+.6*toil+.4*fed));
    const double wide=faces(p)*(.55+.45*full); for (unsigned i=0;i<6;++i) o.face[i]=float(wide*(i<3 ? 1 : kSmall)*z(7+i)); o.face[4]+=float(.03*worn);      // a child's face is not yet its own
    // GIVEN(skin): where a people has lived long one sun has chosen one colour, and what is left between its own is a tenth of what the pigment takes.
    o.dark=float(.13*z(13)); o.second=float(.05*z(14)); o.mark=float(std::clamp(faces(p)*1.6*(1+.5*detail::bell(b.key^p.seed,21)),0.,.14)); o.grey=float(.8*std::clamp((life-.48-.07*z(15))/.35,0.,1.));
    // GIVEN(scars): one wound in three hundred leaves a scar that is seen across a room; a male baboon has about twelve a year (Wound healing in wild male baboons, 2018). Slower for who lives longer.
    const double mean=.04*68/p.lifeYears*b.risk*std::max(0.,years-.3*p.grownYears); double gone=std::exp(-std::min(mean,30.)), left=detail::even(b.key^p.seed,61); while (o.scars<6 && left>gone) { left-=gone; gone*=mean/double(++o.scars); } return o;
}

/// Which of those who work one is, in a house with one mother: 0 digs, 1 guards, 2 nurses.
inline int work(const People& p, std::uint64_t key) { double left=detail::even(key,62)*(p.work[0]+p.work[1]+p.work[2]); for (int i=0;i<2;++i) { if (left<p.work[std::size_t(i)]) return i; left-=p.work[std::size_t(i)]; } return 2; }

/// As one word of a table, the way the worker tells the scene of a people (examples/world/Descended.h); how it grows is reckoned again there.
inline std::string say(const People& p) {
    char t[64]; std::snprintf(t,sizeof t,"%llu",static_cast<unsigned long long>(p.seed)); std::string o=t; const auto put=[&](double v) { std::snprintf(t,sizeof t," %.4g",std::isfinite(v) ? v : 0.); o+=t; };
    for (double v:{p.lifeYears,p.grownYears,p.brain,p.knows,double(p.sees+2*p.oneMother+4*p.own),p.heads,p.plenty,double(p.apart)}) put(v); if (p.own) for (float v:p.sway) put(v); return o; }
inline bool read(const std::string& s, People& p) {
    People o; const char* at=s.c_str(); char* end=nullptr; o.seed=std::strtoull(at,&end,10); if (end==at) return false; at=end; bool good=true; const auto next=[&] { const double v=std::strtod(at,&end); good=good && end!=at && std::isfinite(v); at=end; return v; };
    o.lifeYears=next(); o.grownYears=next(); o.brain=next(); o.knows=next(); const int how=int(next()); o.sees=how&1; o.oneMother=how&2; o.own=how&4; o.heads=next(); o.plenty=next(); o.apart=float(next()); if (o.oneMother) o.work={.62,.13,.24}; if (o.own) for (float& v:o.sway) v=float(next());
    if (!good || !(o.lifeYears>0) || !(o.grownYears>0) || !(o.heads>=1)) return false; grow(o); p=o; return true; }

} // namespace aiverse::genesis::selves
