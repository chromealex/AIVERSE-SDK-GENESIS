// Standalone research runner for S4. The S1-S3 experiment remains unchanged.
#include "EarlyWater.h"
#include "Orbit.h"
#include "Ice.h"
#include <exception>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string_view>

int main(int argc, char** argv) {
    std::ostringstream data;
    data.imbue(std::locale::classic());
    data << std::setprecision(15);
    const std::string_view command = argc == 2 ? argv[1] : "";
    try {
        if (command == "--verify") {
            coupled::early::verify();
            coupled::orbit::verify();
            coupled::ice::verify();
        } else if (command == "--early") {
            coupled::early::run(data);
        } else if (command == "--orbit") {
            coupled::orbit::run(data);
        } else if (command == "--ice") {
            coupled::ice::run(data);
        } else {
            std::cerr << "Expected --verify, --early, --orbit or --ice\n";
            return 2;
        }
    } catch (const std::exception& e) {
        std::cerr << "History check failed. " << e.what() << '\n';
        return 1;
    }
    return data && (std::cout << data.str()).flush() ? 0 : 1;
}
