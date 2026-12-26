// What one notices the world with (src/Senses.h), against beasts of the Earth: one set of prices for all of them. Radii of eyes: half the length of the ball
// (Howland, Merola & Basarab 2004; Heard-Booth & Kirk 2012). Then other light, other air and water: every organ must go the way its reason says.
#include "../src/Senses.h"
#include <cstdio>
#include <string>
using namespace aiverse::genesis::senses;
static int failed=0;
#define CHECK(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); ++failed; } } while (0)

int main() {
    Site land; Site wood=land, open=land, hot=land, sea=land; wood.trees=.8; open.trees=.03; hot.trees=.03; hot.C=28; sea.water=true; sea.sound=1500; sea.depth=20; sea.air=1025;
    const auto life=[](double kg, double head, double speed, double foeKg, double foeSpeed, double foodKg, double search, double apart, double night) { Life l; l.kg=kg; l.head=head; l.speed=speed; l.foeKg=foeKg; l.foeSpeed=foeSpeed; l.foodKg=foodKg; l.search=search; l.apart=apart; l.night=night; return l; };
    struct Known { const char* name; Site at; Life life; double eyeMm; };
    Known all[]{{"mouse",land,life(.02,.022,2,.3,5,.0001,.6,20,.9),1.7},{"rat",land,life(.3,.045,3,3,8,.001,.6,30,.9),3.2},{"rabbit",open,life(2,.08,12,8,14,.05,.15,30,.6),9},{"fennec",hot,life(1.4,.08,8,8,12,.01,1,500,.95),8},{"cat",land,life(4,.09,12,20,12,.05,1,400,.7),11},
        {"deer",wood,life(60,.25,15,45,16,1,.3,100,.4),16},{"horse",open,life(450,.5,18,150,17,1,.12,60,.25),21},{"lion",open,life(170,.32,16,0,0,150,1,3000,.7),19},{"elephant",hot,life(4000,.9,6,0,0,60,.3,1500,.2),19},{"man",land,life(65,.19,7,60,16,.2,.8,300,.05),12},
        {"owl",wood,life(.5,.055,8,0,0,.03,1,800,1),14},{"eagle",open,life(4,.07,25,0,0,1.5,1,3000,0),17},{"swallow",open,life(.02,.013,12,.5,30,1e-4,1,50,0),3.3},{"bat",land,life(.008,.015,7,.4,10,1e-4,1,50,1),.8},{"ostrich",open,life(100,.12,18,150,17,.5,.2,200,0),25},{"dolphin",sea,life(200,.25,8,900,8,.5,1,300,.4),12},{"cod",sea,life(5,.1,1.5,200,6,.05,.8,20,.2),14},{"lizard",hot,life(.05,.02,3,.8,10,.0005,.8,20,0),2.7}};
    double off=0; for (auto& k:all) { const std::string n=k.name; auto& l=k.life; if (n=="owl" || n=="eagle" || n=="swallow" || n=="bat") l.flies=true; if (n=="owl" || n=="eagle" || n=="swallow" || n=="ostrich") l.coat=false; if (n=="bat" || n=="swallow" || n=="dolphin" || n=="cod") l.clear=true; if (n=="cod" || n=="lizard") l.warm=false;
        const auto o=grown(k.at,l); const double q=std::log(o.eye*1000/k.eyeMm); off+=q*q; std::printf("%-9s eye %5.1f mm, known %5.1f; ear %3.0f cm; echo %.0f m; voice %.0f Hz\n",k.name,o.eye*1000,k.eyeMm,o.ear*100,o.echo,o.callHz);
        CHECK(std::fabs(q)<std::log(2.4)); CHECK((o.echo>0)==(n=="bat" || n=="dolphin")); if (k.at.water || !l.coat || !l.warm) CHECK(o.ear==0); if (n=="elephant") CHECK(o.ear>.4); if (n=="fennec") CHECK(o.ear>.06); }
    off=std::sqrt(off/std::size(all)); std::printf("eyes: a factor of %.2f off on the mean of %zu beasts\n",std::exp(off),std::size(all)); CHECK(off<std::log(1.8));
    // What never sees light keeps no eyes; what lives where nothing carries a sound has neither ears nor a voice.
    { auto l=life(.08,.03,.3,.5,2,.002,1,50,.5); l.burrow=true; const auto o=grown(land,l); CHECK(o.eye==0 && o.eyes==0 && o.ear==0); CHECK(o.feeler>grown(land,life(.08,.03,.3,.5,2,.002,1,50,.5)).feeler); }
    { auto none=land; none.air=1e-6; none.bar=1e-6; const auto o=grown(none,all[5].life); CHECK(o.called==0 && o.callHz==0 && o.speech!=Speech::voice && o.echo==0 && o.smells==0); }
    // The same deer: by a ten millionth of our light its eyes are larger, by a tenth they are not: a tenth is plenty, in the cold its ears smaller than in the heat, in dense air its voice lower and louder.
    { const auto& d=all[5].life; auto dim=open; dim.light=1e-7; dim.dark=0; auto lit=open; lit.dark=0; CHECK(grown(dim,d).eye>1.3*grown(lit,d).eye); dim.light=.1; CHECK(grown(dim,d).eye<1.1*grown(lit,d).eye); auto thin=open; thin.air=.02; thin.bar=.016; CHECK(grown(thin,d).hears<.7*grown(open,d).hears); auto cold=open; cold.C=-20; auto warm=open; warm.C=30; CHECK(grown(cold,d).ear<grown(warm,d).ear); auto dense=land; dense.air=12; dense.bar=10; const auto a=grown(dense,d), b=grown(land,d); CHECK(a.callHz<b.callHz && a.callDb>b.callDb); }
    // A pair of eyes over what the forebears had never comes; one that does not pay goes.
    { auto l=all[2].life; l.eyes=2; CHECK(grown(open,l).eyes==2); l.eyes=6; const int six=grown(open,l).eyes; CHECK(six>2 && six<=6); l.foeKg=0; CHECK(grown(open,l).eyes==2); }
    std::printf("senses: %d faults\n",failed); return failed!=0;
}
