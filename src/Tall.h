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
    double landHours=0;                                   // of a m2 taken up, a year
    double roomM2=25, trips=4, effort=4;                  // floor for one, ways out and back a day, water and food too; how much worse an hour on stairs is than one on the flat
    double wayM2=0;                                       // of open ground that one person going about keeps busy in the thickest hour
    double stairMps=.22, liftMps=0, liftHoursJ=0;         // how fast one climbs; a machine, if they have it, and hours for a joule
    double wearYears=60, patience=.05; double clear=0;    // patience: share of what was spent that counts every year; clear: metres of open floor wanted, 0 none
};
struct Sum { double net=0, floor=0, climb=0, shell=0, land=0, bears=0; double openM2=0, wantM2=0, cracked=0; double m2=0, high=0, kg=0, worst=0, foot=0; int cells=0; };
struct Tall { int nx=0, ny=0, nz=0; double c=4; std::vector<std::uint8_t> use, stuff; std::vector<float> fill, load; Sum sum; int turns=0; int at(int x, int y, int z) const { return (z*ny+y)*nx+x; } };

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
inline double takes(const Stuff& q, double pa) { return std::max(1.5*pa/q.press,std::sqrt(1.5*std::max(pa,0.)/(7.8*q.stiff*1e9))); }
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


