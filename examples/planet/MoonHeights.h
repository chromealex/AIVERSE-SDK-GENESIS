#pragma once
// Measured heights of the whole Moon for Ground::measure: the laser altimeter LOLA of LRO, 950 m between the points and
// 118 m around the landing places. The files are made by tools/moon/heights.py; docs/moon-heights.md. The same files hold
// Mars by the altimeter MOLA of MGS, 1.9 km between the points and 463 m in chosen country (tools/mars/heights.py); they tell
// the radius themselves. Places that overlap by twice kEdge make one country without a seam; each may have points of its own fineness.
// The list may hold "tones" besides, pieces of the same kind with numbers after those of the heights: how much brighter than
// the colour map a camera saw the ground between its pixels (tools/mars/tones.py), as a logarithm. And "canyons", places whose
// pieces lie in a file of their own beside it, since heights.bin is as large as may be (tools/mars/canyons.py).
//
// No network and no zlib here, as in Heights.h. The page asks wants() what a tile of the ground lacks, fetches those pieces
// of heights.bin (range(), one zlib stream each), unpacks them and hands them to piece(), until wants() is empty.
// A height follows from the direction and the mesh step alone, in doubles, smooth between the measurements.
#include "Ground.h"
#include "Json.h"
#include <cstdint>
#include <memory>
#include <string_view>
#include <unordered_map>

namespace genesis::planet {

class MoonHeights final : public Survey {
public:
    /// How many pieces stay in memory, 128 KB each.
    explicit MoonHeights(std::size_t keep=160) : keep(keep) {}

    bool open(std::string_view json) {
        const Json j(json); tones.reset(); if (!open(j,"")) return false;
        if (j.has("tones.size")) { auto t=std::make_unique<MoonHeights>(keep/2); if (t->open(j,"tones.")) tones=std::move(t); else ready=false; }
        return ready;
    }
    /// First byte and length of a piece in heights.bin.
    std::pair<std::uint32_t,std::uint32_t> range(int piece) const {
        if (tones && piece>=own()) return tones->range(piece-own());
        return {starts[std::size_t(piece)]-(piece<apart ? 0 : before),starts[std::size_t(piece)+1]-starts[std::size_t(piece)]};
    }
    /// Which file it lies in; empty: heights.bin.
    const std::string& file(int piece) const {
        static const std::string first; return tones && piece>=own() ? tones->file(piece-own()) : piece<apart ? first : other;
    }
    int pieces() const { return own()+(tones ? tones->own() : 0); }
    int heights() const { return own(); }           // the pieces before the tones

