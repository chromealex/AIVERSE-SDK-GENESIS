#pragma once
// What a disaster left on the land, laid over the measured ground of the Earth: under Volcanoes.h and Seabed.h, so the bed of the sea
// takes it too. No renderer. docs/places.md, "Следы на суше".
//
//   Plot   a square of land as a satellite sees it: colour without light, trees, rock, sand, snow. A picture made by tools/places/plots.py;
//          the page brings it (wants(), plot()), until then the ground is the usual one.
//   Rift   a line along which the ground broke: a step, and a furrow of torn soil on it.
//
// Everything is worked out in doubles from the direction alone, so tiles meet; `step` only hides what a mesh cannot carry.
#include "Landmarks.h"
#include "Tile.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <list>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace genesis::planet {

/// The picture is <id>.webp, four squares one under another: colour (square root of linear); trees, grass, rock; sand, snow, the sea; broad leaves, the depth near a shore in 60 m, the most the ground may rise there in 60/.7 m, from .72 on: no such limit.
/// Its rows go from the north to the south, its middle is the place, `half` metres to each side.
/// coast: it has water, and its shore is taken from the picture; low: so is the limit of the heights. Elsewhere these squares hold only the noise of WebP.
struct Plot { const char* id; double lat, lon, half; bool coast=false, low=false; };

inline constexpr Plot kPlots[]={
    {"lituya",58.655,-137.545,8200,true,true},
    {"pointreyes",38.0408,-122.7987,3000,true},
    {"gekhasar",40.85,44.18,5000},
    {"tepehan",36.161,36.221,1500},
    {"rikuzentakata",39.0035,141.6251,3000,true},
    {"cruces",-39.72,-73.25,8000,true},
    {"huashan",34.45,109.70,5000},
};

struct Spot { double lat, lon; };
struct Rift {
    const char* id;
    std::span<const Spot> line;
    double rise=0, wide=1, fade=150;        // m: the right-hand side stands higher by `rise`, the step is `wide` across, and the lift is gone `fade` away
    double furrow=0, furrowWide=1;          // m: depth and width of the torn ground
    double bare=0;                          // m to each side without trees
    double wall=.15;                        // where its sides end inwards, in shares of the width: more is steeper
    bool whole=false;                       // one gash without gaps
    std::array<double,3> soil{118,96,76};   // what lies open in it, square root of linear
};

// The San Andreas fault at the Earthquake Trail of Point Reyes: the trail's own place, the line along the valley of the fault.
inline constexpr Spot kOlema[]={{38.029822,-122.788745},{38.033382,-122.792244},{38.036706,-122.794976},{38.039458,-122.797549},{38.040800,-122.798700},{38.042068,-122.799785},{38.044589,-122.802181},{38.048081,-122.805006},{38.051819,-122.808581}};
// Spitak 1988: north-east of the line rose by up to 1.6 m (USGS OFR 89-163A). Strike and villages from there, the place to a kilometre or so.
inline constexpr Spot kGekhasar[]={{40.830139,44.236763},{40.831577,44.230250},{40.834134,44.223719},{40.835655,44.217250},{40.838212,44.210719},{40.839523,44.204139},{40.841797,44.198066},{40.843518,44.191095},{40.845866,44.184455}};
// Tepehan 2023: the white cut that pictures of Sentinel-2 have since that summer and had not the year before.
inline constexpr Spot kTepehan[]={{36.161863,36.219717},{36.161755,36.220329},{36.161594,36.220986},{36.161198,36.221421},{36.160901,36.221588},{36.160712,36.222056},{36.160694,36.222501},{36.160901,36.223125}};
// The Japan Trench 2011: 26 m of a fresh cliff at 7.5 km, found by a submersible in 2022 (Ueda et al. 2023); the line to about a kilometre.
inline constexpr Spot kTrench[]={{38.009278,143.959572},{38.020910,143.962396},{38.028961,143.967696},{38.035000,143.970000},{38.041945,143.972480},{38.050718,143.978600},{38.060476,143.981286}};
inline constexpr Rift kRifts[]={
    {.id="olema",.line=kOlema,.rise=.35,.wide=2,.fade=60,.furrow=.45,.furrowWide=1.6,.bare=2.5},
    {.id="gekhasar",.line=kGekhasar,.rise=1.6,.wide=1.6,.fade=160,.furrow=.35,.furrowWide=1.4,.bare=3},
    {.id="tepehan",.line=kTepehan,.furrow=20,.furrowWide=46,.bare=40,.wall=.5,.whole=true,.soil={196,186,165}},
    {.id="trench",.line=kTrench,.rise=26,.wide=14,.fade=900,.furrow=1.2,.furrowWide=9,.soil={112,104,92}},
};

