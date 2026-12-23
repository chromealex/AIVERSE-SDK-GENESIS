#pragma once
// Great bridges whose height is known. Part of Town.h by way of Bridges.h.
//
// The map says of a road which stretch of it is a bridge in shares of its whole length; a tile that cuts the road no longer knows them, and the
// longest bridges of all were laid on the bed of the sea. For the bridges below the line and the height above the sea are written down: what runs
// along that line is a bridge (`Road::known`) and Decks takes the height from here. Piers, towers, cables and lamps belong to a model of
// Landmarks.h, whose deck must follow the same line.
namespace genesis::town {
/// s: metres along the bridge from its middle; o: from there to the middle of its deck, to the right of who looks along s; high: metres above the sea.
struct SpanKnot { double s, o, high; };
/// bearing: of growing s, degrees from north, clockwise. Beside `loop` the walks go round something and may run across. wheels, feet: how wide a carriageway and a walk are; lane, walk: how far from the middle.
struct Span_ { const char* name; double lat, lon, bearing; const SpanKnot* knots; std::size_t count; double half, loop, wheels, feet, lane, walk; };
namespace detail {
// The Golden Gate: towers 1284 m apart, 227 m high, 152 m of them above the roadway. Line from the map; the height at the towers follows from those numbers, between them by eye.
inline constexpr SpanKnot kGoldenGate[]={{-1416,65,71.4},{-1384,49,71.1},{-1359,35,70.8},{-1330,21,70.5},{-1287,9,70},{-1257,3.5,69.7},{-1228,1,69.4},{-1180,0,69},{-985,0,68.5},{-642,0,75},{-480,0,76.9},{-320,0,78.3},{-160,0,79.2},{0,0,79.5},{160,0,79.2},{320,0,78.3},{480,0,76.9},{642,0,75},{985,0,68.5},{1143,0,63.8},{1168,-2,63},{1191,-6.3,62.3},{1219,-14,61.4},{1245,-24,60.5},{1286,-43,59},{1321,-64,57.4}};
}
inline constexpr Span_ kSpans[]={{"goldengate",37.8197584,-122.4785601,174.7151,detail::kGoldenGate,std::size(detail::kGoldenGate),22,642,9.3,2.6,4.65,11.75}};

namespace detail {
/// A bridge as one cell sees it.
class Surveyed {
public:
    Surveyed(const Cell& c, const Span_& b) : b_(b) {
        const double n=std::ldexp(1.,c.z), turn=b.bearing*planet::kPi/180; x_=((b.lon+180)/360*n-c.x)*kUnit; y_=((.5-std::asinh(std::tan(b.lat*planet::kPi/180))/(2*planet::kPi))*n-c.y)*kUnit;
        unit_=kGirth*std::cos(b.lat*planet::kPi/180)/n/kUnit; sin_=std::sin(turn); cos_=std::cos(turn); }
    bool near() const { const double far=std::max(-b_.knots[0].s,b_.knots[b_.count-1].s)/unit_+kUnit*.02; return x_>-far && y_>-far && x_<kUnit+far && y_<kUnit+far; }
    /// The place in the bridge's own frame; `high` is the height of its deck there.
    SpanKnot at(double x, double y) const { x=(x-x_)*unit_; y=(y-y_)*unit_; const double s=x*sin_-y*cos_; return {s,x*cos_+y*sin_,middle(s).high}; }
    bool holds(double s) const { return s>=b_.knots[0].s && s<=b_.knots[b_.count-1].s; }
    SpanKnot middle(double s) const { std::size_t i=1; while (i+1<b_.count && b_.knots[i].s<s) ++i; const auto &a=b_.knots[i-1], &b=b_.knots[i]; const double t=std::clamp((s-a.s)/(b.s-a.s),0.,1.); return {s,a.o+(b.o-a.o)*t,a.high+(b.high-a.high)*t}; }
    /// Whether a stretch of a road lies on it: near its line and in its direction, not one that passes below.
    bool carries(Point p, Point q) const {
        const auto a=at(p.x,p.y), b=at(q.x,q.y); if (!holds(a.s) || !holds(b.s)) return false; const auto u=middle(a.s), v=middle(b.s); if (std::fabs(a.o-u.o)>b_.half || std::fabs(b.o-v.o)>b_.half) return false;
        if (std::fabs(std::fabs((a.s+b.s)*.5)-b_.loop)<14) return true; const double l=std::hypot(b.s-a.s,b.o-a.o), m=std::max(std::hypot(v.s-u.s,v.o-u.o),1e-6); return l<1e-6 || std::fabs((b.s-a.s)*(v.s-u.s)+(b.o-a.o)*(v.o-u.o))>.93*l*m; }
    /// A point of a road of the map moved sideways to where the bridge has its lanes, if it is not far off.
    Point laid(Point p, double lane) const { const auto a=at(p.x,p.y); const double o=a.o-middle(a.s).o, off=(o<0 ? -lane : lane)-o; return !holds(a.s) || std::fabs(off)>1.7 ? p : Point{std::int32_t(std::lround(p.x+off*cos_/unit_)),std::int32_t(std::lround(p.y+off*sin_/unit_))}; }
private:
    const Span_& b_; double x_, y_, unit_, sin_, cos_;
};
/// The height of a known bridge above the sea at a point of a cell.
inline double surveyed(const Cell& c, double x, double y) { double best=1e18, high=0; for (const auto& b:kSpans) { const Surveyed w(c,b); if (!w.near()) continue; const auto p=w.at(x,y), m=w.middle(p.s); const double d=std::fabs(p.o-m.o)+(w.holds(p.s) ? 0 : 1e6); if (d<best) best=d, high=p.high; } return high; }
}
/// Finds the roads of the known bridges, cuts them where the bridge ends and gives them the width that is there.
inline void survey(Cell& c) {
    if (c.z<14) return;
    for (const auto& b:kSpans) {
        const detail::Surveyed w(c,b); if (!w.near()) continue; std::vector<Road> all; all.reserve(c.roads.size()+8);
        for (auto& r:c.roads) {
            const bool wheels=r.way>=Motorway && r.way<=Primary && !r.link, feet=r.way>=Pedestrian && r.way<Steps; if (r.line.size()<2 || !(wheels || feet)) { all.push_back(std::move(r)); continue; }
            bool any=false; for (std::size_t i=1;i<r.line.size();++i) any|=w.carries(r.line[i-1],r.line[i]); if (!any) { all.push_back(std::move(r)); continue; }
            { std::vector<char> on(r.line.size(),0); for (std::size_t i=1;i<r.line.size();++i) if (w.carries(r.line[i-1],r.line[i])) on[i-1]=on[i]=1; for (std::size_t i=0;i<on.size();++i) if (on[i]) r.line[i]=w.laid(r.line[i],wheels ? b.lane : b.walk); }
            Road part=r; part.line.clear(); const auto end=[&] { if (part.line.size()>1) all.push_back(part); };
            for (std::size_t i=1;i<r.line.size();++i) { const bool on=w.carries(r.line[i-1],r.line[i]); if (part.line.empty() || part.known!=on) { end(); part=r; part.line={r.line[i-1]}; part.known=on; if (on) part.bridge=true, part.tunnel=part.ramp=false, part.wide=float(wheels ? b.wheels : b.feet); } part.line.push_back(r.line[i]); }
            end(); }
        c.roads=std::move(all); }
}
}
