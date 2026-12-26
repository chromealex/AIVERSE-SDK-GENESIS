#pragma once
// GENESIS, the bodies of two peoples that take after their forebears (WildKin.h): one that lay in wait in shallow water, all mouth and eyes over a pale belly, on bent legs that could still jump;
// and one from the crowns of trees, with a bare lined face in a coat, long arms and feet that grasp, who rests on its heels. The body between them is that of UprightBody.h; here are the
// heads, hands, feet, poses and skins, and the spear of those who wait for fish.
// Included by Creature.h after UprightBody.h.

namespace aiverse::genesis::creature::hominid {

// ---- the head of one that lay in the water
/// The way round the head from straight ahead, by which the mouth runs, and the height of the mouth there.
inline double round_(V p) { return std::atan2(std::fabs(p.x),p.z+.12); }
inline double gapeLine(const Stand& u, double a) { const double t=a/std::max(.2,u.wild.gape); return u.low+.055*u.smile*t*t-.030*smooth(.80,1.05,t); }
inline double gapes(const Stand& u, double a) { return smooth(u.wild.gape+.02,u.wild.gape-.12,a); }
inline double frogHead(const Stand& u, V p) {
    const auto& w=u.wild; const double W=u.face, B=u.ball, F=w.flat, M=.10*w.snout; const V q{std::fabs(p.x),p.y,p.z}, e=u.eye;
    double d=egg(p,{0,.010-.02*F,-.090},{.350*W,.265-.050*F,.385}); d=melt(d,egg(p,{0,-.085,.130+.5*M},{.375*W,.185-.02*F,.300+.6*M}),.13);           // the skull runs without a step into the upper jaw
    d=melt(d,rod(q,{.055,.075-.03*F,.190},{.075,-.030,.345+M},.090,.060),.09);                                                                    // two low ridges from the eyes to the nose
    d=melt(d,egg(p,{0,u.low-.085,.075+.4*M},{.355*W,.125,.330+.6*M}),.060); d=melt(d,egg(p,{0,-.330,-.060},{.300*W,.230,.270}),.15);                 // the lower jaw, and the throat behind it
    if (w.sac>0) d=melt(d,egg(p,{0,u.low-.215-.035*w.sac,.110},{(.215+.080*w.sac)*W,.110+.085*w.sac,.165+.095*w.sac}),.070);                        // the bag he calls with
    d=melt(d,egg(q,{e.x-.012,e.y-.020,e.z-.015},{B*1.62,B*(1.56+.10*w.domes),B*1.70}),.060);                                                         // the hill an eye sits on
    { const double r=.010+.018*std::max(0.,u.stern); const V top{e.x-B*.10,e.y+B*.98,e.z+B*.66}; d=melt(d,rod(q,{e.x-B*.95,e.y+B*.62,e.z+B*.62},top,.006,r),.050); d=melt(d,rod(q,top,{e.x+B*1.05,e.y+B*.62,e.z+B*.05},r,.006),.050); }                  // its upper rim
    if (w.glands>0) d=melt(d,egg(q,{.275*W,.045,-.235},V{.068,.056,.165}*(.7+.45*w.glands)),.040);
    if (w.ridges>0) d=melt(d,rod(q,{e.x-.02,e.y-.03,e.z-B*1.5},{.165*W,-.02,-.440},.020*w.ridges,.026*w.ridges),.045);
    d=carve(d,egg(q,{.356*W,-.040,-.085},{.020,.066,.060}),.022);                                                                                  // the hollow of the ear drum
    d=melt(d,egg(q,{.052,-.012-.02*F,.395+1.05*M},{.026,.019,.024}),.026); d=carve(d,egg(q,{.056,-.004-.02*F,.422+1.05*M},{.0085,.0070,.016}),.010);         // nostrils on two small knobs
    { const double a=round_(p), l=gapeLine(u,a), in=gapes(u,a), k=u.lips; if (in>0 && std::fabs(p.y-l)<.13) { const double up=p.y-l-.026, dn=p.y-l+.024; d-=in*(.006+.012*k)*(std::exp(-up*up/.00030)+.85*std::exp(-dn*dn/.00028)); d=carve(d,std::max(std::fabs(p.y-l)-.0035,-(d+.016*in)),.014); }
      const double end=std::hypot(a-w.gape-.03,(p.y-gapeLine(u,w.gape))*2.6); d-=.016*std::exp(-end*end/.012); }                                       // a fold where the lips meet
    return d*.88;
}

// ---- the head of one from the trees
inline double apeLine(const Stand& u, double x) { return u.low+u.smile*x*x-.9*std::max(0.,x-u.mouth*.8); }
inline double apeHead(const Stand& u, V p) {
    const auto& w=u.wild; const double W=u.face, B=u.ball, M=.115*w.snout; const V q{std::fabs(p.x),p.y,p.z}, e=u.eye; const double low=u.low, tip=.255+M, ny=low+.125+.015*w.snout;
    double d=egg(p,{0,.105,-.065-.05*u.back},{.310*mix(1,W,.6),.300+.045*u.dome,.390+.06*u.back}); d=melt(d,egg(p,{0,-.070,.085},{.262*W,.275,.245}),.11);         // skull and the plate of the face
    if (w.crown>0) d=melt(d,egg(p,{0,.335+.02*w.crown,-.150},{.075,.070+.045*w.crown,.260}),.130);                                                         // the crest that holds the muscles of the jaw
    d=melt(d,rod(q,{.255*W,.020,.020},{.185*W,-.265,.080},.058,.050),.090); d=melt(d,rod(q,{.180*W,-.270,.060},{.055,-.395,.205+.7*M},.066,.058),.090);             // muscle of the bite and the jaw
    if (w.cheeks>0) d=melt(d,egg(q,{(.300+.070*w.cheeks)*W,-.075,.085},{.060+.050*w.cheeks,.150+.080*w.cheeks,.044}),.055);
    { const double R=w.brow, y=e.y+B*1.42; d=melt(d,rod(q,{.012,y-.004,.300+.020*R},{e.x+.018,y+.012,.285+.026*R},.026+.030*R,.026+.028*R),.050); d=melt(d,rod(q,{e.x+.018,y+.012,.285+.026*R},{e.x+B*1.55,y-B*.50,.190},.026+.028*R,.022+.012*R),.050); }      // one ridge over both eyes
    d=carve(d,egg(q,{e.x,e.y-.004,.425},{B*1.30+.010,B*1.12+.008,.105}),.060); d=melt(d,rod(q,{e.x+.020,e.y-B*1.95,.225},{.225*W,e.y-B*1.35,.120},.036,.030),.060);        // hollows for the eyes, cheekbones
    d=melt(d,egg(p,{0,low+.030,tip-.090},{(u.mouth+.062)*(1+.14*w.snout),.146+.014*w.snout,.165+.35*M}),.085); d=melt(d,egg(p,{0,low-.118,tip-.095},{.092,.052,.085+.2*M}),.050);        // the muzzle, long lips over it, a chin that falls back
    d=melt(d,rod(p,{0,e.y+.010,.262},{0,ny+.040,tip+.030-.04*w.snout},.022,.030),.045);                                                                    // a low bridge
    { const double b=u.broad; d=melt(d,egg(p,{0,ny+.016,tip+.050},{.028,.026,.032}),.030); d=melt(d,egg(q,{.040*b,ny+.004,tip+.032},{.027*b,.028,.034}),.026);
      d=carve(d,rod(q,{.017*b,ny+.004,tip+.086},{.036*b,ny-.012,tip+.076},.0095,.0070*b),.010); }                                                             // a flat nose, its holes ahead like two commas
    for (int i=0;i<2;++i) { const double k=w.bags, y=e.y-B*(1.28+.52*i); d=melt(d,rod(q,{e.x-B*.80,y+.004,.292-.012*i},{e.x+B*.95,y+B*.28,.215-.012*i},.0125*k,.0105*k),.018); }      // bags under the eyes
    { const double k=w.seams; d=melt(d,rod(q,{.062*u.broad,ny+.022,tip-.010},{u.mouth+.030,low-.030,tip-.105},.014*k,.016*k),.026); }                           // the fold from the nose round the mouth
    { const double x=q.x, l=apeLine(u,x), in=smooth(u.mouth+.012,u.mouth-.035,x), k=u.lips; if (in>0 && p.z>0 && std::fabs(p.y-l)<.12) { const double up=p.y-l-.020, dn=p.y-l+.024; d-=in*k*(.010*std::exp(-up*up/.00028)+.016*std::exp(-dn*dn/.00034)); d=carve(d,std::max(std::fabs(p.y-l)-.0032,-(d+.013*in)),.014); } }
    d=carve(d,egg(p,{0,ny-.050,tip+.085},{.010,.026,.012}),.018); return d*.90;
}
inline double wildHead(const Stand& u, V p) { return u.wild.frog>0 ? frogHead(u,p) : apeHead(u,p); }

// ---- what the bodies have beside that of UprightBody.h
/// Called at the end of raise(): the bones are there, the skin is not.
inline void Maker::wildFlesh() {
    const auto& w=f.own.wild; const auto lump=[&](V a, V b, double ra, double rb, double join, int bone_) { Chain q; q.bare=true; q.join=join*H; q.nodes={{a,ra*H,ra*H,bone_},{b,rb*H,rb*H,bone_}}; chains.push_back(q); }; const int chest=spine[2], middle=spine[1]; const double yc=at(chest).y, yn=at(neck_).y;
    for (const auto& l:legs) { const V hip=at(l.a), knee=at(l.b), ankle=at(l.c); const double o=hip.x>0 ? 1 : -1, t=g.thick/.052; if (w.frog>0) { lump(mix(hip,knee,.12)+V{o*.010*H,0,-.014*H},mix(hip,knee,.62)+V{o*.004*H,0,-.010*H},.050*t,.036*t,.030,l.a); lump(mix(knee,ankle,.16)-V{0,0,.012*H},mix(knee,ankle,.52)-V{0,0,.010*H},.030*t,.022*t,.024,l.b); } else { lump(mix(hip,knee,.10)+V{o*.004*H,0,.012*H},mix(hip,knee,.70)+V{o*.004*H,0,.010*H},.040*t,.026*t,.026,l.a); lump(mix(knee,ankle,.18)-V{0,0,.010*H},mix(knee,ankle,.45)-V{0,0,.010*H},.026*t,.020*t,.022,l.b); } }
    for (int i:{0,1}) { const auto& m=side[i]; const double o=m.sign, t=girth; if (w.ape>0) { lump(m.sh+V{o*.006*H,.004*H,0},mix(m.sh,m.el,.34)+V{o*.006*H,0,0},.036*t,.026*t,.022,m.arm); lump(mix(m.sh,m.el,.40)+V{0,0,.009*H},mix(m.sh,m.el,.74)+V{0,0,.007*H},.022*t,.018*t,.018,m.arm); lump(mix(m.el,m.wr,.10),mix(m.el,m.wr,.46),.025*t,.020*t,.020,m.elbow); lump({o*.030*H,yn-.004*H,-.030*H},{o*.075*H,mix(yc,yn,.62),-.040*H},.040*t,.034*t,.034,chest); }
        else { lump(mix(m.el,m.wr,.12),mix(m.el,m.wr,.50),.021*t,.018*t,.020,m.elbow); } }
    for (int i:{0,1}) for (auto& c:chains) if (!c.bare && c.nodes.size()>3 && c.nodes.back().bone==side[i].hand) { auto& a=c.nodes[c.nodes.size()-1]; auto& b=c.nodes[c.nodes.size()-2]; a.deep*=1.26; a.wide*=1.16; b.deep*=1.18; b.wide*=1.12; }      // the palm, as broad as the roots of the fingers
    if (w.frog>0) { lump({0,yn+.010*H,-.010*H},mid+V{0,-.34,-.06}*s,.070,.080*f.own.face,.060,neck_); lump({0,mix(yc,yn,.25),.030*H},{0,at(middle).y,.040*H},.060*girth,.075*girth,.060,middle); }      // head and trunk are one
    if (w.spear) { const V p=hands[1].at+side[1].way*(-.0165*H)+side[1].palm*(.0240*H); pole_=bone("tool_pole",p,side[1].hand); }
}

/// A finger or a toe with its joints: swollen knuckles, a disc or a pad at the end, flat below. down: the way its lower side looks.
inline void Maker::knuckled(V at, V way, V bend, V down, double L, double r, std::vector<int> own, int kind, double slim, double knob, double disc) {
    Thin t; t.what=0; t.kind=kind; way=unit(way); const double root=r*2.8; V p=at-way*root; const double all=L+root, near_=root/all, far_=(root+.42*L/(kind==230 ? 1.12 : 1))/all; const int n=26, m=14; const auto bell=[](double x, double w) { return std::exp(-x*x/(w*w)); };
    for (int i=0;i<=n;++i) { const double q=double(i)/n, end=q>.885 ? std::sqrt(std::max(.0,1-std::pow((q-.885)/.118,2.))) : 1, k=r*(mix(1.10,slim,q)+knob*(.9*bell(q-.44,.055)+.75*bell(q-.71,.045))-knob*.35*(bell(q-.57,.06)+bell(q-.30,.07))+disc*bell(q-.895,.070))*std::max(.05,end)*(q<near_*.8 ? mix(.40,1.,std::sqrt(q/(near_*.8))) : 1), flat=disc>0 ? 1-.42*smooth(.70,.88,q)*std::min(1.,disc*1.6) : 1; const V z=unit(down-way*dot(down,way)), x=unit(cross(way,z)); std::vector<V> o;
        for (int j=0;j<=m;++j) { const double a=-2*kPi*j/m, c=std::cos(a), e=std::sin(a), soft=e>0 ? 1+.14*(bell(q-.33,.08)+bell(q-.58,.07)+bell(q-.86,.07)) : .94; o.push_back(p+x*(c*k)+z*(e*k*flat*soft)); } t.rows.push_back(o);
        if (own.size()<2) t.weights.push_back({{own[0],1.}}); else { const int a=q<near_+.08 ? 0 : q<far_+.09 ? 1 : 2, b=std::min(a+1,2); const double v=a==0 ? smooth(near_-.10,near_+.08,q) : a==1 ? smooth(far_-.09,far_+.09,q) : 0; if (a==b || v<=0) t.weights.push_back({{own[std::size_t(a)],1.}}); else t.weights.push_back({{own[std::size_t(a)],1-v},{own[std::size_t(b)],v}}); }
        p=p+way*(all/n); way=unit(way+bend*(1./n)); }
    thin.push_back(std::move(t));
}
/// The hands and feet of both.
inline void Maker::paws() {
    const Stand& u=f.own; const auto& w=u.wild; const bool frog=w.frog>0; const double child=g.guise==Child ? .94 : 1; const double disc=frog ? .25+.75*w.pads : .10, knob=frog ? .13 : .17;
    for (std::size_t i=0;i<hands.size();++i) { const Side& m=side[i]; const auto& h=hands[i]; const V across=unit(cross(m.way,m.palm)), ahead=across.z>0 ? across : across*-1; const int n=std::max(2,f.fingers-1); const double wide=(frog ? .0216 : .0220)*H*f.hand*child, r=std::min(wide/n*(frog ? .86 : 1.06),.0105*H), long_=h.size*(frog ? 1.18 : 1.10);
        for (int k=0;k<n;++k) { const double q=n>1 ? 1-2.*k/(n-1) : 0, L=long_*(1-.17*std::pow(q-.10,2.)-(k==n-1 && n>2 ? .10 : 0)); knuckled(h.at+ahead*(q*(wide-r*.35))-m.way*(h.size*.07*q*q),m.way+ahead*(q*(frog ? .11 : .05)),m.palm*(frog ? .34 : .42),m.palm,L,r,{m.hand,m.near,m.far},230,frog ? .74 : .84,knob,disc); }
        knuckled(m.wr+m.way*(g.arm*(frog ? .030 : .040))+ahead*(wide*(frog ? .30 : .62))+m.palm*(.004*H),m.way*.74+ahead*(frog ? .50 : .66)+m.palm*(frog ? .55 : .32),m.way*.42,m.palm-ahead*.4,h.size*(frog ? .90 : .80),r*1.16,{m.hand},230,frog ? .78 : .88,knob,disc); }
    for (const auto& l:legs) { const V b=at(l.foot); const double o=b.x>0 ? 1 : -1, F=f.foot, wide=(frog ? .0205 : .0225)*H*F, L=(frog ? .058 : .030*u.toe)*H*F; const int n=frog ? 5 : std::min(4,f.fingers); std::vector<std::pair<V,V>> run;
        for (int k=0;k<n;++k) { const double q=2.*k/(n-1)-1, r=wide/n*(frog ? .84 : 1.02), own=frog ? 1-.42*std::pow(q-.45,2.) : 1-.13*std::pow(q+.2,2.); const V from{b.x+o*q*(wide-r*.6),r*1.10,b.z+(.012-.0040*(q+1)*(q+1))*H*F}, way{o*q*(frog ? .52 : .16),-.015,1}; knuckled(from,way,{0,frog ? -.02 : -.12,0},{0,-1,0},L*own,r,{l.foot},232,frog ? .70 : .86,knob,disc*.8); run.push_back({from,from+unit(way)*(L*own)}); }
        if (!frog) knuckled({b.x-o*.015*H*F,.0095*H,b.z-.036*H*F},{-o*.92,-.03,.62},{o*.30,-.10,.45},{0,-1,0},L*.95,wide*.31,{l.foot},232,.90,knob,disc);      // the great toe stands apart like a thumb
        else for (std::size_t k=0;k+1<run.size();++k) {      // the web: a thin skin that hangs in a bow between two toes
            Thin t; t.kind=235; t.what=0; for (int i=0;i<=8;++i) { const double v=i/8.; std::vector<V> row; for (int j=0;j<=12;++j) { const double e=-2*kPi*j/12, x=.5+.5*std::cos(e), to=.80-.34*std::sin(kPi*x); V p=mix(mix(run[k].first,run[k].second,v*to),mix(run[k+1].first,run[k+1].second,v*to),x); p.y=.0056*H+.0040*H*(1-v)-.0022*H*std::sin(kPi*x)*v+std::sin(e)*.0016*H; row.push_back(p); } t.rows.push_back(row); t.weights.push_back({{l.foot,1.}}); } thin.push_back(std::move(t)); } }
    if (u.ear) for (int o:{1,-1}) apeEar(o);
}

/// An ear that stands off the head: a rolled rim, a second fold within it, a deep bowl with a small flap before it.
inline void Maker::apeEar(int o) {
    const Stand& u=f.own; const double E=g.ears; V p=mid+V{o*.42,.02,-.075}*s; for (int i=0;i<16;++i) p=p-flesh.slope(p,s*.02)*((flesh.at(p)+s*.012)*.9); const int e=bone(o>0 ? "ear_l" : "ear_r",p,head); ears.push_back(e);
    const V n=unit(V{o*.62,.06,.62}), back_=unit(V{o*.55,.10,-1}-n*dot(V{o*.55,.10,-1},n)), rise=unit(cross(n,back_))*(cross(n,back_).y>0 ? 1. : -1.); const V c=p+back_*(E*.34)+rise*(E*.10); const auto bell=[](double d, double r) { return std::exp(-d*d/(r*r)); }; const double point=.10+.16*g.face.own.point;
    const auto at_=[&](double r, double a, bool front) { const double x=std::cos(a), y=std::sin(a), R=(.46+.06*y+point*.5*std::pow(std::max(0.,y),3.))*(x<0 ? .86 : 1); const double rim=bell(r-.93,.075), fold=bell(r-.62,.085)*smooth(-.55,.25,x+.35*y), bowl=smooth(.56,.12,std::hypot((x*r+.10)*1.05,y*r+.10)), flap=bell(x*r+.62,.10)*bell(y*r+.14,.16); const double h=.13*r*r*(x>0 ? 1 : .3)+(front ? .060*rim+.050*fold-.085*bowl+.085*flap : -.040-.050*bowl); return c+(back_*(x*r*R*.80)+rise*(y*r*R*1.18)+n*(r>.985 ? .13*(x>0 ? 1 : .3)+.02 : h))*E; };
    Thin t; t.what=0; t.kind=236; const int k=30; const double sense=dot(cross(back_,rise),n)>0 ? -1 : 1; static constexpr double rs[]{.02,.14,.26,.38,.48,.56,.63,.70,.77,.83,.88,.93,.97,1.}; const int m=int(std::size(rs)); for (int i=0;i<2*m;++i) { const bool front=i<m; const double r=front ? rs[i] : rs[2*m-1-i]*.985; std::vector<V> row; for (int j=0;j<=k;++j) row.push_back(at_(r,sense*2*kPi*j/k,front)); t.rows.push_back(row); t.weights.push_back({{e,1.}}); } thin.push_back(std::move(t));
}

// ---- how they stand
/// Where a bone is and how it is turned at a key of a clip.
inline std::pair<V,Q> Maker::posed(const Clip& c, int k, int b) const { std::vector<int> up; for (int i=b;i>=0;i=body.bones[std::size_t(i)].parent) up.push_back(i); V p=at(up.back())+c.root[std::size_t(k)]; Q q=c.turns[std::size_t(up.back())][std::size_t(k)]; for (std::size_t i=up.size()-1;i-->0;) { p=p+turned(at(up[i])-at(up[i+1]),q); q=q*c.turns[std::size_t(up[i])][std::size_t(k)]; } return {p,q}; }
/// As hand(), but told in the axes of the ground.
inline void Maker::reach(Clip& c, int k, int i, V to, V pole, V way, V palm) const { const auto [p,q]=posed(c,k,spine[2]); const Q r=back(q); hand(c,k,i,turned(to-p,r)+at(spine[2]),turned(pole,r),turned(way,r),turned(palm,r));
    const Side& m=side[i]; auto& qe=c.turns[std::size_t(m.elbow)][std::size_t(k)]; auto& qh=c.turns[std::size_t(m.hand)][std::size_t(k)]; const Q q1=c.turns[std::size_t(m.arm)][std::size_t(k)], q2=q1*qe, q3=q2*qh; const V d=unit(turned(m.wr-m.el,q2)), a=turned(m.palm,q2), b=turned(m.palm,q3), x=a-d*dot(a,d), y=b-d*dot(b,d); if (len(x)<.2 || len(y)<.2) return;      // the forearm turns with the hand: two thirds of the roll happen above the wrist
    const Q roll=about(d,std::atan2(dot(d,cross(x,y)),dot(x,y))*.72), e=roll*q2; qe=back(q1)*e; qh=back(e)*q3; }
/// How far a standing one lowers itself: the legs of a jumper, or the bent knees of a climber.
inline double Maker::crouch() const { const auto& w=f.own.wild; return w.frog>0 ? g.hip*.34*w.crouch : w.ape>0 ? g.hip*.10 : 0; }
inline void Maker::wildPoses() {
    const auto& w=f.own.wild; const bool old=g.guise==Elder; Dice d(g.seed^0x90d); const double L_=d.in(-1,1), turn=d.in(-.25,.25);
    for (auto& c:body.clips) if (std::string(c.name)=="Sit") for (int k=0;k<kKeys;++k) {      // heavy thighs keep the hips higher over the ground; the feet stay where they were
        std::vector<V> was; for (const auto& l:legs) was.push_back(posed(c,k,l.foot).first); c.root[std::size_t(k)].y+=(w.frog>0 ? .030*g.thick/.052+.022*f.own.belly : .022)*H; for (std::size_t i=0;i<legs.size();++i) foot(c,k,legs[i],was[i],0,{(was[i].x>0 ? 1. : -1.)*.35,1,.35}); }
    for (auto& c:body.clips) { const std::string n=c.name; if (w.frog>0 && pole_>=0) { const bool idle=n=="Idle", walk=n=="Walk", talk=n=="Talk"; if (!idle && !walk && !talk) { c.size[std::size_t(pole_)]=.001; continue; }
            for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; if (idle) { lean(c,k,spine[2],.10+.010*std::sin(2*t),.10*L_); lean(c,k,necks[0],-.06); lean(c,k,head,-.06+.02*std::sin(2*t+1),turn+.16*std::sin(t-.4)); }
                const V hold{-(.215+.02*L_)*H,kHold*H+(walk ? .045*H+.006*H*std::sin(2*t) : 0),(.165+(walk ? .03 : 0))*H}; reach(c,k,1,hold,{-1,-.75,-.25},{.18,.10,1},{1,0,-.16}); const auto [p,q]=posed(c,k,side[1].hand); (void)p; c.turns[std::size_t(pole_)][std::size_t(k)]=back(q)*between({0,1,0},unit(V{.03+.03*L_,1,walk ? .16 : .02}));
                if (idle) reach(c,k,0,{(.185+.02*L_)*H,(.300+.004*std::sin(2*t))*H,(.075+.03*L_)*H},{1,.1,-.7},{.10,-.93,.42},{-.85,.10,-.35}); }
            curl(c,1,1.42,1.55); if (idle) curl(c,0,.30,.42); }
        if (w.ape>0 && (n=="Idle" || n=="Talk")) { const bool idle=n=="Idle"; const double seat=(.165+.012*L_)*H, low=at(spine[0]).y-seat;      // on its heels, knees up and apart, one arm over a knee, the knuckles of the other on the ground
            for (int k=0;k<kKeys;++k) { const double t=2*kPi*k/kKeys; c.root[std::size_t(k)]={.004*H*std::sin(t),-low+.002*H*std::sin(2*t),-.085*H}; for (const auto& l:legs) { const V F=at(l.foot); const double o=F.x>0 ? 1 : -1; foot(c,k,l,{o*.115*H,F.y,(.060+(o>0 ? .025 : -.010)*L_)*H},0,{o*.62,1,.42}); }
                lean(c,k,spine[0],0); lean(c,k,spine[1],.30,.04*L_); lean(c,k,spine[2],(old ? .38 : .30)+.012*std::sin(2*t),.08*L_); lean(c,k,necks[0],-.22); lean(c,k,head,-.26+.025*std::sin(2*t+1),turn+(idle ? .20 : .10)*std::sin(t-.4));
                const int a=L_>0 ? 0 : 1, b=1-a; const double oa=side[a].sign, ob=side[b].sign; reach(c,k,b,{ob*.115*H,.104*H,.235*H},{ob,.1,-.6},{-ob*.05,-1,.30},{0,-.3,-1}); if (idle) reach(c,k,a,{oa*.150*H,.285*H,.225*H},{oa,-.3,-.7},{-oa*.35,-.72,.62},{-oa*.30,-.62,-.70}); }
            if (idle) curl(c,L_>0 ? 0 : 1,.34,.42); curl(c,L_>0 ? 1 : 0,1.30,1.45); } }
}