inline Tall grow(const Site& s, std::uint64_t seed=1, int turns=160) {
    Tall m; m.nx=s.wide; m.ny=s.deep; m.nz=s.high; m.c=s.c; const std::size_t all=std::size_t(m.nx*m.ny*m.nz); m.use.assign(all,0); m.stuff.assign(all,0); m.fill.assign(all,0.f); m.load.assign(all,0.f); if (s.have.empty()) return m;
    std::uint64_t dice=seed*0x9e3779b97f4a7c15ull+1; const auto luck=[&] { dice^=dice<<13; dice^=dice>>7; dice^=dice<<17; return double(dice>>11)*0x1p-53; };
    const double c=s.c, rate=s.patience+1/s.wearYears, floors=s.c/(1.85*s.tallM), area=floors*c*c, people=area/s.roomM2; detail::Net net(s,m);
    const double skin=s.cover.dense*s.cover.hours*.045*rate+s.face*rate, slab=(300*s.cover.hours+s.fit)*rate;      // hours a year for a m2 of shell and of floor
    // One who climbs: up at his own pace, or in a box that needs its shaft. Down is half the trouble.
    const auto climb=[&](double z) { const double walk=1.5*s.effort*z/s.stairMps/3600, ride=s.liftMps>0 ? (30+2*z/s.liftMps)/3600+2*(s.kg*4)*s.gravity*z*s.liftHoursJ : 1e9; return people*s.trips*365*std::min(walk,ride); };
    const auto shaft=[&](double z) { return s.liftMps>0 && z>c*3 ? 1-std::min(.6,.05+z*.00035) : .92; };      // of the floor below, what ways up leave
    const auto in=[&](int x, int y, int z) { return x>=0 && y>=0 && z>=0 && x<m.nx && y<m.ny && z<m.nz; };
    const auto lived=[&](int x, int y, int z) { return in(x,y,z) && m.use[std::size_t(m.at(x,y,z))]; };
    // Day comes along rays from all over the sky, round and round over neighbours that build alike. A floor lets little of it through, a room some. What a cell takes from others, or
    // would take, is summed along the same rays: so everyone who builds knows what light he costs the rest.
    struct Ray { std::vector<std::array<int,4>> way; double part; }; std::vector<Ray> rays; { double all=0; for (const double up:{12.,32.,60.,88.}) for (int a=0;a<8;++a) { if (up>80 && a) continue; const double h=(a+.13)*shelter::kPi/4, e=up*shelter::kPi/180, d[3]{dmath::cos(h)*dmath::cos(e),dmath::sin(h)*dmath::cos(e),dmath::sin(e)}; Ray q; q.part=up>80 ? .1 : dmath::cos(e)*(.45+.55*dmath::sin(e)); all+=q.part; double t[3]; int at[3]{}; for (int k=0;k<3;++k) t[k]=.5/std::max(std::fabs(d[k]),1e-9);
        for (int n=0;n<70;++n) { const int k=t[0]<t[1] ? (t[0]<t[2] ? 0 : 2) : t[1]<t[2] ? 1 : 2; t[k]+=1/std::max(std::fabs(d[k]),1e-9); at[k]+=d[k]>0 ? 1 : -1; q.way.push_back({at[0],at[1],at[2],k==2}); } rays.push_back(std::move(q)); } for (auto& q:rays) q.part/=all; }
    std::vector<float> light(all,0.f), costs(all,0.f); const float room=float(dmath::exp(-c/(3.2*1.85*s.tallM))), slab_=.04f;
    const auto shine=[&] { std::fill(costs.begin(),costs.end(),0.f); std::array<int,70> at; std::array<float,70> lets; for (int z=0;z<m.nz;++z) for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { const auto i=std::size_t(m.at(x,y,z)); double got=0; std::array<float,32> of{}; const bool on=m.use[i];
            for (int pass=0;pass<1+on;++pass) { const double one=pass ? area*s.floorHours*(1-s.dark)*3.2*dmath::exp(-3.2*got) : 0; for (std::size_t q=0;q<rays.size();++q) { const auto& ray=rays[q]; float l=1; int n=0; if (pass && of[q]<.03f) continue;
                for (const auto& v:ray.way) { const int Z=z+v[2]; if (Z>=m.nz) break; int X=(x+v[0])%m.nx, Y=(y+v[1])%m.ny; X+=X<0 ? m.nx : 0; Y+=Y<0 ? m.ny : 0; const int j=m.at(X,Y,Z); const float t=v[3] ? slab_ : room; if (m.use[std::size_t(j)]) l*=t; if (pass) { at[std::size_t(n)]=j; lets[std::size_t(n++)]=t; } if (l<.004f) break; }
                if (!pass) { of[q]=l; got+=ray.part*l; } else for (int k=0;k<n;++k) { const auto j=std::size_t(at[std::size_t(k)]); costs[j]+=float(one*ray.part*l*(m.use[j] ? 1/lets[std::size_t(k)]-1 : 1-lets[std::size_t(k)])); } } }
            light[i]=float(1-dmath::exp(-3.2*got)); } };
    const auto worth=[&](int x, int y, int z) { const double z_=(z+.5)*c, l=light[std::size_t(m.at(x,y,z))]; return area*s.floorHours*(s.dark+(1-s.dark)*l)*shaft(z_)-climb(z*c)-area*slab; };
    const auto shell=[&](int x, int y, int z) { int k=0; k+=!lived(x+1,y,z); k+=!lived(x-1,y,z); k+=!lived(x,y+1,z); k+=!lived(x,y-1,z); k+=!lived(x,y,z+1); k+=z && !lived(x,y,z-1); return k*c*c*skin; };
    // The ground below is paid once, whatever stands over it; what only hangs over it takes half its sky.
    const auto foot=[&](int x, int y) { if (net.full(x,y,0)) return 1.; for (int z=1;z<m.nz;++z) if (m.use[std::size_t(m.at(x,y,z))]) return .5; return 0.; };
    // It starts as lumps of any width and height, thrown at random: from bare ground, one floor at a time, nobody would ever find that a second one pays.
    for (int k=0, most=std::max(3,m.nx*m.ny/40);k<most;++k) { const int w=2+int(luck()*5), d=2+int(luck()*5), h=1+int(luck()*m.nz*.8), x0=int(luck()*m.nx), y0=int(luck()*m.ny); for (int z=0;z<h;++z) for (int y=y0;y<y0+d && y<m.ny;++y) for (int x=x0;x<x0+w && x<m.nx;++x) { const auto i=std::size_t(m.at(x,y,z)); m.use[i]=1; m.fill[i]=.02f; } }
    std::vector<std::pair<double,int>> best; std::vector<std::uint8_t> seen(all); std::vector<int> trail; double price=0, way=slab*c*c;          // of a cell of open ground; where it gets dearer than a deck over it, they build the deck
    const int first=40;
    const auto held=[&] { std::fill(seen.begin(),seen.end(),std::uint8_t(0)); trail.clear(); for (int i=0;i<m.nx*m.ny;++i) if (m.use[std::size_t(i)] || m.fill[std::size_t(i)]>0) { seen[std::size_t(i)]=1; trail.push_back(i); }
        for (std::size_t k=0;k<trail.size();++k) { const int i=trail[k], x=i%m.nx, y=i/m.nx%m.ny, z=i/(m.nx*m.ny); const int d[6][3]{{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}; for (auto& v:d) if (net.full(x+v[0],y+v[1],z+v[2])) { const int j=m.at(x+v[0],y+v[1],z+v[2]); if (!seen[std::size_t(j)]) { seen[std::size_t(j)]=1; trail.push_back(j); } } } for (std::size_t i=0;i<all;++i) if (!seen[i]) { m.use[i]=0; m.fill[i]=0; } };
    /// Every cell gets the matter its load takes, of the stuff that does it with the least work, room it takes away counted.
    const auto size=[&](double step) { double worst=0, hours=0, joules=0; for (std::size_t i=0;i<all;++i) if (m.use[i] || m.fill[i]>0) { const auto p=net.hardest(int(i)); double least=1e300, need=0; int k=0; for (int q=0;q<int(s.have.size());++q) { const auto& h=s.have[std::size_t(q)]; const double f=std::max(1.5*p[0]/h.pull,detail::takes(h,p[1])), cost=f*c*c*c*h.dense*h.hours*rate+(m.use[i] ? std::min(f,2.)*area*s.floorHours : 0)+(f>.7 ? 1e9*(f-.7) : 0); if (cost<least) { least=cost; k=q; need=f; } }
            m.load[i]=float(m.stuff[i]==k ? need/std::max(double(m.fill[i]),1e-6) : 1); worst=std::max(worst,need); const double was=m.fill[i], now=std::clamp(need,m.use[i] ? .004 : 0.,1.); m.stuff[i]=std::uint8_t(k); m.fill[i]=float(was+(now-was)*step); if (!m.use[i] && m.fill[i]<.003f) m.fill[i]=0; const auto& h=s.have[std::size_t(k)]; const double cost=m.fill[i]*c*c*c*h.dense*h.hours*rate; hours+=cost; { const double strong=std::max(h.press,h.pull); joules+=cost*2.25*h.dense*h.hours*rate*h.stiff*1e9/(strong*strong); } }
        price=hours>0 ? joules/hours : 0; return std::pair{hours,worst}; };
    for (int turn=0;turn<turns;++turn) { m.turns=turn+1;
        net.solve(turn<first ? 60 : 90); size(.6);
        const double t=double(turn)/turns, noise=.5*(1-t)*(1-t); best.clear(); const double w=net.weight(); int lives=0, open_=0; shine(); for (int i=0;i<m.nx*m.ny;++i) open_+=!m.use[std::size_t(i)]; { double p=0; for (const auto v:m.use) p+=v*people; const double miss=p*s.wayM2/(c*c)-open_; way=std::clamp(way*dmath::exp(.8*miss/(m.nx*m.ny)),1e-3*area*s.floorHours,2*slab*c*c); }
        for (int z=0;z<m.nz;++z) for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { const auto i=std::size_t(m.at(x,y,z)); const bool on=m.use[i]; lives+=on; int near=lived(x+1,y,z)+lived(x-1,y,z)+lived(x,y+1,z)+lived(x,y-1,z)+lived(x,y,z-1)+lived(x,y,z+1); if (!on && !near && (z || luck()>.004)) continue; if (on && near==6) continue;
            const double open=on ? 0 : 1; m.use[i]=0; const double land0=foot(x,y); m.use[i]=1; const double land1=foot(x,y), gain=worth(x,y,z); double faces=shell(x,y,z)-0; for (const auto& v:{std::array{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}}) if (lived(x+v[0],y+v[1],z+v[2])) faces-=c*c*skin; m.use[i]=std::uint8_t(on);
            // What it weighs, at the price of the place; a place in the air costs as the worst corner of it that hangs on something.
            double sinks=0; if (z) { sinks=-net.gives(0,x,y,z,2); if (sinks<=0) for (const auto& v:{std::array{1,0},{-1,0},{0,1},{0,-1}}) if (lived(x+v[0],y+v[1],z)) sinks=std::max(sinks,-1.5*net.gives(0,x,y,z,2)-1.5*net.gives(0,x+v[0],y+v[1],z,2)); } const double lean=std::fabs(net.gives(1,x,y,z,0))+std::fabs(net.gives(2,x,y,z,1)), bears=price*(w*sinks+net.push(z*c)*c*c*.25*lean);
            const double shade=costs[i];                                   // the day it takes from others
            const double over=m.fill[i]>=.7f && on ? area*s.floorHours*3 : 0, v=(gain-faces-bears-shade-over-(z ? 0 : way*(.5+.125*(4-lived(x+1,y,0)-lived(x-1,y,0)-lived(x,y+1,0)-lived(x,y-1,0))))-people*s.wayM2/(c*c)*way-(land1-land0)*c*c*s.landHours)/(area*s.floorHours)+noise*(luck()-.5); if (open>0 ? v>0 : v<0) best.push_back({std::fabs(v),int(i)}); }
        std::sort(best.begin(),best.end(),[](const auto& a, const auto& b) { return a.first!=b.first ? a.first>b.first : a.second<b.second; }); const std::size_t most=std::max<std::size_t>(4,std::size_t((lives+40)*(turn<turns/3 ? .10 : .10*dmath::pow((1-t)/.67,1.5)))); if (best.size()>most) best.resize(most); if (turn>=turns-8) best.clear();
        for (const auto& [v,i]:best) { auto& on=m.use[std::size_t(i)]; on^=1; auto& f=m.fill[std::size_t(i)]; if (on) f=std::max(f,.02f); else if (f<.01f) f=0; }
        // Where a cell bears more than it can be filled, matter may also stand beside and under it.
        for (int z=0;z<m.nz;++z) for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { const auto i=std::size_t(m.at(x,y,z)); if (m.fill[i]<.12f || turn>=turns-20) continue; for (const auto& v:{std::array{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,-1}}) if (in(x+v[0],y+v[1],z+v[2]) && !net.full(x+v[0],y+v[1],z+v[2]) && luck()<.15) m.fill[std::size_t(m.at(x+v[0],y+v[1],z+v[2]))]=.02f; }
        held(); }
    net.solve(300); shine(); const auto [hours,worst]=size(1); auto& o=m.sum; o.bears=hours; o.worst=worst; for (int z=0;z<m.nz;++z) for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) { const auto i=std::size_t(m.at(x,y,z)); o.kg+=m.fill[i]*c*c*c*s.have[m.stuff[i]].dense; if (net.full(x,y,z)) o.high=std::max(o.high,(z+1)*c); if (!m.use[i]) continue; ++o.cells; const double up=climb(z*c); o.climb+=up; o.floor+=(worth(x,y,z)+up); o.shell+=shell(x,y,z); o.m2+=area*(1-m.fill[i])*shaft((z+.5)*c); }
    for (int y=0;y<m.ny;++y) for (int x=0;x<m.nx;++x) o.foot+=foot(x,y)*c*c;
    for (int i=0;i<m.nx*m.ny;++i) o.openM2+=m.use[std::size_t(i)] ? 0 : c*c;
    o.wantM2=o.m2/s.roomM2*s.wayM2; o.land=o.foot*s.landHours; o.net=o.floor-o.climb-o.shell-o.land-o.bears; return m;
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
} // namespace aiverse::genesis::tall
