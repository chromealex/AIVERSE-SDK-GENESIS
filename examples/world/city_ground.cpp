// The ground for a town of a planet (src/City.h): looks for a shore that is neither steep nor cold on the real relief, and writes it down for city_told.
//   city_ground out.ground [LAT,LON|warm=C] < numbers.json     warm: only shores whose year is within three degrees of it
//        out: int n, float metres of a cell, n*n heights, n*n depths of water; a town reads it with GROUND=out.ground
#include "DwellSite.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    namespace gp=genesis::planet; if (argc<2) { std::fprintf(stderr,"city_ground out.ground [LAT,LON|warm=C] < numbers.json\n"); return 2; }
    const std::string numbers{std::istreambuf_iterator<char>(std::cin),{}}; const auto m=gp::imagine(numbers,1024); const auto surface=gp::open({m.globe,m.width,m.width/2,m.relief.data(),{m.width/2,m.width/4,nullptr,m.life},{m.width/2,m.width/4,nullptr,m.ground},{},{}}); if (!surface) { std::fputs("no ground\n",stderr); return 1; }
    double lat=0, lon=0, likes=18; bool said=false; if (argc>2) said=std::sscanf(argv[2],"warm=%lf",&likes)==1; const auto chance=[](std::uint64_t i, std::uint64_t k) { return aiverse::genesis::taste::detail::chance(97,i,k); };
    if (argc<3 || std::sscanf(argv[2],"%lf,%lf",&lat,&lon)!=2) { double best=-1e9; int seen=0; for (int i=0;i<60000 && seen<260;++i) { const double la=std::asin(1.8*chance(std::uint64_t(i),1)-.9)*57.29578, lo=360*chance(std::uint64_t(i),2)-180; const genesis::world::Ground g(*surface,la,lo); const double h=surface->height(g.up,2000), w=surface->water(g.up,2000); if (std::fabs(h-w)>140) continue; const auto air=surface->climate(g.up); const double warm=std::isnan(air.yearC) ? air.warmC : air.yearC; if (said ? std::fabs(warm-likes)>3 : warm<2) continue; ++seen;
            int land=0, deep=0; double lo_=1e9, hi=-1e9, rough=0; std::array<double,81> v{}; for (int y=0;y<9;++y) for (int x=0;x<9;++x) { const auto d=g.at((x-4)*230.,(y-4)*230.); const double a=surface->height(d,60), b=surface->water(d,60); v[std::size_t(y*9+x)]=a; if (a>=b) { ++land; lo_=std::min(lo_,a); hi=std::max(hi,a); } else deep+=b-a>4; } for (int y=0;y<9;++y) for (int x=0;x<8;++x) rough+=std::fabs(v[std::size_t(y*9+x+1)]-v[std::size_t(y*9+x)])/230/72;
            if (land<20) continue; const double share=land/81., score=-std::fabs(share-.62)*3+std::min(deep,14)*.05-std::max(0.,rough-.05)*14-std::fabs(warm-likes)*.02+std::min(rough,.04)*8; if (score>best) { best=score; lat=la; lon=lo; } } if (best<-1e8) { std::fputs("no shore\n",stderr); return 1; } std::fprintf(stderr,"%d shores looked at, best %.2f\n",seen,best); }
    const genesis::world::Ground g(*surface,lat,lon); const int n=250; const float c=8; std::vector<float> high, wet; double low=1e18; bool sea=false; for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const auto d=g.at((x+.5-n*.5)*c,(y+.5-n*.5)*c); const double a=surface->height(d,8), b=surface->water(d,8); high.push_back(float(a)); wet.push_back(float(std::max(0.,b-a))); if (b>a) { low=std::min(low,b); sea=true; } } if (!sea) for (float h:high) low=std::min(low,double(h)); for (auto& h:high) h=float(h-low);
    std::ofstream out(argv[1],std::ios::binary); out.write(reinterpret_cast<const char*>(&n),4); out.write(reinterpret_cast<const char*>(&c),4); out.write(reinterpret_cast<const char*>(high.data()),std::streamsize(high.size()*4)); out.write(reinterpret_cast<const char*>(wet.data()),std::streamsize(wet.size()*4)); int land=0; for (float w:wet) land+=w<=0; const auto air=surface->climate(g.up); std::printf("%.5f,%.5f land %.2f year %.1f coldest month %.1f warmest %.1f\n",lat,lon,land/double(n*n),air.yearC,air.coldC,air.warmC); return out ? 0 : 1;
}
