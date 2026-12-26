// The ground while its tiles are on their way, without a renderer: they come in any order, some as drafts whose heights are metres off, and the
// eye moves and turns over the bed of a sea and over land. No piece of ground in the picture may be missing or drawn twice, and no fine draft
// may stand beside tiles made in full. Where all is of drafts still, as at the end of a flight, they are to be seen. At rest the ground under the eye has come in full, though the eye looks ahead.
#include "Ground.h"
#include <cstdio>
#include <functional>
#include <random>
#include <string>
#include <vector>

using namespace genesis::world;
using genesis::planet::Vec;
namespace pl=genesis::planet;

namespace {
int failed=0;
void check(bool ok, const std::string& what, double got) { std::printf("%s %s: %g\n",ok ? "ok  " : "FAIL",what.c_str(),got); failed+=!ok; }
constexpr double R=6371000;
double land(Vec d, double level) { return level+3*std::sin(d.x*R/170)*std::sin(d.z*R/230)+.4*std::sin(d.x*R/19+d.y*R/27); }
void bake(const Ground::Key& k, double level, double off, Sheet& o, const std::function<double(Vec)>& shape={}) {
    const pl::Tile t{k.face,k.level,k.x,k.y}; constexpr int M=kMesh; o={}; std::vector<Vec> p((M+1)*(M+1)); double low=1e30, high=-1e30;
    for (int j=0;j<=M;++j) for (int i=0;i<=M;++i) { const Vec d=pl::normalize(t.at(double(i)/M,double(j)/M)); const double h=shape ? shape(d) : land(d,level)+off; low=std::min(low,h); high=std::max(high,h); p[std::size_t(j*(M+1)+i)]=d*(R+h); }
    const Vec mid=pl::normalize(t.at(.5,.5)), c=mid*(R+(low+high)/2), a=pl::normalize(t.at(1,.5)-t.at(0,.5)), b=pl::normalize(pl::cross(mid,a)); double reach=0;
    const auto put=[](double* q, Vec v) { q[0]=v.x; q[1]=v.y; q[2]=v.z; }; put(o.centre,c); put(o.across,a); put(o.along,b);
    for (std::size_t i=0;i<p.size();++i) { const Vec d=p[i]-c; o.knots[i]={{float(d.x),float(d.y),float(d.z)},0,float(-pl::length(p[i])+R)}; reach=std::max(reach,pl::length(d)); }
    o.reach=float(reach); o.low=float(low); o.high=float(high); o.slope=.1f;
}
/// off: how far a draft stands over the ground in full. phone: as World.cpp sets the ground for one, tiles beside the picture grow old and go.
void travel(const std::string& name, double level, double over, double within, bool phone=false, double off=2.4) {
    const auto card=aiverse::gfx::createCpuDevice(); if (!card) { check(false,name+": no device",0); return; } auto& dev=*card;
    Ground ground; ground.smaller=false; if (phone) { ground.thrifty=true; ground.spare=250; } Ground::View v; std::mt19937 dice(7); const auto random=[&] { return dice()/4294967296.; };
    Frame& f=v.frame; f.width=1200; f.height=700; f.radius=R; f.unit=1; f.camera.fovY=.62f; v.layered=level<0;
    Vec up=pl::direction(-18.5427,-70.3697); double heading=.4; int holes=0, still=0, twice=0, mixed=0, early=0, frames=0, coarse=0, seen=0, last=0; double under=0; int beside=0, walls=0, thrower=0, aloft=0, rough=0, proud=0; std::vector<Ground::Shown> thrown; double worst=0; int drops=0, again=0, knocks=0, sure=0; double wrong=0; double knock=0; std::vector<std::pair<Vec,int>> held; std::vector<std::pair<Vec,double>> stood; auto sheet=std::make_unique<Sheet>();
    const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
    for (int step=0;step<900;++step) {
        const bool rest=step>700; if (!rest) { heading+=step%150<100 ? .012 : -.05; const Vec n=pl::normalize(Vec{0,1,0}-up*up.y), e=pl::cross(n,up); up=pl::normalize(up+(n*std::cos(heading)+e*std::sin(heading))*(.35/R)); }
        const Vec north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up);
        f.eye=up*(R+land(up,level)+over); f.altitude=level<0 ? level+over : over; f.seconds=step*.05; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
        const auto turn=aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},-.25f); f.camera.setPose({0,0,0},turn);
        float3 planes[4]; const auto cx=turn.rotate({1,0,0}), cy=turn.rotate({0,1,0}), cz=turn.rotate({0,0,-1});
        const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height); planes[0]=normalize(cx+cz*tw); planes[1]=normalize(cx*-1.f+cz*tw); planes[2]=normalize(cy+cz*th); planes[3]=normalize(cy*-1.f+cz*th);
        if (phone && step) ground.trim(dev,90,230,0,f.eye);
        ground.begin(step*.05); ground.choose(f,pixel,planes,false,v,within);
        if (step<60) ground.scout(f,pixel,planes,v);
        const auto list=ground.wishes;
        int draft=0, whole=0; for (const auto& t:v.tiles) if (t.node->tile.side(R)/kGrid<=6) ++(t.node->draft ? draft : whole);
        // What was in the picture and still is may not fall back to a coarser tile when the eye goes on.
        const auto levelAt=[&](Vec d) { double x, y; const int face=pl::faceOf(d,x,y); for (const auto& t:v.tiles) { const auto& s=t.node->tile; if (s.face!=face) continue; const double k=std::ldexp(1.,s.level), u=(x+1)/2*k-s.x, w=(y+1)/2*k-s.y; if (u>=0 && u<1 && w>=0 && w<1 && (t.quarter<0 || t.quarter==(u>=.5)+2*(w>=.5))) return s.level; } return -1; };
        const auto inside=[&](Vec d) { const float3 q=f.toSceneAxis(d*(R+land(d,level))-f.eye); for (const auto& p:planes) if (p.x*q.x+p.y*q.y+p.z*q.z<0) return false; return true; };
        if (step>200) for (const auto& [d,l]:held) if (inside(d)) drops+=levelAt(d)<l-1;
        held.clear(); for (int i=-3;i<=3;++i) for (const double far:{8.,12.,18.,27.}) { const double a=heading+i*.1; const Vec d=pl::normalize(up+(north*std::cos(a)+east*std::sin(a))*(far/R)); if (const int l=levelAt(d);l>=0 && inside(d)) held.push_back({d,l}); }
        // Whatever takes the place of another tile starts as the ground that was drawn there: no place goes up or down in one picture.
        for (const auto& [d,was]:stood) if (double h=0; ground.drawn(0,d,R,h)) { knock=std::max(knock,std::fabs(h-was)); knocks+=std::fabs(h-was)>(off==2.4 ? .7 : 3.6); }      // a fifth of the way in a picture, twenty of them a second
        stood.clear(); if (step>60) for (int i=-3;i<=3;++i) for (const double far:{0.,2.,5.,12.,30.,80.}) { const double a=heading+i*.09; const Vec d=pl::normalize(up+(north*std::cos(a)+east*std::sin(a))*(far/R)); if (double h=0; ground.drawn(0,d,R,h)) stood.push_back({d,h}); }
        // Whoever asks for the ground beside the picture is not told the height of a draft where the ground in full is known: a wall in the air, and the eye was thrown up on it.
        if (step>60) for (int i=0;i<12;++i) for (const double far:{.3,2.,6.,15.,40.}) { const double a=heading+i*pl::kPi/6; const Vec d=pl::normalize(up+(north*std::cos(a)+east*std::sin(a))*(far/R)); double h=0; if (ground.drawn(0,d,R,h) || !ground.lie(0,d,R,h)) continue;
            bool full=false; for (int l=17;l<=Ground::kFinest && !full;++l) { double x, y; const int face=pl::faceOf(d,x,y); const double k=std::ldexp(1.,l); full=ground.whole({0,face,l,int((x+1)/2*k),int((y+1)/2*k)}); } if (!full) continue;
            ++beside; walls+=std::fabs(h-land(d,level))>9; worst=std::max(worst,std::fabs(h-land(d,level))); }
        // settled() is the word that the ground there will not go up or down any more: whoever waited for it goes by its height from now on.
        if (double h=0; ground.settled(0,up,R,level+over) && ground.drawn(0,up,R,h)) { ++sure; wrong=std::max(wrong,std::fabs(h-land(up,level))); }
        // A draft may stand in for a tile that has just come into sight, put as high as the ground in full around it.
        bool off_=false; if (draft && whole && step>60) for (const auto& t:v.tiles) if (t.node->draft && t.node->tile.side(R)/kGrid<=6) for (int c=0;c<4;++c) if (t.quarter<0 || t.quarter==c) { const auto& q=t.node->tile; const Vec d=pl::normalize(q.at(.25+.5*(c&1),.25+.5*(c>>1))); double h=0; off_|=ground.drawn(0,d,R,h) && std::fabs(h-land(d,level))>1; }
        // What stands beside the picture and throws its shadow into it stands on the ground as well: a draft metres over the beach laid a black square on the sand.
        if (step>60 && whole && !draft) {
            f.sun=f.toSceneAxis(pl::normalize(up*std::sin(1.)+(north*std::cos(heading+2.6)+east*std::sin(heading+2.6))*std::cos(1.))); ground.shaders(f,pixel,planes,v,thrown);
            for (std::size_t i=v.tiles.size();i<thrown.size();++i) { const auto& t=thrown[i]; const auto& q=t.node->tile; if (q.side(R)/kGrid>6 && !t.low) continue; const Vec d=pl::normalize(t.quarter<0 ? q.at(.5,.5) : q.at(.25+.5*(t.quarter&1),.25+.5*(t.quarter>>1)));
                double u, w; pl::faceOf(d,u,w); const double h=Ground::mesh(*t.node,(u+1)/2,(w+1)/2,R);
                // A rough one that stands in for finer tiles lies lower than its own heights.
                if (t.low) { const float3 at=f.toScene(t.node->centre); const double x=at.x-t.u.offset[0], y=at.y-t.u.offset[1], z=at.z-t.u.offset[2]; ++rough; proud+=std::sqrt(x*x+y*y+z*z)<q.side(R)/kMesh*.02 || pl::dot(f.toBodyAxis(float3{float(x),float(y),float(z)}),t.node->centre)<=0; continue; }
                ++thrower; aloft+=std::fabs(h-land(d,level))>1; }
        }
        again+=step>880 && std::any_of(ground.wishes.begin(),ground.wishes.end(),[](const auto& w) { return !w.later; });
        mixed+=off_; early+=step<60 && draft>3; last=step>890 ? last+draft : 0;
        if (step>40) {
            ++frames;
            for (int i=-9;i<=9;++i) for (int j=0;j<14;++j) {
                const double far=1.5*std::pow(1.42,j), a=heading+i*.055; if (far>std::min(within,2000.)*.8) break;
                const Vec d=pl::normalize(up+(north*std::cos(a)+east*std::sin(a))*(far/R)), at=d*(R+land(d,level))-f.eye; const float3 q=f.toSceneAxis(at); bool in=true;
                for (const auto& p:planes) in&=p.x*q.x+p.y*q.y+p.z*q.z>.02*far; if (!in) continue;
                for (double k=.02;k<.98 && in;k+=.02) { const Vec w=f.eye+at*k; in=pl::length(w)-R-land(pl::normalize(w),level)>.05*far*(1-k)*.2+.02*far; if (k>.9) break; } if (!in) continue;
                double x, y; const int face=pl::faceOf(d,x,y); int n=0; ++seen;
                for (const auto& t:v.tiles) {
                    const auto& s=t.node->tile; if (s.face!=face) continue; const double k=std::ldexp(1.,s.level), u=(x+1)/2*k-s.x, w=(y+1)/2*k-s.y; if (u<0 || u>=1 || w<0 || w>=1) continue;
                    if (t.quarter>=0 && t.quarter!=(u>=.5)+2*(w>=.5)) continue; ++n;
                }
                if (off!=2.4 && draft) continue;      // of drafts alone the ground stands elsewhere
                holes+=!n; twice+=n>1; still+=!n && step>880;
            }
        }
        // Coarse ones come soon, the rest in any order; a picture may wait for some for seconds.
        for (const auto& w:list) if (w.key.level<4 || random()<(rest || w.draft ? .5 : .06)) {
            bake(w.key,level,w.draft && pl::Tile{0,w.key.level,0,0}.side(R)/kGrid<=6 ? off : 0,*sheet); ground.take(dev,w.key,*sheet); if (w.draft) ground.draft(w.key);
        }
        if (step>890) { double h=-1e9; ground.height(0,up,R,h); under=std::max(under,std::fabs(h-land(up,level))); }
        if (step==899) for (const auto& t:v.tiles) if (const double way=std::max(pl::length(t.ball.centre-f.eye)-t.ball.reach,0.); way<over*2) coarse=std::max(coarse,t.node->tile.level);
    }
    check(seen>20000,name+": places looked at",seen); check(still==0,name+": places without ground at rest",still); check(holes<=(off==2.4 ? 0 : seen/25),name+": places without ground",holes);      // the heights of a tile that turns out to be in the picture take a moment check(twice==0,name+": places drawn twice",twice);
    check(drops<20,name+": places that fell back two levels or more",drops); check(again==0,name+": pictures at rest that ask for ground anew",again);
    check(knocks==0,name+": places that went up or down at once, the worst by "+std::to_string(knock)+" m",knocks);
    check(beside>1000,name+": places beside the picture asked for their ground",beside); check(walls==0,name+": and those told metres off, the worst by "+std::to_string(worst)+" m",walls);
    check(sure>100,name+": pictures whose ground under the eye is known to be the true one",sure); check(wrong<.9,name+": and how far it is from it, m",wrong);
    // Where the eye turns to ground of which nothing is here in full, drafts come first there as after a flight, and a whole tile far beside them may still be in the picture.
    check(mixed<=frames/25,name+": pictures with drafts a step off the whole tiles beside them, of "+std::to_string(frames),mixed);
    check(thrower>100 && aloft==0,name+": drafts in the air that throw a shadow into the picture, of "+std::to_string(thrower),aloft);
    check(rough>100 && proud==0,name+": rough stand-ins beside the picture that are not lowered, of "+std::to_string(rough),proud);
    check(early>10,name+": pictures of fine drafts at the end of a flight",early); check(last==0,name+": drafts left at rest",last); check(coarse>=20,name+": at rest all of it comes, level under the eye",coarse);
    check(under<.3,name+": the ground at the feet, out of the picture, is as high as it will be, off by m",under);
}
/// A steep mountain side whose drafts are up to thirty metres off, and an eye two metres over it that keeps over the ground as it was drawn last
/// (lie) and is lifted where the new picture stands higher: never under what is drawn, and the picture is as high as the instrument says.
void climb() {
    const auto card=aiverse::gfx::createCpuDevice(); if (!card) { check(false,"slope: no device",0); return; } auto& dev=*card;
    Ground ground; ground.smaller=false; Ground::View v; std::mt19937 dice(5); const auto random=[&] { return dice()/4294967296.; };
    Frame& f=v.frame; f.width=1200; f.height=700; f.radius=R; f.unit=1; f.camera.fovY=.62f; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
    const auto hill=[](Vec d) { return 700+260*std::sin(d.x*R/420)*std::sin(d.z*R/510)+20*std::sin(d.x*R/61+d.y*R/70); };
    Vec up=pl::direction(26.593475,66.585439); double heading=.4; int loaded=0, under=0, lifts=0, frames=0; auto sheet=std::make_unique<Sheet>();
    for (int step=0;step<900;++step) {
        if (step>80 && step<700) { heading+=step%150<100 ? .012 : -.05; const Vec n=pl::normalize(Vec{0,1,0}-up*up.y), e=pl::cross(n,up); up=pl::normalize(up+(n*std::cos(heading)+e*std::sin(heading))*(.6/R)); }
        const Vec north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up); f.seconds=step*.05; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
        const auto turn=aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},-.25f); f.camera.setPose({0,0,0},turn);
        float3 planes[4]; const auto cx=turn.rotate({1,0,0}), cy=turn.rotate({0,1,0}), cz=turn.rotate({0,0,-1});
        const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height); planes[0]=normalize(cx+cz*tw); planes[1]=normalize(cx*-1.f+cz*tw); planes[2]=normalize(cy+cz*th); planes[3]=normalize(cy*-1.f+cz*th);
        const auto pick=[&](double h) { f.eye=up*(R+h+2); f.altitude=2; ground.choose(f,pixel,planes,false,v,1e30); };
        double was=700, h=0; ground.lie(0,up,R,was); ground.begin(step*.05); pick(was);
        const auto list=ground.wishes; bool any=ground.drawn(0,up,R,h);
        if (any && step>10) { ++frames; double l=0; ground.height(0,up,R,l); loaded+=h>l+2; lifts+=h>was+2; }
        for (int n=0;n<3 && any && h>was+1;++n) { pick(was=h); any=ground.drawn(0,up,R,h); }
        if (any) under+=h>was+2;
        if (step<60) ground.scout(f,pixel,planes,v);
        for (const auto& w:list) if (w.key.level<4 || random()<(step>700 || w.draft ? .5 : .06)) {
            const double wide=pl::Tile{0,w.key.level,0,0}.side(R)/kGrid; bake(w.key,0,0,*sheet,[&](Vec d) { return hill(d)+(w.draft && wide<=6 ? 30*std::sin(d.x*R/900+d.z*R/700) : 0); });
            ground.take(dev,w.key,*sheet); if (w.draft) ground.draft(w.key);
        }
        if (step==899) { double l=0; ground.height(0,up,R,l); check(any && std::fabs(h-hill(up))<.3,"slope: at rest the drawn ground is the true one, off by m",h-hill(up)); check(std::fabs(h-l)<1e-3,"slope: and the loaded one as well",h-l);
            // What stands beside an eye is found: the nearest of the drawn places all around it, and it is nearer than the ground below.
            double steepest=1; for (double high:{3.,40.}) for (double off:{-60.,0.,60.,120.}) {
                const Vec over=pl::normalize(up+east*(off/R)); double foot=0; if (!ground.drawn(0,over,R,foot)) continue; const Vec eye=over*(R+foot+high); double least=high; for (double x=-high;x<=high;x+=high*.01) for (double y=-high;y<=high;y+=high*.01) { const Vec d=pl::normalize(eye+east*x+north*y); double at=0; if (ground.drawn(0,d,R,at)) least=std::min(least,pl::length(d*(R+at)-eye)); }
                const double found=ground.beside(0,eye,high); steepest=std::min(steepest,found/high); if (std::fabs(found-least)>high*.01) check(false,"slope: the nearest ground beside an eye "+std::to_string(high)+" m up, instead of "+std::to_string(least)+" m",found);
            }
            check(steepest<.95,"slope: the nearest ground beside an eye, in heights over what is under it",steepest); }
    }
    check(loaded+lifts>5,"slope: pictures in which an eye that keeps over the loaded ground would be under the drawn one, of "+std::to_string(frames),loaded+lifts);
    check(under==0,"slope: pictures from under the ground",under);
}
/// Mountains on the way in: the heights of drafts lack all that is narrower than some hundred metres, so on the slopes they are tens of metres off, not
/// evenly but as the ridges run. Steps between the tiles of the picture, in pixels. speed: m a picture, for an eye that walks on once the picture is of tiles in full.
void mountains(const std::string& name, double over, double speed, double most) {
    const auto card=aiverse::gfx::createCpuDevice(); if (!card) { check(false,name+": no device",0); return; } auto& dev=*card;
    Ground ground; ground.smaller=false; Ground::View v; std::mt19937 dice(5); const auto random=[&] { return dice()/4294967296.; };
    Frame& f=v.frame; f.width=1200; f.height=700; f.radius=R; f.unit=1; f.camera.fovY=.62f; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
    const auto broad=[](Vec d) { return 900+420*std::sin(d.x*R/1900)*std::sin(d.z*R/2300+d.y*R/3100); };
    const auto hill=[&](Vec d) { return broad(d)+38*std::sin(d.x*R/95+d.y*R/140)*std::sin(d.z*R/120)+3*std::sin(d.x*R/17+d.z*R/21); };
    Vec up=pl::direction(26.593475,66.585439); double heading=.4, high=0, sum=0; int frames=0, bad=0, first=-1; double got[3]{}; int n3[3]{}; auto sheet=std::make_unique<Sheet>();
    for (int step=0;step<900;++step) {
        const Vec north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up); if (speed>0 && step>300 && step<750) { heading+=.002; up=pl::normalize(up+(north*std::cos(heading)+east*std::sin(heading))*(speed/R)); }
        f.seconds=step*.05; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0;
        const auto turn=aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},-.15f); f.camera.setPose({0,0,0},turn);
        float3 planes[4]; const auto cx=turn.rotate({1,0,0}), cy=turn.rotate({0,1,0}), cz=turn.rotate({0,0,-1});
        const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height); planes[0]=normalize(cx+cz*tw); planes[1]=normalize(cx*-1.f+cz*tw); planes[2]=normalize(cy+cz*th); planes[3]=normalize(cy*-1.f+cz*th);
        f.eye=up*(R+hill(up)+over); f.altitude=over; ground.begin(step*.05); ground.choose(f,pixel,planes,false,v,1e30);
        { const int q=step<120 ? 0 : step<300 ? 1 : 2; double g=0; int m=0; for (const auto& t:v.tiles) { const double d=std::max(pl::length(t.ball.centre-f.eye)-t.ball.reach*.5,5.); g+=t.node->tile.side(R)/kGrid/d/pixel*(t.quarter>=0 ? .25 : 1); m+=1; } got[q]+=g/std::max(m,1); ++n3[q]; bool w=false; for (const auto& t:v.tiles) w|=!t.node->draft && t.node->tile.side(R)/kGrid<10; if (w && first<0) first=step; }
        const auto list=ground.wishes; if (step<20) ground.scout(f,pixel,planes,v);
        if (step>12 && step%4==0) { double b[2]; const double w=ground.walls(v,pixel,b); ++frames; sum+=w; bad+=w>3; high=std::max(high,w); }
        for (const auto& w:list) if (w.key.level<4 || random()<(step>820 || w.draft ? .5 : .05)) {
            const double wide=pl::Tile{0,w.key.level,0,0}.side(R)/kGrid; bake(w.key,0,0,*sheet,[&](Vec d) { return w.draft && wide<160 ? broad(d) : hill(d); });
            ground.take(dev,w.key,*sheet); if (w.draft) ground.draft(w.key);
        }
    }
    std::printf("     %s: steps over 3 px in %d pictures of %d, mean of the highest %.1f px; first fine whole tile at %d; texel in pixels %.1f %.1f %.1f\n",name.c_str(),bad,frames,sum/frames,first,got[0]/n3[0],got[1]/n3[1],got[2]/n3[2]);
    check(high<most,name+": highest step between two tiles, px",high);
}
/// A shore: open ground that falls gently and an eye two metres over it that comes down, looks around and walks on, while the net is late. Pieces of it stood as
/// plates there, each at a height of its own, with a slit under the edge of the higher ones: beside fine tiles a quarter of one some levels wider stands in for
/// one that is late, and a worker that lacks a piece of the survey makes other ground than the rest. mixed: one tile in four is off by so many metres.
void shore(const std::string& name, double turn, double walk, double mixed, bool phone=false) {
    const auto card=aiverse::gfx::createCpuDevice(); if (!card) { check(false,name+": no device",0); return; } auto& dev=*card;
    Ground ground; ground.smaller=false; if (phone) ground.stride=2; Ground::View v; std::mt19937 dice(5); const auto random=[&] { return dice()/4294967296.; };
    Frame& f=v.frame; f.width=2200; f.height=1000; f.radius=R; f.unit=1; f.camera.fovY=.62f; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height, dt=1/30.;
    const auto broad=[](Vec d) { return 392+6*std::sin(d.x*R/75+d.z*R/110)+1.5*std::sin(d.y*R/41); };
    const auto bank=[&](Vec d) { return broad(d)+.12*std::sin(d.x*R/3.1+d.y*R/4.3)*std::sin(d.z*R/3.7); };
    struct Job { Ground::Key key; bool draft; double due; }; std::vector<Job> jobs; auto sheet=std::make_unique<Sheet>();
    Vec up=pl::direction(21.118696,-11.431676); double high=0, slit=0, heading=.4, share=0; int bad=0, frames=0, sewn=0;
    for (int step=0;step*dt<32;++step) {
        const double t=step*dt, over=t<8 ? 3000 : 2+2998*std::pow(std::max(0.,1-(t-8)/3),5); const bool goes=t>17 && t<21; if (goes) heading+=turn*dt;
        Vec north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up); if (goes) { up=pl::normalize(up+(north*std::cos(heading)+east*std::sin(heading))*(walk*dt/R)); north=pl::normalize(Vec{0,1,0}-up*up.y); east=pl::cross(north,up); }
        f.seconds=t; f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0; f.eye=up*(R+bank(up)+over); f.altitude=over;
        const auto look=aiverse::render::quat::axisAngle({0,1,0},float(-heading))*aiverse::render::quat::axisAngle({1,0,0},over>30 ? -1.2f : -.3f); f.camera.setPose({0,0,0},look);
        const auto cx=look.rotate({1,0,0}), cy=look.rotate({0,1,0}), cz=look.rotate({0,0,-1}); const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height);
        const float3 planes[4]={normalize(cx+cz*tw),normalize(cx*-1.f+cz*tw),normalize(cy+cz*th),normalize(cy*-1.f+cz*th)}; ground.begin(t); ground.choose(f,pixel,planes,false,v,1e30); ground.settle(dev,v);
        auto list=ground.wishes; std::sort(list.begin(),list.end(),[](const auto& a, const auto& b) { return a.weight>b.weight; });
        share=std::min(share+4,8.); for (const auto& w:list) { if (share<1) break; if (!w.draft && pl::Tile{0,w.key.level,0,0}.side(R)/kGrid<160 && t<14) continue; share-=1; ground.asked(w.key); jobs.push_back({w.key,w.draft,t+.05+.1*random()}); }
        for (std::size_t j=0;j<jobs.size();) if (jobs[j].due<=t) {
            const auto q=jobs[j]; jobs.erase(jobs.begin()+std::ptrdiff_t(j)); const double wide=pl::Tile{0,q.key.level,0,0}.side(R)/kGrid, off=(q.key.x*7+q.key.y*13+q.key.level)%4==0 ? mixed : 0;
            bake(q.key,0,0,*sheet,[&](Vec d) { return q.draft && wide<160 ? broad(d)+1.6 : bank(d)+off*(1+.5*std::sin(d.x*R/4)); }); ground.take(dev,q.key,*sheet,R); if (q.draft) ground.draft(q.key);
        } else ++j;
        if (over>60 || step%3) continue;
        ++frames; sewn+=ground.seams>0; double worst=0;
        for (const auto& s:v.tiles) { const auto& q=s.node->tile; if (q.side(R)>60 || s.far) continue; const double skirt=std::max((s.node->high-s.node->low)*.25,q.side(R)*.06);
            for (int e=0;e<4;++e) for (int i=1;i<16;i+=2) {
                const double u=i/16.; const auto at=[&](double w) { return pl::normalize(e==0 ? q.at(u,w) : e==1 ? q.at(1-w,u) : e==2 ? q.at(u,1-w) : q.at(w,u)); };
                double a=0, b=0; const Vec x=at(1e-6), y=at(-1e-6); if (pl::length(x*(R+bank(x))-f.eye)>25+over || !ground.drawn(0,x,R,a) || !ground.drawn(0,y,R,b)) continue; worst=std::max(worst,std::fabs(a-b)); slit=std::max(slit,a-b-skirt); } }
        high=std::max(high,worst); bad+=worst>.03;
    }
    std::printf("     %s: steps over 3 cm in %d pictures of %d, edges closed in %d\n",name.c_str(),bad,frames,sewn);
    check(high<.03,name+": the highest step near by, m",high); check(slit<=0,name+": how far a skirt does not reach down such a step, m",slit);
}
/// From one mountain to another on the same planet: up, over and down in three seconds and a half, with the ground of the end asked for from the start on.
void hop(const std::string& name, double way, double top, double slow) {
    const auto card=aiverse::gfx::createCpuDevice(); if (!card) { check(false,name+": no device",0); return; } auto& dev=*card;
    Ground ground; ground.smaller=false; Ground::View v; std::mt19937 dice(5); const auto random=[&] { return dice()/4294967296.; };
    Frame& f=v.frame; f.width=1200; f.height=700; f.radius=R; f.unit=1; f.camera.fovY=.62f; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height;
    const auto broad=[](Vec d) { return 900+420*std::sin(d.x*R/1900)*std::sin(d.z*R/2300+d.y*R/3100); };
    const auto hill=[&](Vec d) { return broad(d)+38*std::sin(d.x*R/95+d.y*R/140)*std::sin(d.z*R/120)+3*std::sin(d.x*R/17+d.z*R/21); };
    const Vec from=pl::direction(26.593475,66.585439), side=pl::normalize(pl::cross(Vec{0,1,0},from)); auto sheet=std::make_unique<Sheet>(); double blur=0; int due=-1, many=0; const int kGo=220, kLand=290;
    for (int step=0;step<520;++step) {
        const double t=std::clamp((step-kGo)/double(kLand-kGo),0.,1.), e=t*t*(3-2*t);
        const auto pose=[&](double e, double over, Frame& g, float3 (&planes)[4]) {
            const Vec up=pl::normalize(from+side*(way*e/R)), north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up); g.seconds=step*.05; g.turn[0]=east; g.turn[1]=up; g.turn[2]=north*-1.0;
            const auto turn=aiverse::render::quat::axisAngle({0,1,0},-.4f)*aiverse::render::quat::axisAngle({1,0,0},-.15f); g.camera.setPose({0,0,0},turn); const auto cx=turn.rotate({1,0,0}), cy=turn.rotate({0,1,0}), cz=turn.rotate({0,0,-1});
            const float th=std::tan(g.camera.fovY*.5f), tw=th*float(g.width)/float(g.height); planes[0]=normalize(cx+cz*tw); planes[1]=normalize(cx*-1.f+cz*tw); planes[2]=normalize(cy+cz*th); planes[3]=normalize(cy*-1.f+cz*th); g.eye=up*(R+hill(up)+over); g.altitude=over; };
        float3 planes[4]; pose(e,10+top*4*t*(1-t),f,planes); ground.begin(step*.05); ground.choose(f,pixel,planes,false,v,1e30);
        if (step>=kGo && step<kLand+20) { Frame end=f; float3 to[4]; pose(1,10,end,to); ground.scout(end,pixel,to,v); }
        const auto list=ground.wishes;
        double wide=0; for (const auto& s:v.tiles) { const double d=std::max(pl::length(s.ball.centre-f.eye)-s.ball.reach,20.); if (d<3000) wide=std::max(wide,s.node->tile.side(R)/kGrid/d/pixel*(s.quarter>=0 ? .5 : 1)); }
        if (step>=kLand && step%4==0) blur+=std::min(wide,99.)/58;
        if (step>=kLand && due<0 && wide<12) due=step-kLand; double b[2]; const double w=step>=kLand ? ground.walls(v,pixel,b) : 0; many+=w>3;
        for (const auto& w:list) if (w.key.level<4 || random()<(step<150 ? .5 : w.draft ? .4 : slow)) {
            const double wide=pl::Tile{0,w.key.level,0,0}.side(R)/kGrid; bake(w.key,0,0,*sheet,[&](Vec d) { return w.draft && wide<160 ? broad(d) : hill(d); }); ground.take(dev,w.key,*sheet); if (w.draft) ground.draft(w.key);
        }
    }
    std::printf("     %s: widest texel near by after landing, on the mean %.1f px\n",name.c_str(),blur); check(due>=0 && due<8,name+": pictures after landing until the ground near by is there, if only of drafts",due); check(many<20,name+": pictures after landing with a step over 3 px between two tiles, of 230",many);
}
/// A place is chosen from high above, and the workers bring only six tiles a picture: the ground at the place itself is asked for to the bottom first, the rest
/// of the picture after it, and scout() tells how much of it is here without ever going back by much.
void ahead() {
    const auto card=aiverse::gfx::createCpuDevice(); if (!card) { check(false,"ahead: no device",0); return; } auto& dev=*card;
    Ground ground; ground.smaller=false; Ground::View v; Frame& f=v.frame; f.width=1200; f.height=700; f.radius=R; f.unit=1; f.camera.fovY=.62f; const double pixel=2*std::tan(f.camera.fovY*.5)/f.height, over=400, back=700;
    const Vec up=pl::direction(26.593475,66.585439), north=pl::normalize(Vec{0,1,0}-up*up.y), east=pl::cross(north,up); f.turn[0]=east; f.turn[1]=up; f.turn[2]=north*-1.0; f.eye=up*(R+over)-north*back; f.altitude=over;
    const auto turn=aiverse::render::quat::axisAngle({1,0,0},-float(std::atan2(over,back))); f.camera.setPose({0,0,0},turn); const auto cx=turn.rotate({1,0,0}), cy=turn.rotate({0,1,0}), cz=turn.rotate({0,0,-1}); const float th=std::tan(f.camera.fovY*.5f), tw=th*float(f.width)/float(f.height);
    const float3 planes[4]={normalize(cx+cz*tw),normalize(cx*-1.f+cz*tw),normalize(cy+cz*th),normalize(cy*-1.f+cz*th)};
    const int goal=ground.depthFor(R,std::hypot(over,back)); auto sheet=std::make_unique<Sheet>(); int deep=-1, all=-1; double share=0, fell=0; const auto give=[&](const Ground::Wish& w) { bake(w.key,0,0,*sheet,[](Vec) { return 0.; }); ground.take(dev,w.key,*sheet); if (w.draft) ground.draft(w.key); };
    Ground::View high; high.frame=f; high.frame.eye=up*(R*4); high.frame.altitude=R*3; for (int step=0;step<20;++step) { high.frame.seconds=step*.05; ground.begin(step*.05); ground.choose(high.frame,pixel,planes,false,high,1e30); const auto list=ground.wishes; for (const auto& w:list) give(w); }      // the whole disc, as it is seen before the choice
    for (int step=0;step<400 && all<0;++step) {
        f.seconds=1+step*.05; ground.begin(f.seconds); const double now=ground.scout(f,pixel,planes,v,up); fell=std::max(fell,share-now); share=now; if (now>.69) all=step;
        auto list=ground.wishes; std::sort(list.begin(),list.end(),[](const auto& a, const auto& b) { return a.weight>b.weight; }); if (list.size()>6) list.resize(6);
        for (const auto& w:list) give(w);
        if (deep<0 && ground.depth(0,up,true)>=goal-1) deep=step;
    }
    std::printf("     ahead: the place itself after %d pictures, all of the picture in drafts after %d\n",deep,all); check(deep>=0 && deep<=goal*2,"ahead: pictures until the ground at the place is there",deep); check(all>deep*2,"ahead: the rest comes after it",all); check(fell<.2,"ahead: how far the share went back",fell);
}
}

int main() {
    shore("a shore, looking round",.8,0,0); shore("a shore, walking, one worker in four off by 15 cm",0,4,.15); shore("a shore, looking round, one in four off by 75 cm",.8,0,.75); shore("a shore on a phone, walking, one in four off by 15 cm",0,4,.15,true);
    mountains("mountains, standing",25,0,8); mountains("mountains, walking",5,1,8); mountains("mountains, flying",300,25,4); 
    hop("to a mountain 25 km off",25000,3000,.05); hop("to a mountain 400 km off",400000,90000,.05);
    hop("to a mountain 25 km off, a slow net",25000,3000,.01); hop("to a mountain 400 km off, a slow net",400000,90000,.01);
    ahead(); climb();
    travel("the bed of a sea",-66,5,260); travel("land",300,3,1e30);
    travel("the bed of a sea on a phone",-66,5,260,true); travel("land on a phone",300,3,1e30,true);
    // Drafts of a savanna stood fifteen metres off, and with those that were only stepped over the ground before the feet went out of the picture.
    travel("land, drafts far too low",300,3,1e30,false,-15); travel("land, drafts far too high",300,3,1e30,false,15);
    std::printf(failed ? "%d failed\n" : "all good\n",failed); return failed!=0;
}
