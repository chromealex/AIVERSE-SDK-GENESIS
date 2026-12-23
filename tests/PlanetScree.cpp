// Stones on the ground of any body (examples/planet/Scree.h): they stand on the ground, the same ones every time, few in
// sand, none in shallow water and few on the bed of the deep, every level half the size of the one above.
#include "../examples/planet/Drifts.h"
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
struct Ball : Surface {
    double r, wave; Cover cover; double level;
    Ball(double r,double wave,Cover c,double level=-1e30) : r(r), wave(wave), cover(c), level(level) {}
    double radius() const override { return r; }
    double height(Vec d,double) const override { return wave*std::sin(d.x*r/(wave*20+1))*std::cos(d.z*r/(wave*20+1)); }
    double sea() const override { return level; }
    void fill(const Tile& t,int n,double* h,Cover* c) const override {
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); *c++=cover; }
    }
};
/// Steps a metre high with upright sides, narrower than the lattice of the larger stones sees.
struct Stairs final : Surface {
    double radius() const override { return 6.05e6; }
    double height(Vec d,double) const override { const double x=d.x*6.05e6/1.7; return .5*std::clamp((std::fabs(x-std::floor(x)-.5)-.25)*40,-1.,1.); }
    double sea() const override { return -1e30; }
    void fill(const Tile& t,int n,double* h,Cover* c) const override {
        Cover rock; rock.rock=255;
        for (int j=-1;j<=n+1;++j) for (int i=-1;i<=n+1;++i) { *h++=height(t.at(double(i)/n,double(j)/n),1); *c++=rock; }
    }
};
} // namespace

