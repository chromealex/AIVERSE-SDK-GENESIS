// Morphospace runtime CLI: `morph plan <vector.json> <seed>` prints the canonical plan.
#include "morph/Plan.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace aiverse::genesis::morph;
static std::string slurp(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
int main(int argc, char** argv) try {
    if (argc < 4) {
        std::cerr << "usage: morph plan|digest <vector.json> <seed>\n";
        return 2;
    }
    std::string cmd = argv[1];
    auto traits = parseTraits(slurp(argv[2]));
    auto seed = (std::uint32_t)std::stoul(argv[3]);
    auto plan = buildPlan(traits, seed);
    if (cmd == "plan") std::cout << canonicalJson(plan) << "\n";
    else if (cmd == "digest") std::cout << planDigest(plan) << "\n";
    else return 2;
    return 0;
} catch (const std::exception& e) {
    std::cerr << "morph: " << e.what() << "\n";
    return 1;
}
