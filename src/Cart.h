#pragma once
// GENESIS, the carrier a people has for the loads of one settlement, in numbers: what holds the load up, what moves it, how large, how heavy and how quick it is, how many of them the loads ask for.
// CartOf.h reckons it out of the story of the people; whoever only shows it needs nothing but this. docs/cart.md
#include "Craft.h"
#include "Hover.h"
#include "Load.h"
#include "Rig.h"
#include "Under.h"
#include "Nation.h"

namespace aiverse::genesis::cart {
/// on: Air: nothing touches the ground. Rail: a smooth track is laid in the streets.
enum class On : std::uint8_t { Ground, Rail, Thread, Below, Air, Backs, Water };      // Water: afloat in it, among those who live on the floor of the sea
struct Cart {
    bool known=false; nation::Carry carry=nation::Carry::Hoops; On on=On::Backs;       // Backs: nobody has anything better than a back, so nothing rolls there
    double loadKg=0, tareKg=0, mps=1.2, watts=0, tonsYear=0, kmEach=0;                 // of one; what the settlement moves in a year, how far
    double longM=1, wideM=1, highM=1, wheelM=0; int wheels=0, crew=0, beasts=0;        // the bed and what lies on it; wheelM: radius, 0: it has none; crew: who go with it on foot
    double many=0; bool driven=false; int id=0; int hull=-1, way=-1; double span=.45, flat=.5; cabin::Form cabin; under::Under under; craft::Form craft; hover::Form hover; rig::Rig rig; load::Form load; int blades=0; double bladeM=0;                                        // many: on the way at once in a working hour, on the streets it was told of, which may be a part of the town; driven: by a force that is not theirs nor a beast's; id: of Carriage.h; hull, way: numbers of goods::Make, what it and its way are made of; span: metres its skin bears from rib to rib; flat: 0 a skin that bellies out between its ribs, 1 boards that lie flat; cabin: the form of its body, found (Cabin.h); under: what it stands on, found (Under.h); craft: all of it if it holds itself in the air by throwing it down, found (Craft.h); hover: what holds it off the ground without blades, found (Hover.h); rig: what its axles run in, what gives, stops, turns and drives it, out of what they have come to (Rig.h); load: the body for what it carries where that is no closed one, found (Load.h), and then cabin has its size; blades: its rounds, bladeM: how far each reaches
};
} // namespace aiverse::genesis::cart