int main() {
    {   // Under every small stone the ground is whole: no side of it hangs over an edge.
        const Stairs stairs;
        double hangs=0;
        std::size_t count=0;
        for (int l=Scree::last(6.05e6)-2;l<=Scree::last(6.05e6);++l) {
            const auto at=std::int32_t(std::ldexp(.37,l));
            Vec middle;
            for (const auto& s : Scree::scatter(stairs,Tile{2,l,at,at},middle)) {
                const Vec p=middle+Vec{s.at[0],s.at[1],s.at[2]}, d=normalize(p), e=normalize(cross(d,Vec{0,1,0})), n=cross(d,e);
                double low=1e9;
                for (int k=0;k<16;++k) low=std::min(low,stairs.height(normalize(d+(e*std::cos(k*.3927)+n*std::sin(k*.3927))*(s.size*.6/6.05e6)),.01));
                hangs=std::max(hangs,(length(p)-6.05e6-low)/s.size); ++count;
            }
        }
        check(count>300,"stones between the edges",double(count));
        check(hangs<.8,"no stone hangs over an edge, in its radii",hangs);
    }
    Cover rock; rock.rock=255; rock.color[0]=120; rock.color[1]=110; rock.color[2]=100;
    Cover sand=rock; sand.rock=0; sand.sand=255;
    Cover snow=rock; snow.snow=255;
    {   // The bed of the deep has stones of its own, half sunk in mud; nodules only from about four kilometres down, and in fields.
        const double R=6.371e6; const Ball land(R,2,rock), slope(R,2,sand,2000), plain(R,2,sand,5000);
        std::size_t dry=0, few=0, ore=0, stones=0, early=0; double high=-1e9;
        for (int l=Scree::last(R)-3;l<=Scree::last(R);++l) for (int k=0;k<24;++k) {
            const Tile t{2,l,std::int32_t(std::ldexp(.31+.02*k,l)),std::int32_t(std::ldexp(.4,l))}; Vec middle;
            dry+=Scree::scatter(land,t,middle).size();
            for (const auto& s : Scree::scatter(slope,t,middle)) { ++few; early+=s.green==255; }
            for (const auto& s : Scree::scatter(plain,t,middle)) { ++(s.green==255 ? ore : stones); high=std::max(high,length(middle+Vec{s.at[0],s.at[1],s.at[2]})-R); }
        }
        check(few>0 && few<dry/4,"far fewer stones in the mud of the deep than on bare rock",double(few));
        check(early==0,"no nodules at two kilometres",double(early));
        check(ore>stones,"nodules on the plain",double(ore));
        check(high<4,"they lie on the bed",high);
    }
    for (const double R : {262.5,2.6e5,1.7374e6,6.371e6}) {
        const Ball ball(R,2,rock), dunes(R,2,sand), white(R,2,snow), wet(R,2,rock,50), shore(R,2,rock,0);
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
            check(Scree::scatter(wet,t,middle).empty(),"none in shallow water",l);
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
    {   // Rubble in swarms, drifts round its larger stones.
        constexpr double R=3.389e6;
        constexpr int n=64;
        Cover soil=rock; soil.rock=0;
        const Drifts mars(std::make_unique<Ball>(R,.2,soil),true);
        const int l=Scree::last(R)-1;
        int most=0, least=1<<20;
        double off=0;
        for (int k=0;k<60;++k) {
            Vec middle;
            const auto at=std::int32_t(std::ldexp(.37,l));
            const auto all=Scree::scatter(mars,Tile{2,l,at+k*11,at},middle);
            most=std::max(most,int(all.size())); least=std::min(least,int(all.size()));
            for (const auto& s : all) { const Vec p=middle+Vec{s.at[0],s.at[1],s.at[2]}; off=std::max(off,std::fabs(length(p)-R-mars.height(normalize(p),.02))/s.size); }
        }
        check(most>500,"stones in a swarm",most);
        check(least<150,"bare ground between swarms",least);
        check(off<1.3,"no stone hangs or is buried in a drift, in its radii",off);
        // Tiles meet, and what the camera and the stones feel is what is drawn.
        double gap=0, apart=0, high=0;
        for (int level : {19,21,24}) for (int k=0;k<6;++k) {
            const auto at=std::int32_t(std::ldexp(.37,level));
            const Tile a{2,level,at+k*3,at}, b{2,level,a.x+1,at};
            constexpr int w=n+3;
            std::vector<double> A(w*w), B(w*w), bare(w*w); std::vector<Cover> c(w*w);
            mars.fill(a,n,A.data(),c.data()); mars.fill(b,n,B.data(),c.data()); mars.land().fill(a,n,bare.data(),c.data());
            for (int j=0;j<=n;++j) gap=std::max(gap,std::fabs(A[std::size_t((j+1)*w+n+1)]-B[std::size_t((j+1)*w+1)]));
            for (std::size_t i=0;i<A.size();++i) high=std::max(high,A[i]-bare[i]);
            const double step=a.side(R)/n;
            for (int j=0;j<=n;j+=5) for (int i=0;i<=n;i+=5) apart=std::max(apart,std::fabs(mars.height(a.at(double(i)/n,double(j)/n),step)-A[std::size_t((j+1)*w+i+1)]));
        }
        check(gap==0,"tiles meet across drifts",gap);
        check(apart<1e-6,"the height felt is the height drawn",apart);
        check(high>.1 && high<2,"drifts, metres",high);
    }
    {   // Titan: rounded cobbles up to a size, hardly a block above it.
        struct Stream : Ball { using Ball::Ball; double cobbles() const override { return .075; } };
        constexpr double R=2.5747e6;
        Cover soil=rock; soil.rock=0;
        const Drifts titan(std::make_unique<Stream>(R,.2,soil),true);
        int broken=0, large=0, small=0;
        for (int l=Scree::first(R);l<=Scree::last(R);++l) for (int k=0;k<20;++k) {
            Vec middle; const auto at=std::int32_t(std::ldexp(.37,l));
            for (const auto& s : Scree::scatter(titan,Tile{2,l,at+k,at},middle)) { broken+=s.kind%12<4 || s.kind%12>7; (s.size>.18 ? large : small)++; }
        }
        check(broken==0,"every stone of a stream is rounded",broken);
        check(large*8<small,"blocks among cobbles",double(large)/std::max(small,1));
    }
    if (!failures) std::puts("planet scree: ok");
    return failures ? 1 : 0;
}
