// Fixed external benchmark. Adjusted radiative forcing is not OLR.
// Etminan et al. (2016), Table 1 and section 3.3. No SDK flux is modified.
#include "../../../src/Radiation.h"
#include <iomanip>
#include <iostream>

int main() {
    using aiverse::genesis::forcing::earthCO2Wm2;
    constexpr double n0=200,n1=525,m0=340,m1=3500;
    auto n2o=[](double c,double m) {
        return (.117-8e-6*c+4.2e-6*(n0+n1)/2-4.9e-6*m)*(std::sqrt(n1)-std::sqrt(n0));
    };
    auto ch4=[](double n) {
        return (.043-1.3e-6*(m0+m1)/2-8.2e-6*n)*(std::sqrt(m1)-std::sqrt(m0));
    };
    std::cout<<std::fixed<<std::setprecision(6)
             <<"perturbed,background,background_value,rf_Wm2,published_lbl_Wm2,fit_minus_lbl_Wm2,within_0_015\n";
    auto row=[](const char* gases,double bg,double rf,double published=0.) {
        if (!(rf>0))
            throw std::logic_error("Check units and overlap coefficients");
        std::cout<<gases<<','<<bg<<','<<rf<<',';
        // Preserve failed closeness tests as observations, not fit targets.
        if (published) std::cout<<published<<','<<rf-published<<','<<(std::abs(rf-published)<=.015);
        else std::cout<<",,";
        std::cout<<'\n';
    };
    if (!(n2o(180,1800)>n2o(2000,1800) && n2o(389,340)>n2o(389,3500) &&
          ch4(n0)>ch4(n1) && earthCO2Wm2(180,2000,n0)>earthCO2Wm2(180,2000,n1)))
        throw std::logic_error("Missing overlap");
    for (double n:{n0,n1}) {
        row("co2_ppm,n2o_ppb",n,earthCO2Wm2(180,2000,n));
        row("ch4_ppb,n2o_ppb",n,ch4(n));
    }
    row("n2o_ppb,co2_ppm",180,n2o(180,1800),.97);
    row("n2o_ppb,co2_ppm",2000,n2o(2000,1800),.83);
    row("n2o_ppb,ch4_ppb",340,n2o(389,340),1.02);
    row("n2o_ppb,ch4_ppb",3500,n2o(389,3500),.89);
}
