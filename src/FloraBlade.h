#pragma once
// GENESIS flora, one blade: its outline, veins, colours and relief as functions of a place on it, and a small canvas that paints blades and
// stalks hung in space into a rectangle of the atlas. FloraLeaf.h builds leaves, sprigs, flowers and guests out of these.
#include "Flora.h"

namespace aiverse::genesis::flora::detail {
inline double frac(double x) { return x-std::floor(x); }
inline V bright(V c, double k) { return c*k; }
inline double most(V c) { return std::max({c.x,c.y,c.z}); }

/// What the outline says about a place: `f` is above 0 inside, with its slopes; a, b, w: along the axis of this lobe (0..1), across it, half its width there.
struct Spot { double f=-1, ft=0, fs=0, a=0, b=0, w=.1, long_=1; int lobe=0; };

/// An outline. Unit: the length of the blade; y runs 0..1 from its lowest point to its tip, s across. `root`: where the stalk holds it.
struct Form {
    static constexpr int kN=192, kFingers=13;
    enum Way { along, fingers, sector } way=along;
    Blade blade=Blade::oval; double wide=.5, root=0, deep=0, teeth=0, holes=0, torn=0, shear=.65, wave=0, bow=0; int lobes=0, ribs=8, tooth=30;
    double half[kN+1]{}, slot[kN+1]{};            // half the width at y; half the width of the gap between the back lobes
    int count=0; double finger[kN+1]{}; double dir[kFingers]{}, dx[kFingers]{}, dy[kFingers]{}, reach[kFingers]{}, squash=1, web=.3, fat=.2, open=1.2, core=1;

    static double outline(Blade b, double y, double& gap, double root) {
        gap=0; const double q=std::clamp((y-root)/std::max(1-root,.01),0.,1.), below=root>0 ? std::clamp(y/root,0.,1.) : 1;
        switch (b) {
            case Blade::lance: return .5*std::pow(std::max(0.,std::sin(kPi*std::pow(y,.72))),1.05);
            case Blade::oval: return .5*std::pow(std::max(0.,std::sin(kPi*std::pow(y,.86))),.72)*(1-.62*smooth(.70,.93,y));                       // a drip tip, as nearly all leaves of wet woods have
            case Blade::lobed: return .5*std::pow(std::max(0.,std::sin(kPi*std::pow(y,.95))),.6);
            case Blade::spoon: return std::max(.5*std::pow(std::max(0.,std::sin(kPi*std::pow(y,2.1))),.62),.05*(1-y));
            case Blade::heart: if (y<root) { gap=.24*(1-std::sqrt(1-(1-below)*(1-below))); return .25+.25*std::sqrt(1-std::pow(1-std::min(1.,below*.93),2.)); } return .5*std::sqrt(std::max(0.,1-std::pow(q,2.2)))*(1-.55*smooth(.62,.95,q));
            case Blade::arrow: if (y<root) { gap=.27*std::pow(1-below,.9); return .27+.23*std::sqrt(1-std::pow(1-std::min(1.,below*.97),2.3)); } return .5*std::pow(std::max(0.,1-std::pow(q,1.75)),.9)*(1-.35*smooth(.70,.96,q));
            case Blade::round: gap=y<root ? .05*std::pow(1-below,.6) : 0; return .5*std::sqrt(std::max(0.,1-(2*y-1)*(2*y-1)));
            case Blade::strap: return .5*(.62+.38*smooth(0,.25,y))*std::pow(std::max(0.,1-std::pow(std::max(0.,(y-.72)/.28),2.2)),.8);
            case Blade::ribbon: return .5*(.55+.45*smooth(0,.12,y))*(1-.45*y)*std::sqrt(std::max(0.,1-std::pow(y,14.)));
            case Blade::needle: return .5*std::min(1.,.4+y*20)*std::sqrt(std::max(0.,1-std::pow(y,7.)));
            case Blade::thread: return .5*(1-.6*y)*std::sqrt(std::max(0.,1-std::pow(y,20.)));
            case Blade::scale: return .5*(.72+.28*std::sin(kPi*std::min(1.,y*1.6)*.5))*(1-std::pow(y,2.1));
            default: return .5;
        }
    }
    static double narrow(Blade b, double w) { w=std::clamp(w,.004,2.5); switch (b) { case Blade::needle: return std::min(w,.09); case Blade::thread: return std::min(w,.022); case Blade::ribbon: return std::min(w,.16); case Blade::strap: return std::min(w,.3); default: return std::max(w,.03); } }

