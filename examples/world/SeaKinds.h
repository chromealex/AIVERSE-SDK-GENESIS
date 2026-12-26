#pragma once
// Who lives in the seas and where. No renderer here.
//
// The Earth only has kinds that live there: by basin, warmth of the water, depth of the bed and depth in the water. The ranges are
// rounded from FishBase, SeaLifeBase and the papers named in docs/sea.md. Models are tools/blender/sea.py, places and paths are
// drawn: a kind shown here lives in such a place, nobody claims it was seen at this very point.
//
// Any other planet has what GENESIS computed for it (globe/sea.json): body plan, size, colours and the seas it lives in. Its
// models are the plan_* ones, stretched to those numbers.
#include "../planet/Seabed.h"
#include <cmath>
#include <cstring>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace genesis::world {
using planet::Vec;
using Bed=planet::Seabed::Kind;
/// What the workers send for a tile of the bed: its places and the mean temperature of the air over it; nothing for land.
inline void growBed(const planet::Surface& s, const planet::Tile& t, std::vector<std::uint8_t>& out) {
    constexpr std::size_t n=std::size_t(planet::Seabed::kPatch+1)*std::size_t(planet::Seabed::kPatch+1)*sizeof(Bed);
    static std::vector<Bed> places(n/sizeof(Bed));
    const auto* sea=dynamic_cast<const planet::Seabed*>(&s);
    if (!sea || !sea->patch(t,places.data())) return;
    const double air=sea->airC(t.at(.5,.5));
    out.resize(n+sizeof air); std::memcpy(out.data(),places.data(),n); std::memcpy(out.data()+n,&air,sizeof air);
}

/// What a kind asks about a place.
struct Haunt {
    double lat=0, lon=0, bed=4000, z=0, sst=15, reef=0, luck=0;     // depth of the bed and of the eye, m; temperature of the surface, C
    const char* basin="";
    bool vent=false; double ventLat=0, ventLon=0, ventM=1e9;        // a field of hot springs near by, metres to it
    int sea=-1;                                                     // which of a computed planet's seas
    bool in(const char* b) const { return std::strcmp(basin,b)==0; }
};
enum class Swims { Roam, School, Cruise, Drift, Stand, Walk, Home, Glide };       // Glide: sinks and rises on its wings, never level
struct LifeModel {
    std::string file, name, latin;
    int move=0;                 // how the body moves, see the vertex shader of Undersea.h
    double rate=0, stroke=1;    // of a swimmer; for what sits, stroke is its sway
    int share=0;                // of a hundred runs of the model a body like this lives in; 0: a kind of the Earth
    double scale=0;             // of a computed body, 0: the model's own size
    std::array<float,3> form{1,1,1};
    bool tinted=false; std::array<float,3> main{}, second{}; double whole=0;
    bool film=false, loose=false;       // of a film; a school whose fish keep far apart, as those of the twilight do
    std::string line;           // what makes it as it is, of a kind made by the numbers of an invented planet
    std::string voice;          // of such a kind, as src/Call.h writes it; empty: it is dumb, or one of the Earth, whose voice the page knows by its file
};
struct Range { double from=0, to=0; };
struct Swimmer { LifeModel m; double speed; Swims way; Range deep, off; int count; std::function<bool(const Haunt&)> where; };
struct Sitter { LifeModel m; double grid, share; Range size, deep; double tilt; std::function<double(const Bed&, const Haunt&)> holds; bool hard=false, rooted=false; };      // rooted: 0 of the model is the bed, what is lower stands in it

