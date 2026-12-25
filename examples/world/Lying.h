#pragma once
// The stones that the pictures of the ground show, as bodies. No renderer.
// Every picture of Macro.h was taken of a bed strewn with the models of Stones.h, and tools/macro/lay.py knows where each of them lay. A worker feels the ground of
// a small tile (survey), the viewer finds out which copies of the pictures lie there, by the dice of the shader, and hands their stones to Stones.h.
#include "MossBed.h"
#include "../planet/Scree.h"
#include <array>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace genesis::world {

class Lying {
public:
    /// A kind of ground of a body: slot 0 loose, 1 soil, 2 bare rock of Macro.h.
    struct Kind { std::string patch; double side=1; std::array<double,3> low{}, middle{}, high{}, mean{}; bool even=false; };      // mean: of the picture, as the palette counts; even: loose ground, whose spots Macro.h pales
    using Kinds=std::vector<Kind>;
    struct Row { float x, y, size, turn, tilt[2], lift, flat, tone, place; std::uint8_t model; };       // metres in the picture, y up it

    /// Tiles of 0.5 to 1 m: the first level below those of Scree.
    static int level(double radius) { return planet::Scree::last(radius)+1; }

    /// lying.bin of tools/macro/lay.py.
    bool file(const std::uint8_t* p, std::size_t size) {
        std::uint32_t n=0; if (size<8 || std::memcmp(p,"LAY1",4)) return false; std::memcpy(&n,p+4,4); if (n>64 || size<8+std::size_t(n)*24) return false;
        std::map<std::string,std::vector<Row>> all; std::size_t at=8+std::size_t(n)*24;
        for (std::uint32_t k=0;k<n;++k) {
            const auto* h=p+8+k*24; char name[17]{}; float side; std::uint32_t count; std::memcpy(name,h,16); std::memcpy(&side,h+16,4); std::memcpy(&count,h+20,4); if (count>100000 || size<at+std::size_t(count)*13) return false;
            auto& rows=all[name]; rows.reserve(count);
            for (std::uint32_t i=0;i<count;++i, at+=13) {
                const auto* b=p+at; std::uint16_t x, y; std::memcpy(&x,b,2); std::memcpy(&y,b+2,2); const auto s=[&](int e) { return float(std::int8_t(b[e])); };
                if (b[8]>=12) return false;
                rows.push_back({x/65536.f*side,y/65536.f*side,.0024f*std::exp2(b[4]/28.f),b[5]/256.f*6.2831853f,{s(6)/80,s(7)/80},s(9)/100,b[10]/200.f,b[11]/100.f,b[12]/255.f,b[8]});
            }
        }
        rows_=std::move(all); return true;
    }
    bool ready() const { return !rows_.empty(); }

    static constexpr int kCells=16, kRow=kCells+3;
    static_assert(kRow*kRow*(5+sizeof(planet::Cover))%sizeof(planet::Stone)!=0);      // by this Stones::give() tells ground from stones
    /// Bytes for Stones::give(): the middle of the tile, then heights over it, what lies there and how far it is trodden down on a lattice; the middle alone where the ground hangs over itself.
    static void survey(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) {
        double high[kRow*kRow]; planet::Cover cover[kRow*kRow]; planet::Vec middle{}; const bool folded=s.folded(); if (!folded) { s.fill(t,kCells,high,cover); middle=t.at(.5,.5)*(s.radius()+high[(kCells/2+1)*kRow+kCells/2+1]); }
        out.resize(sizeof middle); std::memcpy(out.data(),&middle,sizeof middle); if (folded) return;
        const double from=high[(kCells/2+1)*kRow+kCells/2+1], sea=s.sea(); bool any=false; for (int k=0;k<kRow*kRow;++k) { any|=cover[k].snow<200 && cover[k].ice<200 && cover[k].wet<200; if (high[k]<sea) cover[k].wet=255; } if (!any) return;
        out.resize(sizeof middle+kRow*kRow*(5+sizeof(planet::Cover))); auto* to=out.data()+sizeof middle;
        for (int k=0;k<kRow*kRow;++k, to+=4) { const float h=float(high[k]-from); std::memcpy(to,&h,4); }
        std::memcpy(to,cover,sizeof cover); to+=sizeof cover;
        const double wide=t.side(s.radius()); const bool near=s.trodden(t.at(.5,.5),wide)>0;
        for (int j=-1, k=0;j<=kCells+1;++j) for (int i=-1;i<=kCells+1;++i, ++k) to[k]=near ? std::uint8_t(std::lround(std::clamp(s.trodden(t.at(double(i)/kCells,double(j)/kCells)),0.,1.)*255)) : 0;
    }