/// Which skin hangs on which bone where broad bellies and thighs touch the arms at rest: an arm goes with its own three bones alone, and the trunk is not drawn along by a hand that hung beside it.
inline void sinews(const Maker& m, Body& b) {
    const double H=m.g.trunk; for (auto& copy:b.copies) for (auto& s:copy) if (s.what==0 && s.limb<200) {
        double part[2]{}, all=0; for (const auto& p:s.points) for (int k=0;k<4;++k) { all+=p.weight[k]; for (int i:{0,1}) if (p.weight[k]>0 && (p.joint[k]==m.side[i].arm || p.joint[k]==m.side[i].elbow || p.joint[k]==m.side[i].hand)) part[i]+=p.weight[k]; } const int arm=s.limb>0 ? part[0]>.5*all ? 0 : part[1]>.5*all ? 1 : -1 : -1;
        for (auto& p:s.points) { std::vector<std::pair<int,double>> w; const auto add=[&](int j, double v) { if (v<=1e-5) return; for (auto& q:w) if (q.first==j) { q.second+=v; return; } w.push_back({j,v}); };
            if (arm<0) for (int k=0;k<4;++k) { double v=p.weight[k]; for (int i:{0,1}) if (p.joint[k]==m.side[i].arm || p.joint[k]==m.side[i].elbow || p.joint[k]==m.side[i].hand) v*=p.joint[k]==m.side[i].arm ? smooth(.27*H,.18*H,m.side[i].sh.y-p.p.y) : 0; add(p.joint[k],v); }
            else { const auto& e=m.side[arm]; const double a=dot(p.p-e.sh,unit(e.el-e.sh)), own=smooth(.09*H,.19*H,a), l=smooth(-.028*H,.028*H,dot(p.p-e.el,unit(e.wr-e.sh))), h=smooth(-.030*H,.016*H,dot(p.p-e.wr,e.way)); for (int k=0;k<4;++k) add(p.joint[k],p.weight[k]*(1-own)); add(e.arm,own*(1-l)); add(e.elbow,own*l*(1-h)); add(e.hand,own*l*h); }
            if (w.empty()) add(p.p.y>m.at(m.spine[1]).y ? m.spine[2] : m.spine[0],1); std::sort(w.begin(),w.end(),[](const auto& x, const auto& y) { return x.second>y.second; }); double sum=0; for (std::size_t k=0;k<w.size() && k<4;++k) sum+=w[k].second; for (int k=0;k<4;++k) { const bool in=std::size_t(k)<w.size(); p.joint[k]=std::uint8_t(in ? w[std::size_t(k)].first : 0); p.weight[k]=float(in ? w[std::size_t(k)].second/sum : 0); } } }
}
/// The spear: a straight stem, thinner upwards, with a point of bone bound on and a grip of cord. Its bone lies in the right hand.
inline void armed(const Maker& m, Body& b) {
    if (m.g.face.own.wild.on()) sinews(m,b);
    const Genome& g=m.g; if (m.pole_<0) return; const double H=g.trunk, tone=.85+.3*double(g.seed>>9&7)/7; const V P=b.bones[std::size_t(m.pole_)].at; const int first=kCopies-int(b.copies.size()); const int barbs=2+int(g.seed>>13&3);
    const auto over=[&](V p, double off) { for (int k=0;k<14;++k) p=p-m.flesh.slope(p,.004*H)*((m.flesh.at(p)-off*H)*.8); return p; }; const int chest=m.spine[2]; const double yn=b.bones[std::size_t(m.neck())].at.y; const int teeth=7+2*int(g.seed>>17&3), sort=int(g.seed>>21&3); const double drop=.10+.05*double(g.seed>>25&3)/3;
    const auto round=[&](double q) { return over({std::sin(q)*.085*H,mix(yn+.012*H,yn-drop*H,std::pow(.5+.5*std::cos(q),1.5)),-.010*H+std::cos(q)*.085*H},.0045); };      // a cord round the neck with what he has eaten: teeth, bones or shells
    for (int l=0;l<int(b.copies.size());++l) { const int copy=l+first; if (copy>2) continue; { arbor::Maker a(g); a.copy=copy; a.dice=Dice(g.seed^0x7ee7); a.tube(arbor::Rope,1,[&](double t) { return round(2*kPi*t); },[&](double) { return .0032*H; },.4,copy ? 20 : 48,copy ? 3 : 6,V{.42,.30,.18});
            if (copy<2) for (int i=0;i<teeth;++i) { const double q=(i-(teeth-1)*.5)*.20, big=1-.06*std::fabs(i-(teeth-1)*.5); const V p=round(q), n=m.flesh.slope(p,.01*H), x=unit(cross(V{0,1,0},n)); const double L=(sort==0 ? .036 : sort==1 ? .026 : .022)*H*big, R=(sort==0 ? .0060 : sort==1 ? .0072 : .0110)*H*big; a.sheet(arbor::End,0,copy ? 5 : 9,copy ? 5 : 9,[&,p,n,x,L,R](double c, double v) { const double t=1-c, e=-2*kPi*v, k=sort==0 ? std::pow(std::sin(kPi*mix(.18,.99,t)),.8) : sort==1 ? .55+.45*std::cos(t*2*kPi) : std::pow(std::sin(kPi*mix(.04,.98,t)),.6); return p+n*(R*.35+(sort==2 ? .30 : .8)*R*k*std::sin(e))-V{0,1,0}*(L*t-.003*H)+x*(R*k*std::cos(e)+(sort==0 ? .22*L*t*t : 0)); },{.2,.7,.2,.7},i%3==1 && sort>1 ? V{.62,.34,.24} : V{.90,.84,.68}); }
            for (auto& q:a.all) { for (auto& p:q.points) { for (int k=0;k<4;++k) { p.joint[k]=0; p.weight[k]=0; } p.joint[0]=std::uint8_t(chest); p.weight[0]=1; } b.copies[std::size_t(l)].push_back(std::move(q)); } }
        arbor::Maker a(g); a.copy=copy; a.dice=Dice(g.seed^0x59ea); const double low=-(Maker::kHold+.012)*H, high=.62*H, crook=.010*H; const auto stem=[&](double t) { return P+V{crook*std::sin(t*5.1+1),mix(low,high,t),crook*std::sin(t*3.7)}; };
        a.tube(arbor::Bark,1,stem,[&](double t) { return mix(.0098,.0070,t)*H*(1+.05*std::sin(t*41)); },high-low,copy ? 8 : 20,copy ? 5 : 9,V{.92,.80,.60}*tone);
        const V top=stem(1); a.sheet(arbor::End,0,copy ? 6 : 14,copy ? 5 : 10,[&](double u, double v) { const double t=1-u, e=-2*kPi*v, k=(t<.12 ? .7+t*2.5 : std::pow(1-(t-.12)/.88,.75))*.0098*H+.0004*H; return top+V{std::cos(e)*k*1.25,(-.012+.135*t)*H,std::sin(e)*k*.8}; },{.2,.7,.2,.7},V{.92,.86,.70});
        if (copy<2) for (int i=0;i<barbs;++i) for (double o:{1.,-1.}) a.sheet(arbor::End,0,5,5,[&,i,o](double u, double v) { const double t=1-u, e=-2*kPi*v*o, k=.0034*H*(1-t)+.0002*H; return top+V{o*(.006+.016*t)*H+std::cos(e)*k,(.022+.024*i-.016*t)*H,std::sin(e)*k*.7}; },{.2,.7,.2,.7},V{.86,.80,.64});
        a.lash(top,{0,1,0},.0100*H,.034*H); a.lash(P,{0,1,0},.0122*H,.085*H); a.lash(stem((.30*H-low)/(high-low)),{0,1,0},.0106*H,.016*H);
        for (auto& q:a.all) { for (auto& p:q.points) { for (int k=0;k<4;++k) { p.joint[k]=0; p.weight[k]=0; } p.joint[0]=std::uint8_t(m.pole_); p.weight[0]=1; } b.copies[std::size_t(l)].push_back(std::move(q)); } }
}

