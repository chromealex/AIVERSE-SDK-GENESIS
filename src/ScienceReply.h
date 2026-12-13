#pragma once
#include "AtmosphericColumn.h"
#include "AirSeaCarbon.h"
#include "MarineAlkalinity.h"
#include "SeasonalClimate.h"
#include "engine/platform/PluginJson.h"
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string_view>

namespace aiverse::genesis::science {
using plugins::json::Value;

inline Value real(double n) {
    if (!std::isfinite(n)) throw std::invalid_argument("Non-finite diagnostic");
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream<<std::setprecision(std::numeric_limits<double>::max_digits10)<<n;
    return Value::number(stream.str());
}

inline void fields(const Value& obj,std::initializer_list<std::string_view> names) {
    if (!obj.isObject()) throw std::invalid_argument("Expected diagnostic object");
    for (const auto& [key,v]:obj.obj)
        if (obj.find(key)!=&v || std::find(names.begin(),names.end(),key)==names.end())
            throw std::invalid_argument("Unexpected or duplicate field: "+key);
}

inline double value(const Value& obj,const char* key,
                    double fallback=std::numeric_limits<double>::quiet_NaN()) {
    const auto* v=obj.find(key);
    if (!v && std::isfinite(fallback)) return fallback;
    if (v && v->type==Value::Type::Number) {
        const auto n=v->num(std::numeric_limits<double>::quiet_NaN());
        if (std::isfinite(n)) return n;
    }
    throw std::invalid_argument(std::string("Expected finite number: ")+key);
}

inline int count(const Value& obj,const char* name,int fallback) {
    const auto n=value(obj,name,fallback);
    if (n<0 || n>4096 || n!=std::floor(n)) throw std::invalid_argument("Expected integer count");
    return int(n);
}

inline AtmosphericColumn column(const Value& obj) {
    fields(obj,{"areaM2","gravityMS2","co2Mmol","otherDryMmol","otherDryMolarG",
                "waterMmol","referencePpm","meanN2OPpb","modernEarth"});
    const auto* flag=obj.find("modernEarth");
    if (flag && flag->type!=Value::Type::Bool) throw std::invalid_argument("Expected boolean modernEarth");
    const bool modern=flag && flag->boolean();
    ColumnInputs p{};
    p.modernEarth=modern;
    p.areaM2=value(obj,"areaM2");
    p.gravityMS2=value(obj,"gravityMS2");
    p.co2Mmol=value(obj,"co2Mmol");
    p.otherDryMmol=value(obj,"otherDryMmol");
    p.otherDryMolarG=value(obj,"otherDryMolarG");
    p.waterMmol=value(obj,"waterMmol",0);
    p.referencePpm=value(obj,"referencePpm",0);
    p.meanN2OPpb=value(obj,"meanN2OPpb",0);
    if (modern && (!obj.find("referencePpm") || !obj.find("meanN2OPpb")))
        throw std::invalid_argument("Missing CO2 baseline or N2O average");
    return atmosphericColumn(p);
}

inline Value describe(const AtmosphericColumn& c) {
    auto out=Value::object();
    out.set("massKg",real(c.massKg)).set("pressurePa",real(c.pressurePa))
       .set("dryPressurePa",real(c.dryPressurePa)).set("co2Pa",real(c.co2Pa))
       .set("otherDryPa",real(c.otherDryPa)).set("waterPa",real(c.waterPa))
       .set("co2Ppm",real(c.co2Ppm)).set("status",Value::string(c.status))
       .set("forcingWm2",c.forcingWm2 ? real(*c.forcingWm2) : Value{});
    return out;
}

inline Value brine(const Value& obj) {
    fields(obj,{"salinity","temperatureC"});
    const auto v=planetary::ocean::seaIceBrine(value(obj,"salinity"),value(obj,"temperatureC"));
    auto out=Value::object();
    out.set("valid",Value::boolean_(v.valid));
    if (v.valid) out.set("salinityGKg",real(v.salinityGKg)).set("brineKg",real(v.brineKg))
        .set("iceKg",real(v.iceKg)).set("saltKg",real(v.saltKg))
        .set("liquidWaterKg",real(v.liquidWaterKg)).set("latentJ",real(v.latentJ));
    return out;
}

inline Value windFlux(const Value& obj) {
    fields(obj,{"temperatureC","rmsWind10MS","airMinusWaterUatm"});
    const auto v=openWaterCO2(value(obj,"temperatureC"),value(obj,"rmsWind10MS"),value(obj,"airMinusWaterUatm"));
    auto out=Value::object();
    out.set("valid",Value::boolean_(v.valid)).set("salinity",real(35));
    if (v.valid) out.set("schmidt",real(v.schmidt)).set("kCmHour",real(v.kCmHour))
        .set("k0MolLAtm",real(v.k0MolLAtm)).set("fluxMmolM2Day",real(v.fluxMmolM2Day));
    return out;
}

inline Value chemistry(const Value& obj,bool cold=false,bool balance=false) {
    SurfaceChemistry sample{balance};
    if (balance) {
        fields(obj,{"taUmolKg","dicUmolKg","salinity","temperatureC","phosphateUmolKg","silicateUmolKg"});
        if (obj.find("phosphateUmolKg") || obj.find("silicateUmolKg")) {
            sample.phosphateUmolKg=value(obj,"phosphateUmolKg");
            sample.silicateUmolKg=value(obj,"silicateUmolKg");
        }
    } else fields(obj,{"taUmolKg","dicUmolKg","salinity","temperatureC"});
    const auto v=marineAlkalinity(value(obj,"taUmolKg"),value(obj,"dicUmolKg"),
                                  value(obj,"salinity"),value(obj,"temperatureC"),cold,sample);
    auto out=Value::object();
    out.set("valid",Value::boolean_(v.valid));
    if (cold) out.set("ancillaryExtrapolation",Value::boolean_(v.valid && value(obj,"temperatureC")<0));
    if (v.valid) {
        if (balance) {
            out.set("coldWeight",real(v.coldWeight));
            const bool supplied=obj.find("phosphateUmolKg")!=nullptr;
            out.set("nutrientsSupplied",Value::boolean_(supplied));
            if (supplied) out.set("phosphateAlkalinityUmolKg",real(v.phosphateAlk))
                             .set("silicateAlkalinityUmolKg",real(v.silicateAlk));
        }
        out.set("phTotal",real(v.phTotal)).set("phSws",real(v.phSws))
           .set("borateUmolKg",real(v.borateUmolKg)).set("residualUmolKg",real(v.residualUmolKg))
           .set("co2UmolKg",real(v.co2UmolKg)).set("bicarbonateUmolKg",real(v.bicarbonateUmolKg))
           .set("carbonateUmolKg",real(v.carbonateUmolKg));
    }
    return out;
}

inline void oceanMap(season::Inputs& p,const Value& map) {
    if (map.type!=Value::Type::String || map.s.size()!=32*65-1)
        throw std::invalid_argument("Expected 32 rows of 64 land or ocean cells");
    p.oceanColumns.fill(0);
    for (int i=0;i<32;++i) {
        if (i && map.s[i*65-1]!='\n') throw std::invalid_argument("Invalid map separator");
        for (int k=0;k<64;++k) {
            char cell=map.s[65*i+k];
            if (cell=='.') p.oceanColumns[i]|=std::uint64_t{1}<<k;
            else if (cell!='#') throw std::invalid_argument("Expected . or # in land map");
        }
    }
}

inline Value seasonal(const Value& obj) {
    fields(obj,{"luminositySolar","semimajorAU","eccentricity","tiltDeg","periapsisDeg",
                "albedo","emissivity","heatCapacityJm2K","conductanceWm2K","initialK","salinity",
                "days","years","sourceRegion","landMap","column","forcingWm2","periods"});
    season::Inputs p{};
    p.luminositySolar=value(obj,"luminositySolar",p.luminositySolar);
    p.semimajorAU=value(obj,"semimajorAU",p.semimajorAU);
    p.eccentricity=value(obj,"eccentricity",p.eccentricity);
    p.tiltDeg=value(obj,"tiltDeg",p.tiltDeg);
    p.periapsisDeg=value(obj,"periapsisDeg",p.periapsisDeg);
    p.albedo=value(obj,"albedo",p.albedo);
    p.emissivity=value(obj,"emissivity",p.emissivity);
    p.heatCapacityJm2K=value(obj,"heatCapacityJm2K",p.heatCapacityJm2K);
    p.conductanceWm2K=value(obj,"conductanceWm2K",p.conductanceWm2K);
    p.initialK=value(obj,"initialK",p.initialK);
    p.salinity=value(obj,"salinity",p.salinity);
    p.days=count(obj,"days",p.days);
    p.years=count(obj,"years",p.years);
    p.sourceRegion=count(obj,"sourceRegion",p.sourceRegion);
    if (const auto* map=obj.find("landMap")) oceanMap(p,*map);
    auto out=Value::object();
    if (const auto* gas=obj.find("column")) {
        if (obj.find("forcingWm2")) throw std::invalid_argument("Duplicate radiative forcing");
        const auto c=column(*gas);
        if (!c.forcingWm2) throw std::invalid_argument("No valid modern CO2 forcing for column");
        p.forcingWm2=*c.forcingWm2;
        out.set("column",describe(c));
    } else p.forcingWm2=value(obj,"forcingWm2",0);
    const auto r=season::simulate(p);
    auto bands=[](const auto& values) {
        auto result=Value::array();
        for (auto v:values) result.push(real(v));
        return result;
    };
    out.set("days",Value::number(p.days)).set("years",Value::number(p.years))
       .set("sourceRegion",Value::number(p.sourceRegion)).set("forcingWm2",real(p.forcingWm2))
       .set("freezingK",real(r.freezingK)).set("annualWm2",real(r.annualWm2))
       .set("maxResidualWm2",real(r.maxResidualWm2)).set("driftK",real(r.driftK))
       .set("meanWm2",bands(r.meanWm2)).set("minK",bands(r.minK)).set("maxK",bands(r.maxK))
       .set("endK",bands(r.endK)).set("liquidDays",bands(r.liquidDays))
       .set("longestLiquidDays",bands(r.longestLiquidDays))
       .set("persistentMask",Value::number(r.persistentMask)).set("reachableMask",Value::number(r.reachableMask))
       .set("refugeDays",Value::number(r.refugeDays));
    if (obj.find("periods")) out.set("dailyWm2",bands(season::daily(p,value(obj,"periods"))));
    return out;
}

inline std::string reply(const std::string& method,const std::string& args) {
    Value obj;
    if (args.size()>8192 || !plugins::json::parse(args,obj))
        throw std::invalid_argument("Expected JSON up to 8192 bytes");
    auto result=method=="atmosphericColumn" ? describe(column(obj)) :
                method=="seaIceBrine" ? brine(obj) :
                method=="openWaterCO2" ? windFlux(obj) :
                method=="oceanAlkalinity" ? chemistry(obj,true,true) :
                method=="coldAlkalinity" ? chemistry(obj,true) :
                method=="marineAlkalinity" ? chemistry(obj) : seasonal(obj);
    const bool cold=method=="coldAlkalinity" || method=="seaIceBrine" || method=="openWaterCO2";
    result.set("schema",Value::number(method=="oceanAlkalinity"?25:cold?24:22)).set("experiment",Value::string(method));
    return plugins::json::dump(result);
}
} // namespace aiverse::genesis::science
