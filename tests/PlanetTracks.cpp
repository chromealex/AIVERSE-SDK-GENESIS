// Ruts and footprints in the ground of any body (examples/planet/Tracks.h): where the route runs and nowhere else, alike on
// neighbouring tiles, the same mark on every step, and the routes of the Moon as the site carries them.
#include "../examples/planet/Tracks.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

using namespace genesis::planet;
namespace {
constexpr double R=1737400;
int failures=0;
void check(bool ok,const char* what,double value) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr,"FAILED %s: %g\n",what,value);
}
struct Ball final : Surface {
    double radius() const override { return R; }
    double height(Vec,double) const override { return 100; }
    double sea() const override { return -1e30; }
    void fill(const Tile&,int n,double* h,Cover* c) const override {
        Cover grey; grey.color[0]=grey.color[1]=grey.color[2]=110;
        for (int i=0;i<(n+3)*(n+3);++i) { *h++=100; *c++=grey; }
    }
};
std::vector<std::uint8_t> file(unsigned kind,std::initializer_list<std::pair<double,double>> places) {
    std::vector<std::uint8_t> out;
    const auto word=[&](std::uint32_t v) { for (int i=0;i<4;++i) out.push_back(std::uint8_t(v>>(8*i))); };
    word(1); word(kind); word(1); word(std::uint32_t(places.size()));
    for (const auto& [la,lo]:places) { word(std::uint32_t(std::int32_t(std::lround(la*1e7)))); word(std::uint32_t(std::int32_t(std::lround(lo*1e7)))); }
    return out;
}
Tile over(double lat,double lon,int level) {
    double a=0, b=0; const int f=faceOf(direction(lat,lon),a,b); const double s=std::ldexp(2.0,-level);
    return {f,level,std::int32_t(std::floor((a+1)/s)),std::int32_t(std::floor((b+1)/s))};
}
struct Baked { std::vector<double> h; std::vector<Cover> c; };
constexpr int N=128, W=N+3;
Baked bake(const Surface& s,const Tile& t) { Baked b{std::vector<double>(W*W),std::vector<Cover>(W*W)}; s.fill(t,N,b.h.data(),b.c.data()); return b; }
/// The ground as a picture, sun low from the left; only to look at.
void picture(const Surface& s,double lat,double lon,int level,const std::string& path) {
    const Tile t=over(lat,lon,level); const double step=t.side(R)/N; constexpr int M=5;
    std::vector<std::uint8_t> out(std::size_t(M*N)*std::size_t(M*N));
    for (int v=0;v<M;++v) for (int u=0;u<M;++u) {
        const Baked b=bake(s,{t.face,t.level,t.x+u-M/2,t.y+v-M/2});
        for (int j=0;j<N;++j) for (int i=0;i<N;++i) {
            const auto at=[&](int x,int y) { return b.h[std::size_t((y+1)*W+x+1)]; };
            const double dx=(at(i+1,j)-at(i-1,j))/(2*step), dy=(at(i,j+1)-at(i,j-1))/(2*step), k=(.45+dx*.85+dy*.25)/std::sqrt(1+dx*dx+dy*dy), c=b.c[std::size_t((j+1)*W+i+1)].color[0]/110.;
            out[std::size_t((M*N-1-(v*N+j))*M*N+u*N+i)]=std::uint8_t(std::clamp(k*c*c*300,0.,255.));
        }
    }
    std::ofstream f(path,std::ios::binary); f<<"P5\n"<<M*N<<" "<<M*N<<"\n255\n"; f.write(reinterpret_cast<const char*>(out.data()),std::streamsize(out.size()));
}
} // namespace

