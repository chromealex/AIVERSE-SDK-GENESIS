// Measured heights of the Moon and of Mars (examples/planet/MoonHeights.h): known places, no steps at the borders of pieces, levels and
// landing places, slopes that agree with the heights. Pieces come unpacked in one file: tests/planet_moon_heights.py.
#include "../examples/planet/MoonHeights.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

using namespace genesis::planet;
namespace {
int bad=0;
void check(bool ok, const char* what, double v) { if (!ok) { ++bad; std::fprintf(stderr,"FAILED %s: %g\n",what,v); } }
std::vector<char> bytes(const std::string& p) { std::ifstream f(p,std::ios::binary); return {(std::istreambuf_iterator<char>(f)),{}}; }
}
int main(int argc, char** argv) {
    if (argc<3) return 2;
    const auto json=bytes(argv[1]), raw=bytes(argv[2]); MoonHeights m(4000); check(m.open({json.data(),json.size()}),"the list of pieces opens",double(json.size()));
    const bool mars=argc>3; const double R=mars ? 3389500 : 1737400;
    constexpr std::size_t one=2*65536; check(raw.size()==one*std::size_t(m.pieces()),"every piece is there",double(raw.size())); if (bad) return 1;
    const auto piece=[&](int k) { return std::span(reinterpret_cast<const std::uint8_t*>(raw.data())+one*std::size_t(k),one); };
    MoonHeights empty(4000); empty.open({json.data(),json.size()}); Survey::Place q; check(!empty.at(direction(0,0),100,q),"nothing at hand, nothing told",0);
    // wants() names everything a tile takes, at the poles and at the seam too.
    for (const auto& [la,lo]:{std::pair{0.,179.99},{89.9,10.},{-89.9,-100.},{.674,23.473},{25.8,30.9},{-69.37,32.32}}) for (int level=9;level<=19;level+=2) {
        double a=0, b=0; const int f=faceOf(direction(la,lo),a,b); const double s=std::ldexp(2.0,-level); const Tile t{f,level,std::int32_t((a+1)/s),std::int32_t((b+1)/s)};
        MoonHeights h(4000); h.open({json.data(),json.size()}); for (const int k:h.wants(t,128)) check(h.piece(k,piece(k)),"a piece opens",k);
        check(h.wants(t,128).empty(),"asked once",la); int lost=0; const double step=t.side(R)/128;
        if (h.spacing(step)>0) for (int j=-1;j<=129;++j) for (int i=-1;i<=129;++i) lost+=!h.at(t.at(i/128.,j/128.),step,q);
        check(!lost,"points of a tile without a height",lost);
    }
    for (int k=0;k<m.pieces();++k) m.piece(k,piece(k));
    const auto height=[&](double la, double lo, double step) { return m.at(direction(la,lo),step,q) ? q.height : 1e9; };
    const auto line=[&](Vec from, Vec to, double step, const char* what) {
        const double way=length(to-from)*R; const int n=std::min(200000,int(way/5)); double last=0, turn=0, wrong=0;
        for (int i=0;i<=n;++i) { const Vec d=normalize(from+(to-from)*(double(i)/n)); if (!m.at(d,step,q)) { check(false,"a hole",i); return; }
            if (i) { turn=std::max(turn,std::fabs(q.height-last)/(way/n));
                if (std::isfinite(q.east)) { const Vec e=normalize({d.z+1e-9,0,-d.x}), nn=cross(d,e); Survey::Place a, b; const double w=2/R; m.at(normalize(d+e*w),step,a); m.at(normalize(d-e*w),step,b); wrong=std::max(wrong,std::fabs((a.height-b.height)/4-q.east)); m.at(normalize(d+nn*w),step,a); m.at(normalize(d-nn*w),step,b); wrong=std::max(wrong,std::fabs((a.height-b.height)/4-q.north)); } }
            last=q.height; }
        check(turn<1.6,what,turn); check(wrong<.03,"the slope agrees",wrong);
    };
    if (mars) {                                      // Viking 1, Curiosity and Perseverance; the summit of Olympus Mons and the floor of Hellas; the overlapping pieces of the mesa country
        for (const auto& [la,lo,h]:{std::array{22.27,-47.95,-3627.},{-4.589,137.442,-4501.},{18.444,77.451,-2570.}}) check(std::fabs(height(la,lo,1)-h)<60,"height of a landing place",height(la,lo,1));
        double low=0, high=0; for (double la=-36;la<-29;la+=.05) for (double lo=58;lo<66;lo+=.05) low=std::min(low,height(la,lo,100)); for (double la=17;la<20;la+=.03) for (double lo=-135;lo<-132;lo+=.03) high=std::max(high,height(la,lo,100));
        check(low<-8000 && low>-8300,"Hellas",low); check(high>21000 && high<21400,"Olympus Mons",high);
        line(direction(43.7,30),direction(43.7,40),30,"no step between overlapping pieces"); line(direction(38,41),direction(47,41),30,"no step between overlapping pieces, northwards"); line(direction(34,30),direction(37,30),30,"no step into the country");
        m.at(direction(43.7645,40.9061),3,q); check(q.spacing<470,"the mesa country is measured finely",q.spacing);
        m.at(direction(18.65,-133.8),100,q); check(q.spacing<240,"Olympus Mons is measured finely",q.spacing);
        line(direction(18.6,-141.5),direction(18.6,-126.5),30,"no step over Olympus Mons"); line(direction(11,-134),direction(27,-134),30,"no step over Olympus Mons, northwards");
        // The canyons, whose pieces lie in a file of their own: the floor and the northern rim of Coprates Chasma, no step where the fine pieces end on the plateau.
        check(m.file(0).empty() && m.file(m.heights()-1)=="canyons.bin" && m.file(m.pieces()-1)=="canyons.bin" && m.file(m.heights()).empty(),"the canyons have their own file",m.heights());
        check(height(-12.08,-66,100)<-4500 && height(-10,-66,100)>5000,"Coprates Chasma is ten kilometres deep",height(-10,-66,100)-height(-12.08,-66,100)); check(q.spacing>0 && m.at(direction(-11.2,-66),50,q) && q.spacing<240,"its walls are measured finely",q.spacing);
        line(direction(-8,-66),direction(-16,-66),30,"no step across Coprates Chasma"); line(direction(-13,-109),direction(-13,-95),30,"no step into the canyons from the west");
        { double most=0, least=0, jump=0, before=0; for (double la=-15;la<-8;la+=1e-4) { m.at(direction(la,-66),50,q); most=std::max(most,q.over); least=std::min(least,q.over); if (la>-15) jump=std::max(jump,std::fabs(q.over-before)); before=q.over; }
          check(most>150 && least<-150,"spurs stand over the wide mesh, hollows lie under it",most); check(jump<16,"and nothing jumps between them",jump); m.at(direction(-30,-150),50,q); check(q.over==0,"where there is one mesh nothing does",q.over); }
        // What the cameras saw: the map keeps its brightness, the flanks of Olympus Mons have their flows, nothing jumps from level to level or at a rim.
        check(m.toned() && m.pieces()>m.heights(),"the pictures are there",m.pieces());
        const auto seen=[&](double south, double west, double side, double step, double& mean, double& spread) {
            double a=0, b=0; const int n=240; for (int j=0;j<n;++j) for (int i=0;i<n;++i) { const double t=m.tone(direction(south+side*j/n,west+side*i/n),step); a+=t; b+=t*t; }
            mean=a/n/n; spread=std::sqrt(std::max(0.,b/n/n-mean*mean));
        };
        double mean, spread; for (const auto& [la,lo]:{std::pair{19.5,-136.},{5.,68.},{-14.,-70.},{-45.,-60.}}) for (const double step:{100.,900.,3000.}) { seen(la,lo,3,step,mean,spread); check(std::fabs(mean-1)<.03,"the map keeps its brightness",mean); }
        seen(19.5,-136,1,200,mean,spread); check(spread>.04 && spread<.2,"flows on the flank of Olympus Mons",spread);
        double jump=0; for (const auto& [la,lo]:{std::pair{20.31,-135.7},{18.2,-131.},{8.,69.}}) { double before=m.tone(direction(la,lo),60); for (double s=60;s<9200;s*=1.002) { const double t=m.tone(direction(la,lo),s); jump=std::max(jump,std::fabs(t-before)); before=t; } } check(jump<.01,"no jump of the tone from level to level",jump);
        jump=0; for (const double la:{25.2,13.1}) { double before=1; for (double lo=-142;lo<-126;lo+=1e-4) { const double t=m.tone(direction(la,lo),200); if (lo>-142) jump=std::max(jump,std::fabs(t-before)); before=t; } } check(jump<.03,"no step of the tone",jump);
        check(m.tone(direction(20,-135),9500)==1,"a coarse mesh has the map alone",0);
        if (!bad) std::printf("mars heights: ok, %d pieces, %.0f to %.0f m\n",m.pieces(),low,high);
        return bad!=0;
    }
    // Apollo 11, 15 and 17 by the laser reflectors and the radio of the crews (Davies and Colvin 2000); the deepest and the highest place.
    for (const auto& [la,lo,h]:{std::array{.67416,23.47314,-1928.},{26.13222,3.63386,-1924.},{20.1911,30.7723,-2627.}}) check(std::fabs(height(la,lo,1)-h)<25,"height of a landing place",height(la,lo,1));
    double low=0, high=0; for (double la=-72;la<-68;la+=.03) for (double lo=-175;lo<-168;lo+=.05) low=std::min(low,height(la,lo,100)); for (double la=4;la<7;la+=.03) for (double lo=-160;lo<-156;lo+=.03) high=std::max(high,height(la,lo,100));
    check(low<-8900 && low>-9200,"Antoniadi, the deepest",low); check(high>10600 && high<10900,"the highest",high);
    // Smooth along lines over the seam, the poles and the rim of a place; the slope told is the slope there is.
    line(direction(10,179.6),direction(10,-179.6),30,"no step at the seam"); line(direction(89.7,0),direction(89.7,180),30,"no step at the pole");
    line(direction(26.13,2.9),direction(26.13,4.4),30,"no step into a landing place"); line(direction(-20,-60),direction(-20,-52),1500,"no step between pieces");
    double jump=0, before=height(26.1,3.7,100); for (double s=100;s<8900;s*=1.002) { const double h=height(26.1,3.7,s); jump=std::max(jump,std::fabs(h-before)); before=h; } check(jump<8,"no jump from level to level",jump);
    if (!bad) std::printf("moon heights: ok, %d pieces, %.0f to %.0f m\n",m.pieces(),low,high);
    return bad!=0;
}
