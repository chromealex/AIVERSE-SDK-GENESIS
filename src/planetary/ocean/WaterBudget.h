#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis::planetary::ocean {

// GPU-TWIN: exempt — one closed offline batch, no spatial field.
// Integrated pure H2O transfers in mg. Salt remains in the ocean.
// No new clock, source of forcing or authoritative simulation state.
enum class Pool { ocean, vapour, cloud, surface, groundwater, snow, glacier, seaIce, count };
using Mass = std::int64_t;
using Stores = std::array<Mass, static_cast<std::size_t>(Pool::count)>;

class WaterBudget {
    Stores mass_;
    Mass salt_;
    // Constant latent energy index, microjoules per milligram = J/kg.
    // TEOS-10 §§3.34 & 3.39. Liquid reference is zero.
    static constexpr Mass latent(Pool p) {
        switch (p) {
            case Pool::vapour: return 2500915;
            case Pool::snow:
            case Pool::glacier: return -333427;
            case Pool::seaIce: return -329929;
            default: return 0;
        }
    }

public:
    // 10^12 mg cap keeps every difference and product in int64_t.
    static constexpr Mass maxMg = 1000000000000LL;
    WaterBudget(Stores waterMg, Mass saltMg) : mass_(waterMg), salt_(saltMg) {
        if (saltMg < 0 || saltMg > maxMg) throw std::domain_error("Salt mass");
        Mass remaining = maxMg;
        for (Mass m : waterMg) {
            if (m < 0 || m > remaining) throw std::domain_error("Water mass");
            remaining -= m;
        }
        if (!mass_.front() && salt_) throw std::domain_error("No solvent for salt");
    }

    const Stores& waterMg() const { return mass_; }
    Mass saltMg() const { return salt_; }

    // Standard composition only. A concentration outside the freezing fit
    // remains an inventory diagnostic and cannot enter freezingK.
    double practicalSalinity() const {
        if (!mass_.front()) throw std::domain_error("Dry ocean");
        return 35000.0 / 35.16504 * static_cast<double>(salt_) /
               static_cast<double>(mass_.front() + salt_);
    }

    Mass latentMicroJ() const {
        Mass total = 0;
        for (std::size_t i = 0; i < mass_.size(); ++i)
            total += mass_[i] * latent(static_cast<Pool>(i));
        return total;
    }

    // Positive returned energy is required from the surroundings.
    // Transfer is atomic. The caller prescribes a physically allowed path.
    Mass transfer(Pool from, Pool to, Mass mg) {
        auto& source = mass_.at(static_cast<std::size_t>(from));
        auto& sink = mass_.at(static_cast<std::size_t>(to));
        if (from == to || mg < 0 || mg > source ||
            (from == Pool::ocean && mg == source && salt_))
            throw std::domain_error("Invalid water transfer");
        source -= mg;
        sink += mg;
        return mg * (latent(to) - latent(from));
    }
};

} // namespace aiverse::genesis::planetary::ocean
