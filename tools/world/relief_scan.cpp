// Looks for shapes that no ground has: walls steeper than 60 degrees over much of a tile, and pillars, forms far taller than
// wide. Random tiles of one body at two mesh steps, the worst first. Run it by relief_scan.py, which unpacks the files.
#include "../../examples/planet/Ground.h"
#include "../../examples/planet/MoonHeights.h"
#include "../../examples/planet/VentPlaces.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

using namespace genesis::planet;
namespace {
constexpr int n=128, row=n+3;
std::vector<std::uint8_t> bytes(const std::string& p) { std::ifstream f(p,std::ios::binary); return {(std::istreambuf_iterator<char>(f)),{}}; }
struct Found { double lat, lon, step, steep, pillar, tall, slope; };
/// Runs a window of 2r+1 samples along rows, then along columns.
template<class Less> std::vector<double> window(std::vector<double> a, int w, int r, Less less) {
    for (int way=0;way<2;++way) {
        std::vector<double> b(a.size());
        for (int j=0;j<w;++j) for (int i=0;i<w;++i) {
            double v=way ? a[std::size_t(i*w+j)] : a[std::size_t(j*w+i)];
            for (int k=std::max(0,i-r);k<=std::min(w-1,i+r);++k) { const double q=way ? a[std::size_t(k*w+j)] : a[std::size_t(j*w+k)]; if (less(q,v)) v=q; }
            (way ? b[std::size_t(i*w+j)] : b[std::size_t(j*w+i)])=v;
        }
        a.swap(b);
    }
    return a;
}
/// A floe or a berg: it ends in a wall down to the bed under clear water, as it is meant. Its ledge lies a little under the water line.
bool afloat(double top, double foot, double sea) { return top>=sea-2 && foot<sea; }
/// What stands above the ground once everything narrower than 2r samples is taken away.
Found look(const Surface& s, const Tile& t, const std::vector<double>& h) {
    const double step=t.side(s.radius())/n; const Vec d=normalize(t.at(.5,.5));
    Found f{latitude(d),longitude(d),step,0,0,0,0};
    int steep=0;
    for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
        const double* q=&h[std::size_t((j+1)*row+i+1)]; const double g=std::hypot(q[1]-q[0],q[row]-q[0])/step;
        f.slope=std::max(f.slope,g); steep+=g>1.732 && !afloat(q[0],std::min({q[0],q[1],q[row]}),s.sea());
    }
    f.steep=double(steep)/(n*n);
    for (const int r : {2,5,10}) {
        const auto low=window(h,row,r,[](double a, double b) { return a<b; }), open=window(low,row,r,[](double a, double b) { return a>b; });
        for (int j=2*r;j<row-2*r;++j) for (int i=2*r;i<row-2*r;++i) {
            const double up=h[std::size_t(j*row+i)]-open[std::size_t(j*row+i)], ratio=up/(2*r*step);
            if (ratio>f.pillar && !afloat(h[std::size_t(j*row+i)],open[std::size_t(j*row+i)],s.sea())) { f.pillar=ratio; f.tall=up; const Vec p=normalize(t.at(double(i-1)/n,double(j-1)/n)); f.lat=latitude(p); f.lon=longitude(p); }
        }
    }
    return f;
}
} // namespace

// relief_scan FOLDER COUNT SEED: FOLDER/body.json with either relief.raw, life.raw, ground.raw or shape.bin; heights.json with pieces.raw.
int main(int argc, char** argv) {
    if (argc<4) return 2;
    const std::string at=std::string(argv[1])+"/"; const int count=std::atoi(argv[2]);
    const auto text=bytes(at+"body.json"), relief=bytes(at+"relief.raw"), life=bytes(at+"life.raw"), ground=bytes(at+"ground.raw"), mesh=bytes(at+"shape.bin");
    const std::string_view json(reinterpret_cast<const char*>(text.data()),text.size());
    const int w=int(std::lround(std::sqrt(double(relief.size()))));      // width x width/2 x 2 bytes
    const auto half=[&](const std::vector<std::uint8_t>& v) { return Picture{w/2,w/4,v.empty() ? nullptr : v.data()}; };
    auto s=mesh.empty() ? open({json,w,w/2,relief.data(),half(life),half(ground),{},{}}) : openRock({json,mesh.data(),mesh.size(),{}});
    if (!s) { std::fprintf(stderr,"the body does not open\n"); return 2; }
    MoonHeights heights(100000); const auto list=bytes(at+"heights.json"), raw=bytes(at+"pieces.raw");
    if (!list.empty()) {
        if (!heights.open({reinterpret_cast<const char*>(list.data()),list.size()})) return 2;
        for (int k=0;k<heights.pieces();++k) heights.piece(k,std::span(raw).subspan(std::size_t(k)*131072,131072));
        if (auto* g=groundOf(s.get())) g->measure(&heights); else { std::fprintf(stderr,"nothing takes the measured heights\n"); return 2; }
    }
    std::mt19937_64 dice(std::uint64_t(std::atoll(argv[3]))); std::vector<Found> all; std::vector<double> h(row*row); std::vector<Cover> c(row*row);
    const auto draw=[&] { return double(dice()>>11)*0x1p-53; };
    for (int i=0;i<count;++i) for (const double want : {3.,25.}) {
        const double y=2*draw()-1, a=2*kPi*draw(), q=std::sqrt(1-y*y); double u=0, v=0; const int f=faceOf({q*std::cos(a),y,q*std::sin(a)},u,v);
        int level=0; while (level<24 && Tile{f,level,0,0}.side(s->radius())/n>std::min(want,s->radius()*.004)) ++level;
        const double z=std::ldexp(1.,level-1); const Tile t{f,level,std::int32_t((u+1)*z),std::int32_t((v+1)*z)};
        const Surface* bare=s.get(); while (bare->under()) bare=bare->under();
        std::vector<float> low(row*row), there(row*row);
        if (const auto* g=dynamic_cast<const Ground*>(bare); g && g->underside(t,n,low.data(),there.data())) continue;
        s->fill(t,n,h.data(),c.data());
        all.push_back(look(*s,t,h));
    }
    std::sort(all.begin(),all.end(),[](const Found& a, const Found& b) { return std::max(a.pillar,a.steep*4)>std::max(b.pillar,b.steep*4); });
    for (std::size_t i=0;i<std::min<std::size_t>(all.size(),5);++i) { const auto& f=all[i]; std::printf("%9.4f %10.4f step %6.2f m: steep %5.2f %%, pillar %.2f of its width, %.0f m, slope to %.0f deg\n",f.lat,f.lon,f.step,f.steep*100,f.pillar,f.tall,std::atan(f.slope)*180/kPi); }
    // Heights of a body that is not round count from its middle: the ends of its measured shape are walls to them. Listed, not judged.
    return all.empty() || (mesh.empty() && std::any_of(all.begin(),all.end(),[](const Found& f) { return f.pillar>1 || f.steep>.10; }));
}
