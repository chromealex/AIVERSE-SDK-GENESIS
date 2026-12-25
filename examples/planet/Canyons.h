// Canyons that cross half a continent on dry invented planets: a trunk that floods have cut from high ground down to the low plains or to the shore of a
// sea of sand, with branches of three orders. No patch laid on the land: the floor of the trunk only falls, every branch meets it at its level, beds of
// rock lie at the same height on both sides, and where the land comes down to the floor the canyon opens out. Asked for by the word `gorges` among the
// places of a planet. Water that nobody has seen there cut them: how the planet was wet once is drawn, not derived.
#pragma once

#include "Ground.h"
#include <map>
#include <vector>

namespace genesis::planet {

class Canyons final : public Surface {
public:
    struct Spot { double x=0, y=0, floor=0, along=0; };          // metres on the plane of a system; metres above the radius; metres down from the head
    struct System {
        struct Leg { float x0, y0, x1, y1, z0, z1, wide0, wide1, from; std::uint8_t order; };
        Vec at, east, north; double reach=0, cell=0; int side=0; std::uint32_t seed=0;
        std::vector<Leg> legs; std::vector<std::vector<int>> in; std::vector<Spot> trunk;
    };
    Canyons(std::unique_ptr<Surface> land, const Ground& ground, int count=2) : land_(std::move(land)), ground_(ground), R_(land_->radius()), seed_(std::uint32_t(ground.planet().seed^(ground.planet().seed>>32))) {
        for (int i=0;i<count*3 && int(all_.size())<count;++i) grow(seed_+unsigned(i)*977u);
    }
    static bool suits(const Look& l) { return !l.sea && l.pressurePa>2000 && l.vistas.find("gorges")!=std::string::npos; }

    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double warmth(Vec d) const override { return land_->warmth(d); }
    double sea() const override { return land_->sea(); }
    double height(Vec direction, double step) const override { const Vec d=normalize(direction); return cut(d,step,land_->height(d,step)).h; }
    void heights(const std::array<Vec,8>& d, double step, std::array<double,8>& h) const override { land_->heights(d,step,h); for (std::size_t i=0;i<8;++i) h[i]=cut(d[i],step,h[i]).h; }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover); const double step=tile.side(R_)/n; if (step>kCoarse) return;
        const Vec mid=tile.at(.5,.5); const double half=length(tile.at(0,0)-mid)*1.2; bool near=false;
        for (const auto& s:all_) near|=length(s.at-mid)<half+s.reach/R_; if (!near) return;
        const int w=n+3; std::vector<Cut> cuts(std::size_t(w*w)); bool any=false;
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) { double& h=height[j*w+i]; const Cut c=cut(tile.at(double(i-1)/n,double(j-1)/n),step,h); cuts[std::size_t(j*w+i)]=c; h=c.h; any|=c.own>0; }
        if (!any || !cover) return;
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) if (const Cut& c=cuts[std::size_t(j*w+i)]; c.own>0) {
            const int a=std::clamp(i,1,w-2), b=std::clamp(j,1,w-2); const double* q=height+b*w+a; paint(c,std::hypot((q[1]-q[-1])/(2*step),(q[w]-q[-w])/(2*step)),step,cover[j*w+i]); }
    }
    const std::vector<System>& systems() const { return all_; }
    Vec place(const System& s, double x, double y) const { return normalize(s.at+s.east*(x/R_)+s.north*(y/R_)); }

