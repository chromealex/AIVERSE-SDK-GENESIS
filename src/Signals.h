#pragma once
// GENESIS, by what a body tells the others how it feels, and how it meets, threatens, fears, plays, rests and looks. Nothing here is a custom of ours: each part of a body moves by so many metres, the
// eye, the ear, the nose of its own kind take that in as far as Senses.h says, and each mood has to be told over a distance of its own. What is told farthest for that need, by the part that says most
// about it, is what they use.
//
//   anger    has to be read before a blow lands. It says how large and how well armed one is, so a part tells it by the area it adds to the outline, a weapon by being shown (Morton 1977; Maynard Smith & Harper 2003)
//   fear     has to reach those of one's own who look elsewhere: what has to be looked at tells it badly
//   greeting asks who it is: by the sense that knows one from another at arm's length; the weapon is turned away
//   play     has to be told all the while the body moves, and that it is not anger; who greets by touch comes near first
//   a face   moves where skin is soft and warm blooded, where the kind sees such small things at the distance of a talk, and where there are enough of them to be told apart (Burrows 2008; Dobson 2009)
//   gaze     follows from where the eyes stand: who has them at the sides turns one of them to what it looks at
//
//   const auto m=signals::manner(body);      // Manner.h
#include "Manner.h"
#include "Senses.h"

