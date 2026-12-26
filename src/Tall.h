#pragma once
// GENESIS, what is high or wide. Cells.h thinks of a house cell by cell, a fifth of a body each; past some tens of metres that is too many. Here a cell is a few metres and holds
// shares: how much of it is lived in and how much of it is matter that bears. Nothing knows a storey, a column, a tower, a hall or a bridge.
//
//   tall::Site s; s.have=...; s.landHours=tall::land(people,walkMps,rideMps,hour);  const auto m=tall::grow(s,seed);       // some minutes, so it is done ahead
//   m.use, m.stuff, m.fill       what is lived in, which stuff bears there, how much of the cell it fills;   m.sum      why
//
// How it is found. All that is lived in weighs, and wind and shaking push it. An elastic body of the cells says what every cell bears; each is given as much matter as that takes and
// no more, of the stuff that does it for the least work, pressed or pulled. Where the body gives way most, a further kilogram costs most: shifts under load are the price of a load in
// that place (Michell). So the worth of living in one more cell is known without trying it: the floor and its light, less the climb, the shell, the land and the load. The best cells
// are taken, the worst are left, again and again, in smaller and smaller steps.
//
// Rough: cells of metres, no joints, no sway that makes people sick, no fire; what floors, shells and shafts weigh and cost are estimates. No engine, no files.
#include "Cells.h"
#include "Elastic.h"

