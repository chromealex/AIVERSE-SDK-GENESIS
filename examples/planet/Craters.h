#pragma once
// Craters of the ground of planets, moons and small bodies (Ground.h, Rock.h).
#include "Noise.h"

namespace genesis::planet {

struct Craters : Lattice {
    double terraced=18000;                           // metres; wider craters have terraces, a flat floor and a peak
    bool airless=false;                              // rays stay
    bool rocky=false;                                // no finer survey lies over them: chutes of their own

    template<class F> static GENESIS_LANES F softMin(const F& a,const F& b,const F& k) { const F m=most(k-planet::size(a-b),F(0))/k; return least(a,b)-m*m*k*F(.25); }

    // Craters of one size, 0.2 to 0.4 of a cell across; there are four times more of half the size, as on the Moon. Each has
    // its own age: a fresh one is deep, with a sharp uneven rim, streaked walls, hummocky ejecta and rays; an old one is worn
    // down to a shallow dish. Past `terraced` metres walls slump into terraces round a flat floor with a central peak.
    template<class F> struct Crater { F height, tone, laid, wall; };        // wall: bare rock and rubble of the way down
    template<class F> Crater<F> craters(const std::array<std::uint32_t,3>& from,const Three<F>& at,const Three<F>& n,std::uint32_t s,const F& keep,double l,double step) const {
        const F half(.5), zero(0), unit(1);
        const Three<F> f{at.x-half,at.y-half,at.z-half}, fl{whole(f.x),whole(f.y),whole(f.z)}, w=f-fl;
        const Bits x=cells(fl.x)+Bits(from[0]), y=cells(fl.y)+Bits(from[1]), z=cells(fl.z)+Bits(from[2]);
        Crater<F> sum{zero,zero,zero,zero};
        const auto up=[](const Three<F>& a,double k,const Three<F>& b) { const F q(k); return Three<F>{a.x*q+b.x,a.y*q+b.y,a.z*q+b.z}; };
        for (unsigned k=0;k<8;++k) {
            const Bits X=x+Bits(k&1), Y=y+Bits((k>>1)&1), Z=z+Bits(k>>2), q=hash(X,Y,Z,s);
            const F a=one<F>(q);
            if (!any(a<keep)) continue;
            const Three<F> r=three<F>(q);
            const F e7(.7);
            Three<F> c{w.x-F(double(k&1))-(r.x-half)*e7,w.y-F(double((k>>1)&1))-(r.y-half)*e7,w.z-F(double(k>>2))-(r.z-half)*e7};
            const F off=dot(c,n);
            c=c-n*off;
            const F d2=dot(c,c), aside=planet::size(off);
            const F by=pick(a<keep,pick(aside<F(.36),pick(d2<F(.54*.54),unit,zero),zero),zero);
            if (!any(by>zero)) continue;             // most cells hold nothing for these eight places
            const F d=root(d2);
            const Three<F> e=three<F>(hash(X,Y,Z,s+101u));
            const F rad=F(.2)/root(unit+F(3)*e.x), px=rad*F(l/step);
            const F seen=by*smooth(.45,1.3,px)*smooth(.36,.27,aside)*smooth(zero,F(.08)*keep+F(.004),keep-a);
            if (!any(seen>zero)) continue;
            const Three<F> sd{a*F(61.7),e.z*F(43),e.x*F(37)};
            const F age=l>1000 ? power(e.y,.8) : root(e.y), big=F(2*l/terraced)*rad, cx=smooth(.6,1.7,big), f1=smooth(1.5,4,px), f2=smooth(5,12,px);
            const bool near=any(f1>zero), close=any(f2>zero);
            const Three<F> v=c*(unit/most(d,F(1e-5))), p=c*(unit/rad);
            F t=d/rad;
            const auto flat=e.z<F(.10);
            if (any(flat)) {                         // a flat hit leaves an oval
                Three<F> ax=cross(n,Three<F>{r.x-F(.499),r.y-F(.499),r.z-F(.499)});
                ax=ax*(unit/root(dot(ax,ax)));
                const Three<F> o=p+ax*(dot(p,ax)*F(.35));
                t=pick(flat,root(dot(o,o)),t);
            }
            const F reach=smooth(3.6,2.6,t);         // far out the ground is only a little raised, and round
            if (any(reach>zero)) t*=unit+reach*(F(.10)*bump(up(v,1.15,sd),3)+(near ? F(.05)*bump(up(v,2.7,sd),4)*f1 : zero));   // no rim is a circle
            const F edge=smooth(.25,.9,t)*smooth(2.4,1.2,t);
            if (near && any(edge>zero)) t+=edge*(mix(F(.045),F(.11),cx)*bump(up(p,2.3,sd),5)*f1+(close ? F(.025)*bump(up(p,6.1,sd),6)*f2 : zero));
            const F worn=age*age*(F(3)-F(2)*age), low=power(most(big,unit),-.7), dep=F(.33)*low*mix(unit,F(.20),worn), rim=F(.075)*low*mix(unit,F(.30),worn);
            const F tf=mix(mix(F(.16),F(.40),worn),F(.64),cx);
            F tw=t;
            const F walls=smooth(1.2,1.0,t);
            const bool inside=any(walls>zero);
            if (inside && any(cx>zero)) {            // terraces
                const F u=clamp01((t-tf)/(unit-tf)), y0=u*F(2.6)+F(1.7)*bump(up(p,1.6,sd),7)+F(.5)*bump(up(p,4.1,sd),17);
                F co, si;
                turn(y0,co,si);
                const F st=u-si*F(.050)*clamp(F(.75)+F(1.3)*bump(up(p,2.1,sd),18),F(.1),unit)*cx*(unit-worn)*u*(unit-u)*F(4)*f1;
                tw=pick((t>tf),pick(t<unit,tf+(unit-tf)*st,t),t);
            }
            F in=rim-(rim+dep)*(unit-power(tw,1.7))/(unit-power(tf,1.7)), bed=-dep;
            F out=rim*power(most(t,F(.7)),-3.1)*smooth(.54,.34,d);
            if (near && inside) {                    // chutes run down the walls, the floor is hummocky, a peak of raised rock
                const F wall=smooth(tf,mix(tf,unit,half),t)*smooth(1.08,.92,t);
                F rough=F(.030)*bump(up(p,3.7,sd),8);
                if (close) rough+=((unit-worn)*F(.022)*bump(v*F(11)+up(p,1.6,sd),9)*most(bump(up(p,1.7,sd),16)+F(.25),zero)+F(.010)*bump(up(p,9,sd),15))*f2;
                if (rocky) {                         // the wide ones part into narrower ones; none narrower than the nodes of a tile can carry, smaller sizes are rubble there
                    double wide=11, tall=.022;
                    for (unsigned q=0;q<2;++q) {
                        wide*=2.3; tall*=.52;
                        const F f=smooth(wide*.55,wide*1.1,px); if (!any(f>zero)) break;
                        rough+=(unit-worn)*F(tall)*bump(v*F(wide)+up(p,wide*.22,sd),19+q)*f;
                    }
                    sum.wall=most(sum.wall,walls*smooth(tf-F(.12),tf+F(.08),t)*(unit-worn)*seen*f1);
                }
                in+=walls*wall*(unit-e7*worn)*f1*low*rough;
                bed+=walls*dep*F(.14)*bump(up(p,3.4,sd),10)*f1;
                if (any(cx>zero)) bed+=cx*mix(unit,F(.4),worn)*dep*F(.62)*exp2(t*t*F(-43.28))*(unit+F(1.1)*bump(up(p,5,sd),11)*f1);
            }
            const F beyond=smooth(.85,1.15,t)*reach;
            if (near && any(beyond>zero)) {
                F ej=bump(v*F(4.3)+n*(t*F(.8))+sd,12);
                if (close) ej+=e7*bump(up(p,5.3,sd),13)*f2;
                out+=rim*(unit-e7*worn)*F(.55)*ej*beyond*power(most(t,unit),-2.2)*smooth(.54,.34,d)*f1;
            }
            const F bowl=softMin(-softMin(-in,-bed,(F(.05)+F(.10)*worn)*low),out,mix(F(.02),F(.16),worn)*low+F(.12)/most(px,unit));
            const F within=smooth(1.06,.80,t), young=smooth(.38,.08,age);
            F ray(0);
            if (airless && any(young>zero)) ray=young*smooth(.54,.20,d)*(F(.30)*smooth(1.9,.8,t)+F(.55)*most(bump(up(v,3.7,sd),14)+F(.12),zero)*smooth(.7,1.2,t));
            sum.height=sum.height*(unit-within*seen*F(.8))+bowl*rad*seen;
            sum.tone+=(ray-F(.42)*within*dep*(unit-t*t*F(.6)))*seen;
            sum.laid=most(sum.laid,young*smooth(2.2,1.1,t)*seen);
        }
        return sum;
    }
};
} // namespace genesis::planet
