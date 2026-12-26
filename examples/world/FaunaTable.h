#pragma once
// fauna.json: which kinds live on which body, in what lands and on what ground.
#include "../planet/Json.h"
#include "Fauna.h"

namespace genesis::world {

/// The kinds of one body in the order of the file; empty when the file says nothing of it.
inline std::vector<Fauna::Kind> faunaKinds(const planet::Json& j, const std::string& body) {
    std::vector<Fauna::Kind> all; std::vector<std::string> files;
    for (int i=0;;++i) { const std::string at="planets."+body+".kinds."+std::to_string(i)+".file"; if (!j.has(at)) break; files.push_back(j.word(at)); }
    for (int i=0;;++i) {
        const std::string at="planets."+body+".kinds."+std::to_string(i)+"."; if (!j.has(at+"file")) break;
        Fauna::Kind k; const std::string ground="grounds."+j.word(at+"ground")+".";
        for (int l=0;j.has(at+"lands."+std::to_string(l)+".0");++l) { const std::string q=at+"lands."+std::to_string(l)+"."; k.lands.push_back({j.number(q+"0"),j.number(q+"1"),j.number(q+"2"),j.number(q+"3")}); }
        const auto range=[&](const char* n, Fauna::Range& r) { const std::string q=ground+n; if (j.has(q+".0")) r={j.number(q+".0"),j.number(q+".1")}; };
        range("trees",k.trees); range("grass",k.grass); range("ice",k.ice); range("sand",k.sand); range("warm",k.warm); range("high",k.high); range("rise",k.rise);
        k.least=int(j.number(at+"herd.0",3)); k.most=int(j.number(at+"herd.1",8)); k.share=j.number(at+"share",1); k.low=j.number(at+"fly.0"); k.top=j.number(at+"fly.1");
        k.speed=j.number(at+"speed",1); k.length=j.number(at+"length",1); k.tall=j.number(at+"tall",1); k.stride=k.speed; k.tone=float(j.number(at+"tone",1)); k.hunts=j.yes(at+"hunts"); k.folk=j.yes(at+"folk"); if (aiverse::genesis::selves::People p;aiverse::genesis::selves::read(std::string(j.word(at+"selves")),p)) k.selves=std::make_shared<const Fauna::Selves>(p); k.flaps=j.yes(at+"flaps"); k.dark=j.yes(at+"dark"); k.made=j.yes(at+"made"); if (j.has(at+"roost.3")) { k.roosts=true; for (int c=0;c<2;++c) { k.roost[c]=j.number(at+"roost."+std::to_string(c)); k.above[c]=j.number(at+"roost."+std::to_string(c+2)); } } k.glade=j.number(at+"grove.0"); k.spread=j.number(at+"grove.1"); if (j.word(at+"faces")=="star") k.faces=Fauna::Kind::kStar; else if (j.has(at+"faces")) k.faces=j.number(at+"faces")*planet::kPi/180;
        if (j.has(at+"roll.4")) k.wheel={Rolling::As(std::clamp(int(j.number(at+"roll.0")),0,3)),j.number(at+"roll.1"),j.number(at+"roll.2"),j.number(at+"roll.3"),j.number(at+"roll.4")};
        // Sex, age and coat inside the kind, and who grazes beside it.
        k.young=j.number(at+"young",.2);
        for (int f=0;j.has(at+"forms."+std::to_string(f)+".share") || j.has(at+"forms."+std::to_string(f)+".young");++f) {
            const std::string q=at+"forms."+std::to_string(f)+"."; Fauna::Kind::Form o; o.young=j.yes(q+"young"); o.own=j.has(q+"file"); o.season=int(j.number(q+"season",0)); o.turn=int(j.number(q+"turn",-1)); o.share=j.number(q+"share",1); o.least=int(j.number(q+"least",0)); o.most=int(j.number(q+"most",1000));
            o.low=j.number(q+"size.0",o.young ? .52 : .92); o.high=j.number(q+"size.1",o.young ? .72 : 1.06); for (int c=0;c<3;++c) o.tint[c]=float(j.number(q+"tint."+std::to_string(c),1)); o.speed=o.stride=j.number(q+"speed",k.speed); k.forms.push_back(o); }
        for (int w=0;j.has(at+"with."+std::to_string(w));++w) { const auto who=std::find(files.begin(),files.end(),j.word(at+"with."+std::to_string(w))); if (who!=files.end() && who-files.begin()!=i) k.with.push_back(int(who-files.begin())); }
        all.push_back(std::move(k));
    }
    return all;
}

} // namespace genesis::world
