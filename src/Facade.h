#pragma once
// GENESIS, what the face of a building looks like and why: how much of a wall lets light through on every side, what stands before it as shade, what colour it has, what burns behind it at
// night and in which colour, by what a passer-by is called, and what grows in the court. Rise.h, Tall.h and Cells.h say where the wall stands; nothing here moves it.
//
//   facade::Place p;  p.sky=...;  p.folk=...;  p.coats=...;          const auto l=facade::look(p);      // some milliseconds, so it is asked for every visitor's own people
//   l.side[a][s]      a: 0 the oldest houses, 1 those of today; s: 0 towards the star, 1 beside, 2 away      share of glass, panes, shade that lies, shade that stands
//   l.lamp[]          the cheapest light, that of a home, that of fine work: its lines, its colour to US, and how bright it is to us against to them
//   l.sign            by which sense, how large a letter, in which lines;   l.garden;   l.coat(year,use,dice)      which of p.coats a house wears
//   l.lit(hour)       which share of the rooms has light on, hours after noon
//
// Nobody is told that there are windows. Glass lets out heat, costs work and brings light: to an eye that is awake while the star is up. Who has no eyes, or sleeps by day, gets no light
// out of it, only the warmth of the star, and that is worth something only where it is cold. So a people of the night lives behind shut walls and a blind one lights no lamp at all.
// The colour of the lamps: lines are laid where the cells of THEIR eye take them up, for the least power and for as true colours as it is worth. We see what is left for our eye of that.
//
// Rough: one storey of one metre of wall, three days of a year, no wind through open windows. The same numbers give the same face on every machine. No engine, no files.
// docs/facade.md tells it in words and names every number that is only taken.
#include "Pigment.h"
#include "Taste.h"
#include <vector>

