#include "MarineAlkalinity.h"
#include <iomanip>
#include <iostream>
#include <limits>

using aiverse::genesis::marineAlkalinity;

int main() {
    const double inf=std::numeric_limits<double>::infinity();
    const double nan=std::numeric_limits<double>::quiet_NaN();
    if (marineAlkalinity(-1,2000,35,25).valid || marineAlkalinity(2300,10001,35,25).valid ||
        marineAlkalinity(2300,2000,4.9999,25).valid || marineAlkalinity(2300,2000,41,25).valid ||
        marineAlkalinity(2300,2000,35,39.851).valid || marineAlkalinity(2300,2000,35,-1).valid ||
        marineAlkalinity(nan,2000,35,25).valid || marineAlkalinity(2300,inf,35,25).valid ||
        !marineAlkalinity(0,0,5,0).valid || !marineAlkalinity(10000,10000,40,39.85).valid) return 1;
    double ta,dic,s,t;
    while (std::cin>>ta>>dic>>s>>t) {
        const auto v=marineAlkalinity(ta,dic,s,t);
        if (!v.valid || std::abs(v.co2UmolKg+v.bicarbonateUmolKg+v.carbonateUmolKg-dic)>1.e-8 ||
            std::abs(v.residualUmolKg)>=1.e-8 || !(v.phTotal>v.phSws) ||
            !(v.borateUmolKg>0 && v.borateUmolKg<432.6*std::round(1000*s)/35000)) return 2;
        std::cout<<std::setprecision(15)<<v.phTotal<<' '<<v.phSws<<' '<<v.borateUmolKg<<' '
                 <<v.co2UmolKg<<' '<<v.bicarbonateUmolKg<<' '<<v.carbonateUmolKg<<'\n';
    }
    return std::cin.eof()?0:3;
}