// ---- the skins
/// Where cloth lies on a coat the hair lies flat (wear() in UprightBody.h). P: a place at rest.
inline double pressed(const Body& b, V P, int limb, double u) {
    const Genome& g=b.genome; const auto& c=g.face.own.wear; const double H=g.trunk, x=std::fabs(P.x); double yn=.8*H, yp=g.hip; for (const auto& i:b.bones) { if (i.name=="neck0" || i.name=="neck") yn=i.at.y; if (i.name=="hips" || i.name=="pelvis") yp=i.at.y; } const double e=.006*H; double o=0; const auto band=[&](double lo, double hi) { o=std::max(o,smooth(lo-e,lo+e,P.y)*smooth(hi+e,hi-e,P.y)); };
    if (limb<0) { if (c.body==1) band(yp-.02*H,yn-.045*H); if (c.body==2) band(0,yn-.045*H); if (c.body==3) band(0,yn-.015*H); if (c.body==5) band(0,yn-.035*H); if (c.waistcoat || c.body==4) band(yp,yn-.055*H); if (c.legs==1 || c.low==1 || c.low==3) band(yp-.10*H,yp+.03*H); }
    const bool leg=limb>0 && x<.12*H && P.y<yp && u>=0; if (limb>0 && !leg) { if (c.body==1 || c.body==2 || c.body==3) o=std::max(o,smooth(.86,.80,u)); if (c.body==5 && !c.cuffs) o=std::max(o,smooth(.44,.48,u)*smooth(.93,.90,u)); if (c.cuffs) o=std::max(o,smooth(.60,.68,u)*smooth(.93,.90,u)); } if (leg) { if (c.legs==1 || c.body==3) o=std::max(o,smooth(.88,.82,u)); if (c.legs==2) o=std::max(o,smooth(.53,.57,u)); }
    const double r=(c.shoulders==2 ? .155 : c.shoulders==3 ? .122 : c.shoulders==1 ? .096*g.face.own.shoulder : 0)*std::max(1.,g.wide*.95)*std::max(1.,g.face.own.shoulder*.9); if (r>0 && !leg && (limb<0 || u<.10+.16*(c.shoulders==2))) o=std::max(o,smooth(r*H+e,r*H-e,std::hypot(x/1.08,(P.z+.012*H)/.82))*smooth(yn-(c.shoulders==2 ? .19 : c.shoulders==3 ? .115 : .075)*H,yn-(c.shoulders==2 ? .17 : c.shoulders==3 ? .095 : .055)*H,P.y)*smooth(yn+.022*H,yn+.008*H,P.y)); return o;
}
/// A dark band of a frog from the nose through the eye to the ear drum.
inline double side(V q, const Stand& u) { const double x=std::fabs(q.x), at=mix(u.eye.y-.10,-.045,smooth(.10,-.10,q.z)); return smooth(.045,.018,std::fabs(q.y-at))*smooth(.05,.10,x)*smooth(-.20,-.12,q.z)*smooth(.34,.26,q.z); }
inline Dot wildTan(const Body& b, V P, V N, const Sheet& s, double u, double v, float big, float mid, float fine) {
    const Genome& g=b.genome; const Face& f=g.face; const Stand& U=f.own; const auto& w=U.wild; const double S=g.skull, H=g.trunk; const V q=(P-b.headAt)*(1/S); const double x=std::fabs(q.x), y=q.y; Dot o; const bool on=(s.limb<0 || s.limb==210) && y>-.60 && dot(q,q)<1.1, limb=s.limb>0 && s.limb<200, frog=w.frog>0; const auto seed=std::uint32_t(g.seed);
    const auto bell=[](double d, double r) { return std::exp(-d*d/(r*r)); }; double eye=9; V near; for (const V& e:b.eyes) if (const double d=len(P-e)/g.eye;d<eye) { eye=d; near=e; } const double up=N.y;
    struct Cell { float a=0, b=0, who=0; double edge=0; }; const auto cell=[&](double size, std::uint32_t n, double long_=1) { Cell c; const float k=float(size); detail::cells(float(P.x)/k,float(P.y*long_)/k,float(P.z)/k,seed+n,c.a,c.b,c.who); c.edge=smooth(.02,.26,c.b-c.a); return c; };
    const auto noise=[&](double size, std::uint32_t n) { const double k=1/size; return double(detail::noise(float(P.x*k),float(P.y*k),float(P.z*k),seed+n)); }; double high=0, dark=0; V C;
    const double front=on ? smooth(.0,.20,q.z) : 0; const V E=near; const double ang=std::atan2(P.y-E.y,(P.x-E.x)*(near.x>0 ? 1 : -1));
    if (frog) {
        // Pale below, coloured above; the border runs ragged along the flank and round the jaw.
        const double rag=.16*mid+.10*noise(H*.012,3), above=on ? smooth(-.10,.12,y-U.low-.06+.35*smooth(.10,-.35,q.z)+.5*rag) : limb ? smooth(-.45,.25,up*.4-N.z*.45+(P.x>0 ? .5 : -.5)*N.x+.22+rag) : smooth(-.35,.30,-N.z*.90+.22+rag); C=mix(g.belly,g.base,above); C=C*(1+.12*big+.10*mid+.06*fine);
        const Cell patch=cell(H*.052*(.8+.5*w.pattern),11), sub=cell(H*.021,12); const double blot=smooth(.54,.40,patch.a+.13*mid)*(patch.who>.62f-.45f*float(w.pattern) ? 1 : 0), rim=bell(patch.a+.13*mid-.51,.050)*(patch.who>.62f-.45f*float(w.pattern) ? 1 : 0); C=mix(C,g.mark,w.pattern*above*(.72*blot)); C=mix(C,mix(g.belly,g.accent,.35),.35*w.pattern*above*rim*(1-blot)); C=mix(C,g.mark,.42*above*smooth(.34,.20,sub.a)*(sub.who>.62f ? 1 : 0));
        C=mix(C,mix(g.base,g.mark,.3),.45*(1-above)*smooth(.34,.20,sub.a)*(sub.who>.45f ? 1 : 0)*w.pattern); C=mix(C,g.mark,.35*(1-above)*w.warts*smooth(.1,.45,noise(H*.030,13)));
        if (w.bars>0 && limb) C=mix(C,g.mark,.75*w.bars*above*smooth(.25,.60,std::sin(u*s.long_/H*30+1.4*mid)));
        // The grain: fine pebbles everywhere, coarse knobs on the back, a net of folds where the skin is loose.
        const Cell grain=cell(H*.0030,21), knob=cell(H*.0105,22), wart=cell(H*.0230,23); const double back_=std::clamp(above,0.,1.), rough_=w.warts; high+=(1.0+.7*rough_)*grain.edge*(.55+.45*back_); C=C*(.93+.09*grain.edge);
        { const double k=smooth(.42,.12,knob.a)*(knob.who>.45f ? 1 : 0)*(.25+.75*rough_)*(.35+.65*back_), K=smooth(.36,.08,wart.a)*(wart.who>.55f ? 1 : 0)*rough_*back_; high+=3.2*k+7.5*K; C=mix(C,mix(g.base,g.accent,.45)*1.25,.35*k+.45*K); C=mix(C,g.mark*.8,.45*K*smooth(.20,.32,wart.a)); }
        { const double net=std::min(1.,std::fabs(noise(H*.022,31))*7), loose=on ? .35 : .8; high+=2.2*loose*(net-1); dark+=.14*loose*(1-net); }
        o.rough=float(mix(.27,.46,rough_)+.05*mid+.06*(1-grain.edge));
        if (s.limb==210) { const double ring=std::sin(u*38+mid); high=1.6*ring*(1-u)+.7*grain.edge; C=mix(C,g.mark*.45,smooth(.66,.95,u)); C=mix(C,mix(g.accent,V{.62,.46,.12},.55),.55*bell(u-.86,.05)); o.rough=float(mix(.36,.16,smooth(.6,.95,u))); o.colour=C*(1+.05*fine); o.high=float(high); return o; }
        if (s.limb==235) { const double c=std::fabs(v-.5)*2, vein=smooth(.09,.02,std::fabs(noise(H*.010,41))); C=mix(mix(g.base,g.accent,.35),f.blood,.25)*(1+.15*mid); C=mix(C,mix(g.mark,f.blood,.4),.45*vein); C=mix(C,g.belly,.25*(1-c)); o.rough=.24f; o.high=float(1.4*vein+.5*std::sin(v*60)); o.colour=C; return o; }
        if (s.limb==230 || s.limb==232) { const double below=std::sin(-2*kPi*v), pad=bell(u-.895,.085); C=mix(mix(g.base,g.belly,.20),g.belly,smooth(-.15,.55,below)); C=mix(C,g.mark,.6*std::max(w.bars,.35)*smooth(.35,.65,std::sin(u*21+1.2*mid))*smooth(.2,-.4,below)*(1-pad)); C=mix(C,mix(g.belly,g.accent,.35)*1.1,.60*pad); const double crease=bell(u-.44,.02)+bell(u-.40,.014)+bell(u-.48,.014)+bell(u-.71,.018); C=C*(1-.22*crease); high=-2.2*crease+.8*grain.edge+1.4*pad*smooth(.1,.8,below)*std::sin(v*90); o.rough=float(.27+.06*mid); o.high=float(high); o.colour=C; return o; }
        if (on) {
            const double a=round_(q), L=gapeLine(U,a), in=gapes(U,a), d=y-L; const auto fold=[&](double k, double by, double to) { high+=by*k; dark=std::max(dark,to*k); };
            C=mix(C,g.belly,.65*smooth(.10,-.02,d)*smooth(1.4,1.1,a)); if (w.bars>0) C=mix(C,g.mark,.85*w.bars*smooth(.30,.60,std::sin(a*13+.8*mid))*smooth(.115,.075,std::fabs(d-.02))*in); C=mix(C,mix(f.blood,g.belly,.5),.30*in*smooth(.050,.024,std::fabs(d)));
            fold(in*smooth(.0085,.0030,std::fabs(d)),-5.,.90); { const double end=std::hypot(a-w.gape-.01,d*2.4); fold(smooth(.02,.09,end)*smooth(.30,.12,end)*smooth(-.02,.06,a-w.gape)*std::pow(.5+.5*std::cos(std::atan2(d*2.4,a-w.gape)*5+mid+7*end),2.),-1.5,.20); }
            for (int i=0;i<4;++i) fold(bell(d-.052-.024*i-.010*mid,.0062)*smooth(.25,.5,a)*smooth(1.35,1.,a)*(1-.2*i),-2.2*U.folds,.20*U.folds);      // lines above the lip
            // The throat: folds that let the bag out, across it and down.
            { const double t=smooth(L-.05,L-.13,y)*smooth(-.35,.0,q.z), pleat=std::sin(std::atan2(q.x,q.z+.25)*34+1.1*mid+3*y); fold(t*w.pleats*std::pow(.5+.5*pleat,3.),-3.4,.28); fold(t*std::pow(.5+.5*std::sin(y*120+1.6*mid+a*3),4.)*(1-.5*w.sac),-2.4,.22); C=mix(C,mix(f.blood,g.belly,.62),.28*t*w.sac); const double vein=smooth(.07,.015,std::fabs(noise(S*.09,51))); C=mix(C,mix(f.blood,g.mark,.4),.30*t*w.sac*vein); high+=1.2*t*w.sac*vein; }
            { const double dx=(q.z+.085)/.062, dy=(y+.040)/.068, r=std::hypot(dx,dy), side_=smooth(.22,.30,x); C=mix(C,mix(g.base,V{.16,.09,.04},.55)*(1+.15*std::sin(r*9)),.80*w.drum*side_*smooth(1.0,.88,r)); high+=side_*(5.*w.drum*bell(r-1.05,.14)-1.4*w.drum*smooth(.95,.7,r)*grain.edge+2.*bell(r,.25)); C=mix(C,g.mark,.55*w.drum*side_*bell(r-1.16,.12)); }      // the ear drum, thin skin in a ring
            C=mix(C,g.mark*.8,.62*w.pattern*side(q,U)); C=mix(C,g.mark*.10,.95*smooth(.0125,.0060,std::hypot(x-.056,(y+.004+.02*w.flat)*1.2))*smooth(.28,.36,q.z)); high+=2.2*bell(std::hypot(x-.056,y+.004+.02*w.flat)-.017,.006)*smooth(.28,.36,q.z);
            const double ring=std::sin(eye*9+.8*mid)*smooth(1.15,1.4,eye)*smooth(2.6,1.7,eye); fold(std::max(0.,-ring),-2.4*(.5+.5*U.folds),.20); C=mix(C,g.mark*.5,.45*smooth(1.35,1.10,eye)); }
        else if (!limb && s.limb<0) { const double t=smooth(-.1,.5,N.z); high+=-1.8*t*std::pow(.5+.5*std::sin(P.y/H*210+2.*mid+std::fabs(P.x)/H*24),5.); C=C*(1-.07*t*std::pow(.5+.5*std::sin(P.y/H*210+2.*mid+std::fabs(P.x)/H*24),5.)); }
        else if (limb) { const double joint=bell(u-.42,.045)+bell(u-.88,.035), crease=std::pow(.5+.5*std::sin(u*s.long_/H*430+1.6*mid),4.); high-=2.4*joint*crease; dark+=.16*joint*crease; }
        o.high=float(high); C=C*(1-std::min(.95,dark)); o.rough=float(std::clamp(double(o.rough)+.15*dark,.15,.7)); }
    else {
        const V hide{w.skin[0],w.skin[1],w.skin[2]}; const double rag=.040*mid+.030*noise(S*.045,3); const float hair1=detail::flat(float(v*s.round/H*560),float(u*s.long_/H*62),7u), hair2=detail::flat(float(v*s.round/H*170),float(u*s.long_/H*24),9u);
        // Where the coat is: not on the face, the palms, the soles, the hands and feet; thin on the chest.
        double coat=0; if (on && s.limb!=210) { const double cx=x/(.262*U.face+.05*w.cheeks), cy=(y+.095)/(.335), r=std::pow(std::pow(cx,2.4)+std::pow(std::fabs(cy),2.4),1/2.4)+rag*1.6, over=smooth(U.eye.y+U.ball*2.1,U.eye.y+U.ball*3.0,y+rag); coat=std::max({smooth(.92,1.08,r),over,smooth(.13,.0,q.z)}); coat=std::max(coat,w.beard*smooth(U.low-.075,U.low-.12,y+rag)); }
        else if (s.limb==-1) coat=1-.55*smooth(.45,.95,N.z+rag)*smooth(.10,.03,std::fabs(P.x)/H)*(1-.7*w.hair*.5); else if (limb) coat=P.y<.115*H ? smooth(.045,.085,P.y/H+.3*rag) : std::fabs(P.x)>.10*H ? smooth(.90,.82,u+.6*rag) : 1; if (on && s.limb==210) coat=0;
        const Cell pore=cell(H*.0021,21), leather=cell(H*.0050,22); C=hide*(1+.12*big+.12*mid+.07*fine); C=mix(C,mix(hide,g.mark,.5),.45*smooth(.1,.5,noise(H*.020,33)+.2*mid)); C=C*(.92+.10*pore.edge); high=.75*pore.edge+.9*leather.edge; o.rough=float(.47+.06*mid);
        if (s.limb==210) { const double ring=.5+.5*std::sin(u*40+1.2*mid); C=mix(hide,g.mark,.35)*(1-.25*std::pow(ring,4.)*(1-u)); C=mix(C,mix(f.blood,g.mark,.5)*.7,smooth(.80,.97,u)); high=-2.6*std::pow(ring,4.)*(1-u)+.6*pore.edge; o.rough=float(mix(.50,.24,smooth(.75,.95,u))); o.high=float(high); o.colour=C; return o; }
        if (s.limb==236) { const bool front=u<.5; const double r=front ? u*2 : 2-u*2, bowl=smooth(.55,.25,r); C=mix(hide*(front ? .95 : .85),mix(hide,f.blood,.40),front ? .35 : .1); if (front) { C=C*(1-.45*bowl); C=C*(1-.22*bell(r-.80,.05)); } C=C*(1+.10*mid+.05*fine); high=.8*pore.edge+.7*leather.edge+1.2*std::sin(v*44+3*mid)*bell(r-.5,.2); o.rough=float(.50+.05*mid); if (!front && r<.55) { C=mix(C,g.base,.8); o.rough=.90f; } o.high=float(high); o.colour=C; return o; }
        if (s.limb==230 || s.limb==232) { const double below=std::sin(-2*kPi*v); C=mix(hide*.80,mix(hide,f.blood,.35)*1.15,smooth(-.1,.6,below)); double crease=0; for (double k:{.40,.43,.465,.50,.69,.72,.75}) crease+=bell(u-k,.0085); C=C*(1-.30*std::min(1.,crease)*smooth(.6,-.1,below)-.22*std::min(1.,bell(u-.33,.012)+bell(u-.60,.012))*smooth(0,.5,below)); high=-3.*crease*smooth(.6,-.1,below)-2.4*(bell(u-.33,.012)+bell(u-.60,.012))*smooth(0,.5,below)+.8*pore.edge+.9*std::sin(v*80+u*30)*.4*smooth(.2,.8,below);
            const double top_=smooth(-.45,-.75,below), nail=top_*smooth(.835,.865,u)*smooth(.985,.965,u); C=mix(C,mix(g.mark,V{.34,.26,.19},.45),.88*nail); high+=2.6*top_*bell(u-.832,.012); o.rough=float(mix(.50,.27,nail)); const double furry=s.limb==230 ? smooth(.16,.02,u+.3*rag)*smooth(.1,-.4,below) : 0; C=mix(C,g.base,.6*furry); o.high=float(high); o.colour=C; return o; }
        if (on) {
            const double L=apeLine(U,x), in=smooth(U.mouth+.012,U.mouth-.030,x)*smooth(.05,.12,q.z), M=.115*w.snout, ny=U.low+.125+.015*w.snout, ey=y-U.eye.y, B=U.ball, k=w.seams, wob=.010*mid+.004*fine, d=y-L, skin_=1-coat; const auto fold=[&](double m, double by, double to) { high+=by*m*skin_; dark=std::max(dark,to*m*skin_); };
            C=mix(C,mix(hide,g.belly,.55),.45*w.pattern*smooth(.17,.10,std::hypot(x*.8,(y-U.low-.02)))*front); C=mix(C,mix(hide,g.mark,.7),.45*(1-.4*w.pattern)*smooth(2.4,1.3,eye)); C=mix(C,mix(hide,f.blood,.6),front*(.30*bell(std::hypot(x-.17*U.face,ey+B*2.4),.06)+.22*bell(std::hypot(x,y-ny),.05)));
            // The lines of a face that talks: rings round the eyes, the brow drawn up, folds beside the nose and round the mouth, pleats of the long lip.
            for (int i=0;i<5;++i) { const double r=1.42+.36*i+.10*std::sin(ang*3+i)+1.2*wob; fold(bell(eye-r,.055)*(std::sin(ang)<.25 ? 1 : .35)*(1-.12*i),-3.6*k*(.5+.5*w.bags),.42*k); }
            for (int i=0;i<6;++i) { const double t=(i-2.5)*.16; const double a2=ang-t; fold(smooth(1.45,1.7,eye)*smooth(3.4,2.4,eye)*bell(a2+.10*std::sin(eye*3),.032)*(std::cos(ang)>0 ? 1 : 0),-2.6*k,.30*k); }      // crow's feet
            for (int i=0;i<5;++i) { const double at_=B*(1.95+.60*i)+.030*std::cos(x*16+i)+.25*x*x+wob; fold(bell(ey-at_,.0062)*smooth(.24,.15,x),-3.4*k*(1-.10*i),.38*k); }
            for (int i=0;i<3;++i) fold(bell(x-.016-.022*i-.22*std::max(0.,ey-B)+.6*wob,.0052)*smooth(-B*.6,B*.4,ey)*smooth(B*2.6,B*1.6,ey),-3.6*k,.40*k);
            for (int i=0;i<4;++i) { const double r=std::hypot(x*.95,(y-U.low-.01)*1.05)-(U.mouth+.040+.026*i)+wob; fold(bell(r,.0058)*smooth(.045,.08,x)*smooth(.0,.10,q.z)*(1-.18*i),-3.4*k,.36*k); }
            fold(smooth(.105,.075,std::fabs(d-.045))*smooth(.012,.028,d)*in*std::pow(.5+.5*std::cos(x*230+5*mid),6.),-2.2*k,.24*k); fold(smooth(.055,.040,std::fabs(d+.040))*smooth(-.012,-.024,d)*in*std::pow(.5+.5*std::cos(x*200+4*mid+1),6.),-2.0*k,.22*k);
            for (int i=0;i<3;++i) fold(bell(y-U.eye.y+.055+.022*i+.35*x-wob,.0050)*smooth(.055,.035,x)*smooth(.2,.3,q.z),-2.8*k,.30*k);      // across the bridge of the nose
            const double lip=in*smooth(.050,.030,std::fabs(d)); C=mix(C,mix(f.blood,g.mark,.45),.38*lip*U.lips); o.rough=float(mix(o.rough,.36,.7*lip)); const double slit=in*smooth(.0075,.0025,std::fabs(d)); C=mix(C,g.mark*.10,.94*slit); dark=std::max(dark,.25*bell(std::hypot(x-U.mouth-.006,d),.02));
            { const double bb=U.broad, t=std::clamp((x-.017*bb)/(.019*bb),0.,1.), hole=std::hypot(x-mix(.017,.036,t)*bb,y-mix(ny+.004,ny-.012,t)); C=mix(C,g.mark*.06,.95*smooth(.0125,.0060,hole)*smooth(.24+M,.29+M,q.z)); o.rough=float(mix(o.rough,.34,.6*bell(std::hypot(x,(y-ny)),.06)*front)); }
            { const double wart=smooth(.30,.12,cell(S*.055,61).a)*(cell(S*.055,61).who>.72f ? 1 : 0)*skin_; C=mix(C,g.mark,.35*wart); high+=1.6*wart; } }
        else if (limb || s.limb==-1) { const double joint=limb ? bell(u-.42,.045) : 0, crease=std::pow(.5+.5*std::sin(u*s.long_/H*430+1.6*mid),4.); high-=2.2*joint*crease*(1-coat); if (coat<1) { const double palm=std::pow(.5+.5*std::sin(P.y/H*300+2*mid+P.z/H*90),5.); high-=1.8*(1-coat)*palm; dark+=.12*(1-coat)*palm; } }
        C=C*(1-std::min(.9,dark)); if (coat>0) { const double back_=on ? smooth(.15,-.30,q.z)+.4*smooth(.15,.35,y) : smooth(.45,-.45,N.z), under=on ? smooth(-.12,-.34,y) : smooth(.15,.85,N.z)*(limb ? .3 : 1); V F=mix(g.base,g.belly,.75*std::clamp(under,0.,1.)); F=mix(F,g.mark,.55*std::clamp(back_,0.,1.)*(.4+.6*w.pattern)); if (limb && P.y<.35*H) F=mix(F,g.mark,.45*smooth(.30,.10,P.y/H)); if (on && w.beard>0) F=mix(F,g.accent,.55*w.beard*smooth(U.low-.05,U.low-.16,y)*smooth(-.1,.1,q.z)); if (g.guise==Elder) F=mix(F,V{.46,.45,.43},.60*std::clamp(back_+.3,0.,1.)); F=F*(1+.14*big+.10*mid)*(1+.28*hair1+.20*hair2); const double c=std::clamp(coat+.35*hair2*(coat>.02 && coat<.98 ? 1 : 0),0.,1.), flat=on ? 0 : pressed(b,P,s.limb,u); C=mix(C,F,c); high=mix(high,1.9*hair1+1.5*hair2,c); o.rough=float(c>.55 && flat<.5 ? .90 : mix(double(o.rough),.72,c)); }
        o.high=float(high); }
    if (U.wear.boots && P.y<.052*H) { C=V{.105,.052,.024}*(1+.25*mid+.2*big); o.rough=.46f; o.high=float(.8*fine); }
    { const double k=std::max({C.x,C.y,C.z}); if (k>.82) C=C*(.82/k); C.x=std::max(C.x,.004); C.y=std::max(C.y,.004); C.z=std::max(C.z,.004); } o.colour=C; return o;
}

} // namespace aiverse::genesis::creature::hominid
