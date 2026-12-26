#pragma once
// GENESIS, a building as bays: rooms, open bays with only posts and struts in them, and nothing, in any order on a net of so many by so many by so many. An arch, a bridge, a court, steps, a room held out
// over the street or a whole house on legs are all among them, and none of them has a name here. The net may be drawn round, widen or narrow upwards, turn as it rises. Later.h says what a bay is worth.
//
//   bays::Heap h;  h.make(4,3,6);  h.set(i,j,k,bays::Room);  h.corner(i,j,k)      // metres, the midst of the net at 0,0
//   bays::Frame f(h);  f.load(node,down,x,y);  f.solve();  f.bars                   // what runs down, and sidewards in a storm from two sides, through every edge and brace of the bays
//   h.far(x,y,z)                                                                    // of the rooms as one skin, negative within
//
// Every bay is a box of bars: its edges, and the braces in its faces, for a wall bears along itself. The bars are asked as an elastic body, all at once (Cholesky, level by level), so a load finds its way
// round an opening by itself: over it matter is pressed like an arch, or under it pulled like a tie. Rough: joints turn freely, all bars are alike when the way of a load is sought.
#include "DetMath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace aiverse::genesis::bays {
enum Bay : std::uint8_t { Void, Room, Post };
inline constexpr int kWide=7, kHigh=20, kCells=kWide*kWide*kHigh;      // GIVEN(later-bays): a building is told by at most so many bays: what is finer belongs to rooms. By how long one is ready to look.
struct Heap {
    int nx=0, ny=0, nz=0; double c=6, h=3, round=0, dome=0, disc=0, grow=1, belly=0, twist=0; std::array<std::uint8_t,kCells> is{}; std::array<std::uint8_t,kHigh> more{}; std::array<std::array<std::uint8_t,kWide>,2> wider{};      // more, wider: by how many quarters of h and c a floor is higher and a row of bays wider than the least; call fit() after setting them. is: x first, then y, then z; of a fixed length, so that a plan can be sent as it is; c, h: how wide and high a bay; round, dome: 0 edges .. 1 as round as a bay allows, about and above; disc: 0 a square net .. 1 one drawn into a round; grow: width at the top against the foot; belly: so much wider half way up, below 0 a waist; twist: whole turns from foot to top
    bool uneven=false; std::array<double,kHigh+1> ups{}; std::array<std::array<double,kWide+1>,2> outs{};      // what fit() makes of more and wider: metres to a floor, bays of the least width to a row
    void fit() { uneven=false; ups[0]=0; for (int k=0;k<kHigh;++k) { const int m=k<nz ? more[std::size_t(k)] : 0; uneven=uneven || m; ups[std::size_t(k)+1]=ups[std::size_t(k)]+h*(1+.25*m); } for (std::size_t a=0;a<2;++a) { outs[a][0]=0; for (int i=0;i<kWide;++i) { const int m=i<(a ? ny : nx) ? wider[a][std::size_t(i)] : 0; uneven=uneven || m; outs[a][std::size_t(i)+1]=outs[a][std::size_t(i)]+1+.25*m; } } }
    /// Metres up to a floor, how high it is, and back; how wide a row of bays is against c, x: 0, y: 1.
    double up(double k) const { if (!uneven) return k*h; if (k<=0) return k*h*(1+.25*more[0]); if (k>=nz) return ups[std::size_t(nz)]+(k-nz)*h; const int i=int(k); return ups[std::size_t(i)]+(k-i)*(ups[std::size_t(i)+1]-ups[std::size_t(i)]); }
    double tall(int k) const { return uneven && k>=0 && k<nz ? h*(1+.25*more[std::size_t(k)]) : h; }
    double level(double z) const { if (!uneven) return z/h; if (z<=0) return z/(h*(1+.25*more[0])); if (z>=ups[std::size_t(nz)]) return nz+(z-ups[std::size_t(nz)])/h; int i=int(std::upper_bound(ups.begin(),ups.begin()+nz+1,z)-ups.begin())-1; i=std::clamp(i,0,nz-1); return i+(z-ups[std::size_t(i)])/(ups[std::size_t(i)+1]-ups[std::size_t(i)]); }
    double wide(int a, int i) const { const int n=a ? ny : nx; return uneven && i>=0 && i<n ? 1+.25*wider[std::size_t(a)][std::size_t(i)] : 1; }
    double across(int a) const { const int n=a ? ny : nx; return uneven ? outs[std::size_t(a)][std::size_t(n)] : n; }
    double row(int a, double i) const { const int n=a ? ny : nx; if (!uneven) return i; const auto& o=outs[std::size_t(a)]; if (i<=0) return i; if (i>=n) return o[std::size_t(n)]+i-n; const int k=int(i); return o[std::size_t(k)]+(i-k)*(o[std::size_t(k)+1]-o[std::size_t(k)]); }
    double unrow(int a, double x) const { const int n=a ? ny : nx; if (!uneven || x<=0) return x; const auto& o=outs[std::size_t(a)]; if (x>=o[std::size_t(n)]) return n+x-o[std::size_t(n)]; int k=0; while (k+1<n && x>=o[std::size_t(k)+1]) ++k; return k+(x-o[std::size_t(k)])/(o[std::size_t(k)+1]-o[std::size_t(k)]); }
    bool any() const { return nx>0; } std::size_t size() const { return std::size_t(nx*ny*nz); }
    void make(int x, int y, int z) { nx=x; ny=y; nz=z; is.fill(Void); more.fill(0); for (auto& w:wider) w.fill(0); uneven=false; }
    std::size_t at(int i, int j, int k) const { return std::size_t((k*ny+j)*nx+i); }
    std::uint8_t get(int i, int j, int k) const { return i<0 || j<0 || k<0 || i>=nx || j>=ny || k>=nz ? std::uint8_t(Void) : is[at(i,j,k)]; }
    bool room(int i, int j, int k) const { return get(i,j,k)==Room; }
    double scale(double k) const { const double u=std::clamp(k/std::max(nz,1),0.,1.); return 1+(grow-1)*u+belly*4*u*(1-u); }
    /// A place on the net, in bays from its corner, in metres from its midst at the foot.
    std::array<double,2> flat(double i, double j) const { const double X=across(0), Y=across(1), u=2*row(0,i)/X-1, v=2*row(1,j)/Y-1; if (std::max(std::fabs(u),std::fabs(v))>1) { const auto w=bend(u,v); return {w[0]*X*c*.5,w[1]*Y*c*.5}; } return {u*(1-disc+disc*std::sqrt(std::max(0.,1-v*v*.5)))*X*c*.5,v*(1-disc+disc*std::sqrt(std::max(0.,1-u*u*.5)))*Y*c*.5}; }
    std::array<double,3> corner(double i, double j, double k) const { const auto p=flat(i,j); const double g=scale(k), t=twist*k/std::max(nz,1)*6.283185307179586, a=dmath::cos(t), b=dmath::sin(t); return {g*(p[0]*a-p[1]*b),g*(p[0]*b+p[1]*a),up(k)}; }
    /// The square drawn into a round, both from -1 to 1, and how it changes: x, y, dx/du, dx/dv, dy/du, dy/dv. Past the edge it goes on as at the edge.
    std::array<double,6> bend(double u, double v) const { const double m=std::max({1.,std::fabs(u),std::fabs(v)}); u/=m; v/=m; const double p=std::sqrt(1-v*v*.5), q=std::sqrt(1-u*u*.5), a=1-disc+disc*p, b=1-disc+disc*q; return {m*u*a,m*v*b,a,-disc*u*v*.5/p,-disc*u*v*.5/q,b}; }
    /// Backwards. A ray from the midst meets the edge where v is so much of it; beyond it all is as at the edge, only larger.
    std::array<double,2> unbend(double X, double Y) const { const bool side=std::fabs(X)>=std::fabs(Y); const double A=std::max(std::fabs(X),std::fabs(Y)), B=std::min(std::fabs(X),std::fabs(Y)); if (A<1e-12) return {X,Y}; const double K=1-disc+disc*.70710678118654752; double w=B/A; for (int n=0;n<6;++n) { const double r=std::sqrt(1-w*w*.5); w=std::clamp(w-(w*K*A-B*(1-disc+disc*r))/(K*A+B*disc*w*.5/r),0.,1.); }
        const double m=A/(1-disc+disc*std::sqrt(1-w*w*.5)); double u=(X<0 ? -m : m)*(side ? 1 : w), v=(Y<0 ? -m : m)*(side ? w : 1); if (m>=1) return {u,v}; for (int n=0;n<8;++n) { const auto q=bend(u,v); const double e=X-q[0], f=Y-q[1]; if (e*e+f*f<1e-14) break; const double D=std::max(q[2]*q[5]-q[3]*q[4],1e-3); u=std::clamp(u+std::clamp((e*q[5]-f*q[3])/D,-.3,.3),-1.,1.); v=std::clamp(v+std::clamp((f*q[2]-e*q[4])/D,-.3,.3),-1.,1.); } return {u,v}; }
    /// The same backwards: metres to bays.
    std::array<double,3> back(double x, double y, double z) const { const double k=level(z), g=scale(k), A=across(0), B=across(1), t=twist*std::clamp(k,0.,double(nz))/std::max(nz,1)*6.283185307179586, a=dmath::cos(t), b=dmath::sin(t), X=(x*a+y*b)/g/(A*c*.5), Y=(y*a-x*b)/g/(B*c*.5); double u=X, v=Y; if (disc>0) { const auto w=unbend(X,Y); u=w[0]; v=w[1]; } return {unrow(0,(u+1)*.5*A),unrow(1,(v+1)*.5*B),k}; }
    /// How wide a bay is here against elsewhere, square to its sides along x and along y: towards the corners of a net drawn into a round they are squeezed.
    std::array<double,2> tight(double i, double j) const { if (disc<=0) return {1,1}; const auto w=bend(2*row(0,i)/across(0)-1,2*row(1,j)/across(1)-1); const double r=across(0)/across(1), a=w[2], b=w[3]*r, e=w[4]/r, d=w[5], D=std::fabs(a*d-b*e); return {std::clamp(D/std::sqrt(b*b+d*d),.12,1.),std::clamp(D/std::sqrt(a*a+e*e),.12,1.)}; }
    /// How far the skin of all rooms is, about; negative within. Edges are as they are where nothing is round; else the skin runs where rooms, weighed over a bay about it, are half of what is there.
    double far(double x, double y, double z) const { const auto q=back(x,y,z); const double g=scale(q[2]), cw=c*g; const auto t=tight(q[0],q[1]); const int I=int(std::floor(q[0])), J=int(std::floor(q[1])), K=int(std::floor(q[2])); const double cx=cw*t[0]*wide(0,I), cy=cw*t[1]*wide(1,J), h=tall(K);
        if (round<.05 && dome<.05) { const bool in=room(I,J,K); double best=in ? std::min(cx,cy) : 1e18; for (int k=-1;k<=1;++k) for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) if (room(I+i,J+j,K+k)!=in && !(in && K+k<0)) { const auto off=[](double v, int a) { return v<a ? a-v : v>a+1 ? v-a-1 : 0.; }; const double X=off(q[0],I+i)*cx, Y=off(q[1],J+j)*cy, Z=off(q[2],K+k)*h; best=std::min(best,std::sqrt(X*X+Y*Y+Z*Z)); } return in ? -best : best<1e17 ? best : std::min({cx,cy,h}); }
        const double sh=.4+.6*round, sv=.4+.6*dome; const auto ramp=[](double f, double s) { return std::clamp((f-.5)/s+.5,0.,1.); }; const double U=q[0]-.5, V=q[1]-.5, W=q[2]-.5; const int i=int(std::floor(U)), j=int(std::floor(V)), k=int(std::floor(W)); const double a=ramp(U-i,sh), b=ramp(V-j,sh), e=ramp(W-k,sv); double f=0, fx=0, fy=0, fz=0;
        for (int n=0;n<8;++n) { const int K_=k+(n>>2); if (!room(i+(n&1),j+(n>>1&1),std::max(K_,0))) continue; const double A=n&1 ? a : 1-a, B=n&2 ? b : 1-b, E=n&4 ? e : 1-e; f+=A*B*E; fx+=(n&1 ? 1 : -1)*B*E; fy+=(n&2 ? 1 : -1)*A*E; fz+=(n&4 ? 1 : -1)*A*B; }      // under the ground it goes on as at the ground
        const double sx=fx/(sh*cx), sy=fy/(sh*cy), sz=fz/(sv*h), steep=std::sqrt(sx*sx+sy*sy+sz*sz); double d=(.5-f)/std::clamp(steep,.55/std::max(sh*cw,sv*h),1.2/std::min({sh*cx,sh*cy,sv*h}));
        // Round hollows side by side meet in a waist, as bubbles do: the skin draws in where one ends and the next begins, along the skin, not through it.
        const auto joint=[](double t) { const double e=2*std::fabs(t-std::floor(t)-.5); return e*e*e*e; }; const double n2=std::max(steep*steep,1e-12), X=1-sx*sx/n2, Y=1-sy*sy/n2, Z=1-sz*sz/n2; d+=.15*round*cw*std::max(X*joint(q[0]),Y*joint(q[1]))*(q[2]<nz+.5 ? 1 : 0)+.13*dome*std::min(h,cw)*Z*joint(q[2])*(q[2]>.5 ? 1 : 0); return d*.8; }
};

