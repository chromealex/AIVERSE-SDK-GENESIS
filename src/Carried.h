#pragma once
// GENESIS, a word for what carries, for whoever tells of it: the carriers of Carriage.h are put together of what holds, pushes and leads them, and this only names what came out.
// No people is given a carrier here. docs/cart.md
#include "Carriage.h"

namespace aiverse::genesis::carried {
using nation::Said;
enum class Kind : std::uint8_t { Porter, Packbeast, Drag, Sled, Skids, Barrow, Wagon, Car, Landsail, Railcart, Cablecar, Train, Capsule, Rowboat, Barge, Raft, Sailboat, Ship, Airship, Wings, Cabin, Cushion, Magnet, Float, Beastfloat, Diver, Foot, Rollers, Walker, Crawler, Creeper, Rotor, Skimmer }; inline constexpr int kKinds=33;
inline constexpr std::array<const char*,kKinds> kNames{"porter","packbeast","drag","sled","skids","barrow","wagon","car","landsail","railcart","cablecar","train","capsule","rowboat","barge","raft","sailboat","ship","airship","wings","cabin","cushion","magnet","float","beastfloat","diver","foot","rollers","walker","crawler","creeper","rotor","skimmer"};
inline constexpr std::array<Said,kKinds> kSaid{{{"носильщик","a porter"},{"вьючный зверь","a pack beast"},{"волокуша","a drag"},{"сани за зверем","a sled behind a beast"},{"сани на гладкой колее","a sled on a smooth track"},{"ручная тележка","a handcart"},{"повозка за зверем","a cart behind a beast"},{"самоходная повозка","a cart that drives itself"},{"повозка под парусом","a cart under sail"},
    {"вагон за зверем","a wagon on rails behind a beast"},{"вагон на тяговой нити","a wagon on rails pulled by a thread"},{"поезд","a train"},{"капсула в трубе","a pod in a tube"},{"лодка на вёслах","a rowing boat"},{"баржа за зверем","a barge behind a beast"},{"плот по течению","a raft on the stream"},{"парусное судно","a sailing ship"},{"судно с двигателем","a ship with an engine"},
    {"воздушный корабль на лёгком газе","an airship"},{"крылатая машина","a winged craft"},{"кабина на нити","a cabin on a thread"},{"машина на сжатом воздухе","a craft on pressed air"},{"поезд на магнитах","a train on magnets"},{"поплавок, который тянут сами","a float they tow themselves"},{"поплавок за зверем","a float behind a beast"},{"подводное судно","a ship under water"},
    {"пешком","on foot"},{"груз на катках","a load on rollers"},{"машина на ногах","a walking machine"},{"машина на гусеницах","a crawler"},{"ползущая машина","a creeping machine"},{"машина на винтах","a craft on blades"},{"машина на крыльях у самой воды","a craft on wings close over the water"}}};
/// wet: of those who live under water, whose floats never see the surface.
inline Kind kindOf(const carriage::Carrier& c, bool wet) {
    using namespace carriage; if (c.way==Way::Tube) return Kind::Capsule; const bool own=c.push==Push::Walk, beast=c.push==Push::Beasts, rail=c.way==Way::Rail;
    switch (c.bear) { case Bear::Back: return beast ? Kind::Packbeast : c.crew<.01 ? Kind::Foot : Kind::Porter; case Bear::Slide: return rail ? Kind::Skids : beast ? Kind::Sled : own ? Kind::Drag : Kind::Skids; case Bear::Roll: return c.push==Push::Sail ? Kind::Landsail : rail ? (beast ? Kind::Railcart : own ? Kind::Barrow : c.push==Push::Pull ? Kind::Cablecar : Kind::Train) : beast ? Kind::Wagon : own ? Kind::Barrow : Kind::Car;
        case Bear::Swim: if (wet) return beast ? Kind::Beastfloat : own ? Kind::Float : Kind::Diver; return c.push==Push::Sail ? Kind::Sailboat : c.push==Push::Drift ? Kind::Raft : beast ? Kind::Barge : own ? Kind::Rowboat : Kind::Ship; case Bear::Lift: return Kind::Airship; case Bear::Wing: return Kind::Wings; case Bear::Hang: return Kind::Cabin; case Bear::Cushion: return Kind::Cushion; case Bear::Field: return Kind::Magnet;
        case Bear::Logs: return Kind::Rollers; case Bear::Legs: return Kind::Walker; case Bear::Tread: return Kind::Crawler; case Bear::Creep: return Kind::Creeper; case Bear::Blow: return Kind::Rotor; case Bear::Skim: return Kind::Skimmer; }
    return Kind::Porter;
}
} // namespace aiverse::genesis::carried
