// Pictures of the small moons for the arc of the site: the very ground the viewer draws (examples/planet), lit by a low sun.
//   g++ -std=c++20 -O3 tools/solar/moon_thumbs.cpp examples/planet/Open.cpp -lpthread -o moon_thumbs
//   moon_thumbs moons.json OUT [SIZE] [id ...]      writes OUT/<id>.rgba, SIZE x SIZE x 4 bytes, for tools/solar/moons.py
// No video card: a net of the ground is drawn here, nearest first, once for the eye and once for the shadows.
#include "../../examples/planet/Json.h"
#include "../../examples/planet/Tile.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <thread>
#include <vector>

using namespace genesis::planet;

/// The bodies of the file, each as its own text.
static std::vector<std::string> bodies(const std::string& s) {
    std::vector<std::string> out; int depth=0; std::size_t from=0; bool word=false;
    for (std::size_t i=0;i<s.size();++i) {
        if (word) { if (s[i]=='\\') ++i; else if (s[i]=='"') word=false; continue; }
        if (s[i]=='"') word=true;
        else if (s[i]=='{' && ++depth==2) from=i;
        else if (s[i]=='}' && depth--==2) out.push_back(s.substr(from,i-from+1));
    }
    return out;
}

static void draw(const std::string& entry, const std::string& out, int size) {
    const Json q(entry);
    const auto ground=openRock({entry,nullptr,0,{}});
    if (!ground) { std::fprintf(stderr,"no shape: %s\n",q.word("id").c_str()); return; }
    constexpr int kTwice=2;
    const int n=size*kTwice, net=(size+7)/8*8, row=net+3; const double R=ground->radius();
    struct Node { Vec at, up; float color[3]; };
    std::vector<Node> nodes(std::size_t(6*row*row));
    double most=0;
    for (int f=0;f<6;++f) {
        std::vector<double> h(std::size_t(row*row)); std::vector<Cover> c(h.size());
        const Tile tile{f,0,0,0}; ground->fill(tile,net,h.data(),c.data());
        Node* of=&nodes[std::size_t(f*row*row)];
        for (int j=0;j<row;++j) for (int i=0;i<row;++i) {
            Node& o=of[j*row+i]; o.at=tile.at((i-1.)/net,(j-1.)/net)*(R+h[std::size_t(j*row+i)]); most=std::max(most,length(o.at));
            for (int l=0;l<3;++l) { const float v=c[std::size_t(j*row+i)].color[l]/255.f; o.color[l]=v*v; }
        }
        for (int j=1;j<=net+1;++j) for (int i=1;i<=net+1;++i) { Node& o=of[j*row+i]; const Vec u=normalize(cross(of[j*row+i+1].at-of[j*row+i-1].at,of[(j+1)*row+i].at-of[(j-1)*row+i].at)); o.up=dot(u,o.at)<0 ? u*-1 : u; }
    }
    // The eye stands where the page's does, a little north of the equator; the sun is to its left and high.
    const Vec eye=direction(q.number("view.from.0",10),q.number("view.from.1",40)), side=normalize(cross(Vec{0,1,0},eye)), up=cross(eye,side), sun=normalize(side*-.62+up*.42+eye*.62);
    const Vec sunSide=normalize(cross(Vec{0,1,0},sun)), sunUp=cross(sun,sunSide);
    const double all=most*1.03;
    double box[4]{1e30,-1e30,1e30,-1e30};
    for (const Node& o:nodes) { const double a=dot(o.at,side), b=dot(o.at,up); box[0]=std::min(box[0],a); box[1]=std::max(box[1],a); box[2]=std::min(box[2],b); box[3]=std::max(box[3],b); }
    const double wide=std::max(box[1]-box[0],box[3]-box[2])*.515; const Vec middle=side*((box[0]+box[1])*.5)+up*((box[2]+box[3])*.5);
    // Both pictures, the eye's and the sun's, are parallel: nearest ground by a depth of every pixel.
    const auto raster=[&](int m, double wide, Vec middle, Vec x, Vec y, Vec z, std::vector<double>& depth, const auto& paint) {
        depth.assign(std::size_t(m*m),-1e30);
        const auto one=[&](const Node& a, const Node& b, const Node& c) {
            const double k=m/(2*wide), ax=(dot(a.at-middle,x)+wide)*k, ay=(wide-dot(a.at-middle,y))*k, bx=(dot(b.at-middle,x)+wide)*k, by=(wide-dot(b.at-middle,y))*k, cx=(dot(c.at-middle,x)+wide)*k, cy=(wide-dot(c.at-middle,y))*k, area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax);
            if (std::fabs(area)<1e-12) return;
            const double az=dot(a.at,z), bz=dot(b.at,z), cz=dot(c.at,z);
            for (int j=std::max(0,int(std::min({ay,by,cy})-.5));j<=std::min(m-1,int(std::max({ay,by,cy})+.5));++j) for (int i=std::max(0,int(std::min({ax,bx,cx})-.5));i<=std::min(m-1,int(std::max({ax,bx,cx})+.5));++i) {
                const double px=i+.5, py=j+.5, v=((px-ax)*(cy-ay)-(py-ay)*(cx-ax))/area, w=((bx-ax)*(py-ay)-(by-ay)*(px-ax))/area, u=1-v-w;
                if (u<-1e-9 || v<-1e-9 || w<-1e-9) continue;
                const double d=az*u+bz*v+cz*w; auto& now=depth[std::size_t(j*m+i)]; if (d<=now) continue;
                now=d; paint(std::size_t(j*m+i),a,b,c,u,v,w);
            }
        };
        for (int f=0;f<6;++f) for (int j=1;j<=net;++j) for (int i=1;i<=net;++i) { const Node* o=&nodes[std::size_t((f*row+j)*row+i)]; one(o[0],o[1],o[row]); one(o[1],o[row+1],o[row]); }
    };
    std::vector<double> dark, depth; const int m=n;
    raster(m,all,{},sunSide,sunUp,sun,dark,[](std::size_t,const Node&,const Node&,const Node&,double,double,double) {});
    std::vector<Node> seen(std::size_t(n*n));
    raster(n,wide,middle,side,up,eye,depth,[&](std::size_t i,const Node& a,const Node& b,const Node& c,double u,double v,double w) {
        seen[i]={a.at*u+b.at*v+c.at*w,normalize(a.up*u+b.up*v+c.up*w),{}}; for (int l=0;l<3;++l) seen[i].color[l]=float(a.color[l]*u+b.color[l]*v+c.color[l]*w); });
    std::vector<std::uint8_t> rgba(std::size_t(size*size*4));
    for (int y=0;y<size;++y) for (int x=0;x<size;++x) {
        double sum[4]{};
        for (int k=0;k<kTwice*kTwice;++k) {
            const auto i=std::size_t((y*kTwice+k/kTwice)*n+x*kTwice+k%kTwice); if (depth[i]<-1e29) continue;
            const Node& p=seen[i]; double open=0;
            for (int s=0;s<4;++s) {
                const int a=std::clamp(int((dot(p.at,sunSide)+all)/(2*all)*m-.5+(s&1)),0,m-1), b=std::clamp(int((all-dot(p.at,sunUp))/(2*all)*m-.5+(s>>1)),0,m-1);
                open+=dark[std::size_t(b*m+a)]<dot(p.at,sun)+R*.02 ? .25 : 0;
            }
            const double fall=std::max(0.,dot(p.up,sun)), look=std::max(.05,dot(p.up,eye)), lit=open*(2*fall/(fall+look)*.72+fall*.28);      // dust without air: Lommel and Seeliger, a little of Lambert
            for (int l=0;l<3;++l) sum[l]+=p.color[l]*(lit*2.1+.035); sum[3]+=1;
        }
        auto* o=&rgba[std::size_t((y*size+x)*4)];
        for (int l=0;l<3 && sum[3]>0;++l) { const double v=std::clamp(sum[l]/sum[3],0.,1.); o[l]=std::uint8_t(std::lround(255*(v<=.0031308 ? v*12.92 : 1.055*std::pow(v,1/2.4)-.055))); }
        o[3]=std::uint8_t(std::lround(255*sum[3]/(kTwice*kTwice)));
    }
    std::ofstream(out+"/"+q.word("id")+".rgba",std::ios::binary).write(reinterpret_cast<const char*>(rgba.data()),std::streamsize(rgba.size()));
}

int main(int argc, char** argv) {
    if (argc<3) { std::fprintf(stderr,"moon_thumbs moons.json OUT [SIZE] [id ...]\n"); return 2; }
    std::ifstream in(argv[1],std::ios::binary); const std::string text{std::istreambuf_iterator<char>(in),{}};
    const int size=argc>3 ? std::atoi(argv[3]) : 192; const std::set<std::string> only(argv+std::min(argc,4),argv+argc);
    auto all=bodies(text); if (!only.empty()) std::erase_if(all,[&](const std::string& s) { return !only.contains(Json(s).word("id")); });
    std::atomic<std::size_t> next{0}; std::vector<std::jthread> hands;
    for (unsigned k=0;k<std::max(1u,std::thread::hardware_concurrency());++k) hands.emplace_back([&] { for (std::size_t i;(i=next++)<all.size();) draw(all[i],argv[2],size); });
}
