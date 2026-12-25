#pragma once
// Stones on the ground of any body, from 30 m across down to a centimetre. No renderer: the workers of the page call grow() for
// a tile and send the bytes to the layer that draws them (examples/world/Stones.h).
//
// A tile of level l carries the stones of one size, 1/290 to 1/145 of its side in radius; each finer level brings stones half as large, four
// times as many on the same ground. So a tile near the eye never changes what stands on it, it only gets smaller stones
// beside. Where stones lie follows from the numbers of the ground: many on bare rock, few in sand or in the mud of the deep, none in
// shallow water or snow; on dry bodies in swarms with bare ground between them (Drifts.h).
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <vector>

namespace genesis::planet {

struct Stone {
    float at[3];                // from the middle of the tile, body axes, metres
    float size;                 // half the width, metres
    std::int16_t turn[4];       // of the model, a unit quaternion times 32767; the model stands on y
    std::uint8_t color[3];      // of the ground there: square root of the linear reflectance
    std::uint8_t sand;          // how much loose ground lies round it
    std::uint8_t kind;          // picks the model; from kFlat on it is a flat piece of a slab
    std::uint8_t green;         // how much of that colour is plants; under water 255: a nodule of ore
    std::uint8_t chance[2];     // brightness and warmth, flatness
    std::uint8_t deep;          // how much of it is under the ground, in 1/200 of `size`
    std::uint8_t open;          // share of the sky the ground there sees
    std::uint8_t dark;          // how much darker and greyer than the dust round it, 0..7
    std::int8_t under;          // the ground under its middle, as in `foot`
    std::int8_t foot[8];        // the ground all round it, at one `size` from its middle, from the model's x through its z: how far it rises over the plane
                                // the stone lies on, footing(). Never over the real ground: what stands clear of it is a stone with an underside
    /// Heights over that plane in one byte, in `size`: fine near the plane, where ground and stone meet, coarse far from it. Rounded down.
    static std::int8_t footing(double h) { const double c=std::sqrt(std::min(std::fabs(h),kRim)/kRim)*127; return std::int8_t(h<0 ? -std::ceil(c-1e-6) : std::floor(c+1e-6)); }
    static double footing(std::int8_t c) { return (c<0 ? -1 : 1)*kRim*(c/127.)*(c/127.); }
    static constexpr double kRim=1.5;
};
static_assert(sizeof(Stone)==44);

struct Scree {
    static constexpr int kFlat=240;
    static constexpr int kSide=32;                                      // places along a side of a tile
    static constexpr double kLargest=75, kSmallest=.03;                  // metres between them
    /// The levels of a body that carry stones: first to last, none if first > last.
    static int first(double radius) { int l=0; while (l<30 && Tile{0,l,0,0}.side(radius)/kSide>kLargest) ++l; return l; }
    static int last(double radius) { int l=first(radius); while (l<30 && Tile{0,l,0,0}.side(radius)/kSide>kSmallest*2) ++l; return l; }

    /// A place of the lattice where a stone may lie. `a`: it lies there if this is under the share of places taken. `bank`: how high
    /// fines are heaped round it, radii; only larger stones hold any, and Drifts.h heaps them up.
    struct Seat { double a=1, r=0, cell=0, bank=0, u=0, v=0; Vec at; };         // u, v on its tile; `at` is left to who needs it
    static constexpr double kBanked=.55;                                // the smallest lattice of such stones, metres
    static Seat seat(const Tile& t, int i, int j, double cell) { Dice d(t,i,j); return seat(t,i,j,cell,d); }
    /// Share of the places of a lattice taken where rubble covers `litter` of the ground: boulders are far fewer than pebbles.
    /// `cobbles`: of the surface; what is larger than its stones is a rare block.
    static double share(double litter, double cell, double cobbles=0) { return std::min(.92,(.012+1.45*litter*std::sqrt(litter))/(1+std::pow(cell/.45,.75)))*(cobbles>0 && cell*.16>cobbles ? .02 : 1); }

