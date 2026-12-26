#pragma once
// GENESIS, how a body of cells gives under a load: bricks of eight nodes on a grid, each with a stiffness of its own, some nodes held fast. It knows nothing of what
// the cells are: a house, a hull, a bone, the spoke of a ring. Who asks sets the stiffness and the forces, gets the shifts back and from them the stress of each cell.
//
//   elastic::Solid b; b.shape(nx,ny,nz);                        // cells; everything empty and free
//   b.stiff[b.cell(x,y,z)]=float(E*side);                       // N/m; 0: no matter there
//   b.held[b.node(x,y,z)]=1; b.ready();                         // after the last change of stiffness or of what is held
//   elastic::Field F=b.field(), u=b.field(); F[b.node(x,y,z)+axis*b.nodes]=...;
//   b.solve(F,u,400);                                           // starts from the u it is given: after a small change few turns are enough
//   b.strains(u,w,[&](std::size_t cell, const elastic::Strains& a, const elastic::Strains& b) { ... });      // of two loads at once, four cells in a row; b.stiff[cell+k] says which are there
//
// Why it is quick. A cube looks the same in three mirrors, so in sums and differences over its corners the 24 x 24 numbers of its stiffness fall apart into eight
// little tables of 3 x 3. Four bricks of a row go at once, and rows without matter are skipped. The width of four is fixed and no two roundings are ever merged into one
// (build with -ffp-contract=off), so a phone, a browser and a computer get the same bits.
//
// Poisson's ratio is .2 for everything; small shifts, no cracks. No engine, no files.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace aiverse::genesis::elastic {

// ---- Four numbers at once -----------------------------------------------------------------------------------------------------------------------------
#if defined(__GNUC__) || defined(__clang__)
typedef float Four __attribute__((vector_size(16)));
inline Four four(float a) { return Four{a,a,a,a}; }
#else
struct Four { float v[4]; float operator[](int i) const { return v[i]; } };
inline Four four(float a) { return {{a,a,a,a}}; }
inline Four operator+(const Four& a, const Four& b) { return {{a.v[0]+b.v[0],a.v[1]+b.v[1],a.v[2]+b.v[2],a.v[3]+b.v[3]}}; }
inline Four operator-(const Four& a, const Four& b) { return {{a.v[0]-b.v[0],a.v[1]-b.v[1],a.v[2]-b.v[2],a.v[3]-b.v[3]}}; }
inline Four operator*(const Four& a, const Four& b) { return {{a.v[0]*b.v[0],a.v[1]*b.v[1],a.v[2]*b.v[2],a.v[3]*b.v[3]}}; }
inline Four& operator+=(Four& a, const Four& b) { return a=a+b; }
#endif
inline Four load(const float* p) { Four a; std::memcpy(&a,p,sizeof a); return a; }
inline void store(float* p, const Four& a) { std::memcpy(p,&a,sizeof a); }
inline Four root(const Four& a) { return Four{std::sqrt(a[0]),std::sqrt(a[1]),std::sqrt(a[2]),std::sqrt(a[3])}; }
inline double sum(const Four& a) { return double(a[0])+a[1]+a[2]+a[3]; }

// ---- One brick ----------------------------------------------------------------------------------------------------------------------------------------
inline constexpr double kNu=.2;
/// Side 1, stiffness 1. k: forces from shifts, 3*node+axis, the bits of a node are its x, y, z. part[s]: the same in sums and differences over the corners; s says in
/// which mirrors a set changes its sign, and axis a of set s is the sum with the signs s^(1<<a).
struct Brick { double k[24][24]{}; float part[8][3][3]{};
    Brick() {
        constexpr double a=1/((1+kNu)*(1-2*kNu)); double D[6][6]{}; for (int i=0;i<3;++i) for (int j=0;j<3;++j) D[i][j]=a*(i==j ? 1-kNu : kNu); for (int i=3;i<6;++i) D[i][i]=a*(1-2*kNu)/2;
        const double g[2]{.5-.28867513459481287,.5+.28867513459481287};
        for (int i=0;i<8;++i) {
            const double at[3]{g[i&1],g[i>>1&1],g[i>>2]}; double B[6][24]{};
            for (int n=0;n<8;++n) { double q[3], s[3], d[3]; for (int j=0;j<3;++j) { const bool on=n>>j&1; q[j]=on ? at[j] : 1-at[j]; s[j]=on ? 1 : -1; } d[0]=s[0]*q[1]*q[2]; d[1]=s[1]*q[0]*q[2]; d[2]=s[2]*q[0]*q[1]; const int c=3*n; for (int j=0;j<3;++j) B[j][c+j]=d[j]; B[3][c]=d[1]; B[3][c+1]=d[0]; B[4][c+1]=d[2]; B[4][c+2]=d[1]; B[5][c]=d[2]; B[5][c+2]=d[0]; }
            for (int r=0;r<24;++r) for (int c=0;c<24;++c) for (int p=0;p<6;++p) for (int q=0;q<6;++q) k[r][c]+=B[p][r]*D[p][q]*B[q][c]/8;
        }
        const auto sign=[](int m, int n) { int b=m&n; b^=b>>2; b^=b>>1; return b&1 ? -1. : 1.; };
        for (int s=0;s<8;++s) for (int a=0;a<3;++a) for (int b=0;b<3;++b) { double v=0; for (int m=0;m<8;++m) for (int n=0;n<8;++n) v+=sign(s^(1<<a),m)*sign(s^(1<<b),n)*k[3*m+a][3*n+b]; v/=64; part[s][a][b]=float(std::fabs(v)<1e-12 ? 0 : v); }
    } };
