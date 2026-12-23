#pragma once
// Famous buildings that have models of their own (examples/world/Landmarks.h): where they stand, and round which place the houses of the map are left out.
#include "Patches.h"
#include <array>
#include <span>
namespace genesis::town {
struct Landmark { const char* name; double lat, lon, turn, clear; float flood=1; };     // turn: degrees from north, clockwise; clear: metres, a house whose middle is nearer is not drawn; flood: light of its lamps at night, below zero a square of ruins (Patches.h)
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
#include "PompeiiSquares.inc"
    Landmark{"invalides",48.8550296,2.3125368,-85.74,37,0.8f},
    // What earthquakes and their waves left (docs/places.md).
    Landmark{"carmo",38.7121331,-9.1402697,64.2,14,0.6f},
    Landmark{"portauprince",18.5490590,-72.3386602,101,15,0.f},
    Landmark{"catalani",38.1912463,15.5562487,129.5,10,0.7f},
    Landmark{"apung",5.5464170,95.3067910,-4.9,14,0.3f},
    Landmark{"rikuzentakata",39.0034667,141.6251194,0,14,0.f},
    Landmark{"olema",38.0408000,-122.7987000,325,18,0.f},
    Landmark{"yaodong",34.4390400,109.7006100,60,34,0.f},
    Landmark{"lakehurst",40.0288528,-74.3160398,-63.0,60,.25f},      // Hangar No. 1
    Landmark{"hindenburg",40.0303,-74.3258,210,5,.1f},      // as it hung on May 6, 1937, over the place of its memorial; the heading is of the report on the accident: the mast lay 30 degrees the other way
    Landmark{"hindenburgsite",40.0303,-74.3258,210,8,.1f},
    Landmark{"mesamota",28.50681,-16.31834,35,4,.1f},      // above La Laguna: a plain sign where the memorial of the collision on Tenerife stands
    Landmark{"osutaka",36.00139,138.69389,244,13,.05f},       // the ridge of flight 123
    // Volcanoes and craters (docs/land-places.md).
    Landmark{"saintpierre",14.7468780,-61.1761630,73,14,.4f},
    Landmark{"armero",4.9637730,-74.9058320,2.6,34,0.f},
    Landmark{"armerowalls",4.9645000,-74.9055000,0,4,0.f},
    Landmark{"nyos",6.4392070,10.2952410,20,6,0.f},
    Landmark{"chebarkul",54.9596600,60.3208700,0,14,0.f},      // Popova et al. 2013
    Landmark{"vredefort",-26.8776000,27.3270000,180,9,0.f},      // looks to the north, where the sun is; by the Vaal: an example of the rock, not a measured outcrop
    Landmark{"charlemagne",48.8530929,2.3485719,-155.43,5,.25f},
    Landmark{"virgin",48.8525606,2.3513817,24.57,6,.25f},      // of the island of the Cite: the square and the garden of Notre-Dame, places/NotreDame.h
    Landmark{"necropolis",55.7537117,37.6198783,-47.094,30,0.45f},      // the Mausoleum with the stands and the graves
    Landmark{"senate",55.7532329,37.6186868,0,86,0.8f},      // and the Arsenal
    Landmark{"lobnoye",55.7532365,37.6225083,0,8,0.4f},
    Landmark{"minin",55.7528107,37.6226408,143,3,0.8f},
    Landmark{"redsquare",55.7543288,37.6202193,0,1,0.25f},      // chains and lanterns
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
    Cleared{48.862059,2.287642,24}, Cleared{48.861738,2.287322,24}, Cleared{48.861487,2.287028,24}, Cleared{48.861187,2.286851,24}, Cleared{48.860856,2.286820,24}, Cleared{48.860578,2.287076,24}, Cleared{48.862678,2.288555,24}, Cleared{48.862898,2.289032,24}, Cleared{48.863099,2.289403,24}, Cleared{48.863224,2.289854,24}, Cleared{48.863254,2.290354,24}, Cleared{48.863092,2.290782,24}, Cleared{48.861146,2.290136,22}, Cleared{48.8620547,2.2885870,20},      // both wings of the Palais de Chaillot; the aquarium in its garden, which lies under the ground
    Cleared{48.855478,2.312587,17}, Cleared{48.855639,2.312606,17}, Cleared{48.855819,2.312626,17},      // Saint-Louis of the Invalides
    Cleared{38.712031,-9.140539,14}, Cleared{38.712082,-9.140404,14}, Cleared{38.712184,-9.140135,14}, Cleared{38.712235,-9.140000,14},      // the Carmo
    Cleared{18.549107,-72.338921,15}, Cleared{18.549083,-72.338790,15}, Cleared{18.549035,-72.338530,18}, Cleared{18.549168,-72.338455,9}, Cleared{18.548885,-72.338512,9}, Cleared{18.549011,-72.338400,15},      // the cathedral of Port-au-Prince
    Cleared{5.546219,95.306808,13}, Cleared{5.546615,95.306774,13},      // the ship in Banda Aceh
    Cleared{39.003079,141.625327,18}, Cleared{39.002998,141.625177,8}, Cleared{39.003142,141.625501,12},      // the hostel of Rikuzentakata
    Cleared{38.040697,-122.798887,15}, Cleared{38.040615,-122.799037,13},      // the view of the moved fence at Olema
    Cleared{40.0292,-74.3168,80}, Cleared{40.0285,-74.3153,80},      // the hangar at Lakehurst
    Cleared{14.746930,-61.175990,14}, Cleared{14.746980,-61.175830,15}, Cleared{14.746995,-61.175760,12},      // the theatre of Saint-Pierre
};
/// Ruins that have models of their own: within the outline neither houses nor streets nor gardens of the map are drawn. Metres east and north of the place.
struct Ruin { double lat, lon; std::span<const planet::Corner> around; };
inline constexpr planet::Corner kPompeii[]{
#include "PompeiiAround.inc"
};
/// The sheet of ice on Lake Chebarkul round the hole of February 2013; its edge is drawn, the whole lake was frozen.
inline constexpr planet::Corner kChebarkulIce[]{{493,0},{485,55},{441,101},{418,146},{400,193},{377,237},{335,267},{321,321},{273,342},{206,328},{169,352},{122,349},{81,353},{43,382},{0,427},{-50,442},{-98,428},{-156,446},{-195,405},{-229,365},{-287,360},{-329,329},{-368,293},{-401,252},{-432,208},{-411,144},{-383,87},{-398,45},{-367,0},{-369,-42},{-397,-91},{-394,-138},{-375,-180},{-351,-220},{-337,-269},{-287,-287},{-263,-330},{-251,-400},{-204,-423},{-162,-462},{-111,-486},{-53,-473},{0,-433},{46,-413},{94,-410},{128,-366},{178,-369},{228,-364},{249,-312},{279,-279},{304,-243},{327,-206},{343,-165},{401,-140},{456,-104},{456,-51}};
inline constexpr std::array kRuins{Ruin{40.7497,14.4848,kPompeii},Ruin{54.95966,60.32087,kChebarkulIce}};
}