namespace aiverse::genesis::signals {
using namespace manners;
/// A body as the others notice it. Metres; 0: it has none of it.
struct Body {
    senses::Site site; senses::Senses sense; senses::Share share;
    double tall=1, kg=60, head=.2, speed=6; bool warm=true, soft=true;      // tall: the longest side of its outline; soft: skin that muscles can pull, no beak, shell or stone
    double ears=0, crest=0, ruff=0, tail=0, wings=0, feelers=0, arms=0, teeth=0, horns=0, claws=0, shell=0;      // each its length; ruff: radius; arms: those that are free of the ground
    double paint=0, glow=0, field=0; bool grips=false, voice=true;      // voice: it has something to call with; paint: how much of the skin changes colour at will, 0..1; glow: lights of its own; grips: arms or feelers that feel what they lie on
    int eyes=2; double off=0; bool ring=false, stalks=false;      // off: radians between straight ahead and the way an eye looks
    double band=20, foe=0;      // band: how many know each other; foe: weight of who hunts it against its own
};
struct Told { std::array<double,kParts> reach{}; std::array<std::array<double,kParts>,kMoods> worth{}; double face=0; };

namespace detail {
inline double part(double a, double b) { return a>0 ? a/(a+b) : 0; }
}

/// How far each part is understood and what it is worth for each mood.
inline Told told(const Body& b) {
    using namespace detail; Told o; const auto& s=b.site; const auto& e=b.sense; const double H=b.tall;
    // ---- metres over which each is read: what moves, seen by an eye of the same kind in the light it lives in; heard, smelt, felt
    const double lit=1-e.dark*(s.dark>0), open=s.water ? 25 : 1/(s.trees*s.trees/25+(1-s.trees)/1000), sky=s.water ? dmath::exp(-.05*s.depth) : 1, thick=s.water ? .06 : 4e-5*s.air/1.2;
    const auto seen=[&](double moves, bool own=false) { if (moves<=0 || e.eye<=0 || !b.eyes) return 0.; const auto by=[&](double light) { return senses::detail::sight(e.eye,moves*.5,own ? std::max(light,1e15) : light,thick,false); }; const double far=lit*by(senses::kNoon*s.light*sky)+(1-lit)*by(senses::kNight*s.night*sky); return far*open/(far+open); };      // GIVEN(half): a part tells one state from another by half of the way it can move
    auto& r=o.reach; const auto at=[&](Part p) -> double& { return r[std::size_t(p)]; };
    const double weapon=std::max({b.teeth*2,b.horns,b.claws}); const bool facial=b.warm && b.soft && b.eyes>0;
    at(Part::Stance)=seen(.15*H); at(Part::Face)=facial ? seen(.05*b.head) : 0; at(Part::Ears)=seen(.7*b.ears); at(Part::Crest)=seen(.8*b.crest); at(Part::Ruff)=seen(b.ruff); at(Part::Colour)=b.paint>0 ? seen(.12*H) : 0; at(Part::Light)=b.glow>0 ? seen(.10*H,true) : 0;
    at(Part::Arms)=seen(.7*b.arms); at(Part::Weapon)=seen(weapon); at(Part::Tail)=seen(.8*b.tail); at(Part::Wings)=seen(b.wings); at(Part::Feelers)=std::max(seen(.4*b.feelers),b.feelers);
    at(Part::Voice)=b.voice && e.callHz>0 && b.share.hear>.05 ? senses::detail::reaches(e.callDb,senses::detail::noise(s,e.callHz)+6,senses::detail::swallows(s,e.callHz)) : 0;
    at(Part::Scent)=(1.2+4*b.share.smell)*std::sqrt(H)*(b.share.smell>.03); at(Part::Touch)=std::max({b.arms,b.feelers,.4*H}); at(Part::Current)=b.field>0 ? 4*b.field : 0;
    // ---- a face that moves costs muscles and nerves of its own
    const double talk=2*H; o.face=facial ? part(std::pow(at(Part::Face)/talk,1.5),1)*part(b.band-1,6)*std::min(1.,.4+b.share.see) : 0;
    // ---- what a part says about a mood
    const double front=.3*H*H; const auto grows=[&](double area) { return part(area,.15*front); }; const double knows=part(b.share.smell,.12), hears=part(b.share.hear,.12), facing=b.off>.6 ? .7 : 1, feels=(b.grips ? 1 : .55)*std::max(b.share.touch,.3);
    // GIVEN(meanings): what a part tells of a mood when it is read without fault, 0..1; one table for all beasts, set by fourteen of the Earth (tests/Signals.cpp).
    const std::array<std::array<double,kParts>,kMoods> means{{
        //  stance face ears crest ruff colour light arms weapon tail wings feelers voice scent touch current
        {{.08,.85*o.face*facing,.25,.55*part(b.crest/b.head,.3),.55*part(b.ruff/b.head,.3),.90*b.paint,.90*b.glow,.30,.05,.35*part(b.tail/H,.3),.20,.55*feels+.35*knows,.55*hears,.85*knows,.65*feels,.95*b.field}},
        {{.75*grows(.045*H*H),.62*o.face*facing,.85*grows(1.2*b.ears*b.ears),.85*grows(b.crest*b.head),.95*grows(3.14*b.ruff*b.ruff),.80*b.paint,.80*b.glow,.60*grows(.25*b.arms*H),.85*part(weapon/H,.03),.45*grows(.1*b.tail*b.tail),.85*grows(.6*b.wings*b.wings),.15,.60*hears,.10*knows,0,.85*b.field}},
        {{.20,.30*o.face,.25,.20,.15,.35*b.paint,.40*b.glow,.15,.05,.35*part(b.tail/H,.3),.20,.15,.85*hears,.55*knows*part(b.band,400),.15*feels,.6*b.field}},
        {{.45,.75*o.face,.25,.35*part(b.crest/b.head,.3),.25,.55*b.paint,.55*b.glow,.35,0,.40*part(b.tail/H,.3),.25,.35,.45*hears,.15*knows,.45*feels,.5*b.field}}}};
    // GIVEN(needs): two greet at one and a half lengths of a body; anger is read half a second of a run before it lands; a band stands three bodies apart; those who play are two apart.
    const std::array<double,kMoods> need{1.5*H,.5*b.speed+H,3*H*std::sqrt(std::max(b.band,1.)),2*H}; const double hunted=part(b.foe,.12);
    for (int m=0;m<kMoods;++m) for (int p=0;p<kParts;++p) { const double q=std::pow(r[std::size_t(p)]/(m==int(Mood::Greet) && p==int(Part::Touch) ? .5*H : need[std::size_t(m)]),1.5); double w=means[std::size_t(m)][std::size_t(p)]*q/(1+q); if (p==int(Part::Voice) && (m==int(Mood::Greet) || m==int(Mood::Play))) w*=1-.25*hunted; o.worth[std::size_t(m)][std::size_t(p)]=w; }      // a voice tells a hunter too
    return o;
}

inline Manner manner(const Body& b, const Told& t) {
    using namespace detail; Manner o; o.known=true; o.face=float(t.face); const double H=b.tall;
    for (int m=0;m<kMoods;++m) { const auto& w=t.worth[std::size_t(m)]; int a=0; for (int p=1;p<kParts;++p) if (w[std::size_t(p)]>w[std::size_t(a)]) a=p; int c=a ? 0 : 1; for (int p=0;p<kParts;++p) if (p!=a && w[std::size_t(p)]>w[std::size_t(c)]) c=p; o.first[std::size_t(m)]=Part(a); o.second[std::size_t(m)]=Part(c); }
    switch (o.first[0]) { case Part::Scent: o.meet=Meet::Sniff; break; case Part::Touch: case Part::Feelers: o.meet=Meet::Touch; break; case Part::Voice: o.meet=Meet::Call; break; case Part::Current: o.meet=Meet::Beside; break; default: o.meet=Meet::Show; }
    o.meetM=float(o.meet==Meet::Sniff ? .55*H : o.meet==Meet::Touch ? std::max(.55*H,.9*std::max(b.arms,b.feelers)) : o.meet==Meet::Call ? 2.2*H : o.meet==Meet::Beside ? .8*H : 1.3*H);
    // What strikes: teeth or horns where they are more than a trace, a pincer, arms, or the whole weight.
    o.strike=b.claws>0 ? Strike::Claws : b.teeth>.06*b.head ? Strike::Teeth : b.horns>.4*b.head ? Strike::Horns : b.arms>0 ? Strike::Arms : Strike::Body;
    // ---- to look. Two eyes see one thing together as long as it lies in the fields of both: beyond some thirty degrees off the front the sharp part of an eye no longer gets there.
    if (!b.eyes) o.gaze=b.share.hear>=b.share.smell ? Gaze::Listen : Gaze::Nose; else if (b.ring) o.gaze=Gaze::Round; else if (b.stalks) o.gaze=Gaze::Stalks; else if (b.eyes==1) o.gaze=Gaze::Sway; else if (b.off>.6) { o.gaze=Gaze::Aside; o.turn=float(std::min(b.off,1.4)); }
    // ---- to rest: a warm body rolls up in the cold and lies open in the heat; one that is hunted and lives by its legs rests on them.
    const double hunted=part(b.foe,.12); o.draws=b.shell>0; o.shy=float(std::clamp(hunted*part(b.speed,4)*(1-.5*part(b.band,40))*(b.shell>0 ? .4 : 1)*(b.teeth+b.horns+b.claws>0 ? .6 : 1),0.,1.));
    o.repose=o.shy>.42 ? Repose::Watch : b.warm && b.site.C<7 ? Repose::Curled : b.site.C>27 && !b.site.water ? Repose::Spread : Repose::Sat;
    // GIVEN(room): a stranger is worth a look within six heights of who sees well, half of that of who does not.
    o.roomM=float(H*(3+3*b.share.see)*(1+.5*o.shy)); return o;
}
inline Manner manner(const Body& b) { return manner(b,told(b)); }
} // namespace aiverse::genesis::signals
