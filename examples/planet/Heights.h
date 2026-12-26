#pragma once
// Measured heights of the whole Earth for Ground::measure: land, sea floor, ice. The same data and the same rules as in the
// first viewer (examples/atlas/heights.js), where the faults of the data are told at length; docs/globe.md, "Высоты Земли".
//
// No network and no zlib here. The page asks wants() what a tile of the ground lacks, downloads and unpacks it and hands it
// over, until wants() is empty; only then may the tile be filled. All files are one of
//   terrarium/z/x/y   the open Terrain Tiles; their source names are in the header x-amz-meta-x-imagery-sources
//   ice/n_1_2         examples/atlas/heights/ice, the surface of the polar ice
//   shore/z/x/y       a tile of the theme `base` of Overture Maps, unzipped: the line of the sea (Shore.h)
// A height is worked out from the direction and the mesh step alone, in doubles, smooth between the measurements.
#include "Murk.h"
#include "Gorges.h"
#include "places/Relief.h"
#include "Ground.h"
#include "Json.h"
#include "Shore.h"
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <unordered_map>

namespace genesis::planet {

class Heights final : public Survey {
public:
    /// How many downloaded tiles stay in memory, a quarter to half a megabyte each; those of one ground tile are at most 30 or so.
    explicit Heights(std::size_t keep=160) : keep(keep) {}

    /// heights.json; dry.bin without its first four bytes: the names of the blocks and, out of zlib, the blocks; geoid.bin out of zlib.
    bool open(std::string_view json,std::span<const std::uint8_t> names,std::span<const std::uint8_t> blocks,std::span<const std::uint8_t> geoid) {
        const Json j(json);
        sheetStep=j.number("ice.step"); sheetSize=int(j.number("ice.size"));
        if (sheetStep<=0 || sheetSize<2 || sheetSize>4096 || blocks.size()!=names.size()/2*65536 || geoid.size()!=360*41*2) return false;
        recent=nullptr; shores.clear(); masks.clear(); ponds.clear(); marks.clear(); sheets.clear(); all.clear(); levels.clear();
        for (int i=0;j.has("ice.chunks."+std::to_string(i));++i) { int k=0; if (sheetOf(j.word("ice.chunks."+std::to_string(i)),k)) sheets[k]; }
        for (int i=0;j.has("levels."+std::to_string(i));++i) levels.push_back(j.number("levels."+std::to_string(i),dry));
        for (int i=0;j.has("points."+std::to_string(i)+".5");++i) {
            const auto p="points."+std::to_string(i)+".";
            marks.push_back({direction(j.number(p+"1"),j.number(p+"2")),j.number(p+"4"),j.number(p+"5")});
        }
        for (std::size_t i=0;i*2+1<names.size();++i) masks[names[i*2]*256+names[i*2+1]].assign(blocks.begin()+std::ptrdiff_t(i*65536),blocks.begin()+std::ptrdiff_t(i*65536+65536));
        undulation=differences(geoid,360,41);
        ready=levels.size()>=2;
        return ready;
    }
    /// How thick the sea stands with silt, Murk.h. False: the file does not open.
    bool murk(std::span<const std::uint8_t> file) { return murk_.open(file); }
    /// The silt of the sea at a place, degrees, 0..1; 0 without the file.
    double murk(double lat, double lon) const { return murk_.empty() ? 0 : murk_.at(lat,lon); }
    /// Its colour and what is in it, there and in lakes and rivers.
    WaterLook water(double lat, double lon) const { return murk_.look(lat,lon); }
    bool waters() const { return !murk_.empty(); }
    /// lakes.bin without its first four bytes: the names of the blocks and, out of zlib, the blocks (tools/globe/earth_lakes.py). After open().
    bool lakes(std::span<const std::uint8_t> names,std::span<const std::uint8_t> blocks) {
        ponds.clear(); std::size_t at=0;
        for (std::size_t i=0;i*2+1<names.size();++i) {
            if (at+15*4+256>blocks.size()) { ponds.clear(); return false; }
            Pond p; std::memcpy(p.level.data(),&blocks[at],15*4); at+=15*4; const std::size_t counts=at; at+=256;
            std::uint32_t all=0; for (std::size_t j=0;j<256;++j) { p.row[j]=all; all+=blocks[counts+j]; } p.row[256]=all;
            if (at+all*2>blocks.size()) { ponds.clear(); return false; }
            p.runs.assign(blocks.begin()+std::ptrdiff_t(at),blocks.begin()+std::ptrdiff_t(at+all*2)); at+=all*2;
            ponds[names[i*2]*256+names[i*2+1]]=std::move(p);
        }
        all.clear(); recent=nullptr;                     // tiles worked out before knew of no lakes
        return at==blocks.size();
    }
    /// Whether a lake covers a place whose ground stands at `height`, and the level of its water. open: it seldom freezes.
    bool lake(Vec d,double height,double& level,bool* open=nullptr) const {
        const Spot s=spot(d); if (std::fabs(s.lat)>kEdge) return false;
        const Water w=pondAt(s.x,s.y); level=w.level;
        if (!w.any) if (const int code=codeAt(s.x,s.y); code>1 && code<int(levels.size())) { level=levels[std::size_t(code)]; if (open) *open=true; return height<level; }      // the Caspian, which no list of lakes has
        if (open) *open=w.open;
        return w.any && height<w.level+(w.inner ? 8 : 0);
    }
    /// The edge of such land: a cell beside it, whose low places are the slope of the same basin and not a sea.
    bool rim(Vec d) const {
        const Spot s=spot(d); if (!ready || s.lat<-60) return false;
        for (int j=-1;j<=1;++j) for (int i=-1;i<=1;++i) { const int code=codeAt(s.x+i/65536.,s.y+j/65536.); if (code==1) return true; }
        return false;
    }
    /// The relief of the globe for the Arctic beyond the tiles, 84 degrees and up. Must outlive the heights.
    void around(const Fields& map) { polar=&map; }
    /// How much of the land is built over, 0..1, as Ground::level() has it: there the ground is as smooth as the survey is coarse. The fine tiles are that
    /// survey cut into small pixels, with every seam between two of them as a flight of steps; people live on graded ground.
    void level(std::function<double(Vec)> built) { built_=std::move(built); }
    /// How far the ground of a place gave way to the town, by the built share.
    static double town(double built) { return smooth(.008,.07,built); }

    /// Drafts are made from few wide tiles, one zoom for several levels of the ground: wants() and at() alike, until it is switched off.
    void draft(bool on) { drafts=on; }
    bool draft() const { return drafts; }
    bool sketch(bool on) const override { return std::exchange(drafts,on); }
    /// The zooms up to this one come packed, next to nothing each: drafts keep to them and take each level's own. 0: none do.
    void packed(int zoom) { light=zoom; }
    /// Whether a draft with this mesh step differs from the tile in full.
    bool drafty(double step) const { return ready && spacing(step)>0 && std::log2(2*kPi*6378137/256/step)-.7>=light; }

