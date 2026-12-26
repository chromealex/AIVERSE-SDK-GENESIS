#pragma once
// GENESIS, the stout ones who sip on the wing: a trunk that grows out of the face, an open mouth with tusks, heavy lids, folds and bristles, a round belly
// over webbed feet, and wings only as long as the air of the planet asks for. Why a planet raises them, and how much of each: burly() in Upright.h.
//
// No one of them is drawn: every measure below is a number of Stand, and all of those come from the planet and from the few who began a people.
// The skin is one function of place over the head, the trunk, the lips and the limbs, so that a fold goes on from one sheet to the next. Its heights are metres.
// Included by Creature.h after Hominid.h and before UprightBody.h. Lengths of the head are shares of its height, as there.

namespace aiverse::genesis::creature::hominid {

/// The line along which the trunk grows, 0 in the face to 1 at the tip, and how thick it is there.
inline V trunkAt(const Stand& u, double t) {
    const double L=u.trunk, a=1-t; const V A{0,u.eye.y-.035,.165}, B=A+V{0,-.050,.300}, C=A+V{0,-.09-.38*L,.33+.20*L}, D=A+V{0,-.11-.62*L,.29+.13*L+.34*L*u.bend}; return A*(a*a*a)+B*(3*a*a*t)+C*(3*a*t*t)+D*(t*t*t);
}
inline double trunkWide(const Stand& u, double t) { return mix(.142,.066,std::pow(t,.75))*u.broad*(1+.42*u.flare*smooth(.78,.98,t)); }

/// The mouth: how high its middle line lies, and how far it stands open above and below that.
inline double mouthLine(const Stand& u, double x) { return u.low+u.smile*x*x; }
inline double agape(const Stand& u, double x) { const double k=std::clamp(1-x*x/(u.mouth*u.mouth),0.,1.); return u.gape*std::sqrt(k)*(1+.45*u.sneer*x/u.mouth); }

/// The head of one that sips. open: with the hollow of the mouth; bare: without the root of the trunk.
inline double sipper(const Stand& u, V p, bool open=true, bool bare=false) {
    const double x=std::fabs(p.x), W=u.face, B=u.ball, J=u.jaw; const V q{x,p.y,p.z}, e=u.eye;
    double d=egg(p,{0,.105+.03*u.dome,-.075-.05*u.back},{.325*mix(1,W,.5),.330+.045*u.dome,.365+.07*u.back});                                              // a low broad skull
    d=melt(d,egg(p,{0,-.090,-.110},{.285*W,.330,.300}),.14); d=melt(d,egg(p,{0,-.110,.075},{.285*W,.320,.290}),.13);
    d=melt(d,egg(p,{0,u.low+.010,.170},{(u.mouth+.060),.150,.235}),.11);                                                                          // what carries the mouth
    d=melt(d,rod(q,{.215*W,-.190,-.010},{.090*J,-.350,.235},.095*J,.075*J),.10); d=melt(d,egg(p,{0,-.370,.235+.03*u.chin},{.125*J,.062,.098}),.08);           // the jaw and its chin
    d=melt(d,egg(q,{.235*W,-.225,.075},V{.085,.135,.120}*(.75+.5*u.jowl)),.075);                                                                       // jowls
    if (u.ear) d=melt(d,egg(q,{.335*W,.010,-.080},{.060,.100,.062}),.080);      // what carries an ear
    d=melt(d,egg(q,{.225*W,e.y-B*2.35,.185},{.090,.062,.095}),.075);                                                                                     // cheeks
    d=melt(d,rod(q,{.035,e.y+B*(1.55-.75*std::max(0.,u.stern)),.295},{e.x+B*1.05,e.y+B*(1.55+.35*u.stern),.185},.045+.030*u.brow,.040+.022*u.brow),.075);            // a thick brow
    if (u.look.x<.6) d=carve(d,egg(q,{e.x+.01,e.y,.420},{B*1.25,B*1.05,.085}),.065);
    for (int i=0;i<2;++i) d=melt(d,rod(q,{e.x-B*.95,e.y-B*(1.25+.50*i),.290-.03*i},{e.x+B*.95,e.y-B*(1.12+.55*i),.215-.02*i},(.017-.004*i)*(.5+u.folds),(.013-.003*i)*(.5+u.folds)),.026);       // bags under the eyes
    if (!bare) { V a=trunkAt(u,0); double ra=trunkWide(u,0); for (int i=1;i<=5;++i) { const double t=i*.085; const V b=trunkAt(u,t); const double rb=trunkWide(u,t); d=melt(d,rod(p,a,b,ra*.985,rb*.985),i==1 ? .105 : .070); a=b; ra=rb; } }
    if (u.jowl>0) for (int i=0;i<2;++i) { const double k=i*.062; d=melt(d,rod(q,{.120+.55*k,e.y-B*1.9-k,.335-.6*k},{u.mouth+.050+k,u.low-.050-.5*k,.225-.9*k},.018*u.jowl,.030*u.jowl),.045); }     // folds from beside the trunk to the corners of the mouth
    if (open) { const double y=p.y-mouthLine(u,p.x), g=std::max(agape(u,p.x),.004), k=std::sqrt(p.x*p.x/(u.mouth*u.mouth)*.94+y*y/(g*g)); d=carve(d,std::max((k-1)*g*.9,.185-p.z),.012); }
    return d*.90;
}

/// What one of them has beyond any other upright: called by parts().
inline void Maker::hover() {
    const Stand& u=f.own; Dice d(g.seed^0x51b5eull); const auto world=[&](V p) { return mid+p*s; }; const std::vector<std::pair<int,double>> skull{{head,1.}};
    // Where the face is at x and y, without the mouth and the trunk; in heads.
    const auto face=[&](double x, double y) { double z=.62; for (int i=0;i<60;++i) { const double e=sipper(u,{x,y,z},false,true); if (e<1e-4) break; z-=std::max(e*.8,8e-4); if (z<-.2) break; } return V{x,y,z}; };
    const auto normal=[&](V p) { constexpr double e=.012; const auto at=[&](V o) { return sipper(u,p+o,false,true); }; return unit(V{at({e,0,0})-at({-e,0,0}),at({0,e,0})-at({0,-e,0}),at({0,0,e})-at({0,0,-e})}); };
    const auto out=[&](V p, double least) { for (int k=0;k<6;++k) { const double e=flesh.at(p)-least; if (e>=0) break; p=p-flesh.slope(p,s*.015)*(e*.9); } return p; }; const auto onto=[&](V p, double at) { for (int k=0;k<8;++k) p=p-flesh.slope(p,s*.015)*((flesh.at(p)-at)*.9); return p; };
    const int fine=detail_>1 ? 2 : 1;

    // The trunk: its first rows lie on the face, then rings of skin, thick above and finer below, and a cup at the tip with two nostrils.
    {
        Thin t; t.what=0; t.kind=234; const int n=36*fine, m=14*fine; const double rings=u.hoops; const auto ringed=[&](double q, double a) { const double k=std::fabs(std::sin(kPi*(std::pow(q,.88)*rings+.10*std::sin(a*2+q*9)+.07*std::sin(a*5+q*23)))); return std::pow(k,.55); };
        for (int i=0;i<=n+5;++i) { const double q=i<=n ? mix(.12,1.,double(i)/n) : 1; const V c=world(trunkAt(u,q)), way=unit(trunkAt(u,std::min(1.,q+.01))-trunkAt(u,q-.01)), x{1,0,0}, y=cross(way,x); std::vector<V> o;
            for (int j=0;j<=m;++j) { const double a=-2*kPi*(j%m)/m, under=std::max(0.,std::sin(a)); double r=trunkWide(u,q); if (i<=n) r*=1+(.060-.030*under)*(ringed(q,a)-.75)*smooth(.12,.24,q)*smooth(1.,.93,q); else { static constexpr double in[]{.93,.74,.62,.40,.10}; r*=in[i-n-1]; }
                V p=c+(x*(std::cos(a)*r)+y*(std::sin(a)*r*.94))*s; if (i>n) { static constexpr double back[]{-.006,.004,.030,.050,.055}; p=p-way*(back[i-n-1]*s); }
                if (i<5*fine) { const double k=double(i)/(5*fine); if (i<2) p=onto(p,-s*(i ? .006 : .030)); else p=out(p,s*mix(.0004,.004,k)); } o.push_back(p); }
            t.rows.push_back(o); t.weights.push_back(skull); }
        thin.push_back(std::move(t)); }

    // The lips: a ring about the mouth, from the face over the roll and in along the cheeks.
    {
        Thin t; t.what=0; t.kind=261; static constexpr double kRoll[][2]{{.085,-.006},{.066,.000},{.052,.006},{.038,.015},{.024,.022},{.010,.022},{-.001,.014},{-.007,.002},{-.010,-.016},{-.009,-.040},{-.004,-.075},{.000,-.115},{-.020,-.150},{-.050,-.165}}; const int n=28*fine; const double M=u.mouth;
        const auto rim=[&](double a) { const double c=std::cos(a), v=std::sin(a), x=M*(c<0 ? -1 : 1)*std::pow(std::fabs(c),.82); return V{x,mouthLine(u,x)+agape(u,x)*(v<0 ? -1 : 1),0}; };
        std::vector<V> edge, way, base, up; std::vector<double> full; for (int j=0;j<n;++j) { const double a=2*kPi*j/n, e=.06; const V p=rim(a), w=rim(a+e)-rim(a-e); V k=unit(V{w.y,-w.x,0}); if (k.x*std::cos(a)+k.y*std::sin(a)<0) k=k*-1; edge.push_back(p); way.push_back(k); } for (int pass=0;pass<4;++pass) { auto w=way; for (int j=0;j<n;++j) way[std::size_t(j)]=unit(w[std::size_t(j)]*2+w[std::size_t((j+1)%n)]+w[std::size_t((j+n-1)%n)]); }
        for (int j=0;j<n;++j) { const double v=std::sin(2*kPi*j/n), k=u.lips*(v<0 ? 1.35 : .95)*mix(.72,1.,std::fabs(v)); base.push_back(face(edge[std::size_t(j)].x,edge[std::size_t(j)].y)); up.push_back(normal(base.back())); full.push_back(k); }
        int row=0; for (const auto& r:kRoll) { std::vector<V> o; for (int j=0;j<=n;++j) { const auto k=std::size_t(j%n); const double b=std::sin(2*kPi*double(k)/n*7+1.3*u.sneer)*.0022+std::sin(2*kPi*double(k)/n*17)*.0011; V p; if (r[1]>-.01 || r[0]>0) { const V c=face(edge[k].x+way[k].x*r[0]*full[k],edge[k].y+way[k].y*r[0]*full[k]); p=c+up[k]*(r[1]*full[k]+(r[1]>.004 ? b : 0)); } else p=base[k]+way[k]*(r[0]*full[k])+V{0,0,r[1]};
                V P=world(p); if (row==0) P=onto(P,-s*.006); else if (row<6) P=out(P,s*(.001+.0022*row)); o.push_back(P); } std::reverse(o.begin(),o.end()); t.rows.push_back(o); t.weights.push_back(skull); ++row; }
        thin.push_back(std::move(t)); }
    blade(world({0,u.low-u.gape*.80,.170}),{0,.16,1},{0,1,0},{0,-.5,0},s*.175,s*u.mouth*.50,s*.030,266,skull,.45,-.20);      // the tongue

    // Tusks and pegs. A tusk stands in its gum and grows by layers, so it is ringed, and it is worn on one side by the other jaw.
    const auto tusk=[&](V p, V way, V bend, double L, double r, int kind) { Thin t; t.what=0; t.kind=kind; const int n=kind==262 ? 9*fine : 5, m=kind==262 ? 8*fine : 6; way=unit(way); p=p-way*(L*.12); for (int i=0;i<=n;++i) { const double q=double(i)/n, k=r*std::pow(std::max(.012,1-std::pow(q,2.6)),.62)*(1+.05*std::sin(q*21)*(1-q)); const V x=unit(cross(way,V{0,0,1})), y=cross(x,way); std::vector<V> o; for (int j=0;j<=m;++j) { const double a=-2*kPi*j/m; o.push_back(p+x*(std::cos(a)*k)+y*(std::sin(a)*k*1.18)); } t.rows.push_back(o); t.weights.push_back(skull); p=p+way*(L*1.12/n); way=unit(way+bend*(1./n)); } thin.push_back(std::move(t)); };
    const auto gum=[&](V p, V way, double r) { Thin c; c.what=0; c.kind=251; way=unit(way); const V x=unit(cross(way,V{0,0,1})), y=cross(x,way); for (int k=0;k<=5;++k) { const double q=k/5., w=r*1.26*std::sqrt(std::max(.02,1-std::pow(2*q-1,2.))); std::vector<V> o; for (int j=0;j<=10;++j) { const double a=-2*kPi*j/10; o.push_back(p+way*(r*(1.5*q-.9))+x*(std::cos(a)*w)+y*(std::sin(a)*w)); } c.rows.push_back(o); c.weights.push_back(skull); } thin.push_back(std::move(c)); };
    for (int k=0;k<u.tusks;++k) for (int o:{1,-1}) { const bool rise=(u.tuskUp>0)==(k==0); const double x=o*u.mouth*(k ? .36 : .66), size=u.tusk*(k ? .52 : 1)*d.in(.90,1.10), r=.034*(.6+2.2*u.tusk)*(k ? .74 : 1), y=mouthLine(u,x)+agape(u,x)*(rise ? -1.02 : 1.02); const V at=face(x,y)+V{0,0,-.018+r*.2}; const V way=unit(V{o*.16,rise ? 1. : -1.,.46}); gum(world(at),way,s*r); tusk(world(at),way,V{o*.22,0,rise ? -.55 : -.30},s*size,s*r,262); }
    for (int low:{1,0}) for (int k=0;k<7;++k) { const double c=(k-3)/3.4, x=u.mouth*.86*c; bool taken=false; for (int i=0;i<u.tusks;++i) if (((u.tuskUp>0)==(i==0))==(low==1)) taken|=std::fabs(std::fabs(x)-u.mouth*(i ? .36 : .66))<.045; if (taken || d.luck(.22)) continue; const double y=mouthLine(u,x)+agape(u,x)*(low ? -1.04 : 1.04), L=d.in(.030,.050), lean=d.in(-.15,.15), thick=d.in(.0135,.0175); tusk(world(face(x,y)+V{0,0,-.044}),{lean,low ? 1. : -1.,.10},{0,0,-.2},s*L,s*thick,264); }

    // Bristles on the chin, the throat and the jowls, in tufts whose tips run together; a few over the brows.
    if (u.bristle>0) { const auto strand=[&](V p, V n, V way, double L, double r) { Thin t; t.what=0; t.kind=263; way=unit(way+n*.55); V q=p-n*(s*.010); for (int i=0;i<=3;++i) { const double k=i/3., w=r*(1-.90*k); const V x=unit(cross(way,n)), y=cross(x,way); std::vector<V> o; for (int j=0;j<=3;++j) { const double a=-2*kPi*j/3; o.push_back(q+x*(std::cos(a)*w)+y*(std::sin(a)*w*.6)); } t.rows.push_back(o); t.weights.push_back(skull); q=q+way*(L/3); way=unit(way+V{0,-.26,0}-n*.13); } thin.push_back(std::move(t)); };
        const int tufts=int((g.guise==Woman ? 44 : 128)*(fine>1 ? 1.9 : .8)*std::min(1.,.45+.55*u.bristle)); for (int i=0;i<tufts;++i) { const double q=(i+.5)/tufts, a=(std::fmod(i*.61803399+.5,1.)-.5)*3.9+d.in(-.08,.08), e=-mix(.78,1.30,q)+.12*std::fabs(a)*(1-q); const V look{std::sin(a)*std::cos(e),std::sin(e),std::cos(a)*std::cos(e)}; V p=mid+V{0,-.06,.02}*s; for (int k=0;k<70;++k) { const double h=flesh.at(p); if (h>-s*.0015) break; p=p+look*std::max(-h*.8,s*.002); } if (len(p-mid)>s*.68) continue; const V n=flesh.slope(p,s*.02); if ((p.y-mid.y)/s>mouthLine(u,(p.x-mid.x)/s)-u.gape-.075 && std::fabs(p.x-mid.x)<s*(u.mouth+.055)) continue; const V lean{d.in(-.35,.35),-1,d.in(-.10,.35)}; const int hairs=fine>1 ? 4 : 3; const double L=s*u.bristle*d.in(.10,.23)*mix(1.,.45,std::min(1.,std::fabs(a)/2)); const V x=unit(cross(n,V{0,1,.2})), y=cross(x,n);
            for (int k=0;k<hairs;++k) { const double b=2*kPi*k/hairs+d.in(0,1)*2, r=s*d.in(.008,.028); const V from=onto(p+x*(std::cos(b)*r)+y*(std::sin(b)*r),0); const double far=d.in(.75,1.1), thin=d.in(.0032,.0056); strand(from,flesh.slope(from,s*.02),lean-(x*std::cos(b)+y*std::sin(b))*(.20*r/(s*.013)),L*far,s*thin); } }
        for (int o:{1,-1}) for (int k=0;k<9;++k) { const double q=k/8.; const V at=onto(world({o*(u.eye.x+u.ball*mix(-.7,1.2,q)),u.eye.y+u.ball*(1.60+.25*u.stern*(q-.5)),.30-.09*q}),0), n=flesh.slope(at,s*.02); strand(at,n,V{o*(.3+.5*q),.5,.35},s*d.in(.030,.065)*(.5+.6*u.bristle),s*.0036); } }

    // Wings: a stiff front edge, ribs that fan out of it and a thin skin between them, thrown in folds from rib to rib.
    for (std::size_t i=0;i<wings_.size();++i) { const double o=i%2 ? -1 : 1; const bool rear=i>1; const V root=at(wings_[i]); const double L=H*u.span*(rear ? .74 : 1), w=L*(rear ? .200 : .165)*u.vane; Thin t; t.what=0; t.kind=kMembrane; V way=unit(V{o,rear ? .02 : .50,rear ? -.50 : -.34}), q=root; const V up=unit(V{0,.50,.86}); const int n=20*fine, m=9;
        for (int k=0;k<=n;++k) { const double v=double(k)/n, c=w*std::pow(std::sin(kPi*std::pow(mix(.035,.996,v),.66)),.62)*(1-.018*std::pow(std::fabs(std::sin(v*kPi*7)),4.)); const V x=unit(cross(way,up)), z=cross(x,way); std::vector<V> r; for (int j=0;j<=2*m;++j) { const double a=-2*kPi*j/(2*m), e=std::cos(a), across=e*o; const double front=smooth(.55,1.,across), thick=mix(.0012,.0075,front)*(1.25-v), wave=c*(.055*std::sin(across*9+v*5)*(1-front)+.10*across*across); r.push_back(q+x*(c*(across*1.02+.30))+z*(std::sin(a)*L*thick+wave)); } t.rows.push_back(r); t.weights.push_back({{wings_[i],1.}}); q=q+way*(L/n); way=unit(way+V{0,-.42/n,-.16/n}); } thin.push_back(std::move(t)); }
}

/// An ear: a flap of skin on a thick root that sinks into the skull, a hollow before the opening, a rolled rim that time has torn.
inline void Maker::flap(int o) {
    const Stand& u=f.own; const double E=g.ears; V p=mid+V{o*.36*u.face,.015+o*u.skew*.10,-.075}*s; for (int i=0;i<14;++i) p=p-flesh.slope(p,s*.02)*((flesh.at(p)+s*.045)*.9); const int e=bone(o>0 ? "ear_l" : "ear_r",p,head); ears.push_back(e); Dice d(g.seed^0xea5+std::uint64_t(o+1)); const double torn=d.in(.25,.85), deep=d.in(.03,.13), wave=d.in(0,6);
    Thin t; t.what=0; t.kind=240; V way=unit(V{o*1.,mix(-.20,.55,u.point),-.40}), m=p; const V face_{o*.16,-.04,1}; const int n=detail_>1 ? 26 : 16, k=detail_>1 ? 14 : 9; const double L=E*1.05+s*.045;
    for (int i=0;i<=n;++i) { const double q=double(i)/n, open=smooth(.0,.34,q), shut=std::pow(std::max(.0,1-std::pow(q,mix(3.4,1.9,u.point))),.55), w=(mix(s*.050,E*mix(.50,.36,u.point),open)*shut+s*.004)*(1+.035*std::sin(q*19+wave)*open), thick=s*(mix(.040,.012,open)*std::max(.25,shut)); const V front=unit(face_-way*dot(face_,way)), x=unit(cross(way,front)); std::vector<V> r;
        for (int j=0;j<=2*k;++j) { const double b=-2*kPi*(j%(2*k))/(2*k), c=std::cos(b), z=std::sin(b), rim=std::exp(-std::pow((std::fabs(c)-.90)/.12,2.)), low=c*o>0 ? 0 : 1, bite=1-deep*low*std::exp(-std::pow((q-torn)/.045,2.)); r.push_back(m+x*(c*w*bite)+front*(z*thick*(1+.9*rim*open)+open*w*(.42*c*c-.16)+open*s*.010*std::sin(q*13+c*4+wave)*(1-c*c))); }
        t.rows.push_back(r); t.weights.push_back(q<.15 ? std::vector<std::pair<int,double>>{{head,1-q/.15},{e,q/.15}} : std::vector<std::pair<int,double>>{{e,1.}}); m=m+way*(L/n); way=unit(way+V{-o*.012,-.020*mix(1.6,.4,u.point),-.022}); }
    thin.push_back(std::move(t));
}

/// How one of them hangs in the air when nothing is to be done: everybody has a way of holding a heavy belly and long arms.
inline void Maker::hang(Clip& c) {
    Dice d(g.seed^(0x9a5eull+977*std::uint64_t(g.guise))); const int way_=int(d.in(0,5.999)), lead=d.luck(.5) ? 0 : 1; const double back_=d.in(-.13,.10), roll=d.in(-.07,.07), turn=d.in(-.16,.16), nod=d.in(-.08,.10), low=at(spine[0]).y, chest=side[0].sh.y;
    const auto front=[&](double x, double y) { V p{x,y,.5*H}; for (int i=0;i<60;++i) { const double e=flesh.at(p); if (e<.020*H) break; p.z-=e*.8; } return p; }; const auto beside=[&](double o, double y, double z) { V p{o*.5*H,y,z}; for (int i=0;i<60;++i) { const double e=flesh.at(p); if (e<.018*H) break; p.x-=o*e*.8; } return p; }; const auto behind=[&](double x, double y) { V p{x,y,-.5*H}; for (int i=0;i<60;++i) { const double e=flesh.at(p); if (e<.018*H) break; p.z+=e*.8; } return p; };
    for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys, breath=.004*H*std::sin(2*t); const auto turned=[&](int b, Q q) { auto& w=c.turns[std::size_t(b)][std::size_t(k)]; w=w*q; }; turned(spine[0],about({1,0,0},back_)*about({0,0,1},roll)); turned(head,about({0,1,0},turn)*about({1,0,0},nod-back_)*about({0,0,1},-roll*1.6));
        for (int i:{0,1}) { const double o=side[i].sign; const bool leads=i==lead;
            const auto belly=[&] { const V p=front(o*.075*H,mix(low,chest,.42)); hand(c,k,i,p+V{0,0,breath},{o*1.3,-.4,-.5},unit(V{-o*.80,-.10,.18}),unit(V{o*.12,-.25,-1})); }; const auto hip=[&] { const V p=beside(o,mix(low,chest,.22),.01*H); hand(c,k,i,p+V{o*breath,0,0},{o*1.4,.1,-.55},unit(V{-o*.25,-.45,.80}),unit(V{-o*1.,-.25,-.10})); };
            const auto speaks=[&] { hand(c,k,i,side[i].sh+V{o*(.110+.012*std::sin(t))*H,(-.065+.018*std::sin(2*t+.6))*H,.250*H},{o*.9,-1,-.3},unit(V{o*(.30+.10*std::sin(t)),.80,.45}),unit(V{-o*.45,.35,.75})); }; const auto greets=[&] { hand(c,k,i,side[i].sh+V{o*(.215+.020*std::sin(2*t))*H,(.085+.010*std::cos(2*t))*H,.175*H},{o*.8,-1,-.2},unit(V{o*(.18+.16*std::sin(2*t)),1.,.10}),unit(V{-o*.15,.05,1})); };
            const auto rear=[&] { const V p=behind(o*.055*H,mix(low,chest,.10)); hand(c,k,i,p,{o*1.3,.0,-.7},unit(V{-o*.90,-.30,-.05}),unit(V{0,-.1,-1})); };
            switch (way_) { case 0: belly(); break; case 1: hip(); break; case 2: if (leads) speaks(); else belly(); break; case 3: rear(); break; case 4: if (leads) greets(); else belly(); break; default: if (leads) hip(); } } }
    for (int i:{0,1}) if (way_!=5 || i==lead) curl(c,i,way_==2 && i==lead ? .10 : .30,way_==2 && i==lead ? .16 : .34);
}

