#pragma once
#include "ElementData.h"
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace aiverse::genesis {
namespace ionization_detail {
struct Threshold {
    int milliEv;
    std::string_view quality;
};
inline constexpr std::array<Threshold,periodicTable.size()> data{{
// BEGIN NIST ASD
// Generated with examples/ionization.py from https://physics.nist.gov/cgi-bin/ASD/ie.pl?at_num_out=on&el_name_out=on&shells_out=on&spectra=H-Og+i&units=1
// SHA256 of normalized rows edffd2ecb04455f7a59e9e59e78b988360789f42361e8c2375145012133e7f90
    {13598,"theoretical"}, // Z=1
    {24587,"known"}, // Z=2
    {5392,"known"}, // Z=3
    {9323,"known"}, // Z=4
    {8298,"known"}, // Z=5
    {11260,"known"}, // Z=6
    {14534,"known"}, // Z=7
    {13618,"known"}, // Z=8
    {17423,"known"}, // Z=9
    {21565,"known"}, // Z=10
    {5139,"known"}, // Z=11
    {7646,"known"}, // Z=12
    {5986,"known"}, // Z=13
    {8152,"known"}, // Z=14
    {10487,"known"}, // Z=15
    {10360,"known"}, // Z=16
    {12968,"known"}, // Z=17
    {15760,"known"}, // Z=18
    {4341,"known"}, // Z=19
    {6113,"known"}, // Z=20
    {6561,"known"}, // Z=21
    {6828,"known"}, // Z=22
    {6746,"known"}, // Z=23
    {6767,"known"}, // Z=24
    {7434,"known"}, // Z=25
    {7902,"known"}, // Z=26
    {7881,"known"}, // Z=27
    {7640,"known"}, // Z=28
    {7726,"known"}, // Z=29
    {9394,"known"}, // Z=30
    {5999,"known"}, // Z=31
    {7899,"known"}, // Z=32
    {9789,"known"}, // Z=33
    {9752,"known"}, // Z=34
    {11814,"known"}, // Z=35
    {14000,"known"}, // Z=36
    {4177,"known"}, // Z=37
    {5695,"known"}, // Z=38
    {6217,"known"}, // Z=39
    {6634,"known"}, // Z=40
    {6759,"known"}, // Z=41
    {7092,"known"}, // Z=42
    {7119,"known"}, // Z=43
    {7361,"known"}, // Z=44
    {7459,"known"}, // Z=45
    {8337,"known"}, // Z=46
    {7576,"known"}, // Z=47
    {8994,"known"}, // Z=48
    {5786,"known"}, // Z=49
    {7344,"known"}, // Z=50
    {8608,"known"}, // Z=51
    {9010,"known"}, // Z=52
    {10451,"known"}, // Z=53
    {12130,"known"}, // Z=54
    {3894,"known"}, // Z=55
    {5212,"known"}, // Z=56
    {5577,"known"}, // Z=57
    {5539,"known"}, // Z=58
    {5470,"interpolated"}, // Z=59
    {5525,"known"}, // Z=60
    {5582,"known"}, // Z=61
    {5644,"known"}, // Z=62
    {5670,"known"}, // Z=63
    {6150,"known"}, // Z=64
    {5864,"known"}, // Z=65
    {5939,"known"}, // Z=66
    {6022,"known"}, // Z=67
    {6108,"known"}, // Z=68
    {6184,"known"}, // Z=69
    {6254,"known"}, // Z=70
    {5426,"known"}, // Z=71
    {6825,"known"}, // Z=72
    {7550,"known"}, // Z=73
    {7864,"known"}, // Z=74
    {7834,"known"}, // Z=75
    {8438,"known"}, // Z=76
    {8967,"known"}, // Z=77
    {8959,"known"}, // Z=78
    {9226,"known"}, // Z=79
    {10438,"known"}, // Z=80
    {6108,"known"}, // Z=81
    {7417,"known"}, // Z=82
    {7286,"known"}, // Z=83
    {8418,"known"}, // Z=84
    {9318,"known"}, // Z=85
    {10749,"known"}, // Z=86
    {4073,"known"}, // Z=87
    {5278,"known"}, // Z=88
    {5380,"known"}, // Z=89
    {6307,"known"}, // Z=90
    {5890,"interpolated"}, // Z=91
    {6194,"known"}, // Z=92
    {6266,"known"}, // Z=93
    {6026,"known"}, // Z=94
    {5974,"known"}, // Z=95
    {5992,"known"}, // Z=96
    {6198,"known"}, // Z=97
    {6282,"known"}, // Z=98
    {6368,"known"}, // Z=99
    {6500,"interpolated"}, // Z=100
    {6580,"interpolated"}, // Z=101
    {6626,"known"}, // Z=102
    {4960,"known"}, // Z=103
    {6020,"theoretical"}, // Z=104
    {6800,"theoretical"}, // Z=105
    {7800,"interpolated"}, // Z=106
    {7700,"interpolated"}, // Z=107
    {7600,"interpolated"}, // Z=108
    {-1,"unknown"}, // Z=109
    {-1,"unknown"}, // Z=110
    {-1,"unknown"}, // Z=111
    {-1,"unknown"}, // Z=112
    {-1,"unknown"}, // Z=113
    {-1,"unknown"}, // Z=114
    {-1,"unknown"}, // Z=115
    {-1,"unknown"}, // Z=116
    {-1,"unknown"}, // Z=117
    {-1,"unknown"}, // Z=118
// END NIST ASD
}};
inline const Threshold& threshold(int z) {
    if (z<1 || z>int(data.size())) throw std::invalid_argument("Expected atomic number 1..118");
    return data[z-1];
}
} // namespace ionization_detail

inline int firstIonizationMilliEv(int z) {
    return ionization_detail::threshold(z).milliEv;
}
inline std::string_view ionizationQuality(int z) {
    return ionization_detail::threshold(z).quality;
}

struct Ionization {
    int neutral=0, ions=0, electrons=0;
    std::int64_t absorbedMilliEv=0, releasedMilliEv=0;
};

// GPU-TWIN: exempt — a single isolated-species energy diagnostic, no field integration.
inline Ionization ionize(int z,int atoms,std::int64_t energyMilliEv,int recombine=0,
                         bool allowEstimates=false) {
    const auto& t=ionization_detail::threshold(z);
    if (atoms<0 || atoms>10000000 || recombine<0 || recombine>10000000 ||
        energyMilliEv<0 || energyMilliEv>1000000000000LL)
        throw std::invalid_argument("Invalid atomic inventory, recombination count or energy");
    if (t.milliEv<=0 || (!allowEstimates && t.quality!="known"))
        return {atoms,0,0,0,0};
    const auto removed=std::min<std::int64_t>(atoms,energyMilliEv/t.milliEv);
    const auto returned=std::min<std::int64_t>(recombine,removed);
    const int pairs=int(removed-returned);
    return {atoms-pairs,pairs,pairs,removed*t.milliEv,returned*t.milliEv};
}

} // namespace aiverse::genesis
