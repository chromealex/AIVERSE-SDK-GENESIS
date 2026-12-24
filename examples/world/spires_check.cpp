// The towers of Spires.h and their flock without a picture: hollow and open, every hole goes through, nobody flies through a wall or leaves his place,
// all come out in the dark and go home in the light, and thousands of them cost little.
#include "SpireForm.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <set>

using namespace genesis::world::spire;
static void must(bool ok, const char* what) { if (!ok) { std::fprintf(stderr,"spires: %s\n",what); std::exit(1); } }

int main() {
    const auto all=towers(7); must(all.size()>20 && all.size()<=kMostTowers,"as many as the shader has room for"); Mesh m; float top=0;
    for (std::size_t i=0;i<all.size();++i) {
        const auto& t=all[i]; const std::size_t from=m.points.size(), first=m.index.size(); build(m,t,int(i)); top=std::max(top,t.tall); float high=0; bool deep=false, pale=false; int through=0;
        must(std::hypot(t.x,t.y)+t.wide<125 && t.tall<40,"within the place the layer tells of"); must(t.mouth()>.25f,"a mouth");
        for (std::size_t k=from;k<m.points.size();++k) { const auto& p=m.points[k]; must(p.n[3]==i,"its number"); high=std::max(high,p.at[2]); deep|=p.at[2]<-1; pale|=p.more[1]>200; through+=p.more[0]<kThrough*.5f*255; }
        must(high>t.tall*.9f && high<t.tall*1.12f+.3f && deep && pale,"as high as asked, its foot in the ground"); must(through>0,"an opening in the wall");
        // A skin seen from outside: the faces of the outer side look away from the axis.
        int away=0, turned=0; for (std::size_t k=first;k<m.index.size();k+=3) { must(m.index[k]<m.points.size() && m.index[k]>=from,"index"); const auto& a=m.points[m.index[k]]; if (a.more[3]) continue; const auto ax=t.axis(a.at[2]); const float out=(a.at[0]-ax[0])*(a.n[0]-127.5f)+(a.at[1]-ax[1])*(a.n[1]-127.5f); (out>0 ? away : turned)++; }
        must(away>turned*8,"the outer side looks out");
    }
    std::printf("%zu towers up to %.0f m, %zu corners, %zu triangles, %.2f MB\n",all.size(),top,m.points.size(),m.index.size()/3,(m.points.size()*sizeof(Point)+m.index.size()*4)/1048576.);
    must(m.points.size()*sizeof(Point)+m.index.size()*4<6e6,"memory");

    { Mesh q; for (std::size_t i=0;i<all.size();++i) build(q,all[i],int(i),1.6f); must(q.points.size()*2<m.points.size(),"half as much for a phone"); }
    Flock f; f.set(all,9000,7); must(f.out()==0,"nobody by day"); double now=100; f.step(.05f,now,false); must(f.out()==0,"nobody by day");
    int before=0; std::set<int> from; double spent=0; int steps=0; float fast=0;
    for (;now<100+60;now+=.05) {
        std::vector<std::array<float,3>> was; if (steps%40==0) for (int i=0;i<f.count();++i) was.push_back(f.flies(std::size_t(i)) ? f.at(std::size_t(i)) : std::array<float,3>{0,0,-1e6f});
        const auto a=std::chrono::steady_clock::now(); f.step(.05f,now,true); spent+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-a).count(); ++steps; must(f.out()>=before,"they only come out in the dark"); before=f.out();
        for (std::size_t i=0;i<std::size_t(f.count());++i) if (f.flies(i)) {
            const auto& p=f.at(i); from.insert(f.tower(i)); must(std::hypot(p[0],p[1])<Flock::kFar && p[2]>0 && p[2]<Flock::kTop,"away from its place");
            if (!was.empty() && was[i][2]>-1e5f) fast=std::max(fast,std::hypot(p[0]-was[i][0],p[1]-was[i][1],p[2]-was[i][2])/.05f);
            if (steps%7==0) for (const auto& t:all) { // in its own shaft it may be under the foot of a neighbour that grew together with it
                if (p[2]>t.tall*.97f || p[2]<all[std::size_t(f.tower(i))].tall) continue;
                const auto ax=t.axis(p[2]); const float r=std::hypot(p[0]-ax[0],p[1]-ax[1]); must(r>t.round(p[2])*1.15f || r<t.mouth()*1.05f,"through a wall"); }
        }
        if (now<100+10) must(f.out()<f.count(),"not all at once");
    }
    must(f.out()==f.count(),"all are out"); must(from.size()>9,"out of many towers"); std::printf("%.1f m/s\n",fast); must(fast<45,"as fast as a bird");
    std::printf("%d in the air out of %zu towers, up to %.0f m/s, %.3f ms a step\n",f.out(),from.size(),fast,spent/steps);
    for (const double end=now+40;now<end;now+=.05) f.step(.05f,now,false);
    must(f.out()==0,"home when a sun shines");
    { const auto f=fine(); must(f.points.size()<65536 && f.index.size()%3==0,"numbers of the close body fit"); for (auto i:f.index) must(i<f.points.size(),"index of the close body"); for (const auto& p:f.points) { must(std::isfinite(p.at[0]+p.at[1]+p.at[2]+p.n[0]+p.n[1]+p.n[2]),"the close body is of numbers"); must(std::fabs(std::hypot(p.n[0],p.n[1],p.n[2])-1)<.01,"it faces somewhere"); must(std::fabs(p.at[0])<.53 && std::fabs(p.at[1])<.5 && std::fabs(p.at[2])<.09,"the close body is one span wide"); } }
    for (bool fine:{true,false}) { const auto b=body(fine); must(b.points.size()<=96,"the shader has room for a body"); for (auto i:b.index) must(i<b.points.size(),"index of a body"); std::printf("a body: %zu corners, %zu triangles\n",b.points.size(),b.index.size()/3); }
}
