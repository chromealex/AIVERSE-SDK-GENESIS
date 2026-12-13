#include "AtmosphericColumn.h"
#include <iostream>
#include <limits>
#include <string_view>

using namespace aiverse::genesis;

static void check(bool ok) {
    if (!ok) throw std::runtime_error("Atmospheric column check failed");
}
static void near(double a,double b) {
    check(std::abs(a-b)<=1e-12*std::max(1.,std::abs(b)));
}
static void rejected(ColumnInputs x) {
    try {
        (void)atmosphericColumn(x);
    } catch (const std::invalid_argument&) {
        return;
    }
    throw std::runtime_error("Invalid input accepted");
}
static AtmosphericColumn diagnose(ColumnInputs x) {
    auto c=atmosphericColumn(x);
    near(c.massKg,c.pressurePa*x.areaM2/x.gravityMS2);
    near(c.pressurePa,c.waterPa+c.co2Pa+c.otherDryPa);
    near(c.dryPressurePa,c.co2Pa+c.otherDryPa);
    near(c.co2Ppm,c.co2Pa/c.dryPressurePa*1e6);
    check((c.forcingWm2.has_value())==(std::string_view(c.status)=="ok"));
    return c;
}

int main() {
    // Decimal arithmetic, independent of the C++ implementation.
    constexpr ColumnInputs standard{1,9.80665,142800,356857200,28.96,0,280,320,true};
    auto c=diagnose(standard);
    near(c.massKg,10340.8690686);
    near(c.pressurePa,101409.28365158619);
    near(c.co2Ppm,400);
    near(c.co2Pa,40.563713460634476);
    near(c.forcingWm2.value(),1.917393189828977);
    ColumnInputs x=standard;
    x.co2Mmol=199920;
    x.otherDryMmol=356800080;
    near(diagnose(x).forcingWm2.value(),3.7953856115191476);
    x.referencePpm=560;
    near(diagnose(x).forcingWm2.value(),0);
    x.co2Mmol=99960;
    x.otherDryMmol=356900040;
    near(diagnose(x).forcingWm2.value(),-3.7953856115191476);

    // Independent mass and Dalton fractions for equal amounts of three gases.
    x={2,10,1000,1000,2,1000,280,320,false};
    const auto wet=diagnose(x);
    near(wet.massKg,.0640248);
    near(wet.pressurePa,.320124);
    near(wet.co2Pa,.106708);
    near(wet.waterPa,.106708);
    near(wet.co2Ppm,500000);
    check(!wet.forcingWm2);
    x.waterMmol=0;
    near(diagnose(x).co2Ppm,wet.co2Ppm);
    x=standard;
    x.modernEarth=false;
    const auto unsupported=diagnose(x);
    check(std::string_view(unsupported.status)=="profile_unspecified" && !unsupported.forcingWm2);
    x.areaM2=2;
    near(diagnose(x).pressurePa,c.pressurePa/2);
    x.gravityMS2*=2;
    near(diagnose(x).pressurePa,c.pressurePa);
    x.co2Mmol*=2;
    x.otherDryMmol*=2;
    x.gravityMS2=standard.gravityMS2;
    near(diagnose(x).pressurePa,c.pressurePa);
    near(diagnose(x).co2Ppm,c.co2Ppm);

    int cases=0;
    for (double ppm:{0.,179.,180.,181.,280.,400.,2000.,2001.,1e6})
        for (double ref:{179.,180.,280.,2000.,2001.})
            for (double n2o:{199.,200.,320.,525.,526.}) {
                x=standard;
                x.co2Mmol=ppm*357;
                x.otherDryMmol=(1e6-ppm)*357;
                x.referencePpm=ref;
                x.meanN2OPpb=n2o;
                const auto y=diagnose(x);
                const bool valid=ppm>=180 && ppm<=2000 && ref>=180 && ref<=2000 &&
                                 n2o>=200 && n2o<=525;
                check(y.forcingWm2.has_value()==valid);
                if (!valid) check(std::string_view(y.status)=="outside_fit");
                ++cases;
            }

    for (auto field:{&ColumnInputs::areaM2,&ColumnInputs::gravityMS2,
                     &ColumnInputs::co2Mmol,&ColumnInputs::otherDryMmol,
                     &ColumnInputs::otherDryMolarG,&ColumnInputs::waterMmol,
                     &ColumnInputs::referencePpm,&ColumnInputs::meanN2OPpb})
        for (double bad:{-1.,std::numeric_limits<double>::quiet_NaN(),
                         std::numeric_limits<double>::infinity()}) {
            x=standard;
            x.*field=bad;
            rejected(x);
        }
    x=standard; x.areaM2=0; rejected(x);
    x=standard; x.gravityMS2=0; rejected(x);
    x=standard; x.otherDryMolarG=0; rejected(x);
    x=standard; x.otherDryMmol=x.co2Mmol=0; x.waterMmol=1000; rejected(x);
    x=standard; x.co2Mmol=std::numeric_limits<double>::max(); rejected(x);
    std::cout << cases << " RF domain combinations, dry and wet budgets, invalid inputs OK\n";
}
