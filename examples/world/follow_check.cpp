// The camera that goes along with an animal (Follow.h): it starts from the picture there was, keeps the animal in the middle, does not tremble, stays over the ground.
#include "Follow.h"
#include <cstdio>
#include <functional>
#include <random>

using namespace genesis::world;
static int bad=0;
static void must(bool ok, const char* what) { if (!ok) { ++bad; std::printf("FAILED: %s\n",what); } }
static double angle(Vec a, Vec b) { return std::atan2(length(cross(a,b)),dot(a,b)); }
static double degrees(double a) { return a*180/kPi; }

int main() {
    const double R=6.371e6; const Vec up=normalize({.3,.5,.6}), e=normalize(cross({0,1,0},up)), n=cross(up,e);
    const auto flat=[&](Vec, double& h) { h=R; return true; };
    const auto spot=[&](double x, double y, double h) { return normalize(up+(e*x+n*y)*(1/R))*(R+h); };
    const auto looking=[&](Vec eye, Vec at) { const Vec z=normalize(eye-at), x=normalize(cross(up,z)); return Axes{x,cross(z,x),z}; };
    {   // From an eye that looks elsewhere: no jump at the start, no jerk on the way, then the animal is in the middle and as large as it should be.
        const Vec eye=spot(-60,-40,30); const Axes was=looking(eye,spot(10,30,0)); Follow f; Follow::Target t; t.middle=spot(0,0,1.2); t.radius=1.6; f.start(3,77,t,eye,was,.31,false);
        must(f.on() && f.body()==3 && f.id()==77,"it goes along"); must(length(f.eye()-eye)<1e-6 && degrees(angle(f.axes().z,was.z))<1e-4 && degrees(angle(f.axes().x,was.x))<1e-4,"the first picture is the last one of the camera before");
        Vec last=eye, look=was.z; double most=0, turn=0; for (int i=0;i<60*8;++i) { f.step(1/60.,&t,flat); most=std::max(most,length(f.eye()-last)*60); turn=std::max(turn,degrees(angle(look,f.axes().z))*60); last=f.eye(); look=f.axes().z; }
        must(most<140,"no leap on the way"); must(turn<90,"nor a sudden turn"); must(!f.settling(),"it comes to rest");
        must(degrees(angle(f.axes().z*-1,t.middle-f.eye()))<.01,"the animal is in the middle"); const double seen=t.radius/(f.distance()*.31); must(seen>.2 && seen<.6,"and neither a dot nor cut off");
        must(length(f.eye())-R>.3,"over the ground");
        f.look(400,0); const Vec b=f.back(); for (int i=0;i<120;++i) f.step(1/60.,&t,flat); must(std::fabs(angle(b,f.back())-400*.0052)<.01 && dot(cross(b,f.back()),up)<0,"the hand turns it round the animal, the ground goes with the hand");
        f.wheel(-9); for (int i=0;i<200;++i) f.step(1/60.,&t,flat); must(f.distance()>t.radius && f.distance()<t.radius*1.6,"not into the animal"); f.wheel(30); for (int i=0;i<200;++i) f.step(1/60.,&t,flat); must(f.distance()<301,"nor out of sight");
    }
    {   // It walks, is seen a picture late and at uneven times: the camera neither lags nor trembles.
        std::mt19937 dice(4); std::uniform_real_distribution<double> u(.6,1.4); const double v=6; double x=0; Follow f; Follow::Target t; t.middle=spot(0,0,1); t.radius=1.5; const Vec eye=spot(-6,-6,4); f.start(0,1,t,eye,looking(eye,t.middle),.31,false);
        double lag=0, shake=0; Vec was=f.eye(); double before=0; for (int i=0;i<900;++i) { const double dt=u(dice)/60; f.step(dt,&t,flat); x+=v*dt; t.middle=spot(x,0,1); if (i<400) { was=f.eye(); continue; } const double off=dot(t.middle-f.middle(),e); lag=std::max(lag,std::fabs(off)); if (i>400) shake=std::max(shake,std::fabs(off-before)); before=off; was=f.eye(); }
        must(lag<v/60*2.5,"no lag behind a walk"); must(shake<.06,"no tremble"); must(std::fabs(f.speed()-v)<1,"it knows the pace"); (void)was;
        // It is gone: the camera rolls out and asks to be let go.
        double fast=0; for (int i=0;i<90;++i) { const Vec p=f.eye(); f.step(1/60.,nullptr,flat); fast=length(f.eye()-p)*60; } must(f.lost(),"nobody is there"); must(fast<.1,"it has come to rest by then"); must(length(f.middle()-t.middle)<v*.4,"not far from where it was seen last");
    }
    {   // Behind it stands a hill: the eye goes over it, not through.
        const auto hill=[&](Vec d, double& h) { const double y=dot(d-up,n)*R; h=R+40*std::exp(-(y+40)*(y+40)/200); return true; }; Follow f; Follow::Target t; t.middle=spot(0,0,1); t.radius=1.5; const Vec eye=spot(0,-150,60); f.start(0,1,t,eye,looking(eye,t.middle),.31,false);
        double least=1e9, jump=0; Vec was=eye; for (int i=0;i<600;++i) { f.step(1/60.,&t,hill); double h=0; hill(normalize(f.eye()),h); least=std::min(least,length(f.eye())-h); jump=std::max(jump,length(f.eye()-was)); was=f.eye(); }
        must(least>.1,"never under the ground"); must(jump<4,"and no leap over it");
        // Somebody stands between: it looks over that by itself, but not against a hand.
        const double low=f.pitch(); for (int i=0;i<120;++i) f.step(1/60.,&t,flat,true); must(f.pitch()>low+.3,"it looks over what hides the animal");
        Follow c=f; for (int i=0;i<60*14;++i) c.step(1/60.,&t,flat); must(std::fabs(c.pitch()-low)<.05,"and sinks back once the way is clear");
        // Behind a hill that stays it does not bob: hidden below half a radian over the start, in a minute it tries only a few times.
        Follow d=f; int turns=0; bool down=false; for (int i=0;i<60*60;++i) { const double was=d.pitch(); d.step(1/60.,&t,flat,d.pitch()<low+.4); const double go=d.pitch()-was; if (go<-1e-4 && !down) { down=true; ++turns; } else if (go>1e-4) down=false; } must(turns<=6,"and does not bob behind a hill"); must(d.pitch()>low+.3,"nor stay behind it");
         f.look(0,-20); const double set=f.pitch(); for (int i=0;i<200;++i) f.step(1/60.,&t,flat,true); must(std::fabs(f.pitch()-set)<.4,"but not against the hand");
    }
    {   // Right over a pole and right over the animal there is a picture too; a bird may be looked at from below.
        const Vec pole{0,1,0}; Follow f; Follow::Target t; t.middle=pole*(R+1); const Vec eye=pole*(R+40); const Axes down{{1,0,0},{0,0,-1},{0,1,0}}; f.start(0,1,t,eye,down,.31,false); for (int i=0;i<600;++i) { t.middle=normalize(Vec{(i-300)*.02/R,1,0})*(R+1); f.step(1/60.,&t,flat); }
        const Axes a=f.axes(); must(std::isfinite(a.x.x+a.y.y+a.z.z+f.eye().x) && std::fabs(length(a.x)-1)<1e-9 && std::fabs(dot(a.x,a.z))<1e-9,"axes over a pole"); must(degrees(angle(a.z*-1,t.middle-f.eye()))<.5,"in the middle there as well");
        Follow b; Follow::Target q; q.middle=spot(0,0,80); q.radius=.6; const Vec from=spot(-30,0,60); b.start(0,1,q,from,looking(from,q.middle),.31,true); b.look(0,-300); for (int i=0;i<300;++i) b.step(1/60.,&q,flat); must(b.pitch()<-.6,"a bird from below");
    }
    {   // A ball of an animal, of any size, on the move and turning: the hand takes a spot of the skin and the wheel comes right up to it, never into it.
        for (const double size:{.04,.5,4.}) for (const double v:{0.,1.5}) {
            const double fur=size*.03; double x=0, turn=0; Follow f; Follow::Target t; t.middle=spot(0,0,size*2); t.radius=size; const Vec eye=spot(-8*size,-6*size,size*4); f.start(0,1,t,eye,looking(eye,t.middle),.31,false);
            // The skin is a ball inside the one that where() tells of; the spot is on its flank, and the animal turns under the camera.
            const double skin=size*.7; const auto flank=[&](double by) { return t.middle+(e*std::cos(by-2.2)+n*std::sin(by-2.2))*skin; };
            const auto show=[&]{ t.heading=-turn; t.held=f.holds(); t.grip=flank(turn); t.fur=fur; const Vec d=f.eye()-t.middle; t.skin={true,t.middle+normalize(d)*skin,normalize(d),length(d)-skin}; };
            double least=1e9, shake=0, before=0, off=0; for (int i=0;i<60*20;++i) { if (i==240) f.hold(); if (i>240 && i<700 && i%4==0) f.wheel(-.16); show(); const Vec was=f.eye(); f.step(1/60.,&t,flat); x+=v/60*size; turn+=i>900 ? .3/60 : 0; t.middle=spot(x,0,size*2);
                const double gap=length(f.eye()-t.middle)-skin; least=std::min(least,gap); if (i>800) { shake=std::max(shake,std::fabs(gap-before)); off=std::max(off,degrees(angle(f.axes().z*-1,flank(turn)-f.eye()))); must(length(f.eye()-was)<size*.2,"no leap beside the skin"); } before=gap; }
            must(least>fur+.003,"never into the coat"); must(before<fur+std::max(size*.05,.012),"right up to it"); must(shake<std::max(size*.002,2e-4),"no tremble beside the skin"); must(off<14,"the spot stays in the picture, though the animal turns"); must(f.gap()>.003 && f.gap()<std::max(size*.05,.012),"and it knows how near that is");
            for (int i=0;i<400;++i) { if (i<120) f.wheel(.16); show(); f.step(1/60.,&t,flat); x+=v/60*size; t.middle=spot(x,0,size*2); } must(degrees(angle(f.axes().z*-1,t.middle-f.eye()))<1,"from afar the whole animal is in the middle again"); }
    }
    if (!bad) std::puts("follow: ok"); return bad ? 1 : 0;
}
