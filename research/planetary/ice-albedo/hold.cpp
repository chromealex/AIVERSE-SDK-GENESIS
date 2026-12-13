#include "planetary/IceColumn.h"
#include <iostream>
#include <fstream>

using namespace aiverse::genesis::planetary;

static void measure(const IceColumn& x, int tick, const Boundary& b, int feedback, int pulse) {
    auto probe=x;
    probe.restartClock();
    int lo=1000, hi=0;
    for (int n=1;n<=256;++n) {
        // After the first 32 iterations the same unperturbed boundary applies to all.
        probe.step(b, feedback, 15+(n<=32 ? pulse : 0));
        const auto& p=probe.planet;
        if (n>192) {
            lo=std::min(lo,p.ice.icePermille);
            hi=std::max(hi,p.ice.icePermille);
        }
        if (n==1 || n==32 || n==128 || n==256)
            std::cout << tick << ',' << feedback << ',' << pulse << ',' << n << ','
                      << p.ice.icePermille << ',' << p.albedoUsed << ',' << p.absorbedPermille << ','
                      << p.regional.meanMilliK << ',' << p.regional.oceanMilliK[14] << ','
                      << p.regional.liquidPermille << ',' << (n==256 ? lo : -1) << ','
                      << (n==256 ? hi : -1) << '\n';
    }
}

int main(int argc, char** argv) {
    if (argc!=3) return 2;
    std::ofstream effect(argv[2]);
    effect << "albedoUsed,absorbedPermille,emissionMilliK,greenhouseMilliK,meanMilliK,region47MilliK,icePermille,liquidPermille\n";
    std::ofstream exitTest(argv[1]);
    exitTest << "holdFlux,holdAir,holdMap,firstWet,firstWet47,lastIcePermille,lastMeanMilliK,last47MilliK\n";
    std::array<Boundary,513> history{};
    IceColumn at55;
    std::cout << "boundaryTick,feedbackPermille,pulseK,iteration,icePermille,albedoUsed,absorbedPermille,"
                 "meanMilliK,region47MilliK,liquidPermille,tailMinIce,tailMaxIce\n";
    for (int f:{0,500,1000}) {
        IceColumn column;
        for (int i=0;i<=512;++i) {
            Boundary b;
            int mean, local, ice, liquid, alb, absorbed;
            if (!(std::cin >> b.fluxPermille >> b.pressurePa >> b.openingAirMmol >> b.residualMilliK
                           >> b.map.albedoOffsetPermille >> mean >> local >> ice >> liquid >> alb >> absorbed)) return 2;
            for (auto& mask:b.map.rows) if (!(std::cin >> mask)) return 2;
            if (f==1000 && i==55) {
                for (int albedo:{290,485,529}) {
                    auto x=column;
                    x.planet.ice.albedoPermille=albedo;
                    x.step(b,f);
                    const auto& p=x.planet;
                    effect << p.albedoUsed << ',' << p.absorbedPermille << ',' << p.emissionMilliK
                           << ',' << p.greenhouseMilliK << ',' << p.regional.meanMilliK << ','
                           << p.regional.oceanMilliK[14] << ',' << p.ice.icePermille << ','
                           << p.regional.liquidPermille << '\n';
                }
            }
            column.step(b,f);
            const auto& h=column.planet;
            if (h.regional.meanMilliK!=mean || h.regional.oceanMilliK[14]!=local ||
                h.ice.icePermille!=ice || h.regional.liquidPermille!=liquid ||
                h.albedoUsed!=alb || h.absorbedPermille!=absorbed) {
                std::cerr << "Replay mismatch at " << f << " / " << i << '\n';
                return 3;
            }
            if (f==1000) {
                history[i]=b;
                if (i==55) at55=column;
            }
            if (f==1000 && (i==50 || i==54 || i==55 || i==64 || i==200 || i==400 ||
                            i==468 || i==469 || i==496 || i==512))
                for (int feedback:{0,500,1000})
                    for (int pulse:{0,10,20,40}) measure(column,i,b,feedback,pulse);
        }
    }
    for (int mask=0;mask<8;++mask) {
        auto x=at55;
        int wet=-1, local=-1;
        for (int t=56;t<=512;++t) {
            auto b=history[t];
            if (mask&1) b.fluxPermille=history[55].fluxPermille;
            if (mask&2) b.openingAirMmol=history[55].openingAirMmol;
            if (mask&4) b.map=history[55].map;
            x.step(b,1000);
            const auto& r=x.planet.regional;
            for (int j=0;j<32 && wet<0;++j) {
                const int land=std::popcount(b.map.rows[j]);
                if ((land && r.landLiquidPermille[j]) || (land<64 && r.oceanLiquidPermille[j]))
                    wet=t;
            }
            if (r.oceanLiquidPermille[14] && local<0) local=t;
        }
        const auto& r=x.planet.regional;
        exitTest << (mask&1) << ',' << ((mask>>1)&1) << ',' << ((mask>>2)&1) << ','
                 << wet << ',' << local << ',' << r.icePermille << ',' << r.meanMilliK << ','
                 << r.oceanMilliK[14] << '\n';
    }
    exitTest.close();
    effect.close();
    if (!effect || !exitTest) return 4;
}