/// Level ground round a building of Landmarks.h, as high as the ground at its own place: the middle in the axes of its model, m; how far it is level; how far it takes to be the hill again.
struct Yard { std::string_view name; double x, y, metres, fade; };
inline constexpr Yard kYards[]={
    {"yaodong",0,-9,27,15},             // the yard before the caves; the slope behind goes on over their cliff
    {"rikuzentakata",16,-36,50,25},     // the pine and the hostel on the shore
};

class Scars final : public Surface {
public:
    Scars(std::unique_ptr<Surface> land, std::span<const Plot> plots=kPlots, std::span<const Rift> rifts=kRifts) : land_(std::move(land)), R_(land_->radius()) {
        for (const auto& p:plots) plots_.push_back({p,frame(p.lat,p.lon),p.half*1.4143,{}});
        for (const auto& r:rifts) if (r.line.size()>1) {
            Line l{r,{},{},0,0}; Vec sum; for (const auto& s:r.line) { l.at.push_back(direction(s.lat,s.lon)); sum=sum+l.at.back(); }
            l.middle=normalize(sum); l.aside=std::max({r.wide,r.furrowWide*2,r.bare,std::fabs(r.rise)>0 ? r.fade : 0.});
            for (std::size_t i=1;i<l.at.size();++i) l.length+=genesis::planet::length(l.at[i]-l.at[i-1])*R_;
            for (const auto& a:l.at) l.reach=std::max(l.reach,length(a-l.middle)*R_+l.aside); 
            lines_.push_back(std::move(l));
        }
        for (const auto& y:kYards) for (const auto& w:town::kLandmarks) if (y.name==w.name) {
            const Axes a=frame(w.lat,w.lon); const double t=w.turn*kPi/180, e=y.x*std::cos(t)+y.y*std::sin(t), n=y.y*std::cos(t)-y.x*std::sin(t);
            yards_.push_back({y,a.up,normalize(a.up+a.east*(e/R_)+a.north*(n/R_))});
        }
        for (const auto& w:town::kLandmarks) clearings_.push_back({direction(w.lat,w.lon),w.clear});
        for (const auto& w:town::kCleared) clearings_.push_back({direction(w.lat,w.lon),w.metres});
    }
    const Surface* under() const override { return land_.get(); }
    double radius() const override { return R_; }
    double sea() const override { return land_->sea(); }
    double warmth(Vec d) const override { return land_->warmth(d); }
    Climate climate(Vec d) const override {
        Climate c=land_->climate(d);
        for (const auto& p:plots_) if (!p.levels.empty() && length(p.axes.up-d)*R_<p.reach) if (const Look q=look(p,d,40); q.w>.5) c.broad=q.s[9]/255;
        return c;
    }
    double height(Vec direction, double step) const override {
        const Vec d=normalize(direction); double h=land_->height(d,step);
        for (const auto& l:lines_) if (length(d-l.middle)*R_<l.reach) h+=lift(l,near(l,d),step);
        if (step<=kFar) for (const auto& p:plots_) if (!p.levels.empty() && length(p.axes.up-d)*R_<p.reach) h=shore(h,look(p,d,step));
        for (const auto& y:yards_) if (step<y.of.metres && length(y.middle-d)*R_<y.of.metres+y.of.fade) h=level(y,d,land_->height(y.place,kFine),h);
        return h;
    }
    void fill(const Tile& tile, int n, double* height, Cover* cover) const override {
        land_->fill(tile,n,height,cover);
        const Vec mid=tile.at(.5,.5); const double half=length(tile.at(0,0)-mid)*1.15*R_, step=tile.side(R_)/n; const int row=n+3;
        const auto each=[&](auto&& f) { for (int j=0;j<row;++j) for (int i=0;i<row;++i) f(std::size_t(j*row+i),normalize(tile.at(double(i-1)/n,double(j-1)/n))); };
        if (step<=kFar) for (const auto& p:plots_) if (!p.levels.empty() && length(p.axes.up-mid)*R_<p.reach+half) each([&](std::size_t k, Vec d) { const Look q=look(p,d,step); if (cover) paint(q,cover[k]); height[k]=shore(height[k],q); });
        for (const auto& l:lines_) if (length(l.middle-mid)*R_<l.reach+half) each([&](std::size_t k, Vec d) {
            const Near q=near(l,d); height[k]+=lift(l,q,step); if (cover) tear(l,q,step,cover[k]); });
        for (const auto& y:yards_) if (step<y.of.metres && length(y.middle-mid)*R_<y.of.metres+y.of.fade+half) {
            const double floor=land_->height(y.place,kFine); each([&](std::size_t k, Vec d) { height[k]=level(y,d,floor,height[k]); }); }
        // No tree grows through a building that has a model of its own.
        if (cover && step<=kFar) for (const auto& c:clearings_) if (length(c.first-mid)*R_<c.second+half) each([&](std::size_t k, Vec d) { if (length(d-c.first)*R_<c.second+step*.7) cover[k].trees=0; });
    }