namespace life {
inline double smooth(double a, double b, double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3-2*t); }
inline double mix(double a, double b, double t) { return a+(b-a)*t; }
inline bool within(double x, double a, double b) { return x>=a && x<=b; }
/// The basin of a place, as coarse as the ranges below.
inline const char* basin(double lat, double lon) {
    if (lat>66) return "arctic";
    if (within(lat,30,46) && within(lon,-6,36) && !(lat>43 && lon<0)) return "med";
    if (lat<-60) return "south";
    if (within(lon,20,146.9) && !(lat>30 && lon<100)) return (lon>100 && !(lat<-10 && lon<130)) || lat>30 ? "pacific" : "indian";
    if (lon>146.9 || lon<-100 || (lon<-84 && lat<14) || (lon<-78 && lat<8.5) || (lon<-67 && lat<8)) return "pacific";
    return "atlantic";
}
struct Vent { double lat, lon; };
/// The springs, mouths and fresh ash of Volcanoes.h: those who live on calm mud keep away from them.
inline const std::vector<Vent> kVents=[] {
    std::vector<Vent> o{{.8058,-86.2267}};              // the warm springs of the Galapagos have life and no chimneys
    using planet::Volcano;
    for (const auto& v:planet::kEarthVolcanoes) if (v.smoke!=Volcano::Clear || v.fire!=Volcano::None || v.bed!=Volcano::Basalt) {
        const bool spring=v.smoke!=Volcano::Clear; const double east=spring ? v.smokeEast : v.fireEast, north=spring ? v.smokeNorth : v.fireNorth;
        o.push_back({v.lat+north/111195,v.lon+east/111195/std::cos(v.lat*planet::kPi/180)}); }
    return o;
}();
inline double metres(double lat, double lon, double lat2, double lon2) { return std::hypot(lat-lat2,(lon-lon2)*std::cos(lat*planet::kPi/180))*111195; }
inline bool west(const Haunt& e) { return e.in("pacific") || e.in("indian"); }
inline bool oceans(const Haunt& e) { return !e.in("med") && !e.in("arctic"); }
inline bool atl(const Haunt& e) { return e.in("atlantic"); }
/// The reefs of the Indian Ocean and the west and middle of the Pacific, not those of America's side; built(): nor of Hawaii, where many builders of reefs never came.
inline bool indo(const Haunt& e) { return west(e) && !within(e.lon,-125,-60); }
inline bool built(const Haunt& e) { return indo(e) && !(within(e.lat,17,30) && within(e.lon,-180,-150)); }
inline bool caribbean(const Haunt& e) { return atl(e) && within(e.lon,-98,-58) && within(e.lat,8,33); }
inline double reefy(const Bed& h) { return smooth(.35,.75,h.reef)*smooth(.45,.75,h.up); }
inline double soft(const Bed& h) { return smooth(.35,.12,h.rock)*smooth(.85,.95,h.up); }

