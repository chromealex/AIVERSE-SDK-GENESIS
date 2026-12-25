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
/// Fine unevenness of a thin skin, -1..1.
inline float small_(float x, float y, float z, float s, std::uint32_t seed) { return noise(x/s*32.f,y/s*32.f,z/s*32.f,seed+12); }
inline float srgb(double c) { c=std::clamp(c,0.,1.); return float(c<=.0031308 ? c*12.92 : 1.055*std::pow(c,1/2.4)-.055); }

/// Toes, claws and lids of one body, locks of one part of the coat share a place, and so do the pieces of a tree with a village.
inline bool shared(const Sheet& s) { return s.what==6 || s.what>=10 || s.limb>=200; }
/// 0 where a limb leaves the trunk, 1 where it is a limb and nothing else: what tells the two apart comes in between, not at the seam.
inline double away(const Sheet& s, double u) { return s.root>0 ? smooth(0,std::min(1.,s.root*1.5),u) : 1; }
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
        // Each where it sinks lowest between those before it, in steps of four pixels.
        constexpr int cell=4; const int across=size/cell; top.assign(std::size_t(across),0); for (int i:order) { auto& s=near[std::size_t(i)]; const int w=int(std::ceil(std::max(s.round*k,10.)))+6, h=int(std::ceil(std::clamp(s.long_*k,10.,size*.99-6)))+6, wide=(w+cell-1)/cell; if (wide>across) return false; int best=size, bx=0; for (int x=0;x+wide<=across;++x) { int t=0; for (int q=x;q<x+wide && t<best;++q) t=std::max(t,top[std::size_t(q)]); if (t<best) { best=t; bx=x; } } if (best+h>size) return false; s.x=bx*cell+3; s.y=best+3; s.w=w-6; s.h=h-6; std::fill(top.begin()+bx,top.begin()+bx+wide,best+h); } return true; };
    for (int i=0;i<40;++i) { const double k=std::sqrt(lo*hi); (lay(k) ? lo : hi)=k; } lay(lo);
    for (int i=0;i<n;++i) if (twin[std::size_t(i)]>=0) { auto& s=near[std::size_t(i)]; const auto& t=near[std::size_t(twin[std::size_t(i)])]; s.x=t.x+t.w; s.w=-t.w; s.y=t.y; s.h=t.h; }
    for (int i=0;i<n;++i) if (same_[std::size_t(i)]>=0) { auto& s=near[std::size_t(i)]; const auto& t=near[std::size_t(same_[std::size_t(i)])]; s.x=t.x; s.y=t.y; s.w=t.w; s.h=t.h; }
    for (std::size_t l=1;l<b.copies.size();++l) { std::size_t j=0; for (auto& s:b.copies[l]) { if (shared(s)) { for (const auto& t:near) if (shared(t) && t.limb==s.limb) { s.x=t.x; s.y=t.y; s.w=t.w; s.h=t.h; break; } continue; } while (near[j].what!=s.what || near[j].limb!=s.limb) ++j; s.x=near[j].x; s.y=near[j].y; s.w=near[j].w; s.h=near[j].h; ++j; } }
}
} // namespace detail