// ---- the skin

/// Folds across a way: how high the skin is there, 0 in the crease to 1 on the roll.
inline double rolled(double at, double sharp=.55) { return std::pow(std::fabs(std::sin(kPi*at)),sharp); }

inline Dot hoverSkin(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine) {
    const Genome& g=b.genome; const Face& f=g.face; const Stand& w=f.own; const double S=g.skull, H=g.trunk; const V q=(P-b.headAt)*(1/S); const double x=std::fabs(q.x), y=q.y; Dot o; const std::uint32_t seed=std::uint32_t(g.seed>>7); const bool limb=s.limb>0 && s.limb<200, digit=s.limb==230 || s.limb==232, trunk=s.limb==234, lips=s.limb==261;
    const auto n=[&](V p, double size, std::uint32_t k) { return double(detail::noise(float(p.x/size),float(p.y/size),float(p.z/size),seed+k)); }; const V M{std::fabs(P.x),P.y,P.z};
    // What is not skin.
    if (s.limb==262 || s.limb==264) { const double layer=std::sin(u*46+2.2*mid)*.5+std::sin(u*117+fine)*.3, crack=smooth(.035,.004,std::fabs(detail::flat(float(v*9),float(u*2.2),seed+3)))*smooth(.98,.5,u), tartar=smooth(.62,.05,u+.10*detail::flat(float(v*7),float(u*6),seed+4)), worn=smooth(.62,1.,u); V C=mix(V{.58,.47,.27},V{.70,.63,.47},worn); C=mix(C,V{.20,.115,.045},.88*tartar); C=C*(1-.26*smooth(.1,.7,detail::flat(float(v*30),float(u*1.4),seed+6))*smooth(1.,.55,u)); C=C*(1+.07*layer+.10*detail::flat(float(v*22),float(u*3),seed+5)); C=mix(C,V{.090,.050,.025},.55*crack); o.colour=C; o.rough=float(.30+.22*tartar); o.high=float(S*(.0016*layer-.0035*crack)); return o; }
    if (s.limb==251 || s.limb==252) { o.colour=mix(mix(g.belly,V{.26,.085,.070},.62),V{.060,.022,.018},.25+.55*smooth(.7,.2,u))*(1+.3*fine); o.rough=.28f; o.high=float(S*.002*fine); return o; }
    if (s.limb==263) { const double k=double(detail::hash(int(P.x/S*31),int(P.z/S*31),3,seed)&255)/255; o.colour=mix(mix(g.mark*.5,V{.034,.018,.010},.65),mix(g.belly,V{.20,.105,.050},.75),.60*u*k+.18*k)*(g.guise==Elder ? 3.4 : 1); o.rough=.48f; return o; }
    if (s.limb==266) { o.colour=mix(V{.26,.070,.062},g.mark,.18)*(.75+.35*u)*(1-.35*smooth(.05,.0,std::fabs(v-.25)))*(1+.25*fine); o.rough=.22f; o.high=float(S*.004*n(P,S*.012,3)); return o; }
    if (s.limb==kMembrane) {      // a wing: light comes through it, so it is pale and warm; ribs dark, their branches fine
        // The strong ribs run out from the root and spread; between them lie rows of cells, no two alike, and past a fold near the front edge sits one dark cell.
        const double across=std::cos(v*2*kPi)*(P.x>0 ? 1 : -1), fan=(across*.5+.5)*(w.ribs*.75+2.2*u)+.55*u*u+.10*n(P,H*.10,8), beside=std::fabs(fan-std::round(fan)), rib=smooth(.135,.045,beside); float a1=0, a2=0, one=0; detail::cells(float(fan*1.7+.35*n(P,H*.05,81)),float(u*(30+12*w.vane)+.30*across+.35*n(P,H*.05,82)),.5f,seed+81,a1,a2,one);
        const double bar=smooth(.10,.02,a2-a1), frontEdge=smooth(.86,.97,across), hind=smooth(-.90,-.985,across), vein=std::max({rib*mix(1.,.65,u),.34*bar,frontEdge,.7*hind,smooth(.10,.0,u)});
        const double sheen=n(P,H*.13,9), dark=.8*smooth(.72,.76,u)*smooth(.88,.84,u)*smooth(.62,.70,across); V C=mix(V{.42,.38,.28},mix(g.belly,V{.46,.42,.34},.4),.4); C=mix(C,mix(g.base,V{.10,.12,.14},.45)*1.9,std::clamp(.10+.42*smooth(.30,1.,u+.12*mid)+.22*sheen,0.,1.)); C=C*(.90+.18*one)*(1+.05*fine); C=mix(C,g.accent,.16*smooth(.1,.6,-sheen)); C=mix(C,g.mark*.7,dark);
        C=mix(C,mix(mix(g.mark,V{.040,.028,.018},.5),g.belly,.25*smooth(.5,1.,u)),.90*vein); C=mix(C,f.blood,.35*smooth(.35,.0,u)*(1-vein)); o.colour=C; o.rough=float(.30+.16*vein); o.high=float(H*(.0011*rib+.0005*bar+.0016*frontEdge));
        o.glow=float(std::clamp(std::max({.15+.05*sheen+.06*one+.40*smooth(.30,.0,u),.88*rib*mix(1.,.75,u),.50*bar,.95*frontEdge,.55*hind,.65*dark}),.08,.96)); return o; }

    if (s.limb==265) { const double ray=std::fabs(std::sin(v*kPi*7+u*2)), net=smooth(.09,.02,std::fabs(n(P,H*.012,8))); V C=mix(mix(g.belly,f.blood,.38),g.base,.35+.35*smooth(.6,.0,u)+.2*mid); C=mix(C,g.mark,.35*net*smooth(.05,.4,u)); o.colour=C*(.80+.25*ray); o.rough=.42f; o.high=float(H*(.0010*ray+.0008*net)); return o; }      // the web between toes

    // How the skin is thrown: h in metres, deep: how far down a crease this is, worn: how much of it is rubbed bare.
    double h=0, deep=0; const auto fold=[&](double at, double by, double much, double sharp=.55) { if (much<=.001) return; const double r=rolled(at,sharp); h+=by*S*(r-1)*much; deep=std::max(deep,much*std::pow(1-r,1.6)); }; const V bent=M+V{n(M,S*.23,11),n(M,S*.23,12),n(M,S*.23,13)}*(S*.045);
    const double on=s.limb<0 || trunk || lips || s.limb==210 || s.limb==240 ? smooth(-.62,-.42,y) : 0, front=smooth(-.02,.18,q.z);
    const double torso=s.limb<0 ? 1-on : 0;
    // Creases of any old hide, in two sizes; they part it into lozenges.
    for (int i=0;i<2;++i) { const double l=S*(i ? .070 : .165)*(limb ? 1.2 : 1), k=smooth(0,.19,std::fabs(n({bent.x,bent.y*(limb ? 1.9 : 1.25),bent.z},l,20+std::uint32_t(i)))); h-=l*.055*(1-k)*w.folds*(1-torso); deep=std::max(deep,(i ? .42 : .55)*(1-k)*w.folds*(1-torso)); }
    if (torso>0) for (int i=0;i<3;++i) { const double a=i==0 ? .62 : i==1 ? -.55 : .06, l=S*(i==2 ? .150 : .098); const V T=P+V{n(P,S*.42,91),n(P,S*.42,92),0}*(S*.085); const double round_=std::atan2(T.x,T.z+S*.35)*S*.95, line=std::fabs(std::remainder((T.y*std::cos(a)+round_*std::sin(a))/l+.35*n(P,S*.16,93+std::uint32_t(i)),1.)), patch=smooth(-.10,.35,n(P,S*.36,97+std::uint32_t(i))), k=smooth(.16,.0,line)*patch*torso*w.folds; h-=S*.0062*k; deep=std::max(deep,.50*k); }      // over the body they cross each other slantwise and fade out
    if (limb) { const double along=u*s.long_/S, knuckle=std::exp(-std::pow((u-.42)/.09,2.))+std::exp(-std::pow((u-.87)/.06,2.)); fold(along*9.5+.55*n(M,S*.30,14)+.25*n(M,S*.10,15),.016,w.folds*std::clamp(.28+.30*n(M,S*.36,16)+.60*knuckle,0.,1.)); }
    if (digit) { const double joint=std::exp(-std::pow((u-.46)/.07,2.))+std::exp(-std::pow((u-.74)/.05,2.)); fold(u*17+.2*mid,.010,.30+.60*std::min(1.,joint)); }
    if (s.limb<0) { const double neck=(1-on)*smooth(.52,.72,(P.y-b.bones[1].at.y)/std::max(1e-6,b.headAt.y-b.bones[1].at.y)); fold(P.y/S*8.5+.5*n(M,S*.35,17),.020,.95*neck*w.folds); const double low=(1-on)*(1-neck); fold(P.y/S*5.2+.8*n(M,S*.5,18),.012,.45*low*w.folds*smooth(.15,-.5,N.y)); }      // the throat; under the belly
    double t=-1, near=9, eye=9; V E; for (const V& e:b.eyes) if (const double d=len(P-e)/g.eye;d<eye) { eye=d; E=e; }
    if (on>0) {
        for (int i=0;i<=24;++i) { const double k=i/24.; const double d=len(q-trunkAt(w,k))-trunkWide(w,k); if (d<near) { near=d; t=k; } } { double step=1/48.; for (int i=0;i<5;++i,step*=.5) for (double k:{t-step,t+step}) { k=std::clamp(k,0.,1.); const double d=len(q-trunkAt(w,k))-trunkWide(w,k); if (d<near) { near=d; t=k; } } }
        const double rooted=trunk ? 1 : on*smooth(.115,.015,near), side=std::atan2(q.x,q.y-trunkAt(w,t).y+1e-9); fold(std::pow(t,.88)*w.hoops+.10*std::sin(-side*2+t*9)+.10*n(M,S*.13,19),.017,rooted*mix(.60,1.,smooth(.05,.30,t))*smooth(1.0,.95,t)); if (trunk) { fold(std::pow(t,.88)*w.hoops*2.7+.6*n(M,S*.11,31),.0055,.45); fold(std::atan2(q.x,.2)*30+3*n(M,S*.10,32),.004,.30); }
        const double clear=(1-rooted)*(trunk ? 0 : 1), ey=y-w.eye.y, B=w.ball, dx=(P.x-E.x)*(E.x>0 ? 1 : -1)/g.eye, dy=(P.y-E.y)/g.eye, ang=std::atan2(dy,dx);
        fold(eye*3.3+.35*n(M,S*.09,21),.013,clear*front*smooth(1.25,1.50,eye)*smooth(3.4,2.2,eye)*(ang<.3 ? 1 : .55)*w.folds*1.1);      // round the eyes, most below them
        fold(ang*6.4+.4*mid,.010,clear*std::exp(-ang*ang/.35)*smooth(1.5,1.9,eye)*smooth(4.0,2.6,eye)*w.folds);
        fold((ey-.25*x*(1-w.stern))/B*1.75+.45*n(M,S*.16,22),.018,clear*smooth(B*1.7,B*2.2,ey)*smooth(.42,.27,y)*smooth(.02,.20,q.z)*w.folds*1.1);      // across the brow
        fold(x*17+.5*n(M,S*.10,23),.012,clear*smooth(.085,.030,x)*smooth(B*.2,B*1.0,ey)*smooth(B*3.6,B*2.2,ey)*w.brow);
        const double my=y-mouthLine(w,q.x), past=std::hypot(std::max(0.,x-w.mouth),std::max(0.,std::fabs(my)-agape(w,q.x))); fold(past*13.5+.35*n(M,S*.13,24)-.15,.018,clear*front*smooth(.075,.105,past)*smooth(.34,.22,past)*smooth(w.mouth*.55,w.mouth*.95,x)*w.folds);      // about the corners of the mouth
        if (lips) { const double c=std::atan2(my*2.2,q.x); fold(c*13+.8*n(M,S*.05,25),.007,.75*smooth(.0,.12,u)*smooth(.62,.35,u)); }
        fold((y+.10*std::cos(q.x*3))*17+.5*n(M,S*.2,26),.013,clear*smooth(-.36,-.44,y)*w.folds*.8);      // under the chin
        if (s.limb==210) fold(u*6.5+.25*n(M,S*.06,27),.011,.9*smooth(.0,.10,u)*smooth(.74,.50,u)); }
    // Leather: small pads between fine creases, a pore here and there. Where a crease runs deep they are drawn together.
    { const double grit=(.30+.70*double(detail::hash(7,9,2,seed)&1023)/1023)*mix(1.,.55,smooth(-.1,.4,n(M,S*.33,33))); if (grit<.85) { const double wr=smooth(0,.24,std::fabs(n({bent.x*1.1,bent.y*2.3,bent.z*1.1},S*.034,34))); h-=S*.0030*(1-wr)*(1-grit); deep=std::max(deep,.46*(1-wr)*(1-grit)); }      // some hides are padded, some are finely creased
      const double l=S*(trunk || lips || s.limb==210 || s.limb==240 ? .0215 : digit ? .026 : limb ? .040 : mix(.062,.0215,smooth(.3,.7,on))); float a1=0, a2=0, who=0; detail::cells(float(P.x/l),float(P.y/l),float(P.z/l),seed+41,a1,a2,who); const double pad=smooth(.02,.26,a2-a1); h+=l*(.16*pad*(1-.35*a1)+.06*(who-.5))*grit; deep=std::max(deep,.30*(1-pad)*grit); const double pore=smooth(.16,.05,a1)*(who>.70f ? 1 : 0); h-=l*.14*pore; deep=std::max(deep,.45*pore); }
    h+=S*.0016*fine;

    // The colours: cool above, warm below, and where they meet the one breaks into the other in blots.
    const double m1=n(M,S*.52,51), m2=n(bent,S*.200,52), m3=n(bent,S*.078,53), above=trunk ? mix(smooth(-.26,.20,y+.30*(.2-q.z)),smooth(-.75,.75,dot(N,unit(V{0,.8,.6})))*mix(.95,.42,smooth(.15,.75,t)),smooth(.10,.38,t)) : limb ? smooth(.8,-.9,N.z)*.62+.30*smooth(-.3,.7,N.y) : digit ? .55 : on>.5 ? smooth(-.26,.20,y+.30*(.2-q.z)) : smooth(.45,-.55,N.z)*.95;
    const double cool=smooth(.18,.86,above*(1.10-.35*w.pale)+.30*m1+.46*m2+.34*m3+.03*fine+.10); V C=mix(g.belly,g.base,cool); C=mix(C,mix(g.belly,V{.50,.33,.13},.45),.55*(1-cool)*smooth(-.2,.6,m2+.4*m1)); C=C*(1+.20*m1+.14*m2+.10*m3+.05*fine);
    C=mix(C,g.mark,std::clamp((.30+.45*cool)*smooth(.16,.62,m2+.55*m3+.25*m1)*(.45+.75*w.spots),0.,.85));
    { const double l=S*w.spot*5.2; float a1=0, a2=0, who=0; detail::cells(float((s.limb<0 ? mix(P.x,M.x,on) : M.x)/l),float(M.y/l),float(M.z/l),seed+61,a1,a2,who); C=mix(C,g.mark*.9,(.35+.40*w.spots)*smooth(.34,.20,a1+.10*m3)*(who>.42f ? 1 : 0)*smooth(-.35,.30,m1+.4*above)); if (w.core>0) C=mix(C,g.accent,.60*w.core*smooth(.17,.08,a1)*(who>.68f ? 1 : 0)); }
    if (w.bands>0) C=mix(C,g.mark,.55*w.bands*smooth(.25,.65,std::sin((limb ? u*s.long_/S*7 : trunk ? t*16 : P.y/S*8)+1.6*m2+1.2*m1))*(.3+.7*cool));
    if (on>0) { C=mix(C,g.mark,.50*on*front*smooth(2.1,1.15,eye)*(1-(trunk ? 1. : 0))); const double tip=trunk ? smooth(.45,1.,t) : 0; C=mix(C,mix(g.belly,f.blood,.45),.55*tip); C=mix(C,g.accent,.28*w.bib*on*smooth(-.18,-.34,y)); }
    if (w.bristle>0 && (s.limb<0 || lips)) { const double beard=smooth(-.24,-.36,y+.10*m3-.10*smooth(.10,.32,x))*smooth(-.86,-.66,y+.12*m2)*smooth(-.16,.02,q.z)*std::min(1.,w.bristle*1.2)*(g.guise==Woman ? .4 : 1), hair=.5+.5*n({q.x*S*1.,q.y*S*.16,q.z*S*1.},S*.011,87); C=mix(C,mix(g.mark*.5,V{.040,.021,.012},.7)*(g.guise==Elder ? 3.2 : 1)*(.55+.9*hair),.86*beard); h+=S*.004*hair*beard; }      // down between the bristles
    // Blood where it lies near: lips, lids, the tip of the trunk, knuckles.
    if (lips) { const double roll=smooth(.16,.34,u)*smooth(.60,.46,u); C=mix(C,mix(mix(g.belly,f.blood,.55),g.mark,.15),.62*roll); const double in=smooth(.50,.66,u); C=mix(C,mix(V{.24,.060,.050},g.mark,.25),in); C=C*mix(1.,.16,smooth(.66,.95,u)); o.open=float(mix(1.,.45,in)); }
    if (s.limb==210) { C=mix(C,mix(g.belly,f.blood,.45),.55*smooth(.62,.86,u)); C=mix(C,V{.10,.030,.024},.75*smooth(.86,.97,u)); }
    if (trunk && t>.97) { const V c=trunkAt(w,1); const V way=unit(c-trunkAt(w,.98)); const double r=trunkWide(w,1), ax=dot(q-c,way), up=dot(q-c,cross(way,V{1,0,0})), hole=std::hypot((std::fabs(q.x)-r*.34)/(r*.24),up/(r*.44)); if (u>.90) { C=mix(C,mix(V{.24,.08,.07},g.mark,.3),.6); C=mix(C,V{.012,.006,.005},smooth(1.15,.75,hole)); } (void)ax; }
    // The hollow of the mouth behind the lips.
    if (s.limb<0) { const double my=std::fabs(y-mouthLine(w,q.x)), g_=agape(w,q.x), hollow=x<w.mouth ? smooth(1.05,.90,my/std::max(g_,1e-6))*smooth(.06,.12,q.z) : 0; C=mix(C,V{.030,.010,.009},hollow); }
    if (digit) { const double side_=s.limb==232 ? std::fabs(v-.75) : std::min(std::fabs(v-.5),1.), nail=smooth(.80,.84,u)*smooth(.20,.14,side_); C=mix(C,mix(g.belly,f.blood,.4),.25*smooth(.5,.8,u)); C=mix(C,mix(g.mark,V{.16,.11,.065},.55)*(1+.25*std::sin(u*160)),.92*nail); h=mix(h,S*.0012*std::sin(u*160),nail); deep*=1-nail; o.rough=float(mix(.58,.26,nail)); } else o.rough=float(.60-.08*m2);
    if (s.limb==240) { const double across=std::cos(v*2*kPi), vein=smooth(.075,.015,std::fabs(n(P,S*.16,82)))*smooth(.15,.45,u), in=smooth(-.1,.4,N.z)*smooth(.10,.42,u)*smooth(.99,.80,std::max(std::fabs(across),u)); V E_=mix(mix(g.belly,f.blood,.40),g.base,.22+.3*n(P,S*.12,84)); E_=mix(E_,mix(f.blood,g.mark,.6),.50*vein); C=mix(C,E_*(1+.10*fine),.80*in); C=C*mix(1.,.42,smooth(-.1,.4,N.z)*smooth(.02,.12,u)*smooth(.42,.16,u)*smooth(.8,.2,std::fabs(across))); h=mix(h,S*(.0045*vein+.0020*n(P,S*.030,83)),in); deep*=1-.7*in; }      // the hollow of an ear: thin skin full of blood
    // Creases hold the dark, rolls are rubbed pale and shine a little.
    C=C*(1-.66*deep); const double rubbed=smooth(.40,.0,deep)*smooth(-.1,.5,m3+.5*m2); C=mix(C,mix(C,g.belly,.5)*1.16,.32*rubbed); o.rough+=float(.18*deep-.08*rubbed); if (lips) o.rough=float(mix(o.rough,.26,smooth(.30,.55,u))); if (s.limb==210) o.rough=float(mix(o.rough,.24,smooth(.82,.95,u))); if (trunk) o.rough-=float(.10*smooth(.75,1.,t)); o.open*=float(1-.45*deep);
    if (g.guise==Elder) C=mix(C,V{.44,.42,.38}*(.6+.4*(1-deep)),.30*on+.12);
    { const double k=std::max({C.x,C.y,C.z}); if (k>.80) C=C*(.80/k); C.x=std::max(C.x,.004); C.y=std::max(C.y,.004); C.z=std::max(C.z,.004); } (void)big; o.colour=C; o.high=float(h); return o;
}

} // namespace aiverse::genesis::creature::hominid
