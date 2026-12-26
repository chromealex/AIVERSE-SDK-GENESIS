#pragma once
// Where the houses of a town stand (docs/lots.md). Nobody gives out lots: the town as a whole is reckoned first, streets out of ways and places out of needs (src/Lay.h); then whoever comes takes the front that is worth
// most to them, along a street, behind it where there is still room, until all are housed. Nobody builds where no way goes that their body bears with a load (src/Uphill.h), nor on ground kept for something else.
//
//   Lots lots(ground, folk, heads, metres to look out, year, seed, area, also);  lots.town() the streets and places;  lots.settle(depth, heads, place)
//   place(front) -> how many metres of the front are used, 0: nothing fits there, below 0: enough;  front: x, y at the edge of the street, which way it looks, what its ground is worth, metres back
//   trails(town, lots, ...)  what feet have trodden from every door that does not stand at a street to the next one
#include "AbodePlan.h"
#include "../../src/Lay.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <memory>
#include <queue>
#include <vector>

namespace genesis::world::abode {
namespace uphill=aiverse::genesis::uphill; namespace lay=aiverse::genesis::lay;
struct Frontage { double x=0, y=0, looks=0, worth=0, slope=0, since=0; int row=0; lay::Use use=lay::Use::open; };      // x, y: where the front wall may begin; looks: radians against the clock from the east, towards the street; worth: hours a year a head saves by living there; slope: metres it falls to a metre; row: 0 at the street, others behind it; since: when the first house stood there
class Lots {
public:
    static constexpr int kRows=8, kMost=170;      // GIVEN(lots.rows): no more than four houses deep behind a street, looked at every half a house; by what a way through the yards costs
    /// Fills a square of n by n places so many metres apart round the middle, rows from the south, with metres of height, NaN where water stands: all at once, for the ground is slow to ask.
    using Ground=std::function<void(double, int, float*)>;
    /// ground: nothing: all is flat. far: metres from the middle that are looked at.
    Lots(const Ground& ground, const aiverse::genesis::later::Folk& folk, double heads, double far, double year, std::uint64_t seed, const std::function<double(double)>& area, const lay::Also& also) : way_(also.afoot ? lay::afoot(uphill::way(folk)) : uphill::way(folk)), reach_(also.reachM), cell_(std::clamp(2*wide(ground,far)/kMost,6.,22.)), side_(kMost), high_(std::size_t(side_)*std::size_t(side_),0) {
        if (ground) ground(cell_,side_,high_.data()); town_=lay::town(folk,heads,high_,side_,cell_,year,seed,area,also);
        for (const auto& w:town_.streets) if (w.line.size()>1) { Line l; l.wide=w.width; for (const auto& p:w.line) { if (!l.p.empty()) { const double d=std::hypot(p[0]-l.p.back()[0],p[1]-l.p.back()[1]); if (d<.05) continue; l.at.push_back(l.at.back()+d); } else l.at.push_back(0); l.p.push_back(p); } if (l.p.size()<2) continue; const int n=int(lines_.size()); for (double s=0;s<=l.at.back();s+=3) { const auto q=l.on(s); auto& v=roads_[key(q[0],q[1])]; if (v.empty() || v.back()!=n) v.push_back(n); } lines_.push_back(std::move(l)); }
    }
    const lay::Town& town() const { return town_; } int side() const { return side_; } double reach() const { return reach_; } const uphill::Way& way() const { return way_; }
    std::vector<int> bare;      // masses nobody lives in: what stands under the sky, halls and tanks
    lay::Use use(double x, double y) const { const int i=index(x), j=index(y); return i<0 || j<0 || i>=side_ || j>=side_ ? lay::Use::water : town_.use[at(i,j)]; }
    double cell() const { return cell_; }
    /// Hours a year for each of so many who live there: every day's way from the next street and the path; infinite where nobody gets.
    double hours(double x, double y, double heads) const { const int i=index(x), j=index(y); if (i<0 || j<0 || i>=side_ || j>=side_) return 1e30; const auto c=at(i,j); const float s=town_.way.seconds[c]; return s<uphill::kNever ? uphill::hours(way_,s,town_.way.built[c],heads) : 1e30; }
    double slope(double x, double y) const { const int i=std::clamp(index(x),1,side_-2), j=std::clamp(index(y),1,side_-2); const double a=high_[at(i+1,j)]-high_[at(i-1,j)], b=high_[at(i,j+1)]-high_[at(i,j-1)], s=std::hypot(a,b)/(2*cell_); return s==s ? s : 9; }
    /// How far it falls under a house so many metres to its wall, as a part of its width, as far as the net tells.
    double falls(double x, double y, double r) const { double lo=1e9, hi=-1e9; for (int k=0;k<4;++k) { const double g=height(x+(k&1 ? r : -r)*.7,y+(k&2 ? r : -r)*.7); if (!(g==g)) return 9; lo=std::min(lo,g); hi=std::max(hi,g); } return (hi-lo)/(2*r); }
    double height(double x, double y) const { const double u=std::clamp(x/cell_+side_/2-.5,0.,side_-1.001), v=std::clamp(y/cell_+side_/2-.5,0.,side_-1.001); const int i=int(u), j=int(v); const double a=u-i, b=v-j; return (high_[at(i,j)]*(1-a)+high_[at(i+1,j)]*a)*(1-b)+(high_[at(i,j+1)]*(1-a)+high_[at(i+1,j+1)]*a)*b; }
    /// To make so many metres of it level, shared by those who live there, hours a year.
    double level(double slope, double wide, double heads) const { return slope*wide*wide*wide/8*way_.digH/(way_.years*std::max(heads,1.)); }
    /// Clear of every street by so much.
    bool off(double x, double y, double r) const { const int a=index16(x), b=index16(y); for (int i=-2;i<3;++i) for (int k=-2;k<3;++k) if (const auto v=roads_.find({a+i,b+k}); v!=roads_.end()) for (int n:v->second) if (lines_[std::size_t(n)].far(x,y)<r+lines_[std::size_t(n)].wide*.5) return false; return true; }
    /// Metres to the middle of the nearest street.
    double lane(double x, double y) const { double b=1e9; const int a=index16(x), c=index16(y); for (int i=-2;i<3;++i) for (int k=-2;k<3;++k) if (const auto v=roads_.find({a+i,c+k}); v!=roads_.end()) for (int n:v->second) b=std::min(b,lines_[std::size_t(n)].far(x,y)); return b; }
    /// From the front that is worth most to the one worth least, until place() says it is enough (below 0). deep: metres from one row to the next; kept: ground of that use, not where houses may stand.
    void settle(double deep, double heads, const std::function<double(const Frontage&)>& place, lay::Use kept=lay::Use::home) const {
        struct Next { double hours; int line, side, row; double s; bool operator<(const Next& o) const { return hours!=o.hours ? hours>o.hours : std::tie(line,side,row,s)>std::tie(o.line,o.side,o.row,o.s); } }; std::priority_queue<Next> all;
        const auto front=[&](const Next& n) { const auto& l=lines_[std::size_t(n.line)]; const auto q=l.on(n.s); const double g=n.side ? 1 : -1, off=l.wide*.5+1.2+n.row*deep*.5; Frontage f; f.x=q[0]-q[3]*g*off; f.y=q[1]+q[2]*g*off; f.looks=std::atan2(-q[2]*g,q[3]*g); f.row=n.row; f.slope=slope(f.x,f.y); const double bx=f.x-std::cos(f.looks)*deep*.4, by=f.y-std::sin(f.looks)*deep*.4; f.use=use(bx,by); if (const int i=index(bx), j=index(by);f.use==lay::Use::home) { f.worth=town_.worth[at(i,j)]; f.since=town_.since[at(i,j)]; } else f.since=1e9; return f; };
        // Ground nobody was reckoned to live on is taken once the other is full.
        const auto push=[&](Next n) { const auto& l=lines_[std::size_t(n.line)]; if (n.s>l.at.back()) return; const auto f=front(n); const bool may=f.use==kept || (kept==lay::Use::home && f.use==lay::Use::open); n.hours=!may ? 1e21 : hours(f.x,f.y,heads)+level(f.slope,deep*.7,heads)+n.row*deep*.5*way_.trips*2/way_.walkMps/3600-f.worth+(f.use==lay::Use::open ? 1e5+std::hypot(f.x,f.y) : 0); if (n.hours>1e20) n.hours=1e21; all.push(n); };
        for (int i=0;i<int(lines_.size());++i) for (int g=0;g<2;++g) for (int r=0;r<kRows;++r) push({0,i,g,r,deep*.3});
        while (!all.empty()) { auto n=all.top(); all.pop(); double go=0; if (n.hours<1e20) { go=place(front(n)); if (go<0) return; } n.s+=go>0 ? go : 4; push(n); }
    }
    /// The nearest place on a street: metres to its edge, and where.
    std::array<double,3> street(double x, double y) const { std::array<double,3> o{1e9,x,y}; const int a=index16(x), b=index16(y); for (int r=2;r<9 && o[0]>1e8;r+=3) for (int i=-r;i<=r;++i) for (int k=-r;k<=r;++k) if (const auto v=roads_.find({a+i,b+k}); v!=roads_.end()) for (int n:v->second) { const auto q=lines_[std::size_t(n)].near(x,y); if (q[0]-lines_[std::size_t(n)].wide*.5<o[0]) o={q[0]-lines_[std::size_t(n)].wide*.5,q[1],q[2]}; } return o; }
private:
    /// Where much of it is water they look farther out.
    static double wide(const Ground& ground, double far) { if (!ground) return far; constexpr int n=20; std::array<float,n*n> h{}; for (int k=0;k<3;++k) { ground(2*far/n,n,h.data()); int dry=0; for (float v:h) dry+=v==v; if (dry*1.8>n*n) break; far*=std::clamp(std::sqrt(n*n/(1.8*std::max(dry,1))),1.05,1.35); } return far; }
    struct Line { std::vector<std::array<double,2>> p; std::vector<double> at; double wide=3;
        std::array<double,4> on(double s) const { std::size_t i=std::size_t(std::upper_bound(at.begin(),at.end(),s)-at.begin()); i=std::clamp<std::size_t>(i,1,p.size()-1); const double L=at[i]-at[i-1], k=(s-at[i-1])/L, dx=(p[i][0]-p[i-1][0])/L, dy=(p[i][1]-p[i-1][1])/L; return {p[i-1][0]+dx*L*k,p[i-1][1]+dy*L*k,dx,dy}; }
        double far(double x, double y) const { return near(x,y)[0]; }
        std::array<double,3> near(double x, double y) const { std::array<double,3> b{1e18,x,y}; for (std::size_t i=0;i+1<p.size();++i) { const double dx=p[i+1][0]-p[i][0], dy=p[i+1][1]-p[i][1], k=std::clamp(((x-p[i][0])*dx+(y-p[i][1])*dy)/std::max(dx*dx+dy*dy,1e-9),0.,1.); const double u=p[i][0]+dx*k, v=p[i][1]+dy*k; if (const double d=std::hypot(u-x,v-y);d<b[0]) b={d,u,v}; } return b; } };
    uphill::Way way_; double reach_=28, cell_=10; int side_=kMost; std::vector<float> high_; std::vector<Line> lines_; std::map<std::pair<int,int>,std::vector<int>> roads_; lay::Town town_;
    std::size_t at(int i, int j) const { return std::size_t(j*side_+i); } int index(double v) const { return int(std::floor(v/cell_))+side_/2; } static int index16(double v) { return int(std::floor(v/16)); } static std::pair<int,int> key(double x, double y) { return {index16(x),index16(y)}; }
};
} // namespace genesis::world::abode