namespace aiverse::genesis::facade {
/// How far water is carried on in one set of pipes, m of height: above that a storey of tanks and pumps starts anew, and the lifts and the air with it.
inline double tier(double gravity) { return 6e5/(1000*std::max(gravity,.5)); }      // GIVEN(facade-taps): taps and joints that hands can open bear six bar
using Rgb=std::array<double,3>;
inline constexpr double kPi=3.14159265358979323846;

/// light: of the star, the Earth 1; bars: of the air; latDeg, tiltDeg: how high the star climbs and how that changes; locked: it stands still, sunHigh degrees up, towards `to` (of the axes of whoever asks).
struct Sky { double starK=5772, light=1, bars=1, latDeg=40, tiltDeg=23, dayHours=24, warmC=20, coldC=3, swingC=8, cloud=.5, rainMm=800, stormMps=35, gravity=9.81; bool locked=false; double sunHigh=30; std::array<double,3> to{0,0,0}; };
/// need: of the light our eye asks for the same work; wake: hours of 24 they are up; both: as much of it by night as by day, from the afternoon into the small hours. hear, touch, smell, field: 0..1. sharp: lines in a degree.
struct Folk { taste::Senses eye{3,{430,530,570,0},40,.5,.5}; bool sees=true, day=true, both=false; double hear=.5, need=1, wake=16, heightM=1.7, watts=95, comfortC=21, bears=4, smell=.4, field=0, plants=.5, charm=.1, comeMps=1.3; bool water=false; double callerHours=160; };
/// What a wall can be covered with. hours: work for a m2; lasts: years; liked: 0..1 (Taste.h, Liking.h); dye: it is there for its colour alone.
struct Coat { Rgb colour{.4,.38,.34}; double hours=1, lasts=30, liked=.5, gloss=0; bool dye=false; };
/// mjHours: work for a megajoule; floor: hours a year a m2 of good floor is worth, dark: what is left of that without day (Rise.h). lines: they can make light of any one wavelength; else something hot glows.
struct Place { Sky sky; Folk folk; std::vector<Coat> coats; double mjHours=.002, floor=5, dark=.4, rate=.07, roomM2=40, storeyM=3.24, courtM=45, houseM=35, callers=1; bool lines=true, pumps=true, brittle=true; double hotK=1900; std::uint64_t seed=1; };

struct Side { double glass=0, lies=0, stands=0, coated=0, wool=.1; int panes=1; double net=-1e300, warm=0, cool=0, lamp=0, day=0; };      // glass: of the wall; lies, stands: depth of the shade over a storey and over a bay; coated: how much of the heat beyond their eye is kept out; warm, cool, lamp: MJ a year for a metre of wall; day: share of their waking hours with enough of it
struct Lamp { std::array<double,4> nm{}, power{}; int lines=0; double perWatt=0, off=0, seen=0; Rgb colour{1,1,1};
    /// What a screen shows of it: a white lamp as bright to them as this one to us is 1, 1, 1.
    Rgb screen() const { const double y=.2126*colour[0]+.7152*colour[1]+.0722*colour[2], k=std::min(seen/std::max(y,.02),4.); return {colour[0]*k,colour[1]*k,colour[2]*k}; } };      // off: how far colours go wrong under it; seen: how bright to us for as much light to them, a lamp of our own 1; colour: ours, the brightest part 1
enum class By : std::uint8_t { None, Sight, Sound, Smell, Touch, Field };
struct Sign { By by=By::None; bool glows=false; double letterM=0, readM=0, worth=0; std::array<double,6> each{}; std::array<Lamp,3> hue{}; int hues=0; };      // hue: their purest lines
struct Garden { double ground=0, roof=0, pool=0, walkM=1.5, light=0, growth=0; };
struct Look { std::array<std::array<Side,3>,2> side; std::array<Lamp,3> lamp; double bayM=1.6, paneM=.006, ways=0, blunt=4, tall=1.5; Sign sign; Garden garden; std::vector<double> share; Place asked;
    double lit(double hour) const; int coat(double young, int use, double dice) const; };

namespace detail {
inline constexpr int kLo=320, kStep=20, kN=110;      // 320..2500 nm
inline double nm(int i) { return kLo+kStep*i; }
inline double cell(double centre, double l) { const double t=(l-centre)/36; return t*t>40 ? 0 : dmath::exp(-.5*t*t); }
inline double catches(const taste::Senses& e, double l) { double q=0; for (int i=0;i<e.cones;++i) q+=cell(e.nm[std::size_t(i)],l); return q*l/550/std::max(e.cones,1); }      // cells count grains of light, not their power
inline const taste::Senses& ours() { static const taste::Senses s{3,{430,530,570,0},40,.5,.5}; return s; }
using Spectrum=std::array<double,kN>;
/// W/m2 in every step of wavelength over the air.
inline Spectrum star(double K, double light) { Spectrum s; double all=0; for (int i=0;i<kN;++i) all+=s[std::size_t(i)]=pigment::detail::planck(nm(i),K,false); double full=0; for (int i=0;i<90;++i) full+=pigment::detail::planck(100+100.*i,K,false)*5; for (auto& v:s) v*=1361*light/std::max(full,all); return s; }
/// Straight from the star and out of the sky on level ground: beyond their eye's red and all of it, and light as they have it, in our lux.
struct Shine { double watts=0, light=0; }; struct Beam { Shine straight, sky; };
struct Air { Spectrum top; std::array<double,kN> tau{}, eye{}; double unit=1;
    Air(const Sky& s, const taste::Senses& e) : top(star(s.starK,s.light)) { double a=0, b=0; const auto sun=star(5772,1); for (int i=0;i<kN;++i) { const double l=nm(i)/1000; tau[std::size_t(i)]=s.bars*(.0088/(l*l*l*l)+.10*dmath::pow(l,-1.3)*.5+(l>.9 ? .18 : 0)); eye[std::size_t(i)]=catches(e,nm(i)); a+=sun[std::size_t(i)]*catches(ours(),nm(i)); b+=sun[std::size_t(i)]; } unit=98*b/a; }      // ninety-eight lumens of a watt of our sun
    Beam at(double high, double cloud) const { Beam o; const double s=dmath::sin(high); if (s<=.01) return o; const double m=1/(s+.05); for (std::size_t i=0;i<std::size_t(kN);++i) { const double q=dmath::exp(-tau[i]*m), d=top[i]*q*s*(1-cloud), k=top[i]*s*((1-q)*.5*(1-cloud)+.45*cloud); o.straight.watts+=d; o.sky.watts+=k; o.straight.light+=d*eye[i]*unit; o.sky.light+=k*eye[i]*unit; } return o; } };

/// One moment of a day: where the star stands against every side, and what it sends there. share: hours of a year.
struct Hour { double hours=0, outC=0, awake=0, level=0; Beam beam; std::array<double,3> on{}, rise{}, off{}; };      // on: straight light on a wall against level ground; rise: tangent of its height as the wall has it; off: how far sideways
inline double up(const Place& p, double hour) { const double noon=p.folk.both ? 7 : p.folk.day ? 1 : 13, half=p.folk.wake/2, d=std::fabs(hour-noon), far=std::min(d,24-d); return std::clamp((half+.75-far)/1.5,0.,1.); }      // their day is long or short as the planet's; GIVEN(facade-noon): the middle of it an hour after noon or midnight
inline std::vector<Hour> year(const Place& p, const Air& air) {
    std::vector<Hour> o; const auto& s=p.sky; const double lat=std::fabs(s.latDeg)*kPi/180; for (int season=0;season<3;++season) { const double dec=(1-season)*s.tiltDeg*.85*kPi/180, mean=season==0 ? s.warmC : season==2 ? s.coldC : (s.warmC+s.coldC)/2; for (int h=0;h<12;++h) { const double hour=2*h+1., a=(hour-12)*kPi/12; Hour e; e.hours=8766./36*(season==1 ? 2 : 1)*.75; e.outC=mean+s.swingC/2*dmath::cos((hour-15)*kPi/12); e.awake=up(p,hour-12<0 ? hour+12 : hour-12); 
            double sinH, x, y; if (s.locked) { const double k=s.sunHigh*kPi/180; sinH=dmath::sin(k); x=0; y=-dmath::cos(k); e.outC=mean; e.awake=p.folk.wake/24; } else { sinH=dmath::sin(lat)*dmath::sin(dec)+dmath::cos(lat)*dmath::cos(dec)*dmath::cos(a); x=dmath::cos(dec)*dmath::sin(a); y=dmath::sin(lat)*dmath::cos(dec)*dmath::cos(a)-dmath::cos(lat)*dmath::sin(dec); y=-y; }      // y<0: towards the star at noon
            const double high=dmath::atan2(sinH,std::sqrt(std::max(1e-9,1-sinH*sinH))); e.beam=air.at(high,s.cloud); if (sinH>.01) for (int k=0;k<3;++k) { const double n=k==0 ? -y : k==2 ? y : std::fabs(x)*.5, t=k==1 ? std::fabs(y) : std::fabs(x), in=k==1 ? std::fabs(x) : n; e.on[std::size_t(k)]=std::min(std::max(0.,n)/std::max(sinH,.06),8.); e.rise[std::size_t(k)]=sinH/std::max(in,.05); e.off[std::size_t(k)]=t/std::max(in,.05); } o.push_back(e); } } return o; }      // of two sides beside it one is in the light at a time, so half

/// What one metre of wall of one storey brings and costs a year. dear: how much more work glass was when it was built.
inline void weigh(const Place& p, const std::vector<Hour>& year, const Lamp& lamp, int k, double dear, double view, Side& o) {
    const auto& f=p.folk; const double H=p.storeyM, D=2.6*H, A=o.glass*H, W=H-A, cop=p.pumps ? 3 : .8, wall=1/(.17+o.wool/.04), pane=1/(.17+.18*(o.panes-1)), clear=dmath::pow(.88,double(o.panes))*(1-.12*o.coated), eyeShare=.5, heat=clear*(eyeShare+(1-eyeShare)*(1-.85*o.coated)), G=A*pane+W*wall+D*.33*.25;      // GIVEN(facade-airing): a quarter of the air an hour, the rest gives its warmth back
    const double lies=1/(1+.55*o.lies), stands=1/(1+.45*o.stands); double warm=0, cool=0, burn=0, bright=0, awake=0; for (std::size_t i=0;i<year.size();i+=12) { double cold=0, hot=0, hours=0; for (std::size_t j=i;j<i+12;++j) { const auto& e=year[j]; const auto q=std::size_t(k); hours=e.hours;
            const double shade=(1-std::clamp(o.lies*e.rise[q]/std::max(o.glass,.05),0.,1.))*(1-std::clamp(o.stands*e.off[q],0.,1.)), straight=e.on[q]*shade, sky=.5*view*lies*stands, bounce=.10*view; const double in=A*heat*(e.beam.straight.watts*(straight+bounce)+e.beam.sky.watts*(sky+bounce)); const double lux=o.glass*clear*(e.beam.straight.light*(std::min(straight,.25)*.35+bounce)+e.beam.sky.light*(sky+bounce));      // straight light on the eye is shut out: a blind is drawn and a third of a quarter comes round it
            double lampW=0, day=0; if (f.sees) { const double need=300*f.need, burnt=need*lamp.perWatt/(lamp.perWatt+30); for (int d=0;d<3;++d) { const double x=D*(d+.5)/3, l=lux*.9/(1+x*x/(H*H)*1.4); day+=(1-dmath::exp(-l/need))/3; lampW+=std::max(0.,burnt-l)/std::max(lamp.perWatt,.05)*D/3; } if (straight>.05 && o.glass>0) day*=1-.25*std::min(1.,straight); lampW*=e.awake; }      // GIVEN(facade-work): three hundred lux for our eye, and by lamps as much of it as they are cheap
            awake+=e.awake*hours; bright+=day*e.awake*hours; burn+=lampW*hours; const double own=D*(f.watts/p.roomM2+(2+3*e.awake))+lampW, sun=in, gap=e.outC-f.comfortC, soak=W*wall*.045*.6*(e.beam.straight.watts*e.on[q]+e.beam.sky.watts*sky), Q=own+sun+soak+G*gap; if (Q<0) cold-=Q; else { const double free=gap<-1 ? std::min(Q,D*.33*6*-gap) : 0; hot+=Q-free; } }
        const double keep=std::min(cold,hot)*.6; cold-=keep; hot-=keep; warm+=std::max(0.,cold-f.bears*G*6)*hours; cool+=std::max(0.,hot-f.bears*G*6)*hours; }      // walls hold a part of the day for the night
    o.warm=warm*.0036; o.cool=cool*.0036; o.lamp=burn*.0036; o.day=awake>0 ? bright/awake : 0;
    const double work=A*(3+2.5*o.panes+2*o.coated)*dear+(A>0 ? 1.2*dear : 0)+W*(2.5+o.wool*30)+H*(o.lies+o.stands)*5+A*A*.15; double worth=f.sees ? D*p.floor*(1-p.dark)*o.day : 0; if (f.sees && !f.day) worth-=.12*A*p.floor*clear*view; o.net=worth-((o.warm+o.cool)/cop+o.lamp)*p.mjHours*12-work*p.rate;      // GIVEN(facade-grid): a megajoule at the wall costs twelve at the source, with its wires; day in the room of those who sleep has to be shut out
}
inline Side seek(const Place& p, const std::vector<Hour>& year, const Lamp& lamp, int k, double dear, double view, std::uint64_t dice) {
    const auto luck=[&] { dice^=dice<<13; dice^=dice>>7; dice^=dice<<17; return double(dice>>11)*0x1p-53; }; Side best; best.glass=0; weigh(p,year,lamp,k,dear,view,best); for (int t=0;t<420;++t) { Side q=best; const bool wide=t<140; const double s=wide ? 1 : .25*(1-t/520.); const int g=int(luck()*6); if (wide || g==0) q.glass=std::clamp(wide ? luck()*.94 : q.glass+s*(luck()-.5),0.,.92); if (wide ? luck()<.6 : g==1) q.lies=std::max(0.,wide ? luck() : q.lies+s*(luck()-.5)); if (wide ? luck()<.6 : g==2) q.stands=std::max(0.,wide ? luck() : q.stands+s*(luck()-.5)); if (wide || g==3) q.panes=1+int(luck()*4); if (wide || g==4) q.coated=std::clamp(wide ? luck() : q.coated+s*(luck()-.5),0.,1.); if (wide || g==5) q.wool=std::clamp(wide ? .5*luck()*luck() : q.wool+.4*s*(luck()-.5),.005,.8); if (q.lies<.03) q.lies=0; if (q.stands<.03) q.stands=0; if (q.glass<.02) { q.glass=0; q.lies=q.stands=0; } weigh(p,year,lamp,k,dear,view,q); if (q.net>best.net) best=q; } return best; }

/// What light is to us: through cells like ours (Taste.h, the same model as theirs), so that what is white to eyes like ours comes out white; then to a screen (Hunt, Pointer and Estevez).
/// Daylight on open ground at noon, straight and out of the sky.
inline double daylight(double top, double tau) { const double q=dmath::exp(-tau*1.2); return top*(q+.5*(1-q)); }
/// Our own noon: the white that all colours here are told against.
inline Spectrum noon() { const Air a(Sky{},ours()); Spectrum s; for (std::size_t i=0;i<std::size_t(kN);++i) s[i]=daylight(a.top[i],a.tau[i]); return s; }
struct Told { Rgb colour{1,1,1}; double bright=0; };
inline Told ourEye(const std::array<double,3>& cell_) { static const std::array<double,3> white=[] { const auto sun=noon(); std::array<double,3> w{}; for (int i=0;i<kN;++i) for (int c=0;c<3;++c) w[std::size_t(c)]+=sun[std::size_t(i)]*nm(i)*cell(ours().nm[std::size_t(c)],nm(i)); return w; }();
    const double S=cell_[0]/white[0], M=cell_[1]/white[1], L=cell_[2]/white[2], X=.95047*(1.91020*L-1.11212*M+.20191*S), Y=.37095*L+.62905*M, Z=1.08883*S; Told t; Rgb c{3.2406*X-1.5372*Y-.4986*Z,-.9689*X+1.8758*Y+.0415*Z,.0557*X-.2040*Y+1.0570*Z}; const double least=std::min({c[0],c[1],c[2],0.}); for (auto& v:c) v-=least; const double top=std::max({c[0],c[1],c[2],1e-30}); for (auto& v:c) v/=top; t.colour=c; t.bright=Y*white[1]; return t; }
/// seen: against as many of our own lumens out of a white lamp.
template<class F> inline void told(Lamp& l, F&& each, double theirs) { std::array<double,3> own{}; each([&](double x, double w) { for (int c=0;c<3;++c) own[std::size_t(c)]+=w*x*cell(ours().nm[std::size_t(c)],x); }); const auto t=ourEye(own); static const double white=[] { const auto sun=noon(); std::array<double,3> w{}; double L=0; for (int i=0;i<kN;++i) { for (int c=0;c<3;++c) w[std::size_t(c)]+=sun[std::size_t(i)]*nm(i)*cell(ours().nm[std::size_t(c)],nm(i)); L+=sun[std::size_t(i)]*catches(ours(),nm(i)); } return ourEye(w).bright/L; }(); l.colour=t.colour; l.seen=theirs>0 ? t.bright/theirs/white : 0; }
inline void told(Lamp& l, const taste::Senses& e) { double L=0; for (int i=0;i<l.lines;++i) L+=l.power[std::size_t(i)]*catches(e,l.nm[std::size_t(i)]); told(l,[&](auto&& put) { for (int i=0;i<l.lines;++i) put(l.nm[std::size_t(i)],l.power[std::size_t(i)]); },L); }
/// Light for this eye. fine: how much true colours are worth against power.
inline Lamp lamp(const Place& p, const Air& air, double fine, std::uint64_t dice) {
    Lamp best; const auto& e=p.folk.eye; const int n=e.cones; if (!p.folk.sees || n<1) return best; const double plug=.42; constexpr int kThings=8; const auto thing=[](int t, double l) { return .5+.42*dmath::sin(2*kPi*l/(t<4 ? 330 : 170)+t*kPi/2); };      // GIVEN(facade-plug): so much of the current leaves as light; things of eight colours to be told apart
    std::array<std::array<double,4>,kThings> want{}; std::array<double,4> white{}; for (int i=0;i<kN;++i) { const double w=daylight(air.top[std::size_t(i)],air.tau[std::size_t(i)])*nm(i); for (int c=0;c<n;++c) { const double k=w*cell(e.nm[std::size_t(c)],nm(i)); white[std::size_t(c)]+=k; for (int t=0;t<kThings;++t) want[std::size_t(t)][std::size_t(c)]+=k*thing(t,nm(i)); } } for (int c=0;c<n;++c) for (auto& w:want) w[std::size_t(c)]/=std::max(white[std::size_t(c)],1e-12);
    if (!p.lines) { best.lines=0; double L=0, all=0; for (int l=300;l<6000;l+=20) { const double w=pigment::detail::planck(l,p.hotK,false); all+=w; L+=w*catches(e,l); } best.perWatt=air.unit*L/all*.6; { Rgb c{}; double Y=0, T=0; for (int l=360;l<800;l+=20) { const auto q=pigment::detail::cie(l); const double w=pigment::detail::planck(l,p.hotK,false); Y+=w*q[1]; T+=w*catches(ours(),l); c[0]+=w*(3.2406*q[0]-1.5372*q[1]-.4986*q[2]); c[1]+=w*(-.9689*q[0]+1.8758*q[1]+.0415*q[2]); c[2]+=w*(.0557*q[0]-.2040*q[1]+1.0570*q[2]); } double top=1e-30; for (auto& v:c) { v=std::max(v,0.); top=std::max(top,v); } for (auto& v:c) { v/=top; v/=.4+.6*v; } best.colour=c; best.seen=T/std::max(L,1e-30); }      // GIVEN(facade-used): whoever stands in the light of a fire has got used to it by six tenths, and so has the camera; a glow is broad: the observer of 1931 has it right where three narrow cells have not
        best.off=.3; return best; }
    const auto luck=[&] { dice^=dice<<13; dice^=dice>>7; dice^=dice<<17; return double(dice>>11)*0x1p-53; }; double least=1e300; const auto cost=[&](Lamp& l) { double L=0, all=0; std::array<double,4> own{}; std::array<std::array<double,4>,kThings> back{}; for (int i=0;i<l.lines;++i) { const double w=l.power[std::size_t(i)], x=l.nm[std::size_t(i)]; all+=w; L+=w*catches(e,x); for (int c=0;c<n;++c) { const double k=w*x*cell(e.nm[std::size_t(c)],x); own[std::size_t(c)]+=k; for (int t=0;t<kThings;++t) back[std::size_t(t)][std::size_t(c)]+=k*thing(t,x); } }
        if (L<=0) return 1e300; double off=0, sum=0, fair=0; for (int c=0;c<n;++c) { sum+=own[std::size_t(c)]; fair+=white[std::size_t(c)]; } for (int c=0;c<n;++c) { const double k=own[std::size_t(c)]/sum-white[std::size_t(c)]/fair; off+=k*k*14; for (int t=0;t<kThings;++t) { const double d=(own[std::size_t(c)]>0 ? back[std::size_t(t)][std::size_t(c)]/own[std::size_t(c)] : 0)-want[std::size_t(t)][std::size_t(c)]; off+=d*d/kThings; } } l.off=std::sqrt(off/n); l.perWatt=air.unit*L/all*plug; return 100/l.perWatt+fine*l.off; };
    for (int t=0;t<2600;++t) { Lamp q=best; if (t<500 || !best.lines) { q.lines=1+int(luck()*4); for (int i=0;i<q.lines;++i) { q.nm[std::size_t(i)]=std::clamp(e.nm[std::size_t(int(luck()*n))]+120*(luck()-.5),330.,1100.); q.power[std::size_t(i)]=.05+luck(); } } else { const auto i=std::size_t(luck()*q.lines); if (luck()<.5) q.nm[i]=std::clamp(q.nm[i]+40*(luck()-.5),330.,1100.); else q.power[i]=std::max(.01,q.power[i]*dmath::exp(luck()-.5)); } const double c=cost(q); if (c<least) { least=c; best=q; } }
    double L=0; for (int i=0;i<best.lines;++i) L+=best.power[std::size_t(i)]*catches(e,best.nm[std::size_t(i)]); for (auto& w:best.power) w/=L; told(best,e); return best;
}
/// How wide one pane is: a wide one is thick and hard to lift, a narrow one wants many frames.
/// And its outline: pull gathers where an edge bends sharply (Openings.h), which breaks a brittle wall and not one that yields; light goes deep from what is high up, and frames cost by the metre.
inline void bay(const Place& p, Look& o) { o.blunt=p.brittle ? 2.4 : 7; o.tall=1; { double most=-1e300; const double A=std::max(.4,o.side[1][0].glass*p.storeyM*1.6); for (double k=.4;k<4;k*=1.05) { const double h=std::min(std::sqrt(A*k),p.storeyM*.88), w=A/h, w_=A*p.floor*(1-p.dark)*.5*h/(h+p.storeyM)-2*(h+w)*2.2*p.rate*2; if (w_>most) { most=w_; o.tall=h/w; } } }
    double least=1e300; const double q=.5*1.22*p.sky.bars*p.sky.stormMps*p.sky.stormMps*1.5, load=std::max(10.,20*p.folk.heightM/1.7*9.81/p.sky.gravity)*4, high=p.storeyM*std::max(.3,o.side[1][0].glass); for (double b=.3;b<7;b*=1.04) { const double t=std::max(.004,std::min(b,high)*std::sqrt(.75*q/15e6)), kg=2500*t*b*high, c=2500*t*high*(.05)*(1+kg/load)+2.2*high/b; if (c<least) { least=c; o.bayM=b; o.paneM=t; } } }

inline Sign sign(const Place& p, const Air& air) {
    Sign s; const auto& f=p.folk; const double see=std::max(4.,f.comeMps*4), wind=4;      // GIVEN(facade-heed): whoever passes needs four seconds to read, turn and come
    // Each sense: how far it reaches, and which part of those who pass hears this one out of all.
    // From how far it is worth being read: more come from farther off, and the wall and the work grow with the square of the letter.
    if (f.sees) { const double per=6.25/std::max(f.eye.sharp,1.)*kPi/180; double most=-1e300; for (double d=see;d<900;d*=1.08) { const double h=per*d, w=f.callerHours*(1-dmath::exp(-d/(6*see)))-6*h*h*14; if (w>most) { most=w; s.readM=d; s.letterM=h; } } s.each[std::size_t(By::Sight)]=dmath::exp(-s.letterM/6)*std::min(1.,f.eye.sharp/8); s.glows=!f.day || f.wake>12*(1-p.sky.cloud*.1) ; }      // two and a half lines to a letter, two and a half times the least that can be read; six letters, fourteen hours a year for a m2 that shines
    const double r=8+60*f.hear, others=p.callers*.004*r*r*.08; s.each[std::size_t(By::Sound)]=f.hear*(1-dmath::exp(-r/see))/(1+others)*(f.water ? 1.3 : 1);      // GIVEN(facade-calls): four callers on a thousand m2, each speaks a twelfth of the time
    s.each[std::size_t(By::Smell)]=f.smell*dmath::exp(-see/12)/(1+wind*.4)/(1+others*2); s.each[std::size_t(By::Touch)]=f.eye.touch*(f.comeMps<4 ? .22 : .03); s.each[std::size_t(By::Field)]=f.water ? f.field*dmath::exp(-see/5) : 0;
    double top=0; for (std::size_t i=1;i<s.each.size();++i) if (s.each[i]>top) { top=s.each[i]; s.by=By(int(i)); } s.worth=top; if (top<.04) s.by=By::None; if (s.by!=By::Sight) { s.glows=false; if (s.by!=By::None && !f.sees) { s.letterM=.05*f.heightM/1.7; s.readM=s.by==By::Touch ? .6*f.heightM : r; } return s; }
    // The purest colour their eye knows is a line that one kind of its cells takes up and the others leave.
    s.hues=std::min(f.eye.cones,3); std::array<int,3> of{}; if (f.eye.cones==4) of={0,2,3}; else of={0,1,2}; for (int i=0;i<s.hues;++i) { const double at=f.eye.nm[std::size_t(of[std::size_t(i)])]; double most=-1; Lamp l; l.lines=1; for (double x=at-70;x<=at+70;x+=5) { double other=0; for (int c=0;c<f.eye.cones;++c) if (c!=of[std::size_t(i)]) other+=cell(f.eye.nm[std::size_t(c)],x); const double k=cell(at,x)-.6*other; if (k>most) { most=k; l.nm[0]=x; } } l.power[0]=1; told(l,f.eye); s.hue[std::size_t(i)]=l; } (void)air; return s;
}
/// What grows in the court and on the roof: as far as the light, the water and its keeping go.
inline Garden garden(const Place& p) {
    Garden g; const auto& s=p.sky; const auto& f=p.folk; const double flat=.25*1361*s.light*(1-.55*s.cloud)*.72*(s.locked ? 4*dmath::sin(s.sunHigh*kPi/180) : 1)*.9, open=p.courtM/std::hypot(p.courtM,2*p.houseM), warmth=std::clamp((s.warmC-2)/10,0.,1.)*std::clamp((52-s.warmC)/12,0.,1.); const auto grows=[&](double w) { return std::max(0.,(w-4)/(w+70))*warmth; };      // GIVEN(facade-shade): leaves of deep shade live on four watts, half of the most comes at seventy
    g.light=flat*open*open*1.25; const double thirst=std::clamp(s.warmC*28.,50.,1100.)*(.4+.6*open), falls=s.rainMm*(1+1.6), wet=std::clamp(falls/thirst,0.,1.), wetRoof=std::clamp(s.rainMm/std::clamp(s.warmC*28.,50.,1100.),0.,1.); g.growth=grows(g.light)*wet;
    // Hours a year a m2 of it is worth: rest for eyes or for nose and hands, food for those who eat leaves, cool air; against its keeping.
    const auto worth=[&](double grown) { return grown*(6*f.charm/.1*(f.sees ? 1 : .35+.4*f.smell)+1.6*f.plants+.12*std::max(0.,s.warmC-f.comfortC)); }; const auto part=[&](double grown, double keep) { const double v=worth(grown); return v>keep ? 1-std::sqrt(keep/v) : 0.; };      // GIVEN(facade-beds): charm of a bed, two thirds of an hour a year to keep a m2
    g.walkM=std::max(.9,1.3*f.heightM/1.7); const double walks=std::clamp(g.walkM*2.2/std::max(p.courtM*.25,2.),.04,.4); g.ground=std::max(0.,part(g.growth,.7)-walks*.5); g.roof=part(grows(flat)*wetRoof,1.3); const double dry=std::clamp((900-s.rainMm)/900,0.,1.); g.pool=g.ground*std::clamp(thirst/1000*dry*.45/1.4,0.,.3)+(wet>.95 && f.charm>.05 ? .03 : 0); return g;
}
inline void coats(const Place& p, Look& o) { std::vector<double> v; double most=-1e300; const auto& s=p.sky; const double sun=.25*1361*s.light*(1-.55*s.cloud)*8766*.0036*.45, wall=1/(.17+o.side[0][1].wool/.04); for (const auto& c:p.coats) { const double back=.2126*c.colour[0]+.7152*c.colour[1]+.0722*c.colour[2], take=1-(.45*back+.55*std::min(.9,.25+.8*back)), heat=take*sun*.05*wall, need=s.warmC>p.folk.comfortC-4 ? 1 : s.coldC<p.folk.comfortC-12 ? -.6 : 0; const double light=p.folk.sees && p.folk.day ? .9*back : 0, wash=.35*back*back, w=light+p.folk.charm*8*(p.folk.sees ? c.liked : .3)-heat*need*p.mjHours*4-wash-c.hours*(p.rate+1/std::max(c.lasts,1.)); v.push_back(c.dye && !p.folk.sees ? -1e9 : w); most=std::max(most,v.back()); }      // a light wall sends day into the court and is washed more often
    double sum=0; for (auto& w:v) { w=w<most-9 ? 0 : dmath::exp((w-most)/.22); sum+=w; } for (auto& w:v) w/=std::max(sum,1e-12); o.share=std::move(v); }      // GIVEN(facade-minds): builders disagree by a quarter of an hour a year on a m2
} // namespace detail

inline double Look::lit(double hour) const { if (!asked.folk.sees) return 0; if (asked.sky.locked) return asked.folk.wake/24; hour-=24*std::floor(hour/24); return detail::up(asked,hour); }
/// use, dice: whatever tells one house from the next. An old house keeps the coat of its day, so what is dear to make is rarer on it.
inline int Look::coat(double young, int use, double dice) const { if (share.empty()) return -1; double sum=0; const auto at=[&](std::size_t i) { return share[i]/(1+(1-young)*asked.coats[i].hours*.5)*(1+.5*(taste::detail::chance(asked.seed,std::uint64_t(use)+11,i)-.5)); }; for (std::size_t i=0;i<share.size();++i) sum+=at(i); dice*=sum; for (std::size_t i=0;i<share.size();++i) { dice-=at(i); if (dice<=0) return int(i); } return int(share.size())-1; }

inline Look look(const Place& p) {
    Look o; o.asked=p; const detail::Air air(p.sky,p.folk.eye); const double fine[]{.9,4,16}; for (int i=0;i<3;++i) o.lamp[std::size_t(i)]=detail::lamp(p,air,fine[i],p.seed*31+std::uint64_t(i)+5); const auto year=detail::year(p,air); const double view=.55+.45*std::min(1.,p.courtM/std::hypot(p.courtM,p.houseM));
    for (int a=0;a<2;++a) for (int k=0;k<3;++k) o.side[std::size_t(a)][std::size_t(k)]=detail::seek(p,year,o.lamp[1],k,a ? 1 : 5,view,p.seed*977+std::uint64_t(a*3+k)*7919+3);      // GIVEN(facade-once): glass took five times the work when the oldest houses were built
    detail::bay(p,o); o.sign=detail::sign(p,air); o.garden=detail::garden(p); detail::coats(p,o);
    // Light outside, by the ways: while they are up and it is dark, as much as their feet need.
    double dark=0; for (const auto& e:year) if (e.beam.sky.light+e.beam.straight.light<5*p.folk.need) dark+=e.awake*e.hours; o.ways=p.folk.sees ? std::clamp(dark/8766*4,0.,1.)*std::sqrt(std::min(1.,p.folk.need)) : 0; return o;
}
} // namespace aiverse::genesis::facade