    /// The stones of a tile, large ones first. lean: the pictures lie as the shader of phones lays them.
    std::vector<planet::Stone> lay(const planet::Tile& t, planet::Vec middle, const std::uint8_t* bytes, std::size_t size, const Kinds& kinds, bool lean) const {
        using planet::Vec; using planet::dot; std::vector<planet::Stone> out; if (size<kRow*kRow*(5+sizeof(planet::Cover))) return out;
        float high[kRow*kRow]; planet::Cover cover[kRow*kRow]; std::memcpy(high,bytes,sizeof high); std::memcpy(cover,bytes+sizeof high,sizeof cover);
        const auto& F=planet::kFaces[t.face]; const double from=planet::length(middle), all=std::ldexp(1.,t.level); const Vec up=middle*(1/from);
        // The chart of macroGround(): metres along the face, and metres of the level ground from them.
        const Vec t1=planet::normalize(F.across-up*dot(up,F.across)), t2=planet::cross(up,t1); const double a0=dot(t1,F.across), b0=dot(t1,F.along), c0=dot(t2,F.along);
        // On the tile, 0..1, of a place of the chart; the ground there is needed for it, so it is found in steps.
        const auto feel=[&](double u, double v, double& du, double& dv) { const double x=std::clamp(u,0.,1.)*kCells, y=std::clamp(v,0.,1.)*kCells; const int i=std::min(int(x),kCells-1), j=std::min(int(y),kCells-1); const double p=x-i, q=y-j;
            const auto h=[&](int n, int m) { return double(high[(j+m+1)*kRow+i+n+1]); }; du=((h(1,0)-h(0,0))*(1-q)+(h(1,1)-h(0,1))*q)*kCells; dv=((h(0,1)-h(0,0))*(1-p)+(h(1,1)-h(1,0))*p)*kCells; return (h(0,0)*(1-p)+h(1,0)*p)*(1-q)+(h(0,1)*(1-p)+h(1,1)*p)*q; };
        double x0=1e300, x1=-1e300, y0=1e300, y1=-1e300; for (int j=-1;j<=kCells+1;j+=kCells/2+1) for (int i=-1;i<=kCells+1;i+=kCells/2+1) { const Vec p=t.at(double(i)/kCells,double(j)/kCells)*(from+high[(j+1)*kRow+i+1]); const double x=dot(p,F.across), y=dot(p,F.along); x0=std::min(x0,x); x1=std::max(x1,x); y0=std::min(y0,y); y1=std::max(y1,y); }
        const Vec X=t.at(1,.5)-t.at(0,.5), Y=t.at(.5,1)-t.at(.5,0); const double wide=planet::length(X)*from, tall=planet::length(Y)*from;
        for (int slot=0;slot<int(kinds.size());++slot) {
            const Kind& K=kinds[std::size_t(slot)]; const auto found=rows_.find(K.patch); if (found==rows_.end()) continue;
            const double side=K.side, n=std::max(1.,std::floor(8/(side*.62)+.5)), cell=8/n;
            for (std::int64_t b=std::int64_t(std::floor(y0/cell))-1;b<=std::int64_t(std::floor(y1/cell))+2;++b) for (std::int64_t a=std::int64_t(std::floor(x0/cell))-1;a<=std::int64_t(std::floor(x1/cell))+2;++a) {
                double own[3]; if (lean) { const auto h=roll(a,b,71); for (int k=0;k<3;++k) own[k]=((h>>(k*10))&1023)/512.-1; } else for (int k=0;k<3;++k) own[k]=MossBed::hash(a,b,std::uint32_t(71+k));
                const double angle=slot==0 ? (own[0]-.5)*.5 : own[0]*6.2831853, c=std::cos(angle), s=std::sin(angle);
                // What of the picture this copy may show: the place of the tile seen from its corner, on level ground, then in the picture.
                double p0=1e300, p1=-1e300, q0=1e300, q1=-1e300;
                for (int k=0;k<4;++k) { const double dx=std::clamp((k&1 ? x1 : x0)-double(a)*cell,-cell,cell), dy=std::clamp((k>>1 ? y1 : y0)-double(b)*cell,-cell,cell), ex=dx/a0, ey=-b0/(a0*c0)*dx+dy/c0, p=c*ex-s*ey, q=s*ex+c*ey; p0=std::min(p0,p); p1=std::max(p1,p); q0=std::min(q0,q); q1=std::max(q1,q); }
                for (const Row& r:found->second) {
                    const double px=r.x-own[1]*side, py=r.y+(own[2]-1)*side;      // the picture lies mirrored, y up: see mcLay()
                    for (double p=px+std::ceil((p0-px)/side)*side;p<=p1;p+=side) for (double q=py+std::ceil((q0-py)/side)*side;q<=q1;q+=side) {
                        const double ex=c*p+s*q, ey=-s*p+c*q, dx=a0*ex, dy=b0*ex+c0*ey, x=double(a)*cell+dx, y=double(b)*cell+dy; if (x<x0 || x>x1 || y<y0 || y>y1) continue;
                        // Of the three copies that meet here this one has to be the one that is seen.
                        { const double u=x/cell, v=y/cell, i=std::floor(u), j=std::floor(v), f=u-i, g=v-j; const bool low=f+g<1; const double w[3]={low ? 1-f-g : f+g-1,low ? f : 1-f,low ? g : 1-g}; const std::int64_t at[3][2]={{low ? 0 : 1,low ? 0 : 1},{low ? 1 : 0,low ? 0 : 1},{low ? 0 : 1,low ? 1 : 0}};
                          const int most=w[0]>=w[1] && w[0]>=w[2] ? 0 : w[1]>=w[2] ? 1 : 2; if (std::int64_t(i)+at[most][0]!=a || std::int64_t(j)+at[most][1]!=b) continue; }
                        double h=0, du=0, dv=0, u=0, v=0; for (int k=0;k<3;++k) { const double z=std::sqrt(std::max((from+h)*(from+h)-x*x-y*y,1.)); double e, g; planet::faceOf(planet::normalize(F.across*x+F.along*y+F.out*z),e,g); u=(e+1)/2*all-t.x; v=(g+1)/2*all-t.y; h=feel(u,v,du,dv); }
                        if (u<0 || u>=1 || v<0 || v>=1) continue;
                        const auto& g=cover[(std::min(int(v*kCells+.5),kCells)+1)*kRow+std::min(int(u*kCells+.5),kCells)+1]; if (g.wet>60 || g.clear>60 || g.lava>40) continue;
                        if (lean) { const double sand=g.sand/255., rock=g.rock/255., left=std::max(0.,1-std::max(g.grass,g.trees)/255.)*(1-g.snow/255.)*(1-g.ice/255.); if ((slot==0 ? sand : slot==2 ? rock : std::max(1-sand-rock,0.))*left<.6) continue; }
                        else { const auto claim=MossBed::claims(g,x,y); if (std::max_element(claim.begin(),claim.end())-claim.begin()!=slot || claim[std::size_t(slot)]<.05) continue; }
                        const Vec dir=t.at(u,v), ground=planet::normalize(dir-planet::normalize(X)*(du/wide)-planet::normalize(Y)*(dv/tall)); const double lean_=dot(ground,dir); if (lean_<.76) continue;      // on steeper sides the pictures stand upright
                        const auto* down=bytes+sizeof high+sizeof cover; const double pressed=down[(std::min(int(v*kCells+.5),kCells)+1)*kRow+std::min(int(u*kCells+.5),kCells)+1]/255.;
                        out.push_back(stone(r,K,g,pressed,dir*(from+h)-middle,ground,planet::normalize(t1*c-t2*s)));
                    }
                }
            }
        }
        std::stable_sort(out.begin(),out.end(),[](const auto& a, const auto& b) { return a.size>b.size; });
        return out;
    }

private:
    std::map<std::string,std::vector<Row>> rows_;

