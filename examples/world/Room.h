#pragma once
// The room a body takes over the ground, so that no two animals stand in one another: a row of discs along it, measured on its model in all its poses
// (Herd.h), and how far the head reaches in a fight. The herds keep these discs apart (Habits.h, Fauna.h). No renderer.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace genesis::world {

struct Room {
    struct Disc { float at=0, wide=0; };        // metres before the place it stands on, and round there
    /// calm: whatever it does with its head before it; swung: the neck thrown to a side, as when it looks round or grooms its flank.
    struct Row { std::array<Disc,12> discs{}; int n=0; float around=0; } calm, swung;
    float fore=0, butt=0;                       // metres from its place to the foremost point of it in a fight: whatever it does; with the head down
    float low=0, high=0;                        // metres, of who flies, with the whole stroke of its wings
    /// Kilograms such a body weighs, by its length and its width from end to end, within a factor of 1.7 for nine kinds from a gazelle to an elephant (the widest
    /// place alone would not do: it is the shield of a Triceratops, the horns of a gazelle). The size of the animal counts in the third power.
    double mass() const { double wide=0; for (int i=0;i<calm.n;++i) { const double w=2*calm.discs[std::size_t(i)].wide; wide+=w*w/calm.n; } return std::max(.05,245*2*calm.around*wide); }
    float wheel=0;                              // metres from the middle of what rolls to the ground: the whole body, or nuts under it (Rolling.h); 0: it does not roll
    /// Metres from its middle line to its side where it is widest.
    double widest() const { double w=0; for (int i=0;i<calm.n;++i) w=std::max(w,double(calm.discs[std::size_t(i)].wide)); return w; }
    bool known=false;                           // measured, not guessed
    bool open=false;                            // others walk through it: stalks that give way

    static void close(Row& r) { r.around=0; for (int i=0;i<r.n;++i) r.around=std::max(r.around,std::fabs(r.discs[std::size_t(i)].at)+r.discs[std::size_t(i)].wide); }
    /// Before the model is here: a trunk of the usual build.
    static Room guess(double length, double tall) {
        Room o; for (auto* r:{&o.calm,&o.swung}) { r->n=6; for (int i=0;i<6;++i) { const double f=(i+.5)/6-.5; r->discs[std::size_t(i)]={float(f*length),float(length*(i==0 || i==5 ? .085 : .13))}; } if (r==&o.swung) for (int i=4;i<6;++i) r->discs[std::size_t(i)].wide=float(length*.24); close(*r); }
        o.fore=float(length*.5); o.butt=float(length*.47); o.low=float(-.5*tall); o.high=float(.5*tall); return o;
    }
    /// From points of the body, x to the side and z fore, metres.
    template<class Points> static void lay(Row& r, const Points& points) {
        double lo=1e9, hi=-1e9, wide=0; for (const auto& p:points) { lo=std::min(lo,double(p[1])); hi=std::max(hi,double(p[1])); wide=std::max(wide,std::fabs(double(p[0]))); } r={}; if (hi<=lo) { close(r); return; }
        const int n=std::clamp(int(std::ceil((hi-lo)/std::max(.7*wide,1e-6))),1,int(r.discs.size())); const double step=(hi-lo)/n; std::array<double,12> far{}; r.n=n;
        for (const auto& p:points) { auto& f=far[std::size_t(std::min(n-1,int((p[1]-lo)/step)))]; f=std::max(f,std::fabs(double(p[0]))); }
        for (int i=0;i<n;++i) r.discs[std::size_t(i)]={float(lo+step*(i+.5)),float(std::max(far[std::size_t(i)],step*.5)*1.03)}; close(r);
    }
};

/// Somebody in his place: on a plane, yaw from y towards x.
struct Stand { double x=0, y=0, yaw=0, size=1; const Room::Row* row=nullptr; };

/// Metres between two bodies, below 0: one in the other. Past `enough` it is not worked out.
inline double apart(const Stand& a, const Stand& b, double enough=1e9) {
    if (!a.row || !b.row || !a.row->n || !b.row->n) return 1e9;
    const double dx=b.x-a.x, dy=b.y-a.y, least=std::sqrt(dx*dx+dy*dy)-a.row->around*a.size-b.row->around*b.size; if (least>enough) return least;
    const double sa=std::sin(a.yaw)*a.size, ca=std::cos(a.yaw)*a.size, sb=std::sin(b.yaw)*b.size, cb=std::cos(b.yaw)*b.size; double best=1e9;
    for (int i=0;i<a.row->n;++i) { const auto& p=a.row->discs[std::size_t(i)]; for (int j=0;j<b.row->n;++j) { const auto& q=b.row->discs[std::size_t(j)]; const double x=dx+sb*q.at-sa*p.at, y=dy+cb*q.at-ca*p.at; best=std::min(best,std::sqrt(x*x+y*y)-p.wide*a.size-q.wide*b.size); } }
    return best;
}

} // namespace genesis::world
