// Offline experiment, separate from the SDK history method and papers A and B.
#include "Solar.h"
#include "Ice.h"
#include <exception>
#include <iomanip>
#include <iostream>
#include <locale>
#include <string_view>

int main(int argc, char** argv) {
    std::cout.imbue(std::locale::classic());
    std::cout << std::setprecision(15);
    const std::string_view command = argc == 2 ? argv[1] : "";
    try {
        if (command == "--verify") {
            history::solar::verify();
            history::ice::verify();
        } else if (command == "--solar") {
            history::solar::run(std::cout);
        } else if (command == "--ice") {
            history::ice::run(std::cout);
        } else {
            std::cerr << "Expected --verify, --solar or --ice\n";
            return 2;
        }
    } catch (const std::exception& e) {
        std::cerr << "History check failed. " << e.what() << '\n';
        return 1;
    }
    return std::cout.flush() ? 0 : 1;
}
