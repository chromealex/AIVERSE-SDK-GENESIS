// GPU-TWIN: exempt — optional offline reference calculation.
// Science S22. Radial incompressible tide with a deformable rock interior
// under an inviscid ocean and the S21 ice cells. Notation in docs/core.md.
#pragma once
#include "../shell/Shell.h"
#include <vector>

namespace core {
using namespace shell;
constexpr int degree=2;
constexpr double ell=degree, big=degree*(degree+1);
using Vec=std::array<Complex,6>;
using Cols=std::array<Vec,3>;

// Rows: radial and tangential displacement, radial and shear traction,
// perturbing potential (tide plus self-gravity) and the continuous
// gradient Q = phi' + (l+1) phi / r + 4 pi G rho U. Force is -grad(phi).
inline Vec rhs(double r,const Vec& y,double rho,Complex mu,double g,double dg) {
    const double c=4*pi*ice::G*rho;
    const Complex du=(-2.*y[0]+big*y[1])/r;
    const Complex dphi=y[5]-c*y[0]-(ell+1)*y[4]/r;
    return {du,(-y[0]+y[1])/r+y[3]/mu,
            -6.*mu*du/r+big*y[3]/r+rho*(dphi+dg*y[0]+g*du),
            -3.*y[3]/r-y[2]/r+mu*(-6.*y[0]+(4*big-2)*y[1])/(r*r)+rho*(y[4]+g*y[0])/r,
            dphi,(ell-1)*y[5]/r+c*(-(ell+1)*y[0]+big*y[1])/r};
}

// Regular solutions in a homogeneous self-gravitating sphere, g = 4 pi G rho r / 3.
inline Cols rock(double r,double rho,Complex mu) {
    const double l=ell, gam=4*pi*ice::G*rho/3, rl=std::pow(r,l);
    return {Vec{l*rl*r/(2*(2*l+3)),(l+3)*rl*r/(2*(2*l+3)*(l+1)),
                (l*rho*gam*r*r+2*(l*l-l-3)*mu)*rl/(2*(2*l+3)),
                l*(l+2)*mu*rl/((2*l+3)*(l+1)),0.,2*pi*ice::G*rho*l*rl*r/(2*l+3)},
            Vec{rl/r,rl/(r*l),(rho*gam*r*r+2*(l-1)*mu)*rl/(r*r),2*(l-1)*mu*rl/(l*r*r),
                0.,4*pi*ice::G*rho*rl/r},
            Vec{0.,0.,-rho*rl,0.,-rl,-(2*l+1)*rl/r}};
}

// Angular integral of the strain double contraction for unit-normalised Y.
inline double strain(double r,const Vec& y,Complex mu) {
    const Complex du=(-2.*y[0]+big*y[1])/r, shear=y[3]/mu;
    return std::norm(du)+big/2*std::norm(shear)+
           (2*std::norm(y[0])-2*big*(y[0]*std::conj(y[1])).real()+big*(big-1)*std::norm(y[1]))/(r*r);
}

inline Vec combine(const Cols& c,const std::array<Complex,3>& a) {
    Vec y{};
    for(int k=0;k<3;++k) for(int i=0;i<6;++i) y[i]+=a[k]*c[k][i];
    return y;
}
inline Complex det3(const std::array<std::array<Complex,3>,3>& m) {
    return m[0][0]*(m[1][1]*m[2][2]-m[1][2]*m[2][1])-m[0][1]*(m[1][0]*m[2][2]-m[1][2]*m[2][0])+
           m[0][2]*(m[1][0]*m[2][1]-m[1][1]*m[2][0]);
}
// Traction-free surface with external potential of unit amplitude.
inline std::array<Complex,3> surface(const Cols& y,double radius) {
    std::array<std::array<Complex,3>,3> m{};
    for(int k=0;k<3;++k) { m[0][k]=y[k][2]; m[1][k]=y[k][3]; m[2][k]=y[k][5]; }
    const Complex rhsQ=(2*ell+1)/radius, det=det3(m);
    std::array<Complex,3> a{};
    for(int k=0;k<3;++k) {
        auto t=m;
        t[0][k]=0; t[1][k]=0; t[2][k]=rhsQ;
        a[k]=det3(t)/det;
    }
    return a;
}

// Homogeneous sphere, used only by the checks.
inline Complex sphere(double radius,double rho,Complex mu) {
    const auto c=rock(radius,rho,mu);
    return combine(c,surface(c,radius))[4]-1.;
}

// Gauss-Legendre nodes on [-1,1]; the rock integrand is a polynomial.
struct Quadrature {
    std::array<double,16> x{},w{};
    Quadrature() {
        constexpr int n=16;
        for(int i=0;i<n;++i) {
            double z=std::cos(pi*(i+.75)/(n+.5)),dp=0;
            for(int it=0;it<100;++it) {
                double p0=1,p1=z;
                for(int k=2;k<=n;++k) { const double p2=((2*k-1)*z*p1-(k-1)*p0)/k; p0=p1; p1=p2; }
                dp=n*(z*p1-p0)/(z*z-1);
                const double dz=p1/dp;
                z-=dz;
                if(std::abs(dz)<1e-16) break;
            }
            x[i]=z; w[i]=2/((1-z*z)*dp*dp);
        }
    }
};

struct Interior {
    double radius,rockRadius,rockRho,rockKg,wattsPerLoss;
    bool rigid=true;
    Complex rockMu{};
    double gravity(double r) const {
        return ice::G*(rockKg+ice::water*4*pi/3*(r*r*r-rockRadius*rockRadius*rockRadius))/(r*r);
    }
};

struct Response {
    Complex love{};
    double rockShare{},identity{};
    std::vector<double> share;
};

// Cells run from the base of the ice to the surface, each with its own
// complex modulus. The ocean is inviscid and uniform, so its potential
// is harmonic and only its two interfaces carry conditions.
inline Response respond(const Interior& b,double d,const std::vector<Complex>& cells,int sub=4) {
    const int n=int(cells.size());
    check(n>=1 && sub>=2 && sub%2==0 && d>0 && b.rockRadius<b.radius-d,"invalid interior");
    const double rc=b.rockRadius, rs=b.radius-d, rw=ice::water, c=4*pi*ice::G*rw;
    std::array<Complex,3> v{0.,0.,1.};
    const auto top=rock(rc,b.rockRho,b.rigid ? Complex(1.) : b.rockMu);
    if(!b.rigid) {
        // No shear on the ocean floor; normal traction balances the fluid.
        std::array<Complex,3> p{},q{};
        for(int k=0;k<3;++k) {
            p[k]=top[k][3];
            q[k]=top[k][2]-rw*(top[k][4]+b.gravity(rc)*top[k][0]);
        }
        v={p[1]*q[2]-p[2]*q[1],p[2]*q[0]-p[0]*q[2],p[0]*q[1]-p[1]*q[0]};
    }
    const auto floor=combine(top,v);
    const Complex phi=floor[4], grad=floor[5]-c*floor[0];
    const Complex A=grad/((2*ell+1)*std::pow(rc,ell-1)), B=(phi-A*std::pow(rc,ell))*std::pow(rc,ell+1);
    const Complex phiS=A*std::pow(rs,ell)+B*std::pow(rs,-ell-1), gradS=(2*ell+1)*A*std::pow(rs,ell-1);
    const double gs=b.gravity(rs);
    Cols y{Vec{0.,0.,rw*phiS,0.,phiS,gradS},Vec{1.,0.,rw*gs,0.,0.,c},Vec{0.,1.,0.,0.,0.,0.}};
    const double h=d/(n*sub);
    std::vector<Cols> path;
    path.reserve(n*sub+1);
    path.push_back(y);
    double r=rs;
    const auto f=[&](double x,const Cols& s,Complex mu) {
        const double g=b.gravity(x), dg=c-2*g/x;
        Cols o;
        for(int k=0;k<3;++k) o[k]=rhs(x,s[k],rw,mu,g,dg);
        return o;
    };
    const auto add=[](const Cols& s,const Cols& t,double a) {
        Cols o=s;
        for(int k=0;k<3;++k) for(int i=0;i<6;++i) o[k][i]+=a*t[k][i];
        return o;
    };
    for(int j=0;j<n;++j) for(int s=0;s<sub;++s) {
        const auto k1=f(r,y,cells[j]), k2=f(r+h/2,add(y,k1,h/2),cells[j]);
        const auto k3=f(r+h/2,add(y,k2,h/2),cells[j]), k4=f(r+h,add(y,k3,h),cells[j]);
        for(int k=0;k<3;++k) for(int i=0;i<6;++i)
            y[k][i]+=h/6*(k1[k][i]+2.*k2[k][i]+2.*k3[k][i]+k4[k][i]);
        r+=h;
        path.push_back(y);
    }
    const auto a=surface(y,b.radius);
    Response out;
    out.love=combine(y,a)[4]-1.;
    out.share.assign(n,0);
    double total=0;
    for(int j=0;j<n;++j) {
        double sum=0;
        for(int s=0;s<=sub;++s) {
            const double x=rs+(j*sub+s)*h;
            const double w=s==0 || s==sub ? 1 : s%2 ? 4 : 2;
            sum+=w*strain(x,combine(path[j*sub+s],a),cells[j])*x*x;
        }
        out.share[j]=cells[j].imag()*sum*h/3;
        total+=out.share[j];
    }
    double rockD=0;
    if(!b.rigid && b.rockMu.imag()>0) {
        static const Quadrature gl;
        for(int i=0;i<16;++i) {
            const double x=.5*rc*(gl.x[i]+1);
            const auto yr=combine(rock(x,b.rockRho,b.rockMu),v);
            Vec z{};
            for(int k=0;k<6;++k) z[k]=a[0]*yr[k];
            rockD+=.5*rc*gl.w[i]*strain(x,z,b.rockMu)*x*x;
        }
        rockD*=b.rockMu.imag();
    }
    total+=rockD;
    // Work done by the tide equals strain-energy loss: sum Im(mu) int I r^2 dr = -Im k (2l+1) R / (8 pi G).
    const double work=-out.love.imag()*(2*ell+1)*b.radius/(8*pi*ice::G);
    out.identity=work>0 ? std::abs(total/work-1) : std::abs(total);
    if(total>0) {
        for(auto& s:out.share) s/=total;
        out.rockShare=rockD/total;
    }
    return out;
}

struct Result {
    Complex love{};
    double baseW{},surfaceW{},iceW{},rockW{},coldW{},residualK{},balance{},identity{};
    bool valid{};
    const char* status="limit";
    int iterations{};
};

// S21 conduction with sources from the radial model. Rock heat enters
// through the base and is not part of the ice sources. Same relaxation,
// convergence and rejection rules as shell::solve.
inline Result solve(const Interior& b,double frequency,double d,double surfaceK,double bottom,
                    double viscosity,int n,int sub=4,std::vector<double>* trace=nullptr) {
    check(n>=2 && n<=512 && d>0 && surfaceK>0 && bottom>surfaceK && viscosity>0 &&
          b.wattsPerLoss>=0,"invalid shell parameters");
    const double dr=d/n, coeff=4*pi*ice::conductivity;
    const double resistance=d/(coeff*(b.radius-d)*b.radius), contrast=std::log(bottom/surfaceK);
    std::vector<double> temp(n),source(n),outer(n);
    std::vector<Complex> cells(n);
    for(int j=0;j<n;++j) {
        const double z=(n-j-.5)*dr;
        outer[j]=z/(coeff*(b.radius-z)*b.radius);
        temp[j]=surfaceK*std::exp(contrast*outer[j]/resistance);
    }
    Result a, first;
    a.coldW=contrast/resistance;
    for(int it=1;it<=1200;++it) {
        for(int j=0;j<n;++j) cells[j]=maxwell(shear,viscosityAt(viscosity,temp[j]),frequency);
        const auto r=respond(b,d,cells,sub);
        a.love=r.love;
        a.identity=std::max(a.identity,r.identity);
        const double generated=-r.love.imag()*b.wattsPerLoss;
        a.rockW=generated*r.rockShare;
        double drop=0,total=0;
        for(int j=0;j<n;++j) {
            source[j]=generated*r.share[j];
            total+=source[j];
            drop+=source[j]*outer[j];
        }
        a.iceW=total;
        a.baseW=(contrast-drop)/resistance;
        a.surfaceW=a.baseW+total;
        a.balance=std::max(std::abs(a.surfaceW-a.baseW-a.iceW)/a.coldW,
                           std::abs(contrast-drop-resistance*a.baseW));
        a.iterations=it;
        a.residualK=0;
        double logT=0,flow=a.surfaceW,previous=0;
        bool physical=a.baseW>=0;
        for(int j=n-1;j>=0;--j) {
            logT+=flow*(outer[j]-previous);
            previous=outer[j];
            flow-=source[j];
            const double target=surfaceK*std::exp(logT);
            if(!std::isfinite(target) || target>bottom+1e-8) physical=false;
            a.residualK=std::max(a.residualK,std::abs(target-temp[j]));
            temp[j]=.5*(temp[j]+target);
        }
        // The optional audit records one more step after the first crossing.
        // Never feed that extra iterate back into the reported solution.
        if(trace) trace->push_back(a.residualK);
        if(first.valid) {
            check(physical,"unphysical audit step");
            return first;
        }
        if(!physical) { a.status="inverted"; return a; }
        if(a.residualK<1e-9) {
            a.valid=true;
            a.status="ok";
            if(!trace || it==1200) return a;
            first=a;
        }
    }
    return a;
}
}