    /// What the ground needs before fill(tile,n,..) or height() inside the tile. Empty: everything is at hand.
    std::vector<std::string> wants(const Tile& tile,int n) const {
        std::vector<Vec> places;
        for (int j=0;j<=16;++j) for (int i=0;i<=16;++i) places.push_back(tile.at(i/16.,j/16.));
        const double step=tile.side(kRadius)/n; std::vector<Vec> towns; if (built_ && !drafts && step<90) for (int j=0;j<=24;++j) for (int i=0;i<=24;++i) towns.push_back(tile.at(i/24.,j/24.));
        return wants(places,step,towns);
    }
    /// The same for at() at single places with a mesh of `step` metres.
    std::vector<std::string> wants(std::span<const Vec> places,double step) const { return wants(places,step,places); }
    /// towns: where to look for something built.
    std::vector<std::string> wants(std::span<const Vec> places,double step,std::span<const Vec> towns) const {
        std::vector<std::string> list;
        if (!ready || spacing(step)<=0) return list;
        ++clock;
        std::vector<std::uint64_t> need;
        for (const Vec& place : places) {
            const Spot s=spot(place);
            const Zoom z=zoom(s,step);
            if (s.lat<-kEdge || s.lat>kEdge) { double h, share; ice(s.lat,s.lon,h,share,&list); continue; }
            const double most=known(s); const bool deep=z.b>=kTold && !drafts, strip=deep && most!=std::floor(most);      // between two sources the samples may step over a zoom
            const auto ask=[&](int zoom) {
                const double size=std::ldexp(256.,zoom);
                for (int k=0;k<4;++k) need.push_back(key(zoom,int(std::floor((s.x*size+(k&1 ? kSeam+3 : -kSeam-3))/256)),int(std::floor((s.y*size+(k>>1 ? kSeam+3 : -kSeam-3))/256))));
            };
            for (int zoom=z.a-strip;zoom<=std::min(z.b+strip,kFinest);++zoom) ask(zoom);
            if (deep) ask(kTold);
        }
        // Only where something is built: the samples stand closer than the pixels of that map.
        if (built_ && !drafts && step<90) for (const Vec& d : towns) { if (town(built_(normalize(d)))<=0) continue; const Spot s=spot(d); if (s.lat<=-60) continue; const double size=std::ldexp(256.,kTown); for (int k=0;k<4;++k) need.push_back(key(kTown,int(std::floor((s.x*size+(k&1 ? kSeam+3 : -kSeam-3))/256)),int(std::floor((s.y*size+(k>>1 ? kSeam+3 : -kSeam-3))/256)))); }
        std::sort(need.begin(),need.end());
        need.erase(std::unique(need.begin(),need.end()),need.end());
        for (const auto k : need) {
            const auto i=all.find(k);
            if (i==all.end()) list.push_back(name(k));
            lacks(k,i==all.end() ? nullptr : &i->second,list);
        }
        std::sort(list.begin(),list.end());
        list.erase(std::unique(list.begin(),list.end()),list.end());
        return list;
    }
    /// A tile as the PNG has it, 256 x 256 pixels of three or four bytes, not through a canvas: it may round colours.
    bool terrain(int z,int x,int y,std::span<const std::uint8_t> pixels,std::string_view sources) {
        const std::size_t ch=pixels.size()/65536;
        if ((ch!=3 && ch!=4) || pixels.size()!=ch*65536 || z<0 || z>kFinest || x<0 || y<0 || x>>z || y>>z) return false;
        Piece p;
        p.raw.resize(65536);
        for (std::size_t i=0;i<65536;++i) p.raw[i]=float(pixels[i*ch]*256+pixels[i*ch+1]+pixels[i*ch+2]/256.-32768);
        if (z>9) mend(p.raw,2*kPi*6378137*std::cos(latitudeOf((y+.5)/std::ldexp(1.,z))*kPi/180)/std::ldexp(256.,z));
        const bool named=!sources.empty(); if (named) p.step=1e9;
        while (!sources.empty()) {
            const auto end=std::min(sources.find(','),sources.size());
            auto s=sources.substr(0,end);
            sources.remove_prefix(std::min(end+1,sources.size()));
            while (!s.empty() && s.front()==' ') s.remove_prefix(1);
            p.step=std::min(p.step,stepOf(s));
            p.rock|=s.starts_with("etopo1"); p.arctic|=s.starts_with("pgdc"); p.shore|=s.starts_with("ned_topobathy") || s.starts_with("uk_lidar");
            p.mixed|=!s.starts_with("pgdc") && !s.starts_with("gmted") && !s.starts_with("etopo");
        }
        if (z==kTold && named) p.most=std::clamp(int(std::ceil(std::log2(2*kPi*6378137*std::cos(latitudeOf((y+.5)/std::ldexp(1.,z))*kPi/180)/256/p.step)-.35)),kTold,kFinest);
        p.used=clock; recent=nullptr; ++come;
        all[key(z,x,y)]=std::move(p);
        while (all.size()>keep) {                    // the longest unused goes, never one of the tile asked for last
            auto old=all.begin();
            for (auto i=all.begin();i!=all.end();++i) if (i->second.used<old->second.used) old=i;
            if (old->second.used>=clock) break;
            all.erase(old);
        }
        return true;
    }
    /// A piece of the ice by its name in wants() without "ice/", out of zlib.
    bool sheet(std::string_view name,std::span<const std::uint8_t> raw) {
        int k=0;
        if (!sheetOf(name,k) || raw.size()!=std::size_t(sheetSize)*std::size_t(sheetSize)*2) return false;
        const auto i=sheets.find(k);
        if (i==sheets.end()) return false;
        i->second=differences(raw,sheetSize,sheetSize);
        return true;
    }

    /// The map tile shore/z/x/y; no bytes where the map has none.
    bool shore(int z,int x,int y,std::span<const std::uint8_t> tile) {
        if (z!=Shore::kZoom || x<0 || y<0 || x>>z || y>>z) return false;
        while (shores.size()>=24) {
            auto old=shores.begin(); for (auto i=shores.begin();i!=shores.end();++i) if (i->second.used<old->second.used) old=i;
            if (old->second.used>=clock) break;
            shores.erase(old);
        }
        const auto k=key(z,x,y); shores.insert_or_assign(k,Coast{Shore(tile),clock,!tile.empty()});
        // Somebody may have asked for a height between the piece and its line of the sea: that height would stay in this worker alone.
        recent=nullptr; ++come;
        return true;
    }