    /// Stones of a tile; `middle` is where their places count from. `many`: 1 as the ground asks.
    /// Feels the ground round a boulder of radius r that stands at `spot`, under its rim and half way there. over(q, level): of a point, in radii over
    /// the plane the stone lies on. rim: the ground on its eight sides; bare: how much of its underside stands clear.
    template<class Over> static void around(const Surface& s, double R, Vec spot, Vec X, Vec Z, double r, double fine, double level, double centre, const Over& over, std::array<double,8>& rim, double& bare) {
        std::array<std::array<double,8>,2> g; const double at_[2]={1.02,.55};
        for (int e=0;e<2;++e) { std::array<Vec,8> q; for (std::size_t k=0;k<8;++k) q[k]=normalize(spot+(X*kEight[k]+Z*kEight[(k+6)%8])*(r*at_[e])); s.heights(q,fine,g[std::size_t(e)]); for (std::size_t k=0;k<8;++k) g[std::size_t(e)][k]=over(q[k]*(R+g[std::size_t(e)][k]),level); }
        for (std::size_t k=0;k<8;++k) { rim[k]=std::min(g[0][k],centre+(g[1][k]-centre)/at_[1]); bare=std::max({bare,-g[0][k]-kBelly[0],-g[1][k]-kBelly[1]}); }
        if (r>kFelt*4) {        // a great one, between those sides too: a gully as wide as a man would pass unseen
            std::array<Vec,8> q; std::array<double,8> h8; for (std::size_t k=0;k<8;++k) { const double c=(kEight[k]+kEight[(k+1)%8])*.5412, e=(kEight[(k+6)%8]+kEight[(k+7)%8])*.5412; q[k]=normalize(spot+(X*c+Z*e)*(r*.92)); }
            s.heights(q,fine,h8); for (std::size_t k=0;k<8;++k) { const double own=over(q[k]*(R+h8[k]),level); bare=std::max(bare,-own-kBelly[0]-.03); if (const double off=(rim[k]+rim[(k+1)%8])/2-own; off>0) { rim[k]-=off; rim[(k+1)%8]-=off; } }
        }
    }
    /// It settles until it bears all round, but for a little overhang. False: it would have to go under for that, so it does not stay there.
    static bool settle(Stone& o, Vec p, Vec stand, double r, double level, double tall, double centre, const std::array<double,8>& rim, double bare) {
        if (bare-=level+kHangs; bare>0) {
            if (level+bare>tall*.8) return false;
            p=p-stand*(r*bare); o.at[0]=float(p.x); o.at[1]=float(p.y); o.at[2]=float(p.z); o.deep=std::uint8_t(std::min(255.,std::floor((level+bare)*200)));
        }
        o.under=Stone::footing(centre); for (std::size_t k=0;k<8;++k) o.foot[k]=Stone::footing(rim[k]);
        return true;
    }
    static std::vector<Stone> scatter(const Surface& s, const Tile& t, Vec& middle, double many=1) {
        constexpr int n=kSide, row=n+3;
        std::vector<double> h(row*row);
        std::vector<Cover> cover(row*row);
        const bool folded=s.folded(); std::vector<Vec> skin(folded ? row*row : 0), ups(skin.size());      // a body that hangs over itself tells points, not heights
        if (folded) s.lay(t,n,skin.data(),ups.data(),cover.data()); else s.fill(t,n,h.data(),cover.data());
        const double R=s.radius(), cell=t.side(R)/n, sea=s.sea();
        const auto at=[&](int i, int j) { return std::size_t((j+1)*row+i+1); };
        const auto point=[&](int i, int j) { return folded ? skin[at(i,j)] : t.at(double(i)/n,double(j)/n)*(R+h[at(i,j)]); };
        middle=point(n/2,n/2);
        // Level fine ground is grown over with small stones, its boulders lie far apart.
        const bool slabby=s.slabby();       // pebbles lie in the soil between the slabs, few on top; what is larger than a slab's edge is rare
        const double base=.16/std::sqrt(1+cell*.5);
        // On dry bodies they lie in swarms, the same for every size.
        std::vector<double> litter(std::size_t(n*n));
        bool swarms=!slabby;
        if (swarms) {
            std::vector<Vec> d(litter.size());
            for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const Seat p=seat(t,i,j,cell); d[std::size_t(j*n+i)]=t.at(p.u,p.v); }
            swarms=s.litter(d.data(),n*n,litter.data());
        }
        const bool windy=s.windy(); const double foot=s.ledged(t.at(.5,.5))>0 ? 5 : 0;      // where walls stand in beds rock is full only on what they have shed
        const double cobbles=s.cobbles();
        std::vector<Stone> out;
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            Dice d(t,i,j);
            const Cover& c=cover[at(i,j)];
            const double rock=c.rock/255., sand=c.sand/255., green=std::max(c.grass,c.trees)/255.;
            const Seat place=seat(t,i,j,cell,d);
            const double lag=swarms ? share(litter[std::size_t(j*n+i)],cell,cobbles) : 0;
            const double here=swarms ? std::max(lag,cobbles>0 ? 0 : .12*rock+foot*std::max(0.,rock-.88))*(place.a<=lag && place.bank>.06 ? 1 : 1-.45*sand) : slabby ? (cell<2 ? .10+.90*(1-rock) : .06) : (base+.66*rock)*(1-.88*sand);
            const double want=many*here*(1-c.snow/255.)*(1-c.ice/255.)*(1-.8*green)*(1-c.wet/255.)*(1-c.clear/255.);
            // The bed of the sea has its own: few stones in the mud, more where rock is bare, and in some fields nodules of manganese, all
            // of the size of a fist. What lies there is half sunk in mud.
            const double deep=sea-h[at(i,j)], ore=deep>3900 && cell>.09 && cell<.35 ? std::clamp((deep-3900)/400,0.,1.)*field(point(i,j)) : 0;
            const bool under=deep>1;
            const double chosen=place.a, bed=deep<60 ? 0 : (cell<.12 ? .05 : .02)+.35*rock;
            if (chosen>(under ? std::max(bed,.5*ore*(1-rock)) : want)) continue;
            const bool nodule=under && chosen>bed;
            const double r=place.r;
            const Vec dir=folded ? ups[at(i,j)] : t.at(place.u,place.v), up=normalize(cross(point(i+1,j)-point(i,j),point(i,j+1)-point(i,j)));
            const double lean=dot(up,dir);
            // Loose stones roll off what is steeper than their angle of repose, save on the walls of a body that hardly pulls.
            if (!lies(lean,R,d) || s.swept(dir,r)) continue;
            const bool flat=slabby && d.next()<.6;
            const auto kind=std::uint8_t(flat ? kFlat+d.next()*7.99 : nodule ? d.next()*7.99 : cobbles>0 ? round(d.next()) : d.next()*(kFlat-.01));      // the first eight models are round
            const double tall=Scree::tall(kind);              // at least this much of its radius stands over its foot
            // The lattice is coarse: a wall between two of its points is not in it. So the ground right under the stone is felt, in the middle and
            // at seven places round it, and the stone lies on the plane through them.
            const Vec aside=normalize(cross(dir,std::fabs(dir.y)<.9 ? Vec{0,1,0} : Vec{1,0,0})), along=cross(dir,aside);
            const double wide=r*.75;
            std::array<Vec,8> feel;
            std::array<double,8> f;
            const double fine=slabby ? .003 : std::clamp(r*.5,.01,.4); Vec base=dir*R;       // the heights count from it along `dir`
            if (folded) {       // which way on the tile leads aside and along, by the ground between points of the lattice
                const Vec x=(point(i+1,j)-point(i,j))*double(n), y=(point(i,j+1)-point(i,j))*double(n); const double xx=dot(x,x), xy=dot(x,y), yy=dot(y,y), det=xx*yy-xy*xy; if (!(det>xx*yy*1e-4)) continue;
                const auto way=[&](Vec w) { const double a=dot(x,w), b=dot(y,w); return std::array<double,2>{(a*yy-b*xy)/det*wide,(b*xx-a*xy)/det*wide}; }; const auto p=way(aside), q=way(along);
                for (std::size_t k=0;k<7;++k) feel[k]=t.at(place.u+p[0]*kCos[k]+q[0]*kSin[k],place.v+p[1]*kCos[k]+q[1]*kSin[k]);
                feel[7]=t.at(place.u,place.v); std::array<Vec,8> p8, u8; s.spots(feel,fine,p8,u8); base=p8[7]; for (std::size_t k=0;k<8;++k) f[k]=dot(p8[k]-base,dir);
            } else {
                for (std::size_t k=0;k<7;++k) feel[k]=normalize(dir+(aside*kCos[k]+along*kSin[k])*(wide/R));
                feel[7]=dir; s.heights(feel,fine,f);
            }
            double high=0, gx=0, gy=0, low=0, bump=0;
            for (std::size_t k=0;k<7;++k) { high+=f[k]/7; gx+=f[k]*kCos[k]*2/(7*wide); gy+=f[k]*kSin[k]*2/(7*wide); }
            if (under ? high>sea-r*2 : high<sea+r*.3) continue;
            for (std::size_t k=0;k<8;++k) { const double off=f[k]-high-(k<7 ? (gx*kCos[k]+gy*kSin[k])*wide : 0); low=std::max(low,-off); bump=std::max(bump,off); }
            const Vec ground=normalize(dir-aside*gx-along*gy);
            if (!lies(dot(ground,dir),R,d) || low>r*(tall*.55+.12) || bump>r*(tall+.1)) continue;        // too steep, or an edge: it would hang over one side
            const Vec stand=flat ? ground : normalize(dir*.2+ground*.8);
            // It stands a little more upright than the slope: by so much the ground falls away under its lower side.
            low+=r*std::sqrt(std::max(0.,1-dot(stand,ground)*dot(stand,ground)));
            // As deep as the lowest place under it, so that no side stands clear of the ground.
            const double turn=d.next()*2*kPi, bank=swarms && place.a<=lag ? place.bank : 0;
            double sink=under ? std::min((nodule ? mixed(.10,.45,d.next()) : mixed(.15,.75,d.next()))+low/r,tall*.8) : std::min(mixed(.04,.30,d.next())+low/r+bank,tall*(bank>0 ? .75 : .55));
            if (!under && r<.09) if (const double pressed=s.trodden(dir); pressed>0) sink=std::lerp(sink,std::max(sink,tall*.74),pressed);      // a heavy foot stood on it
            Vec p=base+dir*high-stand*(r*sink)-middle;
            // The shortest turn from y to the stone's upright, after a turn of its own round y.
            const double w=std::sqrt(std::max(0.,(1+stand.y)/2)), k=w>1e-4 ? 1/(2*w) : 0;
            double q[4]{stand.z*k,0,-stand.x*k,w};
            if (w<=1e-4) { q[0]=1; q[3]=0; }
            const double a=std::cos(turn/2), b=std::sin(turn/2);
            const double z[4]{q[0]*a-q[2]*b,q[3]*b+q[1]*a,q[2]*a+q[0]*b,q[3]*a-q[1]*b};
            const std::uint8_t* own=c.stone[0]|c.stone[1]|c.stone[2] ? c.stone : c.color; Stone o{{float(p.x),float(p.y),float(p.z)},float(r),{},{own[0],own[1],own[2]},std::uint8_t(std::lround(sand*255)),kind,std::uint8_t(under ? (nodule ? 255 : 0) : own==c.stone ? 0 : std::lround(green*255)),{},std::uint8_t(std::min(255.,sink*200)),c.open,windy && !(cobbles>0) ? std::uint8_t(2+d.next()*5.99) : std::uint8_t(0),0,{}};
            if (cobbles>0) for (auto& e : o.color) e=std::uint8_t(std::min(255.,e*1.10));      // washed, paler than the sand they lie on
            for (int e=0;e<4;++e) o.turn[e]=std::int16_t(std::lround(std::clamp(z[e],-1.,1.)*32767));
            for (auto& e : o.chance) e=std::uint8_t(d.next()*255.99);
            // The ground as the stone sees it, from where it stands.
            const Vec X{1-2*(z[1]*z[1]+z[2]*z[2]),2*(z[0]*z[1]+z[2]*z[3]),2*(z[0]*z[2]-z[1]*z[3])}, Z=cross(X,stand);
            const auto over=[&](Vec q, double level) { return dot(q-(p+middle),stand)/r-level; };       // of a point of the ground, radii over that plane
            const double level=std::min(255.,std::floor(sink*200))/200; double centre=over(base+dir*f[7],level);
            std::array<double,8> rim; double bare=-centre-kBelly[2];      // how much of its underside stands clear of the ground
            if (r>kFelt && !folded) {       // a boulder: felt once more under its rim and half way there, for a drop or the foot of a wall between the places above
                around(s,R,base+dir*high,X,Z,r,fine,level,centre,over,rim,bare);
            } else for (std::size_t k=0;k<8;++k) {      // of small ones the seven places tell enough: between the two nearest to that side
                const Vec w=X*kEight[k]+Z*kEight[(k+6)%8]; double turn_=std::atan2(dot(w,along),dot(w,aside))/(2*kPi)*7; if (turn_<0) turn_+=7;
                const auto a7=std::size_t(turn_)%7, b7=(a7+1)%7; const double e=turn_-std::floor(turn_), h7=f[a7]+(f[b7]-f[a7])*e;
                rim[k]=centre+(over(base+dir*h7+(aside*(kCos[a7]+(kCos[b7]-kCos[a7])*e)+along*(kSin[a7]+(kSin[b7]-kSin[a7])*e))*wide,level)-centre)/.75; bare=std::max(bare,-rim[k]-kBelly[0]);
            }
            if (!settle(o,p,stand,r,level,tall,centre,rim,bare)) continue;
            out.push_back(o);
        }
        if (!folded) {       // boulders of a river come from the river
            std::vector<Surface::Boulder> more; s.boulders(t,cell*.11,cell*.22,more);
            for (const auto& b:more) {
                double u, v; faceOf(b.dir,u,v); const double all=std::ldexp(1.,t.level); const int i=std::clamp(int(((u+1)/2*all-t.x)*n),0,n-1), j=std::clamp(int(((v+1)/2*all-t.y)*n),0,n-1); const Cover& c=cover[at(i,j)];
                const auto part=[&](int k) { return ((b.seed>>(k*6))&63)/63.; }; const std::uint8_t* own=!b.clod && (c.stone[0]|c.stone[1]|c.stone[2]) ? c.stone : c.color; const Vec p=b.dir*(R+b.foot-b.radius*.15)-middle; const double turn=part(0)*2*kPi;
                const double w=std::sqrt(std::max(0.,(1+b.dir.y)/2)), k=w>1e-4 ? 1/(2*w) : 0; double q[4]{b.dir.z*k,0,-b.dir.x*k,w}; if (w<=1e-4) { q[0]=1; q[3]=0; }
                const double e=std::cos(turn/2), g=std::sin(turn/2), z[4]{q[0]*e-q[2]*g,q[3]*g+q[1]*e,q[2]*e+q[0]*g,q[3]*e-q[1]*g};
                Stone o{{float(p.x),float(p.y),float(p.z)},float(b.radius),{},{own[0],own[1],own[2]},0,std::uint8_t(b.clod ? 12*std::floor(part(1)*19.99)+std::array<int,6>{0,1,2,3,8,9}[std::size_t(part(3)*5.99)] : part(1)*(kFlat-.01)),std::uint8_t(b.clod ? c.grass : 0),{std::uint8_t(part(2)*255),std::uint8_t(part(3)*255)},std::uint8_t(30),c.open,std::uint8_t(b.clod ? 0 : 2+part(4)*5.99),0,{}};
                for (int m=0;m<4;++m) o.turn[m]=std::int16_t(std::lround(std::clamp(z[m],-1.,1.)*32767));
                // They keep upright, so on a bank the ground falls away under one side of them as well.
                const Vec X{1-2*(z[1]*z[1]+z[2]*z[2]),2*(z[0]*z[1]+z[2]*z[3]),2*(z[0]*z[2]-z[1]*z[3])}, Z=cross(X,b.dir), spot=b.dir*(R+b.foot); const double level=.15;
                std::array<double,8> rim; double bare=-kBelly[2];
                around(s,R,spot,X,Z,b.radius,std::clamp(b.radius*.5,.01,.4),level,0,[&](Vec q, double l) { return dot(q-(p+middle),b.dir)/b.radius-l; },rim,bare);
                if (!settle(o,p,b.dir,b.radius,level,tall(o.kind),0,rim,bare)) continue;
                out.push_back(o);
            }
        }
        return out;
    }

    /// How high the model of a stone stands over its middle, radii.
    static double tall(std::uint8_t kind) { return kTall[kind%12]*(kind>=kFlat ? .38 : 1)*.72; }

    /// The same as bytes for a message between workers: three doubles of the middle, then sizeof(Stone) bytes a stone.
    static void grow(const Surface& s, const Tile& t, std::vector<std::uint8_t>& out) {
        Vec middle;
        const auto all=scatter(s,t,middle);
        out.resize(sizeof middle+all.size()*sizeof(Stone));
        std::memcpy(out.data(),&middle,sizeof middle);
        if (!all.empty()) std::memcpy(out.data()+sizeof middle,all.data(),all.size()*sizeof(Stone));
    }

