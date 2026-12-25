#pragma once
// For a build without the Death Star (-DGENESIS_NO_STATION=ON, the Mac application): empty stands-ins for Station.h, Deck.h and DeckLayer.h. No such body is ever made there,
// so none of these is called with one; World.cpp stays the same but for the place where the station would be created. tools/desktop/without.py takes it out of the page.
#include "Layer.h"
#include <memory>
#include <string>

namespace genesis::world::deck {
enum Stop { Mouth, GreatHangar, SmallHangar, Port, Reactor, Cabin };
inline constexpr int kStops=1, kLevels=1, kCore=0;
inline constexpr int nodeOf(Stop, int=0) { return -1; }
inline constexpr int entryOf(Stop) { return 0; }
inline constexpr int kButtonCount=1, kDuct=0;
struct Button { int level=0; Stop stop=Mouth; };
inline constexpr Button kButtons[kButtonCount]={};
inline constexpr int kDoors[kLevels]={-1};
inline constexpr int buttonOf(int) { return -1; }
namespace lift { inline constexpr int kWide=640, kHigh=96, kRows=20, kWords=20;
struct Trip { bool on() const { return false; } int to() const { return -1; } int held() const { return -1; } double speed() const { return 0; } double seconds() const { return 0; } double where() const { return 0; } }; }
struct Gate { double lon=0, high=0, wide=0, deep=0, lat=0; };
inline constexpr Gate kGates[kLevels]={};
class Way {
public:
    struct Turn { Vec right{1,0,0}, up{0,1,0}, back{0,0,1}; };
    struct Sign { Stop stop=Mouth; Vec at; bool lift=false; };
    bool on() const { return false; }
    bool out() const { return false; }
    bool going() const { return false; }
    bool moving() const { return false; }
    int level() const { return 0; }
    double door() const { return 0; }
    bool aboard() const { return false; }
    Vec inCabin(Vec p) const { return p; }
    lift::Trip trip() const { return {}; }
    int buttonAt(Vec) const { return -1; }
    int hovered() const { return -1; }
    void hover(int) {}
    bool press(int) { return false; }
    int next() const { return 0; }
    Stop stop() const { return Mouth; }
    Stop goal() const { return Mouth; }
    double depth() const { return 0; }
    double speed() const { return 0; }
    double middle() const { return 0; }
    Vec eye() const { return {}; }
    Turn axes() const { return {}; }
    std::vector<Sign> signs() const { return {}; }
    void enter(Vec, double, double, double, int=0) {}
    void leave() {}
    void to(Stop) {}
    void wait(bool) {}
    bool held() const { return false; }
    void step(double) {}
    void look(double, double) {}
    void stroke(double, double, double, bool) {}
    void wheel(double, Vec={}) {}
};
} // namespace genesis::world::deck

namespace genesis::world {
struct Trench { double lon=0, low=0, narrow=0; };
class Station : public Layer {      // never made: only its pointer is asked, and it is null
public:
    const Trench& spec() const { static const Trench t; return t; }
    int body() const { return -1; }
    bool drawn() const { return false; }
    double heightAt(Vec) const { return 0; }
    double gap(Vec, Vec* =nullptr) const { return 1e300; }
    Vec pass(Vec, Vec to, double) const { return to; }
};
class Destroyer : public Layer {
public:
    Destroyer(std::function<void()>, std::function<const Air*(int)>, bool) {}
    const char* name() const override { return "destroyer"; }
    void set(int) {}
    int body() const { return -1; }
    bool there() const { return false; }
    bool drawn() const { return false; }
    void beside(Vec, double) {}
    void open(bool, bool=false) {}
    double heightAt(Vec) const { return 0; }
    double gap(Vec, Vec* =nullptr) const { return 1e300; }
    Vec pass(Vec, Vec to, double) const { return to; }
};
namespace ship {
enum Kind { Hangar };
class Crew {
public:
    enum { kOut, kRoom, kLift };
    struct Sign { int stop=0; Vec at; };
    template<class Able> void step(double, const Able&) {}
    bool on() const { return false; }
    bool out() const { return false; } bool own() const { return false; }
    bool moving() const { return false; }
    int room() const { return -1; }
    int level() const { return 0; }
    double door() const { return 0; }
    bool aboard() const { return false; }
    bool beside() const { return false; }
    deck::lift::Trip trip() const { return {}; }
    int buttonAt(Vec) const { return -1; }
    int hovered() const { return -1; }
    void hover(int) {}
    bool press(int) { return false; }
    int stop() const { return 0; }
    int goal() const { return -1; }
    double speed() const { return 0; }
    Vec eye() const { return {}; }
    deck::Way::Turn axes() const { return {}; }
    std::vector<Sign> signs() const { return {}; }
    std::vector<int> seen() const { return {}; }
    static bool whole(const std::vector<int>&) { return false; }
    static Vec mouth() { return {}; }
    void enter(Vec, Vec, int=0) {}
    void leave() {}
    void to(int) {}
    void look(double, double) {}
    void stroke(double, double, double, bool) {}
    void wheel(double) {}
};
struct Point { double x=0, y=0, z=0; };
struct Floor { int corridor=0; };
inline constexpr int kLevelCount=1;
inline constexpr Floor kLevels[kLevelCount]={};
inline std::vector<int> seen(Point, const float (*)[6], double, double=2) { return {}; }
}
class ShipLayer {
public:
    static constexpr int kWords=46;
    struct Place { Vec eye; deck::Way::Turn axes; };
    static Place of(const ship::Crew&) { return {}; }
    void init(bool) {}
    bool able(aiverse::gfx::Device&, int) { return false; }
    bool building(aiverse::gfx::Device&) { return false; }
    std::string error() const { return {}; }
    void prepare(const Place&, const Frame&, Vec, const std::vector<int>&) {}
    void draw(aiverse::gfx::Device&) {}
    void write(const std::vector<std::uint8_t>&) {}
    void shutdown(aiverse::gfx::Device&) {}
};
struct Rim { double up=0, right=0, from=1, soft=.5; };
class DeckLayer {
public:
    struct Place { Vec eye; deck::Way::Turn axes; int level=0; static Place of(const deck::Way&) { return {}; } };
    static bool whole(const deck::Way&) { return false; }
    void init(bool, bool) {}
    bool want(aiverse::gfx::Device&, int) { return false; }
    bool ready(aiverse::gfx::Device&, int) { return false; }
    bool building(aiverse::gfx::Device&) { return false; }
    void keep(aiverse::gfx::Device&, int, int, int) {}
    bool broken() const { return false; }
    std::string error() const { return {}; }
    template<class P> void prepare(const P&, const Frame&, Vec, Rim={}) {}
    void draw(aiverse::gfx::Device&) {}
    void write(const std::vector<std::uint8_t>&) {}
    void shutdown(aiverse::gfx::Device&) {}
};
} // namespace genesis::world
