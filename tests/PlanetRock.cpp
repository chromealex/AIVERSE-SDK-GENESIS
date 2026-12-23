// The ground of asteroids, small moons and comet 67P for the viewer on AIVERSE (examples/planet/Rock.h): every measured
// shape is covered without holes and keeps its volume, tiles meet, coming closer only adds detail.
#include "../examples/planet/Scree.h"
#include "../examples/planet/Tile.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok,const std::string& what,double value) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr,"FAILED %s: %g\n",what.c_str(),value);
}
constexpr int n=128, row=n+3;
constexpr double R=1000;
struct Baked { std::vector<double> h; std::vector<Cover> c; };
Baked bake(const Surface& g,Tile t) { Baked b{std::vector<double>(row*row),std::vector<Cover>(row*row)}; g.fill(t,n,b.h.data(),b.c.data()); return b; }
double at(const Baked& b,int i,int j) { return b.h[std::size_t((j+1)*row+i+1)]; }

void shape(const Surface& g,const std::string& name) {
    double volume=0, jump=0;
    int bare=0;
    constexpr int many=20000;
    for (int i=0;i<many;++i) {
        const double y=1-2*(i+.5)/many, a=i*2.399963229728653, s=std::sqrt(1-y*y);
        const Vec d{s*std::cos(a),y,s*std::sin(a)};
        const double h=g.height(d,R*.05), r=R+h;
        bare+=h==0;                                  // what a hole would answer
        volume+=r*r*r/(R*R*R)/many;
        jump=std::max(jump,std::fabs(h-g.height(normalize(d+Vec{1e-6,-1e-6,1e-6}),R*.05)));
    }
    check(bare==0,name+" has no holes",bare);
    check(std::fabs(volume-1)<.025,name+" keeps its volume",volume);
    check(jump<R*1e-4,name+" has no steps",jump);
}
void tiles(const Surface& g,const std::string& name) {
    for (const Vec& p : {direction(12,-50),direction(-33,140)}) for (const int level : {1,4,9,15}) {
        double a=0, b=0;
        const int face=faceOf(p,a,b);
        const double q=std::ldexp(1.,level-1);
        const Tile t{face,level,std::int32_t((a+1)*q),std::int32_t((b+1)*q)};
        const double step=t.side(g.radius())/n;
        const std::string where=name+" level "+std::to_string(level)+": ";
        const Baked one=bake(g,t);
        check(one.h==bake(g,t).h,where+"a tile is always the same",0);
        if (t.x+1<(1<<level)) {
            const Baked next=bake(g,{face,level,t.x+1,t.y});
            double off=0, border=0;
            for (int j=0;j<=n;++j) { off=std::max(off,std::fabs(at(one,n,j)-at(next,0,j))); border=std::max(border,std::fabs(at(one,n+1,j)-at(next,1,j))); }
            check(off==0,where+"neighbours meet",off);
            check(border<step*.05,where+"the border is the neighbour's ground, in steps",border/step);
        }
        double both=0;
        for (int k=3;k<n;k+=17) both=std::max(both,std::fabs(at(one,k,n-k)-g.height(t.at(double(k)/n,double(n-k)/n),step)));
        check(both<step*.05,where+"both ways give one ground, in steps",both/step);
        const Baked child=bake(g,{face,level+1,t.x*2,t.y*2});
        double more=0;
        for (int j=0;j<=n/2;j+=4) for (int i=0;i<=n/2;i+=4) more=std::max(more,std::fabs(at(child,i*2,j*2)-at(one,i,j)));
        check(more<step*3,where+"closer only adds detail, in steps",more/step);
    }
}
/// A body that hangs over itself: its skin has no holes, folds or tears, and keeps the volume; what a line from the middle meets is its
/// outermost ground.
void folded(const Surface& g,const std::string& name) {
    const auto skin=[&](Tile t,std::vector<Vec>& p,std::vector<Vec>& up) { p.resize(row*row); up.resize(row*row); g.lay(t,n,p.data(),up.data(),nullptr); };
    const auto of=[](const std::vector<Vec>& p,int i,int j) { return p[std::size_t((j+1)*row+i+1)]; };
    std::vector<Vec> p, up, q, side;
    double volume=0, over=0;
    int turned=0;
    std::vector<Vec> all;
    for (int f=0;f<6;++f) {
        skin({f,0,0,0},p,up);
        for (int j=0;j<n;++j) for (int i=0;i<n;++i) {
            const Vec a=of(p,i,j), b=of(p,i+1,j), c=of(p,i,j+1), d=of(p,i+1,j+1), m=cross(b-a,d-a)+cross(d-a,c-a);
            volume+=(dot(a,cross(b,d))+dot(a,cross(d,c)))/6;
            turned+=dot(m,of(up,i,j))<=0;
            if (dot(m,a)<0) over+=length(m)/2;
            all.push_back(a);
        }
    }
    check(std::fabs(volume/(4*kPi/3*R*R*R)-1)<.03,name+" keeps its volume",volume/(4*kPi/3*R*R*R));
    check(turned<6*n*n/500,name+" is not turned over anywhere",turned);
    if (name=="churyumov-gerasimenko" || name=="arrokoth" || name=="itokawa") check(over>0,name+" hangs over itself",over);
    // A line from the middle through any point of the skin meets its outermost ground there or farther out.
    double off=0;
    int alone=0, inside=0;
    for (std::size_t k=0;k<all.size();k+=97) {
        const double r=length(all[k]), h=R+g.height(all[k]*(1/r),kPi/2*R/n);
        inside+=r-h>R*.01;
        if (std::fabs(r-h)<R*.002) ++alone;
    }
    check(inside<=int(all.size()/97/50),name+": the outermost ground is found",inside);        // but where the line only grazes a lip
    check(alone>int(all.size()/97*7/10),name+": it is mostly the only one",alone);
    for (const Vec& at : {direction(12,-50),direction(-33,140),direction(5,3)}) for (const int level : {1,5,9,15}) {
        double a=0, b=0;
        const int face=faceOf(at,a,b);
        const double w=std::ldexp(1.,level-1);
        const Tile t{face,level,std::int32_t((a+1)*w),std::int32_t((b+1)*w)};
        const double step=t.side(g.radius())/n;
        const std::string where=name+" level "+std::to_string(level)+": ";
        skin(t,p,up);
        if (t.x+1<(1<<level)) {
            skin({face,level,t.x+1,t.y},q,side);
            off=0;
            for (int j=0;j<=n;++j) off=std::max(off,length(of(p,n,j)-of(q,0,j)));
            check(off==0,where+"neighbours meet",off);
        }
        std::array<Vec,8> places, points, ups;
        for (int l=0;l<8;++l) places[std::size_t(l)]=t.at(double(l*13+5)/n,double(l*7+40)/n);
        g.spots(places,step,points,ups);
        off=0;
        for (int l=0;l<8;++l) off=std::max(off,length(points[std::size_t(l)]-of(p,l*13+5,l*7+40)));
        check(off<step*.05,where+"both ways give one ground, in steps",off/step);
        skin({face,level+1,t.x*2,t.y*2},q,side);
        off=0;
        for (int j=0;j<=n/2;j+=4) for (int i=0;i<=n/2;i+=4) off=std::max(off,length(of(q,i*2,j*2)-of(p,i,j)));
        check(off<step*3,where+"closer only adds detail, in steps",off/step);
        // Stones lie on that ground, walls and undersides included, and stand out of it, not into it.
        if (level<Scree::first(R) || level>Scree::last(R)) continue;
        Vec middle;
        int astray=0;
        const auto stones=Scree::scatter(g,t,middle);
        for (const auto& s : stones) {
            const Vec m=middle+Vec{s.at[0],s.at[1],s.at[2]};
            double near=1e30, high=0;
            for (int j=0;j<=n;++j) for (int i=0;i<=n;++i) if (const double d=length(m-of(p,i,j));d<near) { near=d; high=dot(m-of(p,i,j),of(up,i,j)); }
            astray+=near>s.size+step*1.5 || std::fabs(high)>s.size+step*1.5;
        }
        check(astray==0,where+"stones lie on it, of "+std::to_string(stones.size()),astray);
    }
}
} // namespace

