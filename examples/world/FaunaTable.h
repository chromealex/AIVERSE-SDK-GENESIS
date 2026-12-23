#pragma once
// fauna.json: which kinds live on which body, in what lands and on what ground.
#include "../planet/Json.h"
#include "Fauna.h"

namespace genesis::world {

/// The kinds of one body in the order of the file; empty when the file says nothing of it.
inline std::vector<Fauna::Kind> faunaKinds(const planet::Json& j, const std::string& body) {
    std::vector<Fauna::Kind> all;
    for (int i=0;;++i) {
        const std::string at="planets."+body+".kinds."+std::to_string(i)+"."; if (!j.has(at+"file")) break;
        Fauna::Kind k; const std::string ground="grounds."+j.word(at+"ground")+".";
        for (int l=0;j.has(at+"lands."+std::to_string(l)+".0");++l) { const std::string q=at+"lands."+std::to_string(l)+"."; k.lands.push_back({j.number(q+"0"),j.number(q+"1"),j.number(q+"2"),j.number(q+"3")}); }
        const auto range=[&](const char* n, Fauna::Range& r) { const std::string q=ground+n; if (j.has(q+".0")) r={j.number(q+".0"),j.number(q+".1")}; };
        range("trees",k.trees); range("grass",k.grass); range("ice",k.ice); range("sand",k.sand); range("warm",k.warm); range("high",k.high);
        k.least=int(j.number(at+"herd.0",3)); k.most=int(j.number(at+"herd.1",8)); k.share=j.number(at+"share",1); k.low=j.number(at+"fly.0"); k.top=j.number(at+"fly.1");
        k.speed=j.number(at+"speed",1); k.length=j.number(at+"length",1); k.tall=j.number(at+"tall",1); k.stride=k.speed; k.tone=float(j.number(at+"tone",1)); k.hunts=j.yes(at+"hunts"); k.glade=j.number(at+"grove.0"); k.spread=j.number(at+"grove.1"); if (j.word(at+"faces")=="star") k.faces=Fauna::Kind::kStar; else if (j.has(at+"faces")) k.faces=j.number(at+"faces")*planet::kPi/180;
        all.push_back(std::move(k));
    }
    return all;
}

} // namespace genesis::world
