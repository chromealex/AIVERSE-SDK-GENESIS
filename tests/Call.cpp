// The voices of bodies (src/Call.h) against beasts of the Earth. Pitch of the usual call to its own kind, from memory and rounded: put down before the first run, and no number of the model was chosen by them.
#include "../src/Call.h"
#include <cstdio>
#include <cstring>
#include <iterator>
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
    // A second list, put down after the first had shown its misses and before the cause was looked for: what is changed for the first has to hold for these too.
    const Known unseen[]{{"horse",'f',500,.6,.8,500,400},{"tiger",'f',190,.35,.35,3000,120},{"goat",'f',45,.23,.3,60,220},{"dog",'f',25,.22,.2,500,500},{"coyote",'f',13,.19,.18,2000,800},{"gibbon",'f',6,.1,.07,800,1000},{"marmot",'f',4,.09,.05,80,2500},{"hedgehog",'f',.8,.055,.02,30,900},{"ground squirrel",'f',.25,.045,.02,30,4000},{"vole",'f',.03,.025,.008,10,4000},
        {"ostrich",'s',110,.2,1,500,80},{"crane",'s',5,.15,.6,1500,700},{"eagle owl",'s',2.5,.09,.08,1500,350},{"chicken",'s',2,.07,.15,30,500},{"mallard",'s',1.1,.1,.2,60,400},{"crow",'s',.5,.08,.08,200,1000},{"cuckoo",'s',.11,.045,.03,500,650},{"starling",'s',.08,.045,.025,60,2500},{"robin",'s',.018,.03,.012,60,4000},{"goldcrest",'s',.006,.022,.008,40,7000},
        {"field cricket",'h',.0009,.004,0,10,4500},{"bush cricket",'h',.002,.006,0,30,10000},{"blue whale",'b',100000,6,0,50000,18},{"fin whale",'b',50000,5,0,50000,20},{"humpback",'b',30000,4,0,5000,300},{"harbour seal",'b',90,.22,.2,200,200},{"croaker",'d',.5,.08,0,10,400},{"haddock",'d',1.5,.12,0,10,150},{"midshipman",'d',.2,.06,0,10,100}};
    const auto off=[&](const Known* all, std::size_t many, double most) { double off=0; int n=0; for (std::size_t i=0;i<many;++i) { const auto& k=all[i]; senses::Site s; s.trees=.3; senses::Life w; w.kg=k.kg; w.head=k.skull; w.apart=k.apart; w.warm=k.sort=='f' || k.sort=='s' || k.sort=='b'; Body b; b.kg=k.kg; b.skull=k.skull; b.neck=k.neck; b.feathers=k.sort=='s'; b.hard=k.sort=='h' || k.sort=='w'; b.bodyC=w.warm ? 37 : 20; b.lungs=k.sort=='f' || k.sort=='s' || k.sort=='b'; if (k.sort=='w' || k.sort=='d' || k.sort=='b') { s.water=true; s.sound=1500; s.air=1025; s.depth=10; }
        const auto v=voice(s,w,b,1); const double hz=v.calls[kin].hz[1]>0 ? std::cbrt(v.calls[kin].hz[0]*v.calls[kin].hz[1]*v.calls[kin].hz[2]) : 0, q=std::log(hz/k.hz); off+=q*q; ++n; std::printf("%-15s %-7s %6.0f Hz, known %5.0f, %5.2f; threat %5.0f, alarm %5.0f, child %5.0f; %d x %.2f s\n",k.name,name(v.how),hz,k.hz,hz/k.hz,v.calls[threat].hz[1],v.calls[alarm].hz[1],v.calls[child].hz[1],v.calls[kin].notes,v.calls[kin].seconds); CHECK(hz>k.hz/most && hz<k.hz*most); CHECK(v.calls[threat].hz[1]<v.calls[alarm].hz[1] && v.calls[child].hz[1]>v.calls[kin].hz[1]); } return std::exp(std::sqrt(off/n)); };
    const double seen=off(all,std::size(all),7); std::puts(""); const double fresh=off(unseen,std::size(unseen),14); std::printf("pitch: a factor of %.2f off on the mean of %zu, and of %.2f of %zu others\n",seen,std::size(all),fresh,std::size(unseen)); CHECK(seen<2.2 && fresh<2.8);      // the humpback sings twelve times higher than its folds speak, the marmot whistles seven times higher
    std::printf("calls: %d faults\n",failed); return failed!=0; }
