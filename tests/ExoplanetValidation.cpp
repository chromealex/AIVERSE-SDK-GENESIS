// The exoplanet model against references it was not fitted to
// (src/ExoplanetValidation.h, docs/validation.md): line-by-line emission,
// Earth from astronomy alone, Mars, Venus, THAI TRAPPIST-1e, JWST rocky planets.
// A row marked known is a recorded disagreement and must stay one until the
// model and docs/validation.md change together. Writes the table for mode parity.
#include "ExoplanetValidation.h"
#include <fstream>
#include <iostream>

int main(int argc,char** argv) {
    namespace v=aiverse::genesis::exoplanet::validation;
    const auto rows=v::rows();
    int failed=0;
    for (const auto& r : rows)
        if (!r.pass()) { ++failed; std::cerr<<"FAIL "<<r.group<<": "<<r.item<<" = "<<r.model<<" not in "<<r.lo<<".."<<r.hi<<(r.known ? " (known miss now agrees: update docs)" : "")<<"\n"; }
    const auto table=v::markdown(rows);
    if (argc>1) std::ofstream(argv[1])<<table;
    std::cout<<table;
    return failed ? 1 : 0;
}
