#pragma once
// GENESIS creature, the pictures of its skin: colour, normals, and hollows with roughness, painted on the spot.
//
// The marks are a function of space, not of a sheet: a stripe that runs from the flank down a leg goes on across the seam between them.
// Left and right share one place in the picture, mirrored. Grain (hair, scales, plates, wrinkles) is measured in pixels, so that it is
// as fine as the picture can hold. Colours are linear, the picture is written in sRGB as glTF wants it.
#include "Creature.h"
#include "ArborSkin.h"

namespace aiverse::genesis::creature {

struct Skin { int size=0; std::vector<std::uint8_t> colour, normal, orm; };        // RGBA each

namespace detail {
inline std::uint32_t hash(int x, int y, int z, std::uint32_t s) { std::uint32_t h=std::uint32_t(x)*0x8da6b343u^std::uint32_t(y)*0xd8163841u^std::uint32_t(z)*0xcb1ab31fu^s; h^=h>>15; h*=0x2c1b3c6du; h^=h>>12; h*=0x297a2d39u; return h^h>>15; }
inline float unitOf(std::uint32_t h) { return float(h>>8)*(1.f/16777216.f); }
/// -1..1
inline float noise(float x, float y, float z, std::uint32_t s) {
    const float fx=std::floor(x), fy=std::floor(y), fz=std::floor(z); const int i=int(fx), j=int(fy), k=int(fz); x-=fx; y-=fy; z-=fz; const auto e=[](float t) { return t*t*(3-2*t); }; const float u=e(x), v=e(y), w=e(z);
    const auto g=[&](int a, int b, int c) { return unitOf(hash(i+a,j+b,k+c,s)); }; const auto l=[](float a, float b, float t) { return a+(b-a)*t; };
    return 2*l(l(l(g(0,0,0),g(1,0,0),u),l(g(0,1,0),g(1,1,0),u),v),l(l(g(0,0,1),g(1,0,1),u),l(g(0,1,1),g(1,1,1),u),v),w)-1;
}
inline float flat(float x, float y, std::uint32_t s) { const float fx=std::floor(x), fy=std::floor(y); const int i=int(fx), j=int(fy); x-=fx; y-=fy; const float u=x*x*(3-2*x), v=y*y*(3-2*y); const auto g=[&](int a, int b) { return unitOf(hash(i+a,j+b,7,s)); }; return 2*((g(0,0)*(1-u)+g(1,0)*u)*(1-v)+(g(0,1)*(1-u)+g(1,1)*u)*v)-1; }
/// Distance to the nearest of scattered points and to the second one; who: a number of the nearest.
inline void scatter(float x, float y, float z, std::uint32_t s, float& a, float& b, float& who) {
    const int i=int(std::floor(x)), j=int(std::floor(y)), k=int(std::floor(z)); a=b=9; for (int n=0;n<27;++n) { const int p=i+n%3-1, q=j+n/3%3-1, r=k+n/9-1; const auto h=hash(p,q,r,s); const float dx=float(p)+float(h&1023)/1023.f-x, dy=float(q)+float(h>>10&1023)/1023.f-y, dz=float(r)+float(h>>20&1023)/1023.f-z, d=dx*dx+dy*dy+dz*dz; if (d<a) { b=a; a=d; who=float(h&4095)/4095.f; } else if (d<b) b=d; } a=std::sqrt(a); b=std::sqrt(b); }
inline float srgb(double c) { c=std::clamp(c,0.,1.); return float(c<=.0031308 ? c*12.92 : 1.055*std::pow(c,1/2.4)-.055); }

/// Locks of one part of the coat share a place, and so do the pieces of a tree with a village.
inline bool shared(const Sheet& s) { return s.what==6 || s.what>=10; }
/// Finds every sheet its place; pairs that mirror one another get the same.
inline void place(Body& b, int size) {
    auto& near=b.copies[0]; const int n=int(near.size()); std::vector<int> twin(std::size_t(n),-1);
    std::vector<int> same_(std::size_t(n),-1); for (int i=1;i<n;++i) if (shared(near[std::size_t(i)])) for (int j=0;j<i;++j) if (shared(near[std::size_t(j)]) && near[std::size_t(j)].limb==near[std::size_t(i)].limb) { same_[std::size_t(i)]=j; break; }
    for (int i=1;i<n;++i) for (int j=std::max(0,i-1);j<i;++j) { const auto& s=near[std::size_t(i)]; const auto& t=near[std::size_t(j)]; if (twin[std::size_t(j)]>=0 || s.what==4 || shared(s) || s.what!=t.what || s.rows!=t.rows || s.cols!=t.cols) continue; bool same=true;
        for (int k=0;k<9 && same;++k) { const int r=(s.rows-1)*(k%3+1)/4, c=(s.cols-1)*(k/3+1)/5; const V p=s.points[std::size_t(r*s.cols+c)].p, q=t.points[std::size_t(r*t.cols+t.cols-1-c)].p; same=len(p-V{-q.x,q.y,q.z})<b.size*.012+.002; } if (same && std::fabs(s.points[std::size_t(s.rows/2*s.cols)].p.x)>b.size*.01) twin[std::size_t(i)]=j; }
    std::vector<int> order; for (int i=0;i<n;++i) if (near[std::size_t(i)].what!=4 && twin[std::size_t(i)]<0 && same_[std::size_t(i)]<0) order.push_back(i); std::stable_sort(order.begin(),order.end(),[&](int a, int c) { return near[std::size_t(a)].long_>near[std::size_t(c)].long_; });
    // The larger the better, as long as all of them fit.
    double lo=1, hi=1e6; std::vector<int> top; const auto lay=[&](double k) { if (b.genome.plan==Plan::home) {      // few places of many shapes: each where it sinks lowest between its neighbours
            top.assign(std::size_t(size),0); for (int i:order) { auto& s=near[std::size_t(i)]; const int w=int(std::ceil(std::max(s.round*k,10.)))+6, h=int(std::ceil(std::max(s.long_*k,10.)))+6; if (w>size) return false; int best=size, bx=0; for (int x=0;x+w<=size;x=x+w<size ? x+1 : size) { int t=0; for (int j=x;j<x+w;++j) if (top[std::size_t(j)]>t) { t=top[std::size_t(j)]; if (t>=best) break; } if (t<best) { best=t; bx=x; } } if (best+h>size) return false; s.x=bx+3; s.y=best+3; s.w=w-6; s.h=h-6; std::fill(top.begin()+bx,top.begin()+bx+w,best+h); } return true; }
        double x=0, y=0, row=0; for (int i:order) { auto& s=near[std::size_t(i)]; const double w=std::ceil(std::max(s.round*k,10.))+6, h=std::ceil(std::clamp(s.long_*k,10.,size*.99-6))+6; if (w>size) return false; if (x+w>size) { x=0; y+=row; row=0; } if (y+h>size) return false; s.x=x+3; s.y=y+3; s.w=w-6; s.h=h-6; x+=w; row=std::max(row,h); } return true; };
    for (int i=0;i<40;++i) { const double k=std::sqrt(lo*hi); (lay(k) ? lo : hi)=k; } lay(lo);
    for (int i=0;i<n;++i) if (twin[std::size_t(i)]>=0) { auto& s=near[std::size_t(i)]; const auto& t=near[std::size_t(twin[std::size_t(i)])]; s.x=t.x+t.w; s.w=-t.w; s.y=t.y; s.h=t.h; }
    for (int i=0;i<n;++i) if (same_[std::size_t(i)]>=0) { auto& s=near[std::size_t(i)]; const auto& t=near[std::size_t(same_[std::size_t(i)])]; s.x=t.x; s.y=t.y; s.w=t.w; s.h=t.h; }
    for (std::size_t l=1;l<b.copies.size();++l) { std::size_t j=0; for (auto& s:b.copies[l]) { if (shared(s)) { for (const auto& t:near) if (shared(t) && t.limb==s.limb) { s.x=t.x; s.y=t.y; s.w=t.w; s.h=t.h; break; } continue; } while (near[j].what!=s.what || near[j].limb!=s.limb) ++j; s.x=near[j].x; s.y=near[j].y; s.w=near[j].w; s.h=near[j].h; ++j; } }
}
} // namespace detail

/// Paints a body and gives its sheets their places in the pictures.
inline Skin paint(Body& b, int size=1024) {
    using namespace detail; place(b,size); b.canvas=size; const Genome& g=b.genome; Skin o; o.size=size; const std::size_t all=std::size_t(size)*size; o.colour.assign(all*4,128); o.normal.assign(all*4,128); o.orm.assign(all*4,200);
    for (std::size_t i=0;i<all;++i) { o.normal[i*4+2]=255; o.orm[i*4]=255; o.orm[i*4+2]=0; }
    std::vector<float> high(all,0); std::vector<std::uint8_t> used(all,0); Dice dice(g.seed^0xc0a7); const auto s0=std::uint32_t(dice.next()); const bool round=g.plan==Plan::radial;
    const float size0=float(b.size), wave=float((round ? g.wide*.8 : g.trunk)*dice.in(.11,.2)), cell=float(size0*dice.in(.20,.34)), lean=float(dice.in(-.9,.9)); const double socks=dice.luck(.45) ? dice.in(.25,.55) : 0, mask=dice.luck(.55) && g.glow<=0 ? 1 : 0; const float sleek=float(g.wrinkle); const float gloss=float(g.gloss);
    std::vector<int> done; for (const auto& s:b.copies[0]) { if (s.what==4 || s.w<=0) continue; if (shared(s)) { if (std::find(done.begin(),done.end(),s.limb)!=done.end()) continue; done.push_back(s.limb); } const int x0=int(s.x)-3, y0=int(s.y)-3, w=int(s.w)+6, h=int(s.h)+6; const float perM=float(s.h/std::max(s.long_,1e-6)), grain=std::clamp(float(size0*.030)*perM,7.f,26.f);
        if (s.what>=10) { const int W=int(s.w), H2=int(s.h); const auto c=arbor::painted(g,s.what,s.limb-s.what*arbor::kKinds,W,H2); const auto sky=c.hollows();
            for (int y=0;y<h;++y) for (int x=0;x<w;++x) { const std::size_t from=c.at(x-3,y-3), at=std::size_t(std::clamp(y0+y,0,size-1))*size+std::size_t(std::clamp(x0+x,0,size-1)); const V C=c.c[from]*(.55+.45*double(sky[from])); used[at]=1; high[at]=c.z[from]*c.k; auto* q=&o.colour[at*4]; q[0]=std::uint8_t(srgb(C.x)*255+.5f); q[1]=std::uint8_t(srgb(C.y)*255+.5f); q[2]=std::uint8_t(srgb(C.z)*255+.5f); q[3]=255;
                auto* m=&o.orm[at*4]; m[0]=std::uint8_t(std::clamp(sky[from],.15f,1.f)*255); m[1]=std::uint8_t(std::clamp(c.rough[from],.05f,1.f)*255); m[2]=std::uint8_t(std::clamp(c.glow[from],0.f,1.f)*255); m[3]=255; } continue; }
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
            const double u=std::clamp((y-3+.5)/s.h,0.,1.), v0=(x-3+.5)/s.w, v=v0-std::floor(v0); const double r=u*(s.rows-1), c=v*(s.cols-1); const int i=std::min(int(r),s.rows-2), j=std::min(int(c),s.cols-2); const float a=float(r-i), e=float(c-j);
            const Point& p00=s.points[std::size_t(i*s.cols+j)]; const Point& p01=s.points[std::size_t(i*s.cols+j+1)]; const Point& p10=s.points[std::size_t((i+1)*s.cols+j)]; const Point& p11=s.points[std::size_t((i+1)*s.cols+j+1)];
            const auto lerp=[&](auto f) { return (f(p00)*(1-e)+f(p01)*e)*(1-a)+(f(p10)*(1-e)+f(p11)*e)*a; };
            V P=lerp([](const Point& q) { return q.p; }); const V N=unit(lerp([](const Point& q) { return q.n; })); const float open=float(lerp([](const Point& q) { return double(q.open); }));
            const float X=round ? float(P.x) : std::fabs(float(P.x)), Y=float(P.y), Z=float(P.z), px=float(x-3), py=float(y-3);
            const double limb_=s.limb>0 && s.what==0 ? (g.yoke>0 ? smooth(.04,.40,u) : 1) : 0; const float big=noise(X/size0*1.6f,Y/size0*1.6f,Z/size0*1.6f,s0), mid=noise(X/size0*5.f,Y/size0*5.f,Z/size0*5.f,s0+1);
            float H=0, rough=gloss, ao=open, own_=0; V C; const float up=float(N.y)*.5f+.5f;
            // The ground of the coat: dark above, light below, uneven.
            const double back_=smooth(.22,.66,up+.10*mid+.22*limb_); C=mix(g.belly,g.base,back_); C=C*(1+.16*big+.07*mid);
            double on=0; if (s.what==0) {
                const float along=round ? std::atan2(float(P.z),float(P.x))*float(g.wide)*.5f+Y*.6f : Z+Y*lean*.35f; float d1=0, d2=0, who=0;
                switch (g.marks) {
                case Marks::plain: on=smooth(.25,.8,big+.4*mid)*.35; break;
                case Marks::stripes: { const float q=std::sin(6.2831853f*(along/wave+.55f*big+.13f*mid)); on=smooth(-.05,.35,q-.25+.35*mid); } break;
                case Marks::spots: scatter(X/cell*2.f,Y/cell*2.f,Z/cell*2.f,s0+2,d1,d2,who); on=smooth(.50,.40,d1+.10*mid+(who<.35f ? .25 : 0)); break;
                case Marks::rings: scatter(X/cell*1.5f,Y/cell*1.5f,Z/cell*1.5f,s0+3,d1,d2,who); on=smooth(.13,.07,std::fabs(d1-.34f)+.05f*mid)+.45*smooth(.30,.2,d1); break;
                case Marks::net: scatter(X/cell*1.3f,Y/cell*1.3f,Z/cell*1.3f,s0+4,d1,d2,who); on=smooth(.05,.13,d2-d1+.03f*mid)*(.8+.2*who); break;
                case Marks::saddle: on=smooth(.02,.16,big+.35*mid+.25*(up-.6)); break; }
                on=std::clamp(on,0.,1.)*g.contrast*mix(.12,1,smooth(.18,.5,up+.15*limb_));
                if (socks>0 && !round && s.limb>0 && g.plan==Plan::walker) on=std::max(on,smooth(1,.8,Y/(g.hip*socks)));
                C=mix(C,g.mark*(1+.2*mid),on);
                if (g.eyes>0) { double d=1e9; for (const V& q:b.eyes) d=std::min(d,len(P-q)); const double q=d/g.eye; if (mask>0) C=mix(C,g.accent*(1+.15*mid),.8*smooth(3.4,2.4,q+.5*mid)); C=mix(C,g.mark*.35,smooth(1.75,1.35,q)); ao*=float(mix(.6,1,smooth(1.0,1.5,q))); }
                if (!round && g.plan!=Plan::floater && g.plan!=Plan::seed) { const V m=P-b.mouth; const double front=(P.z-b.headAt.z)/g.skull; if (g.head==Head::snout || g.head==Head::blunt || g.head==Head::maw || g.head==Head::jaw || g.plan==Plan::serpent) { const double q=std::fabs(m.y+m.z*.12+std::fabs(m.x)*.10)/g.skull; const double t=smooth(.030,.012,q)*smooth(.38,.5,front); if (s.limb<0) { C=mix(C,g.mark*.15,t*.95); H-=float(t*4); } } if (g.head==Head::beak && s.limb<0) { const double t=smooth(.42,.55,front); C=mix(C,g.accent*.8+V{.05,.05,.05},t); rough=float(mix(rough,.38,t)); } }
                if (g.plan==Plan::floater) { const double rib=std::pow(std::fabs(std::sin(std::atan2(P.x,P.y)*6)),6.); C=mix(C,g.accent,.35*rib*smooth(.1,.5,up)); H+=float(rib*4); }
            }
            if (g.glow>0) {      // living light: freckles in rows along the flanks and over the brow, larger ones among small ones, and a seam down every limb
                if (s.what==0) { float d1=0, d2=0, who=0; const float k=size0*.080f; scatter(X/k,Y/k,Z/k,s0+21,d1,d2,who); const double row=smooth(.05,.45,std::sin(6.2831853f*(Z+Y*lean*.35f)/(wave*1.6f)+2.2f*big)), zone=std::max(row*smooth(.22,.40,up)*smooth(.98,.80,up),s.limb>0 ? .55*smooth(.35,.7,up) : 0.), near=smooth(1.9,.6,len(P-b.headAt)/std::max(g.skull,1e-6)); const double r0=.10+.17*who*who, dot=smooth(r0+.05,r0-.03,d1+.04*mid)*(who>.42f ? 1 : 0)*std::max(zone,near*.9);
                    if (g.plan==Plan::seed) own_=float(g.glow); else { own_=float(g.glow*dot); C=mix(C,g.lit*.7,.34*dot); } }
                else if (s.what==7) own_=float(g.glow*(g.plan==Plan::seed ? .35+.65*u : smooth(.80,.93,u)+.10));
            }
            if (g.guise && s.what==0) {      // the leaf-eared folk: cream below, a dark band from the nose through the eye, a ringed tail, bare hands and soles
                const V h=P-b.headAt; const double k=g.skull, x=std::fabs(h.x)/k, y=h.y/k, z=h.z/k; const bool face=y>-.02 && std::fabs(h.x)<k*.45 && z>-.55; C=mix(g.base,g.mark,.30*smooth(-.1,.7,big+.5*mid))*(1+.12*mid);
                const bool ear=s.cols==17 && s.rows==15 && s.limb<=0, tail=!ear && P.z<-g.deep*.62 && !face;
                if (tail) { double f=0, least=9; int n=0; for (const auto& q:b.bones) if (q.name.rfind("tail",0)==0) { const double d=len(P-q.at); if (d<least) { least=d; f=n; } ++n; } double along=0, w=0; n=0; for (const auto& q:b.bones) if (q.name.rfind("tail",0)==0) { const double e=std::exp(-std::pow(len(P-q.at)/(g.brush*.10),2.)); along+=e*n; w+=e; ++n; } f=w>1e-6 ? along/w : f; C=mix(C,mix(g.belly,g.accent,.25),.85*smooth(-.1,.35,std::sin(f*3.6+.8)+.18*mid)); C=mix(C,g.mark,.8*smooth(5.4,6.1,f)); }
                else if (ear) { const double in=smooth(.1,.5,N.z); C=mix(g.base*.8,mix(g.accent,V{.30,.17,.12},.5),in*.85); C=mix(C,g.mark,.7*smooth(.80,.97,u)); const float vein=std::fabs(std::sin(float(v)*25.f)); C=C*(1-.18*in*smooth(.25,.05,vein)); if (in>.5) rough=.60f; }
                else if (!face) C=mix(C,g.belly,.85*smooth(.20,.80,N.z)*smooth(g.wide*.44,g.wide*.16,X)*smooth(g.hip*.8,g.hip+g.trunk*.15,P.y));
                if (face && !ear) { const double line=.30+.30*std::clamp(1-z,0.,1.)*.6, band=smooth(.095,.055,std::fabs(y-line)-.03)*smooth(.06,.13,x)*smooth(-.30,.0,z); C=mix(C,g.belly,.85*smooth(.02,-.10,y-line+.09)); C=mix(C,g.belly,.75*smooth(.10,.16,y-line)*smooth(.26,.16,y-line)*smooth(.05,.12,x)*smooth(-.1,.15,z)); C=mix(C,g.mark,.92*band); C=mix(C,g.accent*.9,.6*smooth(.09,.03,x)*smooth(.35,.55,y)); if (z>.95) { C=V{.030,.018,.018}; rough=.42f; } }
                double e=9; for (const V& q:b.eyes) e=std::min(e,len(P-q)/g.eye); if (face && !ear) { C=mix(C,V{.012,.010,.010},smooth(1.45,1.2,e)); if (e<1.42) { rough=.76f; ao*=.8f; } }
                for (const auto& q:b.bones) if (q.name.size()==6 && q.name[5]=='2') { const double d=len(P-q.at)/g.thick, bare=smooth(.62,.42,d); if (d<1.2) { C=mix(C,V{.060,.038,.034}*(1+.3*mid),bare); if (bare>.5) rough=.55f; } }
                if (P.y<g.thick*.14) { C=V{.050,.034,.030}; rough=.6f; } }
            else if (g.plan==Plan::upright && s.what==0) {      // a pale disc of short hair about the eyes, with a dark rim, and bare palms of the feet
                const V h=P-b.headAt; const double q=std::hypot(h.x/(g.skull*.40),(h.y-g.skull*.50)/(g.skull*.46)), front=smooth(.02,.16,h.z/g.skull)*(h.y>-g.skull*.05 ? 1 : 0); C=mix(C,g.mark,front*smooth(1.35,1.02,q)*.8); C=mix(C,mix(g.belly,g.base,.30+.35*smooth(.35,1.,q))*(1.05+.10*mid+.10*std::sin(std::atan2(h.y-g.skull*.5,h.x)*23)),front*smooth(1.02,.92,q));
                for (const V& e:b.eyes) C=mix(C,g.mark*.45,smooth(1.7,1.25,len(P-e)/g.eye)); const V m=P-b.mouth; if (h.z>g.skull*.35) { C=mix(C,g.mark*.6,smooth(.12,.06,len(m-V{0,g.skull*.07,0})/g.skull)); C=mix(C,g.mark*.3,smooth(.030,.010,std::fabs(m.y+g.skull*.045-m.x*m.x/g.skull*1.2)/g.skull)*smooth(.19,.13,std::fabs(m.x)/g.skull)); } }
            if (s.what==6) { const int part=(s.limb-100)/2; const double tip=u; C=mix(g.base,g.belly,part==1 ? .10+.45*tip : .06+.26*tip)*(.62+.5*tip); if (s.limb%2) C=mix(C,g.mark,.42); if (part==1) C=mix(C,g.accent,.55*smooth(.35,.95,tip)); C=C*(1+.10*mid); ao=float(.45+.55*smooth(0,.45,tip)); }
            // Grain, in pixels; `fine` is the light and dark of single hairs and scales.
            float fine=0;
            const auto tiles=[&](float dx, float dy, float& dome, float& own) { const float R=std::max(1.f,std::round(float(s.w)/dx)), W=float(s.w)/R, ry=py/dy, k0=std::floor(ry); dome=0; for (int k=0;k<2;++k) { const float row=k0+float(k), shift=std::fmod(row+1000,2.f)*.5f, cx=px/W-shift, n=std::floor(cx+.5f), ux=cx-n, uy=ry-row-.5f+.0f; const float q=1.f-std::sqrt(ux*ux*3.6f+(uy)*(uy)*1.15f); if (q>dome) { dome=q; own=unitOf(hash(int(n+R*4)%int(R),int(row),3,s0)); } } dome=std::clamp(dome*1.5f,0.f,1.f); };
            if (s.what==6) { const float q=flat(px/1.9f,py/22.f,s0+5), k=flat(px/6.f,py/40.f,s0+6); H+=q*.9f+k*1.2f; fine=q*.16f+k*.14f; rough=std::max(rough,.72f); }
            if (s.what==0) switch (g.cover) {
                case Cover::fur: { const float q=flat(px/2.1f,py/15.f+3*flat(px/30.f,py/30.f,s0+9),s0+5), k=flat(px/7.f+flat(px/22.f,py/22.f,s0+8)*2,py/34.f,s0+6); const bool bare=g.guise && rough<.77f; const float hair=bare ? .12f : 1; H+=(q*.75f+k*.8f)*hair; fine=(q*.13f+k*.09f)*hair; if (g.guise) rough=bare ? rough : .90f; else rough=std::max(rough,.72f); } break;
                case Cover::feathers: { float dome=0, own=0; tiles(grain*1.3f,grain*1.9f,dome,own); const float barb=flat(px/1.8f,py/9.f,s0+5); H+=std::sqrt(dome)*2.6f+barb*.6f; fine=(own-.5f)*.22f+barb*.07f-(dome<.12f ? .16f : 0); rough=std::max(rough,.6f); } break;
                case Cover::scales: { float dome=0, own=0; const float k=std::clamp(std::pow(1.1f/size0,.45f),.5f,1.f), q=std::max(grain*k,5.f); tiles(q,q*1.15f,dome,own); H+=std::sqrt(dome)*3.2f*k*k; fine=(own-.5f)*.24f-.30f*(1-float(smooth(.0,.22,dome))); ao*=.75f+.25f*float(smooth(0,.3,dome)); } break;
                case Cover::plates: { float dome=0, own=0; const float k=std::clamp(grain*3.2f,18.f,70.f); tiles(k,k*1.1f,dome,own); H+=float(smooth(0,.35,dome))*4.5f+flat(px/3.f,py/3.f,s0+5)*.5f; fine=(own-.5f)*.20f-.40f*(1-float(smooth(0,.18,dome))); ao*=.65f+.35f*float(smooth(0,.3,dome)); } break;
                case Cover::skin: { const float q=std::fabs(flat(px/9.f+flat(px/20.f,py/20.f,s0+7)*2,py/5.f,s0+5)), k=std::fabs(flat(px/24.f,py/10.f,s0+6)); H+=(std::sqrt(q)*.8f+std::sqrt(k)*1.1f)*sleek; fine=((q-.3f)*.13f+(k-.3f)*.08f)*(.4f+.6f*sleek); } break;
                case Cover::chitin: { const float q=flat(px/2.6f,py/2.6f,s0+5); H+=q*.35f; double band=1; if (s.limb<0) { const double f=std::fmod(u*11,1.); band=smooth(0,.10,f)*smooth(1,.97,f); H+=float(band*3.5-f*2.5); } fine=q*.05f-.45f*float(1-band); rough=std::min(rough,.42f); } break; }
            if (s.what==5 || (s.what==0 && s.limb>0 && g.plan==Plan::walker && Y<g.thick*.42)) { const double t=smooth(g.thick*.42,g.thick*.32,Y); C=mix(C,g.mark*.5+V{.02,.018,.015},t*.85); rough=float(mix(rough,.5,t)); }
            if (s.what==1) { const bool wing=s.rows>25, quill=g.cover==Cover::feathers || g.cover==Cover::fur; const double chord=.5-.5*std::cos(2*kPi*v), ray=std::pow(std::fabs(std::cos(kPi*(wing ? u*4 : u*9))),24.); C=mix(mix(g.base,g.belly,N.y<-.2 ? .55 : .0),g.accent,wing ? .65*smooth(.55,1.,u+.15*mid)+.25*smooth(.6,1.,chord) : .75*smooth(.1,.8,chord)); C=mix(C,g.mark,(wing ? .6 : .45)*smooth(.15,.45,std::sin(chord*13+big*3)-.35)*g.contrast);
                if (wing && quill) { const float q=std::fabs(std::fmod(float(u)*26.f+100.f,1.f)-.5f), z=float(smooth(.25,.5,chord)); fine=(q-.25f)*.7f*z+flat(px*.5f,py/1.6f+px*.22f,s0+5)*.08f; H+=q*5*z; C=mix(C,g.mark,.5*smooth(.88,1.,chord)); rough=.62f; } else { const float vein=std::fabs(flat(px/13.f,py/9.f,s0+5)); fine=float(-.4*ray)-(vein<.06f ? .14f : 0); H+=float(ray*5)+(vein<.06f ? 1.2f : 0); rough=.5f; } ao=std::max(ao,.8f); }
            if (s.what==1 && g.glow>0) { const double chord=.5-.5*std::cos(2*kPi*v); float d1=0, d2=0, who=0; const float k=size0*.10f; scatter(X/k,Y/k,Z/k,s0+22,d1,d2,who); const double dot=smooth(.24,.14,d1)*(who>.5f ? 1 : 0)*smooth(.35,.8,chord); own_=float(g.glow*(.85*dot+.22*smooth(.90,1.,chord))); C=mix(C,g.lit*.8,.5*dot); }
            if (s.what==7) { C=g.plan==Plan::seed ? mix(g.base,g.lit,.25*u) : mix(g.mark,mix(g.base,g.lit,.45),smooth(.70,.95,u)); rough=.5f; }
            if (s.what==8) {      // the disc: arms of a spiral on thin skin, a bright rim
                const double chord=.5-.5*std::cos(2*kPi*v), arm=std::sin(kPi*2*(u*8-chord*1.6)), line=smooth(.35,.95,arm), rim=smooth(.86,.95,chord), vein=std::pow(std::fabs(std::sin(kPi*u*48)),14.); C=mix(mix(g.base,g.accent,.55*chord),g.lit,.55*line+.35*rim); H+=float(vein*3); fine=float(.12*vein); own_=float(g.glow*std::clamp(.10+.75*line*smooth(.02,.3,chord)+.7*rim,0.,1.)); rough=.45f; }
            if (s.what==9) { C=mix(V{.16,.13,.10},V{.72,.66,.54},smooth(.05,.45,u)); rough=.28f; }
            if (s.what==2 && g.guise) { C=V{.060,.038,.034}*(1+.25*mid); rough=.52f; } else if (s.what==2) { const double t=u; C=mix(g.mark*.9+V{.03,.025,.02},g.belly*.8+V{.12,.10,.07},smooth(.1,.9,t)); if (g.horn==Horn::fan) C=mix(C,g.accent,smooth(.3,1,t)); const float q=std::sin(float(u)*70.f)*float(1-u); H+=q*1.2f; fine=q*.10f+flat(px/2.f,py/12.f,s0+5)*.08f; rough=.42f; }
            if (s.what==3) { const double f=std::fmod(u*7,1.); float dome=0, own=0; const float k=std::max(float(s.w)/34.f,8.f); tiles(k,float(s.h)/21.f,dome,own); C=mix(mix(g.base,g.mark,.55),g.accent,.35*smooth(.75,1.,f)+.10*big); H+=float(smooth(0,.3,dome))*4; fine=(own-.5f)*.18f-.35f*(1-float(smooth(0,.2,dome)))-.35f*float(smooth(.1,.0,f)); rough=.42f; ao*=float(.6+.4*smooth(0,.2,f)); }
            C=C*std::max(.12,1.+fine*1.15); C=C*(.62+.38*open);
            const int tx=std::clamp(x0+x,0,size-1), ty=std::clamp(y0+y,0,size-1); const std::size_t at=std::size_t(ty)*size+tx; used[at]=1; high[at]=H; auto* q=&o.colour[at*4]; q[0]=std::uint8_t(srgb(C.x)*255+.5f); q[1]=std::uint8_t(srgb(C.y)*255+.5f); q[2]=std::uint8_t(srgb(C.z)*255+.5f); q[3]=255;
            auto* m=&o.orm[at*4]; m[0]=std::uint8_t(std::clamp(ao,.2f,1.f)*255); m[1]=std::uint8_t(std::clamp(rough,.05f,1.f)*255); m[2]=std::uint8_t(std::clamp(own_,0.f,1.f)*255); m[3]=255; } }
    for (int y=1;y<size-1;++y) for (int x=1;x<size-1;++x) { const std::size_t at=std::size_t(y)*size+x; if (!used[at]) continue; const float nx=(used[at+1] && used[at-1]) ? (high[at+1]-high[at-1])*.5f : 0, ny=(used[at+size] && used[at-size]) ? (high[at+size]-high[at-size])*.5f : 0, l=1/std::sqrt(nx*nx+ny*ny+1); auto* q=&o.normal[at*4]; q[0]=std::uint8_t((-nx*l*.5f+.5f)*255+.5f); q[1]=std::uint8_t((ny*l*.5f+.5f)*255+.5f); q[2]=std::uint8_t((l*.5f+.5f)*255+.5f); q[3]=255; }
    return o;
}

} // namespace aiverse::genesis::creature
