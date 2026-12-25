// GPU-TWIN: exempt — bounded offline local box diagnostics.
#pragma once
#include "Model.h"
#include <vector>
#include <numeric>
#include <ostream>

namespace mantle {
// Dimensionless creeping flow on a staggered periodic box. Length is
// the layer depth, time its diffusion time. solve B^2 psi = Ra T,
// B = -Laplacian. The double curl of psi e_z is divergence-free.
struct Box {
    using Field=std::vector<double>;
    int n,m;
    double h,ra,power,time{},in{},out{},initial{},error{},div{},speed{},peak{},vertical{},centred{};
    Field t,psi,hartley,flux;
    int at(int x,int y,int z) const { return (z*n+(y+n)%n)*n+(x+n)%n; }
    Box(int size,double forcing,double watts,bool spot=true)
        :n(size),m(n*n*n),h(1./n),ra(forcing),power(watts),
         t(m),psi(m+n*n),hartley(n*n),flux(n*n) {
        for(int x=0;x<n;++x) for(int y=0;y<n;++y) {
            double a=2*pi*x*y*h;
            hartley[x*n+y]=(std::cos(a)+std::sin(a))*std::sqrt(h);
            // Local source, strictly positive, unit horizontal mean.
            flux[x+n*y]=1+(spot ? .8*std::cos(2*pi*(x+.5)*h)*std::cos(2*pi*(y+.5)*h) : 0.);
            for(int z=0;z<n;++z) t[at(x,y,z)]=1-(z+.5)*h;
        }
        initial=mean();
    }
    double mean() const { return std::accumulate(t.begin(),t.end(),0.)/m; }
    // Real self-inverse transform on periodic horizontal planes.
    void transform() {
        Field tmp(n*n);
        for(int z=1;z<n;++z) {
            auto* p=&psi[z*n*n];
            for(int y=0;y<n;++y) for(int k=0;k<n;++k)
                tmp[k*n+y]=std::inner_product(p+y*n,p+(y+1)*n,&hartley[k*n],0.);
            for(int k=0;k<n;++k) for(int l=0;l<n;++l)
                p[l*n+k]=std::inner_product(&tmp[k*n],tmp.data()+(k+1)*n,&hartley[l*n],0.);
        }
    }
    void stokes() {
        if(!ra) return;
        for(int i=n*n;i<m;++i) psi[i]=ra*.5*(t[i]+t[i-n*n]);
        transform();
        Field inv(n);
        for(int x=0;x<n;++x) for(int y=0;y<n;++y) {
            double diag=6-2*std::cos(2*pi*x*h)-2*std::cos(2*pi*y*h);
            int i=at(x,y,0);
            for(int pass=0;pass<2;++pass) {
                for(int k=1;k<n;++k) {
                    inv[k]=1/(diag-inv[k-1]);
                    int j=i+k*n*n;
                    psi[j]=(h*h*psi[j]+psi[j-n*n])*inv[k];
                }
                for(int k=n-1;k>0;--k) {
                    int j=i+k*n*n;
                    psi[j]+=inv[k]*psi[j+n*n];
                }
            }
        }
        transform();
    }
    void advance(int refinement) {
        stokes();
        Field rhs(m),balance(m);
        double vmax=0,exported=0;
        vertical=centred=0;
        auto face=[&](int i,int j,double u) {
            const double adv=u*(u>0 ? t[i] : t[j]);
            const double f=(adv+(t[i]-t[j])*n)*n;
            balance[i]+=u*n; balance[j]-=u*n;
            rhs[i]-=f; rhs[j]+=f;
            vmax=std::max(vmax,std::abs(u));
            return adv;
        };
        for(int z=0;z<n;++z) for(int y=0;y<n;++y) for(int x=0;x<n;++x) {
            const int i=at(x,y,z),r=at(x+1,y,z),b=at(x,y+1,z),k=n*n;
            const auto dz=[&](int j){return psi[j+k]-psi[j];};
            face(i,r,(dz(r)-dz(i))*k);
            face(i,b,(dz(b)-dz(i))*k);
            if(!z) rhs[i]+=n*flux[i];
            if(z+1==n) {
                double f=2*n*t[i];
                rhs[i]-=n*f;
                exported+=f/k;
            } else {
                double w=(4*psi[i+k]-psi[r+k]-psi[b+k]-psi[at(x-1,y,z+1)]-psi[at(x,y-1,z+1)])*k;
                centred+=w*.5*(t[i]+t[i+k])/m;
                vertical+=face(i,i+k,w)/m;
            }
        }
        speed=vmax;
        const double dt=std::min(.03-time,.65/(refinement*(8*n*n+6*n*vmax)));
        for(int i=0;i<m;++i) {
            div=std::max(div,std::abs(balance[i]));
            t[i]+=dt*rhs[i];
            check(std::isfinite(t[i]) && t[i]>=0,"3D thermal stability");
        }
        time+=dt;in+=dt;out+=dt*exported;
        error=std::max(error,std::abs(mean()-initial-in+out));
        peak=*std::max_element(t.begin(),t.end());
        check(error<1e-8 && div<1e-8,"3D flux imbalance");
    }
    void evolve(int refine) { while(time<.03) advance(refine); }
};
// Local ocean-to-ice diagnostic. The shape, not the integrated energy,
// of the upper ocean flux becomes the lower boundary of the ice box.
inline void volume(std::ostream& out) {
    constexpr int n=16;
    Box oceanBox(n,6000,1),lid(n,3000,1);
    oceanBox.evolve(2);
    double sum=0;
    for(int i=0;i<n*n;++i) {
        lid.flux[i]=2*n*oceanBox.t[i+(n-1)*n*n];
        sum+=lid.flux[i];
    }
    check(sum>0,"ocean export");
    for(double& f:lid.flux) f*=n*n/sum;
    lid.evolve(2);
    out<<"layer,x,y,z,theta,u,v,w,basal_flux_ratio\n";
    for(auto* b:{&oceanBox,&lid}) {
        b->stokes();
        for(int z=0;z<n;++z) for(int y=0;y<n;++y) for(int x=0;x<n;++x) {
            auto f=[&](int i,int j,int k){return b->psi[b->at(i,j,k)]*n*n;};
            auto dz=[&](int i,int j){return f(i,j,z+1)-f(i,j,z);};
            auto w=[&](int k){return 4*f(x,y,k)-f(x-1,y,k)-f(x+1,y,k)-f(x,y-1,k)-f(x,y+1,k);};
            out<<(b==&lid?"ice":"ocean")<<','<<x<<','<<y<<','<<z<<','<<b->t[b->at(x,y,z)]
               <<','<<.5*(dz(x+1,y)-dz(x-1,y))<<','<<.5*(dz(x,y+1)-dz(x,y-1))
               <<','<<.5*(w(z)+w(z+1))<<','<<b->flux[x+n*y]<<'\n';
        }
    }
}
inline void flowTest() {
    Box b(8,3000,1,false);
    b.evolve(1);
    check(b.speed<1e-9 && std::abs(b.mean()-.5)<1e-10,"uniform conductive state");
    // Manufactured eigenmode: vertical half-cell sampling adds cos(pi/2n).
    Box wave(8,120,1);
    const int n=wave.n;
    for(int z=0;z<n;++z) for(int y=0;y<n;++y) for(int x=0;x<n;++x)
        wave.t[wave.at(x,y,z)]=std::sin(pi*(z+.5)/n)*std::cos(2*pi*x/n)*std::cos(2*pi*y/n);
    wave.stokes();
    const double eigen=n*n*(6-4*std::cos(2*pi/n)-2*std::cos(pi/n));
    check(std::abs(wave.psi[wave.at(0,0,n/2)]-120*std::cos(pi/(2*n))/(eigen*eigen))<1e-12,
          "3D biharmonic mode");
    Box test(8,4000,1);
    test.evolve(1);
    check(test.speed>0 && test.vertical>0,"buoyancy transport");
    Box::Field orig=test.psi;
    test.transform();test.transform();
    for(int i=0;i<test.m;++i) check(std::abs(orig[i]-test.psi[i])<1e-10,"transform");
}
inline void flows(std::ostream& out,const orbit::State& s,const auto& cols) {
    out<<"body,layer,n,refine,ra,depth_m,mean_flux_w_m2,peak_theta,speed,advective,mean_theta,divergence,balance,vertical_w_m2,centred_w_m2\n";
    for(int i=1;i<=4;++i) for(bool ice:{true,false}) {
        const auto& w=cols[i]; const auto& b=s.bodies[i];
        double d=ice?w.water.iceM:w.water.liquidM;
        if(!d) continue;
        double f=(w.rockW+b.oceanW)/(4*pi*b.radiusM*b.radiusM);
        for(double ra:{0.,ice ? 3000. : 6000.}) for(int n:{8,12,16}) for(int r:{1,2}) {
            Box box(n,ra,f);box.evolve(r);
            out<<names[i]<<','<<(ice?"ice":"ocean")<<','<<n<<','<<r<<','<<ra<<','<<d<<','<<box.power
               <<','<<box.peak<<','<<box.speed<<','<<box.vertical<<','<<box.mean()<<','<<box.div<<','<<box.error<<','<<box.vertical*f<<','<<box.centred*f<<'\n';
        }
    }
}
}
