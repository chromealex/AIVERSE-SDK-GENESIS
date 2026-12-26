#pragma once
// A house somebody found is tried again otherwise: drawn out in some height, wider or narrower there, turned, leaned, flattened, set beside itself, laid thicker or of another stuff. That is all
// anyone can do to a body in space without knowing what it is for; no form is named. What comes of it is weighed like every other house (Ways.h), and only what is worth more goes on.
#include "Ways.h"

namespace aiverse::genesis::ways {
namespace detail {
struct Dice { std::uint64_t s; double roll() { s+=0x9e3779b97f4a7c15ull; auto z=s; z=(z^z>>30)*0xbf58476d1ce4e5b9ull; z=(z^z>>27)*0x94d049bb133111ebull; return double((z^z>>31)>>11)*0x1p-53; } double in(double a, double b) { return a+(b-a)*roll(); } int pick(int n) { return std::min(n-1,int(roll()*n)); } };
/// One way to bend space about a house. at, wide: the height it is about and how far it reaches up and down, metres; most is told by k.
struct Turn { enum What : std::uint8_t { Draw, Swell, Twist, Lean, Flat, Beside, Thick, Stuff, count } what=Draw; double at=0, wide=1, k=1, x=0, y=0, up=0; int from=0, to=0; };
struct Box { double x0, x1, y0, y1, z0, z1; };

/// Where a box comes to lie by one turn. Everything goes on about the upright line through the middle of the house as it was found.
inline Box after(Box b, const Turn& t) {
    const double r=std::max({-b.x0,b.x1,-b.y0,b.y1}); switch (t.what) { case Turn::Draw: b.z1=b.z1>t.at ? std::max(b.z1,t.at)+std::min(t.wide,b.z1-t.at)*(t.k-1) : b.z1; break;
        case Turn::Swell: { double s=1; for (int i=0;i<=32;++i) { const double z=b.z0+(b.z1-b.z0)*i/32., u=(z-t.at)/t.wide; s=std::max(i ? s : 0.,dmath::exp(std::log(t.k)*dmath::exp(-u*u))); } b.x0*=s; b.x1*=s; b.y0*=s; b.y1*=s; break; } case Turn::Twist: b.x0=b.y0=-r*1.42; b.x1=b.y1=r*1.42; break;
        case Turn::Lean: { const double far=t.k*std::max(0.,b.z1-t.at); b.x0+=std::min(0.,t.x*far); b.x1+=std::max(0.,t.x*far); b.y0+=std::min(0.,t.y*far); b.y1+=std::max(0.,t.y*far); break; } case Turn::Flat: b.x0*=t.k; b.x1*=t.k; b.y0/=t.k; b.y1/=t.k; break;
        case Turn::Beside: b.x0+=std::min(0.,t.x); b.x1+=std::max(0.,t.x); b.y0+=std::min(0.,t.y); b.y1+=std::max(0.,t.y); b.z1+=t.up; break; default: break; } return b;
}
/// What lies at a place once all turns up to `n` are done: gone back through them to the house as it was found, once, so that nothing wears away by being drawn again and again.
inline ::genesis::world::mass::Cell lies(const Mass& m, double cx, double cy, const std::vector<Turn>& all, int n, double x, double y, double z) {
    while (n>0) { const auto& t=all[std::size_t(--n)]; switch (t.what) { case Turn::Draw: if (z>t.at) z=z<t.at+t.wide*t.k ? t.at+(z-t.at)/t.k : z-t.wide*(t.k-1); break; case Turn::Swell: { const double u=(z-t.at)/t.wide, s=dmath::exp(-std::log(t.k)*dmath::exp(-u*u)); x*=s; y*=s; break; }
        case Turn::Twist: if (z>t.at) { const double a=t.k*(z-t.at), co=dmath::cos(a), si=dmath::sin(a), u=x*co+y*si; y=y*co-x*si; x=u; } break; case Turn::Lean: if (z>t.at) { x-=t.x*t.k*(z-t.at); y-=t.y*t.k*(z-t.at); } break; case Turn::Flat: x/=t.k; y*=t.k; break;
        case Turn::Beside: { const auto e=lies(m,cx,cy,all,n,x,y,z), w=lies(m,cx,cy,all,n,x-t.x,y-t.y,z-t.up); if (!e.stuff && e.fill && z>=t.up) return e; if (!w.stuff && w.fill) return w; if (!e.stuff && e.fill) return e; return e.stuff && (!w.stuff || e.fill>=w.fill) ? e : w; }      // what is hollow in one stays hollow in both, or no way would lead over
        case Turn::Thick: case Turn::Stuff: { auto e=lies(m,cx,cy,all,n,x,y,z); if (e.stuff && e.stuff!=::genesis::world::mass::kWater) { if (t.what==Turn::Thick) e.fill=std::uint8_t(std::clamp(e.fill*t.k,2.,255.)); else if (e.stuff==t.from) e.stuff=std::uint8_t(t.to); } return e; } default: break; } }
    return m.get(int(std::floor((cx+x-m.x0)/m.cell)),int(std::floor((cy+y-m.y0)/m.cell)),int(std::floor((z-m.z0)/m.cell)));
}
/// The matter of a house after its turns. A cell is asked in eight places, so that what is thinner than a cell stays whole and only fills less of it. What no longer hangs together with what stands on the ground is gone.
inline Mass turned(const Mass& m, const std::vector<Turn>& all) {
    const double X=m.nx*m.cell, Y=m.ny*m.cell, cx=m.x0+X/2, cy=m.y0+Y/2; Box b{-X/2,X/2,-Y/2,Y/2,m.z0,m.z0+m.nz*m.cell}; for (const auto& t:all) b=after(b,t); double c=m.cell; const auto cells=[&](double a, double e) { return std::max(1,int(std::ceil((e-a)/c-1e-6))); };
    if (b.x1-b.x0>400 || b.y1-b.y0>400 || b.z1-b.z0>400) return {}; while (double(cells(b.x0,b.x1))*cells(b.y0,b.y1)*cells(b.z0,b.z1)>Mass::kMost*.7) c*=1.06; if (c>m.cell*2) return {};
    Mass o; o.seed=m.seed; o.pieces=m.pieces; for (const auto& t:all) if (t.what==Turn::Stuff) std::erase_if(o.pieces,[&](const auto& p) { return p.stuff==t.from; }); o.make(c,cx+b.x0,cy+b.y0,b.z0,cells(b.x0,b.x1),cells(b.y0,b.y1),cells(b.z0,b.z1)); const int n=int(all.size());
    for (int k=0;k<o.nz;++k) for (int j=0;j<o.ny;++j) for (int i=0;i<o.nx;++i) { std::array<int,8> who{}, much{}; int kinds=0, full=0; std::array<int,6> air{}; for (int q=0;q<8;++q) { const auto e=lies(m,cx,cy,all,n,o.x(i)-cx+((q&1)-.5)*c/2,o.y(j)-cy+((q>>1&1)-.5)*c/2,o.z(k)+((q>>2)-.5)*c/2); if (!e.stuff) { ++air[std::min<std::size_t>(e.fill,5)]; continue; } int w=0; while (w<kinds && who[std::size_t(w)]!=e.stuff) ++w; if (w==kinds) who[std::size_t(kinds++)]=e.stuff; much[std::size_t(w)]+=e.fill; full+=e.fill; }
        auto& e=o.cells[o.at(i,j,k)]; if (full>=16) { int w=0; for (int q=1;q<kinds;++q) if (much[std::size_t(q)]>much[std::size_t(w)]) w=q; e.stuff=std::uint8_t(who[std::size_t(w)]); e.fill=std::uint8_t(full/8); } else { int w=0; for (int q=1;q<6;++q) if (air[std::size_t(q)]>air[std::size_t(w)] || (!w && air[std::size_t(q)]>=4)) w=q; e.fill=std::uint8_t(w); } }
    std::vector<std::uint8_t> held(o.cells.size(),0); std::vector<std::array<int,3>> row; const auto hold=[&](int i, int j, int k) { if (!o.in(i,j,k)) return; const auto at=o.at(i,j,k); if (o.cells[at].stuff && !held[at]) { held[at]=1; row.push_back({i,j,k}); } }; for (int k=0;k<o.nz && o.z0+k*c<c*.99;++k) for (int j=0;j<o.ny;++j) for (int i=0;i<o.nx;++i) hold(i,j,k);
    for (std::size_t q=0;q<row.size();++q) { const auto [i,j,k]=row[q]; hold(i+1,j,k); hold(i-1,j,k); hold(i,j+1,k); hold(i,j-1,k); hold(i,j,k+1); hold(i,j,k-1); } for (std::size_t i=0;i<held.size();++i) if (o.cells[i].stuff && !held[i]) o.cells[i]={}; return o;
}
/// Some turn or other, for a house so high and so wide.
inline Turn some(Dice& d, const Mass& m, double tall, const std::vector<int>& kinds) {
    Turn t; const double top=std::max(tall,m.z0+m.nz*m.cell); double sum=0; static constexpr double often[]{4,6,.7,.8,1,1.6,1,1.4}; for (double q:often) sum+=q; double r=d.roll()*sum; int w=0; while (w+1<int(Turn::count) && (r-=often[w])>0) ++w; t.what=Turn::What(w); t.at=d.in(0,top); t.wide=tall*dmath::exp(d.in(-1.2,1.)); const double a=d.in(0,2*shelter::kPi);
    switch (t.what) { case Turn::Draw: t.k=dmath::exp(d.in(-1.,1.8)); t.wide=std::min(t.wide,std::max(.3*tall,top-t.at)); break; case Turn::Swell: t.k=dmath::exp(d.in(-1.3,1.)); break; case Turn::Twist: t.k=d.in(-.5,.5)/tall; break; case Turn::Lean: t.k=d.in(.05,.5); t.x=dmath::cos(a); t.y=dmath::sin(a); break; case Turn::Flat: t.k=dmath::exp(d.in(-.6,.6)); break;
        case Turn::Beside: { const double far=d.in(.25,.95)*std::min(m.nx,m.ny)*m.cell; t.x=far*dmath::cos(a); t.y=far*dmath::sin(a); t.up=d.roll()<.5 ? 0 : d.in(.3,1.)*std::min(top,4*tall); if (d.roll()<.25) t.x=t.y=0, t.up=std::max(t.up,tall); break; }
        case Turn::Thick: t.k=dmath::exp(d.in(-1.,.8)); break; default: { std::array<int,256> had{}; for (const auto& c:m.cells) if (c.stuff && c.stuff!=::genesis::world::mass::kWater) ++had[c.stuff]; std::vector<int> in; for (int k=1;k<255;++k) if (had[std::size_t(k)]) in.push_back(k); if (in.empty() || kinds.empty()) break; t.from=in[std::size_t(d.pick(int(in.size())))]; t.to=kinds[std::size_t(d.pick(int(kinds.size())))]; } } return t;
}
}

/// Every one of `from` goes its own way for so many trials: a turn more, one less, or one a little otherwise; what is worth more takes its place. `worth` as weigh() orders by it, with the taste of the people in it.
/// The way goes on being told as it was found, with a plus: somebody else began.
inline std::vector<Built> reshape(const Site& site, const std::vector<Built>& from, std::uint64_t seed, int trials, const Taste& taste={}, double keen=0, int hands=1) {
    using detail::Turn; std::vector<Built> o(from.size()); std::vector<int> kinds; { std::array<bool,256> had{}; for (const auto& m:site.have) if (!m.from && !m.own && m.tight && !m.moves && !had[std::size_t(int(m.kind)+1)]) { had[std::size_t(int(m.kind)+1)]=true; kinds.push_back(int(m.kind)+1); } }
    detail::share(int(from.size()),hands,[&](int n) { const auto N=std::size_t(n); detail::Dice d{seed*0x9e3779b97f4a7c15ull+N*0xd1b54a32d192ed03ull+1}; const double tall=site.body.heightM; const auto worth=[&](const Built& b, double atleast) { const double like=taste ? keen*std::clamp(taste(b.mass),-1.,1.) : 0; auto w=trial(site,b,atleast<=0 ? atleast : atleast/(1+like)); return !w.stands ? -1e30 : w.worth+std::fabs(w.worth)*like; };
        const Mass& found=from[N].mass; struct One { std::vector<Turn> turns; Mass mass; double worth=0; }; One best{{},found,worth(from[N],-1e300)}; if (best.worth<=-1e29) return; One now=best; Built b{from[N].way+"+",{},from[N].more};
        for (int k=0;k<trials;++k) { One next; next.turns=now.turns; auto& t=next.turns; int two=0; const int steps=1+(d.roll()<.4); for (int q=0;q<steps;++q) { const double r=d.roll(); if (t.empty() || (r<.5 && t.size()<9)) t.insert(d.roll()<.7 ? t.end() : t.begin()+d.pick(int(t.size())+1),detail::some(d,now.mass,tall,kinds)); else if (r<.62) t.erase(t.begin()+d.pick(int(t.size()))); else { auto& e=t[std::size_t(d.pick(int(t.size())))]; e.at=std::max(0.,e.at+tall*d.in(-.5,.5)); e.wide*=dmath::exp(d.in(-.4,.4)); if (e.k>0 && e.what!=Turn::Twist) e.k*=dmath::exp(d.in(-.35,.35)); e.x*=d.in(.75,1.25); e.y*=d.in(.75,1.25); e.up*=d.in(.75,1.25); } }
            for (const auto& e:t) two+=e.what==Turn::Beside; if (two>3) continue; next.mass=detail::turned(found,t); if (!next.mass.good()) continue;
            // Early on something a little worse is followed too, or nothing that needs two changes would ever be found.
            const double may=.06*(1-double(k)/trials)*std::fabs(best.worth), floor=now.worth-may*d.roll(); b.mass=std::move(next.mass); next.worth=worth(b,floor); next.mass=std::move(b.mass); if (next.worth>best.worth) best=next; if (next.worth>floor) now=std::move(next); if (k%40==39 && now.worth<best.worth) now=best; }
        if (!best.turns.empty()) o[N]={from[N].way+"+",std::move(best.mass),from[N].more}; });
    std::erase_if(o,[](const Built& b) { return !b.mass.good(); }); return o;
}
/// What costs and gives nothing is left out: of what stands over the ground a block is taken away, a half of it, a quarter, down to `least` metres, and stays away where the house is worth no less without it. What they only like stays, for that is worth something too.
/// Only of what no room is under or beside: the sums do not know all that a hole in a wall or a cover lets in, and would make a ruin of a house in a warm land.
inline Built pared(const Site& site, const Built& from, const Taste& taste={}, double keen=0, double least=0) {
    const auto worth=[&](const Mass& m, double atleast) { const double like=taste ? keen*std::clamp(taste(m),-1.,1.) : 0; auto w=trial(site,{from.way,m,from.more},atleast<=0 ? atleast : atleast/(1+like)); return !w.stands ? -1e30 : w.worth+std::fabs(w.worth)*like; };
    Built o=from; auto& m=o.mass; if (least<=0) least=.4*site.body.heightM; double now=worth(m,-1e300); if (now<=0) return o; struct Part { int a[3], b[3]; }; const int up=std::clamp(int(std::ceil(-m.z0/m.cell-.05)),0,m.nz);
    std::vector<std::uint8_t> kept(m.cells.size(),0); const int by=std::max(1,int(least/m.cell)), free=std::max(1,int(.5*site.body.heightM/m.cell)); for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) { int first=-1, run=0; for (int k=up;k<m.nz;++k) { if (!m.get(i,j,k).stuff) { ++run; continue; } if (run>=free) { first=k-run; break; } run=0; } if (first<0) continue; for (int y=std::max(0,j-by);y<=std::min(m.ny-1,j+by);++y) for (int x=std::max(0,i-by);x<=std::min(m.nx-1,i+by);++x) for (int k=up;k<m.nz;++k) kept[m.at(x,y,k)]=1; }
    std::vector<Part> row{{{0,0,up},{m.nx,m.ny,m.nz}}}; for (std::size_t q=0;q<row.size();++q) {
        // Only as large as what is in it.
        Part in{{m.nx,m.ny,m.nz},{0,0,0}}; const auto each=[&](const Part& r, const auto& f) { for (int k=r.a[2];k<r.b[2];++k) for (int j=r.a[1];j<r.b[1];++j) for (int i=r.a[0];i<r.b[0];++i) f(i,j,k); }; each(row[q],[&](int i, int j, int k) { if (!m.get(i,j,k).stuff || kept[m.at(i,j,k)]) return; const int at[3]{i,j,k}; for (int d=0;d<3;++d) { in.a[d]=std::min(in.a[d],at[d]); in.b[d]=std::max(in.b[d],at[d]+1); } }); if (in.a[0]>=in.b[0]) continue;
        auto less=m; each(in,[&](int i, int j, int k) { if (!kept[less.at(i,j,k)]) less.cells[less.at(i,j,k)]={}; }); if (const double w=worth(less,now);w>=now) { m=std::move(less); now=w; continue; }
        int d=0; for (int k=1;k<3;++k) if (in.b[k]-in.a[k]>in.b[d]-in.a[d]) d=k; if ((in.b[d]-in.a[d])*m.cell<least*2) continue; auto low=in, high=in; low.b[d]=high.a[d]=(in.a[d]+in.b[d])/2; row.push_back(high); row.push_back(low);
    }
    return o;
}
/// The same house in cells of c metres: as much of what there was most of, thinner where it fills a cell in part; what was said of its air (Ways.h, Air) is kept.
inline Mass coarser(const Mass& m, double c) {
    Mass o; if (c<=m.cell || !m.good()) return m; const int up=int(std::ceil(-m.z0/c-1e-6)), nx=int(std::ceil(m.nx*m.cell/c)), ny=int(std::ceil(m.ny*m.cell/c)), nz=up+int(std::ceil((m.z0+m.nz*m.cell)/c-1e-6)), k=std::clamp(int(std::ceil(1.5*c/m.cell)),2,6); o.make(c,m.x0,m.y0,-up*c,nx,ny,nz); o.seed=m.seed; o.pieces=m.pieces;      // the ground stays between two cells
    for (int z=0;z<nz;++z) for (int y=0;y<ny;++y) for (int x=0;x<nx;++x) { std::array<int,256> of{}, air{}; double fill=0; ::genesis::world::mass::Cell most{}; for (int n=0;n<k*k*k;++n) { const auto e=m.get(int(std::floor((x+(n%k+.5)/k)*c/m.cell)),int(std::floor((y+(n/k%k+.5)/k)*c/m.cell)),int(std::floor((o.z0+(z+(n/k/k+.5)/k)*c-m.z0)/m.cell))); if (!e.stuff) { ++air[e.fill]; continue; } fill+=e.fill; if (++of[e.stuff]>of[most.stuff] || !most.stuff) most=e; } if (!most.stuff) { o.cells[o.at(x,y,z)].fill=std::uint8_t(std::max_element(air.begin(),air.end())-air.begin()); continue; } most.fill=std::uint8_t(std::clamp(fill/(k*k*k),0.,255.)); if (most.fill>5) o.cells[o.at(x,y,z)]=most; }
    return o;
}
/// A house for many out of houses for few: `copies` of one side by side in rows, near enough that they share walls or closer, where a wall falls away and two rooms become one. Each place belongs to the copy whose middle is nearest.
/// wide, deep: how far the middles lie apart, as a share of what one of them takes up; turned: every second one is its neighbour's mirror image.
inline Mass joined(const Mass& m, int copies, int row, double wide, double deep, bool turned) {
    int x0=m.nx, x1=0, y0=m.ny, y1=0, z1=0; for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) if (m.get(i,j,k).stuff) { x0=std::min(x0,i); x1=std::max(x1,i+1); y0=std::min(y0,j); y1=std::max(y1,j+1); z1=std::max(z1,k+1); } Mass o; if (x0>=x1 || copies<1) return o;
    row=std::clamp(row,1,copies); const int lines=(copies+row-1)/row, dx=std::max(1,int((x1-x0)*wide+.5)), dy=std::max(1,int((y1-y0)*deep+.5)), rim=2, nx=(row-1)*dx+(x1-x0)+2*rim, ny=(lines-1)*dy+(y1-y0)+2*rim, nz=std::min(m.nz,z1+2); if (double(nx)*ny*nz>Mass::kMost) return o;
    o.make(m.cell,-nx*m.cell/2,-ny*m.cell/2,m.z0,nx,ny,nz); o.seed=m.seed; o.pieces=m.pieces; const double hx=(x1-x0)*.5, hy=(y1-y0)*.5;
    for (int j=0;j<ny;++j) for (int i=0;i<nx;++i) { const int a=std::clamp(int(std::floor((i-rim-hx+.5)/dx+.5)),0,row-1), b=std::clamp(int(std::floor((j-rim-hy+.5)/dy+.5)),0,lines-1); if (b*row+a>=copies) continue; int u=i-rim-a*dx, v=j-rim-b*dy; if (u<0 || v<0 || u>=x1-x0 || v>=y1-y0) continue; if (turned && a%2) u=x1-x0-1-u; if (turned && b%2) v=y1-y0-1-v; for (int k=0;k<nz;++k) o.cells[o.at(i,j,k)]=m.get(x0+u,y0+v,k); }
    return o;
}
/// The best of `tries` ways to join each of `from`, houses for `heads`, into one for all who live at the site.
inline std::vector<Built> gathered(const Site& site, const std::vector<Built>& from, int heads, std::uint64_t seed, int tries, const Taste& taste={}, double keen=0, int hands=1) {
    std::vector<Built> o(from.size()); const int copies=(site.people+heads-1)/std::max(heads,1); const auto small=[&](const Mass& m) { int x0=m.nx, x1=0, y0=m.ny, y1=0, z1=0; for (int k=0;k<m.nz;++k) for (int j=0;j<m.ny;++j) for (int i=0;i<m.nx;++i) if (m.get(i,j,k).stuff) { x0=std::min(x0,i); x1=std::max(x1,i+1); y0=std::min(y0,j); y1=std::max(y1,j+1); z1=std::max(z1,k+1); } const double all=1.25*copies*std::max(0,x1-x0)*double(std::max(0,y1-y0))*(z1+2); return coarser(m,std::max(m.cell,m.cell*std::cbrt(all/Mass::kMost))); };
    detail::share(int(from.size()),hands,[&](int n) { const auto N=std::size_t(n); detail::Dice d{seed*0x9e3779b97f4a7c15ull+N*0xd1b54a32d192ed03ull+7}; double best=-1e29; const Mass one=small(from[N].mass); for (int t=0;t<tries;++t) { const int row=std::clamp(int(std::sqrt(double(copies))*dmath::exp(d.in(-1,1))+.5),1,copies); const double wide=d.in(.72,1.02), deep=d.in(.72,1.02); const bool turn=d.roll()<.6; Built b{from[N].way+"&",joined(one,copies,row,wide,deep,turn),from[N].more}; if (!b.mass.good()) continue;
        const double like=taste ? keen*std::clamp(taste(b.mass),-1.,1.) : 0; const auto w=trial(site,b,best<=0 ? best : best/(1+like)); const double worth=w.worth+std::fabs(w.worth)*like; if (w.stands && worth>best) { best=worth; o[N]=std::move(b); } } });
    std::erase_if(o,[](const Built& b) { return !b.mass.good(); }); return o;
}
} // namespace aiverse::genesis::ways
