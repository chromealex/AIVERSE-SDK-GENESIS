#pragma once
// Measured heights of the whole Moon for Ground::measure: the laser altimeter LOLA of LRO, 950 m between the points and
// 118 m around the landing places. The files are made by tools/moon/heights.py; docs/moon-heights.md. The same files hold
// Mars by the altimeter MOLA of MGS, 1.9 km between the points and 463 m in chosen country (tools/mars/heights.py); they tell
// the radius themselves. Places that overlap by twice kEdge make one country without a seam.
//
// No network and no zlib here, as in Heights.h. The page asks wants() what a tile of the ground lacks, fetches those pieces
// of heights.bin (range(), one zlib stream each), unpacks them and hands them to piece(), until wants() is empty.
// A height follows from the direction and the mesh step alone, in doubles, smooth between the measurements.
#include "Ground.h"
#include "Json.h"
#include <cstdint>
#include <string_view>
#include <unordered_map>

namespace genesis::planet {

class MoonHeights final : public Survey {
public:
    /// How many pieces stay in memory, 128 KB each.
    explicit MoonHeights(std::size_t keep=160) : keep(keep) {}

    bool open(std::string_view json) {
        const Json j(json);
        size=int(j.number("size")); unit=j.number("unitM"); fineUnit=j.number("places.unitM"); fine=j.number("places.perDegree"); firstPlace=int(j.number("places.first"));
        radius=j.number("radiusM",1737400);
        levels.clear(); places.clear(); starts.clear(); all.clear();
        for (int k=0;j.has("levels."+std::to_string(k)+".width");++k) {
            const auto p="levels."+std::to_string(k)+".";
            levels.push_back({int(j.number(p+"width")),int(j.number(p+"height")),int(j.number(p+"columns")),int(j.number(p+"rows")),int(j.number(p+"first"))});
        }
        for (int k=0;j.has("places.corners."+std::to_string(2*k+1));++k) places.push_back({j.number("places.corners."+std::to_string(2*k)),j.number("places.corners."+std::to_string(2*k+1))});
        for (int k=0;j.has("at."+std::to_string(k));++k) starts.push_back(std::uint32_t(j.number("at."+std::to_string(k))));
        ready=size==256 && unit>0 && fineUnit>0 && fine>0 && !levels.empty() && firstPlace>0 && radius>0 && starts.size()==std::size_t(firstPlace)+places.size()+1;
        for (const auto& l:levels) ready=ready && l.width>=size && l.height*2==l.width && l.columns*size>=l.width && l.rows*size>=l.height && l.first>=0 && l.first+l.columns*l.rows<=firstPlace;
        for (std::size_t k=1;k<starts.size();++k) ready=ready && starts[k]>starts[k-1];
        if (ready) { sort(); wide=2*kPi*radius/levels[0].width; close=places.empty() ? wide : 2*kPi*radius/(360*fine); }
        return ready;
    }
    /// First byte and length of a piece in heights.bin.
    std::pair<std::uint32_t,std::uint32_t> range(int piece) const { return {starts[std::size_t(piece)],starts[std::size_t(piece)+1]-starts[std::size_t(piece)]}; }
    int pieces() const { return int(starts.size())-1; }

    /// What the ground needs before fill(tile,n,..) or height() inside the tile. Empty: everything is at hand.
    std::vector<int> wants(const Tile& tile, int n) const {
        std::vector<int> list; const double step=tile.side(radius)/n; if (!ready || spacing(step)<=0) return list;
        ++clock;
        const auto need=[&](int id) { if (const auto i=all.find(id); i!=all.end()) i->second.used=clock; else if (std::find(list.begin(),list.end(),id)==list.end()) list.push_back(id); };
        for (int j=-1;j<=17;++j) for (int i=-1;i<=17;++i) {
            const Spot s=spot(tile.at(i/16.,j/16.)); const Zoom z=zoom(step);
            for (int k=z.a;k<=z.b;++k) {
                const Level& l=levels[std::size_t(k)]; const double u=column(s,l.width), v=row(s,l.height);
                for (int q=0;q<4;++q) need(id(l,int(std::floor(u))+(q&1 ? 3 : -2),int(std::floor(v))+(q>>1 ? 3 : -2)));
            }
            if (step<kNear) for (const int p:around(s)) if (weight(std::size_t(p),s).share>0) need(firstPlace+p);
        }
        return list;
    }
    /// A piece out of zlib.
    bool piece(int id, std::span<const std::uint8_t> raw) {
        const auto n=std::size_t(size)*std::size_t(size); if (!ready || id<0 || id>=pieces() || raw.size()!=2*n) return false;
        Piece p; p.v.resize(n); p.used=clock; const auto w=std::size_t(size);
        for (std::size_t i=0;i<n;++i) {
            const unsigned zig=unsigned(raw[i])|unsigned(raw[n+i])<<8; const int left=i%w ? p.v[i-1] : 0, up=i>=w ? p.v[i-w] : 0, corner=i%w && i>=w ? p.v[i-w-1] : 0;
            p.v[i]=std::int16_t(int((zig>>1)^(0u-(zig&1u)))+left+up-corner);
        }
        recent=nullptr; all[id]=std::move(p);
        while (all.size()>keep) {                    // the longest unused goes, never one of the tile asked for last
            auto old=all.begin(); for (auto i=all.begin();i!=all.end();++i) if (i->second.used<old->second.used) old=i;
            if (old->second.used>=clock) break;
            all.erase(old);
        }
        return true;
    }

