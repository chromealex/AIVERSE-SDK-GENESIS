#pragma once
// The stuffs of a tree with a village, painted piece by piece: straws, rods, planks, cords and plates of bark are laid one over another by
// their height, as they lie in a heap, and light and shade come from that height. Included by CreatureSkin.h.
#include "Creature.h"

namespace aiverse::genesis::creature::arbor {

/// Natural colours, linear, with a little of the planet's own.
struct Stain { V wood, grey, ridge, furrow, straw, moss, cord, hide; };
inline Stain stain(const Genome& g) {
    Stain o; o.wood=mix(V{.185,.120,.072},g.belly,.18); o.grey=mix(V{.165,.146,.120},g.belly,.08); o.ridge=mix(V{.205,.148,.108},g.base,.30); o.furrow=o.ridge*.26; o.straw=mix(V{.370,.285,.160},g.belly,.10); o.moss=mix(V{.050,.075,.016},g.mark,.25); o.cord={.215,.160,.092}; o.hide={.150,.088,.050}; return o;
}

/// A place in the pictures with the height of what lies on it. x runs across (v), y along (u); both meet themselves at the ends.
struct Canvas {
    int w, h; float k; std::vector<float> z, rough, glow; std::vector<V> c;       // k: pixels to a metre; z in metres
    Canvas(int W, int H, float K, V base, float low=-1):w(W),h(H),k(K),z(std::size_t(W)*H,low),rough(std::size_t(W)*H,.76f),glow(std::size_t(W)*H,0),c(std::size_t(W)*H,base) {}
    std::size_t at(int x, int y) const { x%=w; y%=h; return std::size_t(y<0 ? y+h : y)*w+std::size_t(x<0 ? x+w : x); }
    /// Something round and long along a way of 0..1: way(t,x,y,z,r) in metres; paint(t,d) its colour, d across from -1 to 1.
    template<class Way, class Paint> void lay(float metres, float flat, const Way& way, const Paint& paint, float rough_=.76f) {
        const int n=std::max(2,int(metres*k*1.25f)); float x0, y0, z0, r0; way(0.f,x0,y0,z0,r0);
        for (int i=1;i<=n;++i) { const float t=float(i)/n; float x, y, q, r; way(t,x,y,q,r); float dx=x-x0, dy=y-y0; const float l=std::sqrt(dx*dx+dy*dy)+1e-9f; dx/=l; dy/=l; x0=x; y0=y; const float R=std::max(r*k,.55f); const int m=int(R*1.3f)+1;
            for (int j=-m;j<=m;++j) { const float d=float(j)/float(m); if (std::fabs(d)>.999f) continue; const std::size_t a=at(int(std::floor(x*k-dy*d*R)),int(std::floor(y*k+dx*d*R))); const float up=q+r*flat*std::sqrt(1-d*d); if (up>z[a]) { z[a]=up; c[a]=paint(t,d); rough[a]=rough_; } } }
    }
    template<class F> void each(const F& f) { for (int y=0;y<h;++y) for (int x=0;x<w;++x) f(x,y,std::size_t(y)*w+x); }
    /// The height smoothed over a square of 2r+1 pixels, and round the ends.
    std::vector<float> soft(const std::vector<float>& a, int r) const {
        std::vector<float> t(a.size()), o(a.size()); const float s=1.f/float(2*r+1); r=std::min(r,std::min(w,h)/2-1); if (r<1) return a;
        for (int y=0;y<h;++y) { float sum=0; for (int i=-r;i<=r;++i) sum+=a[at(i,y)]; for (int x=0;x<w;++x) { t[std::size_t(y)*w+x]=sum*s; sum+=a[at(x+r+1,y)]-a[at(x-r,y)]; } }
        for (int x=0;x<w;++x) { float sum=0; for (int i=-r;i<=r;++i) sum+=t[at(x,i)]; for (int y=0;y<h;++y) { o[std::size_t(y)*w+x]=sum*s; sum+=t[at(x,y+r+1)]-t[at(x,y-r)]; } }
        return o;
    }
    /// How open to the sky every point lies among its neighbours.
    std::vector<float> hollows() const {
        std::vector<float> o(z.size(),1); for (const float reach:{.008f,.030f,.090f}) { const int r=int(reach*k); if (r<1) continue; const auto s=soft(soft(z,r),r); const float deep=reach*.55f; for (std::size_t i=0;i<o.size();++i) o[i]*=1/(1+1.1f*std::max(0.f,s[i]-z[i])/deep); } return o;
    }
};

inline float soft01(float a, float b, float x) { const float t=std::clamp((x-a)/(b-a),0.f,1.f); return t*t*(3-2*t); }

inline Canvas painted(const Genome& g, int what, int kind, int w, int h) {
    const Swatch q=swatch(g,what,kind); const Stain s=stain(g); const float W=float(q.wide), H=float(q.tall); Canvas o(w,h,float(w)/W,s.wood); const std::uint32_t own=std::uint32_t(g.seed); Dice dice(g.seed^std::uint64_t(what*977+kind*31+5)); const auto in=[&](double a, double b) { return float(dice.in(a,b)); };
    const float ky=float(h)/H; const auto U=[&](int y) { return (float(y)+.5f)/float(h); }; const auto Vv=[&](int x) { return (float(x)+.5f)/float(w); }; (void)ky;
    // Fine noise in cells of a x b metres, round the ends.
    const auto fuzz=[&](float u, float v, float a, float b, int n) { return tiled(u,v,std::max(2,int(std::lround(W/a))),std::max(2,int(std::lround(H/b))),own+std::uint32_t(n)); };
    switch (what) {
    case Bark: if (kind==0) {
        o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x); float who=0, chip=0; const float bend=.10f*fuzz(u,v,.5f,.8f,20), high=furrows(u,v,own,&who), scale=plates(u+.004f*fuzz(u,v,.10f,.10f,21),v+bend*.02f,41,26,.7f,own+22,chip), flake=soft01(.0f,.22f,scale), wide=fuzz(u,v,1.1f,1.3f,23), hand=fuzz(u,v,.22f,.30f,24), fibre=fuzz(u,v+.004f*bend,.007f,.16f,25), fine=fuzz(u,v,.0035f,.045f,26), pit=fuzz(u,v,.013f,.013f,27);
            o.z[i]=high*float(kFurrow)*.62f+high*(flake*.0085f+chip*.0060f)+fibre*.0028f+fine*.0011f+pit*.0009f;
            const float top=soft01(.25f,.95f,high); V c=mix(s.furrow*1.5,s.ridge,soft01(.05f,.62f,high)); c=mix(c,s.grey*.70,top*(.35+.35*chip+.18*wide)); c=c*(1+.22*(who-.5)+.20*(chip-.5)+.14*fibre+.12*fine+.10*hand); c=mix(c,c+V{.030,.010,.002},.5*soft01(.35f,.0f,high)); o.c[i]=c; o.rough[i]=.90f; });
        // Strands that peel off along the grain.
        for (int i=0;i<900;++i) { const float x=in(0,W), y=in(0,H), L=in(.06,.34), r=in(.0016,.0045), lean=in(-.03,.03), z0=float(kFurrow)*.62f*furrows(y/H,x/W,own)+.004f; if (z0<.022f) continue; const V c=mix(s.ridge,s.grey,in(.1,.7))*in(.6,1.25); o.lay(L,1.f,[&](float t, float& X, float& Y, float& Z, float& R) { X=x+lean*t+.006f*std::sin(t*5+x*40); Y=y+L*t; Z=z0+.004f*std::sin(3.14f*t); R=r*std::sin(3.14f*std::min(1.f,t*.9f+.1f)); },[&](float t, float d) { return c*(1+.10*std::sin(t*40+d*3)); }); }
        // Moss in cushions where the bark is broad, lichen as pale rags.
        o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), broad=.62f*fuzz(u,v,.42f,.55f,30)+.55f*fuzz(u,v,.15f,.19f,31)+.36f*fuzz(u,v,.05f,.05f,32), high=o.z[i]/.06f, m=.8f*soft01(.60f,1.0f,broad+.22f*high); if (m>0) { const float tuft=fuzz(u,v,.0075f,.0075f,33), t2=fuzz(u,v,.022f,.020f,34); o.z[i]+=m*(.007f+.0035f*tuft+.004f*t2); o.c[i]=mix(o.c[i],s.moss*(1.05+.45*tuft+.35*t2),m*.94); o.rough[i]=.95f; }
            const float l=soft01(.52f,.66f,fuzz(u,v,.17f,.19f,35)+.5f*fuzz(u,v,.07f,.07f,36)+.30f*fuzz(u,v,.02f,.02f,37))*(1-m)*soft01(.35f,.7f,high); if (l>0) { const float rag=fuzz(u,v,.010f,.010f,38); o.z[i]+=l*.0016f*(1+rag); o.c[i]=mix(o.c[i],V{.215,.225,.175}*(1+.22*rag),l*.5); } });
      } else {
        // A peeled pole: silvery wood with checks along it, knots and rags of bark.
        o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), bend=.03f*fuzz(u,v,.2f,.5f,40), fibre=fuzz(u,v+bend,.006f,.35f,41), fine=fuzz(u,v+bend,.0028f,.10f,42), wide=fuzz(u,v,.20f,.40f,43), check=std::fabs(fuzz(u,v+bend,.045f,.55f,44)), rag=soft01(.30f,.42f,fuzz(u,v,.12f,.45f,45)+.4f*fuzz(u,v,.03f,.12f,46)); const float crack=soft01(.05f,.0f,check);
            o.z[i]=.0012f*fibre+.0007f*fine+.0016f*wide-.006f*crack+rag*(.0035f+.0012f*fuzz(u,v,.012f,.05f,47)); V c=mix(s.wood,s.grey,.62+.25*wide)*(1+.16*fibre+.12*fine); c=mix(c,s.ridge*(.8+.25*fine),.9*rag); o.c[i]=mix(c,s.furrow*.7,.85*crack*(1-rag)); o.rough[i]=.76f; });
        for (int i=0;i<9;++i) { const float x=in(0,W), y=in(0,H), r=in(.008,.018); o.lay(r*1.6f,.5f,[&](float t, float& X, float& Y, float& Z, float& R) { X=x; Y=y+r*1.6f*(t-.5f); Z=.001f; R=r*std::sin(3.14f*(t*.8f+.1f)); },[&](float t, float d) { return mix(s.furrow,s.wood*.6,std::fabs(std::sin(9*std::hypot(d,2*t-1)))); }); }
      } break;
    case Boards: {
        const float P=W/4; struct Knot { float x, y, r; }; std::vector<Knot> knots[4]; for (auto& k:knots) for (int i=0,n=2+dice.pick(4);i<n;++i) k.push_back({in(.04,P-.04),in(.1,H-.1),in(.009,.022)});
        o.each([&](int x, int y, std::size_t i) { const float u=U(y), X=Vv(x)*W, Y=u*H; const int n=std::min(3,int(X/P)); const float a=X-n*P, e=std::min(a,P-a); float bend=.008f*tiled(u,0,2,7,own+50+n)+.004f*tiled(u,0,2,23,own+54+n), knot=0, eye=9; for (const auto& k:knots[n]) { const float dx=a-k.x, dy=Y-k.y, d=std::sqrt(dx*dx+dy*dy*.12f)/k.r; bend+=(dx>0 ? 1.f : -1.f)*k.r*1.1f*std::exp(-d*d*.35f); knot=std::max(knot,soft01(1.15f,.85f,std::sqrt(dx*dx+dy*dy*.7f)/k.r)); eye=std::min(eye,std::sqrt(dx*dx+dy*dy*.7f)/k.r); }
            const float across=a+bend, ring=.5f+.5f*std::sin((across*across*9+across*(1.1f+.25f*n))*170+n*2.f), fibre=tiled(u,(across+n*P+.05f)/W,int(W/.0045f),9,own+58), fine=tiled(u,(across+n*P+.05f)/W,int(W/.0022f),40,own+59), wide=fuzz(u,Vv(x),.12f,.5f,60), wear=fuzz(u,Vv(x),.30f,.7f,61), adze=tiled(u,(a+n*P)/W,9,21,own+62), split=std::fabs(tiled(u,(across+n*P)/W,int(W/.055f),4,own+63)), crack=soft01(.030f,.0f,split)*soft01(-.1f,.35f,tiled(u,(a+n*P)/W,12,7,own+64));
            const float edge=soft01(.0f,.011f+.005f*wide,e); o.z[i]=.010f*edge+.0010f*fibre+.0006f*fine+.0016f*ring*(1-knot)+.0026f*adze-.0065f*crack+.0015f*knot;
            const double tone=.86+.09*n; V c=mix(s.wood*(.92+.10*n),s.grey,std::clamp(.50+.40*wear+.10*(n%2),0.,1.)); c=c*(tone*(1+.20*fibre+.12*fine-.17*ring+.10*wide)); c=mix(c,s.furrow*(1.2+.8*std::sin(eye*9)),.75*knot); c=mix(c,s.furrow*.45,.9*crack); const double dirt=soft01(.028f,.0f,e)*.6+.35*soft01(.1f,.8f,wide); c=mix(c,c*.42,dirt); const double rub=soft01(.2f,.8f,wear+.3f*fibre)*(1-dirt); o.c[i]=mix(c,c*1.18+V{.012,.010,.006},rub); o.rough[i]=float(.80-.16*rub); });
        // Pegs that hold the planks.
        for (int n=0;n<4;++n) for (float y:{.10f,.14f,1.55f,1.59f,3.06f,3.10f}) { const float x=n*P+(int(y*100)%2 ? .30f : .72f)*P+in(-.01,.01), Y=y+in(-.01,.01); o.lay(.016f,.35f,[&](float t, float& X, float& Yy, float& Z, float& R) { X=x; Yy=Y+.016f*(t-.5f); Z=.0095f; R=.0085f*std::sqrt(std::max(.05f,1-(2*t-1)*(2*t-1))); },[&](float, float d) { return s.wood*(.55-.2*std::fabs(d)); },.7f); }
      } break;
    case Weave: if (kind==1 || kind==3) {      // undyed cloth, a light grey for the colour of whoever wears it: threads over and under, thicker here and there; wool in a slant and with hair on it
        const float th=kind==1 ? .0011f : .0022f; const int across=int(W/th)/4*4, along=int(H/th)/4*4; o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), a=v*float(across), b=u*float(along); const int p=int(a), q=int(b); const float da=2*(a-float(p))-1, db=2*(b-float(q))-1, one=part(mixed(p,1,own)), two=part(mixed(q,2,own)); const bool over=kind==1 ? (p+q)%2 : (p+q)%4<2; const float top=over ? 1-.75f*da*da : 1-.75f*db*db, wide=fuzz(u,v,.04f,.05f,75), hand=fuzz(u,v,.012f,.016f,76), hair=fuzz(u,v,.0016f,.012f,78), slub=over ? soft01(.86f,1.f,one) : soft01(.88f,1.f,two);
            const float n=kind==1 ? .03f : .13f; o.c[i]=V{.80,.80,.80}*double((.86f+.10f*(over ? one : two)+.05f*wide+.05f*hand+n*hair)*(.70f+.30f*top)); o.z[i]=th*.30f*top+th*.25f*slub+.0005f*hand+(kind==3 ? .0006f*hair : 0); o.rough[i]=.92f; });
      } else if (kind==2) {      // a band with an ornament, thread by thread: the motif of the people in their colours
        const auto& wear=g.face.own.wear; const V one=wear.trim*.85, two=mix(wear.cloth,V{.9,.85,.7},.45)*.9, dark=mix(one,V{.05,.04,.04},.72); const int across=30, along=144; o.each([&](int x, int y, std::size_t i) { const float a=Vv(x)*across, b=U(y)*along; const int p=int(a), q=int(b); const float da=2*(a-float(p))-1, db=2*(b-float(q))-1; const bool over=(p+q)%2; const float top=over ? 1-.7f*da*da : 1-.7f*db*db; const int c=std::abs(p-15), k=q%24, m=std::abs(k-12); V C=two; bool on=false; switch (wear.motif%8) { case 0: on=(m+c)%8<3; break; case 1: on=std::abs(m-c)<3 || (m<3 && c<3); break; case 2: on=(m/3+c/3)%2; break; case 3: on=(k/3-c/3+16)%4<2; break; case 4: on=std::abs(int(6*std::sin(k*.2618f)+.5f)+15-p)<3; break; case 5: on=m*m+(c*c)*1.4f<70 && m*m+c*c*1.4f>26; break; case 6: on=k%12<2 || c%5==0; break; default: on=(m<9-c) || (c>9 && m>8); break; }
            if (on) C=one; if (c>=13) C=dark; else if (c==12) C=one; o.c[i]=C*double(.62f+.38f*top)*double(.88f+.24f*part(mixed(p*61+q,5,own))); o.z[i]=.0004f*top+(on ? .0004f : 0); o.rough[i]=.90f; });
      } else if (g.guise>=10) {
        // Cloth: threads over and under, thicker here and there, and a band of another colour along each hem.
        const int across=int(W/.0016f)/2*2, along=int(H/.0016f)/2*2; const V line{.60,.53,.41}; o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), a=v*float(across), b=u*float(along); const int p=int(a), q=int(b); const float da=2*(a-float(p))-1, db=2*(b-float(q))-1, one=part(mixed(p,1,own)), two=part(mixed(q,2,own)); const bool over=(p+q)%2; const float top=over ? 1-.75f*da*da : 1-.75f*db*db, wide=fuzz(u,v,.10f,.14f,75), hand=fuzz(u,v,.020f,.026f,76), crease=fuzz(u,v+.02f*wide,.045f,.20f,77);
            const float edge=std::min(u,1-u)*H, band=std::max(soft01(.012f,.013f,edge)*soft01(.027f,.026f,edge),soft01(.032f,.033f,edge)*soft01(.037f,.036f,edge)); V c=line*(.80+.16*(over ? one : two)+.12*wide+.07*hand)*(.62+.38*top); c=mix(c,V{c.x*.30,c.y*.24,c.z*.20},.85*band); c=c*(1-.25*soft01(.010f,.0f,edge)); o.z[i]=.0004f*top+.0022f*crease+.0007f*hand; o.c[i]=c; o.rough[i]=.88f; });
      } else {
        // Wattle: rods in and out between stakes over a daub of clay.
        o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), n=fuzz(u,v,.03f,.03f,70); o.z[i]=-.020f+.004f*n; o.c[i]=mix(s.furrow,V{.085,.058,.036},.5)*(.8+.35*n); o.rough[i]=.95f; });
        const int stakes=6; const float gap=W/stakes; for (int i=0;i<stakes;++i) { const float x=gap*(i+.5f)+in(-.012,.012), r=in(.013,.018); const V c=mix(s.wood,s.grey,in(.2,.8))*in(.7,1.); o.lay(H,1,[&](float t, float& X, float& Y, float& Z, float& R) { X=x; Y=H*t; Z=-.002f; R=r; },[&](float t, float d) { return c*(1+.15*std::sin(d*9+t*7)); }); }
        const int rows=int(H/.0195f); for (int j=0;j<rows;++j) { const float y=(j+.5f)*H/rows; float x=in(0,W); const float end=x+W; while (x<end-.02f) { const float L=std::min(in(.7,1.6),end-x+.05f), r=in(.0068,.0118), x0=x, y0=y+in(-.003,.003), t0=in(0,6), sag=in(-.004,.004); const double pick=dice.roll(); const V c=(pick<.45 ? mix(s.wood,s.grey,in(.1,.6)) : pick<.75 ? s.ridge*1.25 : mix(s.straw,s.wood,.6)*.8)*in(.68,1.18); const float bark=in(0,1);
                o.lay(L,1,[&](float t, float& X, float& Y, float& Z, float& R) { X=x0+L*t; Y=y0+sag*std::sin(t*5+t0)+.0018f*std::sin(X*31+t0); Z=.0125f*std::sin(3.14159f*(X/gap)+(j%2 ? 3.14159f : 0)); R=r*(1-.35f*t); },[&](float t, float d) { const double peel=bark>.5f && std::sin(t*L*23+t0+d)>.55 ? 1.35 : 1; return c*(peel*(1+.13*std::sin(d*7+t0)+.10*std::sin(t*L*160+t0*3)-.35*d*d)); }); x+=L-.03f; } }
        o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), m=soft01(.45f,.8f,fuzz(u,v,.4f,.35f,71)+.4f*fuzz(u,v,.05f,.05f,72)); o.c[i]=mix(o.c[i],o.c[i]*.55+V{.010,.012,.004},m*.6); });
      } break;
    case Thatch: {
        for (auto& c:o.c) c=s.straw*.10; std::fill(o.z.begin(),o.z.end(),-.01f); const int courses=6, each=int(W/.0052f); const float step=H/courses;
        for (int j=courses-1;j>=0;--j) for (int i=0;i<each;++i) { const float x=(i+in(0,1))*W/each, L=in(.24,.42), low=j*step+in(-.035,.035)+.020f*std::sin(x*2*3.14159f/W*5+j*2)+.014f*std::sin(x*2*3.14159f/W*17+j*5), lean=in(-.045,.045)+.02f*std::sin(x*2*3.14159f/W*9+j), r=in(.0016,.0036), rise=in(.012,.030), bow=in(-.008,.008); const double pick=dice.roll(), old=.5+.5*tiled(j/6.f,x/W,7,6,own+80); V c=pick<.12 ? s.straw*.38 : pick<.30 ? mix(s.straw,V{.16,.15,.13},.75) : pick<.42 ? s.straw*1.35 : mix(s.straw,s.grey,.35*old); c=c*(in(.70,1.18)*(.80+.30*old));
                o.lay(L,1,[&](float t, float& X, float& Y, float& Z, float& R) { X=x+lean*(1-t)+bow*std::sin(3.14f*t); Y=low+L*t; Z=rise*(1-t)*(1-t)+.002f; R=r*(1-.3f*t); },[&](float t, float d) { return c*((t<.03f ? 1.25 : 1)*(1-.22*d*d)*(.62+.38*soft01(1.f,.35f,t))); },.72f); }
        o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), m=soft01(.40f,.85f,fuzz(u,v,.5f,.3f,81)+.45f*fuzz(u,v,.08f,.06f,82)); if (m>0) { const float t=fuzz(u,v,.008f,.008f,83); o.c[i]=mix(o.c[i],s.moss*(1.3+.5*t),m*.26); o.z[i]+=m*.004f*(1+t); } });
      } break;
    case Leaf: o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), mid=std::fabs(v-.5f)*2, side=v<.5f ? 1.f : 2.f, rib=soft01(.085f,.03f,mid), q=u*24-mid*3.2f+side*.5f, f=q-std::floor(q), vein=soft01(.13f,.02f,std::min(f,1-f)), hand=tiled(u,v,3,9,own+90), wide=tiled(u,v,2,4,own+91), cell=tiled(u,v,std::max(4,w/5),std::max(8,h/5),own+92), old=soft01(.45f,1.05f,u+.35f*hand+.25f*mid), bite=soft01(.72f,.80f,tiled(u,v,5,19,own+93));
            V c=mix(g.mark,V{.040,.085,.022},.42); if (kind) c=mix(c,mix(g.accent*.55,V{.10,.05,.02},.45),.8); c=c*(.92+.22*wide+.10*cell); c=mix(c,V{.17,.12,.035},.42*old); c=mix(c,c*1.5+V{.012,.015,.006},.36*vein); c=mix(c,mix(g.belly,V{.20,.22,.09},.6),.55*rib); c=mix(c,V{.075,.045,.022},.8*bite); o.c[i]=c; o.z[i]=.0012f*rib-.0010f*vein+.0004f*cell+.0016f*std::sin(3.14159f*f); o.rough[i]=float(.46+.18*old+.15*bite); }); break;
    case Hide: if (kind==1 || kind==3) { o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), wide=fuzz(u,v,.07f,.08f,100), hand=fuzz(u,v,.02f,.025f,101), pore=fuzz(u,v,.0028f,.0028f,102), fine=fuzz(u,v,.0014f,.0014f,104), crease=std::fabs(fuzz(u+.03f*wide,v+.03f*hand,.022f,.030f,103)), crack=std::fabs(fuzz(u+.05f*hand,v,.008f,.011f,105)); const float line=soft01(.08f,.0f,crease), web=soft01(.10f,.0f,crack), worn=soft01(.15f,.8f,wide+.5f*hand);
            o.z[i]=.0009f*hand+.00035f*pore-.0004f*line-.0004f*web; double k=.80*double(.80f+.10f*wide+.09f*hand+.06f*pore+.04f*fine-.13f*line-.09f*web+.16f*worn); V c{k,k,k}; if (kind==3) { const float e=std::min(v,1-v)*W, seam=soft01(.0012f,.0006f,std::fabs(e-.0050f)), st=std::fmod(u*H,.0080f)<.0052f ? 1.f : 0.f; c=c*(1-.45*double(soft01(.0025f,.0f,e))-.30*double(seam*(1-st))); if (seam*st>0) c=mix(c,V{.80,.76,.66},.9*double(seam*st)); o.z[i]+=.0006f*seam*st-.0008f*seam*(1-st); } o.c[i]=c; o.rough[i]=.58f+.10f*hand; }); break; }
      if (kind==2) { V own{.42,.30,.19}; for (const auto& p:g.face.own.wear.pieces) if (p.of.kind==creature::Stuff::Fur) { own=p.of.colour; break; } o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), bend=.05f*fuzz(u,v,.03f,.05f,110), a=fuzz(u,v+bend,.0011f,.030f,111), b=fuzz(u,v+bend,.0024f,.045f,112), wide=fuzz(u,v,.02f,.035f,113); o.z[i]=.0011f*b+.0006f*a+.0010f*wide; const double k=.80*double(.72f+.20f*b+.15f*a+.10f*wide); o.c[i]=own*(k/.80)*(.86+.22*double(soft01(-.5f,.6f,wide))); o.rough[i]=.95f; }); break; }
      o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), wide=fuzz(u,v,.30f,.35f,100), hand=fuzz(u,v,.06f,.07f,101), fine=fuzz(u,v,.006f,.006f,102), crease=std::fabs(fuzz(u+.03f*wide,v+.03f*hand,.07f,.11f,103)); const float line=soft01(.05f,.0f,crease), hem=std::min(std::min(u,1-u)*H,std::min(v,1-v)*W), seam=soft01(.006f,.003f,std::fabs(hem-.030f)), stitch=seam*(std::sin((std::min(u,1-u)*H<.034f ? v*W : u*H)*260)>0 ? 1.f : 0.f);
            o.z[i]=.0035f*wide+.0016f*hand+.0005f*fine-.0012f*line-.003f*seam+.0045f*stitch; V c=s.hide*(1+.32*wide+.18*hand+.10*fine); c=mix(c,c*1.7+V{.02,.015,.01},.30*soft01(.2f,.7f,hand)); c=mix(c,s.hide*.35,.32*line+.4*soft01(.03f,.0f,hem)); o.c[i]=mix(c,s.cord,.85*stitch); o.rough[i]=.68f; }); break;
    case Lamp: o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), d=std::hypot(u-.5f,v-.5f)*2, hand=fuzz(u,v,.10f,.12f,110), vein=soft01(.10f,.0f,std::fabs(fuzz(u,v,.13f,.16f,111))); o.c[i]=mix(V{.62,.40,.17},V{.34,.17,.055},soft01(.1f,1.1f,d))*(1+.18*hand-.30*vein); o.z[i]=.0010f*hand+.0012f*vein; o.rough[i]=.42f; o.glow[i]=float(1-.55*soft01(.2f,1.1f,d))*(1-.3f*vein); }); break;
    case Rope: if (kind==2) {      // a plait of three, light, for any colour
        for (auto& c:o.c) c={.10,.10,.10}; std::fill(o.z.begin(),o.z.end(),-.01f); const int turns=4; for (int j=0;j<3;++j) o.lay(H*1.6f,1.f,[&](float t, float& X, float& Y, float& Z, float& R) { Y=H*t; const float a=(t*turns+j/3.f)*6.2832f; X=W*(.5f+.27f*std::sin(a)); Z=.0035f*std::cos(2*a); R=W*.21f; },[&](float t, float d) { return V{.80,.80,.80}*double(.92f-.30f*d*d+.10f*std::sin((t*H/.0016f+d*2)*6.2832f)); });
      } else {
        for (auto& c:o.c) c=s.cord*.14; std::fill(o.z.begin(),o.z.end(),-.01f);
        if (kind) { const int turns=11; for (int j=0;j<turns;++j) { const float y=(j+.5f)*H/turns, r=H/turns*.56f, z0=in(-.002,.003), tone=in(.8,1.12), t0=in(0,6); o.lay(W,1,[&](float t, float& X, float& Y, float& Z, float& R) { X=W*t; Y=y+.0025f*std::sin(t*6.2832f+t0); Z=z0; R=r; },[&](float t, float d) { const float strand=std::sin((t*W/.020f+d*.9f)*6.2832f), hair=std::sin((t*W/.0045f-d*3)*6.2832f); return s.cord*(tone*(.84+.26*strand+.10*hair)); }); } }
        else { for (int j=0;j<3;++j) { const float z0=.0f, wind=.075f; o.lay(H*1.25f,1,[&](float t, float& X, float& Y, float& Z, float& R) { Y=H*t; const float a=Y/H*std::round(H/wind); X=W*(a+j/3.f); Z=z0; R=W/3*.42f; },[&](float t, float d) { return s.cord*(.88-.35*d*d+.18*std::sin((t*H/.006f+d*2)*6.2832f)); }); } }
      } break;
    default: if (kind) {      // 1 beaten metal, 2 bone, horn, stone: light, for any colour
        o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), dent=fuzz(u,v,.006f,.006f,130), wide=fuzz(u,v,.02f,.02f,131), scratch=fuzz(u,v,.0012f,.014f,132); const double k=.80*double((kind==1 ? .84f : .88f)+.07f*wide+(kind==1 ? .08f*scratch+.06f*dent : .06f*dent)); o.c[i]={k,k,k}; o.z[i]=(kind==1 ? .0005f : .0002f)*dent+.0002f*scratch; o.rough[i]=kind==1 ? .30f+.08f*wide : .42f; });
      } else {
        const float cx=W*.5f+.012f, cy=H*.5f-.008f; o.each([&](int x, int y, std::size_t i) { const float u=U(y), v=Vv(x), dx=v*W-cx, dy=u*H-cy, a=std::atan2(dy,dx), d=std::hypot(dx,dy)*(1+.05f*std::sin(a*3+1)+.03f*std::sin(a*7)), ring=.5f+.5f*std::sin(d*520+3*std::sin(d*40)), ray=std::fabs(std::sin(a*4.5f+.35f*std::sin(d*30))), crack=soft01(.05f+.10f*d/W,.0f,ray)*soft01(.02f,.08f,d)*soft01(.0f,.4f,fuzz(u,v,.2f,.2f,120)+.3f), saw=std::sin((u*H+.18f*v*W)*900); V c=mix(s.wood*1.15,s.grey,.35+.3*fuzz(u,v,.12f,.12f,121))*(.88+.18*ring+.05*saw); c=mix(c,s.wood*.55,.6*soft01(.17f,.24f,d)); o.c[i]=mix(c,s.furrow*.5,.85*crack); o.z[i]=.0010f*ring+.0004f*saw-.006f*crack; o.rough[i]=.76f; });
      } break;
    }
    return o;
}
} // namespace aiverse::genesis::creature::arbor
