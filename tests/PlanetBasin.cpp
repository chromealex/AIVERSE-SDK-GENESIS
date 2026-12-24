// The bowl among rocks (examples/planet/Basin.h): planet_basin systems.json. Its floor can be built on, rocks stand all round it but for one way out,
// the edge is no circle, nothing changes beyond its reach, and tiles tell the same as places and meet.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Basin.h"
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace genesis::planet;
static int bad=0;
static void check(bool ok, const char* what, double got) { std::printf("%s %s: %.6g\n",ok ? "ok  " : "FAILED",what,got); bad+=!ok; }

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream in(argv[1],std::ios::binary); const std::string all{std::istreambuf_iterator<char>(in),{}}; const auto key=all.find("\"basin\""); if (key==std::string::npos) return 2;
    std::size_t from=std::string::npos, end=0; for (auto k=all.find("\"numbers\"");k!=std::string::npos && k<key;k=all.find("\"numbers\"",k+9)) from=all.find('{',k);
    if (from==std::string::npos) return 2; end=from; int deep=0; do { deep+=all[end]=='{'; deep-=all[end]=='}'; ++end; } while (deep && end<all.size()); check(end>key,"the bowl belongs to the numbers of a planet",double(key));
    const auto m=imagine(all.substr(from,end-from),512); check(!m.globe.empty(),"the numbers make a planet",double(m.globe.size())); if (m.globe.empty()) return 1;
    const auto s=open({m.globe,m.width,m.width/2,m.relief.data(),{m.width/2,m.width/4,nullptr,m.life},{m.width/2,m.width/4,nullptr,m.ground},{},{}}); const auto* b=basinOf(s.get()); check(b!=nullptr,"a layer with the bowl",b!=nullptr); if (!b) return 1;
    // The floor: level enough for houses.
    double steep=0, off=0; for (int i=-10;i<=10;++i) for (int j=-10;j<=10;++j) if (i*i+j*j<=100) { const double x=i*90., y=j*90., h=b->height(b->place(x,y),4); off=std::max(off,std::fabs(h-b->base()-Basin::lie(x,y))); steep=std::max(steep,std::hypot(b->height(b->place(x+8,y),4)-h,b->height(b->place(x,y+8),4)-h)/8); }
    check(off<.02,"metres off the floor the houses stand on",off); check(steep<.12,"slope of the floor",steep);
    // Rocks all round, open one way only.
    int closed=0, open_=0; double least=1e9, most=0; for (int i=0;i<180;++i) { const double a=i*kPi/90, away=std::fabs(std::remainder(a-Basin::kGate,2*kPi)); double top=0, edge=0; for (double r=700;r<4600;r+=12) { const double h=b->height(b->place(r*std::cos(a),r*std::sin(a)),12)-b->base(); if (!edge && h>60) edge=r; top=std::max(top,h); }
        if (away>.35) { closed+=top>220; ++open_; if (edge) { least=std::min(least,edge); most=std::max(most,edge); } } }
    check(closed==open_,"directions shut by rocks, of all but the gate",double(closed)/open_); check(most/least>1.35,"the edge is no circle: farthest to nearest",most/least); check(least>900,"room for the town",least);
    // Somebody can walk out: along the gate the way never climbs a wall.
    double wall=0, was=0; for (double r=600;r<4400;r+=6) { double low=1e9; for (double w=-170;w<=170;w+=6) low=std::min(low,b->height(b->place(r*std::cos(Basin::kGate)-w*std::sin(Basin::kGate),r*std::sin(Basin::kGate)+w*std::cos(Basin::kGate)),6)); if (r>600) wall=std::max(wall,std::fabs(low-was)/6); was=low; } check(wall<.6,"steepest place of the way out",wall);
    double far=0; for (int i=0;i<60;++i) { const Vec d=b->place(7400*std::cos(i*.105),7400*std::sin(i*.105)); far=std::max(far,std::fabs(b->height(d,20)-b->under()->height(d,20))); } check(far<1e-6,"nothing changes beyond its reach, but for the rounding",far);
    for (const int level:{9,12,15,18}) {
        double a, c; const Vec d=b->place(1700,500); const int face=faceOf(d,a,c), k=1<<level, n=64; const Tile one{face,level,std::clamp(int((a+1)*.5*k),0,k-2),std::clamp(int((c+1)*.5*k),0,k-1)}, next{face,level,one.x+1,one.y};
        std::vector<double> h(std::size_t((n+3)*(n+3))), g=h; std::vector<Cover> look(h.size()); b->fill(one,n,h.data(),look.data()); b->fill(next,n,g.data(),look.data()); double gap=0, apart=0; for (int j=0;j<=n;++j) gap=std::max(gap,std::fabs(h[std::size_t((j+1)*(n+3)+n+1)]-g[std::size_t((j+1)*(n+3)+1)]));
        for (int j=0;j<=n;j+=8) for (int i=0;i<=n;i+=8) apart=std::max(apart,std::fabs(h[std::size_t((j+1)*(n+3)+i+1)]-b->height(one.at(double(i)/n,double(j)/n),one.side(b->radius())/n)));
        check(gap==0,"tiles meet, metres apart",gap); check(apart<.5,"places tell the same as tiles",apart); }
    return bad!=0;
}
