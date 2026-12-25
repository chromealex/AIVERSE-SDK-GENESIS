// The pyramids and the Great Wall (examples/planet/Stoneworks.h): sizes as measured, pieces of a level that lie side by side once, no gap between bays of the wall,
// nothing that hangs over the ground, and triangles a phone can carry.
#include "../examples/planet/EarthPatches.h"
#include "../examples/planet/Stoneworks.h"
#include <cstdio>
#include <functional>
#include <map>
#include <set>

using namespace genesis::planet;
namespace st=genesis::planet::stones;
namespace {
int failures=0;
void check(bool ok, const char* what, double value) { if (!ok) { if (++failures<40) std::fprintf(stderr,"FAILED %s: %g\n",what,value); } }
struct Plain final : Surface {
    double radius() const override { return 6371000; }
    double sea() const override { return 0; }
    double height(Vec d, double) const override { return 300+60*std::sin(d.x*9000)*std::cos(d.z*7000); }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override { for (int j=0;j<n+3;++j) for (int i=0;i<n+3;++i) { height[j*(n+3)+i]=this->height(normalize(tile.at(double(i-1)/n,double(j-1)/n)),1); if (cover) { Cover c; c.trees=200; cover[j*(n+3)+i]=c; } } }
};
Tile tileOf(Vec d, int level) { return st::tileAt(d,level); }
struct Read { st::Head head{}; std::vector<st::Point> points; std::vector<std::uint32_t> index; };
Read read(const Surface& s, const Tile& t) { std::vector<std::uint8_t> b; st::grow(s,t,b); Read r; if (b.size()<sizeof r.head) return r; std::memcpy(&r.head,b.data(),sizeof r.head); r.points.resize(r.head.points); r.index.resize(r.head.corners); std::memcpy(r.points.data(),b.data()+sizeof r.head,r.points.size()*sizeof(st::Point)); std::memcpy(r.index.data(),b.data()+sizeof r.head+r.points.size()*sizeof(st::Point),r.index.size()*4); return r; }
Vec at(const Read& r, std::uint32_t i) { const auto& p=r.points[i]; return Vec{r.head.middle[0],r.head.middle[1],r.head.middle[2]}+Vec{p.at[0],p.at[1],p.at[2]}; }
}

