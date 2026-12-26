#pragma once
// GENESIS, whether a people likes a house: not its walls (Taste.h) but the whole of it, its outline, its colours and its gloss, and whether it looks like one of theirs.
//
//   liking::Taste t=liking::taste(folk,style);  t.stuff=liking::stuffs(place);  t.own=faces of the parents' houses;  t.others=faces of what strangers build
//   const double v=liking::liked(t,mass);                      // -1..1; a house is then worth its use times 1+gives(t,ease,spare)*v
//   for (auto& c:liking::crowns(t,mass)) ...                   // the same house with matter that bears nothing: ribs, a flare, rings, horns; whoever calls asks whether it stands
//   liking::coat(t,face,palette,purse)                         // which paint over the body of the house and which over its tops, and whether it is polished
//
// Only the matter is read (Mass.h), never by what way it was built: whatever fills the cells is judged alike. A Face is what one sees from a hill, in shares and proportions, so the
// size of a house does not count. What is wanted of each comes from the style of the town (taste::Style), which drifts from parents to children; what the parents built is dear, what
// strangers build is not ours. By that alone a people comes to a family of outlines of its own and keeps it. A few milliseconds a house. No engine, no pictures, no files.
#include "Fabric.h"
#include "Mass.h"
#include "Taste.h"

