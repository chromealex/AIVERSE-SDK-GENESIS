#pragma once
// A house up in the air for a scene: the same search for poles and sheets as on the ground (src/Frames.h), on a floor that hangs where src/Dwell.h put it. A trunk that bears
// the floor goes through the room, and the roof may lean on it. Nothing is dug, and no sheet is of earth. Floor, braces, posts and rungs are as thick as their load asks.
#include "DwellSite.h"
#include "Frames.h"
#include "Pieces.h"

namespace genesis::world {
inline constexpr double kAloftSafe=.4;      // share of the strength that is used, as poles::kMargin
struct AloftHouse { bool good=false; mass::Raised raised; mass::Mass ground; double net=0, kg=0, wide=0, high=0; };
/// at: one of the houses told, with floor>0. year: whose hands build it.
inline AloftHouse dwellAloft(const ShelterSite& s, const DwellFolk& f, const aiverse::genesis::dwell::Site& at, double year, std::uint64_t seed, int trials=3000) {
    using namespace aiverse::genesis; using frames::V; AloftHouse o; const auto m=f.own->at(year); const auto& stand=f.people.stand; const auto& mover=f.people.mover; const double g=s.place.gravity;
    cells::Site c; c.place=s.place; c.body=s.body; c.light=s.work.ground.flux; c.eyes=s.folk.bigEyes*(s.folk.day ? 1 : 3); c.people=std::max(1,at.users); c.time=m.time; c.plotWide=at.wide+.6; c.plotDeep=at.deep+.6; const double cell=s.body.heightM/4.5; c.have=cells::stuffs(m.hands,cell,c.time.fuelHours,c.soil,c.place.rainMm); pieces::lay(c,m.hands,cell);
    frames::Yard y(c,m.hands); y.hung=true; const double leafKg=y.leaf<0 ? 0 : y.skins[std::size_t(y.leaf)].dense; const auto leafKind=y.leaf<0 ? cells::Kind::Thatch : y.skins[std::size_t(y.leaf)].kind; std::erase_if(y.skins,[](const poles::Skin& q) { return q.alone || q.kind==cells::Kind::Cob || q.kind==cells::Kind::Turf || q.dense*q.thick>60; }); y.leaf=-1; for (std::size_t i=0;i<y.skins.size();++i) if (y.skins[i].kind==leafKind && y.skins[i].dense==leafKg) y.leaf=int(i);
    if (y.skins.empty() || y.rods.empty()) return o; const bool trunk=at.on==1; if (trunk) y.trees.push_back({0,0,stand.across(at.floor),stand.tallM-at.floor});
    frames::Life life(std::move(y),seed,trials); while (!life.step(1000)) {} const auto& k=life.kept(); const auto& yard=life.yard(); if (k.shape.sheets.empty() || k.verdict.net<=0) return o;
    // The floor: as wide as the house and a landing, on beams of the cheapest poles.
    const auto house=frames::raised(yard,k); double half=0, top=0; for (const auto& p:house.poles) for (const auto& v:{p.a,p.b}) { half=std::max({half,double(std::fabs(v[0])),double(std::fabs(v[1]))}); top=std::max(top,double(v[2])); } for (const auto& l:house.leaves) for (const auto& v:l.rim) top=std::max(top,double(v[2])); half=std::min(half,std::max(at.wide,at.deep)*.5+.8);
    const double A=4*half*half, land=mover.flies() ? std::min(6.,s.body.heightM*s.body.heightM*2) : .6*s.body.heightM, wide=std::sqrt(A+land), h=wide/2, each=150+k.told.kg/A, H=at.floor, G=stand.across(H)/2; const auto deck=poles::deck(each*g,wide/2,yard.rods,yard.skins,s.place,c.time,yard.tools,s.body,H); if (!deck.can) return o;
    const auto& r=yard.rods[std::size_t(deck.rod)]; const auto& sk=yard.skins[std::size_t(deck.skin)]; const auto stuff=std::uint8_t(int(r.kind)+1); std::uint16_t laid=1; auto& R=o.raised; const auto pole=[&](V a, V b, double d) { R.poles.push_back({{float(a.x),float(a.y),float(a.z)},{float(b.x),float(b.y),float(b.z)},float(d/2),float(r.wall),stuff,laid}); };
    const double under=H-deck.deep, weigh=(each+deck.kgM2)*A*g; const auto strut=[&](double N, double L) { double d=r.thick(L); while (d<r.wide && N>kAloftSafe*std::min(r.press*r.area(d),shelter::kPi*shelter::kPi*r.stiff*r.bends(d)/(L*L))) d*=1.05; return d; }; const auto beam=[&](double M) { double d=r.thin; while (d<r.wide && M/(r.bends(d)*2/d)>kAloftSafe*std::min(r.pull,r.press)) d*=1.05; return d; };
    const double main=beam(weigh/wide*wide*wide/64), z=under-main/2;
    if (at.on>0) {      // round one trunk, or from trunk to trunk: two beams on either side, struts down to the wood
        const double reach=trunk ? h : std::max(h,stand.apartM*.5+.3), grip=trunk ? std::max(.1,G)+main/2 : h*.6; for (double e:{-1.,1.}) { pole({e*grip,-(trunk ? h : h),z},{e*grip,h,z},main); pole({-reach,e*grip,z-main},{reach,e*grip,z-main},main); } ++laid;
        if (trunk) { const double out=h*.72, down=std::min(out*1.1,H*.6), L=std::hypot(out-G,down), N=weigh/4*L/down, d=strut(N,L); for (int q=0;q<4;++q) { const double x=q==0 ? 1 : q==1 ? -1 : 0, w=q==2 ? 1 : q==3 ? -1 : 0; pole({x*G,w*G,z-main-down},{x*out,w*out,z-main},d); } } }
    else { const int side=std::max(2,int(std::ceil(wide/2.5))+1); const double P=weigh/(side*side), d=std::max(strut(P,H),.08); for (int a=0;a<side;++a) for (int b=0;b<side;++b) { const double x=-h+wide*a/(side-1), w=-h+wide*b/(side-1); pole({x*.96,w*.96,-.9},{x*.96,w*.96,z-main/2},d); } ++laid; const double small=beam(weigh/wide/side*std::pow(wide/(side-1),2)/8); for (int a=0;a<side;++a) { const double x=(-h+wide*a/(side-1))*.96; pole({x,-h,z},{x,h,z},std::max(small,.06)); } }
    ++laid; const double joist=deck.beam; for (double x=-h+joist/2;x<=h;x+=deck.apart) if (!trunk || std::fabs(x)>G+joist/2) pole({-h,x,under+joist/2},{h,x,under+joist/2},joist); else { pole({-h,x,under+joist/2},{-G,x,under+joist/2},joist); pole({G,x,under+joist/2},{h,x,under+joist/2},joist); }
    ++laid; const auto sheet=[&](double x0, double y0, double x1, double y1) { if (x1-x0<.02 || y1-y0<.02) return; mass::Leaf l; const float at_=float(H-sk.thick); l.rim={{float(x0),float(y0),at_},{float(x1),float(y0),at_},{float(x1),float(y1),at_},{float(x0),float(y1),at_}}; l.out={0,0,1}; l.up={0,1,0}; l.thick=float(sk.thick); l.stuff=std::uint8_t(int(sk.kind)+1); l.laid=laid; R.leaves.push_back(std::move(l)); };
    if (trunk) { const double q=G+.04; sheet(-h,-h,h,-q); sheet(-h,q,h,h); sheet(-h,-q,-q,q); sheet(q,-q,h,q); } else sheet(-h,-h,h,h);
    ++laid; if (!mover.flies()) { const double x=h+.12, w=s.body.wideM*.6+.1; for (double e:{-1.,1.}) pole({x+H*.18,e*w,-.3},{x,e*w,H+1},.07); for (double v=.3;v<H;v+=s.body.heightM*.2) pole({x+(H-v)*.18,-w,v},{x+(H-v)*.18,w,v},.045);      // rungs and a rail for who climbs
        const double hand=H+s.body.heightM*.55; for (double e:{-1.,1.}) { pole({-h,e*h,hand},{h,e*h,hand},.05); for (double a:{-1.,0.,1.}) pole({a*h,e*h,H},{a*h,e*h,hand},.05); } pole({-h,-h,hand},{-h,h,hand},.05); }
    for (auto p:house.poles) { p.a[2]=float(p.a[2]+H); p.b[2]=float(p.b[2]+H); p.laid=std::uint16_t(p.laid+laid); R.poles.push_back(p); } for (auto l:house.leaves) { for (auto* q:{&l.rim,&l.cap}) for (auto& v:*q) v[2]=float(v[2]+H); l.laid=std::uint16_t(l.laid+laid); R.leaves.push_back(std::move(l)); }
    o.net=k.verdict.net; o.wide=wide; o.high=top+H; o.kg=k.told.kg+deck.kgM2*wide*wide; o.ground=frames::dug(k,std::uint32_t(seed)); o.good=R.good(); return o; }
} // namespace genesis::world