inline const Brick& brick() { static const Brick b; return b; }
/// Sums and differences over the eight corners, there and (but for a factor of 8) back.
inline void fold(Four (&v)[8]) {
    const Four a0=v[0]+v[1], a1=v[0]-v[1], a2=v[2]+v[3], a3=v[2]-v[3], a4=v[4]+v[5], a5=v[4]-v[5], a6=v[6]+v[7], a7=v[6]-v[7], b0=a0+a2, b2=a0-a2, b1=a1+a3, b3=a1-a3, b4=a4+a6, b6=a4-a6, b5=a5+a7, b7=a5-a7;
    v[0]=b0+b4; v[4]=b0-b4; v[1]=b1+b5; v[5]=b1-b5; v[2]=b2+b6; v[6]=b2-b6; v[3]=b3+b7; v[7]=b3-b7;
}

/// How much a cell is stretched: slope[i][j] of the shift along i on the way along j, in its middle (times its side); bend[i][j][k]: how much more of it at the side
/// towards +k. At side -k it is as much less; there is nothing where j==k.
struct Strains { Four slope[3][3], bend[3][3][3];
    /// Stress over (stiffness/side) in the middle (end 0) or in the middle of a side: end -1 or 1 of axis k; more, where a thin sheet in the cell bends sharper than the cell. xx yy zz xy yz zx.
    void stress(int k, const Four& e, Four (&t)[6]) const { constexpr double a=1/((1+kNu)*(1-2*kNu)), l=a*kNu, g=a*(1-2*kNu)/2; Four v[3][3]; const Four L=four(float(l)), G=four(float(g)); for (int i=0;i<3;++i) for (int j=0;j<3;++j) v[i][j]=j!=k ? slope[i][j]+e*bend[i][j][k] : slope[i][j]; const Four all=(v[0][0]+v[1][1]+v[2][2])*L, two=G+G; t[0]=all+two*v[0][0]; t[1]=all+two*v[1][1]; t[2]=all+two*v[2][2]; t[3]=G*(v[0][1]+v[1][0]); t[4]=G*(v[1][2]+v[2][1]); t[5]=G*(v[0][2]+v[2][0]); } };

