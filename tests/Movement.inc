{
    const auto full=Real::fromInt(1);
    const auto none=Real{};
    const auto quarter=Real::fromRatio(1,4);
    const auto tolerance=Real::fromRatio(1,1000);
    const OriginForm land{5,6,2,552,236,180,90,true,OriginLimb::Pad,OriginFeeding::Graze};
    const auto walk=movement(land,full,none,full);
    CHECK(walk==movement(land,full,none,full));
    // Six pads give 3/4 of the maximum improvement over body contractions.
    const auto expected=Real::fromRatio(552,1000)*Real::fromRatio(88,100)*Real::fromRatio(7725,10000);
    CHECK(fxAbs(walk.speed-expected)<tolerance);
    CHECK(walk.capacity==full && walk.cost>none);
    CHECK(fxAbs(walk.cost*6-walk.oxygenDemand)<tolerance);
    const auto heavy=movement(land,full*2,none,full);
    CHECK(heavy.cost>walk.cost && heavy.speed<walk.speed);
    CHECK(heavy.oxygenDemand>walk.oxygenDemand);

    auto swimmer=land;
    swimmer.limb=OriginLimb::Paddle;
    swimmer.reachMm=swimmer.depthMm;
    CHECK(walk.speed>movement(swimmer,full,none,full).speed);
    const auto swim=movement(swimmer,full,full,full);
    CHECK(swim.speed>movement(land,full,full,full).speed);
    CHECK(swim.cost<movement(swimmer,full,none,full).cost);
    const auto deep=movement(swimmer,full*2,full,full);
    CHECK(deep.oxygenDemand-swim.oxygenDemand<heavy.oxygenDemand-walk.oxygenDemand);

    const auto tired=movement(land,full,none,quarter);
    CHECK(tired.oxygenDemand==walk.oxygenDemand);
    CHECK(tired.speed<walk.speed && tired.speed>none && tired.capacity<full);
    CHECK(fxAbs(tired.speed-walk.speed*tired.capacity)<tolerance);
    CHECK(tired.cost*6<=quarter+tolerance && tired.cost*6>quarter-tolerance);
    const auto stopped=movement(land,full,none,none);
    CHECK(stopped.speed==none && stopped.cost==none && stopped.capacity==none);
    CHECK(stopped.oxygenDemand==walk.oxygenDemand);

    const OriginForm simple{1,0,0,100,100,60,0,false,OriginLimb::None,OriginFeeding::Absorb};
    auto drift=movement(simple,full,full,full);
    CHECK(drift.speed>none && drift.speed<swim.speed && drift.cost>none && drift.cost<swim.cost);
    auto active=land;
    active.feeding=OriginFeeding::Hunt;
    CHECK(movement(active,full,none,full).oxygenDemand>walk.oxygenDemand);
    for (auto limb:{OriginLimb::Pad,OriginLimb::Paddle,OriginLimb::Strut,OriginLimb::Filament}) {
        active.limb=limb;
        for (auto gravity:{quarter,full,full*3}) {
            for (auto water:{none,quarter,full}) {
                Real last{};
                for (auto oxygen:{none,quarter,full,full*2}) {
                    auto m=movement(active,gravity,water,oxygen);
                    CHECK(m.capacity>=none && m.capacity<=full && m.speed>=last);
                    CHECK(m.cost>=none && m.cost*6<=m.oxygenDemand+tolerance);
                    CHECK(m.cost*6<=oxygen*(full-water*3/10)+tolerance);
                    last=m.speed;
                }
            }
        }
    }

    auto rejects=[](const OriginForm& form,Real g,Real water,Real oxygen) {
        try { movement(form,g,water,oxygen); }
        catch (const std::invalid_argument&) { return true; }
        return false;
    };
    CHECK(rejects(land,none,none,full));
    CHECK(rejects(land,full,full*2,full));
    CHECK(rejects(land,full,none,-quarter));
    auto invalid=land;
    invalid.appendages=0;
    CHECK(rejects(invalid,full,none,full));
    invalid=land;
    invalid.depthMm=0;
    CHECK(rejects(invalid,full,none,full));
}