private:
    // Fields of nodules, some tens of metres wide, with thin places between them: 0..1.
    static double field(Vec p) {
        double v=0; const double size[2]={60,14};
        for (int k=0;k<2;++k) {
            const Vec q=p*(1/size[k]), c{std::floor(q.x),std::floor(q.y),std::floor(q.z)}, f=q-c;
            const auto ease=[](double t) { return t*t*(3-2*t); }; const double x=ease(f.x), y=ease(f.y), z=ease(f.z); double o=0;
            for (int i=0;i<8;++i) {
                std::uint32_t h=(std::uint32_t(std::int64_t(c.x)+(i&1))*0x9E3779B1u)^(std::uint32_t(std::int64_t(c.y)+((i>>1)&1))*0x85EBCA77u)^(std::uint32_t(std::int64_t(c.z)+(i>>2))*0xC2B2AE3Du);
                h^=h>>15; h*=0x2C1B3C6Du; h^=h>>12; h*=0x297A2D39u; h^=h>>15;
                o+=((i&1) ? x : 1-x)*(((i>>1)&1) ? y : 1-y)*((i>>2) ? z : 1-z)*(h/4294967296.);
            }
            v+=o*(k ? .4 : .6);
        }
        const double t=std::clamp((v-.36)/.24,0.,1.); return t*t*(3-2*t);
    }
    /// One of the four rounded models, 4..7 of every twelve.
    static double round(double t) { return 12*std::floor(t*19.99)+4+std::fmod(t*7919,4.); }
    struct Dice;
    static Seat seat(const Tile& t, int i, int j, double cell, Dice& d) {
        Seat s; s.cell=cell; s.a=d.next(); s.u=(i+.1+.8*d.next())/kSide; s.v=(j+.1+.8*d.next())/kSide; s.r=cell*.11/std::sqrt(1-.75*d.next());
        // Along the edges of a cube face the neighbours do not know of it.
        const std::int64_t x=std::int64_t(t.x)*kSide+i, y=std::int64_t(t.y)*kSide+j, all=std::int64_t(kSide)<<t.level;
        if (cell>=kBanked && cell<=kBanked*20 && std::min({x,y,all-1-x,all-1-y})>=3) { const double k=s.a*7919.13, q=k-std::floor(k); s.bank=.03+(cell<1.6 ? .22 : .40)*q*q*q; }
        return s;
    }
    static constexpr double kTall[12]={.84,1.17,.83,.55,.85,.74,1.13,.87,.23,.18,.20,.21};       // tops of the models of stones.bin, radii
    static constexpr double kCos[7]={1,.6234898,-.2225209,-.9009689,-.9009689,-.2225209,.6234898}, kSin[7]={0,.7818315,.9749279,.4338837,-.4338837,-.9749279,-.7818315};
    static constexpr double kEight[8]={1,.70710678,0,-.70710678,-1,-.70710678,0,.70710678};      // cosines; the sine is the cosine six places on
    static constexpr double kFelt=.4;                                   // metres
    static constexpr double kBelly[3]={.06,.17,.20}, kHangs=.05;        // how far the underside of the models hangs under the soil line at the rim, half way in and in the middle; how much of it may show
    static double mixed(double a, double b, double t) { return a+(b-a)*t; }
    /// lean: cosine of the slope. On a body under 300 km a quarter stays on any slope but a wall.
    static bool lies(double lean, double R, Dice& d) { return lean>=.80 || (R<3e5 && lean>=.35 && d.next()<=.25); }
    struct Dice {
        std::uint32_t s;
        Dice(const Tile& t, int i, int j) {
            s=std::uint32_t(t.face*31+t.level)*0x9E3779B1u;
            for (const std::uint32_t v : {std::uint32_t(t.x)*std::uint32_t(kSide)+std::uint32_t(i),std::uint32_t(t.y)*std::uint32_t(kSide)+std::uint32_t(j)}) { s=(s^v)*0x85EBCA77u; s^=s>>13; }
        }
        double next() { s+=0x6D2B79F5u; std::uint32_t t=(s^(s>>15))*(s|1u); t^=t+(t^(t>>7))*(t|61u); return double(t^(t>>14))/4294967296.; }
    };
};
} // namespace genesis::planet