    /// Tiles whose heights a yard on this tile stands on.
    std::vector<Tile> leans(const Tile& tile, int n) const {
        std::vector<Tile> o; const Vec mid=tile.at(.5,.5); const double half=length(tile.at(0,0)-mid)*1.15*R_;
        for (const auto& y:yards_) if (tile.side(R_)/n<y.of.metres && length(y.middle-mid)*R_<y.of.metres+y.of.fade+half) {
            Tile t; double a, b; t.level=13; t.face=faceOf(y.place,a,b); t.x=std::int32_t((a+1)*4096); t.y=std::int32_t((b+1)*4096); o.push_back(t); }
        return o;
    }
    static constexpr double kFine=30;      // m: a building asks for the height of its place this finely, world_landmark_high()

    /// The pictures this tile still waits for.
    std::vector<std::string_view> wants(const Tile& tile, int n) const {
        std::vector<std::string_view> o; const double step=tile.side(R_)/n; if (step>kFar) return o;
        const Vec mid=tile.at(.5,.5); const double half=length(tile.at(0,0)-mid)*1.15*R_;
        for (const auto& p:plots_) if (p.levels.empty() && !p.broken && length(p.axes.up-mid)*R_<p.reach+half) o.push_back(p.of.id);
        return o;
    }
    /// The picture as RGBA. False: it does not open, and is not asked for again.
    bool plot(std::string_view id, int w, int h, const std::uint8_t* rgba) {
        for (auto& p:plots_) if (id==p.of.id) {
            if (w<8 || h!=4*w || !rgba) { p.broken=true; return false; }
            // Not more than a few of them stay: every worker of the page has its own.
            read_.remove(&p); read_.push_back(&p); while (read_.size()>kKept) { read_.front()->levels.clear(); read_.pop_front(); }
            p.levels.clear(); Level a; a.n=w; a.dots.resize(std::size_t(w)*std::size_t(w));
            for (std::size_t i=0;i<a.dots.size();++i) for (std::size_t c=0;c<kNumbers;++c) a.dots[i][c]=rgba[(i+c/3*a.dots.size())*4+c%3];
            p.levels.push_back(std::move(a));
            while (p.levels.back().n>=16) {
                const Level& f=p.levels.back(); Level b; b.n=f.n/2; b.dots.resize(std::size_t(b.n)*std::size_t(b.n));
                for (int y=0;y<b.n;++y) for (int x=0;x<b.n;++x) for (std::size_t c=0;c<kNumbers;++c) { int s=2; for (int k=0;k<4;++k) s+=f.dots[std::size_t((2*y+(k>>1))*f.n+2*x+(k&1))][c]; b.dots[std::size_t(y*b.n+x)][c]=std::uint8_t(s/4); }
                p.levels.push_back(std::move(b));
            }
            return true;
        }
        return false;
    }

private:
    static constexpr double kFar=700; static constexpr std::size_t kKept=3, kNumbers=12;
    using Dot=std::array<std::uint8_t,kNumbers>;
    struct Level { int n=0; std::vector<Dot> dots; };
    struct Axes { Vec up, east, north; };
    struct Square { Plot of; Axes axes; double reach; std::vector<Level> levels; bool broken=false; };
    struct Line { Rift of; std::vector<Vec> at; Vec middle; double reach, aside, length=0; };
    struct Levelled { Yard of; Vec place, middle; };      // where its height is taken, the middle of the level ground
    struct Near { double along=0, across=1e30; };      // m; across grows to the right of the line

