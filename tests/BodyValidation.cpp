// The body plans against Earth data their costs were not set from
// (src/BodyValidation.h, docs/body-validation.md). A row marked known is a
// recorded disagreement and must stay one until the model and the page change
// together. Writes the table for mode parity.
#include "BodyValidation.h"
#include <fstream>
#include <iostream>

int main(int argc,char** argv) {
    namespace v=aiverse::genesis::bodyplan::validation;
    const auto rows=v::rows();
    int failed=0;
    for (const auto& r:rows)
        if (!r.pass()) { ++failed; std::cerr<<"FAIL "<<r.group<<": "<<r.item<<" = "<<r.model<<" not in "<<r.lo<<".."<<r.hi<<(r.known ? " (known miss now agrees: update docs)" : "")<<"\n"; }
    const auto table=v::markdown(rows);
    if (argc>1) std::ofstream(argv[1])<<table;
    std::cout<<table;
    return failed ? 1 : 0;
}