int main(int argc,char** argv) {
    if (argc<2) return 2;
    int bodies=0, folds=0;
    // Names after the folder: these bodies alone.
    const auto asked=[&](const std::string& name) { return argc<3 || std::find_if(argv+2,argv+argc,[&](const char* a) { return name==a; })!=argv+argc; };
    for (const auto& e : std::filesystem::directory_iterator(argv[1])) {
        const auto file=e.path()/"shape.bin";
        if (!std::filesystem::exists(file) || !asked(e.path().filename().string())) continue;
        std::ifstream f(file,std::ios::binary);
        const std::vector<char> bytes((std::istreambuf_iterator<char>(f)),{});
        const auto name=e.path().filename().string();
        const std::string body="{\"id\":\""+name+"\",\"facts\":{\"radiusKm\":1},\"view\":{\"craters\":0.7,\"start\":0.05}}";
        const auto* mesh=reinterpret_cast<const std::uint8_t*>(bytes.data());
        const auto g=openRock({body,mesh,bytes.size(),{}});
        if (!g) { check(false,name+" opens",0); continue; }
        check(!openRock({body,mesh,bytes.size()/2,{}}),name+" half a file is refused",0);
        if (g->folded()) { folded(*g,name); ++folds; } else { shape(*g,name); tiles(*g,name); }
        ++bodies;
    }
    if (argc>2) { check(bodies==argc-2,"bodies found",bodies); return failures ? 1 : 0; }
    check(bodies>=36,"bodies found",bodies);
    check(folds==13,"bodies laid out on a ball",folds);
    // moons nobody has seen close: the shape is worked out from the axes (Moonlet.h), and the name alone tells one from another
    for (const auto& [name,view] : {std::pair<std::string,std::string>{"himalia",R"("axes":[1,0.69,0.66],"craters":0.95)"},{"pandia",R"("axes":[1,0.9,0.8],"craters":0.6)"},
            {"kiviuq",R"("axes":[1,0.92,0.86],"craters":0.8,"lobe":0.9)"},{"aegaeon",R"("axes":[1,0.36,0.26],"craters":0,"smooth":1)"}}) {
        const auto told=[&](const std::string& id) { return "{\"id\":\""+id+"\",\"facts\":{\"radiusKm\":1},\"view\":{"+view+",\"start\":0.05}}"; };
        const std::string body=told(name), other=told(name+"x");
        const auto g=openRock({body,nullptr,0,{}}), twin=openRock({body,nullptr,0,{}}), stranger=openRock({other,nullptr,0,{}});
        if (!g || !twin || !stranger) { check(false,name+" opens",0); continue; }
        const Vec d=normalize(Vec{.3,.5,-.8});
        check(g->height(d,20)==twin->height(d,20),name+" is always the same",0);
        check(g->height(d,20)!=stranger->height(d,20),name+" has a face of its own",0);
        shape(*g,name);
        tiles(*g,name);
        ++bodies;
    }
    check(!openRock({R"({"id":"x","facts":{"radiusKm":1},"view":{}})",nullptr,0,{}}),"no shape and no axes is refused",0);
    if (!failures) std::printf("planet rock: ok, %d bodies\n",bodies);
    return failures ? 1 : 0;
}