    std::unique_ptr<Surface> land_;
    double R_;
    std::vector<Square> plots_;
    std::vector<Line> lines_;
    std::vector<Levelled> yards_;
    std::vector<std::pair<Vec,double>> clearings_;      // the middle, metres
    std::list<Square*> read_;

    static double ramp(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
    double level(const Levelled& y, Vec d, double floor, double h) const { return h+(floor-h)*(1-ramp(y.of.metres,y.of.metres+y.of.fade,length(d-y.middle)*R_)); }
    static Axes frame(double lat, double lon) { Axes a; a.up=direction(lat,lon); a.east=normalize(cross({0,1,0},a.up)); a.north=cross(a.up,a.east); return a; }

    struct Look { double w=0, s[kNumbers]{}; bool coast=false; };      // how much of the picture counts there, and its numbers
    Look look(const Square& p, Vec d, double step) const {
        const Vec q=d-p.axes.up; const double x=dot(q,p.axes.east)*R_/p.of.half, y=dot(q,p.axes.north)*R_/p.of.half, out=std::max(std::fabs(x),std::fabs(y)); Look o;
        if (out>=1 || dot(d,p.axes.up)<.9) return o;
        std::size_t k=0; while (k+1<p.levels.size() && 2*p.of.half/p.levels[k+1].n<step*1.01) ++k;
        const Level& l=p.levels[k]; const double u=std::clamp((x+1)*.5*l.n-.5,0.,l.n-1.001), v=std::clamp((1-y)*.5*l.n-.5,0.,l.n-1.001); const int i=int(u), j=int(v); const double fu=u-i, fv=v-j;
        for (std::size_t m=0;m<kNumbers;++m) { const auto g=[&](int a, int b) { return double(l.dots[std::size_t((j+b)*l.n+i+a)][m]); }; o.s[m]=(g(0,0)*(1-fu)+g(1,0)*fu)*(1-fv)+(g(0,1)*(1-fu)+g(1,1)*fu)*fv; }
        if (!p.of.coast) o.s[8]=o.s[10]=0;
        if (!p.of.low) o.s[11]=255;
        o.coast=p.of.coast; o.w=ramp(1,.86,out); return o;
    }
    static void paint(const Look& q, Cover& c) {
        if (q.s[8]>50) c.trees=std::uint8_t(c.trees*(1-q.w*ramp(50,100,q.s[8])));      // no wood of the map of the whole planet in the water
        const double w=q.w*ramp(.7,.3,q.s[8]/255); if (w<=0) return;
        const auto mix=[&](std::uint8_t& to, double v) { to=std::uint8_t(std::clamp(std::lround(to+(v-to)*w),0l,255l)); };
        for (std::size_t m=0;m<3;++m) mix(c.color[m],q.s[m]);
        mix(c.seen,255);
        mix(c.trees,q.s[3]); mix(c.grass,q.s[4]); mix(c.rock,q.s[5]); mix(c.sand,q.s[6]); mix(c.snow,q.s[7]); mix(c.soil,std::max(0.,255-q.s[5]-q.s[6]-q.s[7]));
    }
    /// The open heights know a coast to thirty metres and leave steps and islets in narrow bays; the picture knows it to ten.
    double shore(double h, const Look& q) const {
        if (q.w<=0 || !q.coast) return h;
        const double sea=land_->sea(), t=q.s[8]/255; double a=h-sea;
        const double low=q.s[11]/255; if (low<.72) a=std::min(a,low*(60/.7)*(1+20*ramp(.5,.7,low)));
        const double to=t>=.5 ? std::min(a,(.5-t)*8-q.s[10]/255*60) : t>.2 ? std::min(std::max(a,(.5-t)*5),(.5-t)/(t-.2)*12) : std::max(a,2.);
        return h+(sea+to-h)*q.w;
    }

    Near near(const Line& l, Vec d) const {
        Near o; double best=1e30, along=0;
        for (std::size_t i=1;i<l.at.size();++i) {
            const Vec a=l.at[i-1], ab=(l.at[i]-a)*R_, p=(d-a)*R_; const double s=length(ab); const Vec t=ab*(1/s); const double u=dot(p,t), v=dot(p,cross(t,a)), e=std::clamp(u,0.,s), away=std::hypot(u-e,v);
            if (away<best) { best=away; o={along+e,v<0 ? -away : away}; } along+=s;
        }
        return o;
    }
    /// How whole the line is there: no break runs on without a gap, and it dies away at its ends.
    static double wander(double t, double s) { return std::sin(t/s)*.6+std::sin(t/s*2.37+1.3)*.3+std::sin(t/s*5.11+.4)*.1; }
    double lift(const Line& l, Near q, double step) const {
        const Rift& r=l.of; if (std::fabs(q.across)>l.aside) return 0;
        const double x=q.across+r.wide*.8*wander(q.along,r.wide*6); double h=0;
        if (r.rise!=0) { const double shown=ramp(3*r.fade,r.fade*.5,step); h+=shown*r.rise*(.85+.25*wander(q.along,90))*ramp(-r.wide*.5,r.wide*.5,x)*ramp(r.fade,r.wide,std::fabs(x)); }
        if (r.furrow>0) { const double shown=ramp(r.furrowWide*.9,r.furrowWide*.3,step), w=std::fabs(x)/r.furrowWide, k=r.whole ? ramp(0,r.furrowWide,std::min(q.along,l.length-q.along)) : ramp(-.35,.25,wander(q.along+40,r.furrowWide*9)); h+=shown*r.furrow*k*((r.whole ? 0 : .35)*ramp(1.6,1,w)*ramp(.4,.9,w)-ramp(.75,r.wall,w)); }
        return h;
    }
    void tear(const Line& l, Near q, double step, Cover& c) const {
        const Rift& r=l.of; const double a=std::fabs(q.across);
        if (r.bare>0) c.trees=std::uint8_t(c.trees*ramp(r.bare*.8,r.bare,a));
        if (r.furrow>0 && a<2*r.furrowWide) { const double k=ramp(r.furrowWide*2,r.furrowWide*.4,a)*ramp(r.furrowWide*2,r.furrowWide*.5,step); c.grass=std::uint8_t(c.grass*(1-.85*k)); for (int m=0;m<3;++m) c.color[m]=std::uint8_t(c.color[m]+(r.soil[std::size_t(m)]-c.color[m])*.7*k); }
    }
};

/// The scars of a ground, whatever lies over them; null: it has none.
inline Scars* scarsOf(Surface* s) { for (;s;s=const_cast<Surface*>(s->under())) if (auto* o=dynamic_cast<Scars*>(s)) return o; return nullptr; }
} // namespace genesis::planet
