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
    double off=0; for (auto& k:all) { const std::string n=k.name; auto& l=k.life; if (n=="owl" || n=="eagle" || n=="swallow" || n=="bat") l.flies=true; if (n=="owl" || n=="eagle" || n=="swallow" || n=="ostrich") l.coat=false; if (n=="bat" || n=="swallow" || n=="dolphin" || n=="cod") l.clear=true; if (n=="cod" || n=="lizard") l.warm=false; if (n=="man") l.climbs=true; if (n=="fennec" || n=="cat" || n=="lion" || n=="owl" || n=="eagle") l.hunts=true;
        const auto o=grown(k.at,l); const double q=std::log(o.eye*1000/k.eyeMm); off+=q*q; std::printf("%-9s eye %5.1f mm, known %5.1f; ear %3.0f cm; echo %.0f m; voice %.0f Hz\n",k.name,o.eye*1000,k.eyeMm,o.ear*100,o.echo,o.callHz);
        CHECK(std::fabs(q)<std::log(2.4)); CHECK((o.echo>0)==(n=="bat" || n=="dolphin")); if (k.at.water || !l.coat || !l.warm) CHECK(o.ear==0); if (n=="elephant") CHECK(o.ear>.4); if (n=="fennec") CHECK(o.ear>.05); if (n=="rabbit") CHECK(o.ear>.05); }
    off=std::sqrt(off/std::size(all)); std::printf("eyes: a factor of %.2f off on the mean of %zu beasts\n",std::exp(off),std::size(all)); CHECK(off<std::log(1.8));
    // Twelve the prices were not set by: sizes and habits put down before the first run and left as they were. A factor of two on the mean, no more is claimed.
    { Site cold=land, damp=wood; cold.C=5; damp.C=26; struct Beast { const char* name; Site at; Life life; double eyeMm, earCm; };
      Beast more[]{{"wolf",cold,life(40,.24,16,0,0,60,1,3000,.6),11,11},{"boar",wood,life(100,.35,11,45,16,.01,.6,150,.6),12,13},{"cow",land,life(600,.5,11,150,16,1,.12,60,.25),17,21},{"sheep",open,life(50,.22,14,45,16,1,.15,30,.2),13.5,11},{"squirrel",wood,life(.5,.055,6,1.5,10,.01,.6,60,0),5.2,3},{"macaque",damp,life(7,.11,8,50,14,.05,.7,60,0),9.5,4.5},{"camel",hot,life(500,.45,16,60,16,1,.3,300,.2),16.5,11},{"giraffe",hot,life(900,.6,15,170,16,1,.25,200,.3),21,20},{"hare",hot,life(3,.1,18,12,17,.05,.2,100,.8),9.5,12},{"hedgehog",land,life(.8,.055,1.5,8,8,.001,.8,200,1),3.3,2.6},{"ferret",land,life(1.2,.06,6,8,14,.1,1,400,.7),3.5,2},{"guinea pig",open,life(.8,.06,5,8,14,.03,.2,20,.3),4.2,2.5}};
      double eyes=0, ears=0; for (auto& k:more) { const std::string n=k.name; k.life.climbs=n=="squirrel" || n=="macaque"; k.life.hunts=n=="wolf" || n=="ferret"; const auto o=grown(k.at,k.life); const double q=std::log(o.eye*1000/k.eyeMm), r=std::log(std::max(o.ear*100,.3)/k.earCm); eyes+=q*q; ears+=r*r; std::printf("%-10s eye %5.1f mm, known %5.1f; ear %4.1f cm, known %4.1f\n",k.name,o.eye*1000,k.eyeMm,o.ear*100,k.earCm); }
      const double n=double(std::size(more)); eyes=std::exp(std::sqrt(eyes/n)); ears=std::exp(std::sqrt(ears/n)); std::printf("not fitted: eyes a factor of %.2f off, ears %.2f\n",eyes,ears); CHECK(eyes<2 && ears<2); }
    // Dark nights ask for larger eyes than moonlit ones; a day of weeks is lived through in both halves; a large moon near by is brighter than ours.
    { auto dim=land, bright=land; dim.C=bright.C=28; dim.night=nightlight(0); bright.night=nightlight(3); auto l=life(60,.3,6,60,14,.2,.6,300,.5); const auto a=wakes(dim,l), b=wakes(bright,l); CHECK(a.dark>.5 && b.dark>.5 && a.eye>1.2*b.eye); auto slow=land; slow.hours=1500; CHECK(wakes(slow,l).dark==.5); CHECK(std::fabs(moonlight(1737.4,384400,.12)-1)<1e-9 && moonlight(3000,200000,.12)>10); auto day=land; day.dark=0; CHECK(wakes(day,l).dark==0); }
    // Swimmers keep two eyes, those who walk the floor of the sea more; wind drowns a voice, trees hide a picture.
    { CHECK(first(land,false)==2 && first(land,true)>=4); const auto o=wakes(land,life(60,.3,6,60,14,.2,.6,300,.5)); auto storm=open; storm.wind=12; const auto calm=talks(open,o,.25), blown=talks(storm,o,.25), hid=talks(wood,o,.25); CHECK(calm.voice>1.5*blown.voice && hid.picture<.5*calm.picture && calm.voice>50 && calm.voice<600); }
    // What never sees light keeps no eyes; what lives where nothing carries a sound has neither ears nor a voice.
    { auto l=life(.08,.03,.3,.5,2,.002,1,50,.5); l.burrow=true; const auto o=grown(land,l); CHECK(o.eye==0 && o.eyes==0 && o.ear==0); CHECK(o.feeler>grown(land,life(.08,.03,.3,.5,2,.002,1,50,.5)).feeler); }
    { auto none=land; none.air=1e-6; none.bar=1e-6; const auto o=grown(none,all[5].life); CHECK(o.called==0 && o.callHz==0 && o.speech!=Speech::voice && o.echo==0 && o.smells==0); }
    // The same deer: by a ten millionth of our light its eyes are larger, by a tenth they are not: a tenth is plenty, in the cold its ears smaller than in the heat, in dense air its voice lower and louder.
    { const auto& d=all[5].life; auto dim=open; dim.light=1e-7; dim.dark=0; auto lit=open; lit.dark=0; CHECK(grown(dim,d).eye>1.3*grown(lit,d).eye); dim.light=.1; CHECK(grown(dim,d).eye<1.1*grown(lit,d).eye); auto thin=open; thin.air=.02; thin.bar=.016; CHECK(grown(thin,d).hears<.7*grown(open,d).hears); auto cold=open; cold.C=-20; auto warm=open; warm.C=30; CHECK(grown(cold,d).ear<grown(warm,d).ear); auto dense=land; dense.air=12; dense.bar=10; const auto a=grown(dense,d), b=grown(land,d); CHECK(a.callHz<b.callHz && a.callDb>b.callDb); }
    // A pair of eyes over what the forebears had never comes; one that does not pay goes.
    { auto l=all[2].life; l.eyes=2; CHECK(grown(open,l).eyes==2); l.eyes=6; l.walked=true; const int six=grown(open,l).eyes; CHECK(six>2 && six<=6); l.foeKg=0; CHECK(grown(open,l).eyes==2); }
    std::printf("senses: %d faults\n",failed); return failed!=0;
}