private:
    static constexpr double kCoarse=9000, kBed=230, kAcross=2.2;              // a mesh of wider steps shows nothing of them; metres of one hard bed and the soft one under it; metres of wall across for one of depth, about
    struct Cut { double h=0, own=0, t=1, x=0, y=0, shed=0; std::uint32_t seed=0; };      // height; share of the canyon in what is here; 0 on the floor, 1 at the rim
    std::unique_ptr<Surface> land_; const Ground& ground_; double R_; std::uint32_t seed_; std::vector<System> all_;

    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static double mix(double a, double b, double t) { return a+(b-a)*t; }
    static std::uint32_t hash(int x, int y, std::uint32_t s) { std::uint32_t h=s*0x9E3779B1u^std::uint32_t(x)*0x85EBCA77u; h^=h>>15; h=(h^std::uint32_t(y))*0xC2B2AE3Du; h^=h>>13; h*=0x27D4EB2Fu; return h^h>>16; }
    static double part(int x, int y, std::uint32_t s) { return (hash(x,y,s)&0xffffffu)/16777215.; }
    static double wave(double x, double y, double l, std::uint32_t s) {
        const double a=double(s%89u)*.0706, c=std::cos(a), q=std::sin(a), was=x; x=(was*c-y*q)/l+.37; y=(was*q+y*c)/l+.71;
        const double fx=std::floor(x), fy=std::floor(y), u=x-fx, w=y-fy;
        const auto corner=[&](int i, int j) { const std::uint32_t h=hash(int(fx)+i,int(fy)+j,s); return ((h&0xffffu)/32767.5-1)*(u-i)+((h>>16)/32767.5-1)*(w-j); };
        const auto fade=[](double t) { return t*t*t*(t*(t*6-15)+10); };
        return mix(mix(corner(0,0),corner(1,0),fade(u)),mix(corner(0,1),corner(1,1),fade(u)),fade(w))*1.5;
    }
    static double seen(double l, double step) { return ramp(1.9,3.6,l/step); }

    // ----- how a system grows --------------------------------------------------------------------------------------
    double top(Vec d) const { return ground_.height(d,12000); }
    bool sandy(Vec d) const { double q=0; return ground_.drowned(&d,1,&q) && q>.45; }
    /// A line from a to b that wanders the more the longer it is, in legs of at most `leg` metres.
    static void wander(std::vector<std::array<double,2>>& to, std::array<double,2> a, std::array<double,2> b, double leg, double much, std::uint32_t s, int depth=0) {
        const double dx=b[0]-a[0], dy=b[1]-a[1], l=std::hypot(dx,dy); if (l<leg || depth>14) { to.push_back(b); return; }
        const double off=(part(depth,int(to.size()),s)*2-1)*much, at=.42+.16*part(depth,int(to.size()),s+1); const std::array<double,2> m{a[0]+dx*at-dy*off,a[1]+dy*at+dx*off};
        wander(to,a,m,leg,much,s*2654435761u+1,depth+1); wander(to,m,b,leg,much,s*2654435761u+7,depth+1);
    }
    /// Corners cut twice: a flood takes no corner.
    static void round(std::vector<std::array<double,2>>& w, int times=2) {
        for (int k=0;k<times && w.size()>2;++k) { std::vector<std::array<double,2>> o{w.front()}; for (std::size_t i=0;i+1<w.size();++i) for (const double t:{.25,.75}) if ((i || t>.5) && (i+2<w.size() || t<.5)) o.push_back({mix(w[i][0],w[i+1][0],t),mix(w[i][1],w[i+1][1],t)}); o.push_back(w.back()); w=std::move(o); }
    }
    void grow(std::uint32_t seed) {
        // High ground with the low plains, best of all a sea of sand, some hundreds of kilometres away and nothing across the way that lies lower.
        double best=0; Vec head{}, mouth{};
        for (int k=0;k<90;++k) {
            const double z=part(k,1,seed)*1.5-.75, a=part(k,2,seed)*2*kPi, r=std::sqrt(1-z*z); const Vec d{r*std::cos(a),z,r*std::sin(a)}; const double h=top(d); if (sandy(d)) continue;
            bool free=true; for (const auto& s:all_) free&=length(s.at-d)*R_>s.reach*1.4+1.1e6; if (!free) continue;
            const Vec east=normalize(cross({0,1,0},d)), north=cross(d,east);
            for (int way=0;way<14;++way) { const double w=(way+part(k,way+9,seed))*2*kPi/14; const Vec ahead=east*std::cos(w)+north*std::sin(w); double dip=0;
                for (double l=60000;l<=1.05e6;l+=60000) { const Vec q=normalize(d*std::cos(l/R_)+ahead*std::sin(l/R_)); const double g=top(q); const bool sand=sandy(q);
                    if (l>=360000 && h-g>700) { const double worth=std::min(h-g,4500.)*(sand ? 1.6 : .8)*(.6+.4*l/1e6)-dip*3; if (worth>best) { best=worth; head=d; mouth=q; } }
                    if (sand) break; dip+=std::max(0.,h-2600-g)*.2+std::max(0.,g-h-500)*.3; } }
        }
        if (best<=0) return;
        System s; s.seed=seed%100003u; s.at=normalize(head+mouth); s.east=normalize(mouth-head); s.east=normalize(s.east-s.at*dot(s.east,s.at)); s.north=cross(s.at,s.east);
        const double half=length(mouth-head)*R_/2; std::vector<std::array<double,2>> way{{-half,0}}; wander(way,{-half,0},{half,0},5200,.21,s.seed+3); round(way);
        // Water that comes to the sand sinks into it: the bed ends at the shore, and dunes lie across it.
        while (way.size()>200 && sandy(place(s,way.back()[0],way.back()[1]))) way.pop_back(); mouth=place(s,way.back()[0],way.back()[1]);
        // The floor falls all the way. It lies as deep as the land allows, and comes out level with the plain at the mouth.
        const double last=top(mouth); double z=1e9, gone=0; std::vector<double> land; for (const auto& q:way) land.push_back(top(place(s,q[0],q[1])));
        std::vector<double> length_{0}; for (std::size_t i=1;i<way.size();++i) length_.push_back(length_.back()+std::hypot(way[i][0]-way[i-1][0],way[i][1]-way[i-1][1])); gone=length_.back();
        std::vector<double> floor; for (std::size_t i=0;i<way.size();++i) {
            const double u=length_[i]/gone, deep=2100*ramp(-.02,.22,u)*(1-.75*ramp(.72,1,u)); z=std::min(z-.02,land[i]-deep); floor.push_back(std::max(z,last+(gone-length_[i])*.0002)); }
        for (std::size_t i=0;i+1<way.size();++i) {
            const auto width=[&](std::size_t k) { const double u=length_[k]/gone; return float(260+900*u+2600*ramp(.82,1,u)); };
            s.legs.push_back({float(way[i][0]),float(way[i][1]),float(way[i+1][0]),float(way[i+1][1]),float(floor[i]),float(floor[i+1]),width(i),width(i+1),float(length_[i]),0}); s.trunk.push_back({way[i][0],way[i][1],floor[i],length_[i]}); }
        for (int order=1;order<=3;++order) branch(s,order);
        lay(s); all_.push_back(std::move(s));
    }
    /// Branches of one order: from legs of the order before, up into the land, till they come near another valley or out of high ground.
    void branch(System& s, int order) const {
        const std::size_t was=s.legs.size(); const double apart[]{0,15000,8500,4200}, least[]{0,26000,9000,3200}, most[]{0,150000,42000,12000}, leg[]{0,3400,1800,1000}; double since=0; int side=1;
        std::map<std::pair<int,int>,std::vector<int>> taken; const double square=6000; const auto mark=[&](int i) { const auto& l=s.legs[std::size_t(i)]; taken[{int(std::floor(l.x1/square)),int(std::floor(l.y1/square))}].push_back(i); };
        for (std::size_t i=0;i<was;++i) mark(int(i));
        const auto crowded=[&](double x, double y, double room, int own0, int own1) { const int a=int(std::floor(x/square)), b=int(std::floor(y/square)), q=1+int(room/square); for (int m=-q;m<=q;++m) for (int n=-q;n<=q;++n) if (const auto f=taken.find({a+m,b+n});f!=taken.end()) for (int i:f->second) if ((i<own0 || i>own1) && std::hypot(s.legs[std::size_t(i)].x1-x,s.legs[std::size_t(i)].y1-y)<room) return true; return false; };
        for (std::size_t i=0;i<was;++i) {
            const auto l=s.legs[i]; if (l.order!=order-1) continue; const double long_=std::hypot(l.x1-l.x0,l.y1-l.y0); since+=long_; const int id=int(i)*8+order; if (since<apart[order]*(.55+.9*part(id,1,s.seed))) continue; since=0; side=part(id,2,s.seed)<.75 ? -side : side;
            const double turn=side*(.75+.55*part(id,3,s.seed)), ux=-(l.x1-l.x0)/long_, uy=-(l.y1-l.y0)/long_, c=std::cos(turn), q=std::sin(turn), dx=ux*c-uy*q, dy=ux*q+uy*c, far=mix(least[order],most[order],std::pow(part(id,4,s.seed),1.7));      // up the valley, as a river's branches come
            std::vector<std::array<double,2>> way{{l.x1,l.y1}}; const double lean=.35*(part(id,5,s.seed)-.5); wander(way,{l.x1,l.y1},{l.x1+far*(dx-dy*lean),l.y1+far*(dy+dx*lean)},leg[order],.19,s.seed+unsigned(id)*31u); round(way,order<3 ? 2 : 1);
            std::size_t n=1; const double room=apart[order]*.42; for (;n<way.size();++n) if ((n%4==1 && sandy(place(s,way[n][0],way[n][1]))) || crowded(way[n][0],way[n][1],std::min(room,std::hypot(way[n][0]-l.x1,way[n][1]-l.y1)*.55),-1,-1)) break;
            if (n<5) continue; way.resize(n); double all=0; for (std::size_t k=1;k<n;++k) all+=std::hypot(way[k][0]-way[k-1][0],way[k][1]-way[k-1][1]); if (all<least[order]*.6) continue;
            // It hangs a little over the floor it joins, climbs slowly, and steeply only at its end, where the last fall of the floods was.
            double gone=0, z=l.z1; const double begin=part(id,6,s.seed)*9e5; const double head=top(place(s,way.back()[0],way.back()[1])), rise=std::max(60.,head-l.z1); float wide=float(l.wide1*(order==1 ? .55 : .5));
            for (std::size_t k=1;k<n;++k) { const double was_=begin+gone; gone+=std::hypot(way[k][0]-way[k-1][0],way[k][1]-way[k-1][1]); const double u=gone/all, up=l.z1+rise*(.62*u+.38*std::pow(u,5.)); const float next=float(std::max(30.,l.wide1*(order==1 ? .55 : .5)*(1-.8*u)));
                s.legs.push_back({float(way[k-1][0]),float(way[k-1][1]),float(way[k][0]),float(way[k][1]),float(z),float(up),wide,next,float(was_),std::uint8_t(order)}); z=up; wide=next; }
            for (std::size_t k=s.legs.size()-n+1;k<s.legs.size();++k) mark(int(k));
        }
    }
    static double spread(int order) { return order==0 ? 2.7 : order==1 ? 2.1 : order==2 ? 1.65 : 1.4; }      // metres of wall across for one of depth
    void lay(System& s) const {
        double far=0; const auto reach=[&](const System::Leg& l) { const double land=std::max(top(place(s,l.x0,l.y0)),top(place(s,l.x1,l.y1)))+900-std::min(l.z0,l.z1); return std::max(l.wide0,l.wide1)+std::clamp(land,300.,4200.)*spread(l.order)*1.5+1500; };
        std::vector<double> r; for (const auto& l:s.legs) { r.push_back(reach(l)); far=std::max({far,std::fabs(double(l.x0))+r.back(),std::fabs(double(l.y0))+r.back(),std::fabs(double(l.x1))+r.back(),std::fabs(double(l.y1))+r.back()}); }
        s.cell=5000; s.side=int(std::ceil(2*far/s.cell)); s.reach=far*1.42; s.in.resize(std::size_t(s.side)*std::size_t(s.side));
        for (std::size_t i=0;i<s.legs.size();++i) { const auto& l=s.legs[i]; const auto at=[&](double v) { return std::clamp(int((v+far)/s.cell),0,s.side-1); };
            for (int b=at(std::min(l.y0,l.y1)-r[i]);b<=at(std::max(l.y0,l.y1)+r[i]);++b) for (int a=at(std::min(l.x0,l.x1)-r[i]);a<=at(std::max(l.x0,l.x1)+r[i]);++a) {
                if (away(l,(a+.5)*s.cell-far,(b+.5)*s.cell-far)[0]<r[i]+s.cell*.71) s.in[std::size_t(b)*std::size_t(s.side)+std::size_t(a)].push_back(int(i)); } }
    }
    /// Metres from a leg, and how far along it, 0..1.
    static std::array<double,2> away(const System::Leg& l, double x, double y) { const double dx=l.x1-l.x0, dy=l.y1-l.y0, u=std::clamp(((x-l.x0)*dx+(y-l.y0)*dy)/std::max(dx*dx+dy*dy,1.),0.,1.); return {std::hypot(x-l.x0-dx*u,y-l.y0-dy*u),u}; }

    // ----- what is cut ---------------------------------------------------------------------------------------------
    Cut cut(Vec d, double step, double h) const {
        Cut o; o.h=h; if (step>kCoarse) return o;
        for (const auto& s:all_) {
            const Vec to=d-s.at; if (dot(to,to)*R_*R_>s.reach*s.reach) continue;
            const double x=dot(to,s.east)*R_, y=dot(to,s.north)*R_, far=s.side*s.cell/2; const int a=int((x+far)/s.cell), b=int((y+far)/s.cell); if (x<-far || y<-far || a>=s.side || b>=s.side) continue;
            const auto& in=s.in[std::size_t(b)*std::size_t(s.side)+std::size_t(a)]; if (in.empty()) continue;
            // Bends of the walls: capes and bays. One field for all branches, so that where two meet no seam shows. Gullies run down the wall: they are
            // counted along each valley. Every leg gives a whole wall without a break, beds and all, and the lowest one holds, so no seam shows between legs either:
            // nothing may be asked of the lowest leg afterwards, for that answer jumps where two valleys meet, and the wall would stand there in teeth.
            const double big=wave(x,y,5200,s.seed+11), mid=wave(x,y,1700,s.seed+12)*seen(1700,step), fine=wave(x,y,130,s.seed+15)*seen(130,step), broad=1+.45*wave(x,y,31000,s.seed+26);
            const double wx=x+520*wave(x,y,3900,s.seed+16)+110*wave(x,y,900,s.seed+29), wy=y+520*wave(x,y,3900,s.seed+17)+110*wave(x,y,900,s.seed+30);
            bool ready=false; double bend=0, joint=0, crumbs=0, sheds=0, ripple=0;
            const auto line=[&](double i) { return i+.55*(Ledge::part(i,31+int(s.seed%7u)*4)-.5); };
            for (int i:in) { const auto& l=s.legs[std::size_t(i)]; const auto q=away(l,wx,wy); const double z=mix(l.z0,l.z1,q[1]), D=h-z; if (D<=0) continue;
                const double size=ramp(0,1500,D), half=mix(l.wide0,l.wide1,q[1]), wide=D*spread(l.order)*broad+1; double t=(q[0]-half*(1+.35*mid))/wide; if (t>1.6 || z+(t-.5)*D-kBed>o.h) continue;
                const double long_=std::max(double(std::hypot(l.x1-l.x0,l.y1-l.y0)),1.), in_=ramp(0,.25,t), along=l.from+q[1]*long_, over=((l.x1-l.x0)*(wy-l.y0)-(l.y1-l.y0)*(wx-l.x0))/long_;      // without a jump beyond the end of a leg, too
                const double g1=std::fabs(wave(along,over*.30+60*mid,1500,s.seed+13)), g2=std::fabs(wave(along,over*.28,520,s.seed+27)), g3=std::fabs(wave(along,over*.25,190,s.seed+28));
                t+=in_*(.15*big+.08*mid+.010*fine+(.4+.6*size)*(.30*(g1-.22)*seen(700,step)+.13*(g2-.22)*seen(260,step)+.05*(g3-.22)*seen(95,step)));
                double low=z+std::max(t,0.)*D; if (low>=h || low-kBed>o.h) continue;
                if (!ready) { ready=true; bend=.0025*x+60*wave(x,y,26000,s.seed+18); ripple=3*wave(x,y,210,s.seed+19)*seen(210,step)+1.2*fine;
                    joint=5*(.30-std::fabs(wave(x,y,71,s.seed+37)))*seen(71,step*1.6)+1.9*(.30-std::fabs(wave(x,y,24,s.seed+38)))*seen(24,step*1.6);
                    crumbs=9*(.33-std::fabs(wave(x,y,120,s.seed+31)))*seen(120,step)+4*(.33-std::fabs(wave(x,y,41,s.seed+32)))*seen(41,step)+1.5*(.33-std::fabs(wave(x,y,14,s.seed+33)))*seen(14,step)+.55*(.33-std::fabs(wave(x,y,4.7,s.seed+34)))*seen(4.7,step);
                    if (step<4) sheds=ramp(-.15,.35,wave(x,y,90,s.seed+35)+.6*wave(x,y,23,s.seed+36)); }
                // Joints cut the walls into pillars. Then every bed keeps its height, one all over the land: a shelf on top of the wall below, rubble that leans
                // on the next wall, and the wall, as steep as the mesh can hold. The beds lean by one part in some hundreds.
                const double much=ramp(.02,.14,t)*ramp(40,350,D)*ramp(0,70,h-low); low+=much*joint;
                const double v=(low+bend)/kBed; double k=std::floor(v); if (v<line(k)) k-=1; else if (v>=line(k+1)) k+=1; const double from=line(k), tall=line(k+1)-from, u=(v-from)/tall, hard=.38+.34*part(int(k),5,s.seed);
                const double cliff=std::clamp(std::max(hard/(3.4*kAcross),9*step/(tall*kBed*kAcross)),.02,.6), rubble=std::min((.94-hard)/(.50*kAcross),.95-cliff), flat=1-cliff-rubble, stair=u<flat ? .06*u/flat : u<1-cliff ? .06+(.94-hard)*(u-flat)/rubble : 1-hard+hard*(u-1+cliff)/cliff;
                double e=mix(low,(from+stair*tall)*kBed-bend,much); if (e-40>o.h) continue; if (t<.05) e+=ramp(.05,-.1,t)*ripple;
                // Inside both lie smaller beds, down to a metre: a cliff is a pile of them, and here and there one stands out of the rubble under it.
                if (const double shown=much*ramp(0,60,h-e); shown>0 && step<4) {
                    const double firm=ramp(1-cliff*1.5,1-cliff*.9,u)*ramp(1,1-cliff*.12,u), lean=mix(.42,std::min(3.4,hard/cliff/kAcross),firm), bare=std::max(firm,sheds); double y0=e+bend, wall=0;
                    for (int n=0;n<3;++n) { const double thick=n==0 ? 21 : n==1 ? 5.2 : 1.3, w=ramp(5,9,thick/step); if (w<=0) break; const auto b_=Ledge::of(y0,thick,n+20,mix(.48,.92,firm),n==0 ? .8 : 1.1,lean,step); const double m=.8*w*shown*bare*(1-.4*wall); y0+=b_.lift*m; wall=std::max(wall,b_.face*w); }
                    e=y0-bend; }
                e+=ramp(.0,.12,t)*ramp(0,60,h-e)*crumbs;
                if (e<o.h) { o.own=ramp(2,45,h-e); o.h=std::floor(e*1048576+.5)/1048576; o.t=t; o.x=x; o.y=y; o.seed=s.seed; o.shed=much*ramp(1-cliff-.38,1-cliff-.03,u)*ramp(1-cliff*.2,1-cliff*.9,u); }
            }
        }
        return o;
    }
    static void beds(double h, double& red, double& pale, std::uint32_t s) {
        red=pale=0; double thick=kBed*.5, w=1; for (int k=0;k<3;++k,thick*=.37,w*=.6) { const double at=h/thick+.35*k; const int i=int(std::floor(at)); const double t=ramp(.80,1,at-i); red+=w*(mix(part(i,k,s),part(i+1,k,s),t)-.5); pale+=w*(mix(part(i,k+7,s),part(i+1,k+7,s),t)-.5); }
    }
    void paint(const Cut& c, double slope, double step, Cover& o) const {
        const Look& l=ground_.planet(); const double x=c.x, y=c.y, floor=ramp(.03,-.02,c.t), bare=c.own*(1-floor)*mix(.62,1,ramp(.35,.95,slope*(1+.6*ramp(20,300,step)))); const double loose=c.shed*ramp(1.3,.8,slope); double red, pale; beds(c.h+loose*14+.0025*x+60*wave(x,y,26000,c.seed+18)+7*wave(x,y,900,c.seed+21),red,pale,c.seed+22);
        const double mott=.5*wave(x,y,170,c.seed+23)*seen(170,step)+.4*wave(x,y,2300,c.seed+24), iron=std::clamp(.62+.9*red,0.,1.), streak=.42*ramp(.05,.55,wave(x,y,16,c.seed+40)*seen(16,step)+.6*wave(x,y,5,c.seed+41)*seen(5,step))*ramp(.9,1.9,slope), bright=std::exp(.55*pale+.25*mott)*(1-streak), hue[3]{.27*mix(1.10,1.28,iron),.27*mix(.92,.60,iron),.27*mix(.70,.34,iron)}, sand[3]{l.sand.r,l.sand.g,l.sand.b};
        // The floor: sand and gravel of the last floods, in braids.
        const double braid=ramp(.05,.35,std::fabs(wave(x,y,420,c.seed+25)))*seen(420,step), dry=floor*c.own;
        for (int i=0;i<3;++i) { const double was=o.color[i]/255.; double q=mix(was*was,hue[i]*bright,bare); q=mix(q,sand[i]*(.80+.18*braid+.10*mott),dry*.85); o.color[i]=std::uint8_t(std::sqrt(std::clamp(q,.002,1.))*255+.5); }
        const double rock=std::max({bare*.86,loose*ramp(-.35,.25,wave(x,y,60,c.seed+42)),o.rock/255.*(1-c.own)}), sands=std::min(1-rock,mix(o.sand/255.,.35+.5*floor,c.own)); o.rock=std::uint8_t(rock*255); o.sand=std::uint8_t(sands*255); o.soil=std::uint8_t((1-rock-sands)*255);
    }
};
inline const Canyons* canyonsOf(const Surface* s) { for (;s;s=s->under()) if (const auto* o=dynamic_cast<const Canyons*>(s)) return o; return nullptr; }
} // namespace genesis::planet
