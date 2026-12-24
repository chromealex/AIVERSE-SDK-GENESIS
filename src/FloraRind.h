#pragma once
// GENESIS flora, rind: the picture of bark or skin, one tile of `rind.tile` metres that meets itself on all four sides. Up in the picture is up the stem.
//
// The height comes first; slope, shade, wear and moss are read off it, so that light and colour tell the same story. The tile sets the scale: the same
// number of ridges stands in every tile, a smaller tile makes finer bark. A plant without wood wears flesh.skin in place of rind.base, and its pattern
// in flesh.mark; rind.patch is then the wax, dust or scale upon it.
#include "Flora.h"

namespace aiverse::genesis::flora {
namespace detail {
inline float ease(float a, float b, float x) { x=std::clamp((x-a)/(b-a),0.f,1.f); return x*x*(3-2*x); }
inline float blend(float a, float b, float t) { return a+(b-a)*t; }
/// Noise over the unit square that meets itself: nx, ny cells across, each octave twice as fine.
inline float cloud(float x, float y, int nx, int ny, int octaves, std::uint32_t s) { float sum=0, k=.5f; for (int i=0;i<octaves;++i) { sum+=k*noise(x*float(nx),y*float(ny),s+std::uint32_t(i)*131u,nx,ny); nx*=2; ny*=2; k*=.5f; } return sum; }
/// Scattered seeds and the land round each: how far the seed, how far the border (in cells), and which seed it is.
struct Land { float far=9, edge=9, dx=0, dy=0; std::uint32_t id=0; };
inline Land land(float x, float y, int nx, int ny, std::uint32_t s, float loose=.85f) {
    x*=float(nx); y*=float(ny); const float fx=std::floor(x), fy=std::floor(y); const int i=int(fx), j=int(fy); float best=99, ox[9], oy[9]; int who=0, k=0; std::uint32_t id=0;
    for (int b=-1;b<=1;++b) for (int a=-1;a<=1;++a,++k) { const int p=i+a<0 ? nx-1 : (i+a)%nx, q=j+b<0 ? ny-1 : (j+b)%ny; const auto h=hash(p,q,s); ox[k]=fx+float(a)+.5f+loose*(float(h&0xffff)/65535.f-.5f)-x; oy[k]=fy+float(b)+.5f+loose*(float(h>>16)/65535.f-.5f)-y; const float d=ox[k]*ox[k]+oy[k]*oy[k]; if (d<best) { best=d; who=k; id=h; } }
    Land l; l.far=std::sqrt(best); l.dx=-ox[who]; l.dy=-oy[who]; l.id=id*0x9e3779b9u; for (int q=0;q<9;++q) if (q!=who) { const float ax=ox[q]-ox[who], ay=oy[q]-oy[who], w=std::sqrt(ax*ax+ay*ay); if (w>1e-4f) l.edge=std::min(l.edge,(ox[q]*ox[q]+oy[q]*oy[q]-best)/(2*w)); } return l;
}
/// Running mean of a picture that meets itself, r pixels to each side, both ways.
inline std::vector<float> soften(const std::vector<float>& in, int n, int r) {
    std::vector<float> a(in.size()), b(in.size()); const float k=1.f/float(2*r+1); const auto w=[n](int i) { return (i%n+n)%n; };
    for (int j=0;j<n;++j) { float s=0; for (int i=-r;i<=r;++i) s+=in[std::size_t(j*n+w(i))]; for (int i=0;i<n;++i) { a[std::size_t(j*n+i)]=s*k; s+=in[std::size_t(j*n+w(i+r+1))]-in[std::size_t(j*n+w(i-r))]; } }
    std::vector<float> sum(std::size_t(n),0.f); for (int j=-r;j<=r;++j) for (int i=0;i<n;++i) sum[std::size_t(i)]+=a[std::size_t(w(j)*n+i)];
    for (int j=0;j<n;++j) for (int i=0;i<n;++i) { b[std::size_t(j*n+i)]=sum[std::size_t(i)]*k; sum[std::size_t(i)]+=a[std::size_t(w(j+r+1)*n+i)]-a[std::size_t(w(j-r)*n+i)]; }
    return b;
}
/// One place of a bark: height 0..1, share of the patch colour, of the deep colour, brightness, roughness.
struct Grain { float h=.5f, patch=0, deep=0, tone=1, rough=.85f; };
inline Grain grain(Bark kind, float x, float y, std::uint32_t s) {
    Grain g; const float wx=cloud(x,y,4,4,3,s+1), wy=cloud(x,y,4,4,3,s+2);
    const auto fibre=[&](float a, float b, int nx, int ny) { return .6f*noise(a*float(nx),b*float(ny),s+31,nx,ny)+.4f*noise(a*float(nx*2),b*float(ny*2),s+32,nx*2,ny*2); };
    switch (kind) {
    case Bark::fissured: {      // Long ridges that part and meet again, their backs cracked across and split along, of torn fibre; deep furrows between.
        const float X=x+.050f*wx+.012f*cloud(x,y,11,9,2,s+3), Y=y+.05f*wy; const Land a=land(X,Y,8,2,s+4,.95f), b=land(X+.006f*wy,Y+.010f*cloud(x,y,14,20,2,s+7),17,7,s+5,.95f); const float f=fibre(X,Y,64,7), torn=noise(X*150,Y*26,s+33,150,26), rough=cloud(x,y,30,22,4,s+6), id=part(a.id), id2=part(b.id);
        const float flank=std::clamp((a.edge+.05f*rough+.02f*f)*2.7f,0.f,1.f), ridge=flank*(2-flank), crack=ease(.0f,.12f,b.edge+.05f*rough), back=ridge*(.66f+.12f*id+.10f*(id2-.5f)); g.h=std::clamp(back-.15f*(1-crack)*ridge+(.10f*f+.05f*torn)*(.35f+ridge)+.15f*rough+.08f,0.f,1.f);
        g.tone=.84f+.16f*id+.16f*(id2-.5f)*ridge+.24f*f+.12f*torn+.34f*rough; g.patch=std::clamp(.65f*ease(.62f,.92f,g.h+.14f*rough)*(.5f+.5f*id),0.f,1.f); g.deep=.35f*(1-ease(.0f,.25f,ridge)); g.rough=.92f; break; }
    case Bark::plates: {        // Plates with gaps between them, each of thin leaves that have flaked away to different depths.
        const float ragged=cloud(x,y,18,18,3,s+3), X=x+.03f*wx+.010f*ragged, Y=y+.03f*wy+.007f*cloud(x,y,20,16,2,s+9); const Land a=land(X,Y,7,4,s+4,.95f); const float gap=ease(.01f+.05f*part(a.id*5u),.10f+.12f*part(a.id*5u),a.edge+.05f*ragged), fine=cloud(x,y,40,30,3,s+5), id=part(a.id);
        const float depth=1.1f+2.6f*cloud(X+.02f*ragged,Y,11,9,3,s+6)+1.1f*(id-.5f)+1.6f*ease(0.f,.45f,a.edge), k=std::clamp(depth,0.f,2.999f), step=std::floor(k), at=k-step, flake=(step+ease(.0f,.16f,at))/3; const float under=(1-ease(0.f,.05f,at))*float(step>0);
        g.h=std::clamp(gap*(.36f+.44f*flake+.10f*(id-.5f))+.10f*fine+.05f*ragged+.05f,0.f,1.f); const float lay=part(hash(int(step),int(a.id>>12),s)); g.tone=.82f+.34f*lay+.30f*fine; g.deep=.30f*under; g.patch=.7f*ease(.35f,.95f,lay+.4f*fine)*gap; g.rough=.84f+.1f*fine; break; }
    case Bark::smooth: {        // Taut skin: faint girdling wrinkles, breathing pores in short lying rows, clouds of old lichen.
        const float X=x+.01f*wx, Y=y+.012f*wy; const Land a=land(X,Y,16,38,s+4,.95f); const float id=part(a.id), wide=.16f+.3f*part(a.id*7u), lens=id>.52f ? 1-ease(.45f,1.f,std::hypot(a.dx/wide,a.dy/.15f)) : 0.f, slit=id>.52f ? 1-ease(.2f,.8f,std::hypot(a.dx/(wide*.8f),a.dy/.05f)) : 0.f;
        const float girdle=noise(X*7,Y*56,s+5,7,56)*.5f+noise(X*14,Y*110,s+6,14,110)*.3f, bump=cloud(x,y,9,6,3,s+7), fine=cloud(x,y,48,48,3,s+8); g.h=std::clamp(.52f+.16f*bump+.07f*girdle+.05f*fine+.3f*lens-.42f*slit,0.f,1.f);
        g.patch=.62f*ease(-.42f,.60f,cloud(x+.02f*wy,y,7,6,5,s+9))+.20f*ease(.02f,.30f,cloud(x,y+.02f*wx,19,16,3,s+10)); g.deep=.75f*slit+.12f*ease(.1f,.5f,-bump); g.tone=1+.10f*girdle+.22f*fine+.18f*lens; g.rough=.68f+.12f*fine; break; }
    case Bark::peeling: {       // Thin sheets one on another: each ends in a torn, lifted edge and leaves the fresher one bare.
        const float X=x+.02f*wx, Y=y+.02f*wy; float h=.12f, tone=.9f, pat=0, dark=0; int top=0;
        for (int i=1;i<=4;++i) { const auto q=s+std::uint32_t(i)*17u; const float f=cloud(X,Y,4,3,4,q)+.10f*noise(X*8,Y*30,q+5,8,30)+.03f*noise(X*60,Y*20,q+6,60,20)+.10f-.05f*float(i); if (f>0) { const float lip=1-ease(0.f,.07f,f); h=.12f+.17f*float(i)*ease(0.f,.018f,f)+.07f*lip+(1-ease(0.f,.018f,f))*(h-.12f); top=i; dark=0; pat=.15f*lip; } else if (f>-.055f) dark=std::max(dark,.7f*(1+f/.055f)); }
        const float line=noise(X*5,Y*90,s+90,5,90), fine=cloud(x,y,48,44,3,s+91); const Land a=land(X,Y,10,30,s+92,.9f); const float dash=part(a.id)>.66f ? 1-ease(.6f,1.f,std::hypot(a.dx/.42f,a.dy/.12f)) : 0.f;
        const float lay=part(hash(top,3,s)); g.h=std::clamp(h+.045f*line+.07f*fine+.05f*dash,0.f,1.f); g.patch=std::clamp(pat+.85f*float(top&1)*(.6f+.4f*lay),0.f,1.f); g.deep=std::min(1.f,dark+.45f*dash); g.tone=tone+.2f*lay+.10f*line+.24f*fine; g.rough=.6f+.2f*float(top==0); break; }
    case Bark::rings: {         // Where leaves have been: a collar for each, wavy, with the stubs of its fibres and upright cracks between.
        const float wave=.42f*cloud(x,y,3,4,2,s+3)+.16f*cloud(x,y,14,12,2,s+4)+.22f*noise(0,y*11,s+15,1,11), Y=y*11+wave, k=std::floor(Y), q=Y-k; const int row=((int(k)%11)+11)%11; const float id=part(hash(row,5,s)), worn=ease(-.35f,.25f,noise(x*9,k*7.3f,s+16,9,0)), lip=ease(.0f,.05f,q)*(1-ease(.08f,.18f+.16f*id,q))*(.35f+.65f*worn), hollow=(ease(.80f,.97f,q)+1-ease(0.f,.05f,q))*(.4f+.6f*worn);
        const float f=fibre(x+.01f*wx,y,64,14), fine=cloud(x,y,50,50,3,s+6); const Land a=land(x+.008f*wx+.003f*noise(x*40,y*60,s+17,40,60),y,26,11,s+7,.9f); const float crack=(1-ease(.0f,.06f,std::fabs(a.dx)+.05f*fine))*float(part(a.id)>.45f)*ease(.40f,.18f,std::fabs(a.dy)), teeth=lip*ease(-.2f,.5f,noise(x*88,k*3.7f,s+8,88,0));
        g.h=std::clamp(.42f+.10f*(1-q)+.32f*lip+.10f*teeth-.32f*hollow-.22f*crack+.09f*f+.12f*fine+.08f*(id-.5f),0.f,1.f); g.patch=std::clamp(.55f*lip+.3f*ease(-.1f,.4f,cloud(x,y,8,14,3,s+9)),0.f,1.f); g.deep=std::clamp(.5f*hollow+.45f*crack,0.f,1.f); g.tone=.88f+.2f*id+.18f*f+.22f*fine; g.rough=.85f; break; }
    case Bark::scales: {        // Bases of fallen leaves: rows of blunt scales, each over the one above it.
        const int nx=9, ny=14; float h=0, best=-1; std::uint32_t who=0; float ux=0, uy=0; const float X=(x+.03f*wx+.004f*cloud(x,y,22,22,2,s+6))*float(nx), Y=(y+.022f*wy+.004f*cloud(x,y,26,20,2,s+7))*float(ny);
        for (int b=-1;b<=1;++b) { const int row=int(std::floor(Y))+b, wrap=(row%ny+ny)%ny; const float off=(wrap&1) ? .5f : 0.f; const int col=int(std::floor(X-off)); const auto id=hash((col%nx+nx)%nx,wrap,s+4); const float px=(X-off-float(col)-.5f)*(1.74f+.5f*part(id)), py=(Y-float(row)-.45f+.40f*part(id*3u))*.98f;
            const float shape=1-std::pow(std::fabs(px),2.2f)-std::pow(std::fabs(py-.28f*(1-px*px))*1.12f,2.6f); if (shape<=0) continue; const float z=.35f+.42f*py+.22f*std::sqrt(shape)-.10f*std::fabs(px); if (z>best) { best=z; h=z; who=id; ux=px; uy=py; } }
        const float fine=cloud(x,y,44,44,3,s+5), f=fibre(x,y,90,12); if (best<0) { g.h=.06f+.05f*f; g.deep=1; g.tone=.7f; break; } const float keel=1-ease(0.f,.16f,std::fabs(ux)), tip=ease(.45f,.85f,uy);
        g.h=std::clamp(.12f+.72f*h+.06f*keel+.07f*f+.13f*fine,0.f,1.f); g.tone=.76f+.45f*part(who*5u)+.16f*f+.26f*fine; g.patch=std::clamp(.75f*tip+.25f*keel+.2f*(part(who*11u)-.5f),0.f,1.f); g.deep=.45f*(1-ease(-.6f,.0f,uy)); g.rough=.75f; break; }
    case Bark::thorny: {        // Smooth bark set with cones of cork, each ringed where it grew, a sharp dark point on the older ones.
        const float X=x+.015f*wx, Y=y+.015f*wy, fine=cloud(x,y,60,60,2,s+5), bump=cloud(x,y,8,7,3,s+6), f=fibre(X,Y,40,9); const Land a=land(X,Y,8,8,s+4,.75f); const float id=part(a.id), size=id>.18f ? .20f+.22f*part(a.id*3u) : 0.f; float cone=0, ring=0, foot=0; if (size>0) { const float q=std::hypot(a.dx,a.dy*.86f)/size*(1+.08f*noise(std::atan2(a.dy,a.dx)*2.5f,id*50,s+8)); cone=std::max(0.f,1-q); ring=std::sin(q*22)*ease(0.f,.2f,cone); foot=ease(1.35f,1.f,q); }
        const float torn=cloud(x,y,26,18,3,s+10); const Land b=land(X+.012f*torn,Y+.012f*wx,13,6,s+9,.95f); const float line=(1-ease(.0f,.05f,b.edge))*ease(-.25f,.2f,torn+.3f*bump); g.h=std::clamp(.26f+.14f*bump+.07f*f+.12f*fine-.09f*line+.60f*std::pow(cone,.85f)+.025f*ring+.05f*foot,0.f,1.f); g.patch=.7f*ease(.05f,.5f,cone)*(1-ease(.62f,.85f,cone))+.3f*ease(0.f,.4f,bump); g.deep=std::clamp(.9f*ease(.66f,.9f,cone)+.35f*line,0.f,1.f); g.tone=.95f+.18f*f+.26f*fine+.08f*ring; g.rough=.78f; break; }
    case Bark::corky: {         // Swollen, spongy ridges with deep soft valleys, pitted here and there.
        const float lump=cloud(x,y,13,11,3,s+3), X=x+.055f*wx+.022f*lump, Y=y+.055f*wy+.02f*cloud(x,y,10,12,2,s+8); const Land a=land(X,Y,8,4,s+4,.95f), p=land(x+.004f*lump,y,46,46,s+5,.95f); const float up=std::clamp((a.edge+.03f*lump)*3.2f,0.f,1.f), round=std::sqrt(1-(1-up)*(1-up)), fine=cloud(x,y,44,44,3,s+7), layer=noise(x*8,y*60+3*wx,s+6,8,60), pit=(1-ease(.05f,.10f+.25f*part(p.id*3u),p.far))*float(part(p.id)>.62f);
        g.h=std::clamp(.06f+.66f*round+.22f*lump+.05f*layer*up+.16f*fine-.14f*pit,0.f,1.f); g.tone=.92f+.2f*(part(a.id)-.5f)+.10f*layer+.36f*fine-.15f*pit; g.patch=.65f*ease(.55f,.95f,g.h); g.deep=.3f*pit; g.rough=.95f; break; }
    case Bark::plaited: {       // Many stems grown into one: ropes that cross over and under and have fused where they touch.
        float top=0, tilt=0, second=0; int who=0; constexpr int n=10; for (int i=0;i<n;++i) { const auto q=hash(i,7,s); const float ph=6.2831853f*part(q), k=1+float(q%3u), at=(float(i)+.5f)/n+.070f*std::sin(6.2831853f*k*y+ph)+.03f*std::sin(6.2831853f*(k+1)*y+ph*3)+.012f*wx, r=.056f+.034f*part(q*3u)+.012f*std::sin(6.2831853f*2*y+ph*5); float d=x-at; d-=std::round(d); d/=r; if (std::fabs(d)<1) { const float z=std::sqrt(1-d*d)*(.55f+4*r)+.22f*std::sin(6.2831853f*(k+1)*y+ph*2); if (z>top) { second=top; top=z; who=i; tilt=d; } else second=std::max(second,z); } }
        const float f=noise((x+tilt*.02f)*70,y*10+float(who)*3,s+5,70,10), fine=cloud(x,y,36,36,4,s+6), seam=1-ease(0.f,.13f,top-second); g.h=std::clamp(.10f+.74f*top-.07f*seam+.07f*f+.18f*fine,0.f,1.f); g.tone=.82f+.36f*part(hash(who,11,s))+.16f*f+.3f*fine; g.deep=top<=0 ? 1.f : .5f*seam; g.patch=.55f*ease(.0f,.4f,cloud(x,y,6,6,3,s+8))*ease(.4f,.8f,g.h); g.rough=.82f; break; }
    case Bark::fleshy: {        // A tight skin of cells, pores sunk between them, soft folds, and wax that has been rubbed off in places.
        const Land c=land(x+.003f*wx,y,84,84,s+4,.95f), p=land(x,y,48,48,s+5,.95f); const float on=float(part(p.id)>.35f), size=.06f+.05f*part(p.id*3u), dome=1-ease(.05f,.75f,c.far), pore=(1-ease(size*.5f,size*1.4f,p.far))*on, rim=ease(size,size*1.5f,p.far)*(1-ease(size*1.5f,size*2.6f,p.far))*on, fold=cloud(x+.02f*wx,y,9,12,4,s+6), fine=cloud(x,y,100,100,2,s+7), line=noise((x+.02f*wx)*11,(y+.01f*wy)*46,s+8,11,46);
        g.h=std::clamp(.55f+.12f*dome+.34f*fold+.06f*line-.24f*pore+.06f*rim+.06f*fine,0.f,1.f); const float rubbed=cloud(x+.015f*wy,y+.02f*wx,9,8,4,s+9), scratch=ease(.35f,.75f,noise((x+.03f*wx)*34,(y+.02f*wy)*9,s+10,34,9)); g.patch=.50f*ease(-.30f,.35f,rubbed+.25f*fine)*(1-.7f*scratch)*(1-.5f*pore); g.deep=.35f*pore; g.tone=.95f+.10f*dome+.20f*cloud(x,y,14,14,3,s+11)+.10f*fine; g.rough=.42f+.34f*g.patch+.08f*fine; break; }
    case Bark::fibrous: {       // A felt of hanging hair and roots, thick strands over thin, frayed.
        const float X=x+.03f*wx, Y=y+.02f*wy; float h=.05f, tone=.8f; for (int i=0;i<4;++i) { const int nx=18<<i, ny=2+2*i; const auto q=s+40u+std::uint32_t(i)*9u; const float at=X*float(nx)+.9f*noise(x*float(3+i),y*float(4+3*i),q,3+i,4+3*i); const float a=std::floor(at), d=at-a-.5f; const int col=((int(a)%nx)+nx)%nx; const float id=part(hash(col,i,q)), there=noise(id*90,Y*float(ny)+0*id,q+1,0,ny); const float z=std::sqrt(std::max(0.f,1-4.6f*d*d))*ease(-.55f,.35f,there)*(.98f-.13f*float(i))*(.6f+.4f*id); if (z>h) { h=z; tone=.72f+.5f*part(hash(col,i+9,q)); } }
        const float fine=noise(X*190,Y*22,s+90,190,22), mat=cloud(x,y,5,6,3,s+91); g.h=std::clamp(.08f+.72f*h+.18f*mat+.05f*fine,0.f,1.f); g.tone=tone+.12f*fine; g.patch=.5f*ease(.55f,.9f,h); g.deep=.5f*(1-ease(.05f,.35f,h)); g.rough=.95f; break; }
    }
    return g;
}
/// Depth of the relief against the side of the tile.
inline float relief(Bark k) { constexpr float d[]={.050f,.034f,.0075f,.015f,.026f,.044f,.060f,.052f,.050f,.0055f,.034f}; return d[std::size_t(k)]; }
/// How much of flesh.mark lies at a place of a skin. x, y: 0..1 of a picture that meets itself.
inline float marking(Pattern p, float x, float y, std::uint32_t s, float edge=0) {
    const float w=cloud(x,y,5,5,3,s+201);
    switch (p) { case Pattern::plain: return 0;
    case Pattern::veined: { const Land a=land(x+.03f*w,y+.03f*w,9,7,s+202,.95f); return 1-ease(.015f,.075f,a.edge); }
    case Pattern::margined: return std::max(edge,.8f*ease(.55f,.85f,std::fabs(noise((x+.02f*w)*8,0,s+203,8,0))));
    case Pattern::spotted: { const Land a=land(x+.012f*w,y,10,10,s+204,.8f); return part(a.id)>.3f ? 1-ease(.8f,1.f,a.far/(.14f+.24f*part(a.id*3u))) : 0.f; }
    case Pattern::striped: { const float q=(x+.012f*w)*9; const float d=std::fabs(q-std::floor(q)-.5f)*2; return ease(.52f,.66f,d+.12f*w); }
    case Pattern::halved: return ease(-.03f,.03f,cloud(x,y,3,2,4,s+205));
    case Pattern::flushed: return .85f*ease(-.25f,.35f,cloud(x,y,3,3,3,s+206)); }
    return 0;
}
} // namespace detail

inline Skin paintRind(const Genome& g, int size) {
    using namespace detail; const int n=std::max(size,4); Skin out{Image(n,n),Image(n,n)}; const auto N=std::size_t(n*n); const Rind& r=g.rind; const auto s=std::uint32_t(dice(g,40).next()); const bool bare=!g.wood.present && g.flesh.form!=Form::none;
    const bool stalk=bare && g.flesh.form==Form::cap, stump=bare && g.flesh.form==Form::bracket;       // the rind is then a stalk under a cap, or the dead wood under shelves
    const V base=stump ? r.base : stalk ? mix(g.flesh.inside,g.flesh.skin,.28) : bare ? g.flesh.skin : r.base, deep=bare && !stump ? mix(base*.30,r.deep,.35) : r.deep; const Pattern pattern=bare && !stalk && !stump ? g.flesh.pattern : Pattern::plain; const float rough=float(std::clamp(r.rough,0.,1.)), moss=float(std::clamp(r.moss,0.,1.)), lichen=float(std::clamp(r.lichen,0.,1.));
    std::vector<Grain> all(N); std::vector<float> h(N); for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const auto q=std::size_t(j*n+i); all[q]=grain(r.kind,(float(i)+.5f)/float(n),1-(float(j)+.5f)/float(n),s); h[q]=all[q].h; }
    const float depth=relief(r.kind)*(.35f+1.3f*rough); const int near_=std::max(1,n/128), wide=std::max(2,n/24); const auto low=soften(h,n,near_), broad=soften(soften(h,n,wide),n,wide);
    // Moss first settles where water stays, then spreads in cushions; it has a height of its own and fills the cracks. A stem has only that first moss in its
    // picture: cushions and crusts would come back in every tile, so whoever draws it lays them over the whole stem (kOwnBark of examples/world/Closeup.h).
    std::vector<float> green(N,0.f), crust(N,0.f), pale(N,0.f);
    if (moss>0 || lichen>0) for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
        const auto q=std::size_t(j*n+i); const float x=(float(i)+.5f)/float(n), y=1-(float(j)+.5f)/float(n), hollow=broad[q]-h[q];
        // Both keep to small patches: a large one would be found again a tile higher.
        if (moss>0) { const float c=cloud(x,y,8,8,4,s+301), m=bare ? ease(.0f,.16f,c+1.1f*hollow+.80f*moss-.52f) : .6f*ease(.05f,.45f,1.3f*c+1.6f*hollow+.35f*moss-.52f); if (m>0) { const Land t=land(x+.004f*c,y,58,58,s+302,.95f), f=land(x,y,128,128,s+303,.95f); green[q]=m; crust[q]=m*(.42f+.30f*(1-t.far)+.16f*(1-f.far)+.3f*c); } }
        if (lichen>0 && bare) { const Land a=land(x+.02f*cloud(x,y,16,16,3,s+305),y+.02f*cloud(x,y,16,16,3,s+306),11,11,s+304,.95f); const float id=part(a.id), size_=(.16f+.46f*part(a.id*3u)*part(a.id*7u))*(.5f+.7f*lichen); if (id<.25f+.7f*lichen) { const float k=a.far/size_, in=1-ease(.86f,1.f,k+.45f*cloud(x,y,34,34,3,s+307)); pale[q]=in*(1-green[q])*(.72f+.28f*ease(.45f,.95f,k)); } } }
    if (moss>0) for (std::size_t q=0;q<N;++q) h[q]=blend(h[q],std::max(h[q]*.55f+crust[q]*.5f,.25f*h[q]+crust[q]),green[q]);
    if (lichen>0) for (std::size_t q=0;q<N;++q) if (pale[q]>0) h[q]+=.06f*pale[q]*(.6f+.8f*noise(float(q%std::size_t(n))*.45f,float(q/std::size_t(n))*.45f,s+308));
    const float slope=float(n)*depth*.5f; const V bright=r.glow>0 ? [&] { const V c=bare ? g.flesh.mark : r.patch; return c*(.85/std::max({c.x,c.y,c.z,.02})); }() : V{};
    for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
        const auto q=std::size_t(j*n+i), L=std::size_t(j*n+(i+n-1)%n), R=std::size_t(j*n+(i+1)%n), U=std::size_t((j+n-1)%n*n+i), D=std::size_t((j+1)%n*n+i); const Grain& a=all[q]; const float x=(float(i)+.5f)/float(n), y=1-(float(j)+.5f)/float(n);
        float nx=(h[L]-h[R])*slope, ny=(h[D]-h[U])*slope; const float steep=std::sqrt(nx*nx+ny*ny), most=2.4f; if (steep>most) { nx*=most/steep; ny*=most/steep; } const float k=1/std::sqrt(1+nx*nx+ny*ny); nx*=k; ny*=k;
        const float dent=std::clamp((low[q]-h[q])*4,-.5f,1.f), pit=std::clamp((broad[q]-h[q])*2.2f,-.6f,1.f), shade=std::clamp(1-(bare ? .45f : .34f)*std::max(dent,0.f)-(bare ? .55f : .34f)*std::max(pit,0.f)*std::min(1.f,depth*40)+.16f*std::max(-pit,0.f),.12f,1.3f), dirt=std::clamp(a.deep+std::max(pit,0.f)*(bare ? .9f : .7f)*std::min(1.f,depth*30),0.f,1.f);
        V c=mix(base,r.patch,std::clamp(a.patch*(bare ? .8f : 1.f),0.f,1.f)); if (pattern!=Pattern::plain) c=mix(c,g.flesh.mark,marking(pattern,x,y,s)*(.8f+.2f*a.tone)); c=mix(c,deep,dirt)*double(a.tone*shade);
        // Age and weather: one stem is never of one colour. Kept faint and fine, or the eye would find it again in the next tile.
        const float warm=cloud(x,y,6,6,3,s+310); c.x*=1+.10f*warm; c.z*=1-.10f*warm; c=c*(1+.10*cloud(x+.3f,y,9,9,2,s+311)); float ro=a.rough;
        if (pale[q]>0) { const V l=mix(V{.44,.48,.38},V{.52,.50,.30},part(hash(int(x*7),int(y*7),s))*.5); c=mix(c,l*(.75+.3*double(shade)*a.tone),.88*pale[q]); ro=.95f; }
        if (green[q]>0) { const float t=std::clamp(crust[q]*1.6f-.12f,0.f,1.f), dry=ease(-.2f,.45f,cloud(x,y,11,11,3,s+313)); const V m=mix(r.mossColour*.35,mix(r.mossColour*1.25,V{.135,.125,.035},double(dry)*.45),double(t)); c=mix(c,m*double(.55f+.45f*shade),green[q]); ro=blend(ro,.97f,green[q]); }
        if (r.glow>0) { const float lit=ease(.15f,.7f,std::max(pit,0.f)*1.6f+a.deep*.6f)+.5f*ease(.86f,1.f,1-std::fabs(cloud(x,y,7,4,3,s+312))*4); c=mix(c,bright,std::clamp(lit,0.f,1.f)*std::min(1.,r.glow*1.4)); }
        auto* co=out.colour.at(i,j); auto* re=out.relief.at(i,j); co[0]=srgb(c.x); co[1]=srgb(c.y); co[2]=srgb(c.z); co[3]=255; const auto byte=[](float v) { return std::uint8_t(std::lround(std::clamp(v,0.f,255.f))); }; re[0]=byte(128+127*nx); re[1]=byte(128+127*ny); re[2]=byte(255*h[q]);
        if (bare && r.kind==Bark::fleshy) ro=blend(ro,float(g.flesh.gloss),.6f);
        re[3]=byte(255*std::clamp(ro+.12f*(rough-.5f)+.1f*std::max(pit,0.f),.05f,1.f));
    }
    return out;
}
} // namespace aiverse::genesis::flora
