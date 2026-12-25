#pragma once
// Water that a people leads to where it grows its food (docs/watering.md). No canals, wells, dams or pumps are listed here: only that water runs down, seeps away, dries up and is heavy, what
// a cubic metre of ground costs those who dig (Dig.h), and what a wet field gives more than a dry one. A search looks for the cheapest way on which water comes from where it is to where it is
// wanted: at every step it may keep its height or fall, ground may be taken out over it, left standing over it (a hollow) or heaped beside it, it may be lifted, and it may be held back until
// the dry months. What comes out may be called a ditch or a well afterwards.
//
//   Land land; ...;  Sky sky; ...;                               // a square of ground, a year of twelve parts
//   const auto price=offer(land,sky,folk,means,purse,m2);        // what water would cost and bring at every place: price.at(x,y)
//   const auto w=lead(land,sky,folk,means,fields,purse);        // what they do about it, best first, as long as it pays
//
// The same on every machine. No renderer, no files, no chance. What is estimated is told in docs/watering.md.
#include "Dig.h"
#include <map>
#include <queue>
#include <vector>

namespace aiverse::genesis::watering {
inline constexpr double kNone=-1e9;

/// n by n cells, x east, y north, the middle of the square is 0, 0. All heights in metres over one level.
struct Land {
    int n=0; double cell=12; std::vector<float> z, table, open, gives, runs; std::vector<std::uint8_t> kind, shut; std::vector<int> pool, falls;
    // table: of the water in the ground, kNone: none within reach; open: of a river or a lake, kNone: dry; gives: m3/s that may be taken there in the dry months; runs: m2 of land whose rain comes by here; shut: a house, a road: nobody digs there; pool: cells of one number are one water, which gives only once, -1: a cell for itself; falls: where the rain of a cell runs on to, -1: out of the square
    void make(int side, double metres) { n=side; cell=metres; const auto k=std::size_t(n)*std::size_t(n); z.assign(k,0); table.assign(k,float(kNone)); open.assign(k,float(kNone)); gives.assign(k,0); runs.assign(k,0); kind.assign(k,std::uint8_t(dig::Kind::Loam)); shut.assign(k,0); pool.assign(k,-1); }
    int at(double x, double y) const { const int i=int(std::floor(x/cell+n*.5)), j=int(std::floor(y/cell+n*.5)); return i<0 || j<0 || i>=n || j>=n ? -1 : j*n+i; }
    double apart(int a, int b) const { return cell*(a%n!=b%n && a/n!=b/n ? 1.41421356 : 1.); }      // of neighbours
    double x(int k) const { return (k%n+.5-n*.5)*cell; } double y(int k) const { return (k/n+.5-n*.5)*cell; }
    /// Which land sends its rain where, from the heights alone: hollows fill until they run over at their lowest lip.
    void drain() {
        falls.assign(z.size(),-1); runs.assign(z.size(),float(cell*cell)); std::vector<char> seen(z.size(),0); std::vector<int> order; order.reserve(z.size()); using Q=std::pair<float,int>; std::priority_queue<Q,std::vector<Q>,std::greater<Q>> todo; const auto dry=[&](int k) { return open[std::size_t(k)]<=kNone/2; };
        for (int k=0;k<int(z.size());++k) if (k%n==0 || k%n==n-1 || k<n || k>=n*(n-1) || !dry(k)) { seen[std::size_t(k)]=1; todo.push({z[std::size_t(k)],k}); }
        while (!todo.empty()) { const auto [h,k]=todo.top(); todo.pop(); order.push_back(k); for (int d=0;d<8;++d) if (const int q=next(k,d);q>=0 && !seen[std::size_t(q)]) { seen[std::size_t(q)]=1; falls[std::size_t(q)]=k; todo.push({std::max(h,z[std::size_t(q)]),q}); } }
        for (std::size_t i=order.size();i-->0;) if (const int k=order[i], to=falls[std::size_t(k)];to>=0) runs[std::size_t(to)]+=runs[std::size_t(k)];
    }
    int next(int k, int d) const { constexpr int dx[8]{1,1,0,-1,-1,-1,0,1}, dy[8]{0,1,1,1,0,-1,-1,-1}; const int i=k%n+dx[d], j=k/n+dy[d]; return i<0 || j<0 || i>=n || j>=n ? -1 : j*n+i; }
};
/// A year in twelve parts. thirst: what a field in leaf gives back to the air when it has all it wants, mm; grows: 0..1, is it warm and light enough. seconds: of the year.
struct Sky { double g=1, seconds=3.156e7; std::array<double,12> rainMm{}, thirstMm{}, grows{1,1,1,1,1,1,1,1,1,1,1,1}; };
struct Field { double x=0, y=0, m2=1300; };
/// worth: hours of one of them that a square metre of full harvest is worth in a year; spare: hours a year that all of them together have for such work; patience: years that count; sure: how many times its cost a work has to promise before they begin, for things go wrong.
struct Purse { double worth=.35, spare=5e4, patience=23, sure=1.5; };

/// What of the rain of a part of the year runs off the land, mm: the first of it only wets the ground.
inline double runoff(const Sky& s, int m, const dig::Soil& soil) { return std::max(0.,s.rainMm[std::size_t(m)]-25)*(soil.seeps>5e-5 ? .05 : soil.seeps>5e-7 ? .25 : soil.seeps>5e-8 ? .35 : .5); }
/// The water comes either all the year, or when it rains, off land so many times larger than the field.
enum class When : std::uint8_t { Always, Rain }; inline constexpr double kLand=8, kBursts=6;      // kBursts: the rain of a month comes down in a sixth of it
/// What a field gives of a full harvest, with so many mm led to it in each of the twelve parts at most, or with what runs off kLand times its size. It stands for five of them, begun when that gives most, thirsty when it is in full leaf; the soil keeps what falls until it is full.
struct Harvest { double share=0, ledMm=0, mostMm=0; int sown=0; };       // ledMm: used in a year; mostMm: in the driest part
inline Harvest harvest(const Sky& s, double canMm, const dig::Soil& soil, When when=When::Always) {
    constexpr int stands=5; constexpr double leaf[stands]{.5,.9,1.1,1.05,.7}; const double keeps=soil.seeps>5e-5 ? 45 : soil.seeps>1e-8 ? 110 : 130; Harvest best; best.share=-1;
    for (int sown=0;sown<12;++sown) { double store=0, got=0, want=0, warm=1; Harvest h; h.sown=sown;
        for (int i=stands-12;i<stands;++i) { const auto m=std::size_t((sown+i+24)%12); if (i<0) { store=std::clamp(store+s.rainMm[m]*.8-.35*s.thirstMm[m]*std::min(1.,store/keeps+.2),0.,keeps); continue; }      // bare ground dries too, but only its skin
            const double need=s.thirstMm[m]*leaf[i]; warm*=s.grows[m]; store+=s.rainMm[m]*.8; const double led=std::clamp(when==When::Rain ? std::min(kLand*runoff(s,int(m),soil),need+.8*keeps-store) : need-store,0.,canMm), have=std::min(need,store+led); store=std::clamp(store+led-have,0.,keeps); h.ledMm+=led; h.mostMm=std::max(h.mostMm,led); got+=have; want+=need; }
        h.share=warm*std::clamp(1-1.1*(1-(want>0 ? got/want : 0)),0.,1.); if (h.share>best.share+1e-6 || (h.share>best.share-1e-6 && h.ledMm<best.ledMm)) best=h; }      // a tenth less water, eleven hundredths less grain (FAO 33, the mean of many plants)
    return best;
}

/// How a stretch of water is made. Cut: ground taken out over it; Hollow: left standing over it; Heaped: carried between banks over the land.
enum class Way : std::uint8_t { Cut, Hollow, Heaped };
/// One step of the water from cell to cell. level: of its surface; deep, wide: of the water; bed: metres from the ground down to the bed (below 0: over it); run: metres the wall lies back for one down; m3 of ground moved; loses: m3/s.
struct Stretch { int from=-1, to=-1; double level0=0, level1=0, deep=0, wide=0, bed=0, run=0, m3=0, hours=0, loses=0, m3s=0; Way way=Way::Cut; bool lined=false; int work=0; };
struct Lifted { int cell=-1; double from=0, to=0, m3s=0, hoursYear=0; };
/// Water held behind heaped ground: the cells it covers and the cells that were raised.
struct Held { int cell=-1; double level=0, m3=0, moved=0; std::vector<int> wet, raised; };
struct Served { int field=-1; double m3s=0, before=0, after=0; };
/// One undertaking: from: the cell where the water is taken. digs: metres dug down to the water of the ground there, 0: it lay open; joins: the work whose way it leaves, -1: none.
struct Work { int from=-1, joins=-1; When when=When::Always; double digs=0, hours=0, hoursYear=0, gain=0, m3=0, m3s=0; std::vector<Stretch> way; std::vector<Lifted> lifts; std::vector<Held> held; std::vector<Served> served; bool pays(const Purse& p) const { return gain*p.patience>p.sure*(hours+hoursYear*p.patience); } };

namespace detail {
/// A channel for so much water at such a fall: Manning, no narrower than a digger's foot and no steeper than wet ground stands.
struct Bed { double deep=0, wide=0, run=0, edge=0; };
inline Bed bed(const dig::Soil& s, const dig::Folk& f, double m3s, double fall, double g) {
    Bed b; b.wide=.18*f.heightM; const dig::Soil wet=dig::soaked(s); const double flows=std::sqrt(std::max(fall,1e-6)*g)/.03; const auto carries=[&](double y) { const double A=(b.wide+y*b.run)*y, P=b.wide+2*y*std::sqrt(1+b.run*b.run), R=A/P; return A*dmath::exp(.6667*dmath::log(std::max(R,1e-9)))*flows; };
    for (int turn=0;turn<2;++turn) { b.run=1/std::min(dig::slope(wet,g,std::max(b.deep,.2)),50.); double lo=0, hi=6; for (int i=0;i<30;++i) { const double y=.5*(lo+hi); (carries(y)<m3s ? lo : hi)=y; } b.deep=std::max(hi,.02); if (b.deep>1.2*b.wide) { b.wide=b.deep; --turn; if (b.wide>5) break; } }
    b.edge=b.wide+2*b.deep*std::sqrt(1+b.run*b.run); return b;
}
struct Section { double hours=1e18, m3=0, loses=0, run=0; Way way=Way::Cut; bool lined=false; };
/// Tables for one kind of ground, one flow and one fall: what a metre of way costs by how deep its bed lies.
struct Kindly { std::vector<Section> by; Bed bed; };
struct Shop {
    static constexpr double kStep=.25, kHigh=4, kDeep=14; const Sky& sky; const dig::Folk& folk; const dig::Means& means; Purse purse; double flow, price; std::array<std::array<Kindly,2>,dig::kKinds> all;      // price: hours for a m3/s lost all the year, through the years that count
    static constexpr double kFalls[2]{.0008,.004};
    Shop(const Sky& s, const dig::Folk& f, const dig::Means& m, const Purse& p, double m3s, double cost) : sky(s), folk(f), means(m), purse(p), flow(m3s), price(cost) { for (int k=0;k<dig::kKinds;++k) for (int q=0;q<2;++q) all[std::size_t(k)][std::size_t(q)]=table(dig::Kind(k),kFalls[q]); }
    Kindly table(dig::Kind kind, double fall) const {
        Kindly t; const auto s=dig::soil(kind); const double g=sky.g; t.bed=detail::bed(s,folk,flow,fall,g); const auto clay=dig::soil(dig::Kind::Clay); double dry=0; for (const double v:sky.thirstMm) dry+=v; const double top=t.bed.wide+2*t.bed.deep*t.bed.run, off=top*dry/1000/sky.seconds;
        const double leaks=dig::soaked(s).seeps*t.bed.edge, tight=std::min(leaks,clay.seeps*3*t.bed.edge), liner=.12*t.bed.edge*(dig::hours(clay,folk,means,{1,150,0},g).all()+2/(dig::power(folk)/75)); const bool lined=liner*(1+.03*purse.patience)<(leaks-tight)*price;
        for (double D=-kHigh;D<=kDeep+1e-9;D+=kStep) { Section o; const double mend=1+.03*purse.patience;      // what falls in is taken out again
            if (D>0) { const double r=1/std::min(dig::slope(s,g,D),1e3), A=(t.bed.wide+D*r)*D; o.m3=A; o.run=r; o.hours=A*dig::hours(s,folk,means,{D,3+D*r,.3},g).all()*mend;
                // Left standing overhead: room for one of them to work, and a way up for the soil every forty metres. Only where the roof holds over that room.
                const double w=std::max(.40*folk.heightM,t.bed.wide), h=.72*folk.heightM; if (D>h+.6 && dig::vault(s,g)>=w && dig::deepest(s,g)>=D) { const double B=w*h+.6*folk.heightM*.6*folk.heightM*(D-h)/40, cost=B*dig::hours(s,folk,means,{D,15,.3},g).all()*1.5*mend; if (cost<o.hours) { o.hours=cost; o.m3=B; o.way=Way::Hollow; o.run=0; } } }
            else { const double H=t.bed.deep+.15-D, lie=1/dig::heaped(s), A=2*(.35*folk.heightM*.5+H*lie*.5)*H+(t.bed.wide+2*H*lie)*std::max(-D,0.); o.way=Way::Heaped; o.m3=A/s.swell; o.run=lie; o.hours=o.m3*(dig::hours(s,folk,means,{.6,6+2*H*lie,H*.5},g).all()+.6/(dig::power(folk)/75))*(1+.05*purse.patience); }
            o.loses=(lined ? tight : leaks)+(o.way==Way::Hollow ? 0 : off); o.lined=lined; o.hours+=lined ? liner*mend : 0; t.by.push_back(o); }
        return t;
    }
    const Kindly& of(dig::Kind k, int q) const { return all[std::size_t(k)][std::size_t(q)]; }
    static int bin(double D) { return int(std::floor((D+kHigh)/kStep+.5)); }
};
/// What has to be built to lift water by so many metres.
inline double rig(const dig::Folk& f, double high) { return 6/(dig::power(f)/75)*(1+high); }
/// Where the water is on its way: how high, for how many hours, and from where it came.
struct Mark { float level=0; double hours=1e18; float lost=0; int from=-1; std::uint8_t how=0; };      // from: the mark before; how: 0 a source, 1 and 2 a stretch with that fall, 3 and 4 the same and it fell to the ground, 5 lifted
struct Source { int cell; double level, hours, m3s, digs; int held=-1, work=-1; };
} // namespace detail

/// What it costs to have so much water at every place, from all the sources at once.
struct Reach {
    static constexpr int kBins=56; static constexpr double kBin=.25, kUnder=11, kLow=.3; const Land* land=nullptr; double flow=0; std::vector<detail::Mark> marks; std::vector<int> source; std::vector<double> least;       // kLow: so far under the middle of a cell lies its low corner, where the water is let in; least: hours by cells until water stands at the ground there
    int bin(int cell, double level) const { return int(std::floor((level-land->z[std::size_t(cell)]+kUnder)/kBin)); }
    /// The cheapest mark of a cell from which the water runs out over the land, -1: none.
    int over(int cell) const { int best=-1; for (int b=int((kUnder-kLow)/kBin)-1;b<kBins;++b) { const int m=cell*kBins+b; if (marks[std::size_t(m)].hours<1e17 && marks[std::size_t(m)].level>=land->z[std::size_t(cell)]-kLow && (best<0 || marks[std::size_t(m)].hours<marks[std::size_t(best)].hours)) best=m; } return best; }
};
namespace detail {
/// reached(cell, mark, hours, all): the water stands at the ground of one of the ends; true: that way is dug, and from now on all that lies on it costs nothing more, false: go on. The search is over when all ends are reached.
template<class Reached> Reach spread(const Land& land, const Shop& shop, const std::vector<Source>& from, double yearM3, double most, const std::vector<int>& ends, Reached&& reached, std::size_t enough=0) {      // most: hours beyond which nobody asks; enough: so many ends may stay unreached; no ends: everywhere
    Reach r; r.land=&land; r.flow=shop.flow; const std::size_t cells=land.z.size(); r.marks.assign(cells*Reach::kBins,{}); r.source.assign(cells*Reach::kBins,-1); std::vector<char> end(cells,0); std::size_t open=0; for (const int e:ends) if (!end[std::size_t(e)]) { end[std::size_t(e)]=1; ++open; }
    using Q=std::pair<double,int>; std::priority_queue<Q,std::vector<Q>,std::greater<Q>> todo; std::vector<std::pair<float,double>> high(cells,{-1e30f,1e30});      // high: the highest that water stood in a cell so far, and for what: from there it can always fall, so nothing dearer that is lower leads on
    const auto put=[&](int cell, double level, double hours, double lost, int prev, int how, int src) { const int b=r.bin(cell,level); if (b<0 || b>=Reach::kBins || hours>most) return; const int m=cell*Reach::kBins+b; auto& o=r.marks[std::size_t(m)]; if (hours>=o.hours || (float(level)<=high[std::size_t(cell)].first && hours>=high[std::size_t(cell)].second)) return; o={float(level),hours,float(lost),prev,std::uint8_t(how)}; r.source[std::size_t(m)]=src; todo.push({hours,m}); };
    for (std::size_t i=0;i<from.size();++i) { const auto& s=from[i]; if (s.m3s<shop.flow) continue; const double z=land.z[std::size_t(s.cell)]; put(s.cell,std::min(s.level,z+Reach::kBin*(Reach::kBins-1)-Reach::kUnder),s.hours,0,-1,0,int(i)); }
    const double lift=dig::bail(shop.folk,shop.means,yearM3,1,shop.sky.g)*shop.purse.patience;
    while (!todo.empty() && (ends.empty() || open>enough)) { const auto [hours,m]=todo.top(); todo.pop(); if (hours>r.marks[std::size_t(m)].hours) continue; const auto q=r.marks[std::size_t(m)]; const int cell=m/Reach::kBins, src=r.source[std::size_t(m)]; const double z=land.z[std::size_t(cell)]; const auto& s=from[std::size_t(src)]; auto& top=high[std::size_t(cell)]; if (hours>0 && q.level<=top.first && hours>=top.second) continue; if (q.level>=top.first) top={q.level,hours};
        if (end[std::size_t(cell)] && q.level>=z-Reach::kLow) { end[std::size_t(cell)]=0; --open; if (reached(cell,m,hours,r)) { for (int k=m;k>=0 && (k==m || r.marks[std::size_t(k)].hours>0);k=r.marks[std::size_t(k)].from) { r.marks[std::size_t(k)].hours=0; todo.push({0.,k}); } continue; } }
        if (q.level<z+.05) put(cell,z+.1,hours+(z+.1-q.level)*lift+rig(shop.folk,z+.1-q.level),q.lost,m,5,src);
        for (int d=0;d<8;++d) { const int to=land.next(cell,d); if (to<0 || land.shut[std::size_t(to)] || land.open[std::size_t(to)]>kNone/2) continue; const double L=land.cell*(d%2 ? 1.41421356 : 1), z1=land.z[std::size_t(to)]; if (z1-q.level>Reach::kUnder-1) { put(to,z1+.1,hours+(z1+.1-q.level)*lift+rig(shop.folk,z1+.1-q.level),q.lost,m,5,src); continue; }      // up a cliff at once
            for (int k=0;k<2;++k) for (int falls=0;falls<2;++falls) { const auto& t=shop.of(dig::Kind(land.kind[std::size_t(to)]),k); double level=q.level-Shop::kFalls[k]*L, more=0; if (falls) { if (level<z1-.05) continue; more=.4*(level-z1+.05); level=z1-.05; }      // a step down is paved with a few stones
                const double D=std::max(.5*(z-double(q.level)+z1-level)+t.bed.deep,falls ? t.bed.deep : -9.); const int b=Shop::bin(D); if (b<0 || b>=int(t.by.size())) continue; const auto& sec=t.by[std::size_t(b)]; const double lost=q.lost+sec.loses*L; if (lost>shop.flow*2 || s.m3s<shop.flow+lost) continue; put(to,level,hours+sec.hours*L+sec.loses*L*shop.price+more,lost,m,1+k+2*falls,src); } } }
    r.least.assign(cells,1e18); for (std::size_t i=0;i<cells;++i) if (const int m=r.over(int(i));m>=0) r.least[i]=r.marks[std::size_t(m)].hours; return r;
}
/// Rain of the wet months held back for the dry ones: at a place that much land drains to, ground is heaped as high as it pays. The cells raised are those that let the water out.
inline bool hold(const Land& land, const Shop& shop, int cell, double level, double wants, Held& o) {
    o={}; o.cell=cell; o.level=level; const int down=land.falls[std::size_t(cell)]; if (down<0) return false; std::vector<char> seen(land.z.size(),0); const int dx=down%land.n-cell%land.n, dy=down/land.n-cell/land.n; const auto ahead=[&](int k) { return (k%land.n-cell%land.n)*dx+(k/land.n-cell/land.n)*dy; };
    std::vector<int> todo{cell}; seen[std::size_t(cell)]=1; while (!todo.empty()) { const int k=todo.back(); todo.pop_back(); if (land.shut[std::size_t(k)]) return false; o.wet.push_back(k); o.m3+=(level-land.z[std::size_t(k)])*land.cell*land.cell; if (o.wet.size()>400) return false;
        for (int d=0;d<8;++d) { const int q=land.next(k,d); if (q<0) return false; if (seen[std::size_t(q)] || land.z[std::size_t(q)]>=level) continue; seen[std::size_t(q)]=1; if (ahead(q)>0) o.raised.push_back(q); else todo.push_back(q); } }
    const auto s=dig::soil(dig::Kind(land.kind[std::size_t(cell)])); const double lie=1/(.7*dig::heaped(s)); for (const int k:o.raised) { if (land.shut[std::size_t(k)]) return false; const double H=level+.5-land.z[std::size_t(k)]; o.moved+=(.8*shop.folk.heightM+H*lie)*H*land.cell; } return o.m3>=wants && !o.raised.empty();
}
/// Everywhere water can be had from: what lies open, what stands in the ground where a hole gives enough, and where rain can be held back.
inline std::vector<Source> sources(const Land& land, const Shop& shop, const std::vector<double>& taken, double yearM3, std::vector<Held>& pools, When when) {
    std::vector<Source> from; if (when==When::Rain) { const auto s=dig::soil(dig::Kind(land.kind[land.kind.size()/2])); double most=0; for (int m=0;m<12;++m) most=std::max(most,runoff(shop.sky,m,s)); if (most>0) for (std::size_t k=0;k<land.z.size();++k) if (const double gives=land.runs[k]*most/1000/(shop.sky.seconds/12)*kBursts-taken[k];!land.shut[k] && land.open[k]<=kNone/2 && gives>shop.flow) from.push_back({int(k),land.z[k]-.1,shop.flow*150,gives,0}); return from; }      // some stones and brush across the runnel turn it aside
    constexpr double part=1./12;
    std::vector<std::pair<double,int>> valleys; double wetMm=0; for (int m=0;m<12;++m) { wetMm+=runoff(shop.sky,m,dig::soil(dig::Kind(land.kind[land.kind.size()/2]))); }
    for (int k=0;k<int(land.z.size());++k) { const auto i=std::size_t(k); if (land.shut[i]) continue; if (land.open[i]>kNone/2) { if (land.gives[i]-taken[i]>shop.flow) from.push_back({k,land.open[i],0,land.gives[i]-taken[i],0}); continue; }
        const auto s=dig::soil(dig::Kind(land.kind[i])); if (land.table[i]>kNone/2) for (double under:{.5,1.5,3.5}) { const double D=land.z[i]-land.table[i]+under, rr=.45*shop.folk.heightM; if (D>Reach::kUnder-.3 || D<.2) continue; const double got=dig::seep(s,rr,under); if (got/3600<shop.flow*1.05) continue; const double lean=dig::stands(s,shop.sky.g)>D ? 0 : 1/dig::slope(s,shop.sky.g,D), m3=dig::kPi*D*(rr*rr+rr*D*lean+D*D*lean*lean/3); from.push_back({k,land.z[i]-D+.1,m3*dig::hours(s,shop.folk,shop.means,{D,8,.3},shop.sky.g).all()*(1+.02*shop.purse.patience),got/3600,D}); break; }
        if (wetMm>5 && land.runs[i]*wetMm/1000>yearM3*1.5) valleys.push_back({land.runs[i],k}); }
    std::sort(valleys.begin(),valleys.end(),[](const auto& a, const auto& b) { return a.first!=b.first ? a.first<b.first : a.second<b.second; }); const std::size_t skip=std::max<std::size_t>(1,valleys.size()/60);
    for (std::size_t i=0;i<valleys.size();i+=skip) for (double H:{1.,2.,3.5,6.}) { const int k=valleys[i].second; Held h; if (!hold(land,shop,k,land.z[std::size_t(k)]+H,yearM3*1.4,h)) continue; const auto s=dig::soil(dig::Kind(land.kind[std::size_t(k)])); const double leaks=dig::soaked(s).seeps*double(h.wet.size())*land.cell*land.cell*shop.sky.seconds*part*6; if (leaks>h.m3*.5) break; from.push_back({k,h.level-H*.6,h.moved*(dig::hours(s,shop.folk,shop.means,{1.5,25,H*.5},shop.sky.g).all()+.6)*(1+.02*shop.purse.patience),shop.flow*3,0,int(pools.size())}); pools.push_back(std::move(h)); break; }
    return from;
}
} // namespace detail

struct Plan { std::vector<Work> works; double spent=0; std::vector<double> share; };       // share: of a full harvest, by fields, as it is after all works

/// What water would cost and bring at every place, for so many square metres at once: whoever looks for a place for a field asks this before anything is dug.
struct Offer {
    struct At { double hoursM2=1e18, more=0; When when=When::Always; bool pays=false; };      // hoursM2: of one of them for a square metre and year, digging and lifting, the digging spread over the years that count; more: of a full harvest
    const Land* land=nullptr; double m2=0, worth=0, sure=1; std::array<std::vector<double>,2> hours; std::array<double,2> more{};
    At at(double x, double y) const { At best; const int k=land->at(x,y); if (k<0) return best; double win=0; for (std::size_t w=0;w<2;++w) { const double h=hours[w].empty() ? 1e18 : hours[w][std::size_t(k)]; if (h>1e17) continue; const double each=h/m2, net=more[w]*worth-each*sure; if (best.hoursM2>1e17 || net>win) { win=net; best={each,more[w],When(w),net>0}; } } return best; }
};
inline Offer offer(const Land& land, const Sky& sky, const dig::Folk& folk, const dig::Means& means, const Purse& purse, double m2) {
    Offer o; o.land=&land; o.m2=m2; o.worth=purse.worth; o.sure=purse.sure; const auto s=dig::soil(dig::Kind(land.kind[land.kind.size()/2])); const double dry=harvest(sky,0,s).share, part=sky.seconds/12; const std::vector<double> taken(land.z.size(),0);
    for (int w=0;w<2;++w) { const auto h=harvest(sky,1e9,s,When(w)); const double more=h.share-dry; o.more[std::size_t(w)]=more; if (more<.02) continue; const double flow=h.mostMm/1000*m2/part*1.25*(w ? kBursts : 1), year=h.ledMm/1000*m2*1.25; const detail::Shop shop(sky,folk,means,purse,flow,.5*more*m2*purse.worth/flow*purse.patience); std::vector<Held> pools; const auto from=detail::sources(land,shop,taken,year,pools,When(w)); if (from.empty()) continue;
        o.hours[std::size_t(w)]=detail::spread(land,shop,from,year,1e17,{},[](int, int, double, const Reach&) { return false; }).least; for (double& v:o.hours[std::size_t(w)]) if (v<1e17) v/=purse.patience; }
    return o;
}
/// What it came to: the ground that gets water, and what that costs a square metre of it in hours of one of them, the digging spread over the years that count.
struct Sum { double m2=0, hoursM2=0, more=0; };      // more: of a full harvest, on the mean of that ground
inline Sum sum(const Plan& p, const std::vector<Field>& fields, const Purse& purse) { Sum o; double hours=0; for (const auto& w:p.works) { hours+=w.hours/purse.patience+w.hoursYear; for (const auto& s:w.served) { const double a=fields[std::size_t(s.field)].m2; o.m2+=a; o.more+=a*(s.after-s.before); } } if (o.m2>0) { o.hoursM2=hours/o.m2; o.more/=o.m2; } return o; }

/// What they do in one year of trying, over what was done before. Works are taken best first while they pay and the hours last.
inline Plan lead(const Land& land, const Sky& sky, const dig::Folk& folk, const dig::Means& means, const std::vector<Field>& fields, const Purse& purse, Plan before={}, int most=4) {
    using namespace detail; Plan o=std::move(before); o.spent=0; std::array<int,2> last{1<<30,1<<30};      // last: what so many could not pay before they will not pay now
    const std::size_t nf=fields.size(); std::vector<double> dry(nf,0); std::array<std::vector<double>,2> wet_, flow_, year_; std::vector<int> cell(nf,-1); o.share.resize(nf,-1); const double part=sky.seconds/12; for (int w=0;w<2;++w) { wet_[std::size_t(w)].assign(nf,0); flow_[std::size_t(w)].assign(nf,0); year_[std::size_t(w)].assign(nf,0); }
    { std::map<std::uint8_t,std::array<Harvest,3>> known; for (std::size_t i=0;i<nf;++i) { cell[i]=land.at(fields[i].x,fields[i].y); if (cell[i]<0 || fields[i].m2<=0) { cell[i]=-1; continue; } const auto kind=land.kind[std::size_t(cell[i])]; const auto s=dig::soil(dig::Kind(kind)); auto it=known.find(kind); if (it==known.end()) it=known.insert({kind,{harvest(sky,0,s),harvest(sky,1e9,s),harvest(sky,1e9,s,When::Rain)}}).first;
        const auto& h=it->second; dry[i]=h[0].share; for (std::size_t w=0;w<2;++w) { wet_[w][i]=h[w+1].share; flow_[w][i]=h[w+1].mostMm/1000*fields[i].m2/part*1.25*(w ? kBursts : 1); year_[w][i]=h[w+1].ledMm/1000*fields[i].m2*1.25; } if (o.share[i]<0) o.share[i]=dry[i]; } }
    double left=purse.spare*5;      // a work may take them some years
    std::array<std::vector<double>,2> taken_; for (auto& t:taken_) t.assign(land.z.size(),0); const auto take=[&](const Work& w) { if (w.when==When::Rain) { for (int k=w.from;k>=0;k=land.falls[std::size_t(k)]) taken_[1][std::size_t(k)]+=w.m3s; return; } auto& taken=taken_[0]; const int p=land.pool[std::size_t(w.from)]; if (p<0) taken[std::size_t(w.from)]+=w.m3s; else for (std::size_t k=0;k<taken.size();++k) if (land.pool[k]==p) taken[k]+=w.m3s; }; for (const auto& w:o.works) take(w);
    for (int turn=0;turn<most;++turn) { Work best; double score=0; std::vector<Held> pools; for (const When when:{When::Always,When::Rain}) { const auto &wet=wet_[std::size_t(when)], &flow=flow_[std::size_t(when)], &year=year_[std::size_t(when)], &taken=taken_[std::size_t(when)]; const auto gain=[&](std::size_t i) { return cell[i]>=0 && wet[i]>o.share[i]+.02 ? (wet[i]-o.share[i])*fields[i].m2*purse.worth : 0.; };
        double all=0, yearly=0, worth=0; int n=0; for (std::size_t i=0;i<nf;++i) if (gain(i)>0) { all+=flow[i]; yearly+=year[i]; worth+=gain(i); ++n; } if (!n || all<=0) continue; const double price=.5*worth/all*purse.patience, typical=all/n; bool paid=false;
        // Many fields together pay for a way that none would pay alone: the same search for all of them, for some and for one.
        for (int many=std::min(n,last[std::size_t(when)]);many>0 && !paid;many=many>1 ? std::max(1,many/3) : 0) { const double share=double(many)/n, Q=all*share; const Shop shop(sky,folk,means,purse,Q,price);
            pools.clear(); auto from=detail::sources(land,shop,taken,yearly*share,pools,when);
            // What flows already is a source all along its way, as long as there is more to be had where it begins.
            { const auto fresh=from.size(); for (std::size_t k=0;k<o.works.size();++k) { const auto& w=o.works[k]; if (w.when!=when || !w.held.empty()) continue; for (std::size_t i=0;i<fresh;++i) if (from[i].cell==w.from && from[i].held<0) { const double more=from[i].m3s; for (const auto& q:w.way) from.push_back({q.to,q.level1,0,more,0,-1,int(k)}); break; } } }
           
            if (from.empty()) continue; std::vector<int> ends; for (std::size_t i=0;i<nf;++i) if (gain(i)>0) ends.push_back(cell[i]); const auto map=spread(land,shop,from,yearly*share,std::min(worth*share*purse.patience/purse.sure,left+purse.spare*.5*purse.patience),ends,[](int, int, double, const Reach&) { return false; },std::size_t(n)/3);
            // From the cheapest places to the dearest: a trunk to one of them, then short ways from it to all that are worth it.
            std::vector<std::pair<double,std::size_t>> anchors; for (std::size_t i=0;i<nf;++i) if (gain(i)>0 && map.least[std::size_t(cell[i])]<1e17) anchors.push_back({map.least[std::size_t(cell[i])],i}); std::sort(anchors.begin(),anchors.end()); std::vector<std::size_t> tries; for (std::size_t i=0;i<anchors.size() && tries.size()<3;i+=std::max<std::size_t>(1,anchors.size()/3)) tries.push_back(anchors[i].second);
            for (const auto a:tries) { Work w; w.when=when; const int end=map.over(cell[a]); if (end<0) continue; std::map<std::array<int,2>,int> built;      // of the trunk (0) or the short ways (1), by marks: where in the way it lies; what two fields share is dug once
                const auto lay=[&](const Reach& m, const Shop& sh, int which, int e, double q) { std::vector<int> l; for (;e>=0;e=m.marks[std::size_t(e)].from) l.push_back(e); std::reverse(l.begin(),l.end()); for (std::size_t i=1;i<l.size();++i) { const auto &p=m.marks[std::size_t(l[i-1])], &o1=m.marks[std::size_t(l[i])]; const int c0=l[i-1]/Reach::kBins, c1=l[i]/Reach::kBins; const bool lift=o1.how==5; const auto [it,fresh]=built.insert({{which,l[i]},int(lift ? w.lifts.size() : w.way.size())}); if (!fresh) { (lift ? w.lifts[std::size_t(it->second)].m3s : w.way[std::size_t(it->second)].m3s)+=q; continue; } if (lift) { w.lifts.push_back({c1,p.level,o1.level,q,0}); continue; }
                    const auto& t=sh.of(dig::Kind(land.kind[std::size_t(c1)]),(o1.how-1)%2); const double L=land.apart(c0,c1), D=std::max(.5*(land.z[std::size_t(c0)]-double(p.level)+land.z[std::size_t(c1)]-double(o1.level))+t.bed.deep,o1.how>2 ? t.bed.deep : -9.); const auto& sec=t.by[std::size_t(Shop::bin(D))]; w.way.push_back({c0,c1,std::max(double(p.level),o1.level+Shop::kFalls[(o1.how-1)%2]*L),o1.level,t.bed.deep,t.bed.wide,D,sec.run,sec.m3*L,sec.hours*L,sec.loses*L,q,sec.way,sec.lined,0}); } };
                lay(map,shop,0,end,0); const auto trunk=w.way.size(), raised=w.lifts.size(); const auto& S=from[std::size_t(map.source[std::size_t(end)])]; w.joins=S.work; w.from=S.work<0 ? S.cell : o.works[std::size_t(S.work)].from; w.digs=S.digs; double use=0;
                // Every place on the way, lifted or not, is a source for its neighbours, and so is every way that was dug to one of them: next is always the field that has the least still to be dug to it.
                std::vector<Source> near; for (const auto& q:w.way) near.push_back({q.to,q.level1,0,shop.flow,0}); near.push_back({cell[a],map.marks[std::size_t(end)].level,0,shop.flow,0}); const Shop small(sky,folk,means,purse,typical,price); double top=0; for (std::size_t i=0;i<nf;++i) top=std::max(top,gain(i));
                const auto serve=[&](std::size_t i) { use+=flow[i]; w.gain+=gain(i); w.served.push_back({int(i),flow[i],o.share[i],wet[i]}); }; serve(a);
                spread(land,small,near,yearly/n,top*purse.patience/purse.sure*1.5,ends,[&](int at, int m, double hours, const Reach& r) { bool any=false; double need=0, wins=0; for (std::size_t i=0;i<nf;++i) if (i!=a && cell[i]==at && gain(i)>0) { need+=flow[i]; wins+=gain(i); } if (wins*purse.patience<=purse.sure*hours || use+need>Q*1.001) return false; for (std::size_t i=0;i<nf;++i) if (i!=a && cell[i]==at && gain(i)>0) { serve(i); lay(r,small,1,m,flow[i]); any=true; } return any; });
                for (std::size_t i=0;i<trunk;++i) w.way[i].m3s=use; for (std::size_t i=0;i<raised;++i) w.lifts[i].m3s=use;      // through the trunk goes all of it
                w.hours=S.hours; double lost=0, lifted=0; for (auto& q:w.way) { lost+=q.loses; w.hours+=q.hours; w.m3+=q.m3; const auto b=bed(dig::soil(dig::Kind(land.kind[std::size_t(q.to)])),folk,q.m3s,(q.level0-q.level1)/land.apart(q.from,q.to)<.002 ? Shop::kFalls[0] : Shop::kFalls[1],sky.g); q.deep=b.deep; q.wide=b.wide; }
                w.m3s=use+lost; for (auto& l:w.lifts) { l.hoursYear=dig::bail(folk,means,l.m3s/std::max(all,1e-12)*yearly,l.to-l.from,sky.g); lifted+=l.hoursYear; w.hours+=rig(folk,l.to-l.from); } w.hoursYear=lifted; if (S.held>=0) { w.held.push_back(pools[std::size_t(S.held)]); w.m3+=pools[std::size_t(S.held)].moved; }
                if (!w.pays(purse) || w.hours>left || w.hoursYear>purse.spare*.5) continue; const double net=w.gain*purse.patience-w.hours-w.hoursYear*purse.patience; if (net>score) { score=net; paid=true; last[std::size_t(when)]=many; best=std::move(w); } } } }
        if (score<=0) break;
        for (const auto& s:best.served) o.share[std::size_t(s.field)]=s.after; left-=best.hours; o.spent+=best.hours; take(best); for (auto& q:best.way) q.work=int(o.works.size()); o.works.push_back(std::move(best)); }
    return o;
}
} // namespace aiverse::genesis::watering
