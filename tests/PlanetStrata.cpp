// Rocks known by name (examples/planet/Strata.h) and sheer walls of the measured relief: the beds lie where they should, a wall shows them, nothing breaks off
// in a step, and a wall between two pixels of a survey has an even edge.
#include "../examples/planet/Heights.h"
#include "../examples/planet/Lavas.h"
#include <chrono>
#include <cstdio>
#include <string>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok,const char* what,double value) { if (!ok) { ++failures; std::fprintf(stderr,"FAILED %s: %g\n",what,value); } }
constexpr double kR=6371000, kLat=36.06, kLon=-112.1;
Vec aside(double east,double north) { return direction(kLat+north/kR*180/kPi,kLon+east/(kR*std::cos(kLat*kPi/180))*180/kPi); }

void column() {
    double base=0, west=0, share=0; check(Strata::at(aside(0,0),base,west,share) && share>.99,"the beds of the Grand Canyon are known",share);
    check(base>1350 && base<1750,"the top of the Redwall at the South Kaibab Trail",base); check(west==0,"the eastern column",west);
    check(!Strata::at(direction(46,7.6),base,west,share) && !Strata::at(direction(-36,-112),base,west,share) && !Strata::at(direction(36,70),base,west,share),"and nowhere else",share);
    double worst=0, last=0; for (double lon=-114.2;lon<-111.4;lon+=.0005) { double b=0, w=0, s=0; Strata::at(direction(36.2,lon),b,w,s); worst=std::max(worst,std::fabs(s-last)); last=s; } check(worst<.02,"they fade at the edge of the map",worst);
    for (const double w : {0.,.4,1.}) {
        double old=Strata::soft(-900,w,5,[](int k) { return Strata::kRocks[std::size_t(k)].hard; }), step=0; int number=0; double up, thick;
        for (double y=-900;y<900;y+=.05) { const int k=Strata::find(y,w,up,thick); check(k>=number && k<=number+1 && up>=0 && up<=1,"one rock over the other",y); number=k; const double v=Strata::soft(y,w,5,[](int n) { return Strata::kRocks[std::size_t(n)].hard; }); step=std::max(step,std::fabs(v-old)); old=v; }
        check(step<.03,"no rock ends in a step",step); check(number==Strata::kLast,"up to the plateau",number);
    }
}
// The wall of the canyon as a survey has it: walls and shelves of a hundred metres in a slope, bent in the plan.
struct Slope : Survey {
    double spacing(double step) const override { return std::max(step,3.); }
    bool at(Vec d,double,Place& p) const override {
        const double n=(latitude(d)-kLat)*kPi/180*kR, e=(longitude(d)-kLon)*kPi/180*kR*std::cos(kLat*kPi/180), x=n+60*std::sin(e/170);
        p.height=1500+.9*x+70*std::sin(x/75); p.water=0; p.spacing=8; p.north=.9+70./75*std::cos(x/75); p.east=p.north*60/170*std::cos(e/170); return true;
    }
};
void wall() {
    Look l; l.radiusM=kR; l.seed=20261222; l.sea=l.canopy=l.herbs=l.earth=l.measuredRelief=true; l.rainMm=300;
    Fields f; f.width=256; f.height.assign(256*128,1500); f.life.assign(128*64*3,20); f.ground.assign(128*64*3,128); const Ground g(l,std::move(f),128);
    const Slope slope; const_cast<Ground&>(g).measure(&slope);
    check(g.ledged(aside(0,0))>.99 && g.ledged(direction(46,7.6))==0,"the wall shows its beds",g.ledged(aside(0,0)));
    double off=0, shelf=0, steep=0; int all=0;
    for (int line=0;line<9;++line) {
        double last=0; for (int k=-1500;k<=1500;++k) {
            const Vec d=aside(line*37.,k*.2); Survey::Place p; slope.at(d,.2,p); const double h=g.height(d,.2); off=std::max(off,std::fabs(h-p.height));
            if (k>-1500) { const double lean=std::fabs(h-last)/.2, was=std::hypot(p.north,p.east); if (was>.8) { ++all; shelf+=lean<was*.6; steep+=lean>was*1.5; } } last=h;
        }
        // Halved again and again, no piece of the line keeps its height: that would be a step.
        for (int k=-1500;k<1500;k+=3) { double a=k*.2, b=a+.6; const auto high=[&](double n) { return g.height(aside(line*37.,n),.2); }; double A=high(a), B=high(b); if (std::fabs(B-A)<1.5) continue;
            for (int i=0;i<10;++i) { const double m=(a+b)/2, M=high(m); if (std::fabs(M-A)>std::fabs(B-M)) { b=m; B=M; } else { a=m; A=M; } } check(std::fabs(B-A)<.25,"a wall breaks off",B-A); }
    }
    std::printf("wall: at most %.1f m off the survey, %.0f%% shelves, %.0f%% steep\n",off,100*shelf/all,100*steep/all);
    check(off<45,"the ledges stay at the measured wall",off); check(shelf>.12*all && steep>.06*all,"a slope of hard beds has shelves and small walls",shelf/all);
    const_cast<Ground&>(g).measure(nullptr);
}
// A wall of 110 m that stands between two pixels and runs aslant to them.
void edge() {
    Heights h; const std::vector<std::uint8_t> none, geoid(360*41*2); check(h.open(R"({"ice":{"step":2000,"size":256,"chunks":[]},"levels":[0,null]})",none,none,geoid),"heights open",0);
    const double c=std::cos(.5), s=std::sin(.5); const auto over=[&](double e,double n) { return e*s+n*c; };
    double a=0, b=0; const int level=17, face=faceOf(aside(0,0),a,b); const double q=std::ldexp(1.,level-1);
    for (int j=-1;j<2;++j) for (int i=-1;i<2;++i) for (int round=0;round<6;++round) {
        const auto list=h.wants({face,level,std::int32_t((a+1)*q)+i,std::int32_t((b+1)*q)+j},128); if (list.empty()) break;
        for (const auto& name : list) {
            int z=0, x=0, y=0; if (std::sscanf(name.c_str(),"shore/%d/%d/%d",&z,&x,&y)==3) { h.shore(z,x,y,none); continue; } if (std::sscanf(name.c_str(),"terrarium/%d/%d/%d",&z,&x,&y)!=3) continue;
            std::vector<std::uint8_t> p(65536*3); const double size=std::ldexp(256.,z);
            for (int k=0;k<65536;++k) { const double lon=(x*256.+k%256+.5)/size*360-180, lat=std::atan(std::sinh(kPi*(1-2*(y*256.+k/256+.5)/size)))*180/kPi, w=over((lon-kLon)*kPi/180*kR*std::cos(kLat*kPi/180),(lat-kLat)*kPi/180*kR);
                const int v=int((1500+110*std::clamp(w/4+.5,0.,1.)+32768)*256); p[std::size_t(k*3)]=std::uint8_t(v>>16); p[std::size_t(k*3+1)]=std::uint8_t(v>>8); p[std::size_t(k*3+2)]=std::uint8_t(v); }
            h.terrain(z,x,y,p,"ned13_N.tif");
        }
    }
    double low=1e9, high=-1e9, foot=0, top=0; const auto at=[&](double along,double out) { Survey::Place p; check(h.at(aside(along*c+out*s,-along*s+out*c),1.5,p),"a height at the wall",along); return p.height; };
    for (double t=-120;t<120;t+=.7) { const double m=at(t,0); low=std::min(low,m); high=std::max(high,m); foot=std::max(foot,std::fabs(at(t,-45)-1500)); top=std::max(top,std::fabs(at(t,45)-1610)); }
    std::printf("edge: %.1f m to and fro in the middle of the wall, %.2f and %.2f m off at 45 m\n",high-low,foot,top);
    check(high-low<22,"the edge of a wall runs even",high-low); check(foot<.5 && top<.5,"beside the wall nothing changes",std::max(foot,top));
}
// The wall of a canyon of Mars as the stereo camera has it: spurs and hollows, thirty degrees steep.
struct Flank : Survey {
    static constexpr double kM=3389500, kA=-11.3, kO=-66;
    static Vec aside(double east,double north) { return direction(kA+north/kM*180/kPi,kO+east/(kM*std::cos(kA*kPi/180))*180/kPi); }
    double spacing(double step) const override { return std::max(step,232.); }
    bool at(Vec d,double,Place& p) const override {
        const double n=(latitude(d)-kA)*kPi/180*kM, e=(longitude(d)-kO)*kPi/180*kM*std::cos(kA*kPi/180); p.over=220*std::cos(e/500);
        p.height=.62*n+p.over; p.water=dry; p.spacing=232; p.north=.62; p.east=-220./500*std::sin(e/500); return true;
    }
};
void mars() {
    Look l; l.radiusM=Flank::kM; l.seed=20261224; l.measuredRelief=l.measuredColor=l.cratered=true; l.pressurePa=610; l.gravityG=.379; l.rainMm=0; l.coldC=-114; l.hotC=-31;
    Fields f; f.width=256; f.height.assign(256*128,0); f.life.assign(128*64*3,0); f.ground.assign(128*64*3,40); const Ground g(l,std::move(f),128); const Flank flank; const_cast<Ground&>(g).measure(&flank);
    check(g.ledged(Flank::aside(0,0))>.99 && g.ledged(direction(18.6,-133))==0 && g.ledged(direction(-40,-66))==0,"beds in the canyons of Mars and nowhere else there",g.ledged(Flank::aside(0,0)));
    double worst=0, last=Lavas::hard(-5000); for (double y=-5000;y<9000;y+=.5) { const double v=Lavas::hard(y); worst=std::max(worst,std::fabs(v-last)); last=v; } check(worst<.02,"no flow ends in a step",worst);
    double off=0, spur=0, hollow=0; int crest=0, low=0;
    for (int line=0;line<16;++line) {
        const double east=line*197.; double old[2]{}; for (int k=-1200;k<=1200;++k) {
            const Vec d=Flank::aside(east,k*1.); Survey::Place p; flank.at(d,1,p); const double h=g.height(d,1); off=std::max(off,std::fabs(h-p.height));
            if (k>-1199) { const double bend=std::fabs(h-2*old[0]+old[1]); if (p.over>120) { ++crest; spur+=bend; } if (p.over<-120) { ++low; hollow+=bend; } } old[1]=old[0]; old[0]=h;
        }
        for (const double step:{1.,8.}) for (int k=-1200;k<1200;k+=4) { double a=k*1., b=a+4; const auto high=[&](double n) { return g.height(Flank::aside(east,n),step); }; double A=high(a), B=high(b); if (std::fabs(B-A)<6) continue;
            for (int i=0;i<13;++i) { const double m=(a+b)/2, M=high(m); if (std::fabs(M-A)>std::fabs(B-M)) { b=m; B=M; } else { a=m; A=M; } } check(std::fabs(B-A)<.25,"a wall of Mars breaks off",B-A); }
    }
    std::printf("mars: at most %.0f m off the survey, roughness %.3f on the spurs, %.3f in the hollows\n",off,spur/crest,hollow/low);
    check(off<190,"the ribs stay at the measured wall",off); check(spur/crest>1.5*hollow/low,"rock on the spurs, rubble in the hollows",spur/crest);
    const_cast<Ground&>(g).measure(nullptr);
}
} // namespace
int main() {
    const auto t0=std::chrono::steady_clock::now(); column(); edge(); wall(); mars();
    std::printf("%s, %.1f s\n",failures ? "FAILED" : "ok",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()); return failures!=0;
}
