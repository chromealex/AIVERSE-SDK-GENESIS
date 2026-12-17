// GPU-TWIN: exempt — optional scalar reference study.
#include "Surface.h"
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string_view>

int main(int argc,char** argv) {
    const std::string_view mode = argc==2 ? argv[1] : "";
    try {
        std::ostringstream data;
        data.imbue(std::locale::classic());
        data<<std::setprecision(17);
        if(mode=="--verify") systems::verify();
        else if(mode=="--scan") systems::scan(data);
        else if(mode=="--custom") systems::custom(std::cin,data);
        else {
            std::cerr<<"usage: genesis_systems[01] --verify | --scan | --custom\n";
            return 2;
        }
        std::cout<<data.str();
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr<<"System integration failed: "<<e.what()<<'\n';
        return 1;
    }
}
