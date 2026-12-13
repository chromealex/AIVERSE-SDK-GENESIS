#include "Seawater.h"
#include "Solvents.h"
#include <iomanip>
#include <iostream>

using namespace aiverse::genesis;

int threshold(int index, int milliK) {
    auto liquid = [&](int p) { return liquidInventory(milliK, p, {1,1,1})[index] == 1; };
    int lo = 0, hi = 10000000;
    if (!liquid(hi)) return -1;
    while (lo + 1 < hi) {
        int mid = (hi + lo) / 2;
        if (liquid(mid)) hi = mid;
        else lo = mid;
    }
    return hi;
}

int main() {
    std::cout << std::fixed << std::setprecision(9);
    int index;
    while (std::cin >> index) {
        if (0 <= index && index < 3) {
            int t;
            if (!(std::cin >> t)) return 1;
            std::cout << threshold(index, t) << '\n';
        } else if (index == 3) {
            double sp, pressure;
            if (!(std::cin >> sp >> pressure)) return 1;
            try {
                std::cout << planetary::ocean::freezingK(sp, pressure) << '\n';
            } catch (const std::domain_error&) {
                std::cout << "rejected\n";
            }
        } else if (index == 4) {
            int p;
            if (!(std::cin >> p)) return 1;
            auto wet = [&](int t) { return liquidInventory(t,p,{1,0,0})[0] == 1; };
            int lo = 250000, hi = 275000;
            if (wet(lo) || !wet(hi)) return 2;
            while (lo + 1 < hi) {
                int mid = (lo + hi) / 2;
                if (wet(mid)) hi = mid;
                else lo = mid;
            }
            std::cout << hi << '\n';
        } else return 1;
    }
    return std::cin.eof() ? 0 : 1;
}
