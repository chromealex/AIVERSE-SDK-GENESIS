// Voices of the animals that are models drawn by hand: those of the Earth, of its past and of the planets that are not made by numbers (fauna.json, bygone.json, SeaKinds.h). Their voices follow from their bodies by
// src/Call.h like all others; what a body weighs and how long its head and neck are is put down here, by the literature on each of them, rounded. No pitch is put down anywhere.
//
//   g++ -std=c++20 -O2 -I. tools/world/voices.cpp -o voices && ./voices > examples/site/voices.json      (tests: site_voices compares)
//
// null: dumb. Who is not in the list is dumb too, or the page takes the old rule by weight (sound.js, voice()).
#include "../../src/Call.h"
#include <cstdio>
#include <cstring>
using namespace aiverse::genesis; using namespace aiverse::genesis::call;
int main() {
    // sort: f folds; s feathers; b feathers and no syrinx, as in the vultures of America; c cold and creeping; h a shell; d a bladder in water; w folds in water; g a bag of gas; - dumb
    struct Known { const char* file; char sort; double kg, skull, neck, nose, apart; };
    const Known all[]{
        {"zebra",'f',300,.5,.6,0,60},{"elephant",'f',4000,.9,.5,1.8,2000},{"giraffe",'f',900,.6,1.8,0,300},{"wildebeest",'f',200,.45,.5,0,30},{"gazelle",'f',25,.2,.3,0,40},{"lion",'f',180,.33,.35,0,3000},{"ostrich",'s',110,.2,1,0,500},{"bison",'f',700,.55,.5,0,60},{"horse",'f',450,.58,.75,0,200},{"reindeer",'f',130,.35,.5,0,50},
        {"deer",'f',160,.38,.6,0,500},{"dromedary",'f',450,.5,1.1,0,100},{"guanaco",'f',110,.28,.7,0,100},{"jaguar",'f',80,.26,.25,0,3000},{"tapir",'f',220,.4,.35,.1,500},{"capybara",'f',50,.22,.15,0,20},{"kite",'s',.9,.07,.08,0,500},{"macaw",'s',1.1,.08,.05,0,300},{"macaw.blue",'s',1.1,.08,.05,0,300},{"vulture",'b',1.8,.08,.1,0,300},
        // Of the past. Whether they had folds no bone tells; warm, as growth in their bones says, but for dimetrodon. The nose of ankylosaurus is wound up and longer than its head (Witmer & Ridgely 2008).
        {"tyrannosaurus",'f',7500,1.35,1.2,0,3000},{"triceratops",'f',7000,1.3,.8,0,200},{"edmontosaurus",'f',5000,1.1,1.5,0,100},{"ankylosaurus",'f',5500,.65,.6,1,500},{"stegosaurus",'f',4500,.4,1,0,300},{"allosaurus",'f',1800,.85,.9,0,2000},{"diplodocus",'f',14000,.5,6,0,300},{"brachiosaurus",'f',35000,.8,8.5,0,500},{"iguanodon",'f',4000,.85,1.1,0,100},{"plateosaurus",'f',1200,.35,1.2,0,100},{"dimetrodon",'c',200,.5,.3,0,500},{"lystrosaurus",'f',50,.25,.12,0,30},{"coelophysis",'f',20,.25,.45,0,50},
        // Models of planets whose life is told in plans of bodies only: GIVEN(plans): weight 35 kg times length squared times height, 2.5 for those that fly; by the numbers of their own planets once they are made by them.
        {"planet-of-an-f-star-hypothetical.grazer",'f',430,.55,.6,0,60},{"planet-of-an-f-star-hypothetical.predator",'f',300,.4,.4,0,2000},{"planet-of-an-f-star-hypothetical.browser",'f',110,.3,.4,0,60},{"planet-of-an-f-star-hypothetical.woolly",'f',29,.2,.2,0,40},{"planet-of-an-f-star-hypothetical.prowler",'f',25,.2,.2,0,500},{"planet-of-an-f-star-hypothetical.glider",'f',.05,.03,.03,0,60},{"planet-of-an-f-star-hypothetical.flyer",'s',.05,.03,.03,0,60},
        {"super-earth-of-a-k-star-hypothetical.grazer",'f',170,.42,.4,0,60},{"super-earth-of-a-k-star-hypothetical.predator",'f',74,.3,.25,0,2000},{"super-earth-of-a-k-star-hypothetical.horned",'f',114,.35,.3,0,60},{"super-earth-of-a-k-star-hypothetical.browser",'f',25,.2,.2,0,60},{"super-earth-of-a-k-star-hypothetical.prowler",'f',8,.14,.12,0,500},{"super-earth-of-a-k-star-hypothetical.glider",'f',.19,.05,.04,0,60},{"super-earth-of-a-k-star-hypothetical.flyer",'s',.18,.05,.04,0,60},
        {"kepler-452b.grazer",'f',53,.3,.25,0,60},{"kepler-452b.predator",'f',29,.24,.2,0,2000},{"kepler-452b.horned",'f',49,.3,.25,0,60},{"kepler-452b.browser",'f',7.7,.14,.12,0,60},{"kepler-452b.prowler",'f',3.7,.11,.09,0,500},{"kepler-452b.glider",'f',.14,.05,.04,0,60},{"kepler-452b.flyer",'s',.14,.05,.04,0,60},
        {"nox.tripod",'f',280,.35,.4,0,100},{"lethe.strider",'f',600,.5,1.5,0,300},{"grava.disc",'h',60,.2,0,0,30},{"vihor.wheel",'h',70,.2,0,0,60},{"quartz.mirror",'h',300,.4,0,0,60},{"okalina.scaler",'h',700,.5,0,0,60},{"aera.drifter",'g',30,.3,0,0,60},{"aera.ribbon",'-'},{"nox.rotor",'-'},{"grava.rug",'-'},{"lethe.comb",'-'},{"quartz.halo",'-'},{"okalina.ashwing",'-'},
        // In the sea of the Earth: only those that have been heard. n: lips in the nose.
        {"humpback",'w',30000,4,1,0,5000},{"dolphin",'n',150,.5,0,0,100},{"spermwhale",'n',40000,5,0,0,1000},{"cod",'d',5,.15,0,0,20},{"sergeant",'d',.15,.04,0,0,5},{"clownfish",'d',.02,.02,0,0,1},{"rattail",'d',2,.12,0,0,30}};
    std::printf("{"); bool first=true; for (const auto& k:all) { senses::Site s; s.trees=.3; senses::Life w; w.kg=k.kg; w.head=k.skull; w.apart=k.apart; w.walked=k.sort=='c'; w.warm=std::strchr("fsbwn",k.sort)!=nullptr; if (std::strchr("dwn",k.sort)) { s.water=true; s.sound=1500; s.air=1025; s.depth=!std::strcmp(k.file,"rattail") ? 3000 : 20; }
        Body b; b.kg=k.kg; b.skull=k.skull; b.neck=k.neck; b.nose=k.nose; b.feathers=k.sort=='s' || k.sort=='b'; b.bare=k.sort=='b'; b.nosed=k.sort=='n'; b.hard=k.sort=='h'; b.dumb=k.sort=='-'; b.lungs=k.sort!='d' && k.sort!='g'; if (k.sort=='g') b.sac=k.kg/1.2; b.bodyC=w.warm ? 38 : 20; std::uint64_t seed=1469598103934665603ull; for (const char* p=k.file;*p;++p) seed=(seed^std::uint64_t(*p))*1099511628211ull;
        const auto t=text(voice(s,w,b,seed)); std::printf("%s\n\"%s\":%s",first ? "" : ",",k.file,t.empty() ? "null" : t.c_str()); first=false; }
    std::printf("\n}\n"); }