// ---- The body -----------------------------------------------------------------------------------------------------------------------------------------
/// Three numbers for each node: all along x, then all along y, then all along z.
using Field=std::vector<float>;
struct Solid {
    int nx=0, ny=0, nz=0, wide=0; std::size_t nodes=0; std::vector<float> stiff; std::vector<std::uint8_t> held;
    std::size_t cell(int x, int y, int z) const { return (std::size_t(z)*std::size_t(ny+1)+std::size_t(y))*std::size_t(wide)+std::size_t(x); }      // cells and nodes are numbered alike: a cell has the number of its lowest corner
    std::size_t node(int x, int y, int z) const { return cell(x,y,z); }
    void shape(int x, int y, int z) { nx=x; ny=y; nz=z; wide=(x+3)/4*4+4; nodes=std::size_t(wide)*std::size_t(y+1)*std::size_t(z+1); stiff.assign(nodes,0); held.assign(nodes,0); }
    Field field() const { return Field(nodes*3,0.f); }
    /// Finds the rows that have matter and what each node resists with.
    void ready() {
        rows_.clear(); lines_.clear(); inv_.assign(nodes,0); any_.assign(std::size_t(ny+1)*std::size_t(nz+1),{1<<30,0}); const float own=float(brick().k[0][0]);
        for (int z=0;z<nz;++z) for (int y=0;y<ny;++y) { int a=nx, b=0; const std::size_t at=cell(0,y,z); for (int x=0;x<nx;++x) if (stiff[at+std::size_t(x)]>0) { a=std::min(a,x); b=x+1; for (int n=0;n<8;++n) inv_[node(x+(n&1),y+(n>>1&1),z+(n>>2))]+=stiff[at+std::size_t(x)]*own; } if (a>=b) continue; a&=~3; rows_.push_back({at,a,b}); for (int n=0;n<4;++n) { auto& l=any_[std::size_t((z+(n>>1))*(ny+1)+y+(n&1))]; l[0]=std::min(l[0],a); l[1]=std::max(l[1],b+1); } }
        for (std::size_t i=0;i<any_.size();++i) if (any_[i][1]) lines_.push_back({i*std::size_t(wide),any_[i][0],any_[i][1]});
        free_.assign(nodes,0); for (std::size_t i=0;i<nodes;++i) { if (held[i] || inv_[i]<=0) inv_[i]=0; else { free_[i]=1; inv_[i]=1/inv_[i]; } }
    }
    /// Forces that go with shifts, on all nodes.
    void times(const Field& in, Field& out) const {
        const auto& B=brick(); for (int j=0;j<3;++j) for (const auto& l:lines_) for (int x=l.from;x<l.to;x+=4) store(&out[l.at+std::size_t(j)*nodes+std::size_t(x)],four(0));      // whole fours, or what lay there before gets in
        std::size_t go[8]; corners(go); 
        // The eight tables have six different numbers in all: a cube is also the same with its axes changed about.
        const Four c0=four(B.part[0][0][0]-B.part[0][0][1]), c1=four(B.part[0][0][1]), s0=four(B.part[1][1][1]), s1=four(B.part[1][1][2]), t0=four(B.part[3][0][0]), t1=four(B.part[3][2][2]), e0=four(B.part[7][0][0]-B.part[7][0][1]), e1=four(B.part[7][0][1]);
        for (const auto& row:rows_) for (int x=row.from;x<row.to;x+=4) {
            const std::size_t at=row.at+std::size_t(x); const Four E=load(&stiff[at]); if (!(E[0]>0 || E[1]>0 || E[2]>0 || E[3]>0)) continue;
            Four v[3][8], o[3][8]; for (int j=0;j<3;++j) { const float* p=&in[at+std::size_t(j)*nodes]; for (int n=0;n<8;++n) v[j][n]=load(p+go[n]); fold(v[j]); }
            const Four C0=c0*E, C1=c1*E, S0=s0*E, S1=s1*E, T0=t0*E, T1=t1*E, E0=e0*E, E1=e1*E, all=(v[0][1]+v[1][2]+v[2][4])*C1, twist=(v[0][6]+v[1][5]+v[2][3])*E1; o[0][0]=o[1][0]=o[2][0]=four(0);      // to move without a change of shape costs nothing
            o[0][1]=all+v[0][1]*C0; o[1][2]=all+v[1][2]*C0; o[2][4]=all+v[2][4]*C0; o[0][6]=twist+v[0][6]*E0; o[1][5]=twist+v[1][5]*E0; o[2][3]=twist+v[2][3]*E0;
            o[1][3]=v[1][3]*S0+v[2][5]*S1; o[2][5]=v[2][5]*S0+v[1][3]*S1; o[0][3]=v[0][3]*S0+v[2][6]*S1; o[2][6]=v[2][6]*S0+v[0][3]*S1; o[0][5]=v[0][5]*S0+v[1][6]*S1; o[1][6]=v[1][6]*S0+v[0][5]*S1;
            o[0][2]=o[1][1]=(v[0][2]+v[1][1])*T0; o[0][4]=o[2][1]=(v[0][4]+v[2][1])*T0; o[1][4]=o[2][2]=(v[1][4]+v[2][2])*T0; o[2][7]=v[2][7]*T1; o[1][7]=v[1][7]*T1; o[0][7]=v[0][7]*T1;
            for (int j=0;j<3;++j) { fold(o[j]); float* p=&out[at+std::size_t(j)*nodes]; for (int n=0;n<8;++n) store(p+go[n],load(p+go[n])+o[j][n]); }
        }
    }
    /// Shifts under the forces F, from the shifts u it is given: conjugate gradients, at most `turns`, until what is left of the forces is `rest` of them. Returns the turns. stop(turns done): true to give up.
    int solve(const Field& F, Field& u, int turns, double rest=.00316) { return solve(F,u,turns,rest,[](int) { return false; }); }
    template<class Stop> int solve(const Field& F, Field& u, int turns, double rest, Stop&& stop) { begin(F,u,rest); while (way_.t<turns && !over()) { if ((way_.t && stop(way_.t)) || !turn(u)) break; } return way_.t; }
    /// The same turn by turn, for who has to do other things in between: begin(F,u,rest); while (!over() && turn(u)) {}. The numbers are those of solve() to the last bit; F is not needed any more.
    void begin(const Field& F, Field& u, double rest=.00316) {
        way_={}; r_.resize(nodes*3); d_.resize(nodes*3); q_.resize(nodes*3); std::fill(d_.begin(),d_.end(),0.f); double all=0; double& rz=way_.rz; double& rr=way_.rr;
        lines([&](std::size_t i, std::size_t n) { Four a=four(0); for (std::size_t k=0;k<n;k+=4) { const Four f=load(&free_[i%nodes+k]); store(&u[i+k],load(&u[i+k])*f); const Four p=load(&F[i+k])*f; a+=p*p; } all+=sum(a); }); if (all<=0) { std::fill(u.begin(),u.end(),0.f); return; }
        times(u,q_); lines([&](std::size_t i, std::size_t n) { Four a=four(0), b=four(0); for (std::size_t k=0;k<n;k+=4) { const Four r=(load(&F[i+k])-load(&q_[i+k]))*load(&free_[i%nodes+k]), d=r*load(&inv_[i%nodes+k]); store(&r_[i+k],r); store(&d_[i+k],d); a+=r*d; b+=r*r; } rz+=sum(a); rr+=sum(b); });
        if (!(rr<1e30*all)) { std::fill(u.begin(),u.end(),0.f); begin(F,u,rest); return; }      // it flew apart before: from the beginning
        way_.enough=rest*rest*all;
    }
    bool over() const { return !(way_.rz>0 && way_.rr>=way_.enough); }
    int turned() const { return way_.t; }
    bool turn(Field& u) {
        double& rz=way_.rz; double& rr=way_.rr; times(d_,q_); double dq=0; lines([&](std::size_t i, std::size_t n) { Four a=four(0); for (std::size_t k=0;k<n;k+=4) a+=load(&d_[i+k])*load(&q_[i+k]); dq+=sum(a); }); if (dq<=0) return false;
        const Four step=four(float(rz/dq)); double next=0; rr=0; lines([&](std::size_t i, std::size_t n) { Four a=four(0), b=four(0); for (std::size_t k=0;k<n;k+=4) { const Four q=load(&q_[i+k])*load(&free_[i%nodes+k]), r=load(&r_[i+k])-step*q, z=r*load(&inv_[i%nodes+k]); store(&u[i+k],load(&u[i+k])+step*load(&d_[i+k])); store(&r_[i+k],r); store(&q_[i+k],z); a+=r*z; b+=r*r; } next+=sum(a); rr+=sum(b); });
        const Four w=four(float(next/rz)); rz=next; lines([&](std::size_t i, std::size_t n) { for (std::size_t k=0;k<n;k+=4) store(&d_[i+k],load(&q_[i+k])+w*load(&d_[i+k])); }); ++way_.t; return true;
    }
    /// call(number of a cell, its strains and those of the three to its right under u, the same under w) wherever there is matter in one of the four.
    template<class Call> void strains(const Field& u, const Field& w, Call&& call) const {
        std::size_t go[8]; corners(go); const Four quarter=four(.25f); const auto of=[&](const Field& f, std::size_t at, Strains& s) { for (int i=0;i<3;++i) { Four v[8]; const float* p=&f[at+std::size_t(i)*nodes]; for (int n=0;n<8;++n) v[n]=load(p+go[n]); fold(v); for (int j=0;j<3;++j) { s.slope[i][j]=four(0)-v[1<<j]*quarter; for (int k=0;k<3;++k) s.bend[i][j][k]=j==k ? four(0) : v[1<<j|1<<k]*quarter; } } };
        for (const auto& row:rows_) for (int x=row.from;x<row.to;x+=4) { const std::size_t at=row.at+std::size_t(x); const float* E=&stiff[at]; if (!(E[0]>0 || E[1]>0 || E[2]>0 || E[3]>0)) continue; Strains a, b; of(u,at,a); of(w,at,b); call(at,a,b); }
    }
private:
    struct Row { std::size_t at; int from, to; }; std::vector<Row> rows_, lines_; std::vector<std::array<int,2>> any_; std::vector<float> inv_, free_; Field r_, d_, q_; struct Way { double rz=0, rr=0, enough=0; int t=0; } way_;
    void corners(std::size_t (&go)[8]) const { for (int n=0;n<8;++n) go[n]=std::size_t(n&1)+std::size_t(n>>1&1)*std::size_t(wide)+std::size_t(n>>2)*std::size_t(wide)*std::size_t(ny+1); }
    template<class Call> void lines(Call&& call) const { for (std::size_t j=0;j<3;++j) for (const auto& l:lines_) call(l.at+j*nodes+std::size_t(l.from),std::size_t(l.to-l.from+3)/4*4); }
};
} // namespace aiverse::genesis::elastic
