// Rivers of molten rock (examples/planet/Melt.h): planet_melt alien/systems.json. The places the page of Okalina names are where it says, the station
// stands on level rock, a map of the melt is the same twice, and no herd is put on the melt.
#include "../examples/planet/Fires.h"
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Melt.h"
#include "../examples/world/FaunaPlace.h"
#include <fstream>
#include <iostream>
#include <iterator>

using namespace genesis::planet;
namespace {
int bad=0;
void check(bool ok, const std::string& what, double got=0) { if (!ok) { ++bad; std::cout<<"FAILED "<<what<<": "<<got<<"\n"; } }
}

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream f(argv[1]); const std::string all(std::istreambuf_iterator<char>(f),{}); auto a=all.find("\"id\":\"life-okalina\""); if (a==std::string::npos) a=all.find("\"id\": \"life-okalina\""); check(a!=std::string::npos,"Okalina is in the list"); if (bad) return 1;
    const auto number=[&](const char* key, std::size_t from) { auto k=all.find(std::string("\"")+key+"\"",from); k=all.find(':',k)+1; return std::strtod(all.c_str()+k,nullptr); };
    const auto campAt=all.find("\"camp\"",a); const double lat=number("lat",campAt), lon=number("lon",campAt), yard=number("yard",campAt);
    a=all.find('{',all.find("\"numbers\"",a)); auto e=a; int deep=0; do { deep+=all[e]=='{'; deep-=all[e]=='}'; ++e; } while (deep && e<all.size());
    auto text=all.substr(a,e-a); text.insert(1,"\"camp\":{\"lat\":"+std::to_string(lat)+",\"lon\":"+std::to_string(lon)+",\"yard\":"+std::to_string(yard)+"},");       // as world.js hands it over
    const auto o=imagine(text,512); const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; for (std::size_t i=0;i+2<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; };
    const auto life=rgba(o.life), soil=rgba(o.ground); auto globe=o.globe; if (globe.find("\"yard\"")==std::string::npos) globe.insert(1,"\"camp\":{\"lat\":"+std::to_string(lat)+",\"lon\":"+std::to_string(lon)+",\"yard\":"+std::to_string(yard)+"},");
    const auto s=open({globe,512,256,o.relief.data(),{256,128,life.data()},{256,128,soil.data()},{},{}}); const Melt* melt=meltOf(s.get()); check(melt,"it has rivers of melt"); if (!melt) return 1;
    const double R=s->radius(); const auto near=[&](Vec up, double x, double y) { const Vec e=normalize(cross({0,1,0},up)), n=cross(up,e); return normalize(up+e*(x/R)+n*(y/R)); };

    // The Sill: a river goes over a step of the terraces, 54 m of the 64 at once.
    { const Vec up=direction(-42.2823,-128.4891); double low=1e9, high=-1e9; int on=0; for (int j=-20;j<=20;++j) for (int i=-20;i<=20;++i) if (const auto q=melt->at(near(up,i*60,j*60),5); q.shore>0) { ++on; low=std::min(low,q.level); high=std::max(high,q.level); } check(on>40,"melt at the Sill",on); check(high-low>50,"a fall",high-low); }
    { const Vec up=direction(21.7532,69.58); double low=1e9, high=-1e9; for (int j=-8;j<=8;++j) for (int i=-8;i<=8;++i) if (const auto q=melt->at(near(up,i*60,j*60),5); q.shore>0) { low=std::min(low,q.level); high=std::max(high,q.level); } check(high-low>50,"the Curtain",high-low); }
    // The yard is level, over the melt, and the river is within reach of its boom.
    { const Vec up=direction(lat,lon); double low=1e9, high=-1e9, shore=-1e9, level=0; for (int j=-6;j<=6;++j) for (int i=-6;i<=6;++i) if (i*i+j*j<=36) { const auto d=near(up,i*yard/7,j*yard/7); if (melt->at(d,2).shore>-18) continue; const double h=s->height(d,2); low=std::min(low,h); high=std::max(high,h); }
      for (int k=0;k<72;++k) for (int r=20;r<=200;r+=10) { const auto q=melt->at(near(up,r*std::cos(k*kPi/36),r*std::sin(k*kPi/36)),2); if (q.shore>shore) { shore=q.shore; level=q.level; } }
      check(high-low<4,"level rock under the station",high-low); check(low>level+5 && low<level+30,"it stands over the melt",low-level); check(shore>0,"melt within two hundred metres",shore); }
    // Maps for the layer: whole, the same twice, with melt in the one round the Sill.
    { const Vec up=direction(-42.2823,-128.4891); const Tile t=MeltMap::round(up*R,1,R); std::vector<std::uint8_t> b, twin; growMelt(*s,t,b); growMelt(*s,t,twin); check(b.size()==sizeof(MeltMap)+MeltMap::kBytes,"size of a map",double(b.size())); check(b==twin,"the same twice"); int on=0; for (std::size_t k=sizeof(MeltMap);k<sizeof(MeltMap)+MeltMap::kBytes/2;k+=4) on+=b[k]>140; check(on>200,"melt on the map",on); }
    // Smoke of ash: it charges itself.
    { std::vector<std::uint8_t> b; growFires(*s,fires::near(direction(-22.245,69.074)*R),b); int here=0; for (std::size_t i=0;i+sizeof(Fire)<=b.size();i+=sizeof(Fire)) { Fire q; std::memcpy(&q,b.data()+i,sizeof q); check(q.ash>.8f,"ash",q.ash); here+=length(direction(q.lat,q.lon)-direction(-22.245,69.074))*R<3000; } check(here==1,"the Smith is at work",here); }
    // Herds keep off the melt, and there is room for them.
    { int dry=0, wet=0; const int level=genesis::world::faunaLevel(R); const Vec up=direction(-42.3,-128.45); double x, y; const int face=faceOf(up,x,y), m=1<<level;
      for (int j=0;j<12;++j) for (int i=0;i<12;++i) { const Tile t{face,level,std::clamp(int((x+1)*.5*m)+i-6,0,m-1),std::clamp(int((y+1)*.5*m)+j-6,0,m-1)}; std::vector<std::uint8_t> b; genesis::world::growFauna(*s,t,b); if (b.size()!=sizeof(genesis::world::Site)) { check(false,"one site a tile",double(b.size())); continue; } genesis::world::Site q; std::memcpy(&q,b.data(),sizeof q); const double shore=melt->at(genesis::world::faunaSpot(t),8).shore; if (q.dry) { ++dry; check(shore<-100,"a herd on the melt",shore); } else ++wet; }
      check(dry>40,"room for herds",dry); std::cout<<dry<<" of "<<dry+wet<<" sites are off the melt\n"; }
    std::cout<<(bad ? "FAILED" : "OK")<<"\n"; return bad!=0;
}
