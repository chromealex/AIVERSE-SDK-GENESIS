#pragma once
// Famous buildings that have models of their own (examples/world/Landmarks.h): where they stand, and round which place the houses of the map are left out.
#include <array>
namespace genesis::town {
struct Landmark { const char* name; double lat, lon, turn, clear; float flood=1; bool sea=false; };     // turn: degrees from north, clockwise; clear: metres, a house whose middle is nearer is not drawn; flood: light of its lamps at night; sea: its zero is the level of the sea, not the ground
inline constexpr std::array kLandmarks{
    Landmark{"basil",55.75252,37.62309,0,36,1.f},
    Landmark{"notredame",48.8530165,2.3499099,24.57,26,1.f},
    Landmark{"kremlin",55.752509,37.621357,-47.094,11,.7f},
    Landmark{"eiffel",48.8582603,2.2945005,-45.8,75,.15f},      // lit at night only as the city lights it: its light show has an author
    Landmark{"tokyotower",35.6585908,139.7454460,34,45,.8f},
    Landmark{"zojohall",35.6574215,139.7483562,-83.4,30,.7f},
    Landmark{"zojogate",35.6572625,139.7499991,-83.4,12,.8f},
    Landmark{"esb",40.7484420,-73.9856589,-60.93,30,.35f},
    Landmark{"chrysler",40.7515955,-73.9753400,-61.01,28,.4f},
    Landmark{"onewtc",40.7129991,-74.0131895,-62.61,28,.15f},
    Landmark{"wtcpool",40.7121385,-74.0131765,28.7,30,0.2f},
    Landmark{"wtcpool",40.7110300,-74.0130793,28.7,30,0.2f},
    Landmark{"wtcmuseum",40.7115887,-74.0131895,0,1,0.4f},
    Landmark{"oculus",40.7115528,-74.0114177,38,17,1.2f},
    Landmark{"lagos",6.4764630,3.3694866,-48.25,80,.5f},
    Landmark{"westerkerk",52.3745172,4.8839843,3.07,22,.8f},
    Landmark{"tverpalace",56.8621970,35.8998448,-83.6,35,.8f},
    Landmark{"tvercathedral",56.8616180,35.8998086,-7.44,14,.8f},
    Landmark{"tverchapel",56.8613975,35.9000091,-12.3,5,.8f},
    Landmark{"tverprince",56.8615754,35.8992039,-7.44,4,.8f},
    Landmark{"gum",55.7546709,37.6214309,-48.56,50,0.4f},
    Landmark{"museum",55.7553274,37.6177316,-45.78,30,0.7f},
    Landmark{"kazan",55.7554817,37.6192027,-44.43,16,0.8f},
    Landmark{"chaillot",48.8582603,2.2945005,44.2,1,0.5f},      // it and the three below are built round the tower's place: x along the axis to the Ecole militaire
    Landmark{"varsovie",48.8582603,2.2945005,44.2,1,0.35f},
    Landmark{"iena",48.8582603,2.2945005,44.2,1,0.8f},
    Landmark{"seine",48.8582603,2.2945005,44.2,1,0.1f},
    Landmark{"invalides",48.8550296,2.3125368,-85.74,37,0.8f},
    Landmark{"charlemagne",48.8530929,2.3485719,-155.43,5,.25f},
    Landmark{"virgin",48.8525606,2.3513817,24.57,6,.25f},      // of the island of the Cite: the square and the garden of Notre-Dame, places/NotreDame.h
    Landmark{"necropolis",55.7537117,37.6198783,-47.094,30,0.45f},      // the Mausoleum with the stands and the graves
    Landmark{"senate",55.7532329,37.6186868,0,86,0.8f},      // and the Arsenal
    Landmark{"lobnoye",55.7532365,37.6225083,0,8,0.4f},
    Landmark{"minin",55.7528107,37.6226408,143,3,0.8f},
    Landmark{"redsquare",55.7543288,37.6202193,0,1,0.25f},      // chains and lanterns
    Landmark{"gatetower",37.8140093,-122.4778869,174.7151,24,.3f,true},      // the Golden Gate Bridge in eleven pieces; its line is that of Spans.h
    Landmark{"gatespana",37.8183254,-122.4783923,174.7151,1,.3f,true},
    Landmark{"gatespanb",37.8155001,-122.4780615,174.7151,1,.3f,true},
    Landmark{"gateside",37.8124511,-122.4777045,174.7151,1,.3f,true},
    Landmark{"gatetower",37.8255075,-122.4792334,-5.2849,24,.3f,true},
    Landmark{"gatespana",37.8211913,-122.4787279,-5.2849,1,.3f,true},
    Landmark{"gatespanb",37.8240166,-122.4790588,-5.2849,1,.3f,true},
    Landmark{"gateside",37.8270656,-122.4794158,-5.2849,1,.3f,true},
    Landmark{"gatefender",37.8140093,-122.4778869,174.7151,1,.3f,true},
    Landmark{"gatesouth",37.8094601,-122.4773542,174.7151,1,.3f,true},
    Landmark{"gatenorth",37.8304148,-122.4798080,174.7151,1,.3f,true},
};
/// More circles without houses of the map, for what is longer than it is wide.
struct Cleared { double lat, lon, metres; };
inline constexpr std::array kCleared{
    Cleared{48.853211,2.349264,29}, Cleared{48.853114,2.349587,29}, Cleared{48.852919,2.350233,29}, Cleared{48.852822,2.350556,29}, Cleared{48.852541,2.350076,17},
    Cleared{55.751815,37.621849,11}, Cleared{55.752240,37.621550,11}, Cleared{55.753501,37.619566,11}, Cleared{55.754495,37.617776,11}, Cleared{55.754567,37.617904,12},      // towers of the Kremlin
    Cleared{52.374534,4.883534,8},      // the tower of the Westerkerk
    Cleared{55.753574,37.616356,44}, Cleared{55.754239,37.616771,40}, Cleared{55.754670,37.616771,20}, Cleared{55.753143,37.615718,25}, Cleared{55.752730,37.615829,30}, Cleared{55.752505,37.615015,9}, Cleared{55.753952,37.616133,17},      // the Arsenal
    Cleared{55.753849,37.622481,31}, Cleared{55.754057,37.622063,31}, Cleared{55.754265,37.621645,31}, Cleared{55.754740,37.620690,31}, Cleared{55.754948,37.620272,31}, Cleared{55.755156,37.619854,31}, Cleared{55.754185,37.623008,31}, Cleared{55.754393,37.622590,31}, Cleared{55.754601,37.622172,31}, Cleared{55.755077,37.621217,31}, Cleared{55.755285,37.620799,31}, Cleared{55.755493,37.620381,31},      // the GUM
    Cleared{55.755052,37.618234,30}, Cleared{55.755603,37.617229,30},      // the Historical Museum
    Cleared{37.810935,-122.477693,6}, Cleared{37.810960,-122.477341,6}, Cleared{37.809922,-122.477580,6}, Cleared{37.809948,-122.477228,6}, Cleared{37.809458,-122.477377,18}, Cleared{37.809548,-122.477387,18}, Cleared{37.828584,-122.479765,6}, Cleared{37.828609,-122.479433,6}, Cleared{37.829483,-122.479950,6}, Cleared{37.829519,-122.479463,6}, Cleared{37.829116,-122.479656,24},      // pylons and anchorages of the Golden Gate
    Cleared{48.862059,2.287642,24}, Cleared{48.861738,2.287322,24}, Cleared{48.861487,2.287028,24}, Cleared{48.861187,2.286851,24}, Cleared{48.860856,2.286820,24}, Cleared{48.860578,2.287076,24}, Cleared{48.862678,2.288555,24}, Cleared{48.862898,2.289032,24}, Cleared{48.863099,2.289403,24}, Cleared{48.863224,2.289854,24}, Cleared{48.863254,2.290354,24}, Cleared{48.863092,2.290782,24}, Cleared{48.861146,2.290136,22}, Cleared{48.8620547,2.2885870,20},      // both wings of the Palais de Chaillot; the aquarium in its garden, which lies under the ground
    Cleared{48.855478,2.312587,17}, Cleared{48.855639,2.312606,17}, Cleared{48.855819,2.312626,17},      // Saint-Louis of the Invalides
};
}
