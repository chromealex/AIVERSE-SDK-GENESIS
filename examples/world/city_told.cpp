// Towns of very different bodies on one and the same made-up bay (src/City.h, docs/city.md), so that whatever differs comes from the body: one JSON a people; tools/world/city_map.py draws them.
//   city_told WHO YEARS STEP out.json YEAR,YEAR,...      WHO: feet, wing, swim, one
#include "City.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>

using namespace aiverse::genesis;
namespace {
/// A bay in the south, a river into it, hills in the north; metres.
struct Bay { static double noise(double x, double y, double s) { const double X=x/s, Y=y/s, fx=std::floor(X), fy=std::floor(Y), u=X-fx, v=Y-fy, a=u*u*(3-2*u), b=v*v*(3-2*v); const auto h=[&](int i, int j) { return city::detail::hash(11,std::uint64_t(std::int64_t(fx)+i+100000),std::uint64_t(std::int64_t(fy)+j+100000)); }; return (h(0,0)*(1-a)+h(1,0)*a)*(1-b)+(h(0,1)*(1-a)+h(1,1)*a)*b-.5; }
    static double shore(double x, double y) { return y+330+70*std::sin(x/260+.6)+34*std::sin(x/97+2)+90*std::exp(-(x-330)*(x-330)/3.2e4); }
    static double river(double x, double y) { return x+250-70*std::sin(y/210)-28*std::sin(y/83+1)-.10*y; }
    static double raw(double x, double y) { const double s=shore(x,y); double h=s>0 ? 2.2*(1-std::exp(-s/30))+s*.018+26*(1-std::exp(-std::max(0.,s-120)*std::max(0.,s-120)/2.6e5))*(.55+noise(x,y,330)) : s*.075-(s<-60 ? (s+60)*-.03 : 0)-(.5+noise(x,y,140))*std::min(9.,-s*.05); if (s>0) h+=(5*noise(x,y,120)+2*noise(x,y,47))*std::min(1.,s/90); if (s>0) { const double q=(x-160)*(x-160)+(y+20)*(y+20); h+=17*std::exp(-q/1.1e4); } return h; }
    static double high(double x, double y) { const double r=std::fabs(river(x,y)), h=raw(x,y); if (shore(x,y)<0) return h; const double k=std::exp(-r*r/2.4e3); return h*(1-k)+std::min(h,1.0)*k; }
    static double water(double x, double y) { if (shore(x,y)<0) return std::max(.05,-raw(x,y)); const double r=std::fabs(river(x,y)); return r<13 ? 2.4*(1-r*r/169)+.05 : 0; } };
}
int main(int argc, char** argv) {
    if (argc<6) { std::fprintf(stderr,"city_told WHO YEARS STEP out.json YEARS,TO,KEEP\n"); return 2; } city::Folk f; const std::string who=argv[1]; f.seed=7; std::vector<city::Spot> vents;
    // Numbers of the bodies: feet Vihor (src/Kindred.h); wing and swim from the sheets of src/Minds.h; one the folk of Nox.
    if (who=="feet") { f.heightM=1.44; f.kg=33; f.gravity=7.3; f.speed=1.07; f.loadKg=19; f.foodKgDay=1.1; f.bond=.97; f.rival=.29; f.memory=.6; f.beasts=.43; f.warmC=17; f.good=.35; f.fieldM2=3200; f.cart=7; f.bears=2.4; }
    else if (who=="wing") { f.go=city::Go::wing; f.heightM=1.6; f.kg=85; f.gravity=2.65; f.airDense=1; f.speed=8; f.loadKg=26; f.foodKgDay=2.3; f.span=4.6; f.bond=.6; f.rival=.4; f.memory=.5; f.beasts=.6; f.warmC=9; f.good=.3; f.fieldM2=5200; f.cart=6; f.bears=5; f.kin=5; f.wallHours=8; }
    else if (who=="swim") { f.go=city::Go::swim; f.fire=false; f.heightM=2.1; f.kg=370; f.gravity=18; f.speed=.9; f.loadKg=260; f.foodKgDay=3.4; f.bond=.7; f.rival=.35; f.memory=.7; f.beasts=.7; f.warmC=5; f.good=.3; f.fieldM2=5200; f.cart=1; f.bears=4; f.wallHours=9; f.births=.010; f.founders=90; vents={{-150,-560},{40,-610},{120,-540},{330,-660}}; }
    else if (who=="one") { f.oneMind=true; f.fire=false; f.heightM=1.9; f.kg=80; f.gravity=9; f.speed=1.5; f.loadKg=40; f.foodKgDay=1.6; f.bond=1; f.rival=0; f.memory=.6; f.beasts=.3; f.good=.4; f.fieldM2=3000; f.cart=2; f.bears=6; f.births=.016; f.wallHours=7; f.founders=300; }
    else return 2;
    const auto g=city::ground(1000,2,Bay::high,Bay::water,vents); std::vector<double> keep; { std::stringstream s(argv[5]); std::string a; while (std::getline(s,a,',')) keep.push_back(std::atof(a.c_str())); }
    const auto o=city::live(g,f,std::atof(argv[2]),std::atof(argv[3]),keep); std::FILE* out=std::fopen(argv[4],"w"); if (!out) return 1; std::fprintf(out,"{\"who\":\"%s\",\"n\":250,\"c\":8,\"high\":[",who.c_str()); for (int y=0;y<250;++y) for (int x=0;x<250;++x) std::fprintf(out,"%s%.1f",x+y ? "," : "",g.high[std::size_t(g.at(x*4+2,y*4+2))]); std::fputs("],\"wet\":[",out); for (int y=0;y<250;++y) for (int x=0;x<250;++x) std::fprintf(out,"%s%.1f",x+y ? "," : "",g.wet[std::size_t(g.at(x*4+2,y*4+2))]);
    std::fputs("],\"vents\":[",out); for (std::size_t i=0;i<vents.size();++i) std::fprintf(out,"%s[%g,%g]",i ? "," : "",vents[i].x,vents[i].y); std::fprintf(out,"],\"most\":%.0f,\"plans\":[",o.most);
    for (std::size_t q=0;q<o.plans.size();++q) { const auto& p=o.plans[q]; std::fprintf(out,"%s{\"year\":%.0f,\"people\":%d,\"top\":%.2f,\"across\":%.0f,\"streetM\":%.0f,\"blocks\":[",q ? "," : "",p.year,p.people,p.landTop,p.acrossM,p.streetM); for (std::size_t i=0;i<p.blocks.size();++i) { const auto& b=p.blocks[i]; std::fprintf(out,"%s[%.1f,%.1f,%.3f,%.1f,%.1f,%d,%d,%d,%d,%.0f]",i ? "," : "",b.x,b.y,b.turn,b.wide,b.deep,b.storeys,int(b.use),b.wealth,b.heads,b.from); }
        std::fputs("],\"streets\":[",out); for (std::size_t i=0;i<p.streets.size();++i) { const auto& s=p.streets[i]; std::fprintf(out,"%s[%.1f,%.1f,%.1f,%.1f,%.1f,%d]",i ? "," : "",s.ax,s.ay,s.bx,s.by,s.wide,int(s.bridge)); } std::fputs("],\"squares\":[",out); for (std::size_t i=0;i<p.squares.size();++i) { const auto& s=p.squares[i]; std::fprintf(out,"%s[%.1f,%.1f,%.3f,%.1f,%.1f,%d]",i ? "," : "",s.x,s.y,s.turn,s.wide,s.deep,int(s.round)); }
        std::fputs("],\"walls\":[",out); for (std::size_t w=0;w<p.walls.size();++w) { std::fputs(w ? ",[" : "[",out); for (std::size_t i=0;i<p.walls[w].size();++i) std::fprintf(out,"%s[%.1f,%.1f]",i ? "," : "",p.walls[w][i].x,p.walls[w][i].y); std::fputc(']',out); } std::fputs("],\"gates\":[",out); for (std::size_t i=0;i<p.gates.size();++i) std::fprintf(out,"%s[%.1f,%.1f]",i ? "," : "",p.gates[i].x,p.gates[i].y);
        std::fprintf(out,"],\"heap\":{\"n\":%d,\"c\":%g,\"levels\":[",p.heap.n,p.heap.c); for (std::size_t i=0;i<p.heap.levels.size();++i) std::fprintf(out,"%s%d",i ? "," : "",int(p.heap.levels[i])); std::fputs("]}}",out); }
    std::fputs("]}\n",out); std::fclose(out); std::printf("%s most %.0f\n",who.c_str(),o.most); for (const auto& p:o.plans) { std::array<int,city::kUses> k{}; int hi=0; double fl=0; for (const auto& b:p.blocks) { ++k[std::size_t(b.use)]; hi=std::max(hi,b.storeys); fl+=b.storeys; } std::printf("%5.0f people %6d blocks %5zu storeys max %d mean %.1f land %.2f across %.0f streets %.0f squares %zu walls %zu gates %zu |",p.year,p.people,p.blocks.size(),hi,fl/std::max<std::size_t>(1,p.blocks.size()),p.landTop,p.acrossM,p.streetM,p.squares.size(),p.walls.size(),p.gates.size()); for (int i=0;i<city::kUses;++i) std::printf(" %s %d",city::kUseSaid[std::size_t(i)].en,k[std::size_t(i)]); std::puts(""); }
}
