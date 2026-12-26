#pragma once
// The outline of a thing from its side, out of the very triangles that are drawn, for a drawing of it beside a person (examples/site/beside.js). A black and white picture of kSide squared
// that fills the box of the thing; the box is kept apart, in the units of the model. No renderer.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace genesis::world {

class Outline {
public:
    static constexpr int kSide=96;
    double left=0, right=0, low=0, high=0;                  // the box: along the ground, and up
    bool empty() const { return bits_.empty(); }
    double wide() const { return right-left; }
    double tall() const { return high-low; }
    /// at(i): the i-th corner of `count`, three to a triangle: along the ground, and up. Below `floor` nothing counts.
    template<class At> static Outline of(std::size_t count, const At& at, double floor=-1e300) {
        Outline o; o.left=o.low=1e300; o.right=o.high=-1e300; count-=count%3;
        for (std::size_t i=0;i<count;++i) { const std::array<double,2> p=at(i); if (!std::isfinite(p[0]+p[1])) return {}; o.left=std::min(o.left,p[0]); o.right=std::max(o.right,p[0]); o.low=std::min(o.low,std::max(p[1],floor)); o.high=std::max(o.high,p[1]); }
        if (!(o.right>o.left) || !(o.high>o.low)) return {}; o.bits_.assign(std::size_t(kSide)*kSide,0); const double sx=kSide/o.wide(), sy=kSide/o.tall();
        for (std::size_t i=0;i<count;i+=3) {
            double x[3], y[3]; for (std::size_t k=0;k<3;++k) { const auto p=at(i+k); x[k]=(p[0]-o.left)*sx; y[k]=(o.high-p[1])*sy; }
            const int y0=std::max(int(std::floor(std::min({y[0],y[1],y[2]}))),0), y1=std::min(int(std::floor(std::max({y[0],y[1],y[2]}))),kSide-1);
            for (int r=y0;r<=y1;++r) {      // the part of the row that the triangle has anywhere between its upper and its lower edge: a leg thinner than a cell stays whole
                double a=1e300, b=-1e300; const double t0=r, t1=r+1; for (int k=0;k<3;++k) { const int n=(k+1)%3; if (y[k]>=t0 && y[k]<=t1) { a=std::min(a,x[k]); b=std::max(b,x[k]); }
                    for (const double t:{t0,t1}) if ((y[k]-t)*(y[n]-t)<0) { const double q=x[k]+(x[n]-x[k])*(t-y[k])/(y[n]-y[k]); a=std::min(a,q); b=std::max(b,q); } }
                if (b<a) continue; for (int c=std::clamp(int(a),0,kSide-1), e=std::clamp(int(b),0,kSide-1);c<=e;++c) o.bits_[std::size_t(r*kSide+c)]=1; } }
        return o;
    }
    /// Is a point of its plane inside of the outline, or within `near` of it?
    bool covers(double x, double y, double near=0) const {
        if (empty()) return false; const double sx=kSide/wide(), sy=kSide/tall(); const auto cell=[](double v) { return int(std::floor(std::clamp(v,-1e6,1e6))); };
        const int c0=std::max(cell((x-near-left)*sx),0), c1=std::min(cell((x+near-left)*sx),kSide-1), r0=std::max(cell((high-y-near)*sy),0), r1=std::min(cell((high-y+near)*sy),kSide-1);
        for (int r=r0;r<=r1;++r) for (int c=c0;c<=c1;++c) if (bits_[std::size_t(r*kSide+c)]) return true;
        return false;
    }
    /// Rows from the top, four cells to a digit of 16.
    std::string text() const { std::string s; s.reserve(bits_.size()/4); for (std::size_t i=0;i+3<bits_.size();i+=4) s+="0123456789abcdef"[bits_[i]*8+bits_[i+1]*4+bits_[i+2]*2+bits_[i+3]]; return s; }
private:
    std::vector<std::uint8_t> bits_;
};

} // namespace genesis::world