namespace detail {
/// The hide of a beast. Everything about it is a function of place, so a scute, a fold or a mark goes on from the trunk to a leg without a seam; only hair and
/// feathers follow the sheet they grow on. Heights are metres: the normals come out as steep as the skin is.
struct Hide {
    const Body& b; const Genome& g; Relief relief; std::uint32_t s0; float S, wave, cell, lean; double mask, socks; bool round, eats; V dust, deep, worn, up_, ahead_;
    /// What the grain of the skin is measured by: the body, and of a ball of rods only the small one in the middle.
    static double hide(const Body& b) { return b.genome.roll==2 ? 2.2*b.genome.wide : b.size; }
    Hide(const Body& body, std::uint32_t seed, float w, float c, float l, double m, double k) : b(body), g(body.genome), relief(body.genome,hide(body)), s0(seed), S(float(hide(body))), wave(w), cell(c), lean(l), mask(m), socks(k), round(body.genome.plan==Plan::radial), eats(body.genome.head==Head::maw || body.genome.head==Head::jaw) {
        const auto grey=[](V c) { return .3*c.x+.6*c.y+.1*c.z; }; const V q=mix(g.belly,g.base,.35); dust=mix(V{1,.82,.60}*grey(q),q,.35); deep=mix(mix(g.base,V{.8,.95,1.15}*grey(g.base),.45),g.mark,.35)*.62; worn=mix(g.belly,V{1.05,.95,.80}*grey(g.belly),.5);
        ahead_=unit(V{0,b.mouth.y-b.headAt.y+.12*g.skull,b.mouth.z-b.headAt.z}); up_=V{0,ahead_.z,-ahead_.y}; }
    struct Dot { V colour; float high=0, rough=.7f, ao=1, glow=0; };
    /// texel: metres of a pixel, from point to point; own_: the same of this one square; Nb: the normal evened out over the neighbourhood, which tells back from belly: by the normal alone the hollow between two legs would be a patch of its own; px, py: pixels along the row and along the sheet.
    Dot at(const Sheet& s, V P, V N, V Nb, float open, double u, float px, float py, float texel, float own_) const {
        Dot o; const float X=round ? float(P.x) : std::fabs(float(P.x)), Y=float(P.y), Z=float(P.z), up=float(Nb.y)*.5f+.5f; const bool leg=s.limb>0 && s.limb<200, foot=s.limb==200, lid=s.limb>=210; const double limb=foot ? 1 : leg ? away(s,u) : 0;      // the root of a limb is still trunk
        const float big=noise(X/S*1.6f,Y/S*1.6f,Z/S*1.6f,s0), mid=noise(X/S*5.f,Y/S*5.f,Z/S*5.f,s0+1), small=noise(X/S*15.f,Y/S*15.f,Z/S*15.f,s0+11); float gap=1, who=.5f; const bool hard=g.cover==Cover::chitin;
        float H=lid || foot ? 0 : relief.at(P,N,texel,gap,who), rough=float(g.gloss), ao=open;
        // Dark above, pale below, clouded in three sizes; the line of the back is darkest.
        V C=mix(g.belly,g.base,smooth(.20-.12*limb*(2-limb),.62+.14*limb*(2-limb),up+.16*mid+.07*small+.24*limb)); C=mix(C,deep,(eats ? .55 : .42)*smooth(.66,.98,up+.20*big+.08*mid)*(1-.4*limb)); C=C*(1+.17*big+.15*mid+.11*small);
        const float along=round ? std::atan2(float(P.z),float(P.x))*float(g.wide)*.5f+Y*.6f : Z+Y*lean*.35f; float d1=0, d2=0, w=0; double on=0;
        switch (g.marks) {
        case Marks::plain: on=smooth(.25,.8,big+.4*mid)*.40; break;
        case Marks::stripes: { const float q=std::sin(6.2831853f*(along/wave+.55f*big+.16f*mid)); on=smooth(-.05,.45,q-.25+.35*mid+.22*small)*(.72+.28*small); } break;
        case Marks::spots: cells(X/cell*2.3f,Y/cell*2.3f,Z/cell*2.3f,s0+2,d1,d2,w); on=smooth(.50,.36,d1+.12*mid+.07*small+(w<.35f ? .25 : 0))*(.75+.25*small)*smooth(.0,.14,d2-d1); break;      // fades before the next cell, whose spot may be of another size
        case Marks::rings: cells(X/cell*1.7f,Y/cell*1.7f,Z/cell*1.7f,s0+3,d1,d2,w); on=smooth(.14,.05,std::fabs(d1-.34f)+.09f*mid+.05f*small)*(w<.8f ? 1 : .3)*smooth(.0,.10,d2-d1)+.40*smooth(.30,.18,d1); break;
        case Marks::net: cells(X/cell*1.5f,Y/cell*1.5f,Z/cell*1.5f,s0+4,d1,d2,w); on=smooth(.03,.22,d2-d1+.07f*mid+.04f*small)*(.55+.45*w); break;
        case Marks::saddle: on=smooth(.0,.22,big+.35*mid+.10*small+.25*(up-.6)); break; }
        on=std::clamp(on,0.,1.)*g.contrast*mix(.10,1,smooth(.18,.5,up+.15*limb)); if (socks>0 && !round && limb>0 && g.plan==Plan::walker) on=std::max(on,.85*smooth(1.1,.7,Y/(g.hip*socks)+.12*mid)); C=mix(C,g.mark*(1+.25*mid+.15*small),on);
        if (b.sacWide>0 && s.limb<0) {      // the bladder: thin bright skin with the blood seen through it
            const double q=len(P-b.sac)/b.sacWide, thin=smooth(1.45,.95,q)*smooth(.70,.40,up); const float vein=std::fabs(noise(X/S*9.f+mid,Y/S*9.f,Z/S*9.f,s0+23)); C=mix(C,mix(g.accent*1.15,g.belly,.25)*(1+.15*mid),.80*thin); C=mix(C,g.accent*.35,.5*thin*smooth(.10,.02,vein)); rough=float(mix(rough,.34,thin)); o.glow=std::max(o.glow,float(g.glow*.45*thin)); }
        // A row of patches of the accent along the flank, where kin know each other by.
        if (g.glow<=0 && !round && !foot && !lid && limb<1 && g.plan!=Plan::floater && g.cover!=Cover::fur && g.cover!=Cover::chitin) C=mix(C,mix(g.accent,g.base*1.4,.35)*(.85+.2*small),(1-limb)*.42*smooth(.50,.72,up+.05*mid)*smooth(.97,.84,up)*smooth(.05,.60,noise(Z/S*3.4f,3.7f,.5f,s0+14)+.25f*small)*smooth(-.25,.30,noise(X/S*13.f,Y/S*13.f,Z/S*13.f,s0+16)+.5f*small));
        double at_eye=9; if (g.eyes>0) { for (const V& q:b.eyes) at_eye=std::min(at_eye,len(P-q)/g.eye); if (mask>0) C=mix(C,g.accent*(.9+.2*small),.34*smooth(3.0,1.9,at_eye+.5*mid+.3*small)); if (!lid) { C=mix(C,g.mark*.30,.85*smooth(1.75,1.25,at_eye)); ao*=float(mix(.55,1,smooth(1.0,1.7,at_eye))); } }
        double bald=0; const V h=(P-b.headAt)*(1/g.skull); const double front=dot(h,ahead_), high=dot(h,up_); const bool face=s.limb<0 && g.roll!=2 && !round && g.plan!=Plan::floater && front>.02 && front<1.7;
        if (face) {      // the line of the mouth between two lips, nostrils, a beak
            if (hard) { C=mix(C,g.mark*.45,.8*smooth(.88,1.22,front)*smooth(.02,-.12,high)); }
            else if (g.head==Head::snout || g.head==Head::blunt || g.head==Head::maw || g.head==Head::jaw || g.plan==Plan::serpent) { const V m=P-b.mouth; const double q=(m.y+m.z*.12+std::fabs(m.x)*.10)/g.skull, wide=smooth(.36,.52,front), t=smooth(.026,.008,std::fabs(q))*wide, lip=(std::exp(-std::pow((q-.040)/.022,2.))+.8*std::exp(-std::pow((q+.040)/.022,2.)))*wide; H+=float(g.skull*(.012*lip-.022*t)); C=mix(C,worn,.30*lip); C=mix(C,g.mark*.12,.92*t); ao*=float(1-.6*t); bald=std::max(t,.8*lip); }
            for (const V& q:b.nostrils) { const V d=(P-q)*(1/g.skull); const double r=std::hypot(d.x*1.5,std::hypot(d.y*1.5,d.z*.8)); H+=float(g.skull*(.014*std::exp(-std::pow((r-.055)/.018,2.))-.020*smooth(.045,.020,r))); C=mix(C,g.mark*.10,.95*smooth(.045,.028,r)); bald=std::max(bald,smooth(.20,.13,r)); }
            if (g.head==Head::beak) { const double t=smooth(.40,.52,front+.04*mid), edge=smooth(.020,.006,std::fabs(high+.07*front+.02)); C=mix(C,mix(mix(g.accent*.5,V{.15,.115,.075},.72),V{.045,.036,.030},smooth(.55,1.15,front))*(1+.25*small+.25*noise(X/S*30.f,Y/S*30.f,Z/S*6.f,s0+15)),t); H=float(mix(H,0,t)-g.skull*.014*edge*t); C=mix(C,g.mark*.12,.85*edge*t); rough=float(mix(rough,.40,t)); if (t>.5) { o.colour=C*(.62+.38*open); o.high=H; o.rough=rough; o.ao=ao; return o; } }
        }
        if (g.plan==Plan::floater) { const double rib=std::pow(std::fabs(std::sin(std::atan2(P.x,P.y)*6)),6.); C=mix(C,g.accent,.35*rib*smooth(.1,.5,up)); H+=float(rib*4*texel); }
        // What covers it. fine: light and dark of single hairs and scales.
        float fine=0; const auto tiles=[&](float dx, float dy, float& dome, float& own) { const float R=std::max(1.f,std::round(float(s.w)/dx)), W=float(s.w)/R, ry=py/dy, k0=std::floor(ry); dome=0; for (int k=0;k<2;++k) { const float row=k0+float(k), shift=std::fmod(row+1000,2.f)*.5f, cx=px/W-shift, n=std::floor(cx+.5f), ux=cx-n, uy=ry-row-.5f; const float q=1.f-std::sqrt(ux*ux*3.6f+uy*uy*1.15f); if (q>dome) { dome=q; own=unitOf(hash(int(n+R*4)%int(R),int(row),3,s0)); } } dome=std::clamp(dome*1.5f,0.f,1.f); };
        // A pattern of true size, twice as coarse where the pixels are too large for it. Between the two it fades: a size that followed the pixels would tear the pattern at every square.
        const auto sized=[&](float l, float least, auto draw) { while (l<texel*least*.5f) l*=2; const float k=float(smooth(texel*least*.5f,texel*least,l)); if (k>0) draw(l,k); if (k<1) draw(l*2,1-k); };
        const auto pebbles=[&](float size, float tall, float dark) { float shade=0; sized(size*S,4.5f,[&](float l, float k) { float a, c, q; cells(X/l,Y/l,Z/l*.85f,s0+61,a,c,q); const float rim=float(smooth(.02,.30,c-a)); H+=k*l*tall*rim*(1-.45f*a); fine+=k*((q-.5f)*.20f-dark*(1-rim)); shade+=k*(1-rim); }); ao*=1-.28f*shade; };
        switch (g.cover) {
        case Cover::fur: {      // locks in two layers, each a wedge of hairs that run together at its tip
            const float q=std::clamp(.050f*S/own_,7.f,26.f), bend=flat(px/(q*2.6f),py/(q*3.f),s0+8); float best=-1, hair=0, own=.5f, tip=0; for (int k=0;k<3;++k) { const float ry=py/(q*1.7f)+.35f*bend, row=std::floor(ry)-float(k), R=std::max(1.f,std::round(float(s.w)/q)), W=float(s.w)/R, shift=unitOf(hash(int(row),7,1,s0)), cx=px/W-shift+.30f*bend, n=std::floor(cx+.5f); const std::uint32_t id=hash(int(n+R*4)%int(R),int(row),5,s0); const float t=(ry-row+.5f*unitOf(id)-.25f)/2.6f; if (t<0 || t>1) continue; const float w=.62f*(1-.80f*t*t), ux=(cx-n+(unitOf(id*31u)-.5f)*.7f*t)/w; if (std::fabs(ux)>1) continue; const float up_t=(1-.55f*t)*(1-.35f*ux*ux)+.45f*(1-float(k)*.33f); if (up_t>best) { best=up_t; own=unitOf(id*17u); hair=flat(ux*q*.32f+own*40,t*2.2f,s0+5); tip=t*(1-.4f*ux*ux); } }
            H+=(std::max(best,0.f)*q*.060f+hair*.6f)*own_; fine=hair*.12f+(own-.5f)*.13f+.12f*(tip-.45f)-(best<0 ? .10f : 0); C=mix(C,worn,.16*smooth(.55,1.,tip)); ao*=best<0 ? .86f : .90f+.10f*std::clamp(best,0.f,1.f); rough=.90f; } break;
        case Cover::feathers: { const float q=std::clamp(.075f*S/own_,8.f,24.f); float dome=0, own=.5f; tiles(q,q*1.55f,dome,own); const float barb=flat(px/1.8f+py*.3f,py/7.f,s0+5); H+=(std::sqrt(dome)*2.2f+barb*.45f)*own_; fine=(own-.5f)*.26f+barb*.08f-(dome<.14f ? .20f : 0); ao*=.8f+.2f*float(smooth(0,.3,dome)); rough=std::max(rough,.66f); } break;
        case Cover::scales: pebbles(foot ? .024f : .031f,.15f,.20f); break;
        case Cover::plates: pebbles(.036f,.17f,.24f); break;
        case Cover::skin: pebbles(.026f,float(.11*(.5+.5*g.wrinkle)),float(.16*(.4+.6*g.wrinkle))); sized(.055f*S,8,[&](float l, float w) { const float q=std::fabs(noise(X/l+2.f*mid,Y/l*.8f,Z/l*1.5f,s0+62)), k=float(smooth(0,.24,q)); H-=w*l*.10f*(1-k)*float(.35+.65*g.wrinkle); fine-=w*.16f*(1-k)*float(.3+.7*g.wrinkle); }); break;
        case Cover::chitin: { const double own=foot || lid ? 0 : 1-limb, band=relief.ring>0 ? mix(1,gap,own) : 1; C=mix(C,mix(deep,g.accent*.5,.18),own*.62*smooth(.35,1.,who)*(relief.ring>0 ? 1 : 0)); C=mix(C,worn,.25*smooth(.05,.12,who)*smooth(.30,.12,who)*own); float pit=0; sized(.060f*S,6,[&](float l, float w) { float a, c, q; cells(X/l,Y/l,Z/l,s0+63,a,c,q); const float at=float(smooth(.30,.16,a))*(q>.45f ? 1 : 0); H-=w*l*.06f*at; pit+=w*at; });
            // Knobs on the back edge of each ring, finer ones all over, lime and dust in between: shell of a crab, not plastic.
            const double calm=face ? smooth(1.0,.72,front) : 1;      // the tip of the snout: one ring of texels there is the whole nose
            float knob=0; sized(.021f*S,4,[&](float l, float w) { float a, c, q; cells(X/l,Y/l,Z/l,s0+64,a,c,q); const float at=float(smooth(.42,.10,a)*smooth(.35,.75,q+.35*mid)*(.45+.55*smooth(-.3,.3,up))*calm); H+=w*l*.20f*at; knob+=w*at; }); const float grain=float(calm)*noise(X/S*70.f,Y/S*70.f,Z/S*70.f,s0+65), stain=float(calm)*noise(X/S*9.f,Y/S*3.f,Z/S*9.f,s0+66);
            H+=texel*.5f*grain; C=mix(C,worn,.42*knob); C=C*(1+.22*grain)*(1+.34*stain); C=mix(C,g.mark*.5,.30*smooth(.12,.45,-stain)*smooth(.3,-.4,up));
            fine=-.20f*pit-.35f*float(1-band)+.10f*small+.10f*knob; ao*=float((.5+.5*band)*(1-.20*pit)); rough=float(std::clamp(.70+.10*small+.14*grain-.14*knob,.52,.90)); if (leg) C=mix(C,g.mark*.8,limb*.75*smooth(.42,.10,Y/std::max(g.hip,1e-6))); } break; }
        // Edges and heights are worn pale, grooves are dark; dust climbs the feet and lies on the belly.
        if (relief.scute>0) { fine+=(who-.5f)*.22f*float(smooth(.3,.8,up)); C=mix(C,worn,.16*smooth(.75,1.,gap)*smooth(.55,.9,up)*(relief.scute>0 ? 1 : 0)*smooth(-.1,.6,small)); } C=C*(.42+.58*gap); ao*=.55f+.45f*gap;
        if (!hard && (limb>0 || g.plan==Plan::walker) && g.glow<=0) { const double low=smooth(.95,.0,Y/std::max(g.hip,1e-6)+.22*mid+.12*small)*(limb>0 ? .55 : .25); C=mix(C,dust*(1+.12*small),low); rough=float(mix(rough,.9,low)); }
        if (foot) { C=mix(C,deep,.35); fine+=.10f*std::cos(float(u)*22.f)*float(1-u); H+=float(.03*g.thick*std::cos(u*22)*(1-u)); }
        if (lid) { C=mix(mix(C,g.mark,.45),g.accent,mask>0 ? .22 : 0); H+=float(g.eye*.05*std::cos(u*26)); rough=.5f; }
        C=C*std::max(.12,1.+double(fine)*1.15); C=C*(.55+.45*open); rough=std::clamp(rough+.07f*small-.05f*fine,.2f,1.f); if (g.cover==Cover::fur) rough=foot || lid || at_eye<1.55 || bald>.4 ? std::min(rough,.62f) : std::max(rough,.86f);      // the scene grows hair where it is rough
        if (g.glow>0) {      // living light: freckles in rows along the flanks and over the brow, larger ones among small ones, and a seam down every limb
            const float k=S*.080f; scatter(X/k,Y/k,Z/k,s0+21,d1,d2,w); const double row=smooth(.05,.45,std::sin(6.2831853f*(Z+Y*lean*.35f)/(wave*1.6f)+2.2f*big)), zone=std::max(row*smooth(.22,.40,up)*smooth(.98,.80,up),limb>0 ? .55*smooth(.35,.7,up) : 0.), near=smooth(1.9,.6,len(P-b.headAt)/std::max(g.skull,1e-6)); const double r0=.10+.17*w*w, dot_=smooth(r0+.05,r0-.03,d1+.04*mid)*(w>.42f ? 1 : 0)*std::max(zone,near*.9); o.glow=float(g.glow*dot_); C=mix(C,g.lit*.7,.34*dot_); }
        o.colour=C; o.high=H; o.rough=rough; o.ao=ao; return o; }
};
} // namespace detail