    double spacing(double step) const override { return !ready || step>9000 ? 0 : std::max(step,close); }
    bool at(Vec d, double step, Place& o) const override {
        if (spacing(step)<=0) return false;
        const Spot s=spot(d); const Zoom z=zoom(step); Value a, b;
        if (!read(z.a,s,a)) {                        // a camera may ask for any mesh: the nearest there is
            bool found=false; for (int k=0;k<int(levels.size()) && !found;++k) if (k!=z.a) found=read(k,s,a);
            if (!found) return false;
        } else if (z.b!=z.a && read(z.b,s,b)) a.mix(b,z.mix);
        a.finer=std::log(a.finer);
        if (step<kNear) for (const int k0:around(s)) {
            const auto p=std::size_t(k0); const Weight w=weight(p,s); if (w.share<=0) continue;
            const double in=std::clamp((kNear-step)/(kNear*.6),0.,1.); Value q; if (!place(p,s,q)) continue;
            const double more=q.h-a.h, k=w.share*in;
            a.h+=more*k; a.x+=(q.x-a.x)*k+more*w.x*in; a.y+=(q.y-a.y)*k+more*w.y*in; a.finer+=(std::log(close)-a.finer)*k;
        }
        o.height=a.h; o.water=dry; o.spacing=std::exp(a.finer);
        // Degrees to metres; at the pole itself there is no east.
        const double m=radius*kPi/180, c=std::hypot(d.x,d.z);
        if (c>.03) { o.east=a.x/(m*c); o.north=a.y/m; } else o.east=o.north=std::numeric_limits<double>::quiet_NaN();
        return true;
    }

private:
    double radius=1737400, wide=950, close=118;                       // metres; from point to point of the finest whole level and of the places
    static constexpr double kNear=500, kEdge=26;     // mesh step below which the places count; points over which a place fades out
    struct Level { int width, height, columns, rows, first; };
    struct Piece { std::vector<std::int16_t> v; std::uint64_t used=0; };
    struct Spot { double lat, lon; };                                 // degrees
    struct Zoom { int a, b; double mix; };
    struct Corner { double y, x; };                                   // row and column of the first point in the picture of `fine` points a degree
    struct Weight { double share=0, x=0, y=0; };                      // and its growth a degree eastwards and northwards
    struct Value { double h=0, x=0, y=0, finer=0; void mix(const Value& o, double k) { h+=(o.h-h)*k; x+=(o.x-x)*k; y+=(o.y-y)*k; finer+=(o.finer-finer)*k; } };
    std::size_t keep; bool ready=false; int size=0, firstPlace=0; double unit=2, fineUnit=.5, fine=256;
    std::vector<std::vector<int>> cells;                              // places by whole degrees
    std::vector<Level> levels; std::vector<Corner> places; std::vector<std::uint32_t> starts;
    mutable std::unordered_map<int,Piece> all; mutable std::uint64_t clock=1; mutable const Piece* recent=nullptr; mutable int last=-1;