namespace aiverse::genesis::liking {
using ::genesis::world::mass::Mass; using ::genesis::world::mass::Cell; using ::genesis::world::mass::Air; using fabric::Kind; using taste::Rgb;
inline constexpr int kKinds=int(Kind::count);

// ---- What one sees ---------------------------------------------------------------------------------------------------------------------------------------------------
/// All 0..1 but slim (the logarithm of height over breadth) and flare (-1 runs to a point, 0 straight up, 1 opens like a funnel). curve: how much of its skin is bent; mirror, turn: how
/// nearly it is the same mirrored, and turned; hang: of what it covers, the share with air under it; crowd: 1-1/(number of tops); point: how sharp they end; rhythm: how surely the same
/// comes again, upwards, along or round; open: share of holes and panes in the skin. body, top: shares of each stuff on the lower and on the upper part, by Kind.
struct Face { bool any=false; double slim=0, curve=0, mirror=0, turn=0, flare=0, hang=0, crowd=0, point=0, rhythm=0, open=0, skinM2=0, topM2=0, highM=0, wideM=0; int tops=1; std::array<float,std::size_t(kKinds)> body{}, top{}; };

namespace detail {
using taste::detail::ramp; using taste::detail::one; using taste::detail::kPi;
/// The house on coarser squares, forty to its longest side, with its rooms filled: of 0 nothing, else the stuff, 254 a room or a hole.
struct Coarse { static constexpr int kSide=40; int nx=0, ny=0, nz=0; double e=1; std::vector<std::uint8_t> of; std::vector<float> high; std::size_t at(int i, int j, int k) const { return (std::size_t(k)*std::size_t(ny)+std::size_t(j))*std::size_t(nx)+std::size_t(i); } bool in(int i, int j, int k) const { return i>=0 && j>=0 && k>=0 && i<nx && j<ny && k<nz; } bool full(int i, int j, int k) const { return in(i,j,k) && of[at(i,j,k)]; } };
inline bool seen(const Cell& c) { return c.stuff ? c.stuff!=::genesis::world::mass::kWater && c.fill>25 : c.fill!=std::uint8_t(Air::Outside); }
inline Coarse coarse(const Mass& m) {
    Coarse o; if (!m.good()) return o; int a[3]{m.nx,m.ny,m.nz}, b[3]{-1,-1,-1}; int ground=0; while (ground<m.nz && m.z(ground)<=0) ++ground; for (int k=ground;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) { const auto& c=m.cells[m.at(i,j,k)]; if (!c.stuff || !seen(c)) continue; const int q[3]{i,j,k}; for (int d=0;d<3;++d) { a[d]=std::min(a[d],q[d]); b[d]=std::max(b[d],q[d]); } }
    if (b[0]<0) return o; a[2]=ground; const double L[3]{(b[0]-a[0]+1)*m.cell,(b[1]-a[1]+1)*m.cell,(b[2]-a[2]+1)*m.cell}; o.e=std::max({L[0],L[1],L[2]})/Coarse::kSide; const auto n=[&](int d) { return std::max(1,int(std::ceil(L[d]/o.e-1e-9))); }; o.nx=n(0); o.ny=n(1); o.nz=n(2); o.of.assign(std::size_t(o.nx)*std::size_t(o.ny)*std::size_t(o.nz),0);
    // Matter shows even where it fills a small part of a square; a room only where there is nothing else.
    if (o.e<=m.cell) { for (int k=0;k<o.nz;++k) for (int j=0;j<o.ny;++j) for (int i=0;i<o.nx;++i) { const auto c=m.get(a[0]+std::min(int((i+.5)*o.e/m.cell),b[0]-a[0]),a[1]+std::min(int((j+.5)*o.e/m.cell),b[1]-a[1]),a[2]+std::min(int((k+.5)*o.e/m.cell),b[2]-a[2])); if (seen(c)) o.of[o.at(i,j,k)]=c.stuff ? c.stuff : 254; } }
    else for (int k=a[2];k<=b[2];++k) for (int j=a[1];j<=b[1];++j) for (int i=a[0];i<=b[0];++i) { const auto& c=m.cells[m.at(i,j,k)]; if (!seen(c)) continue; auto& v=o.of[o.at(std::min(int((i-a[0]+.5)*m.cell/o.e),o.nx-1),std::min(int((j-a[1]+.5)*m.cell/o.e),o.ny-1),std::min(int((k-a[2]+.5)*m.cell/o.e),o.nz-1))]; if (c.stuff && c.stuff<=kKinds) v=c.stuff; else if (!v) v=254; }
    // Many builders do not say which air is a room: what no way from outside leads to, two squares wide, is within.
    { const std::size_t N=o.of.size(); std::vector<std::uint8_t> near(N,0), out(N,0); std::vector<int> todo; const auto tight=[&](int i, int j, int k) { for (int q=0;q<8;++q) if (o.full(i+(q&1),j+(q>>1&1),k+(q>>2&1))) return true; return false; }; for (int k=0;k<o.nz;++k) for (int j=0;j<o.ny;++j) for (int i=0;i<o.nx;++i) near[o.at(i,j,k)]=tight(i,j,k);
      const auto go=[&](int i, int j, int k) { if (!o.in(i,j,k)) return; const auto q=o.at(i,j,k); if (out[q] || near[q]) return; out[q]=1; todo.push_back(int(q)); }; for (int k=0;k<o.nz;++k) for (int j=0;j<o.ny;++j) for (int i=0;i<o.nx;++i) if (!i || !j || i==o.nx-1 || j==o.ny-1 || k==o.nz-1) go(i,j,k);
      while (!todo.empty()) { const int q=todo.back(); todo.pop_back(); const int i=q%o.nx, j=q/o.nx%o.ny, k=q/o.nx/o.ny; go(i+1,j,k); go(i-1,j,k); go(i,j+1,k); go(i,j-1,k); go(i,j,k+1); go(i,j,k-1); }
      auto wide=out; for (int k=0;k<o.nz;++k) for (int j=0;j<o.ny;++j) for (int i=0;i<o.nx;++i) if (out[o.at(i,j,k)]) for (int q=1;q<8;++q) { const int x=i+(q&1), y=j+(q>>1&1), z=k+(q>>2&1); if (o.in(x,y,z)) wide[o.at(x,y,z)]=1; }
      for (int k=0;k<o.nz;++k) for (int j=0;j<o.ny;++j) for (int i=0;i<o.nx;++i) { auto& v=o.of[o.at(i,j,k)]; if (v || wide[o.at(i,j,k)]) continue; bool side=!i || !j || i==o.nx-1 || j==o.ny-1 || k==o.nz-1; for (int d=0;d<6 && !side;++d) side=wide[o.at(i+(d==0)-(d==1),j+(d==2)-(d==3),k ? k+(d==4)-(d==5) : k+(d==4))]!=0; if (!side) v=254; } }
    o.high.assign(std::size_t(o.nx)*std::size_t(o.ny),0); for (int j=0;j<o.ny;++j) for (int i=0;i<o.nx;++i) for (int k=o.nz;k-->0;) if (o.of[o.at(i,j,k)]) { o.high[std::size_t(j*o.nx+i)]=float(k+1); break; }
    return o;
}
/// How surely a line of numbers repeats itself, 0..1: the best of its likenesses to itself moved on, after what only rises or falls slowly is taken off, by how strong the ups and downs are.
inline double again(const std::vector<double>& v, bool round) {
    const int n=int(v.size()); if (n<9) return 0; const int w=std::max(2,n/6); std::vector<double> d(std::size_t(n),0.); double mean=0, all=0; for (double x:v) mean+=x/n; if (mean<=1e-9) return 0; const auto at=[&](int i) { return round ? v[std::size_t((i%n+n)%n)] : v[std::size_t(std::clamp(i,0,n-1))]; }; for (int i=0;i<n;++i) { double s=0; for (int k=-w;k<=w;++k) s+=at(i+k); d[std::size_t(i)]=(v[std::size_t(i)]-s/(2*w+1))/mean; all+=d[std::size_t(i)]*d[std::size_t(i)]; }
    const double strong=std::sqrt(all/n); if (strong<.01) return 0; double best=0; bool fell=false; double last=1; for (int lag=2;lag<=(round ? n/5 : n/2);++lag) { double s=0, a=0, b=0; const int to=round ? n : n-lag; for (int i=0;i<to;++i) { const double x=d[std::size_t(i)], y=d[std::size_t((i+lag)%n)]; s+=x*y; a+=x*x; b+=y*y; } const double r=a>0 && b>0 ? s/std::sqrt(a*b) : 0; fell|=r<.2 || r>last+.05; last=r; if (fell) best=std::max(best,r); } return one(best)*ramp(.015,.09,strong);
}
}

inline Face face(const Mass& m) {
    using namespace detail; Face f; const auto c=coarse(m); if (c.of.empty()) return f; f.any=true; const int X=c.nx, Y=c.ny, Z=c.nz; const double e=c.e; const auto h=[&](int i, int j) { return i<0 || j<0 || i>=X || j>=Y ? 0. : double(c.high[std::size_t(j*X+i)]); };
    double plan=0, cx=0, cy=0, hang=0, top=0; for (int j=0;j<Y;++j) for (int i=0;i<X;++i) { const double v=h(i,j); if (v<=0) continue; plan+=1; cx+=i+.5; cy+=j+.5; top=std::max(top,v); int k=0; while (!c.of[c.at(i,j,k)]) ++k; hang+=k*e>std::max(.25,.07*Z*e); } cx/=plan; cy/=plan;
    f.highM=top*e; f.wideM=std::sqrt(plan)*e; f.slim=dmath::log(f.highM/f.wideM); f.hang=hang/plan; double sharp=0; for (float v:c.high) sharp+=v>.8*top; f.point=1-ramp(.03,.45,sharp/plan);
    // Upwards: how wide it is at every height.
    { std::vector<double> r(std::size_t(int(top)),0.); double s=0, w=0; for (int k=0;k<int(top);++k) { double a=0; for (int j=0;j<Y;++j) for (int i=0;i<X;++i) a+=c.of[c.at(i,j,k)]!=0; r[std::size_t(k)]=std::sqrt(a); const double z=(2*k+1)/top-1; s+=z*r[std::size_t(k)]; w+=r[std::size_t(k)]; } f.flare=std::clamp(3*s/w,-1.,1.); f.rhythm=again(r,false); }
    // Round about, and along both sides of the plan: the tops as one sees them against the sky.
    { constexpr int A=72; std::vector<double> r(A,0.); for (int a=0;a<A;++a) { const double u=dmath::cos(2*kPi*a/A), v=dmath::sin(2*kPi*a/A); for (double t=0;t<X+Y;t+=.5) if (h(int(std::floor(cx+u*t)),int(std::floor(cy+v*t)))>0) r[std::size_t(a)]=t; } f.rhythm=std::max(f.rhythm,again(r,true)); std::vector<double> sx(std::size_t(X),0.), sy(std::size_t(Y),0.); for (int j=0;j<Y;++j) for (int i=0;i<X;++i) { sx[std::size_t(i)]=std::max(sx[std::size_t(i)],h(i,j)); sy[std::size_t(j)]=std::max(sy[std::size_t(j)],h(i,j)); } f.rhythm=std::max({f.rhythm,again(sx,false),again(sy,false)}); }
    // Mirrored and turned: what both fill against what either fills.
    { const auto same=[&](double u, double v, bool flip) { double both=0, either=0; const int R=std::max(X,Y); for (int j=-R;j<R;j+=2) for (int i=-R;i<R;i+=2) { const double x=i+1, y=j+1; const double p=flip ? u*x+v*y : u*x-v*y, q=flip ? v*x-u*y : v*x+u*y; const double a=h(int(std::floor(cx+x)),int(std::floor(cy+y))), b=h(int(std::floor(cx+p)),int(std::floor(cy+q))); both+=std::min(a,b); either+=std::max(a,b); } return either>0 ? both/either : 0; };
      double mirror=0; for (int k=0;k<18;++k) mirror=std::max(mirror,same(dmath::cos(2*kPi*k/18),dmath::sin(2*kPi*k/18),true)); f.mirror=ramp(.45,.93,mirror); double turn=0; for (int k:{60,90,120}) turn+=same(dmath::cos(kPi*k/180),dmath::sin(kPi*k/180),false)/3; f.turn=ramp(.45,.93,turn); }
    // Tops: water that sinks from the highest point; a top counts if it stands out by an eighth of the height before it joins a higher one.
    { std::vector<int> order; for (int q=0;q<X*Y;++q) if (c.high[std::size_t(q)]>0) order.push_back(q); std::stable_sort(order.begin(),order.end(),[&](int a, int b) { return c.high[std::size_t(a)]>c.high[std::size_t(b)]; }); std::vector<int> up(std::size_t(X*Y),-1); std::vector<float> born(std::size_t(X*Y),0); const auto root=[&](int q) { while (up[std::size_t(q)]!=q) q=up[std::size_t(q)]=up[std::size_t(up[std::size_t(q)])]; return q; }; int n=0;
      for (int q:order) { up[std::size_t(q)]=q; born[std::size_t(q)]=c.high[std::size_t(q)]; const int i=q%X, j=q/X; for (int dy=-1;dy<=1;++dy) for (int dx=-1;dx<=1;++dx) { const int a=i+dx, b=j+dy; if ((!dx && !dy) || a<0 || b<0 || a>=X || b>=Y || up[std::size_t(b*X+a)]<0) continue; int r=root(b*X+a), s=root(q); if (r==s) continue; if (born[std::size_t(r)]<born[std::size_t(s)]) std::swap(r,s); if (double(born[std::size_t(s)])-double(c.high[std::size_t(q)])>=.12*top) ++n; up[std::size_t(s)]=r; } }
      std::vector<char> had(std::size_t(X*Y),0); for (int q:order) { const int r=root(q); if (!had[std::size_t(r)]) { had[std::size_t(r)]=1; ++n; } } f.tops=std::max(1,n); f.crowd=1-1./f.tops; }
    // The skin: what it is of, which way it looks, and whether it bends. The way it looks is the slope of the matter blurred over seven squares.
    { const int P=3, U=X+2*P+2, V=Y+2*P+2, W=Z+2*P+2; const auto id=[&](int i, int j, int k) { return (std::size_t(k)*std::size_t(V)+std::size_t(j))*std::size_t(U)+std::size_t(i); }; std::vector<float> b(std::size_t(U)*std::size_t(V)*std::size_t(W),0), t(b.size(),0); for (int k=0;k<Z+P+1;++k) for (int j=0;j<Y;++j) for (int i=0;i<X;++i) if (c.full(i,j,std::max(0,k-P-1))) b[id(i+P+1,j+P+1,k)]=1;      // under the ground it goes on as it stands
      for (int axis=0;axis<3;++axis) for (int pass=0;pass<2;++pass) { const std::size_t step=axis==0 ? 1 : axis==1 ? std::size_t(U) : std::size_t(U)*std::size_t(V); for (int k=0;k<W;++k) for (int j=0;j<V;++j) for (int i=0;i<U;++i) { const int q=axis==0 ? i : axis==1 ? j : k, n=axis==0 ? U : axis==1 ? V : W; const auto I=id(i,j,k); t[I]=(b[I]+(q>0 ? b[I-step] : b[I])+(q+1<n ? b[I+step] : b[I]))/3; } b.swap(t); }
      struct Way { float x=0, y=0, z=0; bool on=false; }; std::vector<Way> n(c.of.size()); double all=0, holes=0;
      for (int k=0;k<Z;++k) for (int j=0;j<Y;++j) for (int i=0;i<X;++i) { const auto q=c.at(i,j,k); if (!c.of[q]) continue; int bare=0; for (int d=0;d<5;++d) bare+=!c.full(i+(d==0)-(d==1),j+(d==2)-(d==3),k+(d==4)); if (!bare) continue; const auto I=id(i+P+1,j+P+1,k+P+1); const auto R=std::size_t(U), S=R*std::size_t(V); Way w{b[I-1]-b[I+1],b[I-R]-b[I+R],b[I-S]-b[I+S],true}; const float l=std::sqrt(w.x*w.x+w.y*w.y+w.z*w.z); if (l<1e-4f) { w.on=false; } else { w.x/=l; w.y/=l; w.z/=l; } n[q]=w;
          const int s=c.of[q]; const bool pane=s==254 || (s>=1 && s<=kKinds && fabric::kPhysics[std::size_t(s-1)].clear); all+=bare; holes+=pane ? bare : 0; const bool upper=w.z>.4f || k+.5>.8*top; if (s<=kKinds) (upper ? f.top : f.body)[std::size_t(s-1)]+=float(bare); (upper ? f.topM2 : f.skinM2)+=bare; }
      // Bent: in the plan, if it looks all ways and not four only, however the house is turned; upwards, if it leans in all ways and not in three at most (walls, slopes, a flat top).
      double c4=0, s4=0, flat=0, skin=0; std::array<double,12> lean{}; for (const auto& a:n) { if (!a.on || a.z<-.2f) continue; const double h2=double(a.x*a.x+a.y*a.y), h1=std::sqrt(h2); skin+=1; if (h1>.3) { const double x=a.x/h1, y=a.y/h1, c2=x*x-y*y, s2=2*x*y; c4+=h1*(c2*c2-s2*s2); s4+=h1*2*c2*s2; flat+=h1; } const double u=std::clamp(dmath::atan2(double(a.z),h1)/(.5*kPi),0.,1.)*11; const int b_=std::min(int(u),10); lean[std::size_t(b_)]+=1-(u-b_); lean[std::size_t(b_+1)]+=u-b_; }
      double held=0; for (int q=0;q<3;++q) { int at=0; double most=-1; for (int b_=0;b_<12;++b_) { const double v=lean[std::size_t(b_)]+(b_<11 ? lean[std::size_t(b_+1)] : 0); if (v>most) { most=v; at=b_; } } held+=std::max(0.,most); lean[std::size_t(at)]=0; if (at<11) lean[std::size_t(at+1)]=0; }
      const double round=flat>0 ? 1-std::sqrt(c4*c4+s4*s4)/flat : 0, leans=skin>0 ? 1-held/skin : 0; f.curve=.6*ramp(.15,.9,round)+.4*ramp(.09,.28,leans); f.open=all>0 ? holes/all : 0; const auto part=[](auto& p) { float s=0; for (float v:p) s+=v; if (s>0) for (float& v:p) v/=s; }; part(f.body); part(f.top); f.skinM2*=e*e; f.topM2*=e*e; }
    return f;
}

/// 0: nothing in common, 1: one could not tell them apart. How many of the marks by which one knows a house from afar are the same.
inline double alike(const Face& a, const Face& b) {
    if (!a.any || !b.any) return a.any==b.any; const auto d=[](double x, double y, double wide) { return (x-y)*(x-y)/(wide*wide); }; double same=0, other=0; for (std::size_t k=0;k<std::size_t(kKinds);++k) { same+=double(std::min(a.body[k],b.body[k])); other+=double(std::min(a.top[k],b.top[k])); }
    const double far=1.2*d(a.curve,b.curve,.4)+d(a.slim,b.slim,.6)+d(a.flare,b.flare,.45)+.8*d(a.hang,b.hang,.4)+.8*d(a.crowd,b.crowd,.4)+.6*d(a.point,b.point,.5)+.6*d(a.rhythm,b.rhythm,.5)+.4*d(a.mirror,b.mirror,.5)+.5*d(a.turn,b.turn,.5)+.7*(1-same)*(1-same)+.7*(1-other)*(1-other); return dmath::exp(-.45*far);
}

// ---- Whether it is liked ---------------------------------------------------------------------------------------------------------------------------------------------
/// A stuff as it lies there in the sun: its colour, and how much it shines, 0..1.
struct Look { Rgb colour{.3,.2,.12}; double gloss=.05; };
using Looks=std::array<Look,std::size_t(kKinds)>;
/// Of the stuffs of a place. Gloss: what is not rough.
inline Looks stuffs(const fabric::Place& p, fabric::Rock rock=fabric::Rock::Basalt) { Looks o; for (int k=0;k<kKinds;++k) o[std::size_t(k)]={fabric::of(p,Kind(k),rock),1-fabric::kKinds[std::size_t(k)].rough}; return o; }
struct Taste { taste::Folk folk; taste::Style style; Looks stuff{}; std::vector<Face> own, others; };      // own: houses they grew up in; others: what strangers build
inline Taste taste(const taste::Folk& f, const taste::Style& s) { Taste t; t.folk=f; t.style=s; return t; }

/// What they would have if it cost nothing: for whoever makes houses to choose from, so that he need not guess. The numbers are those of a Face.
struct Wish { double curve=.5, slim=0, flare=0, hang=0, crowd=0, point=0; int tops=1; bool mirror=false, turn=false, rhythm=false; };
inline Wish wish(const taste::Style& s) { const auto& w=s.trait; const auto& u=s.shape; Wish o; o.curve=w[taste::Curve]; o.slim=-1.3+2.6*double(w[taste::Tall]); o.flare=-.75+1.4*double(u[taste::Flare]); o.hang=.7*double(u[taste::Hang]); o.crowd=.95*double(u[taste::Crowd]); o.point=u[taste::Point]; o.tops=std::clamp(int(1/(1-o.crowd)+.5),1,12); o.mirror=w[taste::Mirror]>.5; o.turn=w[taste::Turn]>.5; o.rhythm=w[taste::Repeat]>.5; return o; }

enum Part { Line, Order, Height, Opening, Hanging, Tops, Sharp, Rhythm, Colour, Shine, Ours, kParts };
inline constexpr std::array<taste::Name,kParts> kPartSaid{{{"линии","lines"},{"симметрия","symmetry"},{"стройность","slenderness"},{"раструб или сужение","opening or closing upwards"},{"что висит","what hangs"},{"вершины","tops"},{"острота","sharpness"},{"повтор","repeats"},{"цвет","colour"},{"блеск","gloss"},{"узнаётся свой дом","one knows it for ours"}}};
// GIVEN(liking): how much each mark of a house counts for whether it is liked; that being known for one's own counts for a quarter; by asking what a people keeps of its houses when their use changes.
inline constexpr std::array<double,kParts> kPart{.15,.07,.09,.12,.07,.09,.05,.08,.12,.06,.30};
/// How the colours of a house do for them, -1..1 (0 for who has no eyes: senses.cones 0): whether it stands out from soil and leaf, and whether body and top are as far apart as they like.
inline double colours(const Taste& t, const std::vector<std::pair<Rgb,double>>& body, const std::vector<std::pair<Rgb,double>>& top) {
    const auto& s=t.folk.senses; if (s.cones<1) return 0; double out=0, all=0; Rgb mean[2]{{0,0,0},{0,0,0}}; int side=0; for (const auto* p:{&body,&top}) { double w=0; for (const auto& [c,v]:*p) { const auto q=taste::see(s,c); out+=v*std::sqrt(taste::apart(s,q,t.folk.soil)*taste::apart(s,q,t.folk.leaf)); all+=v; w+=v; for (std::size_t k=0;k<3;++k) mean[side][k]+=v*c[k]; } if (w>0) for (double& k:mean[side]) k/=w; else mean[side]=mean[0]; ++side; }
    if (all<=0) return 0; out/=all; const double off=taste::apart(s,taste::see(s,mean[0]),taste::see(s,mean[1])), want=.05+.7*double(t.style.trait[taste::Contrast]), show=.2+.5*std::max(t.folk.mores.court,t.folk.mores.rival); return .6*std::clamp((out-.5*show)/(.5*show),-1.,1.)+.4*(1-2*std::min(1.,std::fabs(off-want)/.45));
}
/// Each part, -1..1; 0 for what cannot be told.
inline std::array<double,kParts> parts(const Taste& t, const Face& f) {
    using namespace detail; std::array<double,kParts> o{}; if (!f.any) return o; const auto& w=t.style.trait; const auto wants=wish(t.style); const auto near=[](double a, double b, double wide) { const double d=(a-b)/wide; return 2/(1+d*d)-1; };
    o[Line]=near(f.curve,wants.curve,.4); o[Order]=(2*double(w[taste::Mirror])-.6)*(2*f.mirror-1)*.6+(2*double(w[taste::Turn])-.8)*(2*f.turn-1)*.4; o[Height]=near(f.slim,wants.slim,.8); o[Opening]=near(f.flare,wants.flare,.4); o[Hanging]=near(f.hang,wants.hang,.3); o[Tops]=near(f.crowd,wants.crowd,.35); o[Sharp]=near(f.point,wants.point,.45); o[Rhythm]=(2*double(w[taste::Repeat])-.4)*(2*f.rhythm-1);
    std::vector<std::pair<Rgb,double>> body, top; double shine=0; for (std::size_t k=0;k<std::size_t(kKinds);++k) { if (f.body[k]>0) body.push_back({t.stuff[k].colour,double(f.body[k])*f.skinM2}); if (f.top[k]>0) top.push_back({t.stuff[k].colour,double(f.top[k])*f.topM2}); shine+=t.stuff[k].gloss*(double(f.body[k])*f.skinM2+double(f.top[k])*f.topM2); } const double m2=f.skinM2+f.topM2; if (m2>0) shine/=m2; o[Colour]=colours(t,body,top); o[Shine]=t.folk.senses.cones<1 ? 0 : (2*double(w[taste::Gloss])-.3)*(2*ramp(.05,.7,shine)-1);
    // Ours: like the house one was a child in, and unlike what strangers live in. Before there is a first house of theirs, only strangers count.
    double own=0, other=0; for (const auto& a:t.own) own=std::max(own,alike(a,f)); for (const auto& a:t.others) other=std::max(other,alike(a,f)); o[Ours]=std::clamp((t.own.empty() ? 0 : 2*std::sqrt(own)-1)-.8*other,-1.,1.);
    for (double& v:o) v=std::clamp(v,-1.,1.); return o;
}
/// -1..1: how much they like the look of it. One mind in many bodies does not care: 0.
inline double liked(const Taste& t, const Face& f) { if (!f.any || t.folk.mores.oneMind) return 0; const auto p=parts(t,f); double v=0, all=0; for (std::size_t i=0;i<kParts;++i) { if (i==Ours && t.own.empty() && t.others.empty()) continue; v+=kPart[i]*p[i]; all+=kPart[i]; } return std::clamp(v/all*1.4,-1.,1.); }
inline double liked(const Taste& t, const Mass& m) { return liked(t,face(m)); }
/// How much more a house is worth to them that they like altogether: use times 1+gives*liked. ease: how gladly they rest rather than work, spare: what is left of a year, both as in cells::Site::time.
// GIVEN(gives): a house shows for a lifetime who lives in it, so more is given for it than for any other thing that is only lovely: from a quarter of its use, where there is no hour to spare, to eight tenths; by weigh::worth over all their things.
inline double gives(const Taste& t, double ease, double spare) { return t.folk.weight/taste::kMost*(.25+.55*detail::ramp(0,.5,std::max(0.,spare)*(.5+2*std::clamp(ease,0.,1.)))); }

/// The strongest reasons for and against, in words.
inline std::vector<taste::Reason> why(const Taste& t, const Face& f, std::size_t most=3) {
    std::vector<taste::Reason> o; if (t.folk.mores.oneMind) return taste::because(t.folk); const auto p=parts(t,f); std::vector<std::size_t> by(kParts); for (std::size_t i=0;i<kParts;++i) by[i]=i; std::stable_sort(by.begin(),by.end(),[&](std::size_t a, std::size_t b) { return std::fabs(kPart[a]*p[a])>std::fabs(kPart[b]*p[b]); });
    for (std::size_t i:by) { if (o.size()>=most || std::fabs(p[i])<.15) break; const bool yes=p[i]>0; o.push_back({std::string(yes ? "по душе: " : "не по душе: ")+kPartSaid[i].ru,std::string(yes ? "liked: " : "not liked: ")+kPartSaid[i].en,kPart[i]*p[i]}); } return o;
}

// ---- The colour of the whole house -----------------------------------------------------------------------------------------------------------------------------------
/// Paints of the palette for the body and for the tops, -1: as the stuff is; polished: made to shine. hours: of bare hands for one coat, every `lasts` years: an hour a square metre, a third of what a pattern takes.
struct Coat { int body=-1, top=-1; bool polished=false; double hours=0, liked=0; };
/// What the house is painted all over with, if that is worth the work. m2 of the face; the pattern of taste::adorn() goes on top of it.
inline Coat coat(const Taste& t, const Face& f, const taste::Palette& p, const taste::Purse& q, double lasts=12) {
    using namespace detail; Coat best; if (!f.any || t.folk.weight<=0 || t.folk.senses.cones<1) return best; const double worth=t.folk.weight*q.spare*q.heads*q.share*kPart[Colour]*4; bool any=false; double most=0;
    const auto mean=[&](const auto& part) { Rgb c{}; double g=0; for (std::size_t k=0;k<std::size_t(kKinds);++k) { for (std::size_t i=0;i<3;++i) c[i]+=double(part[k])*t.stuff[k].colour[i]; g+=double(part[k])*t.stuff[k].gloss; } return std::pair{c,g}; }; const auto [bare,shineB]=mean(f.body); const auto [bareTop,shineT]=mean(f.top); const double m2=f.skinM2+f.topM2;
    for (int a=-1;a<taste::kPaints;++a) for (int b=-1;b<taste::kPaints;++b) for (bool shine:{false,true}) { if ((a>=0 && p[std::size_t(a)].there<.12) || (b>=0 && p[std::size_t(b)].there<.12)) continue; const Rgb A=a<0 ? bare : p[std::size_t(a)].colour, B=b<0 ? bareTop : p[std::size_t(b)].colour; const double glint=shine ? .7 : (shineB*f.skinM2+shineT*f.topM2)/std::max(m2,.1);
        double v=colours(t,{{A,f.skinM2}},{{B,f.topM2}}); const auto hue=[&](int k, double w) { if (k>=0) v+=w*(double(t.style.hue[std::size_t(k)])-.5); }; hue(a,.8); hue(b,.5); v+=.5*(2*double(t.style.trait[taste::Gloss])-.3)*(2*ramp(.05,.7,glint)-1);
        const auto hours=[&](int k, double area) { return k<0 ? 0 : area/std::max(.2,std::min(1.,p[std::size_t(k)].there)); }; const double h=hours(a,f.skinM2)+hours(b,f.topM2)+(shine ? 2*m2 : 0), net=worth*.5*v-h/lasts/taste::kYear; if (!any || net>most+1e-15) { any=true; most=net; best={a,b,shine,h,v}; } }
    return best;
}

// ---- What bears nothing ----------------------------------------------------------------------------------------------------------------------------------------------
/// The same house with something more on it. Named only by numbers: count: how many times round (0: all round); reach: metres it stands out; high: metres it goes over the top; from: where it begins, share of the height.
struct Crown { enum Way : std::uint8_t { Ribs, Funnel, Rings, Horns } way=Ribs; int count=0; double reach=0, high=0, from=0; };
struct Crowned { Crown crown; std::uint8_t stuff=0; Mass mass; double kg=0, hours=0, liked=0; };      // hours: of bare hands, brought and put; liked: with it

/// The same in wider cells: whatever there is most of in each, as full as all of them together.
inline Mass coarser(const Mass& m, double size) {
    if (!m.good() || size<=m.cell*1.0001) return m; Mass o; o.seed=m.seed; o.pieces=m.pieces; const double under=std::ceil(-m.z0/size-1e-9)*size; o.make(size,m.x0,m.y0,-under,int(std::ceil(m.nx*m.cell/size)),int(std::ceil(m.ny*m.cell/size)),int(std::ceil((m.nz*m.cell+m.z0+under)/size))); std::vector<float> most(o.cells.size(),0), all(o.cells.size(),0);
    for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) { const auto& q=m.cells[m.at(i,j,k)]; if (!q.stuff && !q.fill) continue; const int x=int((m.x(i)-o.x0)/size), y=int((m.y(j)-o.y0)/size), z=int((m.z(k)-o.z0)/size); if (!o.in(x,y,z)) continue; const auto at=o.at(x,y,z); auto& c=o.cells[at]; if (!q.stuff) { if (!c.stuff) c.fill=std::max(c.fill,q.fill); continue; } all[at]+=q.fill; if (float(q.fill)>most[at]) { most[at]=q.fill; c.stuff=q.stuff; c.laid=std::max(c.laid,q.laid); } }
    const double less=m.cell/size, share=less*less*less; for (std::size_t i=0;i<o.cells.size();++i) if (o.cells[i].stuff) o.cells[i].fill=std::uint8_t(std::clamp(all[i]*share,30.,255.)); return o;
}
namespace detail {
/// A plan seen from above, on the squares of a mass: metres to its rim, below 0 inside. After Felzenszwalb and Huttenlocher (2012).
inline std::vector<float> rim(const std::vector<char>& in, int nx, int ny, double c) {
    const auto far=[&](bool inside) { constexpr double big=1e12; std::vector<double> g(in.size()); for (std::size_t q=0;q<in.size();++q) g[q]=(in[q]!=0)==inside ? big : 0; std::vector<double> f(std::size_t(std::max(nx,ny))), z(f.size()+1); std::vector<int> v(f.size()); const auto line=[&](std::size_t from, std::size_t step, int n) { for (int q=0;q<n;++q) f[std::size_t(q)]=g[from+std::size_t(q)*step]; int k=0; v[0]=0; z[0]=-big; z[1]=big; for (int q=1;q<n;++q) { double s; for (;;) { const int p=v[std::size_t(k)]; s=((f[std::size_t(q)]+double(q)*q)-(f[std::size_t(p)]+double(p)*p))/(2.*(q-p)); if (s>z[std::size_t(k)] || !k) break; --k; } if (s<=z[std::size_t(k)]) { v[std::size_t(k)]=q; z[std::size_t(k+1)]=big; continue; } ++k; v[std::size_t(k)]=q; z[std::size_t(k)]=s; z[std::size_t(k+1)]=big; } k=0; for (int q=0;q<n;++q) { while (z[std::size_t(k+1)]<q) ++k; const int p=v[std::size_t(k)]; g[from+std::size_t(q)*step]=double(q-p)*(q-p)+f[std::size_t(p)]; } }; for (int x=0;x<nx;++x) line(std::size_t(x),std::size_t(nx),ny); for (int y=0;y<ny;++y) line(std::size_t(y)*std::size_t(nx),1,nx); return g; };
    const auto a=far(false), b=far(true); std::vector<float> o(in.size()); for (std::size_t q=0;q<in.size();++q) o[q]=float(in[q] ? (.5-std::sqrt(std::min(b[q],1e10)))*c : (std::sqrt(std::min(a[q],1e10))-.5)*c); return o;
}
}
/// What takes pull: wicker, wood, a living stem, bone. It is made thin, for a cell of it is mostly air.
inline bool airy(Kind k) { return fabric::kPhysics[std::size_t(k)].pull>=3 && !fabric::kPhysics[std::size_t(k)].clear; }
/// Adds it. What it is made round is the outline of the house at the height where it begins, so it follows every bulge; holes and the air before them stay free. Of the stuff that most of the
/// outside is of, or of `stuff` (Kind+1). kg: of what came on.
inline Mass crowned(const Mass& from, const Crown& w, double tallM, double& kg, std::uint8_t stuff=0) {
    using namespace detail; Mass o=from; kg=0; if (!from.good()) return o; const double c=from.cell; const int out=int(std::ceil(w.reach/c))+2, up=int(std::ceil(w.high/c))+2; const int nx=from.nx+2*out, ny=from.ny+2*out, nz=from.nz+up; if (double(nx)*ny*nz>Mass::kMost) return crowned(coarser(from,c*1.12),w,tallM,kg,stuff); Mass m; m.seed=from.seed; m.pieces=from.pieces; m.make(c,from.x0-out*c,from.y0-out*c,from.z0,nx,ny,nz);
    for (int k=0;k<from.nz;++k) for (int j=0;j<from.ny;++j) for (int i=0;i<from.nx;++i) m.cells[m.at(i+out,j+out,k)]=from.cells[from.at(i,j,k)];
    const auto solid=[](const Cell& q) { return q.stuff && q.stuff!=::genesis::world::mass::kWater; }; const auto within=[&](const Cell& q) { return solid(q) ? !(q.stuff<=kKinds && fabric::kPhysics[std::size_t(q.stuff-1)].clear) : !q.stuff && q.fill!=std::uint8_t(Air::Outside); };
    double top=0; std::uint16_t last=0; std::array<double,std::size_t(kKinds)+1> of{}; std::vector<char> shut(m.cells.size(),0); std::vector<float> high(std::size_t(nx*ny),0); const int keep=std::max(1,int(.38*tallM/c)); int ground=0; while (ground<nz && m.z(ground)<=0) ++ground;
    for (int k=ground;k<nz;++k) for (int j=1;j+1<ny;++j) for (int i=1;i+1<nx;++i) { const auto& q=m.cells[m.at(i,j,k)]; if (solid(q)) { top=std::max(top,m.z(k)+.5*c); high[std::size_t(j*nx+i)]=float(m.z(k)+.5*c); last=std::max(last,q.laid); if (q.stuff<=kKinds && within(q) && (!m.get(i+1,j,k).stuff || !m.get(i-1,j,k).stuff || !m.get(i,j+1,k).stuff || !m.get(i,j-1,k).stuff)) of[q.stuff]+=1; }
        // Where a room meets the open there is a hole; panes are holes too.
        const bool pane=solid(q) && !within(q); if (((i+j+k)&1) || (!pane && (q.stuff || !q.fill))) continue; bool open=pane; for (int d=0;d<5 && !open;++d) { const auto e=m.get(i+(d==0)-(d==1),j+(d==2)-(d==3),k+(d==4)); open=!e.stuff && !e.fill; } if (!open) continue; for (int e=-keep;e<=keep;++e) for (int b=-keep;b<=keep;++b) for (int a=-keep;a<=keep;++a) if (a*a+b*b+e*e<=keep*keep && m.in(i+a,j+b,k+e)) shut[m.at(i+a,j+b,k+e)]=1; }
    if (top<=0) return o; if (!stuff) stuff=std::uint8_t(std::max_element(of.begin()+1,of.end())-of.begin());
    const auto plan=[&](double z) { const int k=std::clamp(int((z-m.z0)/c),ground,nz-1); std::vector<char> in(std::size_t(nx*ny),0); for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) { const auto& q=m.cells[m.at(i,j,k)]; in[std::size_t(j*nx+i)]=q.stuff || q.fill; } std::vector<int> todo; std::vector<char> outer(in.size(),0); const auto go=[&](int i, int j) { if (i<0 || j<0 || i>=nx || j>=ny) return; const auto q=std::size_t(j*nx+i); if (outer[q] || in[q]) return; outer[q]=1; todo.push_back(int(q)); }; go(0,0); while (!todo.empty()) { const int q=todo.back(); todo.pop_back(); go(q%nx+1,q/nx); go(q%nx-1,q/nx); go(q%nx,q/nx+1); go(q%nx,q/nx-1); } for (std::size_t q=0;q<in.size();++q) in[q]=!outer[q]; return in; };
    const double begin=w.from*top, thick=std::max(1.3*c,.05*top); auto base=plan(begin); auto far=rim(base,nx,ny,c);
    // Its middle and its long way, for what comes at even steps: round about, or in a row along a long house.
    double cx=0, cy=0, n=0, xx=0, yy=0, xy=0; for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) if (base[std::size_t(j*nx+i)]) { cx+=m.x(i); cy+=m.y(j); n+=1; } if (n<4) return o; cx/=n; cy/=n; for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) if (base[std::size_t(j*nx+i)]) { const double x=m.x(i)-cx, y=m.y(j)-cy; xx+=x*x/n; yy+=y*y/n; xy+=x*y/n; } const double half=.5*dmath::atan2(2*xy,xx-yy), ux=dmath::cos(half), uy=dmath::sin(half), mean=.5*(xx+yy), diff=std::sqrt(.25*(xx-yy)*(xx-yy)+xy*xy), longM=2*std::sqrt(mean+diff), wideM=2*std::sqrt(std::max(mean-diff,c*c)); const bool row=longM>1.7*wideM && w.count>2;
    struct Foot { double x, y, nx, ny; }; std::vector<Foot> feet; if (w.way==Crown::Horns) for (int h=0;h<w.count;++h) { const double a=2*kPi*(h+.5)/w.count, u=ux*dmath::cos(a)-uy*dmath::sin(a), v=uy*dmath::cos(a)+ux*dmath::sin(a); double r=0; for (double t=0;t<(nx+ny)*c;t+=.5*c) { const int i=int((cx+u*t-m.x0)/c), j=int((cy+v*t-m.y0)/c); if (i<0 || j<0 || i>=nx || j>=ny) break; if (base[std::size_t(j*nx+i)]) r=t; } feet.push_back({cx+u*(r-thick),cy+v*(r-thick),u,v}); }
    const double share=airy(Kind(stuff-1)) ? .4 : 1;      // clay and stone are laid full
    const auto put=[&](int i, int j, int k, double full) { const auto at=m.at(i,j,k); auto& q=m.cells[at]; if (q.stuff || q.fill || shut[at] || full<=.08) return; full=std::min(1.,full)*share; q={stuff,std::uint8_t(std::clamp(full*255,20.,255.)),std::uint16_t(std::min(65535,last+1+k-ground))}; kg+=full*c*c*c*fabric::kPhysics[std::size_t(stuff-1)].dense; };
    std::vector<float> here; int hereAt=-1; for (int k=ground;k<nz;++k) { const double z=m.z(k); if (z<begin-c) continue; const double at=std::clamp((z-begin)/std::max(top-begin,.1),0.,1.), go=std::max(0.,(z-begin)/std::max(top+w.high-begin,.1));
        if (w.way==Crown::Ribs) { here=rim(plan(std::min(z,top-c)),nx,ny,c); } else if (w.way==Crown::Rings) { const int l=int(at*w.count); if (l!=hereAt && l<w.count) { hereAt=l; here=rim(plan(begin+(l+.6)/w.count*(top-begin)),nx,ny,c); } }
        for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) { const auto q=std::size_t(j*nx+i); const double x=m.x(i)-cx, y=m.y(j)-cy, u=x*ux+y*uy, v=y*ux-x*uy, r=std::sqrt(x*x+y*y); const double round=w.count<1 ? 0 : row ? u/(2*longM)*w.count*.5+.25*w.count : dmath::atan2(v,u)/(2*kPi)*w.count; double full=0; switch (w.way) {
            case Crown::Ribs: { const double off=row ? std::fabs(taste::detail::wrap(round)-.5)/w.count*4*longM : std::fabs(taste::detail::wrap(round)-.5)/w.count*2*kPi*r, swell=dmath::sin(kPi*(.12+.80*at)), side=w.reach*swell-double(here[q]), over=double(high[q])>0 ? double(high[q])+w.high*(.35+.65*double(high[q])/top)-z : -1e9, body=z<=top ? std::max(side,over) : over; full=std::min(body,.5*thick-off)/c+.5; break; }
            case Crown::Funnel: { const double wave=w.count>0 ? .5+.5*dmath::cos(2*kPi*(taste::detail::wrap(round)-.5)) : 1, ends=top+w.high-z-(top+w.high-begin)*.5*(1-wave), off=std::fabs(double(far[q])-w.reach*go*go+.5*thick); full=std::min(std::max(.8*c,(1.1-.6*go)*.5*thick)-off,ends)/c+.5; if (z<top+.15 && std::fabs(taste::detail::wrap(dmath::atan2(v,u)/(2*kPi)*6+.25)-.5)/6*2*kPi*r<std::max(.75*c,.12)) full=0; break; }      // six slits let the rain off the roof
            case Crown::Rings: { if (z>top || hereAt<0) break; const double level=begin+(hereAt+.6)/w.count*(top-begin); if (level<1.15*tallM) break; const double out_=w.reach*(1-.12*hereAt), d=double(here[q]), t=std::max(.8*c,thick*(.9-.6*std::clamp(d/out_,0.,1.))); if (d>-2*c) full=std::min(out_-d,t-std::fabs(z-level+.25*d))/c+.5; break; }
            case Crown::Horns: { if (go>=1) break; for (const auto& f:feet) { const double lean=w.reach*dmath::sin(kPi*.8*go), X=m.x(i)-f.x-f.nx*lean, Y=m.y(j)-f.y-f.ny*lean; full=std::max(full,(1.6*thick*dmath::pow(1-go,.8)+.3*c-std::sqrt(X*X+Y*Y))/c+.5); } break; } }
            if (full>0) put(i,j,k,full); } }
    // What hangs on nothing falls: only what touches the house stays.
    { std::vector<char> held(m.cells.size(),0); std::vector<std::size_t> todo; for (std::size_t q=0;q<m.cells.size();++q) if (solid(m.cells[q]) && m.cells[q].laid<=last) { held[q]=1; todo.push_back(q); } while (!todo.empty()) { const std::size_t q=todo.back(); todo.pop_back(); const int i=int(q%std::size_t(nx)), j=int(q/std::size_t(nx)%std::size_t(ny)), k=int(q/std::size_t(nx)/std::size_t(ny)); for (int d=0;d<6;++d) { const int x=i+(d==0)-(d==1), y=j+(d==2)-(d==3), z=k+(d==4)-(d==5); if (!m.in(x,y,z)) continue; const auto p=m.at(x,y,z); if (!held[p] && solid(m.cells[p])) { held[p]=1; todo.push_back(p); } } } for (std::size_t q=0;q<m.cells.size();++q) if (!held[q] && solid(m.cells[q])) { kg-=m.cells[q].fill/255.*c*c*c*fabric::kPhysics[std::size_t(m.cells[q].stuff-1)].dense; m.cells[q]={}; } }
    return m;
}
/// Those crowns that are worth their work, at most `most`: the best of each way and stuff first, so that there is another if one falls; none: the house is left as it is. use: hours a year the house is worth; k: gives(); hand: how many times faster they work than with bare hands; lasts: years it stands. with: other stuffs they may be of besides that of the house; what is light and takes pull stands where clay falls. Whether it stands, whoever calls has to ask.
inline std::vector<Crowned> crowns(const Taste& t, const Mass& m, double tallM, double use, double k, double hand=1, double lasts=30, std::size_t most=4, const std::vector<Kind>& with={}) {
    std::vector<Crowned> all; const auto bare=face(m); if (!bare.any || t.folk.weight<=0 || k<=0 || use<=0) return all; const double T=std::max(tallM,.3), H=bare.highM, W=bare.wideM; std::vector<Crown> tries; const auto& s=t.style; const int many=2+int(std::floor(double(s.trait[taste::Repeat])*9.99));
    for (double r:{.12,.28}) { for (int n:{2,many,many+4}) tries.push_back({Crown::Ribs,n,r*.6*W,r*H,.05}); for (int n:{0,many}) for (double f:{.35,.65}) tries.push_back({Crown::Funnel,n,r*1.6*W,r*1.6*H,f}); for (int n:{1,2,3,5}) tries.push_back({Crown::Rings,n,r*1.2*W,r*H,.2}); for (int n:{2,many}) tries.push_back({Crown::Horns,n,r*.8*W,r*3*H,.45}); }
    // They are weighed in wide cells; only those that are taken are made in the cells of the house.
    const Mass rough=coarser(m,std::max({m.nx,m.ny,m.nz})*m.cell/56); const double was=liked(t,face(rough)); std::vector<std::uint8_t> of{0}; for (Kind q:with) of.push_back(std::uint8_t(int(q)+1)); for (const auto& w:tries) for (auto stuff:of) { Crowned o; o.crown=w; o.stuff=stuff; o.mass=crowned(rough,w,T,o.kg,stuff); if (o.kg<=0) continue; if (!stuff) for (std::size_t q=o.mass.cells.size();q-->0 && !stuff;) stuff=o.mass.cells[q].stuff; const auto& ph=fabric::kPhysics[std::size_t(std::clamp(int(stuff)-1,0,kKinds-1))]; o.hours=o.kg*(ph.hours+.004+.0004*H)*1.5; o.liked=liked(t,face(o.mass)); if (use*k*(o.liked-was)>o.hours/std::max(hand,.1)/std::max(lasts,1.)) all.push_back(std::move(o)); }
    const auto net=[&](const Crowned& o) { return use*k*o.liked-o.hours/std::max(hand,.1)/std::max(lasts,1.); }; std::stable_sort(all.begin(),all.end(),[&](const Crowned& a, const Crowned& b) { return net(a)>net(b); }); { int had=0; std::stable_partition(all.begin(),all.end(),[&](const Crowned& a) { const int bit=a.crown.way+4*(a.stuff!=0); const bool first=!(had>>bit&1); had|=1<<bit; return first; }); } if (all.size()>most) all.resize(most); for (auto& o:all) o.mass=crowned(m,o.crown,T,o.kg,o.stuff); return all;
}
} // namespace aiverse::genesis::liking
