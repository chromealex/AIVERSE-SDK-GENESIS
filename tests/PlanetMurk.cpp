// The map of silt in the sea (examples/planet/Murk.h) with the file that is shipped: muddy and clear coasts as they were measured, no steps, junk refused.
#include "../examples/planet/Murk.h"
#include "../examples/planet/SeaTint.h"
#include <cstdio>
#include <fstream>
#include <iterator>

int main(int argc, char** argv) {
    int bad=0; const auto check=[&](bool ok, const char* what) { if (!ok) { std::printf("FAILED: %s\n",what); ++bad; } };
    std::ifstream in(argc>1 ? argv[1] : "",std::ios::binary); const std::vector<std::uint8_t> file((std::istreambuf_iterator<char>(in)),{});
    genesis::planet::Murk m; check(m.empty() && m.at(23.03,70.22)==0,"without a file all is clear"); check(m.open(file),"the file opens");
    enum { Clear, Silt, Algae, Peat, Milk };
    struct { const char* name; double lat, lon; int kind; } places[]{{"Kandla creek",23.03,70.223,Silt},{"mouth of the Amazon",0,-50.3,Silt},{"mouth of the Yangtze",31.3,121.9,Silt},{"mouth of the Ganges",21.8,90.5,Silt},{"La Plata",-34.7,-57.8,Silt},
        {"Brac",43.2,16.5,Clear},{"Paphos",34.75,32.38,Clear},{"the banks of the Bahamas",24.5,-77.8,Clear},{"Maldives",4.2,73.5,Clear},{"Baikal",52,105.5,Clear},{"west of Lake Erie",41.75,-83.2,Algae},{"Lagoon of Venice",45.4,12.4,Algae},
        {"Rio Negro",-3.05,-60.35,Peat},{"Okeechobee",26.95,-80.8,Peat},{"White Sea",64.5,38,Peat},{"Pukaki",-44.1,170.17,Milk}};
    for (const auto& p:places) {
        const auto w=m.look(p.lat,p.lon); std::printf("%-26s %.3f %.3f %.3f  silt %.2f algae %.2f peat %.2f, sight %.1f m\n",p.name,w.color[0],w.color[1],w.color[2],w.silt,w.algae,w.peat,w.sight());
        check(w.known,p.name); check(std::abs(w.silt+w.algae+w.peat-w.thick)<1e-4f,"the shares make up the whole");
        check(p.kind==Silt ? w.silt>.8f && w.sight()<1.5 && w.color[0]>w.color[2] : p.kind==Algae ? w.algae>.5f && w.color[1]>w.color[0]*1.8f && w.sight()<4 : p.kind==Peat ? w.peat>.2f && w.color[2]<w.color[0]
            : p.kind==Milk ? w.color[1]+w.color[2]>.06f && w.color[0]<.02f : w.thick<.1f && w.sight()>30,p.name);
    }
    check(!m.look(0,-150).known && m.at(0,-150)==0,"far out nobody measured");
    // Seas nobody has seen: by the plants, the oxygen and the rain of their planet.
    const auto sea=[](const char* is, const char* oxygen, const char* rain, const char* rest) { return genesis::planet::SeaTint::of(genesis::planet::Json(std::string("{\"seed\":\"77\",\"radiusKm\":6000,\"sea\":\"water\",\"warmC\":[4,16],\"rainMm\":")+rain+",\"make\":{\"env\":[1000,100000,"+oxygen+",10,1000,500,600,"+rain+",400,0,0,0,0,0],\"is\":["+is+"]}"+rest+"}")); };
    struct Mean { double r=0, g=0, b=0, thick=0, least=1, most=0; }; const auto mean=[](const genesis::planet::SeaTint& t) { Mean o; int n=0; for (double lat=-60;lat<=60;lat+=3) for (double lon=0;lon<360;lon+=3) { const auto w=t.at(genesis::planet::direction(lat,lon)); ++n; o.r+=w.color[0]; o.g+=w.color[1]; o.b+=w.color[2]; o.thick+=w.thick; o.least=std::min(o.least,double(w.thick)); o.most=std::max(o.most,double(w.thick)); } o.r/=n; o.g/=n; o.b/=n; o.thick/=n; return o; };
    const char* red=",\"plants\":{\"canopy\":{\"habit\":\"tree\",\"leafColor\":[0.30,0.06,0.05]}}";
    const auto dead=sea("1,0,0,1","0","100",""), green=sea("1,1,0,1","210","100",""), crimson=sea("1,1,1,1","210","100",red), rainy=sea("1,0,0,1","50","2600",""), bare=sea("1,0,0,1","50","100","");
    check(!bare,"no life, no rain, no iron: the plain sea"); check(dead && green && crimson && rainy,"the others have a colour of their own");
    if (dead && green && crimson && rainy) {
        const Mean d=mean(*dead), g=mean(*green), c=mean(*crimson), r=mean(*rainy); for (const auto& [n,x]:{std::pair{"without oxygen",d},{"green life",g},{"red life",c},{"rain",r}}) std::printf("%-15s %.3f %.3f %.3f  thick %.2f (%.2f to %.2f)\n",n,x.r,x.g,x.b,x.thick,x.least,x.most);
        check(d.g>d.b*1.4 && d.g>d.r*2.5,"iron makes the shallows green"); check(g.g>g.r*1.5 && g.most>.4 && g.least<.05,"plankton in places"); check(c.r>c.g,"red plants, red water"); check(r.r>g.r && r.most>.8 && r.least<.05,"soil at the mouths of rivers");
    }
    double last=m.at(22.6,69.5), step=0; for (double lon=69.5;lon<71;lon+=.0005) { const double k=m.at(22.6,lon); step=std::max(step,std::abs(k-last)); last=k; } check(step<.03,"no steps between cells");
    check(std::abs(m.at(65,180-1e-9)-m.at(65,-180+1e-9))<1e-3,"the date line is no edge");
    // An eye that comes from the Bahamas to the mouth of the Yangtze: at once the water there, on foot by degrees, and at rest it gets there and stops.
    struct Water { double sight=0; float color[3]{}; double silt=0, algae=0, peat=0; }; const auto water=[&](double lat, double lon) { const auto w=m.look(lat,lon); return Water{w.sight(),{w.color[0],w.color[1],w.color[2]},w.silt,w.algae,w.peat}; };
    const Water clear=water(24.5,-77.8), mud=water(31.3,121.9); const auto same=[](const Water& a, const Water& b) { return a.sight==b.sight && a.color[0]==b.color[0] && a.silt==b.silt; };
    genesis::planet::WaterRound<Water> round; check(same(round.lead(clear,0,.016),clear),"the first water is taken as it is");
    check(same(round.lead(mud,1.3e7,.016),mud) && !round.turning(),"after a flight nothing is left of the last place");
    round.lead(clear,1.3e7,.016); const Water first=round.lead(mud,2,.016); check(first.sight<clear.sight && first.sight>mud.sight*2 && round.turning(),"beside it the water turns by degrees");
    int frames=1; while (round.turning() && frames<2000) { round.lead(mud,0,.016); ++frames; } check(frames>60 && frames<700 && same(round.lead(mud,0,.016),mud),"at rest it gets there and stops");
    check(!m.open({file.data(),file.size()-1}) && m.empty(),"a torn file is refused");
    return bad ? 1 : 0;
}
