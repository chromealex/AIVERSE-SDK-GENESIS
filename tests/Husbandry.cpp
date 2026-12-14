// Husbandry checks (src/Husbandry.h), integer, both numeric modes: inheritance and mutation,
// artificial selection with its breeder's-equation report, the domestication syndrome, the
// upkeep of breeds bred away from their plan, and hunting's effect on lines and wariness.
// The report text is compared across the modes (CTest husbandry_parity).
#include "Husbandry.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace aiverse::genesis;
namespace eco=ecosystem;
#define CHECK(test) do { if (!(test)) throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": "+#test); } while(false)

namespace {
using husbandry::Animal;
using husbandry::Goal;
using husbandry::Stock;
using I=std::int64_t;

// A founding stock: n animals of one Earth grazer line, half of each sex.
Stock founders(std::uint64_t seed,int n) {
    Stock s(seed);
    eco::Genome line{};
    line.fill(128);
    for (int i=0;i<n;++i) {
        auto a=husbandry::founder(0,line,std::uint64_t(1000+i),true);
        a.female=i%2;
        s.add(a);
    }
    return s;
}
I meanOf(const Stock& s,int gene) {
    I sum=0; for (const auto& a:s.animals()) sum+=gene<eco::geneCount ? a.genes[gene] : a.temper;
    return s.animals().empty() ? 0 : sum*1000/I(s.animals().size());
}

std::string program(const char* name,Goal goal,int generations,Stock& s) {
    std::string out=std::string("# ")+name+"\n";
    I S=0, R=0;
    for (int g=0;g<generations;++g) {
        const auto r=s.season(0,goal);
        CHECK(r.young>0);
        out+=r.json()+"\n";
        S+=r.differential; R+=r.response;
    }
    char line[160];
    std::snprintf(line,sizeof line,"  %s: %d generations, sum S %.1f, sum R %.1f, realised h2 %.2f\n",name,generations,S*.001,R*.001,S ? double(R)/double(S) : 0.);
    std::cout<<line;
    return out;
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string report;
        // Size scale: 2^((g-128)/48).
        CHECK(husbandry::massPermille(128)==1000 && husbandry::massPermille(176)==2000 && husbandry::massPermille(80)==500);
        CHECK(husbandry::massPermille(255)>6000 && husbandry::massPermille(0)<170);
        CHECK(husbandry::lengthPermille(176)>=1259 && husbandry::lengthPermille(176)<=1260);

        // Inheritance: same parents, same stock seed -> same child; parents must be a pair.
        {
            Stock a=founders(5,2), b=founders(5,2);
            const auto ca=a.breed(a.animals()[1],a.animals()[0]);
            const auto cb=b.breed(b.animals()[1],b.animals()[0]);
            CHECK(ca.id==cb.id && ca.genes==cb.genes && ca.temper==cb.temper);
            CHECK(ca.mother==a.animals()[1].id && ca.generation==1);
            bool threw=false;
            try { a.breed(a.animals()[0],a.animals()[0]); } catch (const std::invalid_argument&) { threw=true; }
            CHECK(threw);
        }

        // Selection for size: the herd grows, and costs more to feed on its planet.
        Stock big=founders(7,24);
        Goal g;
        g.weight[eco::size]=1;
        const I size0=meanOf(big,eco::size);
        eco::Planet earth;
        I feed0=0; for (const auto& a:big.animals()) feed0+=husbandry::upkeep(a,earth);
        report+=program("size",g,25,big);
        const I size1=meanOf(big,eco::size);
        I feed1=0; for (const auto& a:big.animals()) feed1+=husbandry::upkeep(a,earth);
        feed0/=24; feed1/=I(big.animals().size());
        std::printf("  size gene %.1f -> %.1f (mass x%.2f), upkeep %lld -> %lld /256 J\n",size0*.001,size1*.001,
                    husbandry::massPermille(int(size1/1000))*.001,(long long)feed0,(long long)feed1);
        CHECK(size1>size0+60000);
        CHECK(feed1>feed0*2);

        // Selection only for calmness: temper rises, and the domestication syndrome follows
        // in genes nobody selected (pattern and litters up, senses down).
        Stock tame=founders(9,24);
        const I pat0=meanOf(tame,eco::pattern), sen0=meanOf(tame,eco::sensors), fec0=meanOf(tame,eco::fecundity), tem0=meanOf(tame,eco::geneCount);
        Goal calm;
        calm.temper=1;
        report+=program("temper",calm,20,tame);
        const I pat1=meanOf(tame,eco::pattern), sen1=meanOf(tame,eco::sensors), fec1=meanOf(tame,eco::fecundity), tem1=meanOf(tame,eco::geneCount);
        std::printf("  temper %.0f -> %.0f, pattern %.0f -> %.0f, sensors %.0f -> %.0f, fecundity %.0f -> %.0f\n",
                    tem0*.001,tem1*.001,pat0*.001,pat1*.001,sen0*.001,sen1*.001,fec0*.001,fec1*.001);
        CHECK(tem1>tem0+50000);
        CHECK(pat1>pat0+20000 && sen1<sen0-10000 && fec1>fec0+10000);

        // Unselected control: the means only drift.
        Stock control=founders(9,24);
        Goal none;
        none.keepPermille=1000;
        report+=program("control",none,20,control);
        CHECK(std::abs(meanOf(control,eco::size)-128000)<40000);

        // Hunting: hunted lines lose share, the species grows warier.
        husbandry::Harvest h;
        CHECK(husbandry::wariness(h)==1000);
        for (int i=0;i<32;++i) h.add(1);
        const auto w=husbandry::lineWeights(h,3);
        CHECK(w[0]==1024 && w[1]==512 && w[2]==1024);
        CHECK(husbandry::wariness(h)>1500 && husbandry::wariness(h)<2000);
        int picks[3]{};
        for (std::uint64_t k=1;k<=3000;++k) ++picks[husbandry::pickLine(w,husbandry::detail::mix(k))];
        std::printf("  hunted line picked %d of 3000 (unhunted %d, %d)\n",picks[1],picks[0],picks[2]);
        CHECK(picks[1]<picks[0] && picks[1]<picks[2] && picks[1]>400);
        report+="# wariness "+std::to_string(husbandry::wariness(h))+"\n";

        if (argc>1) std::ofstream(argv[1])<<report;
        std::cout<<"husbandry ok\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"husbandry: "<<e.what()<<"\n";
        return 1;
    }
}
