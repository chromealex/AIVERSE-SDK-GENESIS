// Canyons that cross a planet (examples/planet/Canyons.h) and the sea of sand they run to: planet_canyons systems.json. Tatooine is made twice; the floor of
// a trunk only falls, both ends lie level with the land, the way down is deep, tiles tell the same as places and meet, and the sand lies at the mouth.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Canyons.h"
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace genesis::planet;
static int bad=0;
static void check(bool ok, const char* what, double got) { std::printf("%s %s: %.6g\n",ok ? "ok  " : "FAILED",what,got); bad+=!ok; }

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream in(argv[1],std::ios::binary); const std::string all{std::istreambuf_iterator<char>(in),{}}; const auto at=all.find("\"id\":\"film-tatooine\""), from=all.find("\"numbers\":{",at)+10; if (at==std::string::npos) return 2;
    int deep=0; std::size_t end=from; do { deep+=all[end]=='{'; deep-=all[end]=='}'; ++end; } while (deep && end<all.size());
    const auto made=imagine(all.substr(from,end-from),512); check(!made.globe.empty(),"the numbers make a planet",double(made.globe.size())); if (made.globe.empty()) return 1;
    const auto four=[](const std::vector<std::uint8_t>& p) { std::vector<std::uint8_t> q; for (std::size_t i=0;i+2<p.size();i+=3) q.insert(q.end(),{p[i],p[i+1],p[i+2],255}); return q; }; const auto life=four(made.life), soil=four(made.ground);
    const auto make=[&] { return open({made.globe,512,256,made.relief.data(),{256,128,life.data()},{256,128,soil.data()},{},{}}); }; const auto s=make(), twin=make(); const auto* c=canyonsOf(s.get()); check(c!=nullptr,"a layer of canyons",c!=nullptr); if (!c) return 1;
    check(!c->systems().empty(),"systems",double(c->systems().size())); check(c->systems().size()==canyonsOf(twin.get())->systems().size(),"the same twice",1);
    for (const auto& q:c->systems()) {
        const auto& t=q.trunk; check(t.back().along>400000,"metres of trunk",t.back().along); double up=0, down=0; int orders[4]{}; for (std::size_t i=1;i<t.size();++i) up=std::max(up,t[i].floor-t[i-1].floor); check(up<=0,"the floor never rises",up); for (const auto& l:q.legs) ++orders[l.order];
        check(orders[1]>40 && orders[2]>200 && orders[3]>500,"branches of three orders",orders[3]);
        for (std::size_t i=0;i<t.size();i+=7) { const Vec d=c->place(q,t[i].x,t[i].y); down=std::max(down,c->under()->height(d,200)-s->height(d,200)); } check(down>900 && down<7000,"metres deep",down);
        const Vec mouth=c->place(q,t.back().x,t.back().y); check(std::fabs(c->under()->height(mouth,2000)-t.back().floor)<700,"it comes out level with the plain",c->under()->height(mouth,2000)-t.back().floor);
        double sand=0; for (int k=0;k<36;++k) { const Vec d=c->place(q,t.back().x+120000*std::cos(k*kPi/18),t.back().y+120000*std::sin(k*kPi/18)); double w=0; if (s->drowned(&d,1,&w)) sand=std::max(sand,w); } check(sand>.5,"a sea of sand at its mouth",sand);
        // Across the trunk from rim to rim: real walls and shelves between them, and nowhere a step, which a mesh would draw as a row of teeth. Halved again and again a wall loses its height.
        double worst=0, fast=0; int wall=0, shelf=0, all=0; for (const int part:{3,5,6}) { const auto& m=t[t.size()*std::size_t(part)/10]; const auto high=[&](double y) { return s->height(c->place(q,m.x,m.y+y),2); }; double last=high(-7000);
            for (double y=-6996;y<=7000;y+=4) { const double h=high(y), lean=std::fabs(h-last)/4; ++all; wall+=lean>1.4; shelf+=lean<.2; if (lean>.8) { double a=y-4, b=y, A=last, B=h; for (int k=0;k<13;++k) { const double w=(a+b)/2, M=high(w); if (std::fabs(M-A)>std::fabs(B-M)) { b=w; B=M; } else { a=w; A=M; } } if (std::fabs(B-A)>worst) { worst=std::fabs(B-A); fast=y; } } last=h; } }
        check(worst<.05,"no wall breaks off, metres",worst); (void)fast; check(wall>all*.015,"sheer walls, share of the way across",double(wall)/all); check(shelf>all*.25,"shelves and floor",double(shelf)/all);
        for (const int level:{6,9,12,15}) {
            double a, b; const Vec d=c->place(q,t[t.size()/2].x,t[t.size()/2].y); const int face=faceOf(d,a,b), m=1<<level, n=64; const Tile one{face,level,std::clamp(int((a+1)*.5*m),0,m-2),std::clamp(int((b+1)*.5*m),0,m-1)}, next{face,level,one.x+1,one.y};
            std::vector<double> h(std::size_t((n+3)*(n+3))), g=h, w=h; std::vector<Cover> look(h.size()); s->fill(one,n,h.data(),look.data()); std::vector<Cover> other(h.size()); s->fill(next,n,g.data(),other.data()); twin->fill(one,n,w.data(),other.data()); double off=0, apart=0; for (int j=0;j<=n;++j) off=std::max(off,std::fabs(h[std::size_t((j+1)*(n+3)+n+1)]-g[std::size_t((j+1)*(n+3)+1)]));
            for (int j=0;j<=n;j+=8) for (int i=0;i<=n;i+=8) apart=std::max(apart,std::fabs(h[std::size_t((j+1)*(n+3)+i+1)]-s->height(one.at(double(i)/n,double(j)/n),one.side(s->radius())/n)));
            check(off==0,"tiles meet, metres apart",off); check(h==w,"the same tile twice",level); check(apart<.5,"places tell the same as tiles",apart); }
    }
    return bad!=0;
}
