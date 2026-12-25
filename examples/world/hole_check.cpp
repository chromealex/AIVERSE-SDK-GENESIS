// Checks of Hole.h and KerrLight.h against what is known without them.
#include "Hole.h"
#include "KerrLight.h"
#include <cstdio>
using namespace genesis::world::hole;
static int bad=0;
static void near(const char* what, double is, double want, double by) { if (!(std::fabs(is-want)<=by)) { ++bad; std::printf("%s: %.9g, expected %.9g\n",what,is,want); } }

// A hole that turns.
static void turning() {
    namespace k=genesis::world::kerr;
    near("horizon",k::horizon(.6),1.8,1e-12); near("last circle",k::steady(0),6,1e-12); near("last circle, greatest turn",k::steady(.998),1.237,1e-3);       // Bardeen, Press, Teukolsky 1972
    near("gives off",1-k::circle(.998,k::steady(.998)).energy,.321,1e-3);
    // Without a turn: the same as Hole.h, also inside.
    for (double r:{50.,6.,2.5,1.2}) for (double v:{0.,.3}) {
        const k::Eye e(0,r,.3,v); const Eye h(r,v);
        for (double a:{.7,1.2,2.,2.8}) { const auto s=e.sky(e.ray(std::cos(a),std::sin(a)*.6,std::sin(a)*.8)); const auto t=h.look(a); if (s.sky!=t.sky) { if (std::fabs(a-h.edge())>.02) near("the same shadow",s.sky,t.sky,0); continue; } if (!s.sky) continue;
            near("the same turn",std::acos(std::clamp(.3*s.from.y+std::sqrt(.91)*s.from.z,-1.,1.)),std::fabs(std::remainder(t.turn,2*kPi)),1e-5); near("the same shift",s.shift,t.shift,1e-9); }
    }
    // Against another program, which follows light in the coordinates of Kerr and Schild by the metric itself (docs/black-holes.md): eye at .9, 6, .3, falling; at .95, 1.1, .4, under the horizon.
    const double far[][11]{{.9,6,.3,-.52243832033127546,-.4409766268602125,.72979299531608588,1.2660859691737425,-4.2378442157561276,.5894943462,-.0925790644,.8024497073},{.9,6,.3,.94561006315052509,-.063464914217297386,-.31905142709577555,.47138044708727889,1.8527037852164594,.9303303477,-.0754927579,-.3588680644},
        {.95,1.1,.4,-.96284751780331135e-1,-.29470223808105522,-.95072595286161043,1.8328406905465964,1.5933904165748063,-.4117911744,.2318360009,.8812945577},{.95,1.1,.4,-.90131764952093363,-.34095135791342274,.26716786146363602,1.7064026374329195,-.44776595063131641,.3901531995,.3089806079,.8673589020}};
    for (const auto& q:far) { const k::Eye e(q[0],q[1],q[2],0); const auto ray=e.ray(q[3],q[4],q[5]); const auto s=e.sky(ray); near("energy",ray.E,q[6],1e-12); near("turn",ray.L,q[7],1e-12); near("from x",s.from.x,q[8],2e-5); near("from y",s.from.y,q[9],2e-5); near("from z",s.from.z,q[10],2e-5); }
    // The rim by its formula and by light itself. From far in the plane it is flat on the side that comes: for the greatest turn from -2 to 7 GM/c2.
    for (double a:{.5,.95,.998}) for (double r:{1000.,3.,1.7,1.1}) for (double y:{0.,.5,.97}) { k::Eye e(a,r,y,r>5 ? k::Eye::hover(a,r,y) : .2); e.edge();
        for (int i=0;i<256;i+=37) { const double t=2*kPi*i/256; double lo=0, hi=kPi; for (int n=0;n<24;++n) { const double m=(lo+hi)/2; (e.sky(e.ray(std::cos(m),std::sin(m)*std::sin(t),std::sin(m)*std::cos(t)),.06).sky ? hi : lo)=m; } near("rim",e.rim()[std::size_t(i)]/hi,1,3e-3); } }
    { k::Eye e(.9999,1e5,0,k::Eye::hover(.9999,1e5,0)); e.edge(); near("rim with the turn",e.rim()[128]*1e5,2,.06); near("rim against it",e.rim()[0]*1e5,7,.01); }
    // Gas as in Hole.h, and no jump at the last circle.
    near("gas",k::gas(0,10,1,3,9,false),gas(10,3,3,true),1e-9); near("gas that falls",k::gas(0,4,1,1,9,false),gas(4,3,1,true),1e-9); near("light beside it",k::gas(0,4,1,1,9,true),gas(4,3,1,false),1e-9);
    near("gas at the last circle",k::gas(.9,k::steady(.9)-1e-6,1,2,7,false),k::gas(.9,k::steady(.9)+1e-6,1,2,7,false),1e-2);
}

