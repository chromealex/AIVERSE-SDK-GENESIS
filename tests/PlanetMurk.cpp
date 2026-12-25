// The map of silt in the sea (examples/planet/Murk.h) with the file that is shipped: muddy and clear coasts as they were measured, no steps, junk refused.
#include "../examples/planet/Murk.h"
#include <cstdio>
#include <fstream>
#include <iterator>

int main(int argc, char** argv) {
    int bad=0; const auto check=[&](bool ok, const char* what) { if (!ok) { std::printf("FAILED: %s\n",what); ++bad; } };
    std::ifstream in(argc>1 ? argv[1] : "",std::ios::binary); const std::vector<std::uint8_t> file((std::istreambuf_iterator<char>(in)),{});
    genesis::planet::Murk m; check(m.empty() && m.at(23.03,70.22)==0,"without a file all is clear"); check(m.open(file),"the file opens");
    struct { const char* name; double lat, lon, least, most; } places[]{{"Kandla creek",23.03,70.223,.8,1},{"mouth of the Amazon",0,-50.3,.8,1},{"mouth of the Yangtze",31.3,121.9,.6,1},{"mouth of the Ganges",21.8,90.5,.6,1},
        {"Bristol Channel",51.4,-3.1,.6,1},{"Brac",43.42,16.5,0,.05},{"Paphos",34.76,32.40,0,.05},{"Arica",-18.5,-70.33,0,.05},{"white sand of Bimini",25.7,-79.2,0,.05},{"Bora Bora",-16.5,-151.75,0,.05},{"middle of the Pacific",0,-140,0,0}};
    for (const auto& p:places) { const double k=m.at(p.lat,p.lon); std::printf("%-22s %.2f\n",p.name,k); check(k>=p.least && k<=p.most,p.name); }
    double last=m.at(22.6,69.5), step=0; for (double lon=69.5;lon<71;lon+=.0005) { const double k=m.at(22.6,lon); step=std::max(step,std::abs(k-last)); last=k; } check(step<.03,"no steps between cells");
    check(std::abs(m.at(65,180-1e-9)-m.at(65,-180+1e-9))<1e-3,"the date line is no edge");
    check(!m.open({file.data(),file.size()-1}) && m.empty(),"a torn file is refused");
    return bad ? 1 : 0;
}
