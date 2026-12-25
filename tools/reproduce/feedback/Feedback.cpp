// GPU-TWIN: exempt — optional offline reference calculation.
#include "Climate.h"
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string_view>

int main(int argc, char** argv) {
    const std::string_view mode = argc == 2 ? argv[1] : "";
    try {
        if (mode == "--verify") feedback::verify();
        else if (mode == "--scan" || mode == "--refine") {
            std::ostringstream data;
            data.imbue(std::locale::classic());
            data << std::setprecision(17);
            feedback::scan(std::cin, data, mode == "--refine");
            std::cout << data.str();
        } else {
            std::cerr << "usage: genesis_feedback[01] --verify | --scan | --refine\n";
            return 2;
        }
        return !std::cout;
    } catch (const std::exception& e) {
        std::cerr << "Feedback calculation failed: " << e.what() << '\n';
        return 1;
    }
}
