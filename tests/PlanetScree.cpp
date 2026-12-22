// Stones on the ground of any body (examples/planet/Scree.h): they stand on the ground, the same ones every time, few in
// sand and none in the sea, every level half the size of the one above.
#include "../examples/planet/Scree.h"
#include <cstdio>
#include <cstring>

using namespace genesis::planet;
namespace {
int failures=0;
void check(bool ok,const char* what,double value) {
    if (ok) return;
    ++failures;
    std::fprintf(stderr,"FAILED %s: %g\n",what,value);
}
/// A wavy ball of one kind of ground, half of it under the sea if asked.
struct Ball final : Surface {
    double r, wave; Cover cover; double level;
    Ball(double r,double wave,Cover c,double level=-1e30) : r(r), wave(wave), cover(c), level(level) {}
    double radius() const override { return r; }
    double height(Vec d,double) const override { return wave*std::sin(d.x*r/(wave*20+1))*std::cos(d.z*r/(wave*20+1)); }
    double sea() const override { return level; }
    void fill(const Tile& t,int n,double* h,Cover* c) const override {
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); *c++=cover; }
    }
};
} // namespace

int main() {
    Cover rock; rock.rock=255; rock.color[0]=120; rock.color[1]=110; rock.color[2]=100;
    Cover sand=rock; sand.rock=0; sand.sand=255;
    Cover snow=rock; snow.snow=255;
    for (const double R : {262.5,2.6e5,1.7374e6,6.371e6}) {
        const Ball ball(R,2,rock), dunes(R,2,sand), white(R,2,snow), wet(R,2,rock,1e3), shore(R,2,rock,0);
        const int first=Scree::first(R), last=Scree::last(R);
        check(first<last && last<=30,"levels with stones",last-first);
        double before=0;
        for (int l=first;l<=last;++l) {
            const auto at=std::int32_t(std::ldexp(.37,l));
            const Tile t{2,l,at,at};
            Vec middle, again;
            const auto all=Scree::scatter(ball,t,middle), twice=Scree::scatter(ball,t,again);
            check(all.size()==twice.size() && !std::memcmp(all.data(),twice.data(),all.size()*sizeof(Stone)),"the same stones every time",l);
            check(all.size()>500 && all.size()<=Scree::kSide*Scree::kSide,"stones on rock",double(all.size()));
            check(Scree::scatter(dunes,t,middle).size()*5<all.size(),"few in sand",l);
            check(Scree::scatter(white,t,middle).empty(),"none in snow",l);
            check(Scree::scatter(wet,t,middle).empty(),"none in the sea",l);
            double large=0, off=0, turn=0;
            for (const auto& s : all) {
                const Vec p=again+Vec{s.at[0],s.at[1],s.at[2]}, d=normalize(p);
                large=std::max(large,double(s.size));
                off=std::max(off,std::fabs(length(p)-R-ball.height(d,.02))/s.size);
                double q=0; for (const auto e : s.turn) q+=e/32767.*(e/32767.);
                turn=std::max(turn,std::fabs(q-1));
            }
            check(off<1,"no stone hangs or is buried, in its radii",off);
            check(turn<1e-3,"a turn is a turn",turn);
            if (before>0) check(std::fabs(large/before-.5)<.05,"every level half the size",large/before);
            before=large;
            for (const auto& s : Scree::scatter(shore,t,middle)) if (length(middle+Vec{s.at[0],s.at[1],s.at[2]})<R-s.size) { check(false,"stones only above the sea",l); break; }
        }
        check(before>.004 && before<.015,"smallest stones, metres",before);
    }
    if (!failures) std::puts("planet scree: ok");
    return failures ? 1 : 0;
}