/// Depths and seas after FishBase, SeaLifeBase and MBARI. Where no record of a kind was found it is left out: Scotoplanes is common on the plains of
/// the Pacific, but surveys of the Titanic name rattails, brittle stars, squat lobsters, sea pens and corals, not it; the tripod fish of the
/// west Atlantic is known up to about 40 N, so it is a rare guest there.
/// model, name, Latin, motion, rate and size of the stroke; speed m/s, how it goes about, depths in the water, metres above the bed, how many, where
inline std::vector<Swimmer> earthSwimmers() {
    std::vector<Swimmer> all;
    const auto swim=[&](LifeModel m, double speed, Swims way, Range deep, Range off, int n, std::function<bool(const Haunt&)> where) { all.push_back({std::move(m),speed,way,deep,off,n,std::move(where)}); };
    swim({"bluetang","Синий хирург","Paracanthurus hepatus",1,5,.5},.5,Swims::Roam,{2,40},{.4,4},6,[](const Haunt& e) { return built(e) && e.reef>.35; });
    swim({"idol","Мавританский идол","Zanclus cornutus",1,4,.5},.4,Swims::Roam,{3,60},{.4,4},3,[](const Haunt& e) { return west(e) && e.reef>.3; });
    swim({"sergeant","Рыба-сержант","Abudefduf saxatilis",1,6,.6},.5,Swims::School,{1,15},{.6,5},34,[](const Haunt& e) { return atl(e) && e.reef>.25; });
    swim({"sergeant","Рыба-сержант","Abudefduf vaigiensis",1,6,.6},.5,Swims::School,{1,15},{.6,5},34,[](const Haunt& e) { return indo(e) && e.reef>.25; });
    swim({"reefshark","Серая рифовая акула","Carcharhinus amblyrhynchos",1,2.2,.8},.9,Swims::Cruise,{3,90},{1,14},2,[](const Haunt& e) { return indo(e) && e.reef>.2 && e.bed>7; });
    swim({"turtle","Зелёная черепаха","Chelonia mydas",5,1.5,1},.5,Swims::Cruise,{1,40},{.8,30},1,[](const Haunt& e) { return oceans(e) && e.sst>20 && e.bed<200; });
    swim({"manta","Гигантская манта","Mobula birostris",3,1.3,1},1.3,Swims::Cruise,{2,120},{3,4e3},1,[](const Haunt& e) { return oceans(e) && e.sst>23 && e.bed>14; });
    swim({"tuna","Желтопёрый тунец","Thunnus albacares",1,7,.5},3,Swims::School,{2,150},{8,9e3},14,[](const Haunt& e) { return oceans(e) && e.sst>21 && e.bed>120; });
    swim({"blueshark","Синяя акула","Prionace glauca",1,2,.9},1,Swims::Cruise,{2,300},{10,9e3},1,[](const Haunt& e) { return !e.in("arctic") && e.sst>9 && e.bed>150; });
    swim({"dolphin","Афалина","Tursiops truncatus",2,5,.8},2.6,Swims::School,{.8,30},{1.5,9e3},5,[](const Haunt& e) { return !e.in("arctic") && e.sst>11 && e.bed>12; });
    swim({"humpback","Горбатый кит","Megaptera novaeangliae",2,.8,1},1.6,Swims::Cruise,{4,150},{5,9e3},1,[](const Haunt& e) { return !e.in("med") && e.bed>45; });
    swim({"spermwhale","Кашалот","Physeter macrocephalus",2,.8,1},1.7,Swims::Cruise,{6,1300},{25,9e3},1,[](const Haunt& e) { return !e.in("arctic") && e.bed>900; });
    swim({"sardine","Европейская сардина","Sardina pilchardus",1,9,.7},.9,Swims::School,{4,90},{2,200},420,[](const Haunt& e) { return (e.in("med") || (atl(e) && e.lon>-32)) && within(e.lat,14,62) && within(e.sst,9,24) && e.bed<400; });
    swim({"sardine","Тихоокеанская сардина","Sardinops sagax",1,9,.7},.9,Swims::School,{4,90},{2,200},420,[](const Haunt& e) { return west(e) && within(e.sst,10,23) && std::fabs(e.lat)<58 && e.bed<400; });
    swim({"cod","Атлантическая треска","Gadus morhua",1,3,.6},.5,Swims::School,{5,420},{.5,14},9,[](const Haunt& e) { return (atl(e) || (e.in("arctic") && within(e.lon,-60,60))) && e.lat>40 && e.sst<15 && e.bed<500; });
    swim({"wreckfish","Полиприон (каменный окунь)","Polyprion americanus",1,1.6,.5},.35,Swims::Roam,{100,1000},{1,60},1,[](const Haunt& e) { return atl(e) && std::fabs(e.lat)<55 && within(e.bed,120,1050); });
    swim({"moonjelly","Ушастая аурелия","Aurelia aurita",4,2.2,1},.06,Swims::Drift,{1,60},{1,200},9,[](const Haunt& e) { return ((atl(e) && e.lat>30) || e.in("med")) && within(e.sst,5,24) && e.bed<250; });
    swim({"hatchetfish","Рыба-топорик","Argyropelecus aculeatus",1,6,.5},.12,Swims::Roam,{200,900},{30,9e3},7,[](const Haunt& e) { return oceans(e) && within(e.lat,-42,50) && e.bed>350; });
    swim({"lanternfish","Светящийся анчоус","Benthosema glaciale",1,7,.7},.3,Swims::School,{250,1100},{20,9e3},60,[](const Haunt& e) { return (atl(e) && e.lat>25) || e.in("med"); });
    swim({"lanternfish","Светящийся анчоус","Myctophum punctatum",1,7,.7},.3,Swims::School,{250,1000},{20,9e3},60,[](const Haunt& e) { return atl(e) && within(e.lat,0,25); });
    swim({"lanternfish","Светящийся анчоус","Diaphus",1,7,.7},.3,Swims::School,{250,1000},{20,9e3},60,[](const Haunt& e) { return west(e) && std::fabs(e.lat)<55; });
    swim({"oarfish","Сельдяной король","Regalecus glesne",1,1.6,.35},.4,Swims::Cruise,{150,1000},{30,9e3},1,[](const Haunt& e) { return !e.in("arctic") && e.sst>13 && e.bed>400 && e.luck<.3; });
    swim({"vampire","Адский вампир","Vampyroteuthis infernalis",7,1.1,1},.1,Swims::Drift,{600,1500},{100,9e3},2,[](const Haunt& e) { return oceans(e) && within(e.lat,-38,44) && e.bed>900; });
    swim({"squid","Гигантский кальмар","Architeuthis dux",9,1.2,1},.7,Swims::Cruise,{400,1000},{60,9e3},1,[](const Haunt& e) { return !e.in("arctic") && e.bed>700 && e.luck>.45; });
    swim({"crownjelly","Перифилла","Periphylla periphylla",4,1.1,1},.07,Swims::Drift,{500,2800},{20,9e3},3,[](const Haunt& e) { return !e.in("med") && e.bed>600; });
    swim({"atolla","Атолла","Atolla wyvillei",4,1.6,1},.05,Swims::Drift,{600,4500},{40,9e3},4,[](const Haunt& e) { return !e.in("med") && e.bed>800; });
    swim({"anglerfish","Чёрный удильщик","Melanocetus johnsonii",1,1.3,.4},.05,Swims::Drift,{900,3000},{60,9e3},1,[](const Haunt& e) { return oceans(e) && std::fabs(e.lat)<60 && e.bed>1200; });
    swim({"rattail","Абиссальный макрурус","Coryphaenoides armatus",1,1.8,.7},.15,Swims::Roam,{2000,4900},{.2,3},3,[](const Haunt& e) { return !e.in("med") && !e.in("arctic"); });
    swim({"dumbo","Осьминог-гримпотевтис","Grimpoteuthis",7,1.2,1},.09,Swims::Drift,{1000,5500},{.5,6},1,[](const Haunt& e) { return oceans(e) && !e.vent; });
    swim({"tripodfish","Рыба-тренога","Bathypterois grallator",0,0,0},0,Swims::Stand,{900,4700},{.32,.33},2,[](const Haunt& e) { return oceans(e) && !e.vent && within(e.lat,-27,45) && !(e.in("pacific") && within(e.lon,-179,-60)) && (e.lat<40 || e.luck<.08); });
    swim({"seapig","Морская свинья (голотурия)","Scotoplanes",8,.6,1},.004,Swims::Walk,{1200,5900},{.028,.03},14,[](const Haunt& e) { return oceans(e) && !e.vent && !(atl(e) && e.lat>20); });
    swim({"isopod","Гигантский изопод","Bathynomus giganteus",8,2,1},.02,Swims::Walk,{310,2300},{.05,.055},5,[](const Haunt& e) { return atl(e) && e.lon<-40 && within(e.lat,-15,35); });
    swim({"snailfish","Марианский морской слизень","Pseudoliparis swirei",1,3,.6},.12,Swims::Roam,{6200,8100},{.1,1.2},6,[](const Haunt& e) { return within(e.lat,10,18) && within(e.lon,140,149); });
    swim({"amphipod","Бокоплав хирондиллея","Hirondellea gigas",8,6,1},.08,Swims::Walk,{6000,11000},{.012,.05},60,[](const Haunt& e) { return e.in("pacific") && e.lon>120; });
    return all;
}
/// model, name, Latin, motion, -, sway; cells of the globe's grid in metres, share of cells taken, sizes, depths of the bed, share of its slope taken, chance to hold there
inline std::vector<Sitter> earthSitters() {
    std::vector<Sitter> all;
    const auto sit=[&](LifeModel m, double grid, double share, Range size, Range deep, double tilt, std::function<double(const Bed&, const Haunt&)> holds) { all.push_back({std::move(m),grid,share,size,deep,tilt,std::move(holds),false}); all.back().hard=all.back().m.file=="kelp"; all.back().rooted=all.back().m.file=="seagrass"; };
    sit({"staghorn","Акропора","Acropora cervicornis",0,1,0},2.2,.55,{.6,1.5},{2,25},.5,[](const Bed& h,const Haunt& e) { return caribbean(e) ? reefy(h) : 0.; });
    sit({"staghorn","Акропора","Acropora muricata",0,1,0},1.9,.62,{.6,1.6},{2,25},.5,[](const Bed& h,const Haunt& e) { return built(e) ? reefy(h) : 0.; });
    sit({"tablecoral","Столовая акропора","Acropora hyacinthus",0,1,0},3.4,.55,{.6,1.7},{2,22},.35,[](const Bed& h,const Haunt& e) { return built(e) ? reefy(h) : 0.; });
    sit({"braincoral","Лабиринтовый коралл","Pseudodiploria strigosa",0,1,0},3.6,.6,{.5,2.0},{2,35},.8,[](const Bed& h,const Haunt& e) { return caribbean(e) ? reefy(h) : 0.; });
    sit({"braincoral","Коралл-мозговик","Platygyra daedalea",0,1,0},4.4,.5,{.4,1.6},{2,30},.8,[](const Bed& h,const Haunt& e) { return built(e) ? reefy(h) : 0.; });
    sit({"seafan","Веер Венеры","Gorgonia ventalina",6,1,.10},2.6,.55,{.6,1.6},{2,20},.2,[](const Bed& h,const Haunt& e) { return caribbean(e) ? reefy(h) : 0.; });
    sit({"barrelsponge","Бочкообразная губка","Xestospongia muta",0,1,0},7,.4,{.6,1.5},{10,120},.2,[](const Bed& h,const Haunt& e) { return caribbean(e) ? reefy(h) : 0.; });
    sit({"barrelsponge","Бочкообразная губка","Xestospongia testudinaria",0,1,0},9,.35,{.6,1.4},{5,50},.2,[](const Bed& h,const Haunt& e) { return built(e) ? reefy(h) : 0.; });
    sit({"anemone","Великолепная актиния","Heteractis magnifica",6,1,.09},5.2,.5,{.8,1.4},{2,20},.8,[](const Bed& h,const Haunt& e) { return built(e) ? reefy(h) : 0.; });
    sit({"giantclam","Гигантская тридакна","Tridacna gigas",0,1,0},13,.5,{.7,1.4},{2,20},.5,[](const Bed& h,const Haunt& e) { return west(e) && within(e.lon,95,180) ? reefy(h) : 0.; });
    sit({"seastar","Синяя морская звезда","Linckia laevigata",0,1,0},4.6,.4,{.8,1.3},{1,60},1,[](const Bed& h,const Haunt& e) { return built(e) ? smooth(.1,.5,h.reef) : 0.; });
    sit({"urchin","Морской ёж-диадема","Diadema antillarum",6,1,.02},4.4,.45,{.8,1.3},{1,25},1,[](const Bed& h,const Haunt& e) { return caribbean(e) ? smooth(.1,.5,h.reef) : 0.; });
    sit({"urchin","Морской ёж-диадема","Diadema setosum",6,1,.02},4.8,.45,{.8,1.3},{1,40},1,[](const Bed& h,const Haunt& e) { return indo(e) ? smooth(.1,.5,h.reef) : 0.; });
    sit({"seagrass","Посидония","Posidonia oceanica",6,1,.5},.62,.85,{.8,1.3},{1,38},.3,[](const Bed& h,const Haunt& e) { return e.in("med") ? soft(h) : 0.; });
    sit({"kelp","Гигантская ламинария (макроцистис)","Macrocystis pyrifera",6,1,.10},3.4,.55,{.7,1.25},{5,32},0,[](const Bed& h,const Haunt& e) { return e.in("pacific") && within(e.sst,7,20) && ((within(e.lat,27,60) && within(e.lon,-155,-112)) || (e.lat<-5 && within(e.lon,-82,-68)) || (within(e.lat,-56,-38) && e.lon>144)) ? smooth(.1,.4,h.rock) : 0.; });
    sit({"seapen","Умбеллула","Umbellula",6,1,.12},13,.35,{.7,1.5},{500,6200},0,[](const Bed& h,const Haunt& e) { return !e.in("med") && !e.vent ? soft(h) : 0.; });
    // Whoever else lives at the springs is seated by Vents.h, after VentLife.h. The chimneys themselves are drawn by Vents.h, with their smoke.
    sit({"riftia","Рифтия","Riftia pachyptila",6,1,.03},2.3,.55,{.5,1.3},{1500,3600},.2,[](const Bed&,const Haunt& e) { return e.in("pacific") && e.vent && within(e.lon,-116,-84) && e.lat<28 ? std::exp(-((e.ventM/38)*(e.ventM/38))) : 0.; });
    return all;
}
inline const Swimmer& clownfish(bool eastern) {
    static const Swimmer both[2]={{{"clownfish","Рыба-клоун","Amphiprion ocellaris",1,8,.8},.16,Swims::Home,{1,15},{.1,2},4,nullptr},
                                  {{"clownfish","Рыба-клоун","Amphiprion percula",1,8,.8},.16,Swims::Home,{1,15},{.1,2},4,nullptr}};
    return both[eastern];
}

