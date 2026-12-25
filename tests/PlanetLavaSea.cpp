// Molten rock of invented planets (examples/planet/Melt.h): planet_lava_sea alien.json. A sea under the star is flat, ends where its key says and has no rivers behind it on a planet that is
// cold inside; a newborn planet is molten everywhere but for rafts of crust; the maps of the layer agree with the ground; without the key nothing of a planet changes.
#include "../examples/planet/Imagine.h"
#include "../examples/planet/Melt.h"
#include <fstream>
#include <iostream>
#include <iterator>

using namespace genesis::planet;
namespace {
int bad=0;
void check(bool ok, const std::string& what, double got=0) { if (!ok) { ++bad; std::cout<<"FAILED "<<what<<": "<<got<<"\n"; } }
std::string record(const std::string& all) {
    auto a=all.find("\"vistas\":\"melt"); if (a==std::string::npos) return {}; a=all.rfind("\"numbers\":",a); if (a==std::string::npos) return {}; a=all.find('{',a);
    auto e=a; int deep=0; do { deep+=all[e]=='{'; deep-=all[e]=='}'; ++e; } while (deep && e<all.size()); return all.substr(a,e-a);
}
struct World { std::unique_ptr<Surface> ground; const Melt* melt=nullptr; };
World world(const std::string& text) {
    const auto o=imagine(text,256); const auto rgba=[](const std::vector<std::uint8_t>& v) { std::vector<std::uint8_t> q; for (std::size_t i=0;i+2<v.size();i+=3) q.insert(q.end(),{v[i],v[i+1],v[i+2],255}); return q; };
    const auto life=rgba(o.life), soil=rgba(o.ground); World w; w.ground=open({o.globe,256,128,o.relief.data(),{128,64,life.data()},{128,64,soil.data()},{},{}}); w.melt=meltOf(w.ground.get()); return w;
}
std::string with(std::string t, const std::string& keys) { const auto a=t.find("\"heatMw\":"); if (a==std::string::npos) return {}; auto e=a+9; while (t[e]!=',' && t[e]!='}') ++e; return t.replace(a,e-a,keys); }
Vec spot(int i, int n) { const double y=1-2*(i+.5)/n, r=std::sqrt(1-y*y), a=i*2.399963229728653; return {r*std::cos(a),y,r*std::sin(a)}; }
}

int main(int argc, char** argv) {
    if (argc<2) return 2;
    std::ifstream f(argv[1]); const std::string all(std::istreambuf_iterator<char>(f),{}), text=record(all); check(!text.empty(),"a planet with rivers of melt is in the list"); if (text.empty()) return 1;
    constexpr int N=20000; const World plain=world(text); check(plain.melt,"it has them"); if (!plain.melt) return 1;
    int rivers=0; for (int i=0;i<N;++i) rivers+=plain.melt->at(spot(i,N),10).shore>0; check(rivers>N*.002 && rivers<N*.15,"rivers, not a sea",double(rivers)/N);
    const World day=world(with(text,"\"heatMw\":90,\"meltSea\":0.5")), born=world(with(text,"\"heatMw\":830,\"meltSea\":-1")); check(day.melt && born.melt,"seas"); if (!day.melt || !born.melt) return 1;
    int under=0, near=0, far=0, night=0, open=0; double low=1e9, high=-1e9;
    for (int i=0;i<N;++i) {
        const Vec d=spot(i,N); const auto s=day.melt->at(d,10); if (d.x>.75) { ++near; under+=s.shore>0; } if (d.x>.6 && day.melt->seaShore(d*day.ground->radius(),d)>20000) { low=std::min(low,s.height); high=std::max(high,s.height); }
        if (d.x<0) { ++far; night+=s.shore>0; } open+=born.melt->at(d,10).shore>0;
    }
    check(under==near,"molten under the star",double(under)/near); check(night==0,"nothing runs on the night side of a cold planet",night); check(high-low<.01,"a sea is flat",high-low);
    check(open>N*.7 && open<N*.97,"a newborn planet: melt with rafts of crust",double(open)/N);
    // The map of the layer at the place under the star: all melt, at one level.
    const double R=day.ground->radius(); std::vector<std::uint8_t> b; growMelt(*day.ground,MeltMap::round({1,0,0},2,R),b); check(b.size()==sizeof(MeltMap)+MeltMap::kBytes,"size of a map",double(b.size()));
    if (b.size()==sizeof(MeltMap)+MeltMap::kBytes) { constexpr int S=MeltMap::kSide; const auto* p=b.data()+sizeof(MeltMap); int wet=0, level=0; for (int k=0;k<S*S;++k) { wet+=p[4*k]>140; level+=std::abs(int(p[4*(S*S+k)+1])-128)<=1; } check(wet>S*S*.97,"melt all over the map",double(wet)/(S*S)); check(level>S*S*.97,"level",double(level)/(S*S)); }
    double shore=0; for (int i=-400;i<=400;++i) { const double a=std::acos(.5)+i*.001; const Vec d{std::cos(a),0,std::sin(a)}; if (day.melt->seaShore(d*R,d)>0) shore=a; } check(std::fabs(shore-std::acos(.5))<.12,"the shore lies where it was asked for, radians off",shore-std::acos(.5));
    std::cout<<"rivers "<<double(rivers)/N<<", newborn "<<double(open)/N<<", shore off by "<<shore-std::acos(.5)<<"\n"<<(bad ? "FAILED" : "OK")<<"\n"; return bad!=0;
}
