// The places under the ground of own planets (GrottoForm.h, Grotto.h, GrottoPorch.h): the way is open, the camera arrives at every stop, stays out of the walls and gets out again; the mesh is whole.
#include "Grotto.h"
#include "GrottoPorch.h"
#include "../planet/Sinkhole.h"
#include <cstdio>
#include <set>

namespace gr=genesis::world::grotto; namespace gw=genesis::world; using gr::P3; using genesis::planet::Vec;
static int bad=0; static void want(bool ok, const char* what, const gr::Spec& s, double v=0) { if (!ok) { ++bad; std::printf("FAILED kind %d seed %u pull %.2f: %s (%.3f)\n",s.kind,s.seed,s.pull,what,v); } }

int main() {
    std::set<std::vector<int>> shapes;
    for (int kind=0;kind<gr::kKinds;++kind) for (std::uint32_t seed=1;seed<=12;++seed) for (const float pull:{.12f,1.f,2.6f}) {
        const gr::Spec s{kind,seed*7919u,pull,seed%3!=0}; want(gr::Spec::of(s.seed,s.code())==s,"numbers for the worker",s); const gr::Field f(s); want(f.sun().z>.8f,"the star stands high over the hole",s,f.sun().z); shapes.insert({kind,int(f.top()*100),int(f.lakeReach()*100),int(f.chamber().at.y*100),int(pull*100)});
        gr::Way w; w.enter(s); double least=99; const double all=w.length(); for (double at=0;at<=all;at+=.5) least=std::min(least,w.room(w.track(at))); want(least>gr::Way::kBody,"the way is open",s,least);
        for (const auto stop:{gr::Hall,gr::Water,gr::Nook,gr::Hall,gr::Away}) { w.to(stop); double t=0, near=99, jump=0; Vec was=w.eye(); while (t<120 && (stop==gr::Away ? !w.out() : w.going())) { w.step(1/30.); t+=1/30.; near=std::min(near,w.room(w.eye())); jump=std::max(jump,genesis::planet::length(w.eye()-was)); was=w.eye(); } want(t<90,"it arrives",s,t); want(near>.35,"out of the walls on the way",s,near); want(jump<.35,"no leaps",s,jump); if (stop!=gr::Away) want(w.stop()==stop,"at the stop it was sent to",s,w.stop()); }
        if (kind==gr::Abyss) { const auto [at,half]=f.gulf(); float free=99; for (int i=-4;i<=4;++i) for (int j=-8;j<=8;++j) for (int k=-6;k<=6;++k) free=std::min(free,f.air(at+P3{half.x*i/4,half.y*j/8,half.z*k/6})); want(free>0,"nothing stands in the gulf",s,free); }
        // A hand that pushes about at random never gets into the rock and never loses the camera.
        w.set(s,gr::Water); double near=99; for (int i=0;i<900;++i) { if (i%45==0) { const auto d=[&](int k) { return gr::dice(seed+kind*50u,std::uint32_t(i*4+k))*2.-1; }; w.stroke(d(0),d(1),d(2),i%90==0); w.look(d(3)*900,0); } w.step(1/30.); near=std::min(near,w.room(w.eye())); } want(near>.25,"a hand stays out of the walls",s,near); want(gr::length(P3{float(w.eye().x),float(w.eye().y),float(w.eye().z)})<140,"and inside",s);
    }
    // By oneself: down through the hole or into the weed, in by the door of a cave, the place opens where one is; and whoever turns back comes out where one went in, not on the line again.
    for (int kind=0;kind<gr::kKinds;++kind) for (std::uint32_t seed=1;seed<=12;++seed) {
        const gr::Spec s{kind,seed*7919u,1,true}; const gr::Field f(s); const gr::Threshold t(f); const bool deep=kind==gr::Deep, wet=gr::wet(kind); gr::Way w;
        for (int k=0;k<8;++k) {
            const double a=k*.785; const auto along=[&](double q) { return deep ? Vec{4*std::cos(a),4*std::sin(a),4-q*22} : wet ? Vec{(70-q*70)*std::cos(a),(70-q*70)*std::sin(a),9} : Vec{std::cos(a),-6+q*13,1.7}; };
            double q=0, last=t.dark(along(0)), leap=0; want(last<.01 && !t.crossed(along(0)),"daylight before the way in",s,last); while (q<1 && !t.crossed(along(q))) { q+=.0025; const double now=t.dark(along(q)); leap=std::max(leap,std::fabs(now-last)); last=now; } want(q<1,"one gets in by oneself",s,q); want(last>.97 && leap<.1,"it grows dark softly before the picture changes",s,last);
            const Vec at=along(q); w.put(s,t.inward(at),1,wet ? -.5 : 0); want(w.room(w.eye())>=gr::Way::kBody*.9 && !w.out(),"room behind the line",s,w.room(w.eye())); for (int i=0;i<30;++i) w.step(1/30.); want(!w.out(),"one stays inside",s);
            if (deep) for (const double dive:{-.6,-1.,-1.3}) { w.put(s,t.inward(at),a*1.7,dive); w.stroke(1,0,0,false); double sec=0; while (sec<25 && w.eye().z>f.roof()*.8) { w.step(1/30.); sec+=1/30.; } want(sec<25,"straight on leads down the pipe into the hall",s,w.eye().z);
                w.put(s,t.inward(at),a*1.7,-dive); w.stroke(1,0,0,false); sec=0; while (sec<25 && !w.out()) { w.step(1/30.); sec+=1/30.; } want(sec<25,"straight on leads up the pipe",s,w.eye().z); }
            // Back again by the keys alone.
            const Vec to=deep ? Vec{0,0,1} : wet ? Vec{std::cos(a),std::sin(a),0} : f.way()[0].x<f.way()[1].x ? Vec{-1,0,0} : Vec{1,0,0}; w.put(s,t.inward(at),std::atan2(to.x,to.y),0); double sec=0; while (sec<90 && !w.out()) { if (deep) w.stroke(0,0,1,false); else if (wet) w.stroke(1,0,w.speed()<.4 ? .8 : 0,false); else w.stroke(1,0,0,false); w.step(1/30.); sec+=1/30.; }
            want(sec<90,"one gets out by oneself",s,sec); want(!w.sent(),"no button has done it",s); const Vec o=t.outward(w.eye()); want(!t.crossed(o),"outside is outside",s,o.z); if (deep) want(std::hypot(o.x,o.y)<genesis::planet::Sinkhole::kThroat && o.z<-4 && o.z>-genesis::planet::Sinkhole::kFunnel,"out in the funnel of the hole",s,o.z);
        }
    }
    want(shapes.size()==std::size_t(gr::kKinds)*36,"no two places alike",{},double(shapes.size()));
    for (int kind=0;kind<gr::kKinds;++kind) {
        const gr::Spec s{kind,77,1,kind!=1}; const auto a=gr::grow(gr::Field{s},.8f,.3f), b=gr::grow(gr::Field{s},.8f,.3f); std::vector<std::uint8_t> x, y; gr::pack(a,x); gr::pack(b,y); want(x==y,"the same twice",s); gr::Place c; want(gr::unpack(x.data(),x.size(),c) && c.index.size()==a.index.size() && c.spec==s,"packed and unpacked",s); want(!gr::unpack(x.data(),x.size()-4,c),"half a file is refused",s);
        bool fine=true; for (const auto i:a.index) fine&=i<a.points.size(); for (const auto& p:a.points) for (const float v:p.at) fine&=std::isfinite(v) && std::fabs(v)<200; want(fine && a.index.size()%3==0,"corners",s); want(a.index.size()/3>20000 && a.index.size()/3<400000,"how many triangles",s,double(a.index.size()/3)); double day=0; for (const auto& p:a.points) day=std::max(day,double(p.l[0])); want(kind==gr::Vents ? day==0 : day>150,"day comes in, but not to the hot springs",s,day); want(kind==gr::Ice || !a.lamps.empty(),"something shines",s);
    }
    for (std::uint32_t seed=1;seed<=20;++seed) { gw::PorchSpec p; p.seed=seed*911; p.ice=seed%2; const gr::Spec s{p.ice ? gr::Ice : gr::Glow,p.seed}; float least=99, over=-99; for (float y=-3;y<=5;y+=.25f) least=std::min(least,gw::GrottoPorch::air(p,{0,y,1.4f})); for (float x=-4;x<=4;x+=.5f) over=std::max(over,-gw::GrottoPorch::air(p,{x,4.5f,3.4f})); want(least>.45f,"the mouth is open",s,least); want(over>.4f,"there is rock over it",s,over); }
    { const auto m=gw::GrottoPorch::form({},.5f); bool fine=!m.index.empty(); for (const auto i:m.index) fine&=i<m.points.size(); want(fine,"the porch",{}); }
    std::printf("%s\n",bad ? "bad" : "ok"); return bad ? 1 : 0;
}
