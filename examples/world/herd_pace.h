// What herd_pace.cpp asks of herd_pace_made.cpp: beasts made from the numbers of a planet, which take long to build and seldom change.
#pragma once
#include <string>
#include <vector>

struct PaceBeast { std::string name, glb; double length=1, speed=1; };
/// Those of a planet of systems.json whose coat hangs (src/CreatureWool.h); people: those of its people instead.
std::vector<PaceBeast> woolly(const std::string& file, const std::string& planet, bool people=false);
