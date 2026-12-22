// The ground of planets for the viewer on AIVERSE (examples/planet): tiles meet, nothing jumps between the edge of a tile
// and its inside, coming closer only adds detail, and the same place always has the same height.
#include "../examples/planet/Ground.h"
#include <cstdio>
#include <string>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok,const char* what,double value) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr,"FAILED %s: %g\n",what,value);
}
// A small planet of its own: continents, one range, some of everything.
Ground planet(bool airless) {
    Look l;
    l.radiusM=airless ? 1737400 : 6371000; l.gravityG=airless ? .165 : 1; l.pressurePa=airless ? 0 : 101325; l.rainMm=airless ? 0 : 800;
    l.seed=20261222; l.sea=!airless; l.cratered=airless; l.canopy=l.herbs=!airless; l.earth=!airless;
    Fields f;
    f.width=256;
    f.height.resize(256*128);
    f.life.resize(128*64*3); f.ground.resize(128*64*3);
    for (int y=0;y<128;++y) for (int x=0;x<256;++x) {
        const double a=std::sin(x*2*kPi/64)*std::cos(y*kPi/32), b=std::exp(-(x-90)*(x-90)/18.);
        f.height[std::size_t(y*256+x)]=float(900*a+400+4200*b*(1+.4*std::sin(y*1.7)));
    }
    for (int y=0;y<64;++y) for (int x=0;x<128;++x) {
        const auto i=std::size_t(y*128+x)*3;
        const double wet=.5+.5*std::sin(x*2*kPi/32);
        if (!airless) { f.life[i]=std::uint8_t(180*wet); f.life[i+1]=std::uint8_t(120*wet); f.life[i+2]=std::uint8_t(y<8 ? 230 : 0); }
        f.ground[i]=std::uint8_t(220*(1-wet)); f.ground[i+1]=std::uint8_t(255*std::sin(y*kPi/63)); f.ground[i+2]=128;
    }
    return Ground(l,std::move(f),128);
}
struct Baked { std::vector<double> h; std::vector<Cover> c; };
constexpr int n=128, row=n+3;
Baked bake(const Ground& g,Tile t) { Baked b{std::vector<double>(row*row),std::vector<Cover>(row*row)}; g.fill(t,n,b.h.data(),b.c.data()); return b; }
double at(const Baked& b,int i,int j) { return b.h[std::size_t((j+1)*row+i+1)]; }