namespace aiverse::genesis::tall {
namespace detail {
/// Brick of eight nodes, side 1, stiffness 1: forces from shifts, and stress in its middle and in the middles of its six sides from shifts.
struct Brick { double k[24][24]{}, s[7][6][24]{}; float f[24][24]{};
    Brick() { constexpr double nu=.2, a=1/((1+nu)*(1-2*nu)); double D[6][6]{}; for (int i=0;i<3;++i) for (int j=0;j<3;++j) D[i][j]=a*(i==j ? 1-nu : nu); for (int i=3;i<6;++i) D[i][i]=a*(1-2*nu)/2;
        const auto strain=[&](double x, double y, double z, double (&B)[6][24]) { std::memset(B,0,sizeof B); for (int n=0;n<8;++n) { const double q[3]{n&1 ? x : 1-x,n&2 ? y : 1-y,n&4 ? z : 1-z}, d[3]{(n&1 ? 1. : -1.)*q[1]*q[2],(n&2 ? 1. : -1.)*q[0]*q[2],(n&4 ? 1. : -1.)*q[0]*q[1]}; const int k=3*n; B[0][k]=d[0]; B[1][k+1]=d[1]; B[2][k+2]=d[2]; B[3][k]=d[1]; B[3][k+1]=d[0]; B[4][k+1]=d[2]; B[4][k+2]=d[1]; B[5][k]=d[2]; B[5][k+2]=d[0]; } };
        double B[6][24]; const double g[2]{.5-.28867513459481287,.5+.28867513459481287}; for (int i=0;i<8;++i) { strain(g[i&1],g[i>>1&1],g[i>>2],B); for (int r=0;r<24;++r) for (int c=0;c<24;++c) for (int p=0;p<6;++p) for (int q=0;q<6;++q) k[r][c]+=B[p][r]*D[p][q]*B[q][c]/8; }
        const double at[7][3]{{.5,.5,.5},{0,.5,.5},{1,.5,.5},{.5,0,.5},{.5,1,.5},{.5,.5,0},{.5,.5,1}}; for (int i=0;i<7;++i) { strain(at[i][0],at[i][1],at[i][2],B); for (int p=0;p<6;++p) for (int c=0;c<24;++c) for (int q=0;q<6;++q) s[i][p][c]+=D[p][q]*B[q][c]; }
        for (int r=0;r<24;++r) for (int c=0;c<24;++c) f[r][c]=float(k[r][c]); } };
inline const Brick& brick() { static const Brick b; return b; }
} // namespace detail
using fabric::Kind;
/// A stuff that bears: Pa, kg/m3, GPa, hours of work for a kilogram in place, metres of the thinnest piece worth making.
struct Stuff { Kind kind=Kind::Timber; double press=5e6, pull=5e6, dense=500, stiff=10, hours=1, least=.01; };
/// As Fabric.h has it; mjHours: hours of work that a megajoule costs them.
inline Stuff stuff(Kind k, double mjHours) { const auto& p=fabric::kPhysics[std::size_t(k)]; return {k,p.press*1e6,p.pull*1e6,p.dense,p.stiff,2*p.hours+p.making*mjHours,p.least}; }
struct Site {
    double c=4; int wide=20, deep=20, high=40;           // metres of a cell; cells along x, along y, up
    double tallM=1.7, kg=66, gravity=9.81, airDense=1.22, stormMps=35, quake=.05; double groundPa=4e5;      // a body; the storm at 10 m; what the ground bears
    std::vector<Stuff> have; Stuff cover;                 // what bears; what a floor and a shell are made of
    double hour=1;                                        // hours of life one hour of work takes from them, 1: as it is
    double floorHours=0, dark=.05;                        // what a m2 of good floor saves a year, 0: what it costs at the edge of the town, and the way there; what it is worth without daylight
    double fit=20;                                        // hours for a m2 besides all that: doors, pipes, beds
    double face=15;                                       // hours for a m2 of shell besides its stuff: windows, what keeps the rain out
    double seam=12;                                       // hours for a metre of edge where walls, roofs and undersides meet: it is framed, and kept dry
    double leans=400;                                     // a wall cracks when the floors it stands between slip by a part in so many
    double landHours=0;                                   // of a m2 taken up, a year
    double roomM2=25, trips=4, effort=4;                  // floor for one, ways out and back a day, water and food too; how much worse an hour on stairs is than one on the flat
    int rim=0;                                            // cells along the edge of the piece that stay open on the ground, two cells high: the ways between the quarters go straight through
    double visits=.1;                                     // of all their ways, those that lead to somebody in the same quarter
    double wayM2=0;                                       // of open ground that one person going about keeps busy in the thickest hour
    double stairMps=.22, liftMps=0, liftHoursJ=0;         // how fast one climbs; a machine, if they have it, and hours for a joule
    double wearYears=60, patience=.05; double clear=0;    // patience: share of what was spent that counts every year; clear: metres of open floor wanted, 0 none
};
struct Sum { double net=0, floor=0, climb=0, shell=0, land=0, bears=0; double openM2=0, wantM2=0, cracked=0, leans=0; double m2=0, high=0, kg=0, worst=0, foot=0; int cells=0; };
struct Link { int x, y, z, dx, dy, cells; };             // a way in the air between two that stand apart: the cell it leaves, where to, how far
struct Tall { std::vector<Link> links; int nx=0, ny=0, nz=0; double c=4; std::vector<std::uint8_t> use, stuff, box; std::vector<float> fill, load; Sum sum; int turns=0; int at(int x, int y, int z) const { return (z*ny+y)*nx+x; } };

/// Puts a building in the midst of a town: floor there is worth what it costs at the edge and the daily way from there, and land costs as below.
inline void amid(Site& s, double people, double each, double mps, double ways=3);
/// Hours a year a square metre of land costs the others in a town: whoever takes it pushes them all outwards, and everybody goes that much farther every day.
/// people live so close, on `each` m2 of land; they go at mps, ways a day.
inline double land(double people, double each, double mps, double ways=3) { const double r=std::sqrt(std::max(people,1.)*each/shelter::kPi), add=1/(2*shelter::kPi*std::max(r,1.)); return people*ways*365*(2./3)*add/std::max(mps,.1)/3600; }

inline void amid(Site& s, double people, double each, double mps, double ways) { const double rate=s.patience+1/s.wearYears, r=std::sqrt(std::max(people,1.)*each/shelter::kPi);
    s.floorHours=(300*s.cover.hours+s.fit+s.face*.5+.02*s.cover.dense*s.cover.hours)*rate*1.25+ways*365*r/std::max(mps,.1)/3600/s.roomM2; s.landHours=land(people,each,mps,ways);
    // Whoever goes keeps free what lies between him and the next: two seconds of way and his own length. A tenth of the day falls in one hour.
    const double wide=mps>2 ? 3.2 : 1.2, far=2*mps+(mps>2 ? 5 : .6); s.wayM2=ways*(2./3)*r/std::max(mps,.1)*wide*far*.1/3600; }

namespace detail {
/// How full a cell must be of a stuff that is pressed so hard, Pa over all of the cell: against crushing, and as a hollow strut from side to side against bowing out.
/// What breaks without a warning, for it hardly bears a pull, is made twice as strong as it must be; the rest half as much again.
inline double safe(const Stuff& q) { return q.pull<q.press/3 ? 2 : 1.5; }
inline double takes(const Stuff& q, double pa) { return std::max(safe(q)*pa/q.press,std::sqrt(1.5*std::max(pa,0.)/(7.8*q.stiff*1e9))); }
struct Net {      // an elastic body whose cells are more or less full
    const Site& s; Tall& m; int px, py; std::vector<int> id, back, eight, el; std::vector<float> E; std::vector<double> u[3], more; double power=1, least=.02; std::vector<std::array<float,6>> t[3];
    Net(const Site& a, Tall& b) : s(a), m(b), px(b.nx+1), py(b.ny+1) { for (auto& v:u) v.assign(std::size_t(px*py*(m.nz+1)*3),0); for (auto& v:t) v.resize(m.use.size()); }
    int node(int x, int y, int z) const { return (z*py+y)*px+x; }
    bool full(int x, int y, int z) const { return x>=0 && y>=0 && z>=0 && x<m.nx && y<m.ny && z<m.nz && (m.use[std::size_t(m.at(x,y,z))] || m.fill[std::size_t(m.at(x,y,z))]>0); }
    double stiff(int i) const { return std::max(s.have[m.stuff[std::size_t(i)]].stiff*(power==1 ? double(m.fill[std::size_t(i)]) : dmath::pow(double(m.fill[std::size_t(i)]),power)),least)*1e9; }
    double push(double z) const { const double v=s.stormMps*dmath::pow(std::max(z,5.)/10,.16); return .5*s.airDense*v*v*1.3; }
    /// Newtons of what is lived in, without what bears.
    double weight() const { return floors()*s.c*s.c*s.gravity*(300+60)+0; }
    double floors() const { return s.c/(1.85*s.tallM); }
    void solve(int turns) {
        const auto& B=detail::brick(); el.clear(); id.assign(std::size_t(px*py*(m.nz+1)),-1); back.clear(); eight.clear(); E.clear(); const double c=s.c;
        for (int i=0;i<int(m.use.size());++i) if (m.use[std::size_t(i)] || m.fill[std::size_t(i)]>0) { el.push_back(i); E.push_back(float(stiff(i)*c)); const int x=i%m.nx, y=i/m.nx%m.ny, z=i/(m.nx*m.ny); for (int n=0;n<8;++n) { const int Z=z+(n>>2), k=node(x+(n&1),y+(n>>1&1),Z); if (!Z) { eight.push_back(-1); continue; } if (id[std::size_t(k)]<0) { id[std::size_t(k)]=int(back.size()); back.push_back(k); } eight.push_back(id[std::size_t(k)]); } }
        const int M=int(back.size()); for (int& k:eight) k=3*(k<0 ? M : k); const std::size_t N=std::size_t(3*M), all=N+3, n=el.size(); std::vector<float> F(all), sol(all), r(all), d(all), q(all), diag(all,0.f);
        for (std::size_t e=0;e<n;++e) for (int a=0;a<8;++a) for (int j=0;j<3;++j) diag[std::size_t(eight[e*8+std::size_t(a)]+j)]+=E[e]*B.f[0][0];
        const auto times=[&](const std::vector<float>& in, std::vector<float>& out) { std::fill(out.begin(),out.end(),0.f); for (std::size_t e=0;e<n;++e) { const int* at=&eight[e*8]; float a[24], o[24]{}; for (int k=0;k<8;++k) for (int j=0;j<3;++j) a[3*k+j]=in[std::size_t(at[k]+j)]; for (int p=0;p<24;++p) { const float v=a[p]; for (int j=0;j<24;++j) o[j]+=B.f[p][j]*v; } for (int k=0;k<8;++k) for (int j=0;j<3;++j) out[std::size_t(at[k]+j)]+=E[e]*o[3*k+j]; } for (std::size_t k=N;k<all;++k) out[k]=0; };
        for (int side=0;side<3;++side) { auto& U=u[side]; std::fill(F.begin(),F.end(),0.f);
            for (std::size_t e=0;e<n;++e) { const int i=el[e], x=i%m.nx, y=i/m.nx%m.ny, z=i/(m.nx*m.ny); const double w=(m.use[std::size_t(i)] ? weight() : 0)+s.have[m.stuff[std::size_t(i)]].dense*m.fill[std::size_t(i)]*c*c*c*s.gravity+(more.empty() ? 0 : more[std::size_t(i)]); double f[3]{};
                if (!side) f[2]=-w; else { const int a=side-1; const bool lee=a ? !full(x,y+1,z) : !full(x+1,y,z), luv=a ? !full(x,y-1,z) : !full(x-1,y,z); const double area=c*c*(m.use[std::size_t(i)] ? 1 : .3); f[a]=w*s.quake+push((z+.5)*c)*area*(.62*luv+.38*lee); }
                for (int k=0;k<8;++k) for (int j=0;j<3;++j) F[std::size_t(eight[e*8+std::size_t(k)]+j)]+=float(f[j]/8); }
            for (std::size_t k=N;k<all;++k) F[k]=0;
            std::fill(sol.begin(),sol.end(),0.f); for (int k=0;k<M;++k) for (int j=0;j<3;++j) sol[std::size_t(3*k+j)]=float(U[std::size_t(3*back[std::size_t(k)]+j)]); double fall=0; for (std::size_t k=0;k<N;++k) fall+=double(F[k])*F[k];
            if (fall>0) { times(sol,q); double rz=0; for (std::size_t k=0;k<N;++k) { r[k]=F[k]-q[k]; d[k]=r[k]/diag[k]; rz+=double(r[k])*d[k]; }
                for (int g=0;g<turns && rz>0;++g) { times(d,q); double dq=0; for (std::size_t k=0;k<N;++k) dq+=double(d[k])*q[k]; if (dq<=0) break; const float a=float(rz/dq); double rr=0; for (std::size_t k=0;k<N;++k) { sol[k]+=a*d[k]; r[k]-=a*q[k]; rr+=double(r[k])*r[k]; } if (rr<1e-6*fall) break; double next=0; for (std::size_t k=0;k<N;++k) { q[k]=r[k]/diag[k]; next+=double(r[k])*q[k]; } const float w=float(next/rz); rz=next; for (std::size_t k=0;k<N;++k) d[k]=q[k]+w*d[k]; } }
            std::fill(U.begin(),U.end(),0.); for (int k=0;k<M;++k) for (int j=0;j<3;++j) U[std::size_t(3*back[std::size_t(k)]+j)]=sol[std::size_t(3*k+j)];
            for (std::size_t e=0;e<n;++e) { const int i=el[e], x=i%m.nx, y=i/m.nx%m.ny, z=i/(m.nx*m.ny); const double by=stiff(i)/c; double a[24]; for (int k=0;k<8;++k) for (int j=0;j<3;++j) a[3*k+j]=U[std::size_t(3*node(x+(k&1),y+(k>>1&1),z+(k>>2))+j)]; for (int p=0;p<6;++p) { double v=0; for (int k=0;k<24;++k) v+=B.s[0][p][k]*a[k]; t[side][std::size_t(i)][std::size_t(p)]=float(v*by); } } }
    }
    /// The hardest pull and pressure in a cell, Pa over all of it.
    std::array<double,2> hardest(int i) const { double pull=0, press=0; for (int a=0;a<5;++a) { double q[6]; for (int p=0;p<6;++p) q[p]=t[0][std::size_t(i)][std::size_t(p)]+(a ? (a&1 ? 1 : -1)*double(t[(a+1)/2][std::size_t(i)][std::size_t(p)]) : 0); const auto v=cells::detail::principal(q); pull=std::max(pull,v[0]); press=std::max(press,-v[1]); } return {pull,press}; }
    /// Joules that a newton at the top of a cell does while it all gives way: down, and pushed by the storm.
    double gives(int side, int x, int y, int z, int j) const { double v=0; for (int k=0;k<4;++k) v+=u[side][std::size_t(3*node(x+(k&1),y+(k>>1),z)+j)]; return v/4; }
};
} // namespace detail


namespace detail {
/// Hours for a newton carried a metre, pressed: what the best stuff takes.
inline double carries(const Site& s, double rate) { double q=1e300; for (const auto& h:s.have) q=std::min(q,safe(h)*h.dense*h.hours*rate/h.press); return q; }
/// A piece of a town that is thought over. Whole lumps, walls and roofs are tried, not single cells: a storey pays only when it goes all the way across.
struct Town {
    const Site& s; Tall& m; const int X, Y, Z; const double c, rate, floors, area, people, skin, slab, seam, unit; std::uint64_t dice; std::vector<float> light, shade, sink, lean; std::vector<std::int16_t> walk; double way=0;
    elastic::Solid body; std::array<elastic::Field,3> force, shift; std::vector<float> pull, press, over; std::vector<int> stamp; int mark=0;
    struct Ray { std::vector<std::array<int,4>> way; float part; }; std::vector<Ray> rays; float room, deck=.04f;
    Town(const Site& a, Tall& b, std::uint64_t seed) : s(a), m(b), X(b.nx), Y(b.ny), Z(b.nz), c(a.c), rate(a.patience+1/a.wearYears), floors(a.c/(1.85*a.tallM)), area(floors*c*c), people(area/a.roomM2), skin(a.cover.dense*a.cover.hours*.045*rate+a.face*rate), slab((300*a.cover.hours+a.fit)*rate), seam(a.seam*rate), unit(carries(a,rate)), dice(seed*0x9e3779b97f4a7c15ull+1) {
        const std::size_t n=m.use.size(); light.assign(n,1); shade.assign(n,0); sink.assign(n,0); lean.assign(n,0); walk.assign(n,0); pull.assign(n,0); press.assign(n,0); over.assign(n,0); stamp.assign(n,0); seen.assign(n,0); room=float(dmath::exp(-c/(3.2*1.85*s.tallM))); body.shape(X,Y,Z); for (int i=0;i<3;++i) shift[std::size_t(i)]=force[std::size_t(i)]=body.field(); for (int y=0;y<=Y;++y) for (int x=0;x<=X;++x) body.held[body.node(x,y,0)]=1;
        double sum=0; for (const double up:{12.,32.,60.,88.}) for (int k=0;k<8;++k) { if (up>80 && k) continue; const double h=(k+.13)*shelter::kPi/4, e=up*shelter::kPi/180, d[3]{dmath::cos(h)*dmath::cos(e),dmath::sin(h)*dmath::cos(e),dmath::sin(e)}; Ray q; q.part=float(up>80 ? .1 : dmath::cos(e)*(.45+.55*dmath::sin(e))); sum+=q.part; double t[3]; int at[3]{}; for (int i=0;i<3;++i) t[i]=.5/std::max(std::fabs(d[i]),1e-9);
            for (int g=0;g<70;++g) { const int i=t[0]<t[1] ? (t[0]<t[2] ? 0 : 2) : t[1]<t[2] ? 1 : 2; t[i]+=1/std::max(std::fabs(d[i]),1e-9); at[i]+=d[i]>0 ? 1 : -1; q.way.push_back({at[0],at[1],at[2],i==2}); } rays.push_back(std::move(q)); } for (auto& q:rays) q.part=float(q.part/sum); }
    double luck() { dice^=dice<<13; dice^=dice>>7; dice^=dice<<17; return double(dice>>11)*0x1p-53; }
    int pick(int n) { return std::min(n-1,int(luck()*n)); }
    int at(int x, int y, int z) const { return (z*Y+y)*X+x; }
    bool in(int x, int y, int z) const { return x>=0 && y>=0 && z>=0 && x<X && y<Y && z<Z; }
    bool lived(int x, int y, int z) const { return in(x,y,z) && m.use[std::size_t(at(x,y,z))]; }
    std::array<int,3> place(int i) const { return {i%X,i/X%Y,i/(X*Y)}; }
    double push(double z) const { const double v=s.stormMps*dmath::pow(std::max(z,5.)/10,.16); return .5*s.airDense*v*v*1.3; }
    double weight() const { return area*s.gravity*(300+60); }
    // ----- what a cell is worth ---------------------------------------------------------------------------------------------------------------------
    /// One who climbs: up at his own pace, or in a box that needs its shaft; and the way over the floor to where that shaft is, for a box hangs plumb.
    double climb(double z) const { const double foot=1.5*s.effort*z/s.stairMps/3600, ride=s.liftMps>0 ? (30+2*z/s.liftMps)/3600+2*(s.kg*4)*s.gravity*z*s.liftHoursJ : 1e9; return people*s.trips*365*std::min(foot,ride); }
    double stroll(double cells) const { return people*s.trips*365*2*cells*c/1.2/3600; }
    double left(double z) const { return s.liftMps>0 && z>c*3 ? 1-std::min(.6,.05+z*.00035) : .92; }       // of the floor, what the ways up leave
    double worth(double z, double day) const { return area*s.floorHours*(s.dark+(1-s.dark)*day)*left(z+.5*c)-climb(z)-area*slab; }
    double sees(int x, int y, int z) const { double got=0; for (const auto& ray:rays) { float l=1; for (const auto& v:ray.way) { const int h=z+v[2]; if (h>=Z) break; int a=(x+v[0])%X, b=(y+v[1])%Y; a+=a<0 ? X : 0; b+=b<0 ? Y : 0; if (m.use[std::size_t(at(a,b,h))]) { l*=v[3] ? deck : room; if (l<.01f) break; } } got+=double(ray.part*l); } return 1-dmath::exp(-3.2*got); }
    /// Day comes from all over the sky, over neighbours that build alike. What a cell takes from others, or would take, is summed along the same rays: who builds pays for it.
    void shine() { std::fill(shade.begin(),shade.end(),0.f); std::array<int,70> who; std::array<float,70> lets; for (int z=0;z<Z;++z) for (int y=0;y<Y;++y) for (int x=0;x<X;++x) { const auto i=std::size_t(at(x,y,z)); if (!m.use[i]) continue; double got=0; std::array<float,32> of{}; for (int pass=0;pass<2;++pass) { const double one=pass ? area*s.floorHours*(1-s.dark)*3.2*dmath::exp(-3.2*got) : 0; for (std::size_t q=0;q<rays.size();++q) { const auto& ray=rays[q]; float l=1; int n=0; if (pass && of[q]<.02f) continue;
                for (const auto& v:ray.way) { const int h=z+v[2]; if (h>=Z) break; int a=(x+v[0])%X, b=(y+v[1])%Y; a+=a<0 ? X : 0; b+=b<0 ? Y : 0; const int j=at(a,b,h); const float t=v[3] ? deck : room; if (m.use[std::size_t(j)]) l*=t; if (pass) { who[std::size_t(n)]=j; lets[std::size_t(n++)]=t; } if (l<.004f) break; }
                if (!pass) { of[q]=l; got+=double(ray.part*l); } else for (int k=0;k<n;++k) { const auto j=std::size_t(who[std::size_t(k)]); shade[j]+=float(one*double(ray.part*l*(m.use[j] ? 1/lets[std::size_t(k)]-1 : 1-lets[std::size_t(k)]))); } } } light[i]=float(1-dmath::exp(-3.2*got)); } }
    /// Walls, roofs and undersides within a box, and the seams where they meet: every edge has to be framed and kept dry.
    double surface(const std::array<int,6>& b) const { const double f=c*c*skin, e=c*seam; double v=0; for (int z=b[2]-1;z<=b[5]+1;++z) for (int y=b[1]-1;y<=b[4]+1;++y) for (int x=b[0]-1;x<=b[3]+1;++x) { const auto on=[&](int i, int j, int k) { return z+k<0 ? lived(x+i,y+j,0) : lived(x+i,y+j,z+k); }; const bool o=on(0,0,0), a=on(1,0,0), d=on(0,1,0), g=on(0,0,1); if (z>=0) v+=f*((o!=a)+(o!=d)); v+=f*(o!=g);
            const auto edge=[&](bool p, bool q, bool r, bool t) { const int n=p+q+r+t; return n==1 || n==3 ? 1. : n==2 && p==t ? 2. : 0.; }; if (z>=0) v+=e*edge(o,a,d,on(1,1,0)); v+=e*(edge(o,a,g,on(1,0,1))+edge(o,d,g,on(0,1,1))); } return v; }
    double foot(int x, int y) const { if (lived(x,y,0)) return 1; for (int z=1;z<Z;++z) if (m.use[std::size_t(at(x,y,z))]) return .5; return 0; }
    /// Hours a year for the matter that keeps from leaning whatever stands over and under a cell: from its top down the floors that hang together, each bent by the storm on all above it.
    std::vector<int> plane, below; std::vector<int> seen; int look=0;
    double stiffens(int x, int y, int z) {
        if (!lived(x,y,z)) return 0; const auto flood=[&](std::vector<int>& line) { for (std::size_t k=0;k<line.size();++k) { const auto [a,b,e]=place(line[k]); for (const auto& q:{std::array{1,0},{-1,0},{0,1},{0,-1}}) if (lived(a+q[0],b+q[1],e)) { const int j=at(a+q[0],b+q[1],e); if (seen[std::size_t(j)]!=look) { seen[std::size_t(j)]=look; line.push_back(j); } } } };
        for (;;) { plane.assign(1,at(x,y,z)); ++look; seen[std::size_t(plane[0])]=look; flood(plane); int up=-1; if (z+1<Z) for (const int i:plane) if (m.use[std::size_t(i+X*Y)]) { up=i+X*Y; break; } if (up<0) break; const auto q=place(up); x=q[0]; y=q[1]; ++z; }
        // Slip of the top floor: bending over the height, for matter that fills the floors evenly; so much fuller they have to be.
        double push_=0, bend=0, slip=0, cells=0; for (;z>=0;--z) { double n=0, mx=0, my=0, xx=0, yy=0; int x0=X, x1=0, y0=Y, y1=0; for (const int i:plane) { const auto q=place(i); n+=1; mx+=q[0]; my+=q[1]; xx+=double(q[0])*q[0]; yy+=double(q[1])*q[1]; x0=std::min(x0,q[0]); x1=std::max(x1,q[0]); y0=std::min(y0,q[1]); y1=std::max(y1,q[1]); }
            const double narrow=std::min(xx-mx*mx/n,yy-my*my/n)+n/12, I=narrow*c*c*c*c; bend+=push_*c; push_+=push((z+.5)*c)*c*c*std::max(x1-x0+1,y1-y0+1)+n*weight()*s.quake; bend+=push_*c*.5; slip+=bend*c/I; cells+=n; if (!z) break;
            below.clear(); ++look; for (const int i:plane) { const auto j=std::size_t(i-X*Y); if (m.use[j] && seen[j]!=look) { seen[j]=look; below.push_back(int(j)); } } if (below.empty()) break; flood(below); std::swap(plane,below); }
        double best=1e300; for (const auto& h:s.have) { const double f=slip*s.leans/(h.stiff*1e9); best=std::min(best,cells*(f*c*c*c*h.dense*h.hours*rate+area*s.floorHours*std::min(f,1.)+(f>.25 ? (f-.25)*20*area*s.floorHours : 0))); } return best; }
    double stiffensNear(int i) { const auto [x,y,z]=place(i); for (const auto& q:{std::array{0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,-1},{0,0,1}}) if (lived(x+q[0],y+q[1],z+q[2])) return stiffens(x+q[0],y+q[1],z+q[2]); return 0; }
    // ----- trying -----------------------------------------------------------------------------------------------------------------------------------
    std::vector<int> set, hang, next_; std::vector<std::int16_t> far;
    /// Hours a year gained if the cells of `set` are filled (on) or left. Minus a great deal if what remains would hang in the air.
    double gain(bool on) {
        constexpr double no=-1e30; std::array<int,6> b{X,Y,Z,0,0,0}; ++mark; for (const int i:set) { const auto p=place(i); for (int k=0;k<3;++k) { b[std::size_t(k)]=std::min(b[std::size_t(k)],p[std::size_t(k)]); b[std::size_t(k+3)]=std::max(b[std::size_t(k+3)],p[std::size_t(k)]); } stamp[std::size_t(i)]=mark; }
        const double w=weight(), tall=(b[5]-b[2]+1)*c; double v=0, land0=0, land1=0;
        if (on) { // From where it rests: straight down, or sideways over the edge of what there is.
            hang.clear(); far.assign(set.size(),std::int16_t(-1)); for (std::size_t n=0;n<set.size();++n) { const auto [x,y,z]=place(set[n]); const int d=z ? at(x,y,z-1) : -1; if (z && (stamp[std::size_t(d)]==mark || m.use[std::size_t(d)])) continue; if (!z) continue; hang.push_back(int(n)); }
            double hangs=0; if (!hang.empty()) { // walls and arms: the nearest place that holds
                std::vector<int>& line=next_; line.clear(); std::vector<std::pair<int,int>> todo; for (const int n:hang) { const auto [x,y,z]=place(set[std::size_t(n)]); double best=1e30; for (const auto& q:{std::array{1,0},{-1,0},{0,1},{0,-1}}) for (int d=1;d<9;++d) { const int a=x+q[0]*d, e=y+q[1]*d; if (!in(a,e,z)) break; const auto j=std::size_t(at(a,e,z)); const bool mine=stamp[j]==mark; if (!mine && !m.use[j]) break; const bool holds=mine ? z==0 || (m.use[std::size_t(at(a,e,z-1))] && stamp[std::size_t(at(a,e,z-1))]!=mark) : true; if (holds) { const double h=double(sink[mine ? std::size_t(at(a,e,z-1)) : j])/std::max(unit,1e-30)+d*c*(1+2*d*c/tall)*2; best=std::min(best,h); break; } } if (best>1e29) return no; int up=0; for (int h=z;h<Z && stamp[std::size_t(at(x,y,h))]==mark;++h) ++up; hangs+=up*w*unit*best; } }
            v-=hangs; }
        else for (const int i:set) { const auto [x,y,z]=place(i); if (z+1<Z) { const auto u=std::size_t(at(x,y,z+1)); if (m.use[u] && stamp[u]!=mark) { bool side=false; for (const auto& q:{std::array{1,0},{-1,0},{0,1},{0,-1}}) if (lived(x+q[0],y+q[1],z+1) && stamp[std::size_t(at(x+q[0],y+q[1],z+1))]!=mark) { const int j=at(x+q[0],y+q[1],z); side|=m.use[std::size_t(j)] && stamp[std::size_t(j)]!=mark; } if (!side) return no; int up=0; for (int h=z+1;h<Z && m.use[std::size_t(at(x,y,h))];++h) ++up; v-=up*w*unit*c*4; } } }
        for (int y=b[1];y<=b[4];++y) for (int x=b[0];x<=b[3];++x) land0+=foot(x,y); const int mid=set[set.size()/2]; v+=surface(b)+stiffensNear(mid); for (const int i:set) m.use[std::size_t(i)]=on; v-=surface(b)+stiffensNear(mid); for (int y=b[1];y<=b[4];++y) for (int x=b[0];x<=b[3];++x) land1+=foot(x,y); v-=(land1-land0)*c*c*s.landHours;
        const double cx=(b[0]+b[3])*.5, cy=(b[1]+b[4])*.5;
        for (const int i:set) { const auto [x,y,z]=place(i); const auto k=std::size_t(i); 
            if (on) { int base=z; while (base>b[2] && stamp[std::size_t(at(x,y,base-1))]==mark) --base; double go=1e9; if (base) { const auto d=std::size_t(at(x,y,base-1)); if (m.use[d]) go=walk[d]; } else go=std::fabs(x-cx)+std::fabs(y-cy);
                if (go>1e8 || !base) for (const auto& q:{std::array{1,0},{-1,0},{0,1},{0,-1}}) for (int d=1;d<9;++d) if (!in(x+q[0]*d,y+q[1]*d,z)) break; else if (const auto j=std::size_t(at(x+q[0]*d,y+q[1]*d,z)); stamp[j]!=mark) { if (m.use[j]) go=std::min(go,double(walk[j]+d)); break; } if (go>1e8) go=12;
                const double under=base ? double(sink[std::size_t(at(x,y,base-1))]) : 0, up=(z-base+.5)*c; v+=worth(z*c,sees(x,y,z))-stroll(go)-double(shade[k])-w*(under+unit*up); if (!z) v-=way; }
            else { v-=worth(z*c,double(light[k]))-stroll(std::min<int>(walk[k],200))-double(shade[k])-w*double(sink[k]); if (!z) v+=way; } }
        for (const int i:set) m.use[std::size_t(i)]=!on; return v; }
    /// A lump: any width, depth and height; from the ground, on a roof, or anywhere.
    void lump(bool on) { const auto size=[&](int most) { int n=1; while (n<most && luck()<.80) ++n; return n; }; const int w=size(X/2), d=size(Y/2), x0=pick(X), y0=pick(Y); int z0=0; if (luck()<.75) while (z0<Z && m.use[std::size_t(at(x0,y0,z0))]) ++z0; else z0=pick(Z); int h=1+int(luck()*luck()*(Z-z0)); if (!on) { h=1+int(luck()*luck()*z0); z0=std::max(0,z0-h); if (luck()<.3) { z0=0; h=Z; } }
        for (int z=z0;z<std::min(Z,z0+h);++z) for (int y=y0-d/2;y<y0-d/2+d;++y) for (int x=x0-w/2;x<x0-w/2+w;++x) if (in(x,y,z) && bool(m.use[std::size_t(at(x,y,z))])!=on) set.push_back(at(x,y,z)); }
    /// A whole wall or roof moves out or in by a cell; or only so much of it as lies above, or below, some height.
    void wall(bool on) { int x=0, y=0, z=0; for (int g=0;g<60;++g) { x=pick(X); y=pick(Y); z=pick(Z); if (lived(x,y,z)) break; } if (!lived(x,y,z)) return; constexpr int dir[6][3]{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}; const auto& d=dir[luck()<.4 ? 4 : pick(6)]; while (lived(x+d[0],y+d[1],z+d[2])) { x+=d[0]; y+=d[1]; z+=d[2]; } if (!in(x+d[0],y+d[1],z+d[2])) { if (on) return; }
        const double kind=luck(); const int low=kind<.35 ? z : 0, high=kind>.75 ? z : Z; ++mark; next_.assign(1,at(x,y,z)); stamp[std::size_t(next_[0])]=mark; for (std::size_t g=0;g<next_.size() && g<900;++g) { const auto [a,b,e]=place(next_[g]); for (const auto& q:dir) { if (std::abs(q[0])==std::abs(d[0]) && std::abs(q[1])==std::abs(d[1]) && std::abs(q[2])==std::abs(d[2])) continue; const int i=a+q[0], j=b+q[1], k=e+q[2]; if (k<low || k>high || !lived(i,j,k) || lived(i+d[0],j+d[1],k+d[2])) continue; const int o=at(i,j,k); if (stamp[std::size_t(o)]==mark) continue; stamp[std::size_t(o)]=mark; next_.push_back(o); } }
        int deep=1; while (deep<(d[2] ? Z : 6) && luck()<(d[2] ? .75 : .35)) ++deep; for (const int i:next_) { const auto [a,b,e]=place(i); for (int k=0;k<deep;++k) { const int g=on ? k+1 : -k, u=a+g*d[0], v=b+g*d[1], w=e+g*d[2]; if (!in(u,v,w) || bool(m.use[std::size_t(at(u,v,w))])==on) break; set.push_back(at(u,v,w)); } } }
    bool street(int i) const { const auto [x,y,z]=place(i); return z<2 && (x<s.rim || y<s.rim || x>=X-s.rim || y>=Y-s.rim); }
    int tries(int n, double heat) { int took=0; for (int k=0;k<n;++k) { const bool on=luck()<.5; set.clear(); if (luck()<.45) lump(on); else wall(on); if (on && s.rim) std::erase_if(set,[&](int i) { return street(i); }); if (set.empty() || set.size()>2500) continue; const double v=gain(on); if (v>0 || (heat>0 && v>-20*heat && luck()<dmath::exp(v/heat))) { for (const int i:set) { const auto k_=std::size_t(i); m.use[k_]=on; if (on) { const auto [x,y,z]=place(i); m.fill[k_]=std::max(m.fill[k_],.02f); light[k_]=float(sees(x,y,z)); const auto b=std::size_t(z ? at(x,y,z-1) : i); sink[k_]=float(double(z ? sink[b] : 0)+unit*c); lean[k_]=z ? lean[b] : 0; walk[k_]=z && m.use[b] ? walk[b] : std::int16_t(2); } else m.fill[k_]=0; } ++took; } } return took; }
    /// Where the boxes go up: plumb, from the ground, where they serve the most; and how far everybody has to walk to one.
    void ways() { const int none=250; std::fill(walk.begin(),walk.end(),std::int16_t(none)); std::vector<int> high(std::size_t(X*Y),0); for (int y=0;y<Y;++y) for (int x=0;x<X;++x) { int z=0; while (z<Z && m.use[std::size_t(at(x,y,z))]) ++z; high[std::size_t(y*X+x)]=z; }
        const int reach=std::max(3,int(28/c)); for (int g=0;g<X*Y/8;++g) { double best=0; int who=-1; for (int y=0;y<Y;++y) for (int x=0;x<X;++x) { const int h=high[std::size_t(y*X+x)]; if (h<1) continue; double v=0; for (int z=0;z<h;z+=2) { if (walk[std::size_t(at(x,y,z))]<reach) continue; v+=1; for (const auto& q:{std::array{1,0},{-1,0},{0,1},{0,-1}}) for (int d=1;d<4 && lived(x+q[0]*d,y+q[1]*d,z);++d) v+=.4; } if (v>best) { best=v; who=y*X+x; } } if (who<0) break;
            std::vector<int> line; for (int z=0;z<high[std::size_t(who)];++z) { const auto j=std::size_t(at(who%X,who/X,z)); if (walk[j]) { walk[j]=0; line.push_back(int(j)); } } for (std::size_t k=0;k<line.size();++k) { const auto [x,y,z]=place(line[k]); const int d=walk[std::size_t(line[k])]+1; for (const auto& q:{std::array{1,0},{-1,0},{0,1},{0,-1}}) if (lived(x+q[0],y+q[1],z)) { const int j=at(x+q[0],y+q[1],z); if (walk[std::size_t(j)]>d) { walk[std::size_t(j)]=std::int16_t(d); line.push_back(j); } } } } }
    /// Whoever visits another tower goes down, over and up again, unless there is a way across. One is hung where the hours it saves a year pay for it, then the next, till none does.
    std::vector<Link> bridges(int most) {
        std::vector<Link> done; if (s.liftMps<=0) return done; const double all=people*double(std::count(m.use.begin(),m.use.end(),1)); std::vector<int> of(std::size_t(X*Y)), line;
        for (int g=0;g<most;++g) { double best=0; Link one{}; for (int z=4;z<Z-1;++z) {
                std::fill(of.begin(),of.end(),-1); std::vector<std::vector<double>> who; for (int b=0;b<X*Y;++b) if (of[std::size_t(b)]<0 && m.use[std::size_t(z*X*Y+b)]) { const int me=int(who.size()); who.emplace_back(std::size_t(Z),0.); line.assign(1,b); of[std::size_t(b)]=me; for (std::size_t k=0;k<line.size();++k) { const int x=line[k]%X, y=line[k]/X; for (int h=0;h<Z;++h) if (lived(x,y,h)) who[std::size_t(me)][std::size_t(h)]+=people; for (const auto& q:{std::array{1,0},{-1,0},{0,1},{0,-1}}) if (lived(x+q[0],y+q[1],z)) { const int j=(y+q[1])*X+x+q[0]; if (of[std::size_t(j)]<0) { of[std::size_t(j)]=me; line.push_back(j); } } } }
                if (who.size()<2) continue; std::vector<double> saves(who.size()*who.size(),-1);
                for (int y=0;y<Y;++y) for (int x=0;x<X;++x) if (lived(x,y,z)) for (const auto& q:{std::array{1,0},{0,1}}) { int d=1; while (d<12 && in(x+q[0]*d,y+q[1]*d,z) && !lived(x+q[0]*d,y+q[1]*d,z)) ++d; if (d<3 || !lived(x+q[0]*d,y+q[1]*d,z)) continue; const int a=of[std::size_t(y*X+x)], b=of[std::size_t((y+q[1]*d)*X+x+q[0]*d)]; if (a==b) continue;
                    double& v=saves[std::size_t(a)*who.size()+std::size_t(b)]; if (v<0) { v=0; std::vector<int> have; for (const auto& l:done) { const int e=of[std::size_t(l.y*X+l.x)], f=of[std::size_t((l.y+l.dy*l.cells)*X+l.x+l.dx*l.cells)]; if ((e==a && f==b) || (e==b && f==a)) have.push_back(l.z); } const auto& A=who[std::size_t(a)]; const auto& B=who[std::size_t(b)]; for (int h=0;h<Z;++h) if (A[std::size_t(h)]>0) for (int k=0;k<Z;++k) if (B[std::size_t(k)]>0) { int now=h+k+int(30*s.liftMps/c); for (const int w:have) now=std::min(now,std::abs(h-w)+std::abs(k-w)); const int then=std::abs(h-z)+std::abs(k-z); if (then<now) v+=A[std::size_t(h)]*B[std::size_t(k)]/std::max(all,1.)*2*(now-then); } v*=s.visits*s.trips*365*c/s.liftMps/3600; }
                    if (v<=best) continue; set.clear(); for (int e=1;e<d;++e) set.push_back(at(x+q[0]*e,y+q[1]*e,z)); const double net=v+gain(true); if (net>best) { best=net; one={x,y,z,q[0],q[1],d}; } } }
            if (best<=0) break; for (int e=1;e<one.cells;++e) { const auto i=std::size_t(at(one.x+one.dx*e,one.y+one.dy*e,one.z)); m.use[i]=1; m.fill[i]=.05f; walk[i]=0; } done.push_back(one); }
        return done; }
    // ----- what bears ---------------------------------------------------------------------------------------------------------------------------------
    bool full(int x, int y, int z) const { return in(x,y,z) && (m.use[std::size_t(at(x,y,z))] || m.fill[std::size_t(at(x,y,z))]>0); }
    void drop() { std::vector<int> line; ++mark; for (int i=0;i<X*Y;++i) if (m.use[std::size_t(i)] || m.fill[std::size_t(i)]>0) { stamp[std::size_t(i)]=mark; line.push_back(i); } for (std::size_t k=0;k<line.size();++k) { const auto [x,y,z]=place(line[k]); for (const auto& v:{std::array{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}) if (full(x+v[0],y+v[1],z+v[2])) { const int j=at(x+v[0],y+v[1],z+v[2]); if (stamp[std::size_t(j)]!=mark) { stamp[std::size_t(j)]=mark; line.push_back(j); } } } for (std::size_t i=0;i<m.use.size();++i) if (stamp[i]!=mark) { m.use[i]=0; m.fill[i]=0; } }
    double worst=0, hours=0, leans=0;
    /// Hours a year that all of it is worth; a town that cracks or leans too far costs the more, the worse it does.
    double net() const { double v=-surface({0,0,0,X-1,Y-1,Z-1})-hours-(hours+.02*area*s.floorHours*double(std::count(m.use.begin(),m.use.end(),1)))*(3*std::max(0.,leans-1.05)+3*std::max(0.,worst-1.1)); for (int z=0;z<Z;++z) for (int y=0;y<Y;++y) for (int x=0;x<X;++x) { const auto i=std::size_t(at(x,y,z)); if (m.use[i]) v+=worth(z*c,double(light[i]))-stroll(std::min<int>(walk[i],200)); } for (int y=0;y<Y;++y) for (int x=0;x<X;++x) v-=foot(x,y)*c*c*s.landHours; return v; }
    void bear(int turns, double step) {
        for (auto& f:force) std::fill(f.begin(),f.end(),0.f); std::fill(body.stiff.begin(),body.stiff.end(),0.f); const std::size_t N=body.nodes;
        for (int z=0;z<Z;++z) for (int y=0;y<Y;++y) for (int x=0;x<X;++x) { const auto i=std::size_t(at(x,y,z)); if (!full(x,y,z)) continue; const auto& h=s.have[m.stuff[i]]; body.stiff[body.cell(x,y,z)]=float(std::max(double(m.fill[i]),.0005)*h.stiff*1e9*c); const double w=(m.use[i] ? weight() : 0)+h.dense*m.fill[i]*c*c*c*s.gravity, air=push((z+.5)*c)*c*c*(m.use[i] ? 1 : .3), a=w*s.quake+air*(.62*!full(x-1,y,z)+.38*!full(x+1,y,z)), b=w*s.quake+air*(.62*!full(x,y-1,z)+.38*!full(x,y+1,z));
            for (int k=0;k<8;++k) { const std::size_t n=body.node(x+(k&1),y+(k>>1&1),z+(k>>2)); force[0][n+2*N]-=float(w/8); force[1][n]+=float(a/8); force[2][n+N]+=float(b/8); } }
        body.ready(); for (int k=0;k<3;++k) body.solve(force[std::size_t(k)],shift[std::size_t(k)],turns,.003);
        // The hardest pull and pressure in the middle of each cell, with the storm from four sides.
        const auto& B=brick(); double sway=0; std::vector<double> wind(m.use.size(),0); worst=hours=0; double joules=0;
        const auto got=[&](const elastic::Field& u, int x, int y, int z, double (&t)[6]) { double a[24]; for (int k=0;k<8;++k) { const std::size_t n=body.node(x+(k&1),y+(k>>1&1),z+(k>>2)); for (int j=0;j<3;++j) a[3*k+j]=double(u[n+std::size_t(j)*N]); } const double by=double(body.stiff[body.cell(x,y,z)])/(c*c); for (int p=0;p<6;++p) { double v=0; for (int k=0;k<24;++k) v+=B.s[0][p][k]*a[k]; t[p]=v*by; } };
        std::vector<double> tilt(m.use.size(),0); for (int z=0;z<Z;++z) for (int y=0;y<Y;++y) for (int x=0;x<X;++x) if (full(x,y,z)) { const auto i=std::size_t(at(x,y,z)); double t[3][6]; for (int k=0;k<3;++k) got(shift[std::size_t(k)],x,y,z,t[k]); double a=0, b=0; for (int g=0;g<5;++g) { double q[6]; for (int p=0;p<6;++p) q[p]=t[0][p]+(g ? (g&1 ? 1 : -1)*t[(g+1)/2][p] : 0); const auto v=cells::detail::principal(q); a=std::max(a,v[0]); b=std::max(b,-v[1]); } pull[i]=float(a); press[i]=float(b); for (int k=1;k<3;++k) for (int p=0;p<6;++p) wind[i]+=t[k][p]*t[k][p];
                double e=0; for (int k=1;k<3;++k) { const std::size_t j=std::size_t(k-1)*N; double d=0; for (int n=0;n<4;++n) d+=double(shift[std::size_t(k)][body.node(x+(n&1),y+(n>>1),z+1)+j]-shift[std::size_t(k)][body.node(x+(n&1),y+(n>>1),z)+j])/4; e=std::max(e,std::fabs(d)/c); } tilt[i]=e*s.leans; }
        // Walls that stand on leaning floors crack: whoever leans too far in the storm needs more matter where the storm is borne. Each block of the town for itself.
        std::fill(over.begin(),over.end(),0.f); ++mark; const int low=std::min(3,Z-1); std::vector<int> line; for (int z=0;z<Z;++z) for (int y=0;y<Y;++y) for (int x=0;x<X;++x) { const int i=at(x,y,z); if (z<low || !full(x,y,z) || stamp[std::size_t(i)]==mark) continue; line.assign(1,i); stamp[std::size_t(i)]=mark; double most=0, mean=0; for (std::size_t k=0;k<line.size();++k) { const auto [a,b,e]=place(line[k]); most=std::max(most,tilt[std::size_t(line[k])]); mean+=wind[std::size_t(line[k])]; for (const auto& v:{std::array{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}) if (e+v[2]>=low && full(a+v[0],b+v[1],e+v[2])) { const int j=at(a+v[0],b+v[1],e+v[2]); if (stamp[std::size_t(j)]!=mark) { stamp[std::size_t(j)]=mark; line.push_back(j); } } } sway=std::max(sway,most); mean/=double(line.size()); for (const int j:line) { over[std::size_t(j)]=float(wind[std::size_t(j)]>mean*.3 ? most : std::min(most,1.)); const auto [a,b,e]=place(j); if (e==low) for (int k=0;k<low;++k) over[std::size_t(at(a,b,k))]=std::max(over[std::size_t(at(a,b,k))],over[std::size_t(j)]); } }
        leans=sway;
        for (std::size_t i=0;i<m.use.size();++i) if (m.use[i] || m.fill[i]>0) { double least=1e300, need=0; int k=0; for (int q=0;q<int(s.have.size());++q) { const auto& h=s.have[std::size_t(q)]; const double stiffer=double(m.fill[i])*s.have[m.stuff[i]].stiff/h.stiff*(over[i]>1 ? std::min(double(over[i]),1.6) : over[i]>.01 ? std::max(double(over[i]),.6) : 0.), f=std::max({safe(h)*double(pull[i])/h.pull,takes(h,double(press[i])),stiffer}), cost=f*c*c*c*h.dense*h.hours*rate+(m.use[i] ? std::min(f,2.)*area*s.floorHours : 0)+(f>.7 ? 1e9*(f-.7) : 0); if (cost<least) { least=cost; k=q; need=f; } }
            const auto& h=s.have[std::size_t(k)]; const double strong=std::max(safe(h)*double(pull[i])/h.pull,takes(h,double(press[i]))); const double same=m.stuff[i]==k ? 1 : 0; m.load[i]=float(same>0 ? strong/std::max(double(m.fill[i]),1e-6) : 1); if (m.use[i] || m.fill[i]>.01f) worst=std::max(worst,std::max(double(m.load[i]),need>1 ? need : 0)); const double was=m.fill[i], now=std::clamp(need,m.use[i] ? .004 : 0.,1.); m.stuff[i]=std::uint8_t(k); m.fill[i]=float(was+(now-was)*step); const double cost=m.fill[i]*c*c*c*h.dense*h.hours*rate; hours+=cost; const double best=std::max(h.press,h.pull)/safe(h); joules+=cost*h.dense*h.hours*rate*h.stiff*1e9/(best*best); }
        // Joules a newton does while all gives way, times this, is the work it costs (Michell): the price of a load in that place.
        const double price=hours>0 ? joules/hours : 0; for (int z=0;z<Z;++z) for (int y=0;y<Y;++y) for (int x=0;x<X;++x) if (full(x,y,z)) { const auto i=std::size_t(at(x,y,z)); double d=0, l=0; for (int n=0;n<4;++n) { const std::size_t q=body.node(x+(n&1),y+(n>>1),z+1); d-=double(shift[0][q+2*N])/4; l+=(std::fabs(double(shift[1][q]))+std::fabs(double(shift[2][q+N])))/4; } sink[i]=float(price*std::max(d,0.)); const double tight=m.fill[i]>.5f ? 1+8*(double(m.fill[i])-.5) : 1, bends=std::clamp(double(over[i]),1.,20.); sink[i]*=float(tight); lean[i]=float(price*l*tight*bends*bends); } }
};
} // namespace detail

inline Tall grow(const Site& s, std::uint64_t seed=1, int turns=36, int each=2500) {
    Tall m; m.nx=s.wide; m.ny=s.deep; m.nz=s.high; m.c=s.c; const std::size_t all=std::size_t(m.nx*m.ny*m.nz); m.use.assign(all,0); m.stuff.assign(all,0); m.fill.assign(all,0.f); m.load.assign(all,0.f); if (s.have.empty()) return m;
    // Prices hold only near the town they were taken from. So after every round the whole is reckoned anew, and what has become worse is taken back.
    detail::Town t(s,m,seed); const double one=t.area*s.floorHours; struct Kept { std::vector<std::uint8_t> use, stuff; std::vector<float> fill, light, shade, sink, lean; std::vector<std::int16_t> walk; std::array<elastic::Field,3> shift; double net=0; } old; const auto keep=[&](double net) { old={m.use,m.stuff,m.fill,t.light,t.shade,t.sink,t.lean,t.walk,t.shift,net}; }; const auto back=[&] { m.use=old.use; m.stuff=old.stuff; m.fill=old.fill; t.light=old.light; t.shade=old.shade; t.sink=old.sink; t.lean=old.lean; t.walk=old.walk; t.shift=old.shift; };
    keep(-1e300); int stuck=0; for (int turn=0;turn<turns;++turn) { m.turns=turn+1; const double g=double(turn)/std::max(turns*3/4,1), heat=g<1 ? one*3*dmath::pow(.004,g) : 0; for (int k=0;k<5;++k) { t.tries((each/5)>>std::min(stuck,2),heat); t.drop(); t.ways(); t.shine(); } for (int k=0;k<4;++k) t.bear(k ? 25 : 60,.8);
        const double net=t.net(); if (net>=old.net-heat*6) { keep(net); stuck=0; } else { back(); ++stuck; } }
    m.links=t.bridges(16); t.ways(); t.shine(); for (int k=0;k<6;++k) t.bear(150,.8); for (int k=0;k<3;++k) t.bear(400,.5);
    m.box.resize(all); for (std::size_t i=0;i<all;++i) m.box[i]=m.use[i] && t.walk[i]==0;
    auto& o=m.sum; o.bears=t.hours; o.worst=t.worst; o.leans=t.leans; for (int z=0;z<m.nz;++z) for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { const auto i=std::size_t(m.at(x,y,z)); o.kg+=m.fill[i]*s.c*s.c*s.c*s.have[m.stuff[i]].dense; if (t.full(x,y,z)) o.high=std::max(o.high,(z+1)*s.c); if (!m.use[i]) continue; ++o.cells; const double up=t.climb(z*s.c)+t.stroll(std::min<int>(t.walk[i],200)); o.climb+=up; o.floor+=t.worth(z*s.c,double(t.light[i]))+t.climb(z*s.c); o.m2+=t.area*(1-m.fill[i])*t.left((z+.5)*s.c); }
    o.shell=t.surface({0,0,0,m.nx-1,m.ny-1,m.nz-1}); for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { o.foot+=t.foot(x,y)*s.c*s.c; o.openM2+=m.use[std::size_t(y*m.nx+x)] ? 0 : s.c*s.c; } o.wantM2=o.m2/s.roomM2*s.wayM2; o.land=o.foot*s.landHours; o.net=o.floor-o.climb-o.shell-o.land-o.bears; return m;
}

/// Room for many at once: a floor `wide` by `deep` m, that nothing may stand in up to `head`. What goes over it is found: matter lies thin in all the air above and beside, and goes where it
/// is pressed or pulled. Its own weight, the cover, snow, storm and shaking go through it. up: how far above the floor it may look, in parts of the narrower side.
struct Span { double wide=60, deep=60, head=5, coverPa=900, snowPa=700, up=.6; };
inline Tall span(const Site& s, const Span& q, int turns=60) {
    Tall m; const double c=m.c=s.c, rate=s.patience+1/s.wearYears; const int edge=std::max(2,int(.12*std::min(q.wide,q.deep)/c+.5)), low=std::max(1,int(std::ceil(q.head/c))); m.nx=int(std::ceil(q.wide/c))+2*edge; m.ny=int(std::ceil(q.deep/c))+2*edge; m.nz=low+2+int(q.up*std::min(q.wide,q.deep)/c); const std::size_t all=std::size_t(m.nx*m.ny*m.nz);
    m.use.assign(all,0); m.stuff.assign(all,0); m.fill.assign(all,0.f); m.load.assign(all,0.f); if (s.have.empty()) return m; const auto free_=[&](int x, int y, int z) { return z<low && x>=edge && y>=edge && x<m.nx-edge && y<m.ny-edge; };
    for (int i=0;i<int(all);++i) m.fill[std::size_t(i)]=free_(i%m.nx,i/m.nx%m.ny,i/(m.nx*m.ny)) ? 0 : .05f;
    detail::Net net(s,m); net.more.assign(all,0); net.power=1.25; net.least=2e-5; const double top=(q.coverPa+q.snowPa)*c*c; double hours=0, worst=0, cracked=0, low_=1e300; std::vector<float> bestFill; std::vector<std::uint8_t> bestStuff;
    for (int turn=0;turn<=turns;++turn) { const bool last=turn==turns; m.turns=turn;
        // The cover lies on what is firm in every plumb line above the floor; where nothing is left it is stretched between the neighbours.
        for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { double sum=0; for (int z=0;z<m.nz;++z) { const double f=m.fill[std::size_t(m.at(x,y,z))]; sum+=f*f; } const bool over=x>=edge && y>=edge && x<m.nx-edge && y<m.ny-edge; for (int z=0;z<m.nz;++z) { const auto i=std::size_t(m.at(x,y,z)); const double f=m.fill[i]; net.more[i]=over && sum>0 ? top*f*f/sum : 0; } }
        if (last && !bestFill.empty()) { m.fill=bestFill; m.stuff=bestStuff; } net.solve(last ? 500 : turn ? 90 : 200); hours=worst=cracked=0; std::vector<float> borne(all,0.f), need(all,0.f), next(all,0.f); double kgs=0;
        // Stuff that hardly holds a pull cracks there and is no use: it goes, and the way of the weight bends until it is pressed all over.
        for (std::size_t i=0;i<all;++i) if (m.fill[i]>0) { const auto p=net.hardest(int(i)); double best=1e300; int k=0; for (int a=0;a<int(s.have.size());++a) { const auto& h=s.have[std::size_t(a)]; const double f=detail::takes(h,p[1]), t=1.5*p[0]/h.pull, bad=std::max(0.,t-1), v=t>1 ? std::max(f,.02)*(1/(1+3*bad)) : std::max(f,t), cost=std::max(f,std::min(t,1.))*h.dense*h.hours*(1+(std::max(f,t)>1 ? 1e6*(std::max(f,t)-1) : 0)); if (cost<best) { best=cost; k=a; need[i]=float(std::max(v,h.least/c)); borne[i]=float(v); } }
            m.stuff[i]=std::uint8_t(k); const auto& h=s.have[std::size_t(k)]; const double kg=m.fill[i]*c*c*c*h.dense; m.load[i]=float(detail::takes(h,p[1])/m.fill[i]); worst=std::max(worst,double(m.load[i])); if (1.5*p[0]/h.pull>1) cracked+=kg; hours+=kg*h.hours; kgs+=kg; }
        // The floor, the snow and the storm are the same on every side, so what four mirrored places bear is one number; only the rounding of the sums would tell them apart.
        for (int z=0;z<m.nz;++z) for (int y=0;y<(m.ny+1)/2;++y) for (int x=0;x<(m.nx+1)/2;++x) { const std::array<std::size_t,4> k{std::size_t(m.at(x,y,z)),std::size_t(m.at(m.nx-1-x,y,z)),std::size_t(m.at(x,m.ny-1-y,z)),std::size_t(m.at(m.nx-1-x,m.ny-1-y,z))}; float a=0, b=0; for (const auto i:k) { a+=need[i]/4; b+=borne[i]/4; } for (const auto i:k) if (m.fill[i]>0) { need[i]=a; borne[i]=b; m.stuff[i]=m.stuff[k[0]]; } }
        // The best so far is kept: what bears for the least work. Then the twentieth part that is least pressed or pulled goes, and the rest shares what it bore.
        if (last) break;
        if (const double cost=hours*(1+20*std::max(0.,worst-1.1)+3*cracked/std::max(kgs,1.));turn>turns/5 && turn%4==0 && cost<low_) { low_=cost; bestFill=m.fill; bestStuff=m.stuff; }
        float least=0; const bool cut=turn>turns/6 && turn%4==0 && hours<3*low_ && worst<1.6 && cracked<.08*kgs; if (cut) { std::vector<float> v; for (std::size_t i=0;i<all;++i) if (m.fill[i]>0) v.push_back(borne[i]); const auto at=v.begin()+std::ptrdiff_t(v.size()*.16); std::nth_element(v.begin(),at,v.end()); least=*at; }
        for (int z=0;z<m.nz;++z) for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { const auto i=std::size_t(m.at(x,y,z)); if (!(m.fill[i]>0)) continue; double sum=0; int k=0; for (const auto& v:{std::array{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}) { const int X=x+v[0], Y=y+v[1], Z=z+v[2]; if (X<0 || Y<0 || Z<0 || X>=m.nx || Y>=m.ny || Z>=m.nz || !(m.fill[std::size_t(m.at(X,Y,Z))]>0)) continue; ++k; sum+=need[std::size_t(m.at(X,Y,Z))]; }
            const double soft=.35*(1-double(turn)/turns), want=std::min(1.,k ? need[i]*(1-soft)+soft*sum/k : need[i]), was=m.fill[i]; const double now=std::clamp(was+(want-was)*.6,was*.5,was*2.5+.001); next[i]=float(now); }
        for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { int top_=-1; float most=0; for (int z=0;z<m.nz;++z) { const auto i=std::size_t(m.at(x,y,z)); if (next[i]>most) { most=next[i]; top_=z; } } const bool over=x>=edge && y>=edge && x<m.nx-edge && y<m.ny-edge; for (int z=0;z<m.nz;++z) { const auto i=std::size_t(m.at(x,y,z)); m.fill[i]=cut && borne[i]<least && !(over && z==top_) ? 0 : next[i]; } }
        // What touches nothing that stands on the ground is gone.
        std::vector<std::uint8_t> seen(all,0); std::vector<int> trail; for (int i=0;i<m.nx*m.ny;++i) if (m.fill[std::size_t(i)]>0) { seen[std::size_t(i)]=1; trail.push_back(i); } for (std::size_t g=0;g<trail.size();++g) { const int i=trail[g], x=i%m.nx, y=i/m.nx%m.ny, z=i/(m.nx*m.ny); for (int dz=-1;dz<2;++dz) for (int dy=-1;dy<2;++dy) for (int dx=-1;dx<2;++dx) if (std::abs(dx)+std::abs(dy)+std::abs(dz)<3 && net.full(x+dx,y+dy,z+dz)) { const int j=m.at(x+dx,y+dy,z+dz); if (!seen[std::size_t(j)]) { seen[std::size_t(j)]=1; trail.push_back(j); } } } for (std::size_t i=0;i<all;++i) if (!seen[i]) m.fill[i]=0; }
    auto& o=m.sum; o={}; o.bears=hours*rate; o.worst=worst; o.m2=q.wide*q.deep; for (std::size_t i=0;i<all;++i) if (m.fill[i]>0) { ++o.cells; o.kg+=m.fill[i]*c*c*c*s.have[m.stuff[i]].dense; o.high=std::max(o.high,(double(i/std::size_t(m.nx*m.ny))+1)*c); } o.cracked=cracked/std::max(o.kg,1.); return m;
}

/// Room for many who all want to hear and see the same: nobody sits farther out than he must, so the floor is a disc. Over it a shell no thicker than its load, its own weight and its
/// bowing in ask for, bent as a net hangs, only upwards; round its foot a hoop that is pulled. How steep it is and how high its foot stands is what costs the least.
struct Hall { double radius=0, foot=0, rise=0, thick=0, hoop=0, kg=0, hours=0; int seats=0, doors=0; Kind shell=Kind::Concrete; double top() const { return foot+rise; } double high(double r) const { return foot+rise*(1-r*r/(radius*radius)); } };
inline Hall hall(const Site& s, int seats, double each=.9, double livePa=1600, double minutes=8) {
    Hall best; best.hours=1e300; const double a=std::sqrt(seats*each/shelter::kPi), pi=shelter::kPi, wind=.5*s.airDense*s.stormMps*s.stormMps; if (s.have.empty()) return {};
    for (const auto& h:s.have) for (const auto& t:s.have) if (t.pull>t.press*.5) for (int i=1;i<=60;++i) for (const double foot:{1.6,2.2,3.,4.,6.}) {
        const double f=a*i/60., wall=foot*s.tallM, R=a*a/(2*f), way=std::sqrt(1+4*f*f/(a*a)); double thick=h.least, q=0; bool ok=true; for (int k=0;k<40;++k) { q=livePa+wind*std::min(1.,f/a)+thick*h.dense*s.gravity*(1+way)/2; const double thrust=q*a*a/(4*f)*way, crush=detail::safe(h)*thrust/h.press, bows=R*std::sqrt(2*q/(.24*h.stiff*1e9)); thick=std::max({h.least,crush,bows}); if (thick>a/8) { ok=false; break; } } if (!ok) continue;
        const double pull=q*a*a/(4*f)*a, hoop=1.5*pull/t.pull, area=pi*a/(6*f*f)*((a*a+4*f*f)*std::sqrt(a*a+4*f*f)-a*a*a), stands=std::max(h.least,detail::safe(h)*q*a/2/h.press+wall/25), kg=area*thick*h.dense+2*pi*a*wall*stands*h.dense, hours=kg*h.hours+2*pi*a*hoop*t.dense*t.hours+(area+2*pi*a*wall)*(s.face+s.cover.hours*s.cover.dense*.045);
        if (hours<best.hours) { best={a,wall,f,thick,hoop,kg+2*pi*a*hoop*t.dense,hours,seats,0,h.kind}; } }
    best.doors=std::max(2,int(std::ceil(seats/(minutes*60*1.3*2.2)))); return best;      // everybody is out before the smoke is in: one and a third a second through a metre
}
} // namespace aiverse::genesis::tall