    std::uint64_t guesses() const override { return guessed; }
    std::uint64_t arrivals() const override { return come; }
    /// Dry land below the level of the sea, behind a mountain or a dam: Death Valley, the shores of the Dead Sea, polders.
    bool sunken(Vec d) const { const Spot s=spot(d); if (!ready || s.lat<-60) return false; if (const Water w=pondAt(s.x,s.y); w.any && w.level<-1) return true; const int code=codeAt(s.x,s.y); return code<int(levels.size()) && levels[std::size_t(code)]<=dry; }
    /// The even ground of one zoom under the roads (Graded.h), the same for every mesh; false: its pieces are not here (wideWants()), or it is a place made by hand.
    bool wide(Vec d,double& h) const { const Spot s=spot(d); double finer=0, made=0; Slope slope{}; return ready && std::fabs(s.lat)<84 && look(kTown,s,h,finer,slope,true) && !town::places::relief(s.lat,s.lon,10,made); }
    /// Adds what wide() needs round a direction to a list.
    void wideWants(Vec d,std::vector<std::string>& list) const {
        const Spot s=spot(d); const double size=std::ldexp(256.,kTown);
        for (int k=0;k<4;++k) { const auto at=key(kTown,int(std::floor((s.x*size+(k&1 ? kSeam+3 : -kSeam-3))/256)),int(std::floor((s.y*size+(k>>1 ? kSeam+3 : -kSeam-3))/256))); const auto i=all.find(at);
            if (i==all.end()) list.push_back(name(at)); lacks(at,i==all.end() ? nullptr : &i->second,list); }
    }
    double spacing(double step) const override { return !ready || step>12000 ? 0 : std::max(step,3.); }
    bool at(Vec d,double step,Place& o) const override {
        if (spacing(step)<=0) return false;
        const Spot s=spot(d);
        const int code=s.lat<-60 ? 0 : codeAt(s.x,s.y);
        o.water=code<int(levels.size()) ? levels[std::size_t(code)] : 0;
        if (!ponds.empty() && std::fabs(s.lat)<kEdge) if (const Water w=pondAt(s.x,s.y); w.any) o.water=w.level;
        o.east=o.north=std::numeric_limits<double>::quiet_NaN();
        double finer=0;
        if (s.lat>kEdge) {
            if (!polar || !coarse(s,o.height)) return false;
            finer=2*kPi*kRadius/polar->width;
        } else if (s.lat<-kEdge) {
            double share=0;
            if (!ice(s.lat,s.lon,o.height,share,nullptr)) { ++guessed; return false; }
            finer=kSheet;
        } else {
            const Zoom z=zoom(s,step);
            double other=0, wide=0;
            Slope one{}, two{};
            if (look(z.a,s,o.height,finer,one) && (z.a==z.b || look(z.b,s,other,wide,two))) {
                eased(z.a,s,o.height,one); if (z.b!=z.a) eased(z.b,s,other,two);
                if (z.b!=z.a) { o.height+=(other-o.height)*z.mix; finer+=(wide-finer)*z.mix; one.east+=(two.east-one.east)*z.mix; one.north+=(two.north-one.north)*z.mix; }
                if (s.lat<=84) { o.east=one.east; o.north=one.north; }
                // Where the sea was measured from above that is known better than by the names on a map: a creek may be clear, and a channel of the open sea thick.
                if (o.height<2) { o.mud=silt(z.a,s); if (!murk_.empty()) o.mud=std::max(o.mud*.6,murk_.at(s.lat,s.lon)); }
                if (built_ && !drafts && step<90) if (double w=town(built_(d))*smooth(.2,2,o.height)*std::clamp((90-step)/45,0.,1.); w>0) {
                    Slope flat{}; double h=0, coarse=0; if (look(kTown,s,h,coarse,flat,true)) { w*=smooth(1,3,h); o.height+=(h-o.height)*w; o.east+=(flat.east-o.east)*w; o.north+=(flat.north-o.north)*w; }
                }
            } else {                                 // not what this mesh needs, but a camera may ask for any: the nearest there is
                bool found=false; ++guessed;
                for (int k=1;k<6 && !found;++k) found=(z.b>=k && look(z.b-k,s,o.height,finer,one)) || (z.b+k<=kFinest && look(z.b+k,s,o.height,finer,one));
                if (!found) return false;
            }
            finer=std::exp(finer);
            if (s.lat>84 && polar && coarse(s,other)) o.height+=(other-o.height)*std::min((s.lat-84)/(kEdge-84),1.);
        }
        // What the grid cut off a summit comes back once the mesh is fine enough to show it.
        for (const Mark& m : marks) {
            const Vec a=d-m.at;
            if (std::fabs(a.y)>.002) continue;       // twelve kilometres at most
            const double r=dot(a,a)*kRadius*kRadius, q=1-r/(m.reach*m.reach);
            if (q<=0) continue;
            const double add=m.add*std::clamp(m.reach/step/1.5-.4,0.,1.)*q;
            o.height+=add*q;
            const Vec e=normalize({d.z+1e-9,0,-d.x}), down=a*(-4*add*kRadius/(m.reach*m.reach));
            o.east+=dot(down,e); o.north+=dot(down,cross(d,e));
        }
        ladoga(s,o.height);
        carve(d,step,o.height,o.east,o.north);
        const double deep=o.water>dry ? smooth(0,40,o.water-o.height) : 0;      // the floor of the sea was measured far more coarsely
        o.spacing=finer+(std::max(finer,kSea)-finer)*deep;
        if (town::places::relief(s.lat,s.lon,step,o.height)) { o.east=o.north=std::numeric_limits<double>::quiet_NaN(); o.spacing=std::min(o.spacing,1.); }      // a place made by hand
        return true;
    }

private:
    static constexpr double kRadius=6371000, kEdge=85.05, kSea=1850, kSheet=2000;
    static constexpr int kFinest=15, kTown=12, kTold=12, kWalls=13, kSeam=16;       // pixels on both sides of a border over which the spacing of one tile turns into the other's
    static constexpr int kNone=-32768;
    struct Spot { double lat, lon, x, y, narrow; };  // degrees; the place on the square map of the tiles, 0..1; cosine of the latitude
    /// Lake Ladoga stands five metres over the sea and was measured as its surface, so it would be land: brown and flat once its ice is gone.
    /// Here it gets its bed, shallow in the south and deep in the north, and the water of the sea stands in it.
    static void ladoga(const Spot& s,double& height) {
        const double in=smooth(59.88,59.95,s.lat)*smooth(61.85,61.75,s.lat)*smooth(29.75,29.95,s.lon)*smooth(33.1,32.95,s.lon)*smooth(30.75,30.95,s.lon+std::max(s.lat-60.4,0.)*1.5);
        if (in>0 && height<6.5) height-=in*smooth(6.5,5.2,height)*(18+90*smooth(60.3,61.3,s.lat));
    }
    struct Slope { double east, north; };            // metres a metre
    struct Zoom { int a, b; double mix; };
    struct Mark { Vec at; double add, reach; };
    struct Piece {
        std::vector<float> raw, height;              // as downloaded; as it should be, empty until asked for
        std::vector<std::uint8_t> mud;               // how thick the water of rivers and creeks is with silt, 0..255; empty: no such water
        double step=30;
        bool rock=false, arctic=false, mixed=false, shore=false;   // coarse sea floor, ArcticDEM, others beside it, a floor measured finely
        bool rough=false;                            // worked out before the line of its shore had come: to be done again
        std::array<std::uint32_t,32> steep{};        // squares of eight pixels, a bit each, where the ground falls steeply
        int most=kFinest;                            // of zoom kTold: the finest zoom that shows more
        std::uint64_t used=0;
    };
    struct Coast { Shore line; std::uint64_t used=0; bool known=false; };
    mutable std::unordered_map<std::uint64_t,Coast> shores;
    std::size_t keep;
    std::function<double(Vec)> built_;
    Murk murk_;
    bool ready=false; mutable bool drafts=false; int light=0;
    double sheetStep=0;
    int sheetSize=0;
    const Fields* polar=nullptr;
    std::vector<double> levels;                      // of water by the code of the mask: 0 the sea, 1 dry land below it, then lakes
    std::vector<Mark> marks;
    std::unordered_map<int,std::vector<std::uint8_t>> masks;
    std::vector<std::int16_t> undulation;            // of the geoid over the ellipsoid, decimetres, 90 to 50 N
    std::map<int,std::vector<std::int16_t>> sheets;  // empty: exists, not downloaded
    mutable std::unordered_map<std::uint64_t,Piece> all;
    mutable std::uint64_t clock=1, last=0, guessed=0;
    std::uint64_t come=0;
    mutable const Piece* recent=nullptr;