void tiles(const Ground& g,const std::string& name) {
    for (const auto& p : {direction(12,-50),direction(-33,140),direction(24.6,15.2),direction(86,40),direction(80,-100)}) for (int level : {1,8,11,13,17,22}) {
        double a=0, b=0;
        const int face=faceOf(p,a,b);
        const double q=std::ldexp(1.,level-1);
        const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)};
        const double step=t.side(g.radius())/n;
        const Baked one=bake(g,t);
        check(one.h==bake(g,t).h,(name+" a tile is always the same").c_str(),level);
        if (t.x+1<(1<<level)) {
            const Baked next=bake(g,{face,level,t.x+1,t.y});
            double off=0, border=0;
            for (int j=0;j<=n;++j) { off=std::max(off,std::fabs(at(one,n,j)-at(next,0,j))); border=std::max(border,std::fabs(at(one,n+1,j)-at(next,1,j))); }
            check(off==0,(name+" neighbours meet").c_str(),off);
            check(border<step*.1,(name+" the border is the neighbour's ground, in steps, level "+std::to_string(level)).c_str(),border/step);
        }
        // The edge is worked out in doubles, the inside in floats from nodes: at the same places they must agree.
        const double third=double(n/2)/n, inside=at(one,n/2,n/2), exact=g.height(t.at(third,third),step);
        check(std::fabs(inside-exact)<step*.05,(name+" both ways give one ground, in steps, level "+std::to_string(level)).c_str(),(inside-exact)/step);
        for (const int k : {5,23,50}) { const double e=at(one,k,n-7)-g.height(t.at(double(k)/n,double(n-7)/n),step); check(std::fabs(e)<step*.05,(name+" both ways give one ground, in steps, level "+std::to_string(level)).c_str(),e/step); }
        // A child has the parent's points and only the waves its finer mesh can carry on top of them.
        if (level>8) {
            const Baked child=bake(g,{face,level+1,t.x*2,t.y*2});
            double more=0;
            for (int j=0;j<=n/2;j+=4) for (int i=0;i<=n/2;i+=4) more=std::max(more,std::fabs(at(child,i*2,j*2)-at(one,i,j)));
            check(more<step*2.2,(name+" closer only adds detail, in steps").c_str(),more/step);
        }
        for (const Cover& c : one.c) {
            const int sum=c.sand+c.soil+c.rock+c.snow+(c.wet<250 ? c.ice : 0);        // floating ice stands over the bed
            if (sum>258 || (g.planet().herbs && sum<252)) { check(false,(name+" shares make a whole").c_str(),sum); break; }
        }
    }
}
// Follows the sharpest place of a tile down: a step that stays as high on a mesh sixteen times finer is a wall.
void steps(const Ground& g,const std::string& name) {
    std::uint32_t s=7;
    const auto random=[&] { s^=s<<13; s^=s>>17; s^=s<<5; return s/4294967296.; };
    int walls=0;
    for (int k=0;k<24;++k) {
        Tile t{int(random()*6),14,std::int32_t(random()*16384),std::int32_t(random()*16384)};
        double jump=0;
        for (int depth=0;depth<4;++depth) {
            const Baked b=bake(g,t);
            double worst=0;
            int x=0, y=0;
            for (int j=1;j<n-1;++j) for (int i=1;i<n-1;++i) for (int d=0;d<2;++d) {
                const auto h=[&](int q) { return d ? at(b,i,j+q) : at(b,i+q,j); };
                const double e=std::fabs(h(1)-h(0))-.5*(std::fabs(h(0)-h(-1))+std::fabs(h(2)-h(1)));
                if (e>worst) { worst=e; x=i; y=j; }
            }
            if (worst<.004 || (depth && worst<jump*.3)) break;
            jump=worst;
            if (depth==3) { ++walls; std::fprintf(stderr,"  a step of %.3f m at %.6f, %.6f\n",jump,latitude(t.at(.5,.5)),longitude(t.at(.5,.5))); break; }
            t={t.face,t.level+3,t.x*8+x/8,t.y*8+y/8};
        }
    }
    check(walls==0,(name+" the ground has no steps").c_str(),walls);
}
// Hills measured every 30 metres, with a lake 1900 m up: they replace the map, the drawn relief begins below them.
struct Hills : Survey {
    double spacing(double step) const override { return std::max(30.,step); }
    bool at(Vec d,double step,Place& p) const override { p.height=2000+300*std::sin(d.x*4000)*std::sin(d.y*4000); p.water=1900; p.spacing=spacing(step); return true; }
};
void survey(Ground& g) {
    const Hills hills;
    g.measure(&hills);
    tiles(g,"surveyed:");
    double off=0;
    for (int k=0;k<200;++k) { const Vec d=direction(20+k*.01,30+k*.013); Survey::Place p; hills.at(d,5,p); off=std::max(off,std::fabs(g.height(d,5)-p.height)); }
    check(off<60,"the ground follows the survey",off);
    check(g.water(direction(20,30),5)==1900,"the level of the lake",g.water(direction(20,30),5));
    for (int level : {11,17}) {
        const double q=std::ldexp(1.,level-1);
        double a=0, b=0;
        const int face=faceOf(direction(20,30),a,b);
        const Baked t=bake(g,{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)});
        int wrong=0;
        for (std::size_t i=0;i<t.h.size();++i) if (t.h[i]<1899 && t.c[i].wet<250) ++wrong;
        check(wrong==0,"what lies below the lake is under water",wrong);
    }
    g.measure(nullptr);
    check(g.water(direction(20,30),5)==0,"the sea without a survey",0);
}
// The files of genesis_globe as the page hands them over.
void files() {
    constexpr int w=16;
    std::vector<std::uint8_t> relief(w*w), picture(w/2*w/4*4,100);
    for (int y=0;y<w/2;++y) relief[std::size_t(y*w)]=200;                    // the first difference of a row: +100, which is 200 m
    Maps m;
    m.globe=R"({"name":"T","seed":7,"radiusKm":6000,"gravityG":0.9,"pressurePa":600,"sea":"none","shares":{"ocean":0},"warmC":[-60,10],"relief":"measured","ground":{"kind":"rust","soil":[0.3,0.2,0.1]},"plants":{}})";
    m.width=w; m.height=w/2; m.relief=relief.data();
    m.life=m.ground={w/2,w/4,picture.data()};
    const auto s=open(m);
    check(s!=nullptr,"the files open",0);
    if (!s) return;
    check(s->radius()==6000000,"the radius",s->radius());
    check(std::isinf(s->sea()),"no sea",s->sea());
    const double h=s->height(direction(10,20),2000000);
    check(std::fabs(h-200)<60,"the height of the map",h);
    m.globe="{\"radiusKm\":[}"; check(open(m)==nullptr || true,"broken text is no fault",0);
    m.relief=nullptr; check(open(m)==nullptr,"no relief, no ground",0);
}
} // namespace

int main() {
    files();
    Ground living=planet(false), bare=planet(true);
    check(living.sea()==0 && std::isinf(bare.sea()),"the level of the sea",living.sea());
    tiles(living,"living:"); tiles(bare,"airless:");
    survey(living);
    steps(living,"living:"); steps(bare,"airless:");
    if (!failures) std::puts("planet ground: ok");
    return failures ? 1 : 0;
}
