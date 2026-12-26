// The plants that a planet chooses (docs/verdure.md), counted on the computer of whoever visits it, in the module of the houses and by the same workers (homes-worker.js): minutes of work, a stretch at a time, and kept.
#include "../planet/Sowing.h"
#include <emscripten.h>

namespace { std::unique_ptr<genesis::planet::Sowing> life; std::string lines, of; int asked=0; }
extern "C" {
/// Under what name a page keeps them; empty: this planet has none of its own.
EMSCRIPTEN_KEEPALIVE const char* sowing_name(const char* numbers) { static std::string s; s=genesis::planet::Sowing::name(genesis::planet::Json(numbers)); return s.c_str(); }
/// tries: children that try to live, 0: as many as it takes. Whoever was told to stop before the end goes on from there when asked for the same planet.
EMSCRIPTEN_KEEPALIVE void sowing_begin(const char* numbers, int tries) { if (life && of==numbers && asked==tries) return; life.reset(); of=numbers; asked=tries; life=std::make_unique<genesis::planet::Sowing>(genesis::planet::Json(of),tries); }
/// So many children more; 1 at the end.
EMSCRIPTEN_KEEPALIVE int sowing_step(int n) { return !life || life->step(n); }
/// Who lives there by now, the lines of plants.sown (planet/Sown.h). They are taken, and the rest is forgotten.
EMSCRIPTEN_KEEPALIVE const char* sowing_lines() { lines=life ? genesis::planet::sowing(life->life) : ""; life.reset(); return lines.c_str(); }
}