    Form()=default;
    Form(const Leaf& l, double wide_) : blade(l.blade), wide(narrow(l.blade,wide_)), deep(std::clamp(l.deep,0.,.96)), teeth(std::clamp(l.teeth,0.,1.)), holes(std::clamp(l.holes,0.,1.)), torn(l.veins==Veins::pinnate || l.veins==Veins::parallel ? std::clamp(l.torn,0.,1.) : 0), wave(std::clamp(l.wave,0.,1.5)), lobes(std::clamp(l.lobes,0,40)) {
        if (blade==Blade::heart) root=.17; else if (blade==Blade::arrow) root=.30; else if (blade==Blade::round) root=.40;
        if (blade==Blade::lobed && !lobes) lobes=5;
        if (blade==Blade::hand || blade==Blade::star) {
            way=fingers; count=std::clamp(lobes ? lobes : blade==Blade::hand ? 5 : 9,2,kFingers); const double A=blade==Blade::hand ? 1.95 : 2.72, step=2*A/std::max(1,count-1); double drop=0, side=.1;
            fat=std::clamp(blade==Blade::hand ? std::tan(std::min(step*.5,.62))*.62 : std::tan(std::min(step*.5,.5))*.55,.05,.42);
            for (int i=0;i<count;++i) { dir[i]=-A+step*i; const double k=std::fabs(dir[i])/A; reach[i]=1-(blade==Blade::hand ? .52 : .3)*k*k; dx[i]=std::sin(dir[i]); dy[i]=std::cos(dir[i]); drop=std::max(drop,-reach[i]*dy[i]+fat*.3); side=std::max(side,reach[i]*std::fabs(dx[i])); }
            for (int i=0;i<=kN;++i) { const double z=double(i)/kN; finger[i]=fat*(blade==Blade::hand ? std::pow(std::max(0.,std::sin(kPi*std::pow(z,.9))),.75)+.25*(1-z) : std::sin(kPi*std::pow(z,.95))+.12*(1-z)); }
            core=1/(1+drop); root=drop*core; squash=wide/(2*side*core); web=(1-deep)*(blade==Blade::hand ? .85 : .7);
        } else if (blade==Blade::fan) {
            way=sector; open=wide>1.35 ? 2.1 : wide>.9 ? 1.25 : .8; const double drop=open>kPi/2 ? -std::cos(open) : 0; core=1/(1+drop); root=drop*core; squash=wide/(2*(open>kPi/2 ? 1 : std::sin(open))*core); if (!lobes) lobes=2;
        }
        ribs=lobes ? lobes*(lobes<4 ? 2 : 1) : std::clamp(int(std::lround(3.6/wide)),5,34); tooth=std::clamp(int(26/std::sqrt(wide)),18,70);
        for (int i=0;i<=kN;++i) { double gap=0; half[i]=outline(blade,double(i)/kN,gap,root)*wide; slot[i]=gap*wide; }
        if (l.tip>0 && (blade==Blade::oval || blade==Blade::heart || blade==Blade::lobed || blade==Blade::spoon || blade==Blade::lance || blade==Blade::arrow)) for (int i=int(.66*kN);i<kN;++i) half[i]=mix(half[i],std::min(half[i],wide*.5*(.07*std::sqrt(1-double(i)/kN)*3+std::pow((1-double(i)/kN)/.34,1.7))),std::clamp(l.tip,0.,1.));      // rain runs off a drawn-out tip
    }
    double width() const { return wide; }
    /// The half width at y, without lobes.
    double at(double y, double* slope=nullptr, const double* t=nullptr) const { if (!t) t=half; const double q=std::clamp(y,0.,1.)*kN; const int i=std::min(int(q),kN-1); if (slope) *slope=(t[i+1]-t[i])*kN; return t[i]+(t[i+1]-t[i])*(q-i); }
    Spot along_(double y, double s, double luck) const {
        Spot p; if (blade==Blade::ribbon) s-=.02*std::sin(y*8+luck*6)*y; double sw; double w=at(y,&sw); const double e=std::fabs(s), sg=s<0 ? -1 : 1;
        if (wave>0) { const double k=.07*wave, a=y*(9+4*wave)*(1.6/std::max(wide,.25))*.6+luck*7+(s>0 ? 1.7 : 0); sw=sw*(1+k*std::sin(a)); w*=1+k*std::sin(a); }
        const double q=y-e*shear; p.a=y; p.b=s; double ds=0; const double w0=w;
        if (lobes) { const double x=q*lobes+(s>0 ? .35 : 0)+.12*std::sin(q*17+luck*6), k=2*frac(x)-1, up=std::sqrt(std::max(.03,1-std::pow(std::fabs(k),3.4))), cut=1-deep*(1-up)*smooth(0,.08,1-y); const double dk=-deep*k/up*2*lobes*w0; w=w0*cut; sw=sw*cut+dk; ds=-dk*shear; p.lobe=int(std::floor(x)); }
        if (teeth>0) { const double k=frac(q*tooth), amp=teeth*.05*std::min(1.,wide*1.6)*std::min(1.,w0/(wide*.2)); w+=amp*(k-.6); sw+=amp*tooth*.6; }
        p.w=std::max(w0,1e-4); p.f=w-e; p.ft=sw; p.fs=sg*(ds-1);
        if (y<0 && y<p.f) { p.f=y; p.ft=1; p.fs=0; } else if (y>1 && 1-y<p.f) { p.f=1-y; p.ft=-1; p.fs=0; }
        if (y<root) { double k; const double g=at(y,&k,slot); if (e-g<p.f) { p.f=e-g; p.ft=-k; p.fs=sg; } }
        return p;
    }
    Spot fingers_(double y, double s, double luck) const {
        const double x=s/squash/core, v=(y-root)/core, r=std::hypot(x,v), th=std::atan2(x,v), step=dir[1]-dir[0]; int k=std::clamp(int(std::lround((th-dir[0])/step)),0,count-1); Spot p;
        for (int n=0;n<2;++n) { const int i=n ? std::clamp(k+(th>dir[k] ? 1 : -1),0,count-1) : k; const double L=reach[i], a=(x*dx[i]+v*dy[i])/L, b=(x*dy[i]-v*dx[i])/L; if (n && i==k) break;
            double up; const double z=std::clamp(a,0.,1.), hw=at(z,&up,finger); double w=hw, dw=up;
            if (teeth>0) { const double t=frac((a-std::fabs(b)*.7)*9); w+=teeth*.05*(t-.6)*(1-z*z*.6); dw+=teeth*.4; }
            const double off=w-std::fabs(b); const bool past=(a>1 && 1-a<off) || (a<0 && a<off); const double f=(past ? (a>1 ? 1-a : a) : off)*L; if (f>p.f || !n) { const double fa=past ? (a>1 ? -1 : 1) : dw, fb=past ? 0 : b<0 ? 1 : -1; p.f=f; p.fs=(fa*dx[i]+fb*dy[i])/(squash*core); p.ft=(fa*dy[i]-fb*dx[i])/core; p.a=z; p.b=b*L*core; p.w=std::max(hw,1e-3)*L*core; p.long_=L*core; p.lobe=i; } }
        const double e=std::fabs(th), A=dir[count-1], reach_=web*(e<A ? 1-.45*(e/A)*(e/A) : std::max(0.,.55-(e-A)*1.6))*(1+.04*std::sin(luck*40)), f=reach_-r; if (f>p.f) { p.f=f; const double q=r>1e-6 ? 1/r : 0; p.fs=-x*q/(squash*core); p.ft=-v*q/core; }
        p.f*=1; return p;
    }
    Spot sector_(double y, double s, double luck) const {
        const double x=s/squash/core, v=(y-root)/core, r=std::max(std::hypot(x,v),1e-6), th=std::atan2(x,v), k=(th/open+1)*.5*lobes; Spot p; const double c=2*frac(k)-1, up=std::sqrt(std::max(.02,1-std::pow(std::fabs(c),lobes>6 ? 1.6 : 6.)));
        const double lean=1-(open>kPi/2 ? .28 : .05)*std::pow(std::fabs(th)/open,2.)-.03*std::sin(std::floor(k)*7+luck*9), R=lean*(1-deep*(1-up)); p.f=R-r; const double slope=-deep*c/up*lobes/open*.8*(c<0 ? 1 : 1); double fr=-1, ft=slope/r;
        const double e=(open-std::fabs(th))*r; if (e<p.f) { p.f=e; fr=0; ft=th<0 ? 1 : -1; }
        const double sn=x/r, cs=v/r; p.fs=(fr*sn+ft*cs)/(squash*core); p.ft=(fr*cs-ft*sn)/core; p.a=std::clamp(r,0.,1.); p.b=(frac(k)-.5)*2*open/lobes*r*core; p.w=std::max(open/lobes*r*core,1e-3); p.lobe=int(k); return p;
    }
    Spot spot(double y, double s, double luck) const { return way==along ? along_(y,s,luck) : way==fingers ? fingers_(y,s,luck) : sector_(y,s,luck); }
};

/// The colours and the stuff of a blade or a petal.
struct Look { V top{.05,.11,.03}, under{.09,.15,.06}, vein{.16,.22,.08}, young{.12,.17,.04}, mark{.3,.05,.12}; Veins veins=Veins::pinnate; Pattern pattern=Pattern::plain; double thick=.2, gloss=.45, shine=.5, glow=0, wear=1, fold=.25, wave=0; std::uint32_t seed=1; bool petal=false; };
inline Look lookOf(const Genome& g) { const Leaf& l=g.leaf; return {l.top,l.under,l.vein,l.young,l.mark,l.veins,l.pattern,std::clamp(l.thick,0.,1.),std::clamp(l.gloss,.06,1.),std::clamp(l.shine,0.,1.),std::clamp(l.glow,0.,1.),1,.25,std::clamp(l.wave,0.,1.5),std::uint32_t(g.seed*2654435761u),false}; }

/// A blade in space, in metres of the cell: x right, y up, z to the eye. `at` is where the stalk holds it; `bend` how far its tip has sunk.
struct Piece { const Form* form=nullptr; const Look* look=nullptr; V at, dir{0,1,0}, side{1,0,0}, bend; double long_=.1, age=0, shade=1, hue=0; std::uint32_t luck=1; double depth=0; };     // age: -1 just opened .. 0 .. 1 dying
struct Stalk { V a, b, c; double ra=.002, rb=.001; V colour{.1,.12,.05}; double shade=1, depth=0, rough=.6; };     // from a by b to c

struct Canvas {
    struct Pixel { float r=0, g=0, b=0, a=0, nx=0, ny=0, h=0, light=0, rough=0, shadow=1; std::int32_t who=-1; };
    int w, h; double sx, sy, ox, oy; std::vector<Pixel> px; int count=0; bool alone=false;           // painted from the front to the back: what is covered costs nothing
    Canvas(const Cell& c, int w_, int h_) : w(w_), h(h_), sx(w_/std::max(c.wide,1e-6)), sy(h_/std::max(c.tall,1e-6)), ox(c.holdU*w_), oy(c.holdV*h_), px(std::size_t(std::max(1,w_*h_))) {}
    Pixel& at(int x, int y) { return px[std::size_t(y*w+x)]; }
    static double line(double d, double wide, double pixel) { const double k=std::max(wide,.7*pixel); return std::clamp(1.2-d/k,0.,1.)*std::min(1.,wide/k*1.3); }