/// The ways from a corner of the net to the next: three along the edges, six along the braces.
inline constexpr std::array<std::array<int,3>,9> kWays{{{1,0,0},{0,1,0},{0,0,1},{1,1,0},{1,-1,0},{1,0,1},{-1,0,1},{0,1,1},{0,-1,1}}};
class Frame {
public:
    struct Bar { int a=0, b=0; std::uint8_t way=0, walls=0; bool open=true; double L=1, w=1, G=0, X=0, Y=0; };      // a, b: nodes, a the lower number; walls: of how many rooms; open: of none, so it stands bare; L: metres; G, X, Y: newtons in it, pulled above 0
    std::vector<Bar> bars; std::vector<std::array<double,3>> p; std::vector<int> i, j, k; int n=0; bool holds=true;      // p: where the nodes are
    explicit Frame(const Heap& h, const std::vector<std::uint8_t>* only=nullptr) : heap(&h) {
        const int NX=h.nx+1, NY=h.ny+1, NZ=h.nz+1; id_.assign(std::size_t(NX*NY*NZ),-1); const bool turn=NX>NY; const auto on=[&](int x, int y, int z) { return only ? (*only)[h.at(x,y,z)] : h.is[h.at(x,y,z)]; }; std::vector<std::uint8_t> used(id_.size(),0); std::vector<std::uint8_t> touch(id_.size()*9,0);
        const auto add=[&](int x, int y, int z, int way, bool room) { auto& t=touch[at(x,y,z)*9+std::size_t(way)]; t|=128; if (room && (t&15)<8) ++t; };
        for (int z=0;z<h.nz;++z) for (int y=0;y<h.ny;++y) for (int x=0;x<h.nx;++x) { const auto b=on(x,y,z); if (!b) continue; const bool r=b==Room; for (int e=0;e<8;++e) used[at(x+(e&1),y+(e>>1&1),z+(e>>2))]=1; for (int e=0;e<4;++e) { add(x,y+(e&1),z+(e>>1),0,r); add(x+(e&1),y,z+(e>>1),1,r); add(x+(e&1),y+(e>>1),z,2,r); } for (int e=0;e<2;++e) { add(x,y,z+e,3,r); add(x,y+1,z+e,4,r); add(x,y+e,z,5,r); add(x+1,y+e,z,6,r); add(x+e,y,z,7,r); add(x+e,y+1,z,8,r); } }
        for (int z=0;z<NZ;++z) for (int a=0;a<(turn ? NX : NY);++a) for (int b=0;b<(turn ? NY : NX);++b) { const int x=turn ? a : b, y=turn ? b : a; if (!used[at(x,y,z)]) continue; id_[at(x,y,z)]=n++; p.push_back(h.corner(x,y,z)); i.push_back(x); j.push_back(y); k.push_back(z); }
        for (int z=0;z<NZ;++z) for (int y=0;y<NY;++y) for (int x=0;x<NX;++x) for (int w=0;w<9;++w) { const auto t=touch[at(x,y,z)*9+std::size_t(w)]; if (!t) continue; Bar q; q.way=std::uint8_t(w); q.a=id_[at(x,y,z)]; const auto& d=kWays[std::size_t(w)]; q.b=id_[at(x+d[0],y+d[1],z+d[2])]; q.walls=t&15; q.open=!q.walls; const auto& A=p[std::size_t(q.a)]; const auto& B=p[std::size_t(q.b)]; q.L=std::sqrt((A[0]-B[0])*(A[0]-B[0])+(A[1]-B[1])*(A[1]-B[1])+(A[2]-B[2])*(A[2]-B[2])); q.w=(w<3 ? 1 : .5)*std::max(1,int(q.walls)); bars.push_back(q); }
        for (auto& f:F) f.assign(std::size_t(n)*3,0);
    }
    int node(int x, int y, int z) const { return id_[at(x,y,z)]; }
    void load(int node_, int which, int axis, double newtons) { F[std::size_t(which)][std::size_t(node_*3+axis)]+=newtons; }      // which: 0 weight, 1 a storm along x, 2 along y
    /// Rows are taken apart in short numbers, twice as many at a time; what that loses is found again by asking the bars themselves what is left, and dividing once more.
    void solve() {
        const int N=n*3; static thread_local std::vector<int> first, row; first.assign(static_cast<std::size_t>(N),0); row.assign(static_cast<std::size_t>(N),0); for (int r=0;r<N;++r) first[std::size_t(r)]=r/3*3; for (const auto& b:bars) { const int lo=std::min(b.a,b.b)*3, hi=std::max(b.a,b.b)*3; for (int r=0;r<3;++r) first[std::size_t(hi+r)]=std::min(first[std::size_t(hi+r)],lo); }
        std::size_t all=0; for (int r=0;r<N;++r) { row[std::size_t(r)]=int(all)-first[std::size_t(r)]; all+=std::size_t(r-first[std::size_t(r)]+1); } static thread_local std::vector<float> K; K.assign(all,0.f); const auto e=[&](int r, int c) -> float& { return K[std::size_t(row[std::size_t(r)]+c)]; }; constexpr double held=1e4, hair=1e-4;
        for (const auto& b:bars) { const auto& A=p[std::size_t(b.a)]; const auto& B=p[std::size_t(b.b)]; const double d[3]{(B[0]-A[0])/b.L,(B[1]-A[1])/b.L,(B[2]-A[2])/b.L}, s=b.w/b.L; const int lo=std::min(b.a,b.b)*3, hi=std::max(b.a,b.b)*3; for (int r=0;r<3;++r) for (int c=0;c<3;++c) { const float v=float(s*d[r]*d[c]); if (c<=r) { e(lo+r,lo+c)+=v; e(hi+r,hi+c)+=v; } e(hi+r,lo+c)-=v; } }
        const auto ground=[&](int r) { return k[std::size_t(r/3)]==0 ? held : hair; }; for (int r=0;r<N;++r) e(r,r)+=float(ground(r));      // the ground holds; what hangs by a corner is held by a hair, and gives way far
        static thread_local std::vector<float> D; D.assign(std::size_t(N),0.f); for (int r=0;r<N;++r) { const int fr=first[std::size_t(r)]; float* R=&K[0]+row[std::size_t(r)]; for (int c=fr;c<r;++c) { const int fc=std::max(fr,first[std::size_t(c)]); const float* C=&K[0]+row[std::size_t(c)]; const float q=(R[c]-dot(R+fc,C+fc,c-fc))*D[std::size_t(c)]; R[c]=q<1e-15f && q>-1e-15f ? 0.f : q; /* numbers near nothing take a machine a hundred times as long */ } const float v=R[r]-dot(R+fr,R+fr,r-fr); if (!(v>1e-6f)) holds=false; R[r]=std::sqrt(std::max(v,1e-6f)); D[std::size_t(r)]=1/R[r]; }
        static thread_local std::vector<float> y; static thread_local std::vector<double> x, left; for (std::size_t w=0;w<3;++w) { auto& f=F[w]; x.assign(std::size_t(N),0.); left=f; for (int turn=0;turn<3;++turn) { y.assign(left.begin(),left.end());
                for (int r=0;r<N;++r) { const int fr=first[std::size_t(r)]; const float* R=&K[0]+row[std::size_t(r)]; y[std::size_t(r)]=(y[std::size_t(r)]-dot(R+fr,&y[0]+fr,r-fr))*D[std::size_t(r)]; } for (int r=N;r-->0;) { const float* R=&K[0]+row[std::size_t(r)]; const float v=y[std::size_t(r)]*D[std::size_t(r)]; y[std::size_t(r)]=v; float* Y=&y[0]; for (int c=first[std::size_t(r)];c<r;++c) Y[c]-=R[c]*v; }
                for (int r=0;r<N;++r) x[std::size_t(r)]+=y[std::size_t(r)]; if (turn==2) break; for (int r=0;r<N;++r) left[std::size_t(r)]=f[std::size_t(r)]-ground(r)*x[std::size_t(r)]; for (const auto& b:bars) { const double t=pulled(b,x)*b.w/b.L; for (std::size_t r=0;r<3;++r) { const double g=t*(p[std::size_t(b.b)][r]-p[std::size_t(b.a)][r])/b.L; left[std::size_t(b.a)*3+r]+=g; left[std::size_t(b.b)*3+r]-=g; } } }
            f=x; for (auto& b:bars) (w==0 ? b.G : w==1 ? b.X : b.Y)=pulled(b,x)*b.w/b.L; }
    }
private:
    const Heap* heap; std::vector<int> id_; std::array<std::vector<double>,3> F;
    std::size_t at(int x, int y, int z) const { return std::size_t((z*(heap->ny+1)+y)*(heap->nx+1)+x); }
    double pulled(const Bar& b, const std::vector<double>& x) const { const auto& A=p[std::size_t(b.a)]; const auto& B=p[std::size_t(b.b)]; double t=0; for (std::size_t r=0;r<3;++r) t+=(x[std::size_t(b.b)*3+r]-x[std::size_t(b.a)*3+r])*(B[r]-A[r])/b.L; return t; }      // how much longer it has got
    static float dot(const float* a, const float* b, int m) { float s[8]{}; int q=0; for (;q+8<=m;q+=8) for (int i=0;i<8;++i) s[i]+=a[q+i]*b[q+i]; float t=((s[0]+s[4])+(s[1]+s[5]))+((s[2]+s[6])+(s[3]+s[7])); for (;q<m;++q) t+=a[q]*b[q]; return t; }
};
} // namespace aiverse::genesis::bays