    static Spot spot(Vec d) { return {std::atan2(d.y,std::hypot(d.x,d.z))*180/kPi,longitude(d)}; }
    void sort() {
        cells.assign(180*360,{});
        for (std::size_t k=0;k<places.size();++k) {
            const Corner& c=places[k]; const int top=std::clamp(int(c.y/fine),0,179), low=std::clamp(int((c.y+size)/fine),0,179), left=int(std::floor(c.x/fine)), right=int(std::floor((c.x+size)/fine));
            for (int y=top;y<=low;++y) for (int x=left;x<=right;++x) cells[std::size_t(y*360+(x%360+360)%360)].push_back(int(k));
        }
    }
    const std::vector<int>& around(const Spot& s) const { return cells[std::size_t(std::clamp(int(90-s.lat),0,179)*360+std::clamp(int(s.lon+180),0,359))]; }
    static double column(const Spot& s, int width) { return (s.lon+180)/360*width-.5; }
    static double row(const Spot& s, int height) { return (90-s.lat)/180*height-.5; }
    /// The level whose points are as far apart as the mesh, fading into the next.
    Zoom zoom(double step) const {
        const double want=std::clamp(std::log2(step/wide)+.6,0.,double(levels.size()-1)), whole=std::floor(want); const int a=int(whole), b=std::min(a+1,int(levels.size())-1);
        return {a,want>whole ? b : a,want-whole};
    }
    int id(const Level& l, int x, int y) const {
        if (y<0) { y=-1-y; x+=l.width/2; } else if (y>=l.height) { y=2*l.height-1-y; x+=l.width/2; }      // over the pole
        x=((x%l.width)+l.width)%l.width; return l.first+y/size*l.columns+x/size;
    }
    const Piece* find(int id) const {
        if (recent && last==id) return recent;
        const auto i=all.find(id); if (i==all.end()) return nullptr;
        i->second.used=clock; last=id; return recent=&i->second;
    }
    /// Cubic through the points, with its slope.
    static void cubic(double t, double* w, double* s) {
        const double a=t*t, b=a*t;
        w[0]=.5*(-t+2*a-b); w[1]=.5*(2-5*a+3*b); w[2]=.5*(t+4*a-3*b); w[3]=.5*(-a+b);
        s[0]=.5*(-1+4*t-3*a); s[1]=.5*(-10*t+9*a); s[2]=.5*(1+8*t-9*a); s[3]=.5*(-2*t+3*a);
    }
    template<class Get> static bool smooth(double u, double v, const Get& get, Value& o) {
        const double x=std::floor(u), y=std::floor(v); double wx[4], sx[4], wy[4], sy[4]; cubic(u-x,wx,sx); cubic(v-y,wy,sy); o={};
        for (int j=0;j<4;++j) for (int i=0;i<4;++i) { double h; if (!get(int(x)+i-1,int(y)+j-1,h)) return false; o.h+=h*wx[i]*wy[j]; o.x+=h*sx[i]*wy[j]; o.y+=h*wx[i]*sy[j]; }
        return true;
    }
    bool read(int k, const Spot& s, Value& o) const {
        const Level& l=levels[std::size_t(k)];
        if (!smooth(column(s,l.width),row(s,l.height),[&](int x, int y, double& h) {
            const Piece* p=find(id(l,x,y)); if (!p) return false;
            if (y<0) { y=-1-y; x+=l.width/2; } else if (y>=l.height) { y=2*l.height-1-y; x+=l.width/2; }
            x=((x%l.width)+l.width)%l.width; h=unit*p->v[std::size_t(y%size*size+x%size)]; return true;
        },o)) return false;
        const double per=l.width/360.; o.x*=per; o.y*=-per; o.finer=2*kPi*radius/l.width; return true;
    }
    bool place(std::size_t k, const Spot& s, Value& o) const {
        const Piece* p=find(firstPlace+int(k)); if (!p) return false;
        double u, v; inside(k,s,u,v);
        if (!smooth(u,v,[&](int x, int y, double& h) { x=std::clamp(x,0,size-1); y=std::clamp(y,0,size-1); h=fineUnit*p->v[std::size_t(y*size+x)]; return true; },o)) return false;
        o.x*=fine; o.y*=-fine; o.finer=close; return true;
    }
    void inside(std::size_t k, const Spot& s, double& u, double& v) const {
        const double around=360*fine; u=(s.lon+180)*fine-.5-places[k].x; if (u<-around/2) u+=around; if (u>around/2) u-=around; if (u<-8 && u+around<size+8) u+=around;
        v=(90-s.lat)*fine-.5-places[k].y;
    }
    Weight weight(std::size_t k, const Spot& s) const {
        double u, v; inside(k,s,u,v); const double top=size-1; if (u<=1 || v<=1 || u>=top-1 || v>=top-1) return {};
        const auto side=[&](double q, double& slope) {               // 0 at the rim, 1 from kEdge points inwards
            const bool low=q<top/2; const double t=std::clamp(((low ? q : top-q)-1)/kEdge,0.,1.); slope=t<1 ? 6*t*(1-t)/kEdge*(low ? 1 : -1) : 0; return t*t*(3-2*t);
        };
        // A place at the pole reaches the last row: no rim there.
        double su, sv; const double a=side(u,su); double b=side(v,sv);
        return {a*b,su*b*fine,-a*sv*fine};
    }
};

} // namespace genesis::planet