    /// What the ground needs before fill(tile,n,..) or height() inside the tile. Empty: everything is at hand.
    std::vector<int> wants(const Tile& tile, int n) const {
        auto list=lacks(tile,n); if (tones) for (const int k:tones->lacks(tile,n)) list.push_back(own()+k);
        return list;
    }
    /// A piece out of zlib.
    bool piece(int id, std::span<const std::uint8_t> raw) {
        if (tones && id>=own()) return tones->piece(id-own(),raw);
        const auto n=std::size_t(size)*std::size_t(size); if (!ready || id<0 || id>=own() || raw.size()!=2*n) return false;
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
    bool toned() const override { return tones!=nullptr; }
    double tone(Vec d, double step) const override {
        const double there=std::clamp((9000-step)/5000,0.,1.); Place q;      // a tile of a coarser mesh has the map alone
        return there>0 && tones && tones->at(d,step,q) ? std::exp(q.height*there) : 1;
    }
    bool at(Vec d, double step, Place& o) const override {
        if (spacing(step)<=0) return false;
        const Spot s=spot(d); const Zoom z=zoom(step); Value a, b;
        if (!read(z.a,s,a)) {                        // a camera may ask for any mesh: the nearest there is
            bool found=false; for (int k=0;k<int(levels.size()) && !found;++k) if (k!=z.a) found=read(k,s,a);
            if (!found) return false;
        } else if (z.b!=z.a && read(z.b,s,b)) a.mix(b,z.mix);
        a.finer=std::log(a.finer); const double coarse=a.h;
        if (step<near) for (const int k0:around(s)) {
            const auto p=std::size_t(k0); const Weight w=weight(p,s); if (w.share<=0) continue;
            const double in=std::clamp((near-step)/(near*.6),0.,1.); Value q; if (!place(p,s,q)) continue;
            const double more=q.h-a.h, k=w.share*in;
            a.h+=more*k; a.x+=(q.x-a.x)*k+more*w.x*in; a.y+=(q.y-a.y)*k+more*w.y*in; a.finer+=(std::log(between(places[p]))-a.finer)*k;
        }
        o.height=a.h; o.over=a.h-coarse; o.water=dry; o.spacing=std::exp(a.finer);
        // Degrees to metres; at the pole itself there is no east.
        const double m=radius*kPi/180, c=std::hypot(d.x,d.z);
        if (c>.03) { o.east=a.x/(m*c); o.north=a.y/m; } else o.east=o.north=std::numeric_limits<double>::quiet_NaN();
        return true;
    }

private:
    std::vector<int> lacks(const Tile& tile, int n) const {
        std::vector<int> list; const double step=tile.side(radius)/n; if (!ready || spacing(step)<=0) return list;
        ++clock;
        const auto need=[&](int id) { if (const auto i=all.find(id); i!=all.end()) i->second.used=clock; else if (std::find(list.begin(),list.end(),id)==list.end()) list.push_back(id); };
        for (int j=-1;j<=17;++j) for (int i=-1;i<=17;++i) {
            const Spot s=spot(tile.at(i/16.,j/16.)); const Zoom z=zoom(step);
            for (int k=z.a;k<=z.b;++k) {
                const Level& l=levels[std::size_t(k)]; const double u=column(s,l.width), v=row(s,l.height);
                for (int q=0;q<4;++q) need(id(l,int(std::floor(u))+(q&1 ? 3 : -2),int(std::floor(v))+(q>>1 ? 3 : -2)));
            }
            if (step<near) for (const int p:around(s)) if (weight(std::size_t(p),s).share>0) need(firstPlace+p);
        }
        return list;
    }
    int own() const { return int(starts.size())-1; }
    bool open(const Json& j, const std::string& in) {
        size=int(j.number(in+"size")); unit=j.number(in+"unitM"); fineUnit=j.number(in+"places.unitM"); fine=j.number(in+"places.perDegree"); firstPlace=int(j.number(in+"places.first"));
        radius=j.number(in+"radiusM",1737400); near=j.number(in+"nearM",500);
        levels.clear(); places.clear(); starts.clear(); all.clear();
        for (int k=0;j.has(in+"levels."+std::to_string(k)+".width");++k) {
            const auto p=in+"levels."+std::to_string(k)+".";
            levels.push_back({int(j.number(p+"width")),int(j.number(p+"height")),int(j.number(p+"columns")),int(j.number(p+"rows")),int(j.number(p+"first"))});
        }
        for (int k=0;j.has(in+"places.corners."+std::to_string(2*k+1));++k) places.push_back({j.number(in+"places.corners."+std::to_string(2*k)),j.number(in+"places.corners."+std::to_string(2*k+1)),fine});
        for (int k=0;j.has(in+"at."+std::to_string(k));++k) starts.push_back(std::uint32_t(j.number(in+"at."+std::to_string(k))));
        // Places of another fineness have a list of their own: a viewer older than they are goes by the rest.
        if (j.has(in+"closer.at.0") && !starts.empty()) {
            const double per=j.number(in+"closer.perDegree");
            for (int k=0;j.has(in+"closer.corners."+std::to_string(2*k+1));++k) places.push_back({j.number(in+"closer.corners."+std::to_string(2*k)),j.number(in+"closer.corners."+std::to_string(2*k+1)),per});
            for (int k=1;j.has(in+"closer.at."+std::to_string(k));++k) starts.push_back(std::uint32_t(j.number(in+"closer.at."+std::to_string(k))));
        }
        apart=own(); before=starts.empty() ? 0 : starts.back();
        if (j.has(in+"canyons.at.0") && !starts.empty()) {
            const double per=j.number(in+"canyons.perDegree"); other=j.word(in+"canyons.file");
            for (int k=0;j.has(in+"canyons.corners."+std::to_string(2*k+1));++k) places.push_back({j.number(in+"canyons.corners."+std::to_string(2*k)),j.number(in+"canyons.corners."+std::to_string(2*k+1)),per});
            for (int k=1;j.has(in+"canyons.at."+std::to_string(k));++k) starts.push_back(before+std::uint32_t(j.number(in+"canyons.at."+std::to_string(k))));
        }
        ready=size==256 && unit>0 && fineUnit>0 && fine>0 && !levels.empty() && firstPlace>0 && radius>0 && near>0 && starts.size()==std::size_t(firstPlace)+places.size()+1;
        for (const auto& p:places) ready=ready && p.fine>0;
        for (const auto& l:levels) ready=ready && l.width>=size && l.height*2==l.width && l.columns*size>=l.width && l.rows*size>=l.height && l.first>=0 && l.first+l.columns*l.rows<=firstPlace;
        for (std::size_t k=1;k<starts.size();++k) ready=ready && starts[k]>starts[k-1];
        if (ready) { sort(); wide=2*kPi*radius/levels[0].width; close=wide; for (const auto& p:places) close=std::min(close,between(p)); }
        return ready;
    }
    double radius=1737400, wide=950, close=118;                       // metres; from point to point of the finest whole level and of the places
    double near=500;                                 // mesh step below which the places count
    static constexpr double kEdge=26;                // points over which a place fades out
    struct Level { int width, height, columns, rows, first; };
    struct Piece { std::vector<std::int16_t> v; std::uint64_t used=0; };
    struct Spot { double lat, lon; };                                 // degrees
    struct Zoom { int a, b; double mix; };
    struct Corner { double y, x, fine; };                             // row and column of the first point in the picture of `fine` points a degree
    double between(const Corner& p) const { return 2*kPi*radius/(360*p.fine); }
    struct Weight { double share=0, x=0, y=0; };                      // and its growth a degree eastwards and northwards
    struct Value { double h=0, x=0, y=0, finer=0; void mix(const Value& o, double k) { h+=(o.h-h)*k; x+=(o.x-x)*k; y+=(o.y-y)*k; finer+=(o.finer-finer)*k; } };
    std::unique_ptr<MoonHeights> tones;
    std::size_t keep; bool ready=false; int size=0, firstPlace=0; double unit=2, fineUnit=.5, fine=256;
    std::vector<std::vector<int>> cells;                              // places by whole degrees
    std::vector<Level> levels; std::vector<Corner> places; std::vector<std::uint32_t> starts;
    int apart=0; std::uint32_t before=0; std::string other;               // from this piece on the other file holds them; `starts` counts on over its beginning
    mutable std::unordered_map<int,Piece> all; mutable std::uint64_t clock=1; mutable const Piece* recent=nullptr; mutable int last=-1;

    static Spot spot(Vec d) { return {std::atan2(d.y,std::hypot(d.x,d.z))*180/kPi,longitude(d)}; }
    void sort() {
        cells.assign(180*360,{});
        for (std::size_t k=0;k<places.size();++k) {
            const Corner& c=places[k]; const double fine=c.fine; const int top=std::clamp(int(c.y/fine),0,179), low=std::clamp(int((c.y+size)/fine),0,179), left=int(std::floor(c.x/fine)), right=int(std::floor((c.x+size)/fine));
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
        const double u=column(s,l.width), v=row(s,l.height); const int x0=int(std::floor(u))-1, y0=int(std::floor(v))-1; const Piece* one=nullptr;
        if (x0>=0 && y0>=0 && x0+3<l.width && y0+3<l.height && x0/size==(x0+3)/size && y0/size==(y0+3)/size) { if (!(one=find(id(l,x0,y0)))) return false; }     // mostly all sixteen lie in one piece
        if (!smooth(u,v,[&](int x, int y, double& h) {
            if (one) { h=unit*one->v[std::size_t((y&255)*256+(x&255))]; return true; }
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
        o.x*=places[k].fine; o.y*=-places[k].fine; o.finer=between(places[k]); return true;
    }
    void inside(std::size_t k, const Spot& s, double& u, double& v) const {
        const double fine=places[k].fine, around=360*fine; u=(s.lon+180)*fine-.5-places[k].x; if (u<-around/2) u+=around; if (u>around/2) u-=around; if (u<-8 && u+around<size+8) u+=around;
        v=(90-s.lat)*fine-.5-places[k].y;
    }
    Weight weight(std::size_t k, const Spot& s) const {
        double u, v; inside(k,s,u,v); const double top=size-1; if (u<=1 || v<=1 || u>=top-1 || v>=top-1) return {};
        const auto side=[&](double q, double& slope) {               // 0 at the rim, 1 from kEdge points inwards
            const bool low=q<top/2; const double t=std::clamp(((low ? q : top-q)-1)/kEdge,0.,1.); slope=t<1 ? 6*t*(1-t)/kEdge*(low ? 1 : -1) : 0; return t*t*(3-2*t);
        };
        // A place at the pole reaches the last row: no rim there.
        double su, sv; const double a=side(u,su); double b=side(v,sv);
        return {a*b,su*b*places[k].fine,-a*sv*places[k].fine};
    }
};

} // namespace genesis::planet