    /// Veins at a spot: their strength, that of the finest ones, and the height of the blade there, in lengths of the blade.
    struct Net { double main=0, side=0, fine=0, h=0, x=.5, wide=.05; int cell=0, gap=0; };         // x: 0 on a side vein, 1 half way to the next; wide: from one to the next; gap: which space between two
    static Net net(const Form& f, const Look& l, const Spot& p, double y, double s, double pixel, std::uint32_t luck) {
        Net n; const double e=std::fabs(p.b), c=std::min(1.,e/p.w), wide=f.way==Form::along ? f.wide : p.w*2+.05; const double thick=(.016+.022*std::min(wide,.6))*(f.way==Form::along ? 1 : .6);
        const double mid=thick*(1.05-.85*p.a)*(l.petal ? .4 : 1); n.main=line(e,mid,pixel); n.h=-.35*mid*std::exp(-e*e/(mid*mid*2.5));
        const auto between=[&](double x, double per, double fade) { const double d=std::fabs(frac(x)-.5); n.cell=int(std::floor(x)); n.gap=int(std::lround(x)); n.wide=per; n.x=d*2; n.side=std::max(n.side,line(d*per,mid*.42*(1-.7*c)*fade,pixel)); if (per>2.5*pixel) n.h+=(.055+.03*l.thick)*per*(1-(1-2*d)*(1-2*d))*(1-c*c*c); };
        switch (l.veins) {
            case Veins::parallel: { const double lines=std::clamp(p.w/std::max(.006,2.2*pixel),2.,24.), x=c*lines; const double d=std::fabs(frac(x)-.5); n.side=line(d*p.w/lines,.0016,pixel)*.7; n.x=d*2; n.cell=int(x)+(p.b<0 ? 64 : 0); n.h+=.10*p.w/lines*std::cos(2*kPi*x); break; }
            case Veins::radial: if (f.way==Form::along) { const double v=y-f.root, r=std::hypot(s,v), th=std::atan2(s,v), k=std::max(4.,double(f.ribs/2))/kPi; double x=th*k+.5; between(x,r/k*1.,1.3-.6*std::min(1.,r*1.2)); n.main*=.7; const double u=std::fabs(frac(x)-.5)*2; if (pixel<.012) { const double z=r*(9+2*wide)-(1-u)*1.5; n.fine=line(std::fabs(frac(z)-.5)/10,.0022*(1-.4*u),pixel)*.6*smooth(.05,.14,r); if (pixel<.006) n.h+=.0028*(1-(1-2*std::fabs(frac(z)-.5))*(1-2*std::fabs(frac(z)-.5))); } break; } [[fallthrough]];
            case Veins::pinnate: case Veins::net: {
                double q=p.a-e/std::max(p.long_,.05)*f.shear*(1+.25*c), per=.83; const double ribs=f.way==Form::along ? f.ribs : 7; if (f.root>0 && f.way==Form::along) { const double v=y-f.root, r=std::hypot(e,v); per=std::min(.83,r*ribs/2.4); if (q<f.root) q=f.root-std::max(0.,std::atan2(e,v)-.99)*2.4/ribs; } const double x=q*ribs+(f.way==Form::along && p.b>0 ? .35 : 0)+(f.lobes && f.way==Form::along ? .12*std::sin(q*17+part(luck)*6) : 0); between(x,per*p.long_/ribs,1);
                if (pixel<.010 && f.wide>.12) { const double u=frac(x); if (l.veins==Veins::net) { const float gx=float(y*46), gy=float(s*46); const int i=int(std::floor(gx)), j=int(std::floor(gy)); float a=9, b=9; for (int v=-1;v<2;++v) for (int o=-1;o<2;++o) { const auto k=hash(i+o,j+v,luck); const float ex=float(i+o)+part(k)-gx, ey=float(j+v)+part(k*7u)-gy, d=ex*ex+ey*ey; if (d<a) { b=a; a=d; } else b=std::min(b,d); } n.fine=std::clamp(1.1-(std::sqrt(b)-std::sqrt(a))*46*.02/std::max(.0022,pixel*.8)*.5,0.,1.); n.h+=.004*(1-n.fine); }
                    else n.fine=line(std::fabs(frac(e*ribs*2.7/std::max(p.long_,.05)+u*.8+.2*std::sin(u*9+n.cell*3.))-.5)/(ribs*2.7),.0016,pixel)*.55; }
                break; }
            case Veins::forked: { const double r=std::max(.02,f.way==Form::along ? c*p.w*2+.05 : p.a), th=f.way==Form::along ? (p.a-e*f.shear)*f.ribs*2 : (p.lobe+.5+p.b/p.w*.5)*3.; const double o=std::floor(std::log2(1+r*5)), k=std::exp2(o), x=th*k, per=f.way==Form::along ? 1/(f.ribs*2*k) : p.w*2/(3*k); const double d=std::fabs(frac(x)-.5); n.side=line(d*per,.0026,pixel)*.8; n.x=d*2; n.cell=int(x); n.h+=.035*per*std::cos(2*kPi*x); if (f.way==Form::sector) n.main*=.3; break; }
        }
        n.side*=1-.75*l.thick; n.fine*=1-l.thick; n.h*=1-.6*l.thick;       // flesh hides them
        if (f.way==Form::sector && f.lobes>5) n.h+=.55*p.w*(1-c);           // pleats, as a fan palm folds
        return n;
    }

