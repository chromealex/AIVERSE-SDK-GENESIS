{
    int known=0,interpolated=0,theoretical=0,unknown=0;
    for (int z=1;z<=118;++z) {
        const auto quality=ionizationQuality(z);
        const int e=firstIonizationMilliEv(z);
        known+=quality=="known";
        interpolated+=quality=="interpolated";
        theoretical+=quality=="theoretical";
        unknown+=quality=="unknown";
        auto audit=[](const Ionization& v,int atoms,std::int64_t budget,int threshold) {
            CHECK(v.neutral>=0 && v.ions>=0 && v.neutral+v.ions==atoms);
            CHECK(v.ions==v.electrons);
            CHECK(v.absorbedMilliEv>=v.releasedMilliEv && v.releasedMilliEv>=0);
            CHECK(v.absorbedMilliEv<=budget);
            CHECK(v.absorbedMilliEv-v.releasedMilliEv==std::int64_t(v.ions)*threshold);
        };
        auto strict=ionize(z,10000000,1000000000000LL);
        audit(strict,10000000,1000000000000LL,e);
        CHECK(strict.ions==(quality=="known" ? 10000000 : 0));
        if (quality=="unknown") {
            CHECK(e==-1);
            auto u=ionize(z,20,1000000000000LL,0,true);
            CHECK(u.neutral==20 && !u.ions && !u.absorbedMilliEv);
            continue;
        }
        CHECK(e>0);
        auto below=ionize(z,3,e-1,0,true);
        CHECK(!below.ions && !below.absorbedMilliEv);
        auto at=ionize(z,3,e,0,true);
        CHECK(at.ions==1 && at.absorbedMilliEv==e);
        auto partial=ionize(z,5,4*e-1,2,true);
        audit(partial,5,4*e-1,e);
        CHECK(partial.ions==1 && partial.absorbedMilliEv==3*e && partial.releasedMilliEv==2*e);
        auto full=ionize(z,3,7*e,10,true);
        audit(full,3,7*e,e);
        CHECK(full.neutral==3 && !full.electrons && full.releasedMilliEv==3*e);
    }
    CHECK(known==98 && interpolated==7 && theoretical==3 && unknown==10);
    CHECK(ionizationQuality(1)=="theoretical" && firstIonizationMilliEv(1)==13598);
    CHECK(ionizationQuality(8)=="known" && firstIonizationMilliEv(8)==13618);
    CHECK(ionizationQuality(100)=="interpolated" && firstIonizationMilliEv(100)==6500);
    CHECK(ionizationQuality(118)=="unknown");
    CHECK(!ionize(8,0,500000).absorbedMilliEv);
    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(invalid([]{firstIonizationMilliEv(0);}));
    CHECK(invalid([]{ionizationQuality(119);}));
    CHECK(invalid([]{ionize(1,-1,0);}));
    CHECK(invalid([]{ionize(8,10000001,0);}));
    CHECK(invalid([]{ionize(8,1,1000000000001LL);}));
    CHECK(invalid([]{ionize(118,1,-1);}));
    CHECK(invalid([]{ionize(8,1,1,-1);}));
    CHECK(invalid([]{ionize(8,1,1,10000001);}));
}