    static std::uint32_t roll(std::int64_t x, std::int64_t y, std::uint32_t k) { std::uint32_t h=(std::uint32_t(x)*0x9E3779B1u)^(std::uint32_t(y)*0x85EBCA77u+(k<<20)+k); h^=h>>15; h*=0x2C1B3C6Du; return h^(h>>13); }
    /// `at`: its place on the ground from the middle of the tile; right: where the x of the picture points.
    static planet::Stone stone(const Row& r, const Kind& K, const planet::Cover& g, double pressed, planet::Vec at, planet::Vec ground, planet::Vec right) {
        using planet::Vec; using planet::dot; planet::Stone o{}; const Vec E=planet::normalize(right-ground*dot(right,ground)), N=planet::cross(ground,E);
        // As the model was turned: tilted round x, then y, then turned round the upright; x of the file is that x, y the upright, z looks down the picture.
        const auto turned=[&](Vec m) { const double a=r.tilt[0], b=r.tilt[1]; m={m.x,m.y*std::cos(a)-m.z*std::sin(a),m.y*std::sin(a)+m.z*std::cos(a)}; m={m.x*std::cos(b)-m.z*std::sin(b),m.y,m.x*std::sin(b)+m.z*std::cos(b)}; m={m.x*std::cos(r.turn)-m.y*std::sin(r.turn),m.x*std::sin(r.turn)+m.y*std::cos(r.turn),m.z}; return E*m.x+N*m.y+ground*m.z; };
        const Vec x=turned({1,0,0}), y=turned({0,0,1}), z=planet::cross(x,y);
        const double own_=std::max(.07,-double(r.lift)), level=own_+(std::max(own_,planet::Scree::tall(r.model)*.74)-own_)*pressed; const Vec p=at-ground*(r.size*level); o.at[0]=float(p.x); o.at[1]=float(p.y); o.at[2]=float(p.z); o.size=r.size; o.deep=std::uint8_t(std::min(255.,std::floor(level*200)));
        double q[4]; const double trace=x.x+y.y+z.z;
        if (trace>0) { const double s=std::sqrt(trace+1)*2; q[3]=s/4; q[0]=(y.z-z.y)/s; q[1]=(z.x-x.z)/s; q[2]=(x.y-y.x)/s; }
        else if (x.x>y.y && x.x>z.z) { const double s=std::sqrt(1+x.x-y.y-z.z)*2; q[3]=(y.z-z.y)/s; q[0]=s/4; q[1]=(y.x+x.y)/s; q[2]=(z.x+x.z)/s; }
        else if (y.y>z.z) { const double s=std::sqrt(1+y.y-x.x-z.z)*2; q[3]=(z.x-x.z)/s; q[0]=(y.x+x.y)/s; q[1]=s/4; q[2]=(z.y+y.z)/s; }
        else { const double s=std::sqrt(1+z.z-x.x-y.y)*2; q[3]=(x.y-y.x)/s; q[0]=(z.x+x.z)/s; q[1]=(z.y+y.z)/s; q[2]=s/4; }
        for (int k=0;k<4;++k) o.turn[k]=std::int16_t(std::lround(std::clamp(q[k],-1.,1.)*32767));
        // The colour the picture has there, as macroGround() lays it on the ground: what its brightness does goes to the stone, so its foot keeps the ground's.
        std::array<double,3> rel; for (std::size_t k=0;k<3;++k) { const double pal=r.place<.5 ? K.low[k]+(K.middle[k]-K.low[k])*r.place*2 : K.middle[k]+(K.high[k]-K.middle[k])*(r.place*2-1); rel[k]=std::clamp(pal*r.tone/std::max(K.mean[k],.004),0.,6.); }
        double l=(rel[0]+rel[1]+rel[2])/3; if (K.even) { const double k=std::min(l,1+.35*(1-std::exp(-std::max(l-1,0.)*2.5)))/std::max(l,.001); for (auto& c:rel) c=(c+(l-c)*.55)*k; l*=k; }
        const double own=std::clamp(l,.76,1.34); for (std::size_t k=0;k<3;++k) { const double c=g.color[k]/255.; o.color[k]=std::uint8_t(std::lround(std::sqrt(std::min(c*c*rel[k]/own,1.))*255)); }
        o.chance[0]=std::uint8_t(std::clamp((own-.72)/.66*256,0.,255.)); o.chance[1]=std::uint8_t(std::clamp((r.flat-.72)/.55*256,0.,255.));
        o.sand=g.sand; o.kind=r.model; o.open=g.open; o.under=0;
        // The level ground round it, over the plane it stands on.
        constexpr double kEight[8]={1,.70710678,0,-.70710678,-1,-.70710678,0,.70710678};
        for (std::size_t k=0;k<8;++k) { const Vec w=x*kEight[k]+z*kEight[(k+6)%8]; o.foot[k]=planet::Stone::footing(-dot(ground,w)/std::max(dot(ground,y),.2)); }
        return o;
    }
};

} // namespace genesis::world
