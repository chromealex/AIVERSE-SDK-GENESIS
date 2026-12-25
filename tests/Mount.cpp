// Mount checks (src/Mount.h), integer, both numeric modes: what a plan carries and pulls on its
// own planet and on others, how a breed bred heavier changes it, speeds and endurance with a
// load, flyers. The capacity table is compared across the modes (CTest mount_parity).
#include "Husbandry.h"
#include "Mount.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse::genesis;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {
using mount::I;
using bodyplan::Niche;

mount::Body plan(Niche n,I gravityMg) {
    bodyplan::Environment e;
    e.gravity_mg=gravityMg;
    return mount::body(bodyplan::design(n,e),gravityMg);
}
mount::Capacity on(const mount::Body& b,I gravityMg,I loadKg=0,int sizeGene=128,I riderKg=75) {
    mount::Use u;
    u.gravityMg=gravityMg;
    u.massPermille=husbandry::massPermille(sizeGene);
    u.lengthPermille=husbandry::lengthPermille(sizeGene);
    u.loadMg=loadKg*1000000;
    u.riderMg=riderKg*1000000;
    return mount::capacity(b,u);
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string table;
        auto row=[&](const char* name,const mount::Capacity& c) {
            table+=std::string(name)+" "+c.json()+"\n";
            std::printf("  %-34s %7.1f kg, carries %6.1f (max %6.1f) kg, ride %d, gallop %4.1f m/s, tows %7.1f kg, jump %.2f m\n",name,
                        c.massMg*1e-6,c.comfortMg*1e-6,c.limitMg*1e-6,int(c.rideable),c.gallopMmS*1e-3,c.towMg*1e-6,c.jumpMm*1e-3);
        };
        // Earth's grazer is deer-sized: it carries a pack, not a grown rider.
        const auto deer=plan(Niche::grazer,1000);
        const auto wild=on(deer,1000);
        row("earth grazer",wild);
        CHECK(wild.comfortMg*1000/wild.massMg>=240 && wild.comfortMg*1000/wild.massMg<=250);
        CHECK(!wild.rideable && wild.canWork);
        CHECK(wild.towMg>wild.massMg*3);            // on wheels it pulls several times its weight
        CHECK(wild.gallopMmS>wild.trotMmS && wild.trotMmS>wild.walkMmS);
        // Bred to the top of the size gene it carries a light rider, with less reserve per kg.
        const auto big=on(deer,1000,0,255,60);
        row("earth grazer bred size 255",big);
        CHECK(big.rideable && big.comfortMg*1000/big.massMg<wild.comfortMg*1000/wild.massMg);
        CHECK(!on(deer,1000,0,255,75).rideable);
        // Loads slow it: a full comfortable load costs a quarter of the gallop; past it only a trot.
        const auto half=on(deer,1000,wild.comfortMg/2000000), past=on(deer,1000,wild.comfortMg/1000000+3);
        row("earth grazer half load",half);
        row("earth grazer over load",past);
        CHECK(half.gallopMmS<wild.gallopMmS && half.endurancePermille<1000);
        CHECK(past.gallopMmS==0 && past.trotMmS>0);
        CHECK(on(deer,1000,wild.limitMg/1000000+1).gallopMmS==0 && on(deer,1000,wild.limitMg/1000000+1).trotMmS==0);
        // Low gravity grows bigger grazers whose own planet makes the rider light.
        const auto moonish=plan(Niche::grazer,300);
        const auto low=on(moonish,300);
        row("0.3 g grazer at home",low);
        CHECK(low.rideable && low.massMg>wild.massMg);
        // An Earth grazer taken to a 2 g world cannot carry anything; to a 0.5 g world, much more.
        const auto heavy=on(deer,2000), light=on(deer,500);
        row("earth grazer on 2 g",heavy);
        row("earth grazer on 0.5 g",light);
        CHECK(heavy.comfortMg==0 && !heavy.canWork && heavy.gallopMmS==0 && heavy.walkMmS>0 && heavy.jumpMm<wild.jumpMm && heavy.towMg==0);
        CHECK(light.comfortMg>wild.comfortMg*4 && light.jumpMm==wild.jumpMm*2);
        // A super-Earth grazer is small: no riding, a little pack.
        const auto sup=on(plan(Niche::grazer,2000),2000);
        row("2 g grazer at home",sup);
        CHECK(!sup.rideable && sup.massMg<wild.massMg);
        // A sled moves less than a cart, a drag much less; a slope less again.
        mount::Use u; u.cart=mount::Cart::sled;
        const auto sled=mount::capacity(deer,u);
        u.cart=mount::Cart::drag;
        const auto drag=mount::capacity(deer,u);
        u.cart=mount::Cart::wheels; u.gradePermille=100;
        const auto hill=mount::capacity(deer,u);
        CHECK(wild.towMg>sled.towMg && sled.towMg>drag.towMg && wild.towMg>hill.towMg);
        // The Earth predator, crow and beetle.
        const auto wolf=on(plan(Niche::predator,1000),1000);
        const auto crow=on(plan(Niche::flyer,1000),1000);
        const auto beetle=on(plan(Niche::crawler,1000),1000);
        const auto fish=on(plan(Niche::swimmer,1000),1000);
        row("earth predator",wolf);
        row("earth flyer",crow);
        row("earth crawler",beetle);
        row("earth swimmer",fish);
        CHECK(!wolf.rideable && wolf.comfortMg>0);
        CHECK(crow.flightLoadMg>0 && crow.flightLoadMg<crow.massMg/2 && !crow.rideable);
        CHECK(beetle.comfortMg>0 && beetle.comfortMg<1000000);
        CHECK(fish.comfortMg==0 && !fish.canWork);
        if (argc>1) std::ofstream(argv[1])<<table;
        std::cout<<"mount ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"mount: "<<e.what()<<"\n";
        return 1;
    }
}