    static double smooth(double a,double b,double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    static std::uint64_t key(int z,int x,int y) {
        const int m=1<<z;
        return std::uint64_t(z)<<40|std::uint64_t(std::clamp(y,0,m-1))<<20|std::uint64_t(((x%m)+m)%m);
    }
    static int zOf(std::uint64_t k) { return int(k>>40); }
    static int yOf(std::uint64_t k) { return int(k>>20&0xfffff); }
    static int xOf(std::uint64_t k) { return int(k&0xfffff); }
    static std::string name(std::uint64_t k) { return "terrarium/"+std::to_string(zOf(k))+"/"+std::to_string(xOf(k))+"/"+std::to_string(yOf(k)); }
    static int sheetKey(bool south,int x,int y) { return (south ? 1<<20 : 0)|(x+512)<<10|(y+512); }
    static std::string sheetName(int k) { return std::string(k>>20 ? "s_" : "n_")+std::to_string((k>>10&1023)-512)+"_"+std::to_string((k&1023)-512); }
    static bool sheetOf(std::string_view s,int& k) {
        const auto cut=s.size()>2 ? s.find('_',2) : std::string_view::npos;
        if (cut==std::string_view::npos) return false;
        const int x=std::atoi(std::string(s.substr(2,cut-2)).c_str()), y=std::atoi(std::string(s.substr(cut+1)).c_str());
        if (x<-512 || x>511 || y<-512 || y>511) return false;
        k=sheetKey(s[0]=='s',x,y);
        return true;
    }
    static double stepOf(std::string_view s) {       // metres between the measurements of a source
        static constexpr struct { std::string_view head; double step; } known[]={{"ned19",3},{"ned13",10},{"ned_topobathy",3},{"uk_lidar",2},
            {"pgdc_5m",5},{"arcticdem",5},{"au_",5},{"austria",10},{"kartverket",10},{"norway",10},{"nzlinz",10},{"at_",10},{"nrcan",20},{"cdem",20},
            {"srtm",30},{"ned",30},{"eudem",30},{"mx_lidar",5},{"mx_",30},{"inegi",30}};
        for (const auto& q : known) if (s.starts_with(q.head)) return q.step;
        if (s.find("mea075")!=s.npos) return 225;
        return s.starts_with("gmted") ? 900 : s.starts_with("etopo1") ? kSea : 30;
    }
    static std::vector<std::int16_t> differences(std::span<const std::uint8_t> raw,int w,int h) {
        const auto n=std::size_t(w)*std::size_t(h);
        std::vector<std::int16_t> o(n);
        std::uint16_t last=0;
        for (std::size_t i=0;i<n;++i) {
            if (i%std::size_t(w)==0) last=0;
            const unsigned zig=unsigned(raw[i])|unsigned(raw[n+i])<<8;
            last=std::uint16_t(last+std::uint16_t((zig>>1)^(0u-(zig&1u))));
            o[i]=std::int16_t(last);
        }
        return o;
    }
    static Spot spot(Vec d) {
        Spot s;
        s.narrow=std::hypot(d.x,d.z);
        s.lat=std::atan2(d.y,s.narrow)*180/kPi; s.lon=longitude(d);
        const double q=std::clamp(d.y,-.99627,.99627);                    // 85.05 degrees
        s.x=s.lon/360+.5; s.y=.5-std::log((1+q)/(1-q))/(4*kPi);
        return s;
    }
    // The finest zoom with anything measured in it. Finer tiles are the same measurements drawn larger, and most of the land has
    // one every 30 m. All sources of a place stand in its tile of zoom kTold. Where they change it goes over a strip along the
    // border, as the spacing does in look().
    double known(const Spot& s) const {
        const double cx=std::ldexp(s.x,kTold), cy=std::ldexp(s.y,kTold), ex=cx-std::floor(cx)-.5, ey=cy-std::floor(cy)-.5, strip=double(kSeam)/256;
        const double tx=smooth(.5-strip,.5+strip,std::fabs(ex)), ty=smooth(.5-strip,.5+strip,std::fabs(ey));
        const int hx=int(std::floor(cx)), hy=int(std::floor(cy)), nx=hx+(ex<0 ? -1 : 1), ny=hy+(ey<0 ? -1 : 1);
        double sum=0, w=0;
        int first=-1;                                // the difference to it: exact where all are the same
        for (int k=0;k<4;++k) {
            const double q=(k&1 ? tx : 1-tx)*(k>>1 ? ty : 1-ty);
            if (q<=0) continue;
            if (const auto p=all.find(key(kTold,k&1 ? nx : hx,k>>1 ? ny : hy)); p!=all.end()) { if (first<0) first=p->second.most; sum+=q*(p->second.most-first); w+=q; }
        }
        return w>0 ? first+sum/w : kTold;                  // wants() asks for that tile first
    }
    // The zoom whose pixels are as far apart as the mesh: it follows the latitude, so one zoom fades into the next.
    Zoom zoom(const Spot& s,double step) const {
        double want=std::log2(2*kPi*6378137*std::max(s.narrow,.05)/256/step)-.7;
        if (want>kTold && !drafts) want=std::min(want,known(s)-1e-9);
        const double whole=std::floor(want);
        const int most=s.lat<-60 ? 8 : kFinest, a=int(std::clamp(whole,0.,double(most))), b=int(std::clamp(whole+1,0.,double(most)));
        if (drafts && light) { if (b<=light) return (want-whole)/.15>=1 ? Zoom{b,b,1} : Zoom{a,b,std::min((want-whole)/.15,1.)}; return {light,light,1}; }
        if (drafts) { const int q=b>=12 ? 12 : b>=10 ? 10 : b>=8 ? 8 : b>=6 ? 6 : std::min(b,3); return {q,q,1}; }
        const double mix=std::min((want-whole)/.15,1.);
        return mix>=1 ? Zoom{b,b,1} : Zoom{a,b,mix};
    }
    struct Pond { std::array<float,15> level{}; std::array<std::uint32_t,257> row{}; std::vector<std::uint8_t> runs; };
    struct Water { bool any=false, inner=false, bed=false, open=false; double level=0; };      // inner: well inside the outline; bed: the heights there are not those of the water
    std::unordered_map<int,Pond> ponds;
    Water pondAt(double x,double y) const {
        const int a=std::clamp(int(x*65536),0,65535), b=std::clamp(int(y*65536),0,65535);
        const auto m=ponds.find((a>>8)*256+(b>>8)); if (m==ponds.end()) return {};
        const Pond& p=m->second; int code=0; for (auto i=p.row[std::size_t(b&255)];i<p.row[std::size_t(b&255)+1] && p.runs[i*2]<=(a&255);++i) code=p.runs[i*2+1];
        if (!(code&15)) return {};
        double l=p.level[std::size_t((code&15)-1)]; const bool open=l>19000; if (open) l-=2e4; const bool bed=l>9000; if (bed) l-=1e4;
        return {true,code>15,bed,open,l};
    }
    int codeAt(double x,double y) const {
        const int a=std::clamp(int(x*65536),0,65535), b=std::clamp(int(y*65536),0,65535);
        const auto m=masks.find((a>>8)*256+(b>>8));
        return m==masks.end() ? 0 : m->second[std::size_t((b&255)*256+(a&255))];
    }
    // The surface of the polar ice; share: how much of the four measurements around is ice. False where there is none, or it lacks.
    bool ice(double lat,double lon,double& h,double& share,std::vector<std::string>* lacking) const {
        share=0;
        if (std::fabs(lat)<=59) return false;
        const double r=(90-std::fabs(lat))*kRadius*kPi/180/sheetStep, a=lon*kPi/180, px=r*std::sin(a), py=r*std::cos(a);
        const int x0=int(std::floor(px)), y0=int(std::floor(py));
        const double fx=px-x0, fy=py-y0;
        double sum=0, top=0;
        bool hit=false, whole=true;
        for (int k=0;k<4;++k) {
            const int x=x0+(k&1), y=y0+(k>>1), cx=int(std::floor(double(x)/sheetSize)), cy=int(std::floor(double(y)/sheetSize)), id=sheetKey(lat<0,cx,cy);
            const auto c=sheets.find(id);
            int v=kNone;
            if (c!=sheets.end()) {
                if (c->second.empty()) { whole=false; if (lacking) lacking->push_back("ice/"+sheetName(id)); }
                else v=c->second[std::size_t(y-cy*sheetSize)*std::size_t(sheetSize)+std::size_t(x-cx*sheetSize)];
            }
            const double q=(k&1 ? fx : 1-fx)*(k>>1 ? fy : 1-fy);
            if (q>top) { top=q; hit=v!=kNone; }
            if (v!=kNone) { sum+=v*q; share+=q; }
        }
        if (!whole || !hit) return false;
        h=sum/share;
        return true;
    }
    bool coarse(const Spot& s,double& h) const {
        const int w=polar->width;
        if (w<8 || std::max(polar->height.size(),polar->packed.size())!=std::size_t(w)*std::size_t(w/2)) return false;
        const double u=s.x*w-.5, v=std::clamp((.5-s.lat/180)*w/2-.5,0.,w/2-1.001);
        const int x=int(std::floor(u)), y=int(v);
        const auto at=[&](int a,int b) { return polar->high(std::size_t(b)*std::size_t(w)+std::size_t((a+w)%w)); };
        const double fx=u-x, fy=v-y;
        h=(at(x,y)*(1-fx)+at(x+1,y)*fx)*(1-fy)+(at(x,y+1)*(1-fx)+at(x+1,y+1)*fx)*fy;
        return true;
    }

    const Piece* piece(std::uint64_t k) const {
        const auto i=all.find(k);
        if (i==all.end()) return nullptr;
        i->second.used=clock;
        return &i->second;
    }
    // The tiles a tile leans on: the sea floor under the zeros of a fine one, the reference of ArcticDEM, the ice.
    static std::vector<std::uint64_t> floors(std::uint64_t k) {
        std::vector<std::uint64_t> o;
        const int z=zOf(k);
        if (z<=8) return o;
        const double s=std::ldexp(256.,8-z);
        for (int j=0;j<2;++j) for (int i=0;i<2;++i) {
            const auto q=key(8,int(std::floor((xOf(k)*s+(i ? s+2 : -2.))/256)),int(std::floor((yOf(k)*s+(j ? s+2 : -2.))/256)));
            if (std::find(o.begin(),o.end(),q)==o.end()) o.push_back(q);
        }
        return o;
    }
    static std::uint64_t coastOf(std::uint64_t k) { const int d=zOf(k)-Shore::kZoom; return key(Shore::kZoom,xOf(k)>>d,yOf(k)>>d); }
    // Low enough for the sea to be near. ArcticDEM stands up to 70 m too high.
    static bool coastal(std::uint64_t k,const Piece& p) {
        if (zOf(k)<Shore::kZoom || latitudeOf((yOf(k)+.5)/std::ldexp(1.,zOf(k)))<-60) return false;
        const float least=*std::min_element(p.raw.begin(),p.raw.end()); return least<6 || (p.arctic && (least<80 || zOf(k)>=kTown));      // and its surface has the bridges in it, wherever they stand
    }
    // One height by the line of the map; sea, inland: metres to it. `deep`: the coarse floor of the open sea.
    /// sea, inland: metres into each water, below zero out of it; land: metres to the nearest land from a place in either.
    static double ashore(double v,double sea,double inland,double land,double deep,double reach,bool finely) {
        const auto bed=[](double m) { return -.03-.22*std::min(m/6,1.)-.045*std::min(m,60.)-.03*std::max(m-60,0.); };      // a beach, then the slope waves come up
        if (sea>0) { const double b=bed(std::min(land,60+sea)); return finely && v<-.5 ? v : b+(std::min(deep,bed(reach))-b)*smooth(.2*reach,reach,sea); }
        if (inland>0) { const double b=bed(std::min(land,60.)); return b+std::max(v-b,0.)*smooth(2,4,v); }      // the tide goes up the rivers; higher they are the map's own water
        // Radar and trees left low coasts a step of metres right at the water. Sand comes up to its shore: seven in a hundred over fourteen metres. What is measured
        // higher than a beach (cliffs, houses taken for ground) and what lidar has seen stays.
        const double dry=-sea; if (!finely && sea>-reach && dry<20) v+=(std::min(v,.02+.07*std::min(dry,14.)+.6*std::max(dry-14,0.))-v)*(1-smooth(3,6.5,v));
        return std::max(v,inland>-20 ? std::min(.3-std::max(sea,inland)*.03,1.2) : std::min(.02+.05*dry,1.2));
    }
    static std::uint64_t reference(std::uint64_t k) { const int d=zOf(k)-9; return key(9,xOf(k)>>d,yOf(k)>>d); }
    static double latitudeOf(double y) { return std::atan(std::sinh(kPi*(1-2*y)))*180/kPi; }
    void lacks(std::uint64_t k,Piece* p,std::vector<std::string>& list) const {
        if (p) { p->used=clock; if (!p->height.empty() && !p->rough) return; }
        const auto need=[&](std::uint64_t q) { if (const auto i=all.find(q); i==all.end()) list.push_back(name(q)); else i->second.used=clock; };
        for (const auto q : floors(k)) need(q);
        const int z=zOf(k);
        const double size=std::ldexp(1.,z), north=latitudeOf(yOf(k)/size), south=latitudeOf((yOf(k)+1)/size);
        if (z>9 && (p ? p->arctic : north>55)) need(reference(k));
        if (p && coastal(k,*p)) { const auto q=coastOf(k); if (const auto i=shores.find(q); i==shores.end()) list.push_back("shore/"+name(q).substr(10)); else i->second.used=clock; }
        if (north<59 && south>-59) return;
        for (int j=0;j<=16;++j) for (int i=0;i<=16;++i) { double h, share; ice(latitudeOf((yOf(k)+j/16.)/size),(xOf(k)+i/16.)/size*360-180,h,share,&list); }
        if (p) prepare(k,*p,&list);
    }
    // ArcticDEM came into the tiles over the ellipsoid instead of the sea level, up to 70 m too high. In a tile of several
    // sources the coarser tile tells which of them a block of 32 pixels is from.
    void lower(std::uint64_t k,const Piece& p,const Piece& ref,std::vector<float>& h) const {
        const int z=zOf(k), d=z-9;
        const double size=std::ldexp(256.,z);
        const int x0=(xOf(k)&((1<<d)-1))*256>>d, y0=(yOf(k)&((1<<d)-1))*256>>d;
        const auto low=[&](int i,int j) { return double(ref.raw[std::size_t(std::min(255,y0+(j>>d))*256+std::min(255,x0+(i>>d)))]); };
        const auto over=[&](int i,int j) {
            const double lon=(xOf(k)*256.+i)/size*360, v=90-std::clamp(latitudeOf((yOf(k)*256.+j)/size),50.,89.99);
            const int a=int(lon), b=int(v);
            const double u=lon-a, w=v-b;
            const auto g=[&](int q,int r) { return undulation[std::size_t(std::min(r,40)*360+q%360)]/10.; };
            return (g(a,b)*(1-u)+g(a+1,b)*u)*(1-w)+(g(a,b+1)*(1-u)+g(a+1,b+1)*u)*w;
        };
        for (int by=0;by<256;by+=32) for (int bx=0;bx<256;bx+=32) {
            const double up=over(bx+16,by+16);
            if (p.mixed && !ref.rock) {
                double sum=0;
                for (int j=by;j<by+32;j+=2) for (int i=bx;i<bx+32;i+=2) sum+=double(h[std::size_t(j*256+i)])-low(i,j);
                if (std::fabs(sum/256-up)>std::fabs(sum/256)) continue;
            }
            for (int j=by;j<by+32;++j) for (int i=bx;i<bx+32;++i) {
                float& v=h[std::size_t(j*256+i)];
                if (v==0 || v<std::min(up,0.)-12) continue;
                v=v-up<4 && low(i,j)<0 ? 0 : float(v-up);
            }
        }
    }
    // The floor of the sea from the tiles of zoom 8, smooth: a fine mesh sees one of their pixels as half a kilometre.
    bool floorAt(double x,double y,double& h) const {
        const double u=x*65536-.5, v=y*65536-.5;
        const int i=int(std::floor(u)), j=int(std::floor(v));
        double wx[4], wy[4];
        weights(u-i,wx); weights(v-j,wy);
        h=0;
        std::uint64_t last=~0ull;
        const Piece* p=nullptr;
        for (int b=0;b<4;++b) for (int a=0;a<4;++a) {
            const int px=(i+a-1)&65535, py=std::clamp(j+b-1,0,65535);
            const auto k=key(8,px>>8,py>>8);
            if (k!=last) { p=piece(k); last=k; }
            if (!p) return false;
            h+=double(p->raw[std::size_t((py&255)*256+(px&255))])*wx[a]*wy[b];
        }
        return true;
    }
    bool prepare(std::uint64_t k,Piece& p,std::vector<std::string>* lacking) const {
        const int z=zOf(k);
        const double size=std::ldexp(256.,z);
        std::vector<float> h=p.raw;
        const bool arctic=p.arctic && z>9;
        if (arctic) {
            const Piece* ref=piece(reference(k));
            if (!ref) return false;
            lower(k,p,*ref,h);
        }
        Shore::Mask line; bool mapped=false; const double reach=Shore::reach(latitudeOf(((yOf(k)>>std::max(z-Shore::kZoom,0))+.5)/2048));
        if (coastal(k,p)) if (const auto i=shores.find(coastOf(k)); i!=shores.end() && i->second.known) mapped=true, line=i->second.line.mask(z,xOf(k),yOf(k),2*kPi*kRadius*std::cos(latitudeOf((yOf(k)+.5)*256/size)*kPi/180)/size,reach);
        // Whoever asks for a height meanwhile gets one, but it must not stay: a shore then stood in squares, with and without its line, for good.
        const bool rough=coastal(k,p) && shores.find(coastOf(k))==shores.end();
        if (!line.inland.empty()) river(h,line.inland,2*kPi*kRadius*std::cos(latitudeOf((yOf(k)+.5)*256/size)*kPi/180)/size);
        const std::size_t before=lacking ? lacking->size() : 0;
        for (int j=0;j<256;++j) {
            const double y=(yOf(k)*256.+j+.5)/size, lat=latitudeOf(y);
            for (int i=0;i<256;++i) {
                const double x=(xOf(k)*256.+i+.5)/size;
                float& v=h[std::size_t(j*256+i)];
                double frozen=0, share=0;
                const bool icy=std::fabs(lat)>59 && ice(lat,x*360-180,frozen,share,lacking);
                if (lacking && lacking->size()>before) {      // all of them at once: one a round, a wide tile over a pole took minutes
                    for (int b=j;b<256;b+=4) if (const double to=latitudeOf((yOf(k)*256.+b+.5)/size); std::fabs(to)>59) for (int a=0;a<256;a+=4) ice(to,(xOf(k)*256.+a+.5)/size*360-180,frozen,share,lacking);
                    return false;
                }
                if (icy && (lat<0 || z<11 || (p.rock && !p.arctic))) { v=float(frozen); continue; }
                // A lake was measured as its surface: some water over the ground there. Close to the outline, which is a kilometre off, only what lies as low as the lake is taken.
                if (const Water w=pondAt(x,y); w.any && v<w.level+(w.bed ? 1. : w.inner ? 6. : 1.5) && (w.bed || v>w.level-12)) {
                    v=float(w.level-(w.inner || w.bed ? 4 : std::clamp((w.level+1.5-v)*2.5,.3,4.))); continue;
                }
                const int code=lat<-60 ? 0 : codeAt(x,y);
                if (mapped && code==0) {
                    const std::size_t at=std::size_t(j*256+i); const double far=-reach, sea=line.sea.empty() ? far : line.sea[at], inland=line.inland.empty() ? far : line.inland[at];
                    double deep=0; if (sea>0 && !floorAt(x,y,deep)) return false;
                    if (!line.inland.empty()) {          // a river carries its silt some way out to sea
                        const double thick=(line.muddy.empty() ? line.inland : line.muddy)[at], share=sea>0 ? smooth(-reach,0,thick) : smooth(-12,0,thick);
                        if (share>0) { if (p.mud.empty()) p.mud.assign(65536,0); p.mud[at]=std::uint8_t(std::lround(share*255)); }
                    }
                    v=float(ashore(v,sea,inland,line.all.empty() ? std::max(sea,inland) : double(line.all[at]),deep,reach,p.shore)); continue;
                }
                if (lat<-60) v=std::min(v,-10.f);
                // The finest tiles leave the sea at zero or have its floor as squares of a kilometre; at some seams of their sources there are pits of 16 km.
                const bool empty=std::fabs(v)<.5f && (z>10 || p.arctic), flat=z>10 && p.rock && !p.shore && v<-.5f, torn=!p.rock && !p.shore && v<-30;
                if (z>8 && code!=1 && (empty || flat || torn)) {
                    double deep=0;
                    if (!floorAt(x,y,deep)) return false;
                    v=float(std::min(deep,(std::max(double(v),0.)-.5)*4));            // the shore smeared over a few pixels just above zero is water still
                }
                if (code<2 || code>=int(levels.size())) continue;
                const double level=levels[std::size_t(code)];                         // a lake is measured as its surface: some depth under it
                if (code==2 ? v<level+1 && v>level-12 : v<level+15) v=float(level-6);
            }
        }
        p.height=std::move(h); p.rough=rough; p.steep.fill(0);
        if (z>=kWalls) { const auto& q=p.height; const float much=float(.6*2*kPi*6378137*std::cos(latitudeOf((yOf(k)+.5)/std::ldexp(1.,z))*kPi/180)/std::ldexp(256.,z)); for (int j=0;j<255;++j) for (int i=0;i<255;++i) if (const std::size_t at=std::size_t(j*256+i); std::fabs(q[at+1]-q[at])>much || std::fabs(q[at+256]-q[at])>much) p.steep[std::size_t(j>>3)]|=1u<<(i>>3); }
        if (z!=8 && z!=9 && !rough) { p.raw.clear(); p.raw.shrink_to_fit(); }
        return true;
    }
    // Where two surveys meet some pixels were left without a value and came out as pits of hundreds of metres, single ones or two or three together.
    static void mend(std::vector<float>& h,double pixel) {
        const float deep=float(std::max(40.,2.5*pixel)); std::vector<std::pair<std::size_t,float>> found;
        for (int turn=0;turn<3;++turn) {
            found.clear();
            for (int j=0;j<256;++j) for (int i=0;i<256;++i) {
                const std::size_t at=std::size_t(j*256+i); const float v=h[at]; const float side=h[i<255 ? at+1 : at-1], other=h[i ? at-1 : at+1], above=h[j ? at-256 : at+256], below=h[j<255 ? at+256 : at-256];
                if (std::fabs(side-v)<deep && std::fabs(other-v)<deep) continue; if (std::fabs(above-v)<deep && std::fabs(below-v)<deep) continue;
                float sum=0; int far=0, all=0; for (int b=std::max(j-1,0);b<=std::min(j+1,255);++b) for (int a=std::max(i-1,0);a<=std::min(i+1,255);++a) { if (a==i && b==j) continue; ++all; const float q=h[std::size_t(b*256+a)]; if (std::fabs(q-v)>=deep) sum+=q, ++far; }
                if (far*8>=all*5) found.push_back({at,sum/float(far)});
            }
            if (found.empty()) return; for (const auto& [at,v]:found) h[at]=v;
        }
    }
    // Water lies level. A survey from above has the bridges in it, as walls across the river, and where radar saw nothing over the water the hills of a coarser
    // one: over a pixel that the map calls water stands no more than the lower water around it, and near the sea the sea itself.
    static void river(std::vector<float>& h,const std::vector<float>& inland,double pixel) {
        constexpr int B=8, N=256/B; std::array<float,N*N> low; low.fill(1e9f); std::vector<float> v;
        for (int b=0;b<N;++b) for (int a=0;a<N;++a) { v.clear(); for (int j=0;j<B;++j) for (int i=0;i<B;++i) if (const std::size_t at=std::size_t((b*B+j)*256+a*B+i); inland[at]>0) v.push_back(h[at]);
            if (v.size()>=6) { const auto q=v.begin()+std::ptrdiff_t(v.size()/4); std::nth_element(v.begin(),q,v.end()); low[std::size_t(b*N+a)]=*q; } }
        const auto least=[&](int a,int b,double metres) { const int n=std::clamp(int(std::lround(metres/pixel/B)),0,N); float o=1e9f; for (int y=std::max(b-n,0);y<=std::min(b+n,N-1);++y) for (int x=std::max(a-n,0);x<=std::min(a+n,N-1);++x) o=std::min(o,low[std::size_t(y*N+x)]); return o; };
        for (int b=0;b<N;++b) for (int a=0;a<N;++a) { const float near=least(a,b,60), far=least(a,b,400); if (near>=1e9f) continue; const float most=far<2.5f && near<25 ? std::min(near,1.5f) : near;
            for (int j=0;j<B;++j) for (int i=0;i<B;++i) if (const std::size_t at=std::size_t((b*B+j)*256+a*B+i); inland[at]>0) h[at]=std::min(h[at],most); }
    }
    static void weights(double t,double* w) {        // through the samples: a summit keeps its height
        w[0]=((2-t)*t-1)*t/2; w[1]=((3*t-5)*t*t+2)/2; w[2]=((4-3*t)*t+1)*t/2; w[3]=(t-1)*t*t/2;
    }
    static void changes(double t,double* w) {        // of the weights, a pixel on
        w[0]=((4-3*t)*t-1)/2; w[1]=(9*t-10)*t/2; w[2]=((8-9*t)*t+1)/2; w[3]=(3*t-2)*t/2;
    }
    static void even(double t,double* w) {           // past the samples: no step between two of them is left
        const double q=1-t; w[0]=q*q*q/6; w[1]=((3*t-6)*t*t+4)/6; w[2]=((3*q-6)*q*q+4)/6; w[3]=t*t*t/6;
    }
    static void evens(double t,double* w) { const double q=1-t; w[0]=-q*q/2; w[1]=(3*t-4)*t/2; w[2]=(4-3*q)*q/2; w[3]=t*t/2; }
    const Piece* whole(std::uint64_t k) const {
        if (recent && k==last) return recent;        // most places follow one another
        const auto i=all.find(k);
        if (i==all.end()) return nullptr;
        if (auto& p=i->second; (p.height.empty() || (p.rough && shores.contains(coastOf(k)))) && !prepare(k,p,nullptr)) return nullptr;
        last=k; recent=&i->second;
        return recent;
    }
    // Height at one zoom and the logarithm of the distance between the measurements.
    /// Silt in the water at a place, 0..1, out of a tile that look() has just found.
    double silt(int z,const Spot& s) const {
        const int side=256<<z; const double u=s.x*side-.5, v=s.y*side-.5; const int i=int(std::floor(u)), j=int(std::floor(v)); double o=0;
        for (int k=0;k<4;++k) {
            const int x=((i+(k&1))%side+side)%side, y=std::clamp(j+(k>>1),0,side-1); const auto p=all.find(key(z,x>>8,y>>8));
            if (p!=all.end() && !p->second.mud.empty()) o+=p->second.mud[std::size_t((y&255)*256+(x&255))]/255.*((k&1) ? u-i : 1-u+i)*((k>>1) ? v-j : 1-v+j);
        }
        return o;
    }
    /// A sheer wall stands between two pixels, so its edge runs in steps from pixel to pixel, and a mesh that crosses such steps is a row of icicles from top to foot.
    /// There, and only there, the ground is the mean over two pixels around: the wall stays at its place and as high, its edge runs even.
    void eased(int z,const Spot& s,double& h,Slope& slope) const {
        if (z<kWalls) return; const int side=256<<z; const double u=s.x*side-.5, v=s.y*side-.5; const int i=int(std::floor(u)), j=int(std::floor(v));
        bool may=slope.east*slope.east+slope.north*slope.north>.36;
        for (int k=0;k<9 && !may;++k) { const int x=((i+k%3*4-4)%side+side)%side, y=std::clamp(j+k/3*4-4,0,side-1); if (const Piece* p=whole(key(z,x>>8,y>>8))) may=p->steep[std::size_t((y&255)>>3)]>>((x&255)>>3)&1; }
        if (!may) return;
        double sum=0, finer; Slope all{};
        for (int k=0;k<4;++k) { Spot q=s; q.x+=(k&1 ? 1. : -1.)/side; q.y+=(k>>1 ? 1. : -1.)/side; double a; Slope b; if (!look(z,q,a,finer,b,true)) return; sum+=a/4; all.east+=b.east/4; all.north+=b.north/4; }
        const double w=smooth(1.,2.2,std::hypot(all.east,all.north)); h+=(sum-h)*w; slope.east+=(all.east-slope.east)*w; slope.north+=(all.north-slope.north)*w;
    }
    bool look(int z,const Spot& s,double& h,double& finer,Slope& slope,bool flat=false) const {
        const int side=256<<z;
        const double u=s.x*side-.5, v=s.y*side-.5;
        const int i=int(std::floor(u)), j=int(std::floor(v));
        double wx[4], wy[4], sx[4], sy[4], gx=0, gy=0;
        if (flat) { even(u-i,wx); even(v-j,wy); evens(u-i,sx); evens(v-j,sy); } else { weights(u-i,wx); weights(v-j,wy); changes(u-i,sx); changes(v-j,sy); }
        const int px=((i%side)+side)%side, py=std::clamp(j,0,side-1);
        const Piece* own=whole(key(z,px>>8,py>>8));
        if (!own) return false;
        h=0;
        const int ox=px&255, oy=py&255;
        if (ox>0 && ox<254 && oy>0 && oy<254) {
            const float* p=own->height.data()+(oy-1)*256+ox-1;
            for (int b=0;b<4;++b,p+=256) {
                const double line=p[0]*wx[0]+p[1]*wx[1]+p[2]*wx[2]+p[3]*wx[3];
                h+=wy[b]*line; gy+=sy[b]*line; gx+=wy[b]*(p[0]*sx[0]+p[1]*sx[1]+p[2]*sx[2]+p[3]*sx[3]);
            }
        } else for (int b=0;b<4;++b) for (int a=0;a<4;++a) {
            const int x=((i+a-1)%side+side)%side, y=std::clamp(j+b-1,0,side-1);
            const Piece* p=whole(key(z,x>>8,y>>8));
            if (!p) return false;
            const double q=p->height[std::size_t((y&255)*256+(x&255))];
            h+=q*wx[a]*wy[b]; gx+=q*sx[a]*wy[b]; gy+=q*wx[a]*sy[b];
        }
        const double wide=side/(2*kPi*kRadius*std::max(s.narrow,.05));
        slope={gx*wide,-gy*wide}; if (flat) return true;
        const double pixel=2*kPi*6378137*s.narrow/side, near=smooth(80,50,pixel);     // coarse tiles name coarse sources; closer there is better
        const auto log=[&](const Piece& p) { const double fine=std::min(p.step,30.); return std::log(std::max(fine+(p.step-fine)*near,pixel)); };
        finer=log(*own);
        // Tiles differ in their sources: the spacing turns from one into the other over a strip along the border.
        const double cx=(u+.5)/256, cy=(v+.5)/256, ex=cx-std::floor(cx)-.5, ey=cy-std::floor(cy)-.5;
        const double strip=double(kSeam)/256, tx=smooth(.5-strip,.5+strip,std::fabs(ex)), ty=smooth(.5-strip,.5+strip,std::fabs(ey));
        const int hx=int(std::floor(cx)), hy=int(std::floor(cy)), nx=hx+(ex<0 ? -1 : 1), ny=hy+(ey<0 ? -1 : 1);
        double sum=0, w=0;
        if (tx>0 || ty>0) for (int k=0;k<4;++k) {
            const double q=(k&1 ? tx : 1-tx)*(k>>1 ? ty : 1-ty);
            if (q<=0) continue;
            const auto p=all.find(key(z,k&1 ? nx : hx,k>>1 ? ny : hy));
            if (p==all.end()) return false;
            sum+=q*log(p->second); w+=q;
        }
        if (w>0) finer=sum/w;
        if (std::fabs(s.lat)>59 && (s.lat<0 || z<11 || (own->rock && !own->arctic))) {
            double frozen=0, share=0;
            if (ice(s.lat,s.lon,frozen,share,nullptr)) finer+=(std::max(finer,std::log(kSheet))-finer)*smooth(.5,1,share);
        }
        return true;
    }
};

} // namespace genesis::planet
