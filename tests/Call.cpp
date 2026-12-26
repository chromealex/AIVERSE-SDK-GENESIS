// The voices of bodies (src/Call.h) against beasts of the Earth. Pitch of the usual call to its own kind, from memory and rounded: put down before the first run, and no number of the model was chosen by them.
#include "../src/Call.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace aiverse::genesis; using namespace aiverse::genesis::call;
static int failed=0;
#define CHECK(x) do { if (!(x)) { std::printf("line %d: %s\n",__LINE__,#x); ++failed; } } while (0)

int main() {
    struct Known { const char* name; char sort; double kg, skull, neck, apart, hz; };      // f folds, s syrinx, h hard skin, w in water
    const Known all[]{{"elephant",'f',4000,.9,.5,2000,18},{"cow",'f',500,.5,.6,200,120},{"lion",'f',180,.33,.35,3000,150},{"red deer",'f',160,.35,.6,500,110},{"pig",'f',90,.35,.2,60,250},{"man",'f',70,.19,.12,100,130},{"sheep",'f',60,.22,.3,60,180},{"wolf",'f',40,.24,.25,3000,400},{"macaque",'f',7,.11,.06,60,500},
        {"cat",'f',4,.09,.08,300,600},{"rabbit",'f',2,.08,.05,40,1000},{"guinea pig",'f',.8,.06,.03,10,900},{"rat",'f',.3,.045,.02,20,2500},{"mouse",'f',.02,.022,.008,10,5000},
        {"goose",'s',3.5,.11,.45,100,500},{"raven",'s',1.2,.09,.1,400,900},{"tawny owl",'s',.45,.06,.05,600,800},{"pigeon",'s',.3,.045,.06,50,400},{"blackbird",'s',.1,.04,.03,80,2200},{"great tit",'s',.018,.025,.012,60,4500},{"wren",'s',.009,.025,.01,60,5500},
        {"cricket",'h',.0007,.004,0,10,4800},{"mole cricket",'h',.003,.007,0,50,2500},{"cicada",'h',.0025,.007,0,30,4500},{"rock lobster",'w',1,.1,0,10,800},{"cod",'d',5,.15,0,20,60},{"toadfish",'d',.8,.09,0,10,180}};
    double off=0; int n=0; for (const auto& k:all) { senses::Site s; s.trees=.3; senses::Life w; w.kg=k.kg; w.head=k.skull; w.apart=k.apart; w.warm=k.sort=='f' || k.sort=='s'; Body b; b.kg=k.kg; b.skull=k.skull; b.neck=k.neck; b.feathers=k.sort=='s'; b.hard=k.sort=='h' || k.sort=='w'; b.bodyC=w.warm ? 37 : 20; if (k.sort=='w' || k.sort=='d') { s.water=true; s.sound=1500; s.air=1025; s.depth=10; }
        const auto v=voice(s,w,b,1); const double hz=v.calls[kin].hz[1]>0 ? std::cbrt(v.calls[kin].hz[0]*v.calls[kin].hz[1]*v.calls[kin].hz[2]) : 0, q=std::log(hz/k.hz); off+=q*q; ++n; std::printf("%-13s %-7s %6.0f Hz, known %5.0f; threat %5.0f, alarm %5.0f, child %5.0f; %d x %.2f s; rings at %.0f Hz\n",k.name,name(v.how),hz,k.hz,v.calls[threat].hz[1],v.calls[alarm].hz[1],v.calls[child].hz[1],v.calls[kin].notes,v.calls[kin].seconds,s.sound/4/v.tube); CHECK(std::fabs(q)<std::log(7)); CHECK(v.calls[threat].hz[1]<v.calls[alarm].hz[1] && v.calls[child].hz[1]>v.calls[kin].hz[1]); }
    std::printf("pitch: a factor of %.2f off on the mean of %d\n",std::exp(std::sqrt(off/n)),n); CHECK(std::exp(std::sqrt(off/n))<2.5);
    std::printf("calls: %d faults\n",failed); return failed!=0; }
