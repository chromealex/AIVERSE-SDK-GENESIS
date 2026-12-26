// Chooses the plants of planets beforehand, so that nobody has to wait for them: examples/world/ready/ID.plants.txt, their name (Sowing::name) and then the lines of plants.sown.
//   sow OUT_DIR ID=NUMBERS.json [ID=NUMBERS.json ...]        TRIES=n: fewer, for a trial. As many at once as there are cores. From systems.json: tools/verdure/sow.py
#include "../../examples/planet/Sowing.h"
#include <atomic>
#include <fstream>
#include <iostream>
#include <iterator>
#include <thread>

int main(int count, char** words) {
    if (count<3) { std::cerr<<"sow OUT_DIR ID=NUMBERS.json ...\n"; return 2; } const std::string out=words[1]; const char* few=std::getenv("TRIES"); const long tries=few ? std::atol(few) : 0; std::atomic<int> next{2}, bad{0}; std::vector<std::thread> crew;
    for (unsigned i=0;i<std::max(1u,std::thread::hardware_concurrency());++i) crew.emplace_back([&] { for (int k;(k=next++)<count;) {
        const std::string word=words[k]; const auto cut=word.find('='); std::ifstream in(word.substr(cut+1)); const std::string text((std::istreambuf_iterator<char>(in)),{}); const genesis::planet::Json j(text); const auto name=genesis::planet::Sowing::name(j);
        if (cut==std::string::npos || name.empty()) { std::cerr<<word<<": no plants of its own\n"; ++bad; continue; } genesis::planet::Sowing s(j,tries); while (!s.step(1000)) {} const auto lines=genesis::planet::sowing(s.life);
        if (lines.empty()) { std::cerr<<word<<": nothing lives there\n"; ++bad; continue; } std::ofstream(out+"/"+word.substr(0,cut)+".plants.txt")<<name<<'\n'<<lines<<'\n'; std::cout<<word.substr(0,cut)+": "+std::to_string(std::count(lines.begin(),lines.end(),';'))+" kinds\n"; } });
    for (auto& t:crew) t.join(); return bad>0; }
