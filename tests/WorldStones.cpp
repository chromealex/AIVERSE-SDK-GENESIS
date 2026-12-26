// Stones lie on the ground that is seen (examples/world/Stones.h). A planet that a page opens with starts on maps of half the size; the whole ones
// come after the first picture, and the ground moves by tens of metres. No stone may stay where it was: on Venus they hung 150 m up in the sky.
#include "../examples/world/Stones.h"
#include <cstdio>
#include <cstring>

// Nothing is painted here, so the renderer is not built with it.
void aiverse::render::Renderer3D::uploadFrameUniforms(bool, CustomSunFrame*) {}
void aiverse::render::Renderer3D::bindShadowMap(int) {}

using namespace genesis::world;
namespace pl=genesis::planet;
namespace {
int failed=0;
void check(bool ok, const char* what, double got) { std::printf("%s %s: %g\n",ok ? "ok  " : "FAIL",what,got); failed+=!ok; }
/// Bare rock, as high as the maps of the moment say.
struct Rock final : pl::Surface {
    double level=0;
    double radius() const override { return 6051800; }
    double height(Vec d,double) const override { return level+2*std::sin(d.x*radius()/90)*std::sin(d.z*radius()/70); }
    double sea() const override { return -1e30; }
    void fill(const pl::Tile& t,int n,double* h,pl::Cover* c) const override {
        pl::Cover rock; rock.rock=255; for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); *c++=rock; }
    }
};
}

int main() {
    const auto card=aiverse::gfx::createCpuDevice(); if (!card) { check(false,"no device",0); return 1; } auto& dev=*card;
    Stones stones; stones.instant(true);
    std::vector<std::uint8_t> file(8+8*60); const auto put=[&](std::size_t at, std::uint32_t v) { std::memcpy(file.data()+at,&v,4); }; put(0,12); put(4,5);      // sixty models of one triangle
    for (int i=0;i<60;++i) { put(8+std::size_t(i)*8,3); put(12+std::size_t(i)*8,3); std::uint8_t b[44]{}; const std::int16_t p[3][3]={{16384,0,0},{0,16384,0},{0,0,16384}}; for (int k=0;k<3;++k) { std::memcpy(b+k*12,p[k],6); b[k*12+9]=127; } const std::uint16_t n[3]={0,1,2}; std::memcpy(b+36,n,6); file.insert(file.end(),b,b+44); }
    check(stones.models(dev,file.data(),file.size()),"models",double(file.size()));

    Rock rock; rock.level=595; double seen=595; stones.stand(0,true);      // seen: the ground of the picture
    stones.shown=[&](int, Vec d, double, double& h) { h=rock.height(d,0)-rock.level+seen; return true; };
    Frame f; f.width=1200; f.height=700; f.radius=rock.radius(); f.unit=1; f.camera.fovY=.9f; const Vec up=pl::direction(13.165017,32.120151), north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.; f.camera.setPose({0,0,0},{});
    int asked=0;
    const auto look=[&](int frames, bool answer) {
        for (int i=0;i<frames;++i) {
            f.seconds+=.1; f.altitude=8.6; f.eye=up*(rock.radius()+rock.height(up,0)-rock.level+seen+f.altitude); stones.prepare(dev,f);
            std::vector<Want> w; stones.wants(w); asked=int(w.size()); if (!answer) continue;
            for (const auto& q:w) { Vec middle; const auto s=pl::Scree::scatter(rock,q.tile,middle); stones.give(q.body,q.tile,middle,s.data(),s.size()); }
        }
        return stones.drawn(0);
    };
    const int first=look(12,true); check(first>200,"stones on the first maps",first); check(asked==0,"all of them are here",asked);
    // The whole maps come, 152 m lower.
    rock.level=443; seen=443;
    const int hung=look(4,false); check(hung==0,"stones that hang over the new ground",hung);
    stones.again(0,nullptr); look(1,false); check(asked>50,"tiles asked for again",asked);
    const int second=look(12,true); check(second>200,"stones on the whole maps",second); check(asked==0,"none is asked for twice",asked);
    // The new ones came before the ground did: they wait for it.
    rock.level=500; stones.again(0,nullptr); look(6,true); const int early=look(3,false); check(early==0,"stones that came before their ground",early);
    seen=500; const int there=look(4,false); check(there>200,"and lie on it once it is here",there);
    // A ground a hand off, as between two meshes, takes none away.
    seen=500.4; const int near=look(4,false); check(near>200,"stones on a ground a little coarser",near);
    look(25,false); check(stones.hangs(0,rock.radius())<.03,"and they come up to lie on it, m",stones.hangs(0,rock.radius()));
    seen=499.4; look(25,false); check(stones.drawn(0)>200 && stones.hangs(0,rock.radius())<.03,"or down, m",stones.hangs(0,rock.radius()));
    seen=500.4; look(1,false); check(stones.hangs(0,rock.radius())>.5,"which is what is measured, m",stones.hangs(0,rock.radius())); look(25,false);
    look(3,true);
    // One tile alone, measured after all.
    { std::vector<Want> w; const pl::Tile none{0,0,0,0}; stones.again(0,&none); look(1,false); check(asked==0,"a tile without stones changes nothing",asked); stones.again(1,nullptr); look(1,false); check(asked==0,"nor another body",asked); }
    // A press on one says what it is made of (docs/world-viewer.md, "What a thing is"), as far off as it stops a walker; beside all of them nothing answers.
    int told=0, unlike=0; const Vec eye=f.eye; for (int y=0;y<120;++y) for (int x=0;x<160;++x) {
        const Vec d=pl::normalize(up*-1+east*((x-80)*.004)+north*((y-60)*.004)); Told t; const double way=stones.told(0,eye,d,60,t); if ((way>0)!=(stones.solidHit(0,eye,d,60)>0) || (way>0)==t.empty()) ++unlike; if (way<=0) continue; ++told;
        const auto j=t.json(); if (j.find("\"kind\":\"stone\"")==std::string::npos || j.find("\"volume\":")==std::string::npos || j.find("nan")!=std::string::npos || j.find("inf")!=std::string::npos) ++unlike;
    }
    check(told>0,"rays that find a stone",told); check(unlike==0,"and answers that do not fit",unlike); Told none; check(stones.told(0,eye,up,60,none)<0 && none.empty(),"nothing over one's head",0);
    // An outline: a leg thinner than a cell stays whole, what lies under the floor does not count, and a place outside is not in it.
    const std::array<double,2> corners[]{{0,0},{4,0},{0,2}, {3.999,0},{4,0},{4,8}}; const auto side=Outline::of(6,[&](std::size_t k) { return corners[k]; }); check(std::fabs(side.wide()-4)+std::fabs(side.tall()-8)<1e-9,"the box of an outline",side.wide());
    check(side.covers(.5,.5) && side.covers(3.99,6) && !side.covers(1,6) && side.covers(1,6,3) && !side.covers(-9,-9),"what lies in it",0); const auto text=side.text(); check(text.size()==Outline::kSide*Outline::kSide/4,"digits of its picture",double(text.size())); check(Outline::of(0,[&](std::size_t k) { return corners[k]; }).empty(),"no triangles, no outline",0);
    stones.shutdown(dev);
    return failed!=0;
}