int main() {
    turning();
    const double deg=180/kPi;
    // Somebody who hangs still: the shadow of Synge (1966), half of the sky at the circle of light, everything at the horizon.
    for (double r:{3.0001,4.,6.,10.,1e3,1e6}) { const double s=kCritical/r*std::sqrt(1-2/r); near("shadow at rest",Eye(r,hover(r)).edge(),std::asin(std::min(s,1.)),1e-6*std::max(1.,s)+(r<3.01 ? .01 : 0)); }
    near("half of the sky at 3",Eye(3,hover(3)).edge()*deg,90,1e-3); near("shut at the horizon",Eye(2.000001,hover(2.000001)).edge()*deg,180,.3);
    near("blue overhead",Eye(2.02,hover(2.02)).look(kPi).shift,1/std::sqrt(1-2/2.02),1e-9);
    // Somebody who falls: 42 degrees at the horizon, half of the sky at the centre, and nothing jumps in between.
    near("falling through the horizon",Eye(2,0).edge()*deg,42.103,.002); near("at the centre",Eye(1e-3,0).edge()*deg,90,2.6);
    double was=Eye(20,0).edge(); for (double r=20;r>.01;r*=.99) { const double e=Eye(r,0).edge(); if (e<was || e-was>.03) { ++bad; std::printf("shadow jumps at %g\n",r); } was=e; }
    near("red overhead at the horizon",Eye(2,0).look(kPi).shift,.5,1e-12); if (Eye(.05,0).look(Eye(.05,0).edge()+.001).shift<30) { ++bad; std::printf("no blue ring near the centre\n"); }
    // Light far from the hole: straight, then Einstein's 4/b with its next term 15 pi/4 /b2.
    for (double b:{100.,1000.}) { const double t=out(1e-15,1/b)-kPi; near("bent by",t,4/b+15*kPi/4/(b*b),130/(b*b*b)); }
    near("straight",Eye(1e7,hover(1e7)).look(1).turn,kPi-1,1e-6);
    // Two eyes at one place see the same ray at different angles, but it comes from the same star.
    for (double r:{2.5,3.,5.,40.}) for (double v:{-.6,-.2,.3}) {
        const Eye fall(r,0), other(r,v); const double g=1/std::sqrt(1-v*v);
        for (double a=.05;a<3.1;a+=.05) { const double c=std::cos(a), k=std::acos((c+v)/(1+v*c)); const auto s=other.look(a), t=fall.look(k); if (s.sky!=t.sky) { if (std::fabs(a-other.edge())>1e-6) { ++bad; std::printf("shadows differ\n"); } } else if (s.sky) { near("the same star",s.turn,t.turn,1e-5*(1+t.turn)); near("Doppler",s.shift/t.shift,1/(g*(1+v*c)),1e-9); } }
    }
    // The tables give back what they were made of.
    Rays rays; Images images; for (const Eye eye:{Eye(1e5,hover(1e5)),Eye(30,hover(30)),Eye(2.1,hover(2.1)),Eye(2,0),Eye(.01,0)}) {
        rays.make(eye); images.make(rays);
        for (int row=eye.r()<3;row<2;++row) for (double c=.03;c<.995;c+=.0137) {
            const double a=rays.angle(row,c), x=c*(Rays::kWidth-1); const int i=int(x); const double t=x-i, h=1./(Rays::kWidth-1); const auto* p=&rays.texels[(std::size_t(row)*Rays::kWidth+std::size_t(i))*4];
            const double y=p[0]*(1+2*t)*(1-t)*(1-t)+p[4]*t*t*(3-2*t)+h*(p[1]*t*(1-t)*(1-t)-p[5]*t*t*(1-t)); near("ray table",y,eye.look(a).turn,2e-4*(1+y));
            // On to infinity and back from the eye to it: together the whole way, or a disc under the eye tears (the bag of December 22).
            if (const double back=std::lerp(p[2],p[6],t); row && eye.r()>3 && back<y) near("both ends",y+back,out(1e-15,1/eye.look(a).b),4e-3);
        }
        for (double s=.1;s<6;s+=.31) { const double x=s/(2*kPi)*(Images::kWidth-1); const int i=int(x); const double y=std::lerp(images.texels[std::size_t(i)*4],images.texels[std::size_t(i)*4+4],x-i), a=rays.edge+rays.narrow*std::expm1(y); near("star table",eye.look(a).turn,s,.01); }
    }
    Ways ways; ways.make();
    for (bool leaves:{false,true}) for (int j=1;j<Ways::kRows;j+=7) { const double b=Ways::passes(leaves,double(j)/(Ways::kRows-1)); near("row",Ways::row(b)*(Ways::kRows-1),j,1e-3); const auto* p=&ways.texels[std::size_t((leaves*Ways::kRows+j)*Ways::kWidth)*4];
        if (leaves) { near("leaves as it came",p[4*(Ways::kWidth-1)],0,1e-3*b); near("whole way",p[1],out(1e-15,1/b),std::min(2e-3,2e-2/b)); } else near("ends at the horizon",p[4*(Ways::kWidth-1)],.5,2e-3); }
    // Gas: no jump where the last orbit ends; face on only gravity and its own clock.
    near("gas at 6",gas(5.99999,3,1.5,true),gas(6,3,1.5,true),2e-3); near("gas from above",gas(10,0,0,true),std::sqrt(.7),1e-12);
    std::printf(bad ? "%d wrong\n" : "light around a hole: all right\n",bad); return bad!=0;
}
