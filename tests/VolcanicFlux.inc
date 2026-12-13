{
    auto flux=startVolcanicFlux(50000,30000,700,100);
    CHECK(flux.tick==0 && flux.targetH2Permille==700 && flux.actualH2Permille==-1);
    CHECK(flux.remainingCO2Mmol==50000 && flux.remainingH2Mmol==30000);
    VolcanicFlux replay{},reverse{},small{},full{},absent{},depleted{},maximum{};
    std::int64_t requestedC=0,requestedH=0;
    for (int tick=1;tick<=512;++tick) {
        const auto old=flux;
        const int activity=tick%7 ? (tick*379)%1001 : 0;
        advanceVolcanicFlux(flux,tick,activity,50000,30000,700,100);
        advanceVolcanicFlux(replay,tick,activity,50000,30000,700,100);
        advanceVolcanicFlux(reverse,tick,activity,30000,50000,300,900);
        CHECK(replay==flux && flux.tick==tick);
        CHECK(flux.targetH2Permille==700-(600*(tick-1)+255)/511);
        CHECK(flux.targetH2Permille+reverse.targetH2Permille==1000);
        CHECK(flux.co2Mmol==reverse.h2Mmol && flux.h2Mmol==reverse.co2Mmol);
        CHECK(flux.remainingCO2Mmol==old.remainingCO2Mmol-flux.co2Mmol);
        CHECK(flux.remainingH2Mmol==old.remainingH2Mmol-flux.h2Mmol);
        CHECK(flux.remainingCO2Mmol+flux.totalCO2Mmol==50000);
        CHECK(flux.remainingH2Mmol+flux.totalH2Mmol==30000);
        requestedC+=80000LL*activity*(1000-flux.targetH2Permille);
        requestedH+=80000LL*activity*flux.targetH2Permille;
        CHECK(requestedC==512000000LL*flux.totalCO2Mmol+flux.carryCO2);
        CHECK(requestedH==512000000LL*flux.totalH2Mmol+flux.carryH2);
        const int amount=flux.h2Mmol+flux.co2Mmol;
        CHECK(flux.actualH2Permille==(amount ? (2000*flux.h2Mmol+amount)/(2*amount) : -1));
        if (!activity) {
            CHECK(!amount && flux.carryH2==old.carryH2 && flux.carryCO2==old.carryCO2);
        }

        advanceVolcanicFlux(small,tick,1000,1,1,500,500);
        CHECK(small.h2Mmol==(tick==512) && small.co2Mmol==(tick==512));
        advanceVolcanicFlux(full,tick,1000,50000,30000,700,100);
        advanceVolcanicFlux(maximum,tick,1000,100000,100000,1000,0);
        advanceVolcanicFlux(absent,tick,1000,0,0,700,100);
        CHECK(absent.actualH2Permille==-1 && !absent.totalCO2Mmol && !absent.totalH2Mmol);
        advanceVolcanicFlux(depleted,tick,1000,99999,1,500,500);
        CHECK(depleted.h2Mmol==(tick==1) && !depleted.remainingH2Mmol && !depleted.carryH2);
        CHECK(depleted.totalCO2Mmol==50000*tick/512);
        if (tick>1) CHECK(depleted.actualH2Permille==0);
    }
    CHECK(full.targetH2Permille==100 && full.remainingH2Mmol==0 && full.totalH2Mmol==30000);
    CHECK(full.remainingCO2Mmol==2000 && full.totalCO2Mmol==48000);
    CHECK(!full.carryCO2 && !full.carryH2);
    CHECK(maximum.totalH2Mmol==100000 && maximum.totalCO2Mmol==100000);
    CHECK(!maximum.carryH2 && !maximum.carryCO2);

    auto invalid=[](auto operation) {
        try { operation(); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    for (int n:{-1,100001}) {
        CHECK(invalid([&]{startVolcanicFlux(n,1,100,500);}));
        CHECK(invalid([&]{startVolcanicFlux(1,n,100,500);}));
    }
    for (int n:{-1,1001}) {
        CHECK(invalid([&]{startVolcanicFlux(1,1,n,500);}));
        CHECK(invalid([&]{startVolcanicFlux(1,1,100,n);}));
    }
    auto initial=startVolcanicFlux(50000,30000,700,100);
    const auto rejects=[&](VolcanicFlux v,int tick,int activity,int carbon=50000,int late=100) {
        const auto before=v;
        return invalid([&]{advanceVolcanicFlux(v,tick,activity,carbon,30000,700,late);}) && before==v;
    };
    CHECK(rejects(initial,0,500) && rejects(initial,2,500) && rejects(flux,513,500));
    CHECK(rejects(initial,1,1001) && rejects(initial,1,-1) && rejects(initial,1,1000,49999));
    advanceVolcanicFlux(initial,1,1000,50000,30000,700,100);
    CHECK(initial.co2Mmol==46 && initial.h2Mmol==109 && initial.actualH2Permille==703);
    CHECK(rejects(initial,2,500,50001) && rejects(initial,2,500,50000,101));
    auto corrupt=initial;
    ++corrupt.remainingH2Mmol;
    CHECK(rejects(corrupt,2,500));
    corrupt=initial;
    corrupt.carryCO2=512000000;
    CHECK(rejects(corrupt,2,500));
}
