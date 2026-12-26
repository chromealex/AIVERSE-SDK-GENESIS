#pragma once
// GENESIS, the head of a people that stands as we do, brought to a finish: tresses of flesh that grow from the skull, a great bare skull, the marks of a face, and the skin
// of every such face close up. Who has which of them, and why: Upright.h. The means are those of UprightBody.h, which calls all of this.
//
// No tress, skull or face is drawn beforehand: each is a few numbers, and any of them may meet any other. Lengths are shares of the head; x to the side, y up, z ahead.
// Included by Creature.h between Hominid.h and UprightBody.h.

namespace aiverse::genesis::creature::hominid {

/// Where the tresses of the left side stand on the skull and whither they start; the one at the nape last. Reckoned once, for the skull is asked many thousand times.
inline void rooted(Stand& u) {
    const V c{0,.095,-.050-.075*u.back}, r{(.300+.055*u.dome)*mix(1,u.face,.6),.385,.385+.080*u.back}; const int n=std::min(u.locks,3); int k=0;
    const auto put=[&](double around, double up) { const V d{std::sin(around)*std::cos(up),std::sin(up),std::cos(around)*std::cos(up)}; const double t=1/std::sqrt(d.x*d.x/(r.x*r.x)+d.y*d.y/(r.y*r.y)+d.z*d.z/(r.z*r.z)); u.lockAt[k]=c+d*(t*.97); u.lockWay[k]=unit(V{d.x+.12,d.y*.9+.9*u.rise,d.z*(1-.5*u.rise)-.15}); ++k; };
    for (int i=0;i<n;++i) { const double q=n>1 ? double(i)/(n-1) : .15; put(u.lockFrom+u.lockTurn*q,std::clamp(u.lockHigh+u.lockEven*q,.15,1.15)); }
    for (int i=0;i<u.mids;++i) { const double q=u.mids>1 ? double(i)/(u.mids-1) : 1, a=mix(-.25,1.27,q); put(a<0 ? 0 : kPi,kPi/2-std::fabs(a)); u.lockAt[k-1].x=0; u.lockWay[k-1]=unit(V{0,std::cos(a)*.8+.4*u.rise,-.45-std::sin(a)}); } u.lockCount=k;
}

/// What the skull has beyond the common one: the feet of the tresses, or a brain case that swells over the face, in two halves with a furrow between them.
inline double skulled(const Stand& u, V p, V q, double d) {
    for (int k=0;k<u.lockCount;++k) d=melt(d,rod(q,u.lockAt[k]-u.lockWay[k]*.06,u.lockAt[k]+u.lockWay[k]*(.05+1.05*u.lockFat),u.lockFat*1.26,u.lockFat*.66),.11);
    if (u.bulb>0) { const double b=u.bulb, w=u.bulbs[0], h=u.bulbs[1], l=u.bulbs[2]; d=melt(d,egg(p,{0,.165+.135*b*h,-.055-.10*b*l},{.315+.120*b*w,.335+.105*b*h,.375+.105*b*l}),.16); d=melt(d,egg(q,{.135+.075*w*b,.260+.105*h*b,.030},{.160,.175,.205}),.15);
        d+=.026*b*u.bulbs[3]*std::exp(-std::pow(q.x/.030,2.))*smooth(.06,.24,p.y)*smooth(-.45,-.10,p.z); }
    return d;
}
/// Loose skin that hangs in pleats from under the eyes to the mouth: how high it stands at a place of the face.
inline double pleated(const Stand& u, V q) {
    if (u.pleats<=0 || q.z<0) return 0; const double y=q.y-u.low, far=std::hypot(q.x*.95,y*(y>0 ? 1.05 : .95)), from=u.mouth+.030, to=from+.050*u.pleats, k=(far-from)/.050; if (k<-.2 || far>to+.02) return 0;
    return std::pow(.5-.5*std::cos(2*kPi*k),.75)*smooth(from-.01,from+.02,far)*smooth(to+.02,to-.06,far)*smooth(.030,.085,q.x)*smooth(.02,.12,q.z)*smooth(u.eye.y-u.ball*1.0,u.eye.y-u.ball*2.4,q.y-.25*std::max(0.,q.x-.16));
}

/// The marks of a face: how pale it is at a place, and how dark the line round it. Every people has its own, every one of them a little his own.
struct Veil { double pale=0, line=0; };
inline Veil veiled(const Stand& u, V q, double wob) {
    Veil o; const double B=u.ball, ahead=smooth(.02,.14,q.z); const auto lay=[&](double t, double soft) { t+=wob; o.pale=std::max(o.pale,smooth(soft,-soft,t)*ahead); o.line=std::max(o.line,std::exp(-std::pow((t-.013)/.0085,2.))*ahead); };      // t: how far outside a patch, in heads
    const double* v=u.veils; const int kind=int(v[6]); const double fk=v[6]-kind;
    if (kind==0) { const double a=v[2], x=q.x-u.eye.x-v[0]*B*.22, y=q.y-u.eye.y-B*.15, X=x*std::cos(a)+y*std::sin(a), Y=-x*std::sin(a)+y*std::cos(a), lx=v[0]*B, ly=v[1]*B*(X>0 ? 1-.75*std::pow(std::min(1.,X/lx),1.6) : 1.); lay((std::hypot(X/lx,Y/std::max(ly,1e-3))-1)*std::min(lx,ly)*.8,.007); }      // round the eye, drawn out to the temple
    if (kind==1) { const double t=std::clamp(q.x/.34,0.,1.); lay(std::fabs(q.y-u.eye.y-B*(.10+.9*(fk-.5)*t))-B*v[1]*mix(.62+.3*fk,.95,t),.007); }      // a band across both
    if (kind==2) lay(q.y-(u.eye.y-B*(1.35+.3*fk)+(fk-.35)*1.1*std::max(0.,q.x-.05)),.008);      // all that is below them
    if (kind==3) lay(std::max({q.x-.022-.022*fk-.06*std::max(0.,q.y-u.eye.y),q.y-u.eye.y-.30,u.low+.115-q.y}),.006);      // a stripe down the bridge of the nose
    const double top=u.eye.y+B*2.0; const int brow=int(v[3]), cheek=int(v[4]), chin=int(v[5]); const double fb=v[3]-brow, fc=v[4]-cheek, fh=v[5]-chin;
    if (brow==1) { const double x=q.x-.052-.02*fb, y=q.y-top-.075; lay((std::hypot(x/(.026+.014*fb),(y-.4*x)/(.070+.02*fb))-1)*.026,.006); }      // two petals over the brows
    if (brow==2) { const double t=std::clamp((q.y-u.eye.y+.02)/(.30),0.,1.); lay(q.x-(.010+.055*std::pow(std::sin(kPi*std::pow(t,.75)),1.4)*(.6+.8*fb)),.006); if (t<=0 || t>=1) o.pale=std::min(o.pale,1.); }      // a lance from the nose to the crown
    if (brow==3) for (int i=0;i<3;++i) { const double x=q.x-.030-.045*i, y=q.y-top-.055-.028*i+.4*x; lay((std::hypot(x/.013,y/(.050-.010*i))-1)*.013,.005); }      // a crown of short strokes
    if (cheek==1) for (int i=0;i<2+int(fc*2);++i) { const double a=-.55-.25*fc, x=q.x-.150-.012*i, y=q.y-(u.low+.115-.050*i), X=x*std::cos(a)+y*std::sin(a), Y=-x*std::sin(a)+y*std::cos(a); lay((std::hypot(X/(.075-.012*i),Y/.0125)-1)*.0125,.005); }      // bars across the cheek
    if (cheek==2) { const double x=q.x-.168, y=q.y-u.low-.050; lay((std::hypot((x+.55*y)/.030,y/(.115+.03*fc))-1)*.030,.006); }      // a tear from the eye to the jaw
    if (cheek==3) for (int i=0;i<4;++i) { const double a=.5+.42*i, x=q.x-.172-.042*std::cos(a), y=q.y-u.low-.150+.070*std::sin(a); lay(std::hypot(x,y)-.0125+.0015*i,.005); }      // a row of drops under the cheekbone
    if (chin==1) lay(std::max(q.x-.014-.010*fh-.25*std::max(0.,u.low-.03-q.y),q.y-u.low+.034),.005);      // from the lip down the chin
    if (chin==2) { const double x=q.x-.040-.02*fh; lay(std::max(std::fabs(x)-.0095,q.y-u.low+.040-.3*x),.005); }
    return o;
}

/// The colour of a tress and of the crown it grows from: l: how far from its foot, in heads; around: 0 at its one side, 1 at the other, turn: 0..1 round it.
inline V plaited(const Genome& g, V skin, double l, double around, double turn, double len_, double wob, double& high) {
    const Stand& w=g.face.own; const V pale=mix(skin,g.face.own.crown,.92), dark=w.ring; const double f=w.rings, t=l/std::max(len_,1e-3), at=f*(l*(1+.55*std::max(0.,t))+.12*(1-std::exp(-l/.12)))+wob; double k=0;
    switch (w.ringKind) {
    case 0: k=smooth(-.10,.12,std::sin(2*kPi*at)+.30-.75*std::max(0.,t)*.4); break;                                              // rings, narrower within
    case 1: k=smooth(-.12,.12,std::sin(2*kPi*(at-.62*std::fabs(around*2-1)))-.05); break;                                                          // chevrons
    case 2: { const double c=at-std::floor(at)-.5; k=1-smooth(.98,.86,std::hypot(c/.36,(around-.5)/.40)); } break;                                   // pale drops on a dark ground
    case 3: k=smooth(-.15,.10,std::sin(2*kPi*(at+turn))+.10); break;                                                                             // a band that winds round it
    default: k=smooth(.05,.95,t); break; }                                                                          // a band that winds round it
    k*=smooth(.10,.46,l+.05*std::sin(2*kPi*(turn*3+.2))); k=std::max(k*w.ringDark,smooth(.90,.985,t)*.9); high+=.35*std::sin(2*kPi*at); return mix(pale,dark,std::clamp(k,0.,1.));
}

/// The skin of a face close up: pores, fine creases, blood under thin places, freckles. Heights as Dot has them; every people that stands as we do.
struct Finish { double high=0, shade=1, red=0, rough=0, dots=0; };
inline Finish finished(const Body& b, const Stand& w, V P, V q, double mid, double fine) {
    const double x=std::fabs(q.x), y=q.y, H=b.genome.trunk, B=w.ball, ey=y-w.eye.y; Finish o; const auto cut=[](double d, double r) { return std::exp(-d*d/(r*r)); }; const double front=smooth(.02,.16,q.z), wob=.006*mid+.003*fine; double deep=0; const auto fold=[&](double k, double by, double to) { o.high+=by*k; deep=std::max(deep,to*k); };
    float b1=0, b2=0, own=0; const float pore=float(H*.0017); detail::cells(float(P.x)/pore,float(P.y)/pore,float(P.z)/pore,std::uint32_t(b.genome.seed)+51,b1,b2,own); const double where=std::clamp(.35+.65*smooth(.16,-.05,y)*front+.25*mid,0.,1.); fold(smooth(.30,.05,b1)*where,-.60,.07); o.high+=.20*where*smooth(.02,.30,b2-b1);
    { float c1=0, c2=0, own2=0; const float k=float(H*.0052); detail::cells(float(P.x)/k,float(P.y)/k,float(P.z)/k,std::uint32_t(b.genome.seed)+52,c1,c2,own2); const double r=.10+.16*own2; o.dots=smooth(r+.10,r-.04,c1)*(own2>.45f ? 1 : 0)*std::clamp(.25+.9*mid+.55*cut(std::hypot(x-.13,ey+B*1.6),.11)*front+.35*smooth(.18,.34,y),0.,1.); }      // freckles, thicker over the cheeks and the crown
    const double age=(.35+.95*w.folds)*(w.pleats>0 ? .35 : 1), L=w.low+w.smile*x*x;
    for (int i=0;i<2;++i) { const double at=-B*(1.42+.24*i)-.35*std::pow(std::max(0.,std::fabs(x-w.eye.x)-.02),1.4)*(1-.3*i); fold(cut(ey-at+wob*.4,.0040+.001*i)*smooth(w.eye.x-B*1.5,w.eye.x-B*.7,x)*smooth(w.eye.x+B*1.3,w.eye.x+B*.4,x)*front*age,-1.5+.4*i,.11); }      // under the eye
    for (int i=0;i<3;++i) { const double at=B*(2.35+.62*i)+.028*std::sin(x*11+i*.8)+wob; fold(cut(ey-at,.0042)*smooth(.24,.12,x)*front*age*(1-.75*w.bulb)*(1-.2*i),-1.7,.14); }      // across the brow
    if (w.trunk<=0) { const double t=(w.low+.145-y)/.165, at=.052*w.broad+.020+.075*std::max(0.,t); fold(cut(x-at-wob*.5,.0060+.003*t)*smooth(-.05,.12,t)*smooth(1.05,.70,t)*front*age,-2.4,.24); }      // from the wing of the nose to the corner of the mouth
    { const double in=smooth(w.mouth+.008,w.mouth-.02,x), lip=in*smooth(.050,.030,std::fabs(y-L))*smooth(.004,.012,std::fabs(y-L)), ray=.5+.5*std::cos(x*300+5*mid+(y>L ? 0 : 1.7)); fold(lip*std::pow(ray,4.)*front,-.45,.08); }      // the lips
    fold(cut(std::hypot((x-w.mouth-.010)*1.3,y-L+.004),.012)*front,-1.6,.30);
    for (int i=0;i<2;++i) fold(cut(y-w.low+.075+.012*i+.9*x*x+wob,.0055)*smooth(.055,.02,x)*front*age,-1.2,.10);      // over the chin
    o.shade=(1-deep)*(1+.05*where*(own-.5)); o.red=front*(.30*cut(std::hypot(x-.17*w.face,ey+B*2.0),.070)+.22*cut(std::hypot(x-w.eye.x,ey),B*1.7)+.25*cut(std::hypot(x,y-w.low-.125),.050)); o.rough=.10*deep-.05*smooth(.10,.0,std::fabs(x))*smooth(w.low+.10,w.low+.16,y)*front;
    return o;
}

/// The tresses themselves: they rise from the skull, bend over and lie down on the shoulders, before or behind, over whatever is worn there.
inline void Maker::tresses() {
    const Stand& u=f.own; if (!u.lockCount) return; const int first=u.lockCount-u.mids; const V nape=body.bones[std::size_t(neck_)].at; const int chest=spine[2]; const double W=g.wide*u.shoulder;
    for (int k=0;k<u.lockCount;++k) { const bool mid_=k>=first; for (int o:{1,-1}) { if (mid_ && o<0) break; const double q=u.locks>1 ? double(k)/(std::min(3,u.locks)-1) : .3; const bool before=!mid_ && q<.45 && u.lockAhead; const V side{double(o),1,1}; const auto on=[&](V v) { return V{v.x*side.x,v.y,v.z}; };
        const double L=s*u.lock*(mid_ ? .92 : 1-.17*k), up=s*u.rise*(1-.25*k), R=s*u.lockFat*(mid_ ? .85 : 1-.08*k); V p=mid+on(u.lockAt[k])*s, way=on(u.lockWay[k]); const int n=std::clamp(int((L+up)/s*(u.lockForm==3 ? 40 : 28)),30,96); const double step=(L+up)/n; Thin t; t.what=0; t.kind=248;
        const double x1=mid_ ? (k-first-(u.mids-1)*.5)*.040*H : before ? .058*H*W : (.046+.026*k)*H*W, z1=before ? .062*H : -.060*H; const V over{o*x1,nape.y-.012*H,nape.z+z1}, low{mid_ ? x1 : o*(before ? .036 : .040+.012*k)*H,nape.y-.36*H,nape.z+(before ? .115 : -.095)*H}; const double least=.017*H;
        for (int i=0;i<=n;++i) { const double v=double(i)/n, far_=v*(L+up)/s, r=R*std::max(.03,std::pow(std::max(0.,1-std::pow(v,u.lockForm==2 ? 6. : 2.)*.985),.55))*(u.lockForm==2 ? mix(1,.66,smooth(.05,.55,v))+.62*smooth(.62,.90,v) : mix(1,u.lockForm==1 ? .85 : .62,smooth(.15,1.,v)))*(1+.05*std::sin(v*kPi*3)+(u.lockForm==3 ? .13*smooth(.2,.5,far_)*std::sin(far_*2*kPi*std::max(2.6,u.rings)) : 0)), flat=u.lockForm==1 ? mix(1,.42,smooth(.15,.60,far_)) : 1, broad=u.lockForm==1 ? mix(1,1.22,smooth(.15,.60,far_)) : 1; const V x=unit(cross(way,V{0,0,1})+V{1e-6,0,0}), y=cross(x,way); std::vector<V> ring; for (int j=0;j<=18;++j) { const double a=-2*kPi*j/18; ring.push_back(p+x*(std::cos(a)*r*o*broad)+y*(std::sin(a)*r*.94*flat)); } t.rows.push_back(ring);
            const double a=smooth(nape.y+.035*H,nape.y-.085*H,p.y); t.weights.push_back({{head,1-a},{chest,a}}); if (i==n) break;
            const double gone=v*(L+up); V to; if (gone<up*.8) to=unit(V{o*(mid_ ? 0. : .16),1,mid_ ? -.6 : -.12}); else if (p.y>over.y+.03*H) to=unit(over-p); else to=unit(mix(low,p+V{0,-.2*H,0},.35)-p); if (v>.80) to=unit(to+V{o*u.lockCurl*.8,.35*std::fabs(u.lockCurl),before ? .45 : -.45}*((v-.80)*3.5)); way=unit(way+(to-way)*std::min(.9,step/(s*.20))); p=p+way*step;
            const double hold=smooth(mid.y+.10*s,nape.y+.03*H,p.y), gap=r*.93+least*hold; for (int e=0;e<4;++e) { const double d=flesh.at(p); if (gone>.22*s && d<gap) p=p+flesh.slope(p,.006*H)*((gap-d)*.8); } }
        thin.push_back(std::move(t)); } }
}

} // namespace aiverse::genesis::creature::hominid