namespace {
/// A heavy foot: pressed where it stood, soil heaped round it, nothing beyond, a left one the mirror of a right one, alike in fill() and height().
void paw() {
    const Vec d=direction(20,40), e=normalize(cross(Vec{0,1,0},d)), n=cross(d,e); const auto print=[&](int side) { auto g=Tracks::bare(std::make_unique<Ball>()); static_cast<Tracks*>(g.get())->paw(d,0,false,side,1); return g; };
    const auto left=print(1), right=print(-1); double low=0, high=0, uneven=0, far=0;
    for (int j=-80;j<=80;++j) for (int i=-80;i<=80;++i) {
        const double x=i*.01, y=j*.01; const double h=left->height(normalize(d+(e*x+n*y)*(1/R)),.004)-100, m=right->height(normalize(d+(e*-x+n*y)*(1/R)),.004)-100;
        low=std::min(low,h); high=std::max(high,h); if (h<-.02 && m>-.005) uneven+=1; if (std::hypot(x,y)>.72) far=std::max(far,std::fabs(h));
    }
    check(low<-.03 && low>-.08,"a heavy foot goes in by some centimetres",low); check(high>.008 && high<.06,"soil lies round it",high); check(uneven<200,"left and right are mirrors",uneven); check(far<1e-9,"nothing beyond the print",far);
    double a, b; const int face=faceOf(d,a,b); int level=1; while (Tile{0,level,0,0}.side(R)/32>.012) ++level; const double k=std::ldexp(1.0,level); const Tile t{face,level,int((a+1)/2*k),int((b+1)/2*k)}; std::vector<double> h(35*35); std::vector<Cover> c(35*35); left->fill(t,32,h.data(),c.data());
    double apart=0; for (int j=0;j<=32;++j) for (int i=0;i<=32;++i) apart=std::max(apart,std::fabs(h[std::size_t((j+1)*35+i+1)]-left->height(t.at(i/32.,j/32.),t.side(R)/32))); check(apart<1e-6,"tiles carry what height() says",apart);
    // Lumps of soil at the rim: every one on one tile only, none deep under the foot, on the ground as it is now.
    int clods=0, inside=0; double off=0; for (int up=level-6;up<=level+2;++up) { const double all=std::ldexp(1.0,up), cell=Tile{0,up,0,0}.side(R)/32; const int x=int((a+1)/2*all), y=int((b+1)/2*all);
        for (int j=-40;j<=40;++j) for (int i=-40;i<=40;++i) { const Tile q{face,up,x+i,y+j}; if (length(q.at(.5,.5)-d)*R>1+q.side(R)) continue; std::vector<Surface::Boulder> some; left->boulders(q,cell*.11,cell*.22,some);
            for (const auto& s:some) { ++clods; inside+=left->trodden(s.dir)>.9 && s.radius>.012; off=std::max(off,std::fabs(100+left->height(s.dir,.004)-100-s.foot)); check(s.clod && s.radius<.04 && length(s.dir-d)*R<.7,"a lump of soil lies by the print",s.radius); } } }
    check(clods>120 && clods<=260,"lumps of soil round the print",clods); check(inside<12,"the large ones not under the foot",inside); check(off<.02,"they lie on the ground",off); check(left->trodden(d)==1 && left->trodden(normalize(d+e*(.68/R)))==0,"trodden inside, not beside",0);
}
}
int main(int argc,char** argv) {
    paw();
    if (argc<2) return 2;
    const double metre=180/kPi/R;                          // degrees
    const auto line=file(Tracks::lrv,{{10,20},{10,20+30*metre},{10+20*metre,20+50*metre}});
    const auto g=Tracks::press(std::make_unique<Ball>(),line);
    const auto depth=[&](double east,double north,double step) { return g->height(direction(10+north*metre,20+east*metre),step)-100; };
    const double left=depth(10,.915,.01), right=depth(10.4,-.915,.01);
    check(left<-.006 && left>-.02,"the left rut is pressed",left);
    check(right<-.006 && right>-.02,"the right rut is pressed",right);
    check(depth(10,0,.01)==0,"nothing between the ruts",depth(10,0,.01));
    check(depth(10,6,.01)==0 && depth(-3,.915,.01)==0,"nothing beside the route and before its start",depth(-3,.915,.01));
    check(Tracks::press(std::make_unique<Ball>(),std::span(line).first(line.size()-3))->height(direction(10+.915*metre,20+10*metre),.01)==100,"a broken file leaves the ground",0);
    // Tiles: the same bits as height() on the shared edge, a neighbour agrees.
    int pressed=0;
    for (int level=14;level<=22;++level) {
        const Tile t=over(10+.915*metre,20+10*metre,level), next{t.face,level,t.x+1,t.y};
        const Baked a=bake(*g,t), b=bake(*g,next);
        double worst=0, low=0; int dark=0;
        for (int j=-1;j<=N+1;++j) {
            for (int i=-1;i<=1;++i) worst=std::max(worst,std::fabs(a.h[std::size_t((j+1)*W+N+i+1)]-b.h[std::size_t((j+1)*W+i+1)]));
            for (int i=-1;i<=N+1;++i) { low=std::min(low,a.h[std::size_t((j+1)*W+i+1)]-100); dark+=a.c[std::size_t((j+1)*W+i+1)].color[0]<110; }
        }
        check(worst<1e-7,"neighbours meet",worst);
        if (t.side(R)/N<=.05) { check(low<-.005,"a fine tile holds the rut",low); ++pressed; }
        if (t.side(R)/N<=2) check(dark>10,"the route is seen as a darker line",dark);
    }
    check(pressed>=3,"fine levels tried",pressed);
    // A walk: prints left and right in turn, bare ground between them.
    const auto w=Tracks::press(std::make_unique<Ball>(),file(Tracks::boots,{{10,20},{10,20+20*metre}}));
    double in=0, on=0;
    for (int i=0;i<4000;++i) { const double h=w->height(direction(10+((i%5)*.05-.1)*metre,20+(i*.005)*metre),.004)-100; in+=h<-.008; on+=h==0; }
    check(in>400 && in<2400,"soles press a part of the way",in); check(on>400,"bare ground between the prints",on);
    // Craters of falls: a bowl with a flat floor and a rim, ejecta on the ground, nothing far away; from afar no relief of it.
    const auto fall=[&](double east,double north,double wide,double deep,bool dark) {
        auto f=file(Tracks::crater|(dark ? 1024u : 0u),{{10-north/2*metre,20-east/2*metre/std::cos(10*kPi/180)},{10+north/2*metre,20+east/2*metre/std::cos(10*kPi/180)}});
        const auto w=std::uint32_t(std::lround(wide*100))|std::uint32_t(std::lround(deep*100))<<16; for (int i=0;i<4;++i) f[std::size_t(8+i)]=std::uint8_t(w>>(8*i));
        return f;
    };
    const auto pit=Tracks::press(std::make_unique<Ball>(),fall(0,15,14.9,2.2,false)), gouge=Tracks::press(std::make_unique<Ball>(),fall(25,0,2.5,.35,true));
    const auto dip=[&](const Surface& s,double east,double north,double step) { return s.height(direction(10+north*metre,20+east*metre/std::cos(10*kPi/180)),step)-100; };
    check(std::fabs(dip(*pit,0,0,.05)+2.2)<.02 && std::fabs(dip(*pit,1.2,1.2,.05)+2.2)<.1,"the floor of a crater",dip(*pit,0,0,.05));
    double rim=0; for (int i=0;i<64;++i) rim+=dip(*pit,8*std::cos(i*kPi/32),8*std::sin(i*kPi/32),.05)/64;
    check(rim>.15 && rim<.7,"its rim",rim);
    check(dip(*pit,75,0,.05)==0 && dip(*pit,0,0,30)==0,"nothing far away and from afar",dip(*pit,75,0,.05));
    check(dip(*gouge,8,0,.05)<-.15 && dip(*gouge,0,8,.05)>-.01,"a gouge is long and narrow",dip(*gouge,8,0,.05));
    for (int level=15;level<=22;++level) {
        const Tile t=over(10+7*metre,20,level); const Baked a=bake(*pit,t), b=bake(*pit,{t.face,level,t.x+1,t.y}); double worst=0; int light=0;
        for (int j=-1;j<=N+1;++j) for (int i=-1;i<=1;++i) worst=std::max(worst,std::fabs(a.h[std::size_t((j+1)*W+N+i+1)]-b.h[std::size_t((j+1)*W+i+1)]));
        for (const auto& c:a.c) light+=c.color[0]>112;
        check(worst<1e-6,"neighbours meet at a crater",worst); if (t.side(R)/N<4 && t.side(R)>30) check(light>20,"light ejecta",light);
    }
    // The Moon.
    std::ifstream f(argv[1],std::ios::binary);
    const std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
    const auto moon=Tracks::press(std::make_unique<Ball>(),{reinterpret_cast<const std::uint8_t*>(bytes.data()),bytes.size()});
    check(dynamic_cast<const Tracks*>(moon.get())!=nullptr,"the routes of the Moon are read",double(bytes.size()));
    int marks=0;
    for (const auto& [la,lo] : {std::pair{.67416,23.47314},{38.3151705,-35.0079815},{25.8323185,30.9221468},{44.1208,-19.5122},{26.13174,3.63803},{-8.9729,15.5037},{20.1896,30.7769}}) {
        const Baked b=bake(*moon,over(la,lo,17)); int n=0; for (const auto& c:b.c) n+=c.color[0]<110; marks+=n>40; check(n>40,"a landing place has its tracks",la);
    }
    if (argc>2) {
        const std::string to=argv[2];
        picture(*g,10,20+30*metre,19,to+"/turn.pgm"); picture(*g,10+.915*metre,20+10*metre,22,to+"/rut.pgm"); picture(*w,10,20+10*metre,22,to+"/boots.pgm");
        picture(*pit,10,20,17,to+"/pit.pgm"); picture(*pit,10,20,18,to+"/pit_near.pgm"); picture(*gouge,10,20,17,to+"/gouge.pgm");
        picture(*moon,.67416,23.47314,17,to+"/apollo11.pgm"); picture(*moon,38.3151705,-35.0079815,17,to+"/lunokhod.pgm"); picture(*moon,-3.0128,-23.4219,15,to+"/apollo12.pgm");
    }
    if (!failures) std::printf("planet tracks: ok, %d places\n",marks);
    return failures ? 1 : 0;
}