int main() {
    const Plain plain; Patches land(std::make_unique<Plain>(),earthPatches()); const double R=6371000;
    { double z=0; for (const float c:st::kKhufu) z+=c*.01; check(std::size(st::kKhufu)==203 && std::fabs(z-138.75)<.9,"height of the Great Pyramid",z); }
    // Everything of each level: the tiles about the middle of each area.
    const std::vector<std::uint64_t> held[3]{{},st::walled(1),st::walled(2)}; double tallest=0, heaviest=0;
    for (int area=0;area<3;++area) for (int level=st::kCoarse;level<=st::kFine;++level) {
        const auto& a=st::kAreas[area]; std::set<std::array<int,3>> done; std::size_t triangles=0, tiles=0, most=0; const double side=10007543/std::ldexp(1.,level), reach=area ? (level>16 ? 900 : 3000) : 900; const double cx=area==1 ? 200 : area==2 ? -500 : 100, cy=area ? -300 : 0;
        for (double y=-reach;y<=reach;y+=side*.6) for (double x=-reach;x<=reach;x+=side*.6) { const auto t=tileOf(st::over(a,cx+x,cy+y),level); if (!done.insert({t.face,t.x,t.y}).second) continue; const auto r=read(land,t); if (area) check(r.index.empty() || std::binary_search(held[area].begin(),held[area].end(),st::code(t)),"a tile whose wall nobody asks for",level); if (r.index.empty()) continue; ++tiles; triangles+=r.index.size()/3; most=std::max(most,r.index.size()/3);
            for (const auto i:r.index) if (i>=r.points.size()) { check(false,"a corner without a point",i); break; }
            for (const auto& p:r.points) if (!std::isfinite(p.at[0]+p.at[1]+p.at[2]+p.u+p.v)) { check(false,"a point that is no number",level); break; }
            if (!area) for (std::uint32_t i=0;i<r.points.size();i+=7) tallest=std::max(tallest,length(at(r,i))-R); }
        std::printf("area %d level %d: %zu tiles, %zu triangles, the heaviest %zu\n",area,level,tiles,triangles,most); heaviest=std::max(heaviest,double(most)); check(triangles>0,"nothing stands at a level",level);
    }
    check(std::fabs(tallest-(70.1+136.4))<1.5,"the highest stone at Giza",tallest); check(heaviest<330000,"a tile too heavy",heaviest);
    // The ground: the pavement of a pyramid level, its foot in sand and never bare; under the wall no gap, on it no tree.
    for (const auto& p:st::kPyramids) for (double u=-1;u<=1;u+=.05) for (int s=0;s<4;++s) { const double o=1.0; const double x=p.x+(s&1 ? u*p.a : (s ? -1 : 1)*(p.a+o)), y=p.y+(s&1 ? (s==1 ? 1 : -1)*(p.b+o) : u*p.b), h=land.height(st::over(st::kAreas[0],x,y),1)-p.level; check(h>-1.6 && h<3.4,"the ground at the foot of a pyramid",h); }
    double open=1e9, high=0; for (int i=0;i<st::kChains;++i) { const auto c=st::chain(i); const auto& a=st::kAreas[c.area]; double last=0; for (double t=0;t<=c.count-1;t+=.5) { const auto s=st::stand(c,t); check(s.deck-s.ground>3 && s.deck-s.ground<9,"height of the wall",s.deck-s.ground); if (t>0) check(std::fabs(s.deck-last)<.5*st::kStep*1.45,"a jump in the pavement",s.deck-last); last=s.deck;
        if (!c.kept && i%3) continue; for (const int side:{-1,1}) { const double w=st::topWide(c)/2+.8; const double h=land.height(st::over(a,s.x-s.ay*side*w,s.y+s.ax*side*w),1)-s.ground; open=std::min(open,h); high=std::max(high,h); } } }
    std::printf("the ground at the foot of the wall lies %.2f .. %.2f m from its line\n",open,high); check(open>-st::kDeep+.6,"a foot of the wall that hangs",open); check(high<4.2,"a wall under the ground",high);
    // Two bays that meet have the same corners: along the rebuilt wall every end of a side is met by another one.
    { const auto r=[&] { int best=0; for (int i=0;i<st::kChains;++i) if (st::chain(i).kept && st::chain(i).count>st::chain(best).count) best=i; for (int i=0;i<st::kChains;++i) if (st::chain(i).kept) best=i; return best; }(); const auto c=st::chain(r); const auto s=st::stand(c,20.4); const auto q=read(land,tileOf(st::over(st::kAreas[c.area],s.x,s.y),st::kFine)); std::map<std::array<long,3>,int> met; int alone=0, all=0;
        for (std::uint32_t i=0;i<q.points.size();++i) if (q.points[i].stuff==st::Courses) { const auto& p=q.points[i].at; ++met[{std::lround(p[0]*50),std::lround(p[1]*50),std::lround(p[2]*50)}]; } for (const auto& [k,n]:met) { ++all; alone+=n<2; } check(all>20 && alone<all/3,"bays that do not meet",alone); }
    // What a view costs: every tile the rule of world/Stoneworks.h draws round an eye, all round and not only in the picture.
    { struct Eye { const char* name; int area; double x, y, up; }; for (const Eye e:{Eye{"foot of the Great Pyramid",0,328,470,62},Eye{"before the Sphinx",0,740,-90,27},Eye{"over Giza",0,200,-900,700},Eye{"on the wall at Mutianyu",2,-453,49,640},Eye{"over Mutianyu",2,-453,-250,900},Eye{"on the ruin at Jiankou",2,-3050,1831,862}}) for (const double k:{1.55,.95}) {
        const auto& a=st::kAreas[e.area]; const Vec eye=st::over(a,e.x,e.y)*(R+e.up); std::size_t triangles=0, bytes=0, tiles=0; const std::function<void(const Tile&)> go=[&](const Tile& t) { if (e.area && !std::binary_search(held[e.area].begin(),held[e.area].end(),st::code(t))) return; const double side=t.side(R), way=std::max(length(normalize(t.at(.5,.5))*(R+e.up*.7)-eye)-side*.75,0.); if (e.area && way>15000) return;
            if (t.level<st::kFine && way<side*k) { for (int q=0;q<4;++q) go({t.face,t.level+1,t.x*2+(q&1),t.y*2+(q>>1)}); return; } const auto r=read(land,t); if (r.index.empty()) return; ++tiles; triangles+=r.index.size()/3; bytes+=r.points.size()*sizeof(st::Point)+r.index.size()*4; };
        const auto m=st::tileAt(direction(a.lat,a.lon),st::kCoarse); const int n=int(a.reach/900)+2; for (int y=-n;y<=n;++y) for (int x=-n;x<=n;++x) go({m.face,m.level,m.x+x,m.y+y}); std::printf("%s, %s: %zu tiles, %zu thousand triangles, %.1f MB\n",e.name,k>1 ? "computer" : "phone",tiles,triangles/1000,bytes/1048576.); check(bytes<(k>1 ? 64e6 : 34e6),"a view too heavy",bytes/1e6); } }
    // No gaps where tiles of different levels meet: the masonry of a whole view, seen from straight above.
    { struct Eye { int area; double x, y, up, half, cell; }; for (const Eye e:{Eye{0,200,-250,220,118,.5},Eye{0,-200,230,120,118,.5},Eye{2,-453,49,640,420,.4}}) {
        const auto& a=st::kAreas[e.area]; const Vec eye=st::over(a,e.x,e.y)*(R+e.up); const double ox=e.area ? e.x : st::kPyramids[1].x, oy=e.area ? e.y : st::kPyramids[1].y; const int n=int(2*e.half/e.cell); std::vector<float> top(std::size_t(n)*std::size_t(n),-1e9f); std::set<int> levels;
        const std::function<void(const Tile&)> go=[&](const Tile& t) { const double side=t.side(R), way=std::max(length(normalize(t.at(.5,.5))*(R+e.up*.7)-eye)-side*.75,0.); double tx, ty; st::flat(a,normalize(t.at(.5,.5)),tx,ty); if (std::hypot(tx-ox,ty-oy)>e.half*1.5+side) return;
            if (t.level<st::kFine && way<side*1.55) { for (int q=0;q<4;++q) go({t.face,t.level+1,t.x*2+(q&1),t.y*2+(q>>1)}); return; } const auto r=read(land,t); if (r.index.empty()) return; levels.insert(t.level);
            std::vector<std::array<double,3>> p; for (std::uint32_t i=0;i<r.points.size();++i) { const Vec v=at(r,i); double x, y; st::flat(a,normalize(v),x,y); p.push_back({(x-ox+e.half)/e.cell,(y-oy+e.half)/e.cell,length(v)-R}); }
            for (std::size_t i=0;i<r.index.size();i+=3) { const auto &A=p[r.index[i]], &B=p[r.index[i+1]], &C=p[r.index[i+2]]; const double d=(B[0]-A[0])*(C[1]-A[1])-(B[1]-A[1])*(C[0]-A[0]); if (d<1e-9) continue;      // faces that look down or stand upright close nothing
                for (int y=std::max(0,int(std::min({A[1],B[1],C[1]})));y<=std::min<double>(n-1,std::max({A[1],B[1],C[1]}));++y) for (int x=std::max(0,int(std::min({A[0],B[0],C[0]})));x<=std::min<double>(n-1,std::max({A[0],B[0],C[0]}));++x) {
                    const double u=((B[0]-A[0])*(y-A[1])-(B[1]-A[1])*(x-A[0]))/d, v=((x-A[0])*(C[1]-A[1])-(y-A[1])*(C[0]-A[0]))/d; if (u<-1e-3 || v<-1e-3 || u+v>1+1e-3) continue; auto& o=top[std::size_t(y*n+x)]; o=std::max(o,float(A[2]+(B[2]-A[2])*v+(C[2]-A[2])*u)); } } };
        const auto m=st::tileAt(direction(a.lat,a.lon),st::kCoarse); for (int y=-2;y<=2;++y) for (int x=-2;x<=2;++x) go({m.face,m.level,m.x+x,m.y+y}); int all=0, open=0;
        if (!e.area) { const auto& p=st::kPyramids[1]; for (int y=0;y<n;++y) for (int x=0;x<n;++x) { const double far=std::max(std::fabs(x*e.cell-e.half),std::fabs(y*e.cell-e.half)); if (far>p.a-6) continue; ++all; open+=top[std::size_t(y*n+x)]<p.level+std::min((p.a-far)/p.run,p.high)-9; } }
        else for (int i=0;i<st::kChains;++i) { const auto c=st::chain(i); if (c.area!=e.area) continue; for (double t=.2;t<c.count-1.2;t+=.05) { const auto s=st::stand(c,t); const int x=int(std::lround((s.x-ox+e.half)/e.cell)), y=int(std::lround((s.y-oy+e.half)/e.cell)); if (x<0 || y<0 || x>=n || y>=n) continue; ++all; open+=top[std::size_t(y*n+x)]<s.deck-3.2; } }
        std::printf("seen from above, area %d: %zu levels, %d places, %d open\n",e.area,levels.size(),all,open); check(levels.size()>1 && all>1000,"a view of several levels",double(all)); check(open<=all/20000,"a gap between tiles of different levels",open); } }
    // Trees keep off the wall.
    { const auto c=st::chain(6); const auto s=st::stand(c,40); const auto t=tileOf(st::over(st::kAreas[c.area],s.x,s.y),16); constexpr int n=32; std::vector<double> h((n+3)*(n+3)); std::vector<Cover> v(h.size()); land.fill(t,n,h.data(),v.data()); int bare=0, wood=0; for (const auto& o:v) { bare+=o.trees==0; wood+=o.trees==200; } check(bare>20 && wood>200,"trees on the wall",bare); }
    std::printf(failures ? "%d failures\n" : "ok\n",failures); return failures!=0;
}