/// The seas of a computed planet, as the page writes them from sea.json, a line each, numbers and words apart by blanks:
///   sea ID KIND LATITUDE
///   body PLAN ID SHARE_OF_1000 LENGTH HEIGHT WIDTH  MAIN_R G B  SECOND_R G B  SEA SEA ...
/// An invented planet has kinds with models of their own instead (SeaMade.h):
///   kind FILE MOTION RATE STROKE WAY SPEED COUNT  DEPTH FROM TO  OVER_THE_BED FROM TO  LENGTH LOOSE|NAME|LINE|OF_A_FILM|LANDS|RANK|VOICE
/// LANDS: south north west east of every piece of the globe it lives in, a comma between two; none: everywhere. RANK is for the page. VOICE: src/Call.h.
/// WAY: 0 roams, 1 school, 2 cruises, 3 drifts, 4 walks on the bed, 5 sits on it, 6 glides down and up.
struct Computed {
    struct Sea { int id; std::string kind; double lat; };
    std::vector<Sea> seas;
    std::vector<Swimmer> swim;
    std::vector<Sitter> sit;
    /// Which of the seas a place belongs to; lat: on a planet that always shows one side to its star, degrees past its terminator into the night.
    int at(double lat, double bed, double sst) const {
        int best=-1; double least=1e9;
        for (const Sea& s:seas) {
            const double down=s.kind=="reef" ? 40 : s.kind=="coastal-sea" ? 200 : 1e5;
            const double wrong=s.kind=="sea-ice" ? (sst<0 ? 0 : 60) : bed>down ? 45 : s.kind=="open-ocean" && bed<200 ? 20 : 0;
            if (const double d=std::fabs(lat-s.lat)+wrong; d<least) { least=d; best=s.id; }
        }
        return best;
    }
    void made(const std::string& line) {
        std::vector<std::string> part; { std::istringstream all(line); for (std::string p;std::getline(all,p,'|');) part.push_back(p); } if (part.size()<4) return;
        std::istringstream in(part[0]); std::string word; LifeModel m; int way=0, count=1, loose=0; double speed=0, length=1; Range deep, off;
        if (!(in>>word>>m.file>>m.move>>m.rate>>m.stroke>>way>>speed>>count>>deep.from>>deep.to>>off.from>>off.to>>length>>loose) || way<0 || way>6) return;
        if (m.move==14) for (float* q:{&m.main[0],&m.main[1],&m.main[2],&m.second[0],&m.second[1],&m.second[2]}) { in>>*q; m.whole=length; }      // its hop, as the shader of Undersea.h takes it, in shares of this length: that of its model is only from the foremost foot to the last
        m.name=part[1]; m.line=part[2]; m.film=part[3]=="1"; m.loose=loose; if (part.size()>6) m.voice=part[6];
        std::vector<std::array<double,4>> lands; if (part.size()>4) { std::istringstream all(part[4]); for (std::string p;std::getline(all,p,',');) { std::istringstream q(p); std::array<double,4> b{}; if (q>>b[0]>>b[1]>>b[2]>>b[3]) lands.push_back(b); } }
        const auto lives=[lands](const Haunt& e) { return lands.empty() || std::any_of(lands.begin(),lands.end(),[&](const auto& b) { if (e.lat<b[0] || e.lat>b[1]) return false; for (const double turn:{-360.,0.,360.}) if (e.lon+turn>=b[2] && e.lon+turn<=b[3]) return true; return false; }); };
        if (way!=5) { constexpr Swims ways[]{Swims::Roam,Swims::School,Swims::Cruise,Swims::Drift,Swims::Walk,Swims::Walk,Swims::Glide}; swim.push_back({m,speed,ways[way],deep,off,count,lives}); return; }
        // Those that sway hold on to a stone, those that hardly do stand in the mud as well.
        const bool hard=m.stroke>.05; Sitter s; s.m=m; s.grid=std::clamp(length*(hard ? 3.4 : 6),1.4,9.); s.share=hard ? .5 : .35; s.size={.5,1.15}; s.deep=deep; s.tilt=hard ? .7 : .2; s.hard=hard;
        s.holds=[hard,lives](const Bed& q, const Haunt& e) { return !lives(e) ? 0 : smooth(.55,.8,q.up)*(hard ? smooth(.10,.45,std::max(q.rock,q.reef)) : .35+.65*smooth(.5,.2,q.rock)); }; sit.push_back(std::move(s));
    }
    explicit Computed(std::string_view text) {
        std::istringstream lines{std::string(text)};
        for (std::string line;std::getline(lines,line);) {
            std::istringstream in(line); std::string word;
            in>>word;
            if (word=="sea") { Sea s; if (in>>s.id>>s.kind>>s.lat) seas.push_back(std::move(s)); continue; }
            if (word=="kind") { made(line); continue; }
            if (word!="body") continue;
            LifeModel m; double share=0, l=0, h=0, w=0;
            in>>m.file>>m.latin>>share>>l>>h>>w;
            for (auto* c:{&m.main,&m.second}) for (float& x:*c) in>>x;
            if (!in || share<100) continue;
            std::vector<int> homes; for (int s;in>>s;) homes.push_back(s);
            const auto lives=[homes](const Haunt& e) { return std::find(homes.begin(),homes.end(),e.sea)!=homes.end(); };
            m.share=int(std::lround(share/10)); m.tinted=true;
            const auto fit=[](double x) { return float(std::clamp(x,.6,1.7)); };
            if (m.file=="plan_frond" || m.file=="plan_tuft") {
                const bool frond=m.file=="plan_frond", tall=frond && h>3;
                m.name=frond ? "Водное растение с перистыми листьями" : "Водная трава"; m.move=6; m.stroke=frond ? .10 : .32;
                if (!frond) h=std::min(h,2.);           // a tuft of blades does not hold itself up higher
                if (tall) m.file="plan_tall";
                m.scale=tall ? h/14 : h;
                Sitter s; s.m=m; s.grid=frond ? std::clamp(h*.32,.8,4.) : std::clamp(h*.9,.4,1.2); s.share=.62*m.share/100; s.size={.55,1.1}; s.deep={frond ? std::max(2.,h*.7) : 1.,45}; s.tilt=frond ? .1 : .4; s.hard=frond;
                s.holds=[lives,frond](const Bed& q, const Haunt& e) { return lives(e) ? smooth(.8,.92,q.up)*(frond ? smooth(.05,.35,q.rock) : smooth(.4,.15,q.rock)) : 0.; };
                sit.push_back(std::move(s)); continue;
            }
            double size[3]={1,1,1}, speed=.08, n=1; Swims way=Swims::Cruise;
            const auto plan=[&](const char* name, int move, double rate, double stroke, Swims go, double count, double a, double b, double c) { m.name=name; m.move=move; m.rate=rate; m.stroke=stroke; way=go; n=count; size[0]=a; size[1]=b; size[2]=c; };
            if (m.file=="plan_finned") plan("Пловец с плавниками",1,5,.55,Swims::School,16,1,.25,.18);
            else if (m.file=="plan_tentacled") plan("Мягкотелый пловец со щупальцами",7,1.5,.8,Swims::Drift,3,.645,.33,.33);
            else if (m.file=="plan_radial") plan("Дрейфующий купол",4,1.9,1,Swims::Drift,6,.36,1,1);
            else if (m.file=="plan_flippered") plan("Пловец с ластами",5,2,.9,Swims::Cruise,2,1,.246,.232);
            else continue;
            const double k=m.move==4 ? w : l/size[0];
            const float a=fit(h/k/size[1]), b=fit(w/k/size[2]), along=fit(l/k/size[0]);
            m.scale=k; m.form=m.move==4 ? std::array{1.f,along,1.f} : m.move==7 ? std::array{b,1.f,a} : std::array{1.f,a,b};
            if (m.move==1) speed=1.1*l+.1; else if (m.move==5) speed=.9*l+.2;
            swim.push_back({m,speed,way,{1,260},{.5,9e3},std::max(1,int(std::lround(n*(.4+share/1000)))),lives});
        }
    }
};
} // namespace life
} // namespace genesis::world
