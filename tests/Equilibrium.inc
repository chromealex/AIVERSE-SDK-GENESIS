{
    auto id=[](std::string_view equation) {
        for (std::size_t n=0;n<equilibria.size();++n)
            if (equilibria[n].equation==equation) return n;
        throw std::runtime_error("Missing benchmark equilibrium");
    };
    const auto carbonate=id("H+ + CO3-2 = HCO3-");
    const auto water=id("H2O = OH- + H+");
    auto contains=[](std::string_view symbol,std::size_t index) {
        const auto ids=equilibriumIndices(symbol);
        return std::find(ids.begin(),ids.end(),index)!=ids.end();
    };
    CHECK(contains("C",carbonate) && contains("O",carbonate) && contains("H",carbonate));
    CHECK(!contains("Ca",carbonate) && !contains("Co",carbonate) && !contains("C",water));
    CHECK(equilibriumIndices("c").empty() && equilibriumIndices("").empty());
    CHECK(equilibriumIndices("H O").empty() && equilibriumIndices("Xx").empty());
    CHECK(equilibriumTerms(equilibria.size()).empty());
    std::array<Activity,3> a={{{"H+",-7000},{"CO3-2",-5329},{"HCO3-",-2000}}};
    auto delta=[&](std::span<const Activity> values) {
        return equilibriumOffsetMilli(carbonate,values,298150,101325);
    };
    CHECK(delta(a)==0);
    std::swap(a[0],a[1]);
    a[2].log10Milli+=1000;
    CHECK(delta(a)==1000);
    a[2].log10Milli-=2000;
    CHECK(delta(a)==-1000);
    CHECK(!delta(std::span(a).first(2)));
    CHECK(!equilibriumOffsetMilli(carbonate,a,298151,101325));
    CHECK(!equilibriumOffsetMilli(carbonate,a,298150,101324));
    CHECK(!equilibriumOffsetMilli(equilibria.size(),a,298150,101325));
    std::array<Activity,4> extra={{a[0],a[1],a[2],a[0]}};
    CHECK(!delta(extra));
    extra[3]={"Na+",0};
    CHECK(!delta(extra));
    a[0].log10Milli=1000001;
    CHECK(!delta(a));
    const std::array<Activity,3> neutral={{{"H2O",0},{"OH-",-6997},{"H+",-7000}}};
    CHECK(equilibriumOffsetMilli(water,neutral,298150,101325)==0);
    CHECK(!equilibriumOffsetMilli(water,std::span(neutral).last(2),298150,101325));
    bool weighted=false;
    for (std::size_t i=0;i<equilibria.size();++i) {
        auto terms=equilibriumTerms(i);
        CHECK(terms.size()>=2);
        std::vector<Activity> unit;
        for (const auto& t:terms) {
            CHECK(t.coefficient && !t.species.empty());
            if (std::none_of(unit.begin(),unit.end(),[&](const auto& v){return v.species==t.species;}))
                unit.push_back({t.species,0});
        }
        const auto offset=equilibriumOffsetMilli(i,unit,298150,101325);
        CHECK(offset && *offset==int(std::round(-equilibria[i].logK*1000)));
        for (const auto& t:terms) {
            if (weighted || t.coefficient!=-2) continue;
            if (std::count_if(terms.begin(),terms.end(),[&](const auto& u){return t.species==u.species;})!=1)
                continue;
            for (auto& v:unit)
                if (v.species==t.species) v.log10Milli=-1000;
            CHECK(equilibriumOffsetMilli(i,unit,298150,101325)==int(std::round(2000-equilibria[i].logK*1000)));
            weighted=true;
        }
    }
    CHECK(weighted);
}
