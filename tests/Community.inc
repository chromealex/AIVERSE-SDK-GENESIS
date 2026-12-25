{
    auto fraction=[](int n){return Real::fromRatio(n,1000);};
    Habitat habitat{fraction(700),fraction(660),Real::fromInt(15),fraction(200)};
    Cell rich{fraction(800),fraction(160),fraction(650),fraction(300)};
    Cell dim{fraction(800),fraction(160),fraction(300),fraction(650)};
    auto sun=founders(), shade=founders(), replay=founders();
    CHECK(sun.used==1 && sun.alive==1 && sun.branches==0 && sun.extinct==0);
    CHECK(sun.photoShare==fraction(500) && sun.diversity==Real{});
    for (int tick=0;tick<maxGenerations;++tick) {
        advanceCommunity(sun,habitat,rich,tick);
        advanceCommunity(shade,habitat,dim,tick);
        advanceCommunity(replay,habitat,rich,tick);
        CHECK(sun.ecology.populations==replay.ecology.populations && sun.lines==replay.lines);
        CHECK(sun.detritus==replay.detritus);
        CHECK(sun.alive+sun.extinct==sun.used && sun.used==sun.branches+1);
        CHECK(sun.used<=static_cast<int>(sun.lines.size()));
        for (auto v : {sun.producers,sun.grazers,sun.predators,sun.recyclers,sun.photoShare,sun.diversity})
            CHECK(v>=Real{} && v<=Real::fromInt(1));
        for (int i=0;i<sun.used;++i) {
            const auto& line=sun.lines[i];
            CHECK(line.id==i+1 && line.born<=tick+1);
            CHECK((communityCount(sun,line.id)>0)==(line.died<0));
            if (!i) continue;
            CHECK(line.parent>=1 && line.parent<line.id);
            const auto& parent=sun.lines[line.parent-1];
            CHECK(parent.born<line.born && (parent.died<0 || parent.died>line.born));
            CHECK(std::abs(parent.photoPermille-line.photoPermille)==150);
        }
        if (tick==23) {
            CHECK(sun.branches==1 && sun.diversity>Real{});
            CHECK(sun.lines[1].photoPermille==650 && shade.lines[1].photoPermille==350);
        }
    }
    CHECK(sun.photoShare>fraction(500) && shade.photoShare<fraction(500));

    // Remove one guild in an otherwise identical founder state, before the first tick.
    auto control=founders(), noGrazers=founders(), noPredators=founders(), noRecycling=founders();
    noGrazers.ecology.populations.at({1,101})={};
    noPredators.ecology.populations.at({1,102})={};
    noRecycling.ecology.populations.at({1,103})={};
    for (auto* sample : {&control,&noGrazers,&noPredators,&noRecycling})
        advanceCommunity(*sample,habitat,rich,0);
    CHECK(noGrazers.producers>control.producers && noGrazers.predators<control.predators);
    CHECK(noPredators.grazers>control.grazers && noRecycling.producers<control.producers);
    bool rejected=false;
    try { advanceCommunity(control,habitat,rich,0); }
    catch (const std::invalid_argument&) { rejected=true; }
    CHECK(rejected && control.ecology.lastTick==0);

    auto collapse=founders();
    for (int tick=0;tick<192;++tick) advanceCommunity(collapse,Habitat{},Cell{},tick);
    CHECK(collapse.alive==0 && collapse.extinct==collapse.used && collapse.lines[0].died>0);
    CHECK(collapse.producers==Real{} && collapse.grazers==Real{} && collapse.predators==Real{});
    CHECK(collapse.photoShare==Real{} && collapse.diversity==Real{});
    advanceCommunity(collapse,habitat,rich,192);
    CHECK(collapse.alive==0 && collapse.used==1);
}
