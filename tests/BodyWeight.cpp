// The body that is drawn against the weight on its card (fits() in src/Bestiary.h): the room inside its skin, measured on the finished mesh and not on the cones it was grown from.
//   body_weight [table]
#include "../src/Bestiary.h"
#include <cstdio>
#include <map>
#include <thread>
using namespace aiverse::genesis;

// The room inside closed sheets of skin and shell, by columns; membranes, eyes, hair and threads have none.
double volume(const creature::Body& b, int N=160) {
    double lo[3]{1e9,1e9,1e9}, hi[3]{-1e9,-1e9,-1e9}; const auto solid=[](int w) { return w==0 || w==2 || w==3 || w==5; };
    for (const auto& s:b.copies[0]) if (solid(s.what)) for (const auto& p:s.points) { const double q[3]{p.p.x,p.p.y,p.p.z}; for (int k=0;k<3;++k) { lo[k]=std::min(lo[k],q[k]); hi[k]=std::max(hi[k],q[k]); } }
    // columns along the widest-to-see axis: look along y
    const double dx=(hi[0]-lo[0])/N, dz=(hi[2]-lo[2])/N; std::vector<std::vector<std::pair<double,double>>> all(std::size_t(N)*N); std::vector<std::vector<std::pair<double,int>>> col(std::size_t(N)*N);
    std::vector<int> joint; const auto close=[&](std::vector<int>& used) { for (int id:used) { auto& c=col[std::size_t(id)]; std::sort(c.begin(),c.end()); int w=0; for (auto& q:c) w+=q.second; if (w==0) { double from=0; for (auto& q:c) { const int was=w; w+=q.second; if (was==0) from=q.first; else if (w==0) all[std::size_t(id)].push_back({from,q.first}); } } else c.clear(); } used.clear(); };
    for (int pass=0;pass<2;++pass) { for (const auto& s:b.copies[0]) { if (!solid(s.what) || (s.what==0)!=(pass==0)) continue; auto f=s.faces; if (f.empty()) for (int i=0;i+1<s.rows;++i) for (int j=0;j+1<s.cols;++j) { const int q=i*s.cols+j, w=q+s.cols; f.push_back({q,w,q+1}); f.push_back({q+1,w,w+1}); }
        std::vector<int>& used=joint; for (const auto& t:f) { const auto a=s.points[std::size_t(t[0])].p, c=s.points[std::size_t(t[1])].p, d=s.points[std::size_t(t[2])].p; const double A=(c.x-a.x)*(d.z-a.z)-(d.x-a.x)*(c.z-a.z); if (std::fabs(A)<1e-16) continue;
            const int x0=std::max(0,int(std::floor((std::min({a.x,c.x,d.x})-lo[0])/dx-.5))), x1=std::min(N-1,int(std::ceil((std::max({a.x,c.x,d.x})-lo[0])/dx))), z0=std::max(0,int(std::floor((std::min({a.z,c.z,d.z})-lo[2])/dz-.5))), z1=std::min(N-1,int(std::ceil((std::max({a.z,c.z,d.z})-lo[2])/dz)));
            for (int x=x0;x<=x1;++x) for (int z=z0;z<=z1;++z) { const double X=lo[0]+(x+.5003)*dx, Z=lo[2]+(z+.4997)*dz, u=((X-a.x)*(d.z-a.z)-(d.x-a.x)*(Z-a.z))/A, v=((c.x-a.x)*(Z-a.z)-(X-a.x)*(c.z-a.z))/A; if (u<0||v<0||u+v>1) continue; const int id=x*N+z; if (col[std::size_t(id)].empty()) used.push_back(id); col[std::size_t(id)].push_back({a.y+u*(c.y-a.y)+v*(d.y-a.y),A>0 ? 1 : -1}); } }
        if (pass) close(joint); } close(joint); }
    double sum=0; for (auto& c:all) { std::sort(c.begin(),c.end()); double end=-1e9; for (auto& q:c) { if (q.second<=end) continue; sum+=q.second-std::max(q.first,end); end=q.second; } } return sum*dx*dz; }

int main(int argc, char**) {
    int bad=0; const char* names[]{"walker","radial","serpent","flyer"}; std::map<int,std::vector<double>> all;
    for (int k=0;k<6;++k) {
        bestiary::Input in; auto& e=in.planet.env; e.gravity_mg=std::array{600,1000,1500,900,2200,1100}[std::size_t(k)]; e.temperature_C=std::array{16,8,24,-4,14,30}[std::size_t(k)]; e.pressure_Pa=std::array{80000,101325,250000,90000,400000,120000}[std::size_t(k)]; e.oxygen_permille=std::array{210,210,120,230,90,210}[std::size_t(k)];
        e.light_permille=1000; e.ocean_permille=std::array{600,700,400,650,800,300}[std::size_t(k)]; e.rain_mm=std::array{900,1000,1600,500,1200,300}[std::size_t(k)]; e.carbon_ppm=400; in.seed=std::uint64_t(k)*977+5; in.airKg=1.2*double(e.pressure_Pa)/101325;
        std::vector<bestiary::Species> some; const auto kinds=bestiary::make(in,100); std::map<int,int> met; for (const auto& s:kinds) { const auto& g=s.genome; if (s.way>=bestiary::Way::folk || g.guise || g.roll==2 || int(g.plan)>3 || creature::bulk(g)<=0) continue; if (met[int(g.plan)]++%2==0) some.push_back(s); }
        std::vector<double> share(some.size()); std::vector<std::thread> hands; for (std::size_t h=0;h<4;++h) hands.emplace_back([&,h] { for (std::size_t i=h;i<some.size();i+=4) share[i]=volume(creature::make(some[i].genome))*creature::density(some[i].genome)/some[i].massKg; }); for (auto& t:hands) t.join();
        for (std::size_t i=0;i<some.size();++i) { all[int(some[i].genome.plan)].push_back(share[i]); if (argc>1) std::printf("%d %-8s coil %d %8.2f kg  %.2f\n",k,names[int(some[i].genome.plan)],int(some[i].genome.coil>0),some[i].massKg,share[i]); }
    }
    // Of a flyer the wings are measured too, and those are drawn thicker than they weigh.
    for (auto& [plan,v]:all) { std::sort(v.begin(),v.end()); const double low=v[v.size()/10], mid=v[v.size()/2], high=v[v.size()*9/10]; const bool ok=mid>.85 && mid<(plan==3 ? 1.45 : 1.25) && low>.7 && high<1.6; bad+=!ok; std::printf("%s %-8s %3d bodies, flesh drawn for a kilogram of weight: %.2f %.2f %.2f\n",ok ? "ok  " : "FAIL",names[plan],int(v.size()),low,mid,high); }
    return bad || all.size()<3;
}
