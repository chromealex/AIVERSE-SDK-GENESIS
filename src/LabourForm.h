#pragma once
// GENESIS, the form of a machine that Labour.h has found. There are no shapes of machines here: what it has to carry are bodies with a volume and a weight, and a search sets
// them, its feet and its edge where the beam between them is bent least, where every foot bears its share, where it does not fall over on a slope and where whoever
// steers sees the edge. How deep the beam is at each place follows from how it is bent there; how thick a rim, how many spokes, how steep an edge, from their loads.
//
//   const auto f=labour::form(machine, task, then, body);      // f.items, f.beam, f.bar ...: metres, +x the way it goes, +y to its left, z up from the ground
//
// examples/world/LabourBody.h makes a mesh of it. No engine, no pictures, no files, no chance. docs/labour.md
#include "Labour.h"

namespace aiverse::genesis::labour {
enum class What : std::uint8_t { Engine, Store, Hold, Seat, Ballast }; inline constexpr int kWhats=5;
/// Something it carries: its middle along the machine, where it stands, its length, width and height.
struct Item { What what=What::Engine; double x=0, z=0, l=1, w=1, h=1, kg=0; };
struct Form {
    bool can=false; std::vector<Item> items; double front=1, rear=-1, half=.6, edgeX=0, deck=.6;      // front, rear: where the feet are; half: from the middle to a foot; edgeX: of the edge; deck: height of the beam's upper side
    std::vector<std::array<double,2>> beam; double beamW=.1; std::vector<std::array<double,2>> bar;    // beam: x and depth; bar: the same for what carries the edges, y and depth
    int spokes=0; double rim=.02, spoke=.02, hub=.05, rake=.6, shaft=.03; double coolM2=0, seen=1;     // spokes 0: a full disc; rake: of the edge against the ground, radians; coolM2: that gives off the heat of its engine
    double post=.05, tall=1, leg=.05, jib=0, jibDeep=.3, mastWide=.6, anvil=0, stroke=.5, side=.05, funnel=0; long tried=0;      // of what stands: half width of a post, height, of a pair of guides; anvil: side of the block below; side: thickness of a side frame
};

namespace detail {
// GIVEN(labour-form): how loosely engines, stores and stones are packed, the room of a seat, two beams under all of it; of what stands the plan of the stand is given and only its sizes are found; to come out of a search of form by force.
inline constexpr double kLoose[kWhats]{1600,800,450,0,2300};      // kg/m3 of a housed engine, a store, what is gathered, stones
/// Shares of its breadth that a thing of so many m3 takes.
inline Item set(What w, double kg, double broad, double longer, const Frame& f) { Item i; i.what=w; i.kg=kg; if (w==What::Seat) { i.l=.55*f.heightM; i.w=.42*f.heightM; i.h=.78*f.heightM; return i; } const double v=std::max(kg/kLoose[int(w)],1e-5); i.w=std::min(broad,std::cbrt(v/longer)); i.l=std::sqrt(v/i.w*longer); i.h=v/(i.w*i.l); return i; }
}

inline Form form(const Machine& m, const Task& q, const Then& t, const Frame& f) {
    using namespace detail; Form o; if (!m.id || m.no!=No::None) return o; const auto& s=t.of(m.body); const double g=t.state.ground.gravityG*kG, bears=s.pa/4, soil=std::atan(q.under.friction); o.rake=kPi/4-soil/2;      // so steep that the ground before it breaks upwards with the least force (Rankine)
    { const double eff=m.fuel==Fuel::Burn ? .35 : m.fuel==Fuel::Flesh ? .25 : m.fuel==Fuel::HotStone ? .25 : .9; o.coolM2=m.fuel==Fuel::Food ? 0 : std::min(m.watts*(1/eff-1)/2.5e4/std::sqrt(std::max(t.state.ground.air/1.225,.1)),12.); }
    const auto deep=[&](double M, double b, double least) { return std::max(least,std::sqrt(6*std::fabs(M)/(b*bears))); };
    if (q.lies==Lies::Field || q.lies==Lies::Face) {
        std::vector<Item> kit; const auto add=[&](What w, double kg) { if (kg>.5) { Item i; i.what=w; i.kg=kg; kit.push_back(i); } }; add(What::Engine,m.engineKg); add(What::Store,m.storeKg); add(What::Hold,m.holdKg); if (m.rides) add(What::Seat,f.massKg*1.4); add(What::Ballast,m.ballastKg);
        const std::size_t n=kit.size(); const double footH=m.foot==Foot::Leg ? .42*std::cbrt(m.kg()/500)+q.deep : m.foot==Foot::Belt ? 2*m.footR : m.foot==Foot::Skid ? .12 : 2*m.footR*.62, clear=q.lies==Lies::Field ? std::max(q.deep+.12,.35*f.heightM*(m.kg()>400)) : .2; o.deck=std::max(footH,clear); const double reach=m.stroke==Stroke::Blow ? 3*m.r : std::max(m.r,.15), W=m.kg()*g, front=.5*m.footL+m.footR;
        // Dials: middle, slenderness of each thing, then front, rear, half of the track, edge.
        const std::size_t D=2*n+4; std::vector<double> x(D,0.); const double size=std::cbrt(std::max(m.kg(),5.)/400); Form best; double least=1e30; std::vector<double> won;
        const auto judge=[&](const std::vector<double>& y, Form& r) {
            r=o; ++o.tried; r.front=y[2*n]; r.rear=y[2*n+1]; r.half=y[2*n+2]; r.edgeX=y[2*n+3]; if (r.front-r.rear<2*m.footR+.1 || r.half<.12 || r.half<m.footW/2+.08 || r.half>4) return 1e30; const double broad=std::max(2*r.half-m.footW-.06,.15); double bad=0, weight=0, moment=0, high=0; r.items.clear();
            for (std::size_t i=0;i<n;++i) { if (std::fabs(y[2*i+1])>1.4) return 1e30; Item it=set(kit[i].what,kit[i].kg,broad,std::exp(y[2*i+1]),f); it.x=y[2*i]; it.z=o.deck; r.items.push_back(it); weight+=it.kg; moment+=it.kg*it.x; high+=it.kg*(it.z+it.h/2); bad+=.02*(it.l*it.h+it.w*it.h+it.l*it.w)+.15*it.h; const double heap=std::log(it.h/std::sqrt(it.l*it.w)); if (it.what!=What::Seat && heap>-.3) bad+=1.2*(heap+.3)*(heap+.3); if (it.what!=What::Seat && it.z+it.h>2.6*r.half) bad+=4*(it.z+it.h-2.6*r.half)/size; }      // what towers sways
            for (std::size_t i=0;i<n;++i) for (std::size_t j=i+1;j<n;++j) { const double in=(r.items[i].l+r.items[j].l)/2+.05-std::fabs(r.items[i].x-r.items[j].x); if (in>0) bad+=40*in/size; }
            weight+=m.toolKg+.3*m.frameKg; moment+=m.toolKg*r.edgeX+.3*m.frameKg*(r.front+r.rear)/2; high+=m.toolKg*.3; const double lifts=m.down/g; const double base=r.front-r.rear, up=q.lies==Lies::Face ? (m.stroke==Stroke::Spin ? -lifts*.6 : 0.) : m.stroke==Stroke::Drag ? -lifts : lifts;      // what is pressed down there bears a part of it; what is drawn through the ground is drawn in; against a wall it turns upwards, so that the cut holds the machine to the ground
            const double at=(moment-up*r.edgeX)/std::max(weight-up,1.), share=(at-r.rear)/base; bad+=share<.25 || share>.75 ? 60*std::fabs(share-.5) : 2*std::fabs(share-.5);
            if (const double idle=(moment/weight-r.rear)/base; idle<.12 || idle>.88) bad+=60*std::max(.12-idle,idle-.88)+2;      // with its edge out of the matter it must stand as well
            const double tip=high/std::max(weight,1.); if (r.half<.35*tip) bad+=30*(.35*tip-r.half);
            // The edge must not cut its own feet; behind them, or between them so that only the last pair runs in what is loosened, where it is drawn; before them where it cuts.
            const double room=reach+m.footR+.08; const bool behind=m.stroke==Stroke::Drag || m.stroke==Stroke::Roll || (q.job==Job::Till); if (q.lies==Lies::Face) { if (r.edgeX<r.front+room) bad+=50*(r.front+room-r.edgeX); } else if (behind) bad+=50*std::max(0.,std::min(r.edgeX-r.rear+room,std::max(r.edgeX-r.front+room,r.rear+room-r.edgeX)+.02)); else if (std::fabs(r.edgeX-r.front)<room && std::fabs(r.edgeX-r.rear)<room) bad+=5; if (q.job==Job::Reap && r.edgeX<r.front+room) bad+=50*(r.front+room-r.edgeX);      // what is trodden down is not cut
            for (const auto& it:r.items) { const double lo=it.x-it.l/2, hi=it.x+it.l/2; if (q.lies==Lies::Face && hi>r.edgeX-reach) bad+=40*(hi-r.edgeX+reach); if (it.what==What::Seat) { const double ex=it.x, ez=it.z+it.h*.9; for (const auto& w:r.items) if (&w!=&it) { const double a=ex, b=r.edgeX; const double lo2=w.x-w.l/2, hi2=w.x+w.l/2, near=std::clamp(b>a ? hi2 : lo2,std::min(a,b),std::max(a,b)); if ((b>a ? hi2>a && lo2<b : lo2<a && hi2>b)) { const double line=ez*(1-std::fabs(near-a)/std::max(std::fabs(b-a),1e-6)); if (w.z+w.h>line) bad+=1.5+2*(w.z+w.h-line); } } } (void)lo; }
            // The beam: loads down, feet up, stations along it.
            double from=std::min({r.rear,r.edgeX}), to=std::max({r.front,r.edgeX}); for (const auto& it:r.items) { from=std::min(from,it.x-it.l/2); to=std::max(to,it.x+it.l/2); } if (to-from>14*std::max(size,.6)) return 1e30; const double Rf=(weight-up)*g*share, Rr=(weight-up)*g*(1-share); constexpr int S=28; r.beam.clear(); double steel=0; r.beamW=std::max(.03,.05*(broad)); const double fork=std::max(m.pull*o.deck,0.);
            for (int i=0;i<=S;++i) { const double X=from+(to-from)*i/S; double M=0; if (X>r.rear) M+=Rr*(X-r.rear); if (X>r.front) M+=Rf*(X-r.front); for (const auto& it:r.items) { const double lo=it.x-it.l/2, in=std::clamp(X-lo,0.,it.l); M-=it.kg*g*in/it.l*(X-lo-in/2); } if (X>r.edgeX) M-=(m.toolKg-up)*g*(X-r.edgeX); if ((r.edgeX>r.front && X>r.front && X<r.edgeX) || (r.edgeX<r.rear && X<r.rear && X>r.edgeX)) M+=(M<0 ? -1 : 1)*fork; const double d=deep(M/2*1.5,r.beamW,.02+.01*size); r.beam.push_back({X,d}); steel+=d*r.beamW*2*(to-from)/S; }
            r.can=true; return bad*std::max(size,.2)*20+steel*s.dense*.5+(to-from+base)*25*size+W/g*.002*r.half; };
        for (int start=0;start<9;++start) { std::vector<double> y(D); double at=(start%2 ? 1. : -1.)*(double(n)-1)/2; for (std::size_t i=0;i<n;++i) { y[2*i]=((start/2+int(i))%std::max(int(n),1)-(double(n)-1)/2)*size*1.1*(start%2 ? 1 : -1); y[2*i+1]=.4; } (void)at; y[2*n]=std::max(size,m.footR+.2); y[2*n+1]=-y[2*n]; y[2*n+2]=std::max(.55*size,m.footW/2+.2); const bool ahead=q.lies==Lies::Face || q.job==Job::Reap; y[2*n+3]=(ahead ? 1 : -1)*(y[2*n]+m.footR+reach+.2); if (start>5 && !ahead) { y[2*n]=std::max(y[2*n],m.footR+reach+.3); y[2*n+1]=-y[2*n]; y[2*n+3]=0; }
            Form r; double have=judge(y,r); if (have>=1e30) continue; for (double step=.8*std::max(size,.3);step>.01*std::max(size,.3);) { bool ok=false; for (std::size_t d=0;d<D+n;++d) for (const double way:{step,-step}) { auto z=y; if (d<D) z[d]+=way; else std::swap(z[2*(d-D)],z[2*((d-D+1)%n)]); Form c; const double k=judge(z,c); if (k<have-1e-9) { have=k; y=z; r=c; ok=true; } } if (!ok) step*=.5; }
            if (have<least) { least=have; best=r; won=y; } }
        if (!best.can) return o; const long tried=o.tried; o=best; o.tried=tried; (void)front;
        // What holds the edges side by side: borne where the feet's track is, bent by the force on every metre of it.
        const double force=(m.pull+m.down+m.toolKg*g)/std::max(m.wide,.05), wide=std::max(m.wide,.1), hold=std::min(o.half,.3*wide); for (int i=0;i<=20;++i) { const double y=(i/10.-1)*wide/2, a=std::fabs(y); const double M=a>hold ? force*(wide/2-a)*(wide/2-a)/2 : force*(wide/2-hold)*(wide/2-hold)/2; o.bar.push_back({y,deep(M*1.5,.05+.01*std::sqrt(wide),.03)}); }
        const double each=m.kg()*g/std::max(m.feet,1); o.leg=std::max(.02,std::cbrt(4*each*1.5*std::max(o.deck,.2)*.5/(kPi*bears))); if (m.footR>0) {      // a wheel: its rim bent between spokes, a spoke pressed by the load
            o.rim=std::max(.012,m.footR*.06); const double z=m.footW*o.rim*o.rim/6*bears, gap=std::max(4*z/std::max(each,1.),.05); const int k=int(std::ceil(2*kPi*m.footR/gap)); o.spokes=k>18 || m.footR<.16 ? 0 : std::max(k,4); o.spoke=std::max(m.footR*.03,std::sqrt(each*2.5/(kPi*bears))); o.hub=std::max(o.spoke*2,m.footR*.13); }
        o.shaft=std::max(.02,std::cbrt(8*m.watts*.8/std::max(m.u,.1)*std::max(m.r,.05)/(kPi*bears))); return o;
    }
    // ----- what stands ------------------------------------------------------------------------------------------------------------------------------------------
    o.can=true; if (m.engineKg>1 && m.fuel!=Fuel::Food) o.items.push_back(set(What::Engine,m.engineKg,1.6,1.25,f)); if (m.storeKg>5) o.items.push_back(set(What::Store,m.storeKg,1.4,1.4,f)); o.shaft=std::clamp(std::cbrt(8*m.watts/std::max(m.u,.1)*std::max(m.r,.05)/(kPi*bears)),.02,.4*std::max(m.r,.06));
    if (q.lies==Lies::Hangs) {      // a mast that bears its load on one side and as much weight on the other; as wide as it is bent
        o.tall=q.high+1.5*f.heightM; o.jib=std::max(.32*q.high,2.); const double M=q.load*g*o.jib*1.5; o.mastWide=std::clamp(o.tall/14,.35,4.); const double N=M/o.mastWide/2+(m.kg()+q.load)*g/4; const double E=s.pa*500, L=o.mastWide; o.post=std::max({std::sqrt(N/(kPi*bears)),std::pow(4*N*2*L*L/(kPi*kPi*kPi*E),.25),.02}); o.jibDeep=std::clamp(std::sqrt(M/(bears*o.post*o.post*3.14*4))*.5,.25,.12*o.jib+.25); o.items.push_back(set(What::Ballast,m.ballastKg,1.2,1.,f)); return o; }
    const double feed=q.dense*.55, minute=m.flow*q.dense*60/feed; o.funnel=std::cbrt(std::clamp(minute,.003,6.)*1.5); o.tall=.52*f.heightM;      // it is fed from as high as they lift without raising their arms
    if (m.stroke==Stroke::Blow) { const double head=m.toolKg/8; o.stroke=std::clamp(m.u*m.u/2/g,1.2*m.r,m.fuel==Fuel::Food ? 6*m.r : 2*m.r); o.anvil=std::cbrt(m.toolKg*.875/std::max(s.dense,2300.)/1.3); const double F=head*m.u*m.u/2/std::max(o.stroke,.1)*2+head*g; o.tall=std::max(.25*f.heightM,.1)+q.lump+o.stroke+3.5*m.r; o.post=std::max(.03,std::cbrt(6*F*m.r*1.3/4/bears)); }
    else if (m.stroke==Stroke::Squeeze) { o.side=std::max(.04,std::sqrt(m.down/2/(bears*2))); o.tall=std::max(o.tall,m.r+.15); }
    else { o.tall=std::max(o.tall,m.r*1.25); o.side=std::max(.03,o.shaft); }
    return o;
}
} // namespace aiverse::genesis::labour