    void paint(const Piece& q) {
        const Form& f=*q.form; const Look& l=*q.look; const double L=q.long_; double ax=q.dir.x*L*sx, ay=-q.dir.y*L*sy, bx=q.side.x*L*sx, by=-q.side.y*L*sy;
        const double full=L*(sx+sy)*.5; double la=std::hypot(ax,ay); if (la<.22*full) { if (la<1e-6*full) { ax=0; ay=-1; la=1; } const double k=.22*full/la; ax*=k; ay*=k; la=.22*full; }
        double det=ax*by-ay*bx; const double broad=f.way==Form::along ? f.wide : std::max(f.wide,.2), least=std::max(1.25,.10*f.wide*.5*full); if (std::fabs(det)/la*broad*.5<least) { const double k=least/(broad*.5)/la*(det<0 ? -1 : 1); bx=-ay*k; by=ax*k; det=ax*by-ay*bx; }
        if (!(std::fabs(det)>1e-12)) return;
        const double Bx=q.bend.x*sx, By=-q.bend.y*sy; const bool bent=std::hypot(Bx,By)>.4; const double X=ox+q.at.x*sx, Y=oy-q.at.y*sy, luck=part(hash(int(q.luck),3,l.seed)), pixel=1/std::max(la,1.);
        double lo[2]={1e9,1e9}, hi[2]={-1e9,-1e9}; const double hw=f.wide*.62+.03; for (int k=0;k<8;++k) { const double t=(k&1 ? 1-f.root : -f.root), s=(k&2 ? hw : -hw), z=k&4 ? 1 : 0; const double e[2]={X+t*ax+s*bx+z*Bx,Y+t*ay+s*by+z*By}; for (int o=0;o<2;++o) { lo[o]=std::min(lo[o],e[o]); hi[o]=std::max(hi[o],e[o]); } }
        const auto where=[&](double x, double y, double& t, double& s) { double ex=x-X, ey=y-Y; t=(ex*by-ey*bx)/det; if (bent) for (int k=0;k<3;++k) { const double z=std::clamp(t,0.,1.2), u=z*z; t=((ex-Bx*u)*by-(ey-By*u)*bx)/det; } const double z=bent ? std::clamp(t,0.,1.2) : 0; ex-=Bx*z*z; ey-=By*z*z; s=(ey*ax-ex*ay)/det; };
        // The part of a row where the blade can be: most of the box round a slanting leaf is empty.
        const double sB=bent ? (By*ax-Bx*ay)/det : 0, tB=bent ? (Bx*by-By*bx)/det : 0; const auto span=[&](double y, double shift, double more, int& from, int& to) {
            double a=from+.5-shift, b=to+.5-shift; const auto cut=[&](double k, double c, double l0, double l1) { if (std::fabs(k)<1e-12) { if (c<l0 || c>l1) b=a-9; return; } double u=(l0-c)/k, v=(l1-c)/k; if (u>v) std::swap(u,v); a=std::max(a,u); b=std::min(b,v); };
            cut(by/det,(-X*by-(y-Y)*bx)/det,-f.root-.06-more+std::min(0.,tB*1.44),1-f.root+.06+more+std::max(0.,tB*1.44)); cut(-ay/det,((y-Y)*ax+X*ay)/det,-hw-more+std::min(0.,sB*1.44),hw+more+std::max(0.,sB*1.44)); if (b<a) { to=from-1; return; } from=std::max(from,int(a+shift-1)); to=std::min(to,int(b+shift+1)); };
        const int me=count++;
        V n=unit(cross(q.side,q.dir)); const bool below=n.z<0; const double flip=below ? -1 : 1, age=std::max(0.,q.age), fresh=std::max(0.,-q.age);
        const double cx=1+q.hue*.16, cz=1-q.hue*.10; V base=below ? l.under : l.top; base=mix(base,l.young,fresh*(l.petal ? 0 : .9)); if (!l.petal) { const V pale{base.y*1.25+.015,base.y*1.12+.015,base.z*.6}, dry{.135,.088,.040}; base=mix(base,mix(pale,dry,smooth(.45,.75,age)),std::min(1.,age*1.3)); } base={base.x*cx,base.y,base.z*cz};
        const V brown{.075,.045,.02}; V living=l.vein; { const double m=most(living); if (m>1e-4) living=living*(.85/m); } const double strong=l.petal ? .35 : below ? .75 : .55;
        const float z0=float(part(q.luck*77u)*40), scale=float(std::max(L,.05)>.6 ? 9 : 5);
        for (int j=std::max(0,int(lo[1])-1);j<=std::min(h-1,int(hi[1])+1);++j) { int i0=std::max(0,int(lo[0])-1), i1=std::min(w-1,int(hi[0])+1); span(j+.5,0,0,i0,i1); for (int i=i0;i<=i1;++i) { Pixel& o=at(i,j); if (o.a>.996f) continue;
            double t, s; where(i+.5,j+.5,t,s); const double y=t+f.root; if (y<-.06 || y>1.06 || std::fabs(s)>hw) continue; Spot p=f.spot(y,s,luck);
            const double gx=(p.ft*by-p.fs*ay)/det, gy=(-p.ft*bx+p.fs*ax)/det, slope=std::max(std::hypot(gx,gy),1e-9); double cover=std::clamp(.5+p.f/slope,0.,1.); if (cover<=0) continue;
            Net v=net(f,l,p,y,s,pixel,l.seed); const double c=std::min(1.,std::fabs(p.b)/p.w), edge=p.f/std::max(1.,std::hypot(p.ft,p.fs));
            if (f.holes>0 && !l.petal) {         // windows between the ribs, and small bites
                const auto k=hash(v.cell,p.b<0 ? 1 : 2,q.luck); const double at_=.34+.16*part(k*5u), sz=f.holes*(.5+.8*part(k)), ex=(c-at_)/(.30*sz+.02), ey=(1-v.x)/(.75*std::min(1.,sz+.25)); double hole=std::sqrt(ex*ex+ey*ey)-1; hole=part(k*3u)<.25+f.holes && f.ribs>0 ? hole*.10*f.wide : 1; hole=std::max(hole,double(.03-p.a)); if (hole<.06) { cover=std::min(cover,std::clamp(.5+hole/pixel*.9,0.,1.)); if (cover<=0) continue; } }
            if (f.torn>0 && f.way==Form::along && !l.petal && v.wide>4*pixel) {      // split between two ribs, from the margin inwards
                const auto k=hash(v.gap,p.b<0 ? 5 : 6,q.luck); const double from=mix(1.02,.12+.5*part(k*7u),f.torn), open=(c-from)/(1.05-from); if (part(k)<.25+.65*f.torn && open>0) { const double slit=(1-v.x)*.5*v.wide-(.0025+(.02+.05*part(k*11u))*f.torn*open*std::min(1.,v.wide*12)); cover=std::min(cover,std::clamp(.5+slit/pixel,0.,1.)); if (cover<=0) continue; } }
            const float soft=noise(float(y)*scale+z0,float(s)*scale+z0,l.seed), grain=pixel<.03 ? noise(float(y)*70+z0,float(s)*70,l.seed+1) : 0.f; V col=base*(1+.16*soft+.07*grain); if (!l.petal) col=mix(col,l.young*(1+.2*soft),.10*(1-c)*(1-age));
            double m=0; switch (l.pattern) {
                case Pattern::plain: break;
                case Pattern::veined: m=std::max({v.main,smooth(.80,.97,1-v.x)*(1-.45*c)*.92,smooth(.050,.012,std::fabs(p.b)/std::max(f.wide,.3))*(1-.8*p.a),v.fine*.35}); break;
                case Pattern::margined: m=smooth(.02,.05,.17*f.wide*(1+.9*noise(float(y)*7+z0,s>0 ? 3.f : 9.f,l.seed+5))-edge+.02*grain); break;
                case Pattern::spotted: { const double k=std::min(26.,9/std::sqrt(f.wide)); const double gx_=y*k, gy_=s*k; const int a=int(std::floor(gx_)), b=int(std::floor(gy_)); for (int e=0;e<4;++e) { const int ii=a+(e&1)-(frac(gx_)<.5), jj=b+(e>>1)-(frac(gy_)<.5); const auto o=hash(ii,jj,q.luck); if (part(o)<.35) continue; const double ex=ii+.5+.5*(part(o*3u)-.5)-gx_, ey=jj+.5+.5*(part(o*7u)-.5)-gy_, r=.12+.3*part(o*11u); m=std::max(m,smooth(r,r*.7,std::hypot(ex,ey)+.06*grain)); } break; }
                case Pattern::striped: m=l.veins==Veins::parallel ? smooth(-.1,.25,std::sin(c*7+(p.b<0 ? .6 : 0)+.6*soft)) : smooth(.30,.55,v.x+.12*soft)*smooth(1.,.82,c)*smooth(0.,.14,c); break;
                case Pattern::halved: m=smooth(-.02,.02,(part(q.luck*13u)<.5 ? s : -s)/f.wide+.09*noise(float(y)*3+z0,1.f,l.seed+9)*2+.05*soft); m=std::max(m,smooth(.45,.5,double(noise(float(s)*22+z0,float(y)*1.5f,l.seed+3)))*.8); break;
                case Pattern::flushed: m=l.petal ? smooth(.62,.02,p.a+.1*soft) : std::clamp(smooth(.75,.05,p.a+.15*soft+.25*c),0.,1.); break; }
            if (m>0) col=mix(col,below ? mix(l.mark,l.under,.45) : l.mark*(1+.12*soft+.06*grain),std::min(1.,m)*(below ? .6 : .94));
            const double ribs=std::clamp(std::max({v.main,v.side*.75,v.fine*.38}),0.,1.); col=mix(col,mix(l.vein,col,.25)*(1-.3*age),ribs*strong*(l.pattern==Pattern::veined ? .25 : 1));
            if (!l.petal && l.wear>0) {         // rims, spots and dead tips, as every leaf outdoors has
                const double rim=smooth(.012,.0,edge)*.35; col=mix(col,mix(l.vein,brown,.35),rim); const double blot=smooth(.70-.40*age,.84-.33*age,double(noise(float(y)*11+z0*3,float(s)*11,q.luck|1u))+.18*grain)*l.wear*(age>0 || part(q.luck*5u)<.4 ? .75 : 0); col=mix(col,brown*(1+.5*grain),blot);
                if (age>.25) { const double dead=smooth(.05,-.05,edge-(age-.2)*.10*(1.2+soft)*std::max(.4,y*1.5))+smooth(1.12-.32*age,1.2-.32*age,y+.05*soft); col=mix(col,brown*(1.25+.4*grain),std::min(1.,dead)*.9); m=std::max(m,std::min(1.,dead)); } }
            if (l.glow>0) { const double k=l.glow*std::clamp(std::max({v.main,v.side*.9,v.fine*.5,l.pattern==Pattern::spotted ? m : 0.}),0.,1.); col=mix(col,living,std::min(1.,k*1.1)); }
            const double shade=q.shade*(.80+.20*smooth(0,.35,p.a)); col=col*shade;
            // The way it faces: hung as it is, folded along the midrib, sunk to the tip, waving at the margin, round where it is flesh.
            const double sg=p.b<0 ? -1 : 1, round_=l.thick*.9*c*c*c, fold=l.fold*(1-smooth(.0,.04,.02-c*.04))*(1-.5*l.thick); V face=n; const double sink=len(q.bend)/std::max(L,1e-6); face=face+q.dir*(sink*1.1*(p.a-.35))+q.side*(sg*(round_-fold*.6))+(q.dir*std::cos(y*17+luck*7)*.5+q.side*(sg*.5))*(l.wave*.45*c*c*std::sin(y*(9+4*l.wave)*1.6+luck*7+(s>0 ? 1.7 : 0))); face=unit(face)*flip; if (l.petal) { face.x*=.5; face.y*=.5; }
            const float C=float(cover)*(1-o.a), S=C*o.shadow; o.r+=float(std::max(0.,col.x))*S; o.g+=float(std::max(0.,col.y))*S; o.b+=float(std::max(0.,col.z))*S; o.a+=C;
            const double light=l.shine*(1-.55*l.thick)*(1-.6*ribs)*(1-.35*age)*(l.pattern!=Pattern::plain && m>0 ? 1-.15*m : 1), rough=std::clamp(l.gloss+(below ? .22 : 0)+.10*soft+.05*grain+.12*ribs+.3*age*m,.08,1.); o.light+=float(light)*C; o.rough+=float(rough)*C; if (cover>=.5 && o.who<0) { o.nx=float(face.x); o.ny=float(face.y); o.h=float(v.h*la*flip); o.who=me; }
        } }
        if (full>22 && full*f.wide>3 && !alone) {           // what lies under it, and comes later, gets its soft shadow
            const double r=.07, off=.05*full; const int x0=std::max(0,int(lo[0]-r*full)), x1=std::min(w-1,int(hi[0]+r*full)), y0=std::max(0,int(lo[1]-r*full+off)), y1=std::min(h-1,int(hi[1]+r*full+off));
            for (int j=y0;j<=y1;++j) { int i0=x0, i1=x1; span(j+.5-off,off*.35,r,i0,i1); for (int i=i0;i<=i1;++i) { Pixel& o=at(i,j); if (o.a>.996f) continue; double t, s; where(i+.5-off*.35,j+.5-off,t,s); t+=f.root; if (t<-r || t>1+r || std::fabs(s)>hw+r) continue; const Spot p=f.spot(t,s,luck); const double sl=std::max(1.,std::hypot(p.ft,p.fs)), k=1-.42*smooth(-r,r*.8,p.f/sl); o.shadow*=float(k); } } }
    }
    void paint(const Stalk& q) {
        const int me=count++; constexpr int n=9; double X[n+1], Y[n+1], R[n+1]; for (int i=0;i<=n;++i) { const double t=double(i)/n; const V p=q.a*((1-t)*(1-t))+q.b*(2*t*(1-t))+q.c*(t*t); X[i]=ox+p.x*sx; Y[i]=oy-p.y*sy; R[i]=std::max(.75,mix(q.ra,q.rb,t)*(sx+sy)*.5); }
        for (int k=0;k<n;++k) { const double ex=X[k+1]-X[k], ey=Y[k+1]-Y[k], l2=std::max(ex*ex+ey*ey,1e-9), l1=std::sqrt(l2), r=std::max(R[k],R[k+1])+1;
            for (int j=std::max(0,int(std::min(Y[k],Y[k+1])-r));j<=std::min(h-1,int(std::max(Y[k],Y[k+1])+r));++j) for (int i=std::max(0,int(std::min(X[k],X[k+1])-r));i<=std::min(w-1,int(std::max(X[k],X[k+1])+r));++i) {
                const double x=i+.5-X[k], y=j+.5-Y[k], t=std::clamp((x*ex+y*ey)/l2,0.,1.), dx=x-ex*t, dy=y-ey*t, d=std::hypot(dx,dy), rr=mix(R[k],R[k+1],t), cover=std::clamp(rr+.5-d,0.,1.); if (cover<=0) continue; const double side=(dx*-ey+dy*ex)/l1/rr, len_=(k+t)*l1;
                const double g=1+.18*noise(float(len_*.12),float(side*2+7),std::uint32_t(me))+.10*noise(float(len_*.7),float(side*3),7); Pixel& o=at(i,j); if (o.a>.996f) continue; const V c=q.colour*(q.shade*g*o.shadow); const float C=float(cover)*(1-o.a); o.r+=float(c.x)*C; o.g+=float(c.y)*C; o.b+=float(c.z)*C; o.a+=C; o.light+=.12f*C; o.rough+=float(q.rough)*C; if (cover>=.5 && o.who<0) { const double z=std::clamp(side,-1.,1.)*.75; o.nx=float(-ey/l1*z); o.ny=float(-ex/l1*z); o.h=0; o.who=me; } } }
    }
    /// Into the pictures, with colour drawn on under the edges.
    void hand(Skin& out, int x0, int y0) {
        struct Tile { int w, h; std::vector<std::array<float,8>> v; }; std::vector<Tile> stack; stack.push_back({w,h,std::vector<std::array<float,8>>(px.size())});
        for (int j=0;j<h;++j) for (int i=0;i<w;++i) { const Pixel& p=at(i,j); auto& t=stack[0].v[std::size_t(j*w+i)]; if (p.a<=.003f) { t.fill(0); continue; } double nx=p.nx, ny=p.ny; const auto high=[&](int x, int y) { if (x<0||y<0||x>=w||y>=h) return p.h; const Pixel& o=at(x,y); return o.who==p.who ? o.h : p.h; };
            const double gx=std::clamp(double(high(i+1,j)-high(i-1,j))*.5,-.9,.9), gy=std::clamp(double(high(i,j+1)-high(i,j-1))*.5,-.9,.9); nx-=gx; ny+=gy; const double k=std::hypot(nx,ny); if (k>.86) { nx*=.86/k; ny*=.86/k; }
            const float a=std::min(1.f,p.a), q=1/p.a*a; t={p.r*q,p.g*q,p.b*q,float(nx)*a,float(ny)*a,p.light*q,p.rough*q,a}; }
        while (stack.back().w>1 || stack.back().h>1) { const Tile& s=stack.back(); Tile d{(s.w+1)/2,(s.h+1)/2,{}}; d.v.resize(std::size_t(d.w*d.h)); for (int j=0;j<d.h;++j) for (int i=0;i<d.w;++i) { auto& o=d.v[std::size_t(j*d.w+i)]; o.fill(0); for (int k=0;k<4;++k) { const int x=i*2+(k&1), y=j*2+(k>>1); if (x<s.w && y<s.h) for (int e=0;e<8;++e) o[std::size_t(e)]+=s.v[std::size_t(y*s.w+x)][std::size_t(e)]; } const float a=o[7]; if (a>1) for (auto& e:o) e/=a; } stack.push_back(std::move(d)); }
        for (std::size_t l=stack.size()-1;l-->0;) { Tile& s=stack[l]; const Tile& d=stack[l+1]; for (int j=0;j<s.h;++j) for (int i=0;i<s.w;++i) { auto& o=s.v[std::size_t(j*s.w+i)]; if (o[7]>=1) continue; const auto& u=d.v[std::size_t(j/2*d.w+i/2)]; const float a=1-o[7], k=u[7]>0 ? a/u[7] : 0; for (int e=0;e<7;++e) o[std::size_t(e)]+=u[std::size_t(e)]*k; o[7]=u[7]>0 ? 1.f : o[7]; } }
        static const std::array<std::uint8_t,4096> tone=[] { std::array<std::uint8_t,4096> t{}; for (int i=0;i<4096;++i) { const double q=i/4095.; t[std::size_t(i)]=srgb(q*q); } return t; }();
        for (int j=0;j<h;++j) for (int i=0;i<w;++i) { const auto& t=stack[0].v[std::size_t(j*w+i)]; auto* c=out.colour.at(x0+i,y0+j); auto* r=out.relief.at(x0+i,y0+j); const float k=t[7]>0 ? 1/t[7] : 0; for (int e=0;e<3;++e) c[e]=tone[std::size_t(std::lround(std::sqrt(std::clamp(t[std::size_t(e)]*k,0.f,1.f))*4095))]; c[3]=std::uint8_t(std::lround(std::min(1.f,at(i,j).a)*255));
            const auto b=[](float q) { return std::uint8_t(std::clamp(int(std::lround(128+q*127)),1,255)); }; r[0]=b(t[3]*k); r[1]=b(t[4]*k); r[2]=std::uint8_t(std::lround(std::clamp(t[5]*k,0.f,1.f)*255)); r[3]=std::uint8_t(std::lround(std::clamp(t[6]*k,.05f,1.f)*255)); }
    }
};
} // namespace aiverse::genesis::flora::detail