/// Paints a body and gives its sheets their places in the pictures.
inline Skin paint(Body& b, int size=1024) {
    using namespace detail; place(b,size); b.canvas=size; const Genome& g=b.genome; Skin o; o.size=size; const std::size_t all=std::size_t(size)*size; o.colour.assign(all*4,128); o.normal.assign(all*4,128); o.orm.assign(all*4,200);
    for (std::size_t i=0;i<all;++i) { o.normal[i*4+2]=255; o.orm[i*4]=255; o.orm[i*4+2]=0; }
    std::vector<float> high(all,0); std::vector<std::uint8_t> used(all,0); Dice dice(g.seed^0xc0a7); const auto s0=std::uint32_t(dice.next()); const bool round=g.plan==Plan::radial;
    const float size0=float(b.size), wave=float((round ? g.wide*.8 : g.trunk)*dice.in(.11,.2)), cell=float(size0*dice.in(.20,.34)), lean=float(dice.in(-.9,.9)); const double socks=dice.luck(.45) ? dice.in(.25,.55) : 0, mask=dice.luck(.55) && g.glow<=0 ? 1 : 0; const float sleek=float(g.wrinkle); const float gloss=float(g.gloss);
    const Hide hide(b,s0,wave,cell,lean,mask,socks); const bool beast=!g.guise && g.plan!=Plan::upright && g.plan!=Plan::seed && g.plan!=Plan::whirl; struct Metres { float x=1, y=1, lean=0; }; std::vector<V> broad; std::vector<Metres> pixel, even;      // how large a pixel is on the body, both ways, and how far from square they stand; square by square, and evened out at the corners
    const auto between=[&](const Sheet& s, double r, double c) { const int i=std::min(int(r),s.rows-2), j=std::min(int(c),s.cols-2); const float a=float(r-i), e=float(c-j); const auto *p=&even[std::size_t(i*s.cols+j)], *q=p+s.cols; const auto mix4=[&](float Metres::*m) { return (p[0].*m*(1-e)+p[1].*m*e)*(1-a)+(q[0].*m*(1-e)+q[1].*m*e)*a; }; return Metres{mix4(&Metres::x),mix4(&Metres::y),mix4(&Metres::lean)}; };
    std::vector<int> done; for (const auto& s:b.copies[0]) { if (s.what==4 || s.w<=0) continue; if (shared(s)) { if (std::find(done.begin(),done.end(),s.limb)!=done.end()) continue; done.push_back(s.limb); } const int x0=int(s.x)-3, y0=int(s.y)-3, w=int(s.w)+6, h=int(s.h)+6; const float perM=float(s.h/std::max(s.long_,1e-6)), grain=std::clamp(float(size0*.030)*perM,7.f,26.f);
        if (s.what>=10) { const int W=int(s.w), H2=int(s.h); const auto c=arbor::painted(g,s.what,s.limb-s.what*arbor::kKinds,W,H2); const auto sky=c.hollows();
            for (int y=0;y<h;++y) for (int x=0;x<w;++x) { const std::size_t from=c.at(x-3,y-3), at=std::size_t(std::clamp(y0+y,0,size-1))*size+std::size_t(std::clamp(x0+x,0,size-1)); const V C=c.c[from]*(.55+.45*double(sky[from])); used[at]=1; high[at]=c.z[from]*c.k; auto* q=&o.colour[at*4]; q[0]=std::uint8_t(srgb(C.x)*255+.5f); q[1]=std::uint8_t(srgb(C.y)*255+.5f); q[2]=std::uint8_t(srgb(C.z)*255+.5f); q[3]=255;
                auto* m=&o.orm[at*4]; m[0]=std::uint8_t(std::clamp(sky[from],.15f,1.f)*255); m[1]=std::uint8_t(std::clamp(c.rough[from],.05f,1.f)*255); m[2]=std::uint8_t(std::clamp(c.glow[from],0.f,1.f)*255); m[3]=255; } continue; }
        const bool real=beast && s.what==0; if (real) {
            pixel.assign(std::size_t(s.rows*s.cols),{}); const auto q=[&](int i, int j) { return s.points[std::size_t(i*s.cols+j)].p; }; const float least=float(b.size)*1e-5f; for (int i=0;i+1<s.rows;++i) for (int j=0;j+1<s.cols;++j) { const V X=q(i,j+1)-q(i,j)+q(i+1,j+1)-q(i+1,j), Y=q(i+1,j)-q(i,j)+q(i+1,j+1)-q(i,j+1); pixel[std::size_t(i*s.cols+j)]={std::max(least,float(len(q(i,j+1)-q(i,j))+len(q(i+1,j+1)-q(i+1,j)))*.5f*float(s.cols-1)/float(s.w)),std::max(least,float(len(q(i+1,j)-q(i,j))+len(q(i+1,j+1)-q(i,j+1)))*.5f*float(s.rows-1)/float(s.h)),float(dot(X,Y)/std::max(len(X)*len(Y),1e-12))}; }
            if (s.limb>0 && s.limb<200) { broad.resize(pixel.size()); for (std::size_t i=0;i<broad.size();++i) broad[i]=s.points[i].n; const int C=s.cols-1; for (int k=0;k<8;++k) for (int i=1;i+1<s.rows;++i) { for (int j=0;j<C;++j) { const auto n=[&](int a, int c) { return broad[std::size_t(a*s.cols+(c+C)%C)]; }; broad[std::size_t(i*s.cols+j)]=unit(n(i,j)+(n(i-1,j)+n(i+1,j))*.6+(n(i,j-1)+n(i,j+1))*.35); } broad[std::size_t(i*s.cols+C)]=broad[std::size_t(i*s.cols)]; } }
            even.assign(pixel.size(),{}); const int C=s.cols-1; for (int i=0;i<s.rows;++i) for (int j=0;j<=C;++j) { Metres m{0,0,0}; for (int k=0;k<4;++k) { const auto& o=pixel[std::size_t(std::clamp(i-k/2,0,s.rows-2)*s.cols+(j-k%2+C)%C)]; m.x+=o.x*.25f; m.y+=o.y*.25f; m.lean+=o.lean*.25f; } even[std::size_t(i*s.cols+j)]=m; } }
        for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
            const double u=std::clamp((y-3+.5)/s.h,0.,1.), v0=(x-3+.5)/s.w, v=v0-std::floor(v0); const double r=u*(s.rows-1), c=v*(s.cols-1); const int i=std::min(int(r),s.rows-2), j=std::min(int(c),s.cols-2); const float a=float(r-i), e=float(c-j);
            const Point& p00=s.points[std::size_t(i*s.cols+j)]; const Point& p01=s.points[std::size_t(i*s.cols+j+1)]; const Point& p10=s.points[std::size_t((i+1)*s.cols+j)]; const Point& p11=s.points[std::size_t((i+1)*s.cols+j+1)];
            const auto lerp=[&](auto f) { return (f(p00)*(1-e)+f(p01)*e)*(1-a)+(f(p10)*(1-e)+f(p11)*e)*a; };
            V P=lerp([](const Point& q) { return q.p; }); const V N=unit(lerp([](const Point& q) { return q.n; })); const float open=float(lerp([](const Point& q) { return double(q.open); }));
            const float X=round ? float(P.x) : std::fabs(float(P.x)), Y=float(P.y), Z=float(P.z), px=float(x-3), py=float(y-3);
            const double limb_=s.limb>0 && s.what==0 ? away(s,u) : 0; const float big=noise(X/size0*1.6f,Y/size0*1.6f,Z/size0*1.6f,s0), mid=noise(X/size0*5.f,Y/size0*5.f,Z/size0*5.f,s0+1);
            if (real) { const auto& own=pixel[std::size_t(i*s.cols+j)]; const auto m=between(s,r,c); const auto dot_=hide.at(s,P,N,s.limb>0 && s.limb<200 ? unit((broad[std::size_t(i*s.cols+j)]*(1-e)+broad[std::size_t(i*s.cols+j+1)]*e)*(1-a)+(broad[std::size_t((i+1)*s.cols+j)]*(1-e)+broad[std::size_t((i+1)*s.cols+j+1)]*e)*a) : N,open,u,px,py,std::sqrt(m.x*m.y),std::sqrt(own.x*own.y)); const std::size_t at=std::size_t(std::clamp(y0+y,0,size-1))*size+std::size_t(std::clamp(x0+x,0,size-1)); used[at]=1; high[at]=dot_.high; auto* q=&o.colour[at*4]; q[0]=std::uint8_t(srgb(dot_.colour.x)*255+.5f); q[1]=std::uint8_t(srgb(dot_.colour.y)*255+.5f); q[2]=std::uint8_t(srgb(dot_.colour.z)*255+.5f); q[3]=255;
                auto* k=&o.orm[at*4]; k[0]=std::uint8_t(std::clamp(dot_.ao,.12f,1.f)*255); k[1]=std::uint8_t(dot_.rough*255); k[2]=std::uint8_t(std::clamp(dot_.glow,0.f,1.f)*255); k[3]=255; continue; }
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
            if (s.what==6 && g.quills>0) {      // a quill: pale at the root and the point, dark rings between
                const double ring=smooth(-.15,.25,std::sin(u*(s.limb%2 ? 17 : 13)+.8)); C=mix(mix(g.belly,V{.62,.55,.42},.5),g.mark*.55,ring*smooth(.04,.14,u)*smooth(.97,.86,u)); ao=float(.5+.5*smooth(0,.35,u)); rough=.42f; }
            else if (s.what==6) { const int part=(s.limb-100)/2; const double tip=u; C=mix(g.base,g.belly,part==1 ? .10+.45*tip : .06+.26*tip)*(.62+.5*tip); if (s.limb%2) C=mix(C,g.mark,.42); if (part==1) C=mix(C,g.accent,.55*smooth(.35,.95,tip)); C=C*(1+.10*mid); ao=float(.45+.55*smooth(0,.45,tip)); }
            // Grain, in pixels; `fine` is the light and dark of single hairs and scales.
            float fine=0;
            const auto tiles=[&](float dx, float dy, float& dome, float& own) { const float R=std::max(1.f,std::round(float(s.w)/dx)), W=float(s.w)/R, ry=py/dy, k0=std::floor(ry); dome=0; for (int k=0;k<2;++k) { const float row=k0+float(k), shift=std::fmod(row+1000,2.f)*.5f, cx=px/W-shift, n=std::floor(cx+.5f), ux=cx-n, uy=ry-row-.5f+.0f; const float q=1.f-std::sqrt(ux*ux*3.6f+(uy)*(uy)*1.15f); if (q>dome) { dome=q; own=unitOf(hash(int(n+R*4)%int(R),int(row),3,s0)); } } dome=std::clamp(dome*1.5f,0.f,1.f); };
            if (s.what==6 && g.quills<=0) { const float q=flat(px/1.9f,py/22.f,s0+5), k=flat(px/6.f,py/40.f,s0+6); H+=q*.9f+k*1.2f; fine=q*.16f+k*.14f; rough=std::max(rough,.72f); }
            if (s.what==0) switch (g.cover) {
                case Cover::fur: { const float q=flat(px/2.1f,py/15.f+3*flat(px/30.f,py/30.f,s0+9),s0+5), k=flat(px/7.f+flat(px/22.f,py/22.f,s0+8)*2,py/34.f,s0+6); const bool bare=g.guise && rough<.77f; const float hair=bare ? .12f : 1; H+=(q*.75f+k*.8f)*hair; fine=(q*.13f+k*.09f)*hair; if (g.guise) rough=bare ? rough : .90f; else rough=std::max(rough,.72f); } break;
                case Cover::feathers: { float dome=0, own=0; tiles(grain*1.3f,grain*1.9f,dome,own); const float barb=flat(px/1.8f,py/9.f,s0+5); H+=std::sqrt(dome)*2.6f+barb*.6f; fine=(own-.5f)*.22f+barb*.07f-(dome<.12f ? .16f : 0); rough=std::max(rough,.6f); } break;
                case Cover::scales: { float dome=0, own=0; const float k=std::clamp(std::pow(1.1f/size0,.45f),.5f,1.f), q=std::max(grain*k,5.f); tiles(q,q*1.15f,dome,own); H+=std::sqrt(dome)*3.2f*k*k; fine=(own-.5f)*.24f-.30f*(1-float(smooth(.0,.22,dome))); ao*=.75f+.25f*float(smooth(0,.3,dome)); } break;
                case Cover::plates: { float dome=0, own=0; const float k=std::clamp(grain*3.2f,18.f,70.f); tiles(k,k*1.1f,dome,own); H+=float(smooth(0,.35,dome))*4.5f+flat(px/3.f,py/3.f,s0+5)*.5f; fine=(own-.5f)*.20f-.40f*(1-float(smooth(0,.18,dome))); ao*=.65f+.35f*float(smooth(0,.3,dome)); } break;
                case Cover::skin: { const float q=std::fabs(flat(px/9.f+flat(px/20.f,py/20.f,s0+7)*2,py/5.f,s0+5)), k=std::fabs(flat(px/24.f,py/10.f,s0+6)); H+=(std::sqrt(q)*.8f+std::sqrt(k)*1.1f)*sleek; fine=((q-.3f)*.13f+(k-.3f)*.08f)*(.4f+.6f*sleek); } break;
                case Cover::chitin: { const float q=flat(px/2.6f,py/2.6f,s0+5); H+=q*.35f; double band=1; if (s.limb<0) { const double f=std::fmod(u*11,1.); band=smooth(0,.10,f)*smooth(1,.97,f); H+=float(band*3.5-f*2.5); } fine=q*.05f-.45f*float(1-band); rough=std::min(rough,.42f); } break; }
            if (s.what==5 || (s.what==0 && s.limb>0 && g.plan==Plan::walker && Y<g.thick*.42)) { const double t=smooth(g.thick*.42,g.thick*.32,Y); C=mix(C,g.mark*.5+V{.02,.018,.015},t*.85); rough=float(mix(rough,.5,t)); }
            if (s.what==1 && s.limb==-2 && beast) {      // an ear: hide outside, bare and warm inside, darker at the rim
                const double chord=.5-.5*std::cos(2*kPi*v), in=smooth(-.05,.35,N.z)*smooth(1.,.80,u), rim=std::max(smooth(.80,1.,u),smooth(.10,.0,std::min(chord,1-chord))); C=mix(g.base,mix(g.belly,V{.36,.17,.12},.45),.75*in)*(1+.12*mid); C=mix(C,g.mark,.45*rim*(1-in)); fine=flat(px/2.f,py/11.f,s0+5)*.12f; H+=fine*4; rough=.74f; ao=std::max(ao,.6f)*float(1-.35*in*smooth(.5,.0,u)); }
            else if (s.what==1) {      // a wing, a sail, a crest, an ear: skin over rays, or quills
                const bool wing=s.rows>25 && g.plan!=Plan::walker, quill=g.cover==Cover::feathers || g.cover==Cover::fur; const double chord=.5-.5*std::cos(2*kPi*v), rays=wing ? double(std::max(3,g.fingers)) : double(std::max(5,(s.rows-1)/2)), turn=std::fabs(std::cos(kPi*u*rays)), ray=smooth(.80,.985,turn), edge=smooth(.86,.99,chord+.05*mid);
                const V dark=mix(g.base,g.mark,.45)*.75, warm=g.accent*(1+.30*big+.18*mid); C=mix(dark,warm,wing ? .55*smooth(.35,1.,chord+.25*mid)+.25*smooth(.55,1.,u) : .74*smooth(.02,.70,chord+.15*mid)); C=mix(C,g.belly*.8,wing && N.y<-.2 ? .45 : 0); C=mix(C,g.mark,(wing ? .40 : .32)*smooth(.0,.9,std::sin(chord*9+big*4.5+3*mid)-.25)*g.contrast);
                if (wing && quill) { const float R=26.f, q0=std::fmod(float(u)*R+100.f,1.f), q=std::fabs(q0-.5f), z=float(smooth(.18,.42,chord)), row=float(std::fmod(chord*3.2,1.)); fine=((q0-.5f)*.50f-.55f*float(smooth(.41,.5,q)))*z+flat(px*.6f+py*.35f,py/1.7f,s0+5)*.09f-(1-z)*.22f*float(smooth(.80,1.,row)); H+=(1-4*q*q)*3.2f*z+(1-z)*row*2.2f; C=mix(C,g.mark*1.1,.70*smooth(.84,.98,chord)+.35*smooth(.70,1.,u)); C=mix(C,g.belly,.18*z*smooth(.5,.9,mid+.5)); rough=.66f; }
                else { const float v1=std::fabs(noise(X/size0*7.f+1.5f*mid,Y/size0*7.f,Z/size0*7.f,s0+5)), v2=std::fabs(noise(X/size0*19.f,Y/size0*19.f+mid,Z/size0*19.f,s0+6)); const float vein=float(.55*smooth(.07,.015,v1)+.25*smooth(.09,.02,v2))*float(1-ray); C=mix(C,dark*.75,.80*ray*(1-.35*chord)); C=mix(C,mix(g.accent*.45,V{.10,.02,.015},.35),.42*vein); C=mix(C,g.mark,.55*edge); H+=float(ray*5)+vein*.7f+float(small_(X,Y,Z,size0,s0))*.5f; fine=.10f*mid-.18f*float(smooth(.985,1.,turn)); rough=float(.52-.10*ray); } ao=std::max(ao,.8f); }
            if (s.what==1 && g.glow>0) { const double chord=.5-.5*std::cos(2*kPi*v); float d1=0, d2=0, who=0; const float k=size0*.10f; scatter(X/k,Y/k,Z/k,s0+22,d1,d2,who); const double dot=smooth(.24,.14,d1)*(who>.5f ? 1 : 0)*smooth(.35,.8,chord); own_=float(g.glow*(.85*dot+.22*smooth(.90,1.,chord))); C=mix(C,g.lit*.8,.5*dot); }
            if (s.what==7) { C=g.plan==Plan::seed ? mix(g.base,g.lit,.25*u) : mix(g.mark,mix(g.base,g.lit,.45),smooth(.70,.95,u)); rough=.5f; }
            if (s.what==8) {      // the disc: arms of a spiral on thin skin, a bright rim
                const double chord=.5-.5*std::cos(2*kPi*v), arm=std::sin(kPi*2*(u*8-chord*1.6)), line=smooth(.35,.95,arm), rim=smooth(.86,.95,chord), vein=std::pow(std::fabs(std::sin(kPi*u*48)),14.); C=mix(mix(g.base,g.accent,.55*chord),g.lit,.55*line+.35*rim); H+=float(vein*3); fine=float(.12*vein); own_=float(g.glow*std::clamp(.10+.75*line*smooth(.02,.3,chord)+.7*rim,0.,1.)); rough=.45f; }
            if (s.what==9 && g.roll==3) {      // the shell of a nut: brown, streaked from pole to pole, dark in its seams, pale where it is worn
                const double streak=flat(px/14.f,py/2.6f,s0+5), seam=std::pow(std::fabs(std::cos(-2*kPi*v*2.5+(s.points.empty() || s.points[0].p.z<0 ? 0 : 1))),24.); C=mix(V{.17,.085,.036},V{.36,.21,.095},std::clamp(.45+.35*streak+.25*mid,0.,1.)); C=mix(C,V{.050,.026,.013},.8*seam); H+=float(streak*2.2-seam*6); fine=float(.20*streak-.35*seam); rough=.48f; }
            else if (s.what==9) { C=mix(V{.16,.13,.10},V{.72,.66,.54},smooth(.05,.45,u)); rough=.28f; }
            if (s.what==2 && g.guise) { C=V{.060,.038,.034}*(1+.25*mid); rough=.52f; } else if (s.what==2) { const double t=u, streak=flat(px/2.2f,py/26.f,s0+5), ring=std::sin(u*46+2*big+1.5*mid); C=mix(g.mark*.7+V{.035,.027,.020},mix(g.belly,V{.40,.31,.20},.6)*.85,smooth(.0,.75,t+.10*streak)); C=mix(C,V{.045,.034,.026},.65*smooth(.72,1.,t)); if (s.limb==300) C=mix(V{.060,.047,.036},V{.21,.17,.125},smooth(.3,1.,t+.2*streak)); else if (s.limb!=300 && g.spines>0 && b.headAt.z-P.z>g.skull*.6) C=mix(C,g.accent*(1.05+.3*mid),.85*smooth(.95,.25,t)); if (g.horn==Horn::fan) C=mix(C,g.accent,smooth(.3,1,t)); const float q=float(ring*(1-u)); H+=q*.9f+float(streak)*.8f; fine=q*.10f+float(streak)*.16f; rough=.50f+.08f*mid; }
            if (s.limb==201) {      // a chimney: skin that turns horn towards the lip, wrinkled round, dark within
                const double in=smooth(.72,.78,u), ring=std::sin(u*70+2*mid); C=mix(g.base*(.9+.2*big),mix(g.accent,g.belly,.3),smooth(.30,.70,u+.06*mid)); C=C*(1+.10*ring*(1-in)); C=mix(C,g.mark*.12,in); H+=float(ring*1.6*(1-in)); fine=float(.08*ring*(1-in)); rough=.62f; ao*=float(1-.6*in); own_=float(g.glow*.8*in); }
            if (s.limb==202) {      // a leaf that eats light: the pigment of the plants, a rib, veins that branch off it, a worn rim
                const double chord=.5-.5*std::cos(2*kPi*v), off=std::fabs(chord-.5)*2, rib=smooth(.10,.03,off), veins=smooth(.80,.97,std::fabs(std::cos(kPi*(u*9-off*1.4)))); C=mix(g.leaf*1.25,g.leaf*.65,.5+.5*big)*(1+.25*mid); C=mix(C,mix(g.leaf,g.belly,.6),.55*std::max(rib,.6*veins*smooth(1.,.5,off))); C=mix(C,mix(g.accent,g.mark,.4),.6*smooth(.80,1.,std::max(off,u))); H+=float(3.5*rib+2*veins); fine=float(.08*mid); rough=.46f; own_=float(g.glow*.5*rib); }
            if (s.limb==230) { C=mix(g.lit,V{.08,.13,.03},.35)*(.45+.75*u)*(1+.2*mid); const float vein=float(smooth(.10,.0,std::fabs(std::fabs(v-.5)-.25))); C=C*(1+.25*vein); fine=0; H+=vein*2; rough=.6f; }
            if (s.what==3 && g.shell>0) horn_(g,P,N,big,mid,C,H,fine,rough,ao); else if (s.what==3) {      // armour: bands of bony plates, each with a keel, worn pale at the edges and dark between
                const double f=std::fmod(u*7,1.); float a=0, c=0, q=0; const float k=size0*.17f; cells(X/k,Y/k,Z/k,s0+33,a,c,q); const float rim=float(smooth(.02,.22,c-a)), band=float(smooth(0,.10,f)*smooth(1.,.95,f)); float a2=0, c2=0, q2=0; const float k2=size0*.040f; cells(X/k2,Y/k2,Z/k2,s0+34,a2,c2,q2); const float grit=float(smooth(.0,.35,c2-a2));
                C=mix(g.base*.75,mix(g.mark,g.accent,.18)*1.25,.45+.35*q); C=C*(1+.20*big+.16*mid); C=mix(C,mix(g.belly,V{.42,.34,.24},.5),.42*smooth(.30,.02,a)+.22*smooth(.70,.95,f)); H+=(rim*(1-.6f*a))*7.f+grit*1.1f+band*3.f; fine=(q-.5f)*.22f-.55f*(1-rim)-.40f*(1-band)-.10f*(1-grit); rough=.56f+.10f*mid; ao*=(.45f+.55f*rim)*(.6f+.4f*band); }
            C=C*std::max(.12,1.+fine*1.15); C=C*(.62+.38*open);
            const int tx=std::clamp(x0+x,0,size-1), ty=std::clamp(y0+y,0,size-1); const std::size_t at=std::size_t(ty)*size+tx; used[at]=1; high[at]=H; auto* q=&o.colour[at*4]; q[0]=std::uint8_t(srgb(C.x)*255+.5f); q[1]=std::uint8_t(srgb(C.y)*255+.5f); q[2]=std::uint8_t(srgb(C.z)*255+.5f); q[3]=255;
            auto* m=&o.orm[at*4]; m[0]=std::uint8_t(std::clamp(ao,.2f,1.f)*255); m[1]=std::uint8_t(std::clamp(rough,.05f,1.f)*255); m[2]=std::uint8_t(std::clamp(own_,0.f,1.f)*255); m[3]=255; }
        if (real) for (int y=0;y<h;++y) for (int x=0;x<w;++x) {      // slopes in true measure
            const auto m=between(s,std::clamp((y-3+.5)/s.h,0.,1.)*(s.rows-1),std::clamp((x-3+.5)/std::fabs(s.w),0.,1.)*(s.cols-1)); const auto q=[&](int a, int c) { return high[std::size_t(std::clamp(y0+std::clamp(c,0,h-1),0,size-1))*size+std::size_t(std::clamp(x0+std::clamp(a,0,w-1),0,size-1))]; };
            const float nx=std::clamp((q(x+1,y)-q(x-1,y))*.5f/m.x,-2.2f,2.2f), lean=std::clamp(m.lean,-.85f,.85f), ny=std::clamp(((q(x,y+1)-q(x,y-1))*.5f/m.y-lean*nx)/std::sqrt(1-lean*lean),-2.2f,2.2f),      // where rows and columns do not cross square, the slope along a column is partly that of the row
                l=1/std::sqrt(nx*nx+ny*ny+1); const std::size_t at=std::size_t(std::clamp(y0+y,0,size-1))*size+std::size_t(std::clamp(x0+x,0,size-1)); used[at]=2; auto* n=&o.normal[at*4]; n[0]=std::uint8_t((-nx*l*.5f+.5f)*255+.5f); n[1]=std::uint8_t((ny*l*.5f+.5f)*255+.5f); n[2]=std::uint8_t((l*.5f+.5f)*255+.5f); n[3]=255; } }
    for (int y=1;y<size-1;++y) for (int x=1;x<size-1;++x) { const std::size_t at=std::size_t(y)*size+x; if (used[at]!=1) continue; const float nx=(used[at+1] && used[at-1]) ? (high[at+1]-high[at-1])*.5f : 0, ny=(used[at+size] && used[at-size]) ? (high[at+size]-high[at-size])*.5f : 0, l=1/std::sqrt(nx*nx+ny*ny+1); auto* q=&o.normal[at*4]; q[0]=std::uint8_t((-nx*l*.5f+.5f)*255+.5f); q[1]=std::uint8_t((ny*l*.5f+.5f)*255+.5f); q[2]=std::uint8_t((l*.5f+.5f)*255+.5f); q[3]=255; }
    return o;
}

} // namespace aiverse::genesis::creature
