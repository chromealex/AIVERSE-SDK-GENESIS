#pragma once
// The craft in which folk go up to their home in orbit and come down again, and the very first thing a people puts up there. Nobody draws them: how blunt a craft
// is that falls through air follows from the heat and the weight its folk can stand, how large it is from what one start lifts; how large the first is from
// the wave it sings on. No engine, no renderer, no chance. docs/spaceflight.md.
//
//   ferry::Task t; t.lot=...; t.folk=14;                            // kg of one start; how many live up there
//   const auto f=ferry::design(yard, t);                            // f.can, f.seats, f.count, f.mass, f.wide, f.round, f.slope, f.tall
//   const auto b=ferry::quay(station, f);                           // where at the station they can wait
//   const auto o=ferry::first(yard, flux, low);                     // o.ball, o.rod, o.mass
//
// Units and prices are those of Shipwright.h; what is assumed stands beside the numbers.
#include "Outpost.h"

namespace aiverse::genesis::ferry {
using namespace shipwright;
struct Task { double lot=7e3, flux=1361, days=3, stay=400, hood=5; int folk=14; };      // days: a craft lives by itself so long; stay: days until a head goes home; hood: m, how wide the hood of their rocket is
enum class Skin { Glows, Burns };                                       // its blunt end sends the heat off by glowing, or is eaten by it
enum class Land { Cloth, Jets };                                        // under a cloth, or on what is left in its tanks
/// wide: radius of the blunt end; round: how round that is, radius; slope: of the walls against its axis, radians; tall: from the edge of the blunt end to its hatch; hatch: radius; shed: length of the part that is thrown away before it falls, 0: it has none. m.
struct Ferry {
    bool can=false; const char* why=""; int seats=0, count=0; double wide=0, round=0, slope=0, tall=0, hatch=0, shed=0, cells=0; Skin skin=Skin::Burns; Land land=Land::Cloth; Hull hull=Hull::Steel;
    double mass=0, shield=0, cloth=0, fuel=0, press=0, heat=0, glow=0, trip=0; long tried=0;      // kg; m2; kg; m/s2 of the fall; W/m2; K; J for a head there and back
    double cap() const { return round-std::sqrt(std::max(round*round-wide*wide,0.)); }      // how far the blunt end stands out
    double length() const { return cap()+tall+shed; }
};
namespace detail {
inline double strong(Hull h, const Stuffs& t) { return h==Hull::Steel ? 9e8/7850 : h==Hull::Fibre ? t.fibre.strong*.5/t.fibre.dense : 1.2e8/1150; }
inline double hottest(Hull h) { return h==Hull::Steel ? 1300 : h==Hull::Fibre ? 1500 : 500; }      // K that a bare skin glows at and lasts
}
/// One craft: so many seats, that wide, that round, walls that steep, with or without a part to be thrown away.
inline Ferry weigh(const Yard& y, const Task& k, int seats, double wide, double blunt, double slope, bool shed, Hull hull, Land land) {
    Ferry f; const auto no=[&](const char* why) { f.why=why; return f; }; const auto& w=y.home; const auto& p=y.folk; const auto& t=y.stuffs; f.seats=seats; f.wide=wide; f.round=wide*blunt; f.slope=slope; f.hull=hull; f.land=land; if (2*wide>k.hood*.94) return no("too wide for the hood of their rocket");
    if (hull==Hull::Steel && !t.steel) return no("no metal"); if (hull==Hull::Living && !t.living) return no("they grow nothing that large"); if (w.pressure<500) return no("no air to fall through"); if (land==Land::Jets && !t.fuel) return no("they have nothing to burn");
    const double small=p.kg/65, H=rocketry::airScale(w), v=std::sqrt(w.gravity*w.radius), air=w.pressure*w.molar/(rocketry::kGas*w.temperature); f.hatch=p.tall*.24+.06;
    // How steep it comes in: under 1.6 degrees it would skip out again. What bodies bear lying down is five times their own weight, assumed.
    const double steep=1.6*kPi/180; f.press=v*v*std::sin(steep)/(2*std::exp(1.)*H); if (f.press>5*p.weight) return no("the fall would crush them");
    const double ve=2900, off=std::exp(320/ve)-1; double mass=2000, room=seats*1.9*small+.5; bool settled=false; const double strong=detail::strong(hull,t);      // 320 m/s: to the station, away from it and down
    for (int i=0;i<60 && !settled;++i) {
        const double fuel=mass*off, power=seats*250*small+300, dark=power*2400/4e5*1.5, away=power*k.days*86400/4e5; const bool light=shed; f.cells=light ? power/.62*1.25/(k.flux*(t.living ? .16 : .25))*2.2 : 0;      // cells lie round the hull: a third of them sees the star
        double inside=room+(shed ? 0 : fuel/1000*1.25+away/2000); f.fuel=fuel; const double tan_=std::tan(slope);
        // As tall as its room asks for, a quarter of it lost in the corners.
        const auto held=[&](double h) { const double r=wide-h*tan_; return kPi*h/3*(wide*wide+wide*r+r*r)*.75; }; const double most=tan_>1e-6 ? (wide-f.hatch)/tan_ : wide*4; if (held(std::min(most,wide*4))<inside) return no("too narrow for its folk"); double lo=0, hi=std::min(most,wide*4); for (int j=0;j<40;++j) (held((lo+hi)/2)<inside ? lo : hi)=(lo+hi)/2; f.tall=hi; if (f.tall<p.tall*.8) return no("too low to sit in");
        const double top=wide-f.tall*tan_, side=kPi*(wide+top)*f.tall/std::cos(slope), front=2*kPi*f.round*f.cap();
        // It falls blunt end first and stays so as long as its middle lies nearer to that end than the middle of the ball the end is cut from.
        if (f.tall*.42>f.round-f.cap()+wide*.35) return no("it would turn over"); const double drag=.9+.75*std::min(1.,1/blunt), fall=shed ? mass-fuel*.75-f.shed*2*kPi*wide*9-dark : mass-fuel*.75, beta=fall/(drag*kPi*wide*wide), thin=beta*std::sin(steep)/H;
        const double eff=1/std::sqrt(1/(f.round*f.round)+1/(4.8*wide*wide)); f.heat=1.74e-4*std::sqrt(thin/eff)*v*v*v; f.glow=std::pow(f.heat/(.85*kWarm),.25); const double lasts=2*H/(v*std::sin(steep)), all=f.heat*lasts*.6; const bool glows=f.glow<detail::hottest(hull); f.skin=glows ? Skin::Glows : Skin::Burns;
        // What is eaten takes 25 MJ a kilogram with it; behind it, as behind what glows, something keeps the warmth from the folk. The dish bears the wind of the fall.
        const double wind=fall*f.press/(kPi*wide*wide), dish=wind*f.round*1.5/strong+3; f.shield=front*((glows ? 0 : 1.6*all/2.5e7)+4.5*std::sqrt(lasts/200)+dish);
        const double wall=side*(3+18*std::clamp((.44-slope)/.44,0.,1.)*std::min(f.glow/1800,1.)), breath=std::max(.5*p.airPa,3e4), shell=3*1.7*breath*(inside/.75)*1.2/strong+(side+front*.8)*(hull==Hull::Steel ? 7 : 5);      // walls that stand steep in the stream are heated too, assumed
        double down; if (land==Land::Cloth) { f.cloth=2*fall*w.gravity/(air*.8*49); down=f.cloth*.09+fall*.012; } else { const double drop=std::sqrt(2*fall*w.gravity/(air*drag*kPi*wide*wide)); f.cloth=0; if (drop>300) return no("it falls too fast for jets"); down=fall*(std::exp(1.4*drop/ve)-1)*1.12+fall*.02; }      // 7 m/s at the ground
        f.shed=shed ? std::max(f.cells/(2*kPi*wide),fuel/1000*1.3/(kPi*wide*wide*.5)) : 0; const double trunk=shed ? 2*kPi*wide*f.shed*9+60+dark+f.cells*(t.film*4+.3) : away;
        const double next=shell+f.shield+wall+down+trunk+fuel*1.06+seats*(p.kg*1.3+70*small)+190+f.hatch*f.hatch*350; settled=std::fabs(next-mass)<.2; mass=mass*.4+next*.6; if (mass>k.lot*3) return no("too heavy for their rocket");
    }
    if (!settled) return no("it grows without end"); if (mass>k.lot) return no("too heavy for their rocket");
    f.mass=mass; f.count=int(std::ceil(double(k.folk)/seats));      // all who live there can leave at once
    // Glowing skin lasts fifty flights, one that is eaten is put on anew and the rest lasts ten; what is thrown away is bought each time.
    const Price of=hull==Hull::Steel ? kSteel : hull==Hull::Fibre ? kWoven : kAlive; const auto cost=[&](double kg, const Price& q) { return kg*(q.joules+joules(p,q.work)); }; const double lost=shed ? 2*kPi*wide*f.shed*9+60+f.cells*(t.film*4+.3) : 0, keep=mass-f.shield-lost-f.fuel-seats*p.kg; const double life=f.skin==Skin::Glows ? 50 : 10;
    // Those who wait at the station wait for its folk; each start fills its seats.
    f.trip=(mass*lift(y)*1.0+cost(keep*.5,of)/life+cost(keep*.5,kMachine)/life+cost(f.shield,f.skin==Skin::Glows ? kMachine : kWoven)/(f.skin==Skin::Glows ? 50 : 1)+cost(lost,kMachine)+f.fuel*2e6)/seats; f.can=true; return f;
}
/// The cheapest for a head there and home. No more than a third of a home is changed at once, or nobody would be left who knows it, assumed.
inline Ferry design(const Yard& y, const Task& k) {
    Ferry won; double best=1e300; long tried=0; for (int seats=1;seats<=(k.folk+2)/3;seats+=1+seats/12) for (int hull=0;hull<3;++hull) for (int land=0;land<2;++land) for (int shed=0;shed<2;++shed) for (double wide=.5;wide<7;wide*=1.07) for (double blunt:{1.02,1.15,1.35,1.6,1.9,2.3,2.8}) for (double slope:{0.,.09,.18,.27,.36,.45,.55,.66}) {
        const auto f=weigh(y,k,seats,wide,blunt,slope,shed!=0,Hull(hull),Land(land)); ++tried; if (!f.can) { if (!won.can) won.why=f.why; continue; } if (f.trip<best) { best=f.trip; won=f; } }
    won.tried=tried; return won;
}

/// Where at a home in orbit they can wait: places on what stands still there, with a free way out. at: of its hatch; out: from the wall.
struct Berth { shipform::V at, out; };
/// All of them, and the neck they need where too little of the home stands still: a tube on the axis it turns about. As far as `ring` it turns with the home, there a bearing holds the rest still, out past everything that turns. r: 0, no neck; kg.
struct Quay { std::vector<Berth> berths; shipform::V from, ring, to; double r=0, mass=0; };
inline Quay quay(const shipform::Form& home, const Ferry& f) {
    using namespace shipform; Quay won; auto& o=won.berths; const int most=f.count; const double R=f.wide*1.06+.35, L=f.length()+1; double inner=1e300, outer=0, low=1e300, high=-1e300, sheet=0, begins=home.start; for (const auto& b:home.bodies) if (b.turns) { const V p=shipform::detail::foot(b), q=shipform::detail::head(b); const double r=b.r+b.skin; inner=std::min(inner,std::max(0.,shipform::detail::between(p,q,V{0,0,-1e4},V{0,0,1e4})-r)); outer=std::max(outer,std::max(std::hypot(p.x,p.y),std::hypot(q.x,q.y))+r); low=std::min(low,std::min(p.z,q.z)-r); high=std::max(high,std::max(p.z,q.z)+r); }
    for (const auto& b:home.bars) if (b.group==1) for (const V& p:{b.a,b.b}) { inner=std::min(inner,std::hypot(p.x,p.y)); low=std::min(low,p.z); high=std::max(high,p.z); outer=std::max(outer,std::hypot(p.x,p.y)); } for (const auto& s:home.sheets) for (const V& p:s.rim) { sheet=std::max(sheet,std::hypot(p.x,p.z)); begins=std::min(begins,std::fabs(p.y)); }
    const auto free=[&](V at, V out, const Body* own) { const V a=at+out*(R+.05), b=at+out*std::max(L-R,R+.06); for (const auto& e:home.bodies) if (&e!=own && !e.turns && shipform::detail::between(a,b,shipform::detail::foot(e),shipform::detail::head(e))<e.r+e.skin+R) return false;
        for (const auto& e:home.bars) if (e.group!=1 && e.group!=2 && shipform::detail::between(a,b,e.a,e.b)<e.r+R*.98) return false;
        for (int i=0;i<=12;++i) { const V p=a+(b-a)*(i/12.); const double r=std::hypot(p.x,p.y); if (p.z>low-R && p.z<high+R && r>inner-R && r<outer+R) return false; if (sheet>0 && std::fabs(p.y)>begins-R && std::hypot(p.x,p.z-home.boom)<sheet+R) return false; for (const auto& s:home.fins) { V c; double far=0; for (const V& q:s.rim) c=c+q*(1./double(s.rim.size())); for (const V& q:s.rim) far=std::max(far,length(q-c)); const V d=p-c; const double off=std::fabs(dot(d,unit(s.face))); if (off<R && length(d)<far+R) return false; } }
        for (const auto& e:o) if (shipform::detail::between(a,b,e.at+e.out*(R+.05),e.at+e.out*std::max(L-R,R+.06))<2*R) return false; return true; };
    // First the ends, then the sides of the holds, and what stands still besides them.
    for (int pass=0;pass<2;++pass) for (const auto& b:home.bodies) { if (b.turns || (b.kind==P::Hold)!=(pass==0)) continue; const V x=std::fabs(b.axis.z)<.9 ? unit(cross(b.axis,V{0,0,1})) : V{1,0,0}, y=cross(b.axis,x); const double r=b.r+b.skin; if (r<f.hatch*1.1) continue;
        for (double g:{1.,-1.}) if (int(o.size())<most && free(b.at+b.axis*(g*(b.half+r)),b.axis*g,&b)) o.push_back({b.at+b.axis*(g*(b.half+r)),b.axis*g});
        const int rows=std::max(1,int(2*b.half/(2*R))+1); for (int j=0;j<rows;++j) for (int i=0;i<12;++i) { const double a=shipwright::kPi*i/6, h=rows==1 ? 0 : b.half*(2.*j/(rows-1)-1); const V d=x*std::cos(a)+y*std::sin(a), at=b.at+b.axis*h+d*r; if (int(o.size())<most && free(at,d,&b)) o.push_back({at,d}); } }
    if (int(o.size())>=most || !(outer>0)) return won;
    // The rest wait round a neck. Of all that hold enough the lightest: a thin one is long, a thick one short.
    const auto had=o; double least=1e300; auto keep=o; for (double g:{1.,-1.}) for (double thick=f.hatch+.3;thick<4;thick*=1.15) {
        o=had; const double edge=g>0 ? high : -low, gap=.4; double root=0; for (const auto& e:home.bodies) if (!e.turns && std::hypot(e.at.x,e.at.y)<e.r+thick) root=std::max(root,g*(g>0 ? std::max(shipform::detail::foot(e).z,shipform::detail::head(e).z) : std::min(shipform::detail::foot(e).z,shipform::detail::head(e).z))+e.r+e.skin);
        if (root>edge+1) continue;      // something stands there already
        const int round=thick+R>R*1.0001 ? int(shipwright::kPi/std::asin(R/(thick+R))+1e-9) : 0; double end=std::max(edge,root)+gap; bool fits=true;
        for (int row=0;row<12 && int(o.size())+1<most && fits;++row) { const double z=end+R; int got=0; for (int i=0;i<round && int(o.size())<most;++i) { const double a=2*shipwright::kPi*i/round+.3; const V d{std::cos(a),std::sin(a),0}, at=V{0,0,g*z}+d*thick; if (free(at,d,nullptr)) { o.push_back({at,d}); ++got; } } fits=got>0; end=z+R; }
        const V tip{0,0,g*(end+.2)}; if (int(o.size())<most && free(tip,{0,0,g},nullptr)) o.push_back({tip,{0,0,g}}); if (int(o.size())<most) continue; bool open=true; for (const auto& e:home.bodies) if (!e.turns && std::hypot(e.at.x,e.at.y)>=e.r+thick && shipform::detail::between({0,0,g*root},tip,shipform::detail::foot(e),shipform::detail::head(e))<e.r+e.skin+thick) open=false;
        for (const auto& e:home.bars) if (e.group!=1 && !(std::hypot(e.a.x,e.a.y)<.1 && std::hypot(e.b.x,e.b.y)<.1 && thick>e.r+.6) && shipform::detail::between({0,0,g*std::max(edge,root)},tip,e.a,e.b)<e.r+thick) open=false; if (!open) continue;      // it may sit round the arm of the sheets as a sleeve with a way through
        const double kg=2*shipwright::kPi*thick*(end-root)*14+shipwright::kPi*thick*thick*30+400*thick; if (kg<least) { least=kg; keep=o; won.from={0,0,g*root}; won.ring={0,0,g*std::max(edge,root)}; won.to=tip; won.r=thick; won.mass=kg; } }      // 14 kg/m2 with what lies in the wall, and a bearing that must not leak, assumed
    o=keep; return won;
}

/// The first thing they put up. It only has to be heard, whichever way it tumbles: a ball, for that has the least skin round what it holds, and two pairs of rods. wave: m; watts: into the rods; rod: m, a quarter of a wave; shine: how much more light its skin takes in than warmth it gives off.
struct First { double wave=0, watts=0, ball=0, rod=0, thick=0, mass=0, cells=0, store=0, shine=0; bool lives=false; };      // ball: radius; thick: radius of a rod; cells: m2 on its skin; store: kg; lives: by the light, not by what it brought
inline First first(const Yard& y, double flux=1361, double low=5e5, double dark=.38) {
    First best; best.mass=1e300; const auto& t=y.stuffs; const double far=std::sqrt(2*y.home.radius*low+low*low), boltz=1.380649e-23, days=21, perM2=flux*(t.living ? .16 : .25)/4*(1-dark);      // three weeks tell how the air up there brakes it
    const double stiff=t.steel ? 7e10 : t.living ? 1.4e10 : 6e10, dense=t.steel ? 2700 : t.living ? 900 : 1600;
    for (double wave=.2;wave<15;wave*=1.03) for (int light=0;light<2;++light) {      // longer waves do not come through the upper air, assumed as here
        First o; o.wave=wave; o.lives=light!=0; o.rod=wave/4; const double sky=60*std::pow(wave,2.55)+600;      // K: the galaxy, and a plain ear made by hand
        o.watts=std::max(20*boltz*sky*3000*std::pow(4*kPi*far/wave,2)*4,1e-3); const double draws=o.watts/.35+.15;      // twenty times over the noise, four times for how it turns; works drink a little too
        o.cells=light ? draws/perM2 : 0; o.store=light ? draws*2400/4e5*4 : draws*days*86400/4e5; o.thick=std::max(std::pow(4*dense*3*std::pow(o.rod,4)/(stiff*.02)*1.,.5)*.05,.002);      // a rod stiff enough to sway no more than a fiftieth of itself when it tumbles
        const double works=6+o.store, room=works/700/.6+.004; o.ball=std::max(std::cbrt(room*3/(4*kPi)),std::sqrt(o.cells/(4*kPi*.5))); const double skin=4*kPi*o.ball*o.ball; o.mass=works+skin*(t.steel ? 5.4 : 3.6)+4*o.rod*kPi*o.thick*o.thick*dense*2+o.cells*2.5; if (o.mass<best.mass) best=o; }
    best.shine=kWarm*std::pow(290,4.)*4/(flux*(1-dark)); return best;
}
/// The numbers of both as rows, to be kept with the planet.
inline std::vector<double> pack(const Ferry& f) { return {double(f.seats),double(f.count),f.wide,f.round,f.slope,f.tall,f.hatch,f.shed,f.cells,double(f.skin),double(f.land),double(f.hull),f.mass,f.trip}; }
inline Ferry unpack(const std::vector<double>& v) { Ferry f; if (v.size()<14 || !(v[2]>0)) return f; f.can=true; f.seats=int(v[0]); f.count=int(v[1]); f.wide=v[2]; f.round=v[3]; f.slope=v[4]; f.tall=v[5]; f.hatch=v[6]; f.shed=v[7]; f.cells=v[8]; f.skin=Skin(int(v[9])); f.land=Land(int(v[10])); f.hull=Hull(int(v[11])); f.mass=v[12]; f.trip=v[13]; return f; }
inline std::vector<double> pack(const First& o) { return {o.ball,o.rod,o.thick,o.cells,o.shine,o.mass,o.watts,o.wave,double(o.lives)}; }
inline First firstOf(const std::vector<double>& v) { First o; if (v.size()<9) return o; o.ball=v[0]; o.rod=v[1]; o.thick=v[2]; o.cells=v[3]; o.shine=v[4]; o.mass=v[5]; o.watts=v[6]; o.wave=v[7]; o.lives=v[8]!=0; return o; }
} // namespace aiverse::genesis::ferry
