// The giants of the deep (examples/planet/Leviathan.h, examples/world/LeviathanBody.h): who lives where, that one comes near, keeps off the eye and the bed, bends no tighter than its body can,
// goes away again; and whole bodies: normals of unit length, indices inside, a size as told.
#include "../examples/world/LeviathanBody.h"
#include <cstdio>
#include <cstdlib>

using namespace genesis; using planet::Leviathan; using planet::LeviathanWay; using V3=LeviathanWay::V3;
static int bad=0;
static void check(bool ok, const char* what, double got=0) { if (!ok) { ++bad; std::fprintf(stderr,"leviathan: %s (%g)\n",what,got); } }

int main() {
    for (std::uint32_t seed=1;seed<60;++seed) for (double warm:{-1.,6.,15.,30.}) for (double g:{2.,9.8,22.}) {
        const auto a=Leviathan::of({g,warm,seed}), b=Leviathan::of({g,warm,seed}); check(a.size()>=2 && a.size()==b.size(),"at least two kinds",double(a.size()));
        for (std::size_t i=0;i<a.size();++i) { check(a[i].length==b[i].length && a[i].glow==b[i].glow,"the same for the same planet"); check(a[i].length>70 && a[i].length<330,"length",a[i].length); check(a[i].berth()>a[i].wide()+10,"room for the eye",a[i].berth()); }
    }
    const auto cold=Leviathan::of({9.8,2,5}), hot=Leviathan::of({9.8,24,5}); check(cold[0].length>hot[0].length,"larger in cold seas"); check(Leviathan::of({20,10,5})[0].fins>Leviathan::of({4,10,5})[0].fins,"wider fins where things weigh more");
    // Flat beds, a slope, hills; an eye that rests and one that swims.
    const LeviathanWay::Bed beds[]{[](double, double) { return -2500.; },[](double e, double) { return -900+e*.5; },[](double e, double n) { return -700+90*std::sin(e/140)*std::cos(n/170); }};
    int came=0, tried=0;
    for (std::uint32_t seed=1;seed<7;++seed) for (const auto& k:Leviathan::of({9.8,10,seed})) for (int b=0;b<3;++b) for (int swims=0;swims<2;++swims) {
        LeviathanWay w; V3 eye{0,-430,0}; const double luck=Leviathan::part(seed,std::uint32_t(b)*3+7); ++tried; if (!w.call(k,eye,seed*1.1,190,luck,beds[b])) continue;
        double least=1e9, floor=1e9, stretch=0, tight=1e9, seconds=0; V3 was=w.nose(), way{}; bool first=true;
        for (;seconds<1500 && w.state()!=LeviathanWay::Away;seconds+=.1) {
            if (swims) eye[2]+=.12; w.step(.1,eye,beds[b]); if (w.state()==LeviathanWay::Away) break; least=std::min(least,w.gap(eye)); std::array<V3,LeviathanWay::kSpine> line; w.spine(line);
            double sum=0; for (std::size_t i=1;i<line.size();++i) sum+=LeviathanWay::dist(line[i],line[i-1]); stretch=std::max(stretch,std::fabs(sum/k.length-1));
            if (k.plan!=Leviathan::Bell) for (const auto& p:line) floor=std::min(floor,p[1]-beds[b](p[0],p[2]));
            const V3 now=w.nose(); const double go=LeviathanWay::dist(now,was); if (go>.02) { const V3 d{(now[0]-was[0])/go,(now[1]-was[1])/go,(now[2]-was[2])/go}; if (!first) { const double turn=LeviathanWay::dist(d,way); if (turn>1e-4) tight=std::min(tight,go/turn); } way=d; first=false; } was=now;
        }
        if (std::getenv("TELL")) std::printf("plan %d seed %u bed %d swims %d: least %.1f floor %.1f stretch %.3f tight %.0f, %.0f s\n",int(k.plan),seed,b,swims,least,floor,stretch,tight,seconds);
        check(seconds<1500,"it leaves again",seconds); check(least>5,"it keeps off the eye",least); check(floor>k.wide()*.5,"it keeps off the bed",floor); check(stretch<.12,"the body keeps its length",stretch); if (k.plan!=Leviathan::Bell) check(tight>k.length*.10,"no bend too tight",tight); came+=least<75;
    }
    check(came>=tried*6/10,"most calls bring one near",double(came)/tried);
    // Whoever goes along with one keeps it: it neither leaves nor runs from the eye beside it, and goes its way once it is let go.
    for (const auto& k:Leviathan::of({9.8,10,3})) for (int side=0;side<4;++side) {
        LeviathanWay w; V3 eye{0,-430,0}; if (!w.call(k,eye,.7,190,.4,beds[0])) { check(false,"it comes",side); continue; } for (int i=0;i<200;++i) w.step(.1,eye,beds[0]);
        w.watch(true); double most=0, least=1e9; const double a=side*1.57; std::array<V3,LeviathanWay::kSpine> line;
        for (int i=0;i<9000 && w.state()!=LeviathanWay::Away;++i) { w.spine(line); const V3 m=line[LeviathanWay::kSpine/2]; const double d=k.wide()+45; eye={m[0]+std::sin(a)*d,m[1]+8,m[2]+std::cos(a)*d}; w.step(.1,eye,beds[0]); if (i>100) { most=std::max(most,std::hypot(m[0],m[2])); least=std::min(least,w.gap(eye)); } }
        check(w.state()!=LeviathanWay::Away,"it stays while it is watched",k.length); check(most<600,"on its round",most); w.watch(false); double t=0; for (;t<1500 && w.state()!=LeviathanWay::Away;t+=.1) w.step(.1,eye,beds[0]); check(t<1500,"and leaves afterwards",t);
    }
    // The way does not hang on the pace of the pictures.
    { const auto k=Leviathan::of({9.8,10,3})[1]; LeviathanWay a, b; const V3 eye{0,-400,0}; a.call(k,eye,.4,180,.3,beds[0]); b.call(k,eye,.4,180,.3,beds[0]); for (int i=0;i<600;++i) a.step(1/10.,eye,beds[0]); for (int i=0;i<3600;++i) b.step(1/60.,eye,beds[0]); check(LeviathanWay::dist(a.nose(),b.nose())<.5,"the same way at 10 and 60 pictures a second",LeviathanWay::dist(a.nose(),b.nose())); }
    for (const auto& k:Leviathan::of({9.8,10,3})) for (bool lean:{false,true}) {
        const auto b=world::LeviathanBody::make(k,lean); float far=0; for (const auto& p:b.points) { far=std::max(far,p.at[2]); const double n=std::hypot(p.normal[0],p.normal[1],p.normal[2]); if (!(n>.98 && n<1.02)) { check(false,"unit normals",n); break; } }
        for (const auto* list:{&b.solid,&b.clear}) for (auto i:*list) if (i>=b.points.size()) { check(false,"indices",i); break; }
        const double mb=double(b.points.size()*sizeof(world::LeviathanPoint)+(b.solid.size()+b.clear.size())*4)/1e6; std::printf("plan %d%s: %.0f m, %zu points, %zu triangles, %.1f MB\n",int(k.plan),lean ? ", phone" : "",k.length,b.points.size(),(b.solid.size()+b.clear.size())/3,mb); check(far>k.length*.8 && far<k.length*1.35,"as long as told",far); check(mb<(lean ? 1. : 4.),"memory",mb);
    }
    if (!bad) std::puts("leviathans: fine"); return bad ? 1 : 0;
}
