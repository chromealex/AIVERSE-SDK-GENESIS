// A city as it looks from ten kilometres up: the flat sheets of Town.h drawn small, one picture for four by four cells.
//   g++ -std=c++20 -O2 overview.cpp -o overview && ./overview OUT.rgb CELL...
// CELL: inflated files named x-y.bin of one block. OUT: 512 x 1024 x RGB; above the colour, square root of the reflectance;
// below the light of lamps (square root of the half), how much is drawn at all, how much is water.
#include "../../examples/planet/Town.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
using namespace genesis;

int main(int argc, char** argv) {
    constexpr int S=1024, N=128, K=S/N;     // a cell is drawn at 1.5-2.4 m a pixel and averaged
    if (argc<3) { std::fprintf(stderr,"overview OUT.rgb CELL...\n"); return 2; }
    std::vector<std::uint8_t> out(512*1024*3,0);
    for (int a=2;a<argc;++a) {
        const std::string path=argv[a], name=path.substr(path.find_last_of('/')+1); int cx=0, cy=0;
        std::ifstream in(path,std::ios::binary); const std::vector<std::uint8_t> data{std::istreambuf_iterator<char>(in),{}}; town::Cell c;
        if (std::sscanf(name.c_str(),"%d-%d",&cx,&cy)!=2 || !town::read(data.data(),data.size(),c)) { std::fprintf(stderr,"cannot read %s\n",path.c_str()); return 1; }
        town::finish(c); const auto f=town::flat(c); using F=town::Flat;
        struct Dot { std::uint8_t c[3], kind, there; }; std::vector<Dot> sheet(std::size_t(S)*S,Dot{});
        for (int layer:{F::Areas,F::Paths,F::Kerbs,F::Roads,F::Roofs,F::Crowns}) for (auto i=f.first[layer];i<f.first[layer+1];i+=3) {
            const auto &p=f.points[f.index[i]], &q=f.points[f.index[i+1]], &r=f.points[f.index[i+2]];
            const double x[3]{p.x*double(S),q.x*double(S),r.x*double(S)}, y[3]{p.y*double(S),q.y*double(S),r.y*double(S)}, area=(x[1]-x[0])*(y[2]-y[0])-(y[1]-y[0])*(x[2]-x[0]); if (std::fabs(area)<1e-9) continue;
            const int y0=std::max(0,int(std::ceil(std::min({y[0],y[1],y[2]})-.5))), y1=std::min(S-1,int(std::floor(std::max({y[0],y[1],y[2]})-.5)));
            for (int v=y0;v<=y1;++v) {
                double lo=1e18, hi=-1e18; const double h=v+.5;
                for (int e=0;e<3;++e) { const int g=(e+1)%3; if ((y[e]>h)==(y[g]>h)) continue; const double t=x[e]+(x[g]-x[e])*(h-y[e])/(y[g]-y[e]); lo=std::min(lo,t); hi=std::max(hi,t); }
                for (int u=std::max(0,int(std::ceil(lo-.5)));u<=std::min(S-1,int(std::floor(hi-.5)));++u) sheet[std::size_t(v)*S+std::size_t(u)]={{p.color[0],p.color[1],p.color[2]},p.kind,1};
            }
        }
        // The whole light of a lamp goes to the pixels it stands between.
        std::vector<double> light(std::size_t(N)*N,0);
        for (std::size_t i=0;i+3<f.lights.size();i+=4) {
            const auto& l=f.lights[i]; const double r=l.radius*.25, pixel=c.metres/N; double sum=0; for (int k=0;k<32;++k) { const double d=(k+.5)/32; sum+=std::pow(1+d*d*5,-1.5)*(1-d*d)*2*d/32; }
            const double e=l.power/255.*.5*sum*planet::kPi*r*r/(pixel*pixel), x=l.x*N-.5, y=l.y*N-.5; const int u=int(std::floor(x)), v=int(std::floor(y)); const double p=x-u, q=y-v;
            for (int k=0;k<4;++k) light[std::size_t(std::clamp(v+(k>>1),0,N-1)*N+std::clamp(u+(k&1),0,N-1))]+=e*(k&1 ? p : 1-p)*(k>>1 ? q : 1-q);
        }
        for (int v=0;v<N;++v) for (int u=0;u<N;++u) {
            double s[3]{}, n=0, wet=0;
            for (int j=0;j<K;++j) for (int i=0;i<K;++i) { const auto& d=sheet[std::size_t(v*K+j)*S+std::size_t(u*K+i)]; if (!d.there) continue; ++n; wet+=d.kind>225; for (int k=0;k<3;++k) s[k]+=double(d.c[k])*d.c[k]; }
            const std::size_t x=std::size_t((cx&3)*N+u), y=std::size_t((cy&3)*N+v); auto* o=&out[(y*512+x)*3]; auto* w=&out[((y+512)*512+x)*3];
            for (int k=0;k<3;++k) o[k]=std::uint8_t(n>0 ? std::lround(std::sqrt(s[k]/n)) : 90);
            w[0]=std::uint8_t(std::lround(255*std::sqrt(std::min(light[std::size_t(v*N+u)]*.5,1.0)))); w[1]=std::uint8_t(std::lround(255*n/(K*K))); w[2]=std::uint8_t(std::lround(255*wet/(K*K)));
        }
    }
    std::ofstream(argv[1],std::ios::binary).write(reinterpret_cast<const char*>(out.data()),std::streamsize(out.size()));
}
