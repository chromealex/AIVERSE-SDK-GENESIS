#pragma once
// Written by tools/world/tall_told.cpp out of src/Rise.h and src/Tall.h: what the model has grown for Verna. Not to be edited by hand.
#include <vector>
namespace genesis::world::abode::grown {
inline constexpr int kLevels=7, kKinds=6;
inline constexpr double kBase=4.5, kUp=0.36, kNear=0.00211227, kStorey=3.2375;      // what a m2 is worth where nothing is near, from level to level, for a metre nearer to where many go; metres of a storey
struct Hall { double radius, foot, rise, thick; int doors; }; inline constexpr Hall kHalls[]{{22.0684,2.8,3.31026,0.08,2},{44.7812,2.8,12.688,0.08,6},{131.106,2.8,67.738,0.168829,44}};      // at a node of each rank
inline constexpr double kSolid=71.225, kDark=0.4, kGravity=8.87805, kLift=15;      // metres up of what needs no day, stores and works
/// Houses round courts: metres from court to court, across a court, up; places for craft on a hectare; what a m2 of land brings a year; m2 of floor on it. From level to level, the first at kBase.
struct Mat { double each, court, high, places, net, floors; }; inline constexpr Mat kMat[]{{53.1129,45.5143,22.6625,0.0913546,0.249514,2.0575},{54.5854,46.6057,29.1375,0.119159,0.901607,2.68372},{59.6428,51.3566,38.85,0.153587,1.71312,3.45911},{61.2641,52.1313,45.325,0.1878,2.69424,4.22965},{66.7473,56.9529,58.275,0.238919,3.85963,5.38096},{68.3551,57.4377,67.9875,0.295096,5.23932,6.64618},{70.0871,57.5724,80.9375,0.379042,6.88532,8.53683},{70.7375,55.5869,100.362,0.532904,8.91383,12.0021}};
/// What a tower is for: what share of it needs no day, how much room one takes and how often they come and go, against the people as a whole, what a m2 is worth to them against the others.
struct Use { double dark, room, trips, bids; }; inline constexpr Use kUses[]{{0.4,1,1,0.993848},{0.22,1.1,0.9,1.19697},{0.62,0.55,0.8,0.887207},{0.3,0.7,1.2,1.31123},{0.8,0.9,0.6,0.737402},{0.17,1.2,0.8,1.23252}};
/// What stands free, for whoever looks where it pays to build: metres up and from the middle outwards, what it brings a year before it pays for land and light, m2 lived on, m2 of wall and roof in the light of others, m2 as good as by a window at what others pay. kKinds for a level, the first level at kBase+kUp. What is built there is grown anew for the place: AbodeTallPlaces.h.
struct Rise { double high, reach, net, m2, dims, good; };
inline const std::vector<Rise>& rises() { static const std::vector<Rise> all{
{307,51.5403,99023,183527,4360,140135},
{251,64.9562,109292,138479,5184,123718},
{249,43.1504,93769,188508,2193,155267},
{218,54.0841,94922,112392,4097,114887},
{229,52.3313,118613,291914,1561,194698},
{220,65,140748,164964,6548,151765},
{309,49.2961,148008,220728,4418,162818},
{286,32.2257,108785,132229,3670,99471},
{271,47.2934,160976,248131,2634,201208},
{285,34.3924,126400,131197,3382,118716},
{245,58.0554,195296,365960,1827,239839},
{262,60.602,150219,182863,7020,159260},
{355,53.4467,218230,283157,5295,202609},
{296,50.2066,165812,186231,6062,158229},
{305,49.7937,252979,309316,3024,247046},
{267,52.9725,199959,181093,5536,177211},
{310,60,302080,461990,2122,295327},
{286,64.9797,275911,241003,8043,216915},
{337,50.3572,280521,300237,5036,210929},
{317,46.6887,201018,205449,6223,170166},
{323,53.4875,357903,379218,3471,297666},
{314,37.8021,230579,192059,4180,163774},
{315,60,407323,507348,2196,321737},
{325,50.7164,234203,222629,7226,185914},
{396,53.9611,393072,394543,6011,269919},
{305,50.7166,288219,233677,6925,188907},
{356,55.4708,493915,449905,3864,347239},
{321,49.7039,325017,225772,5736,217452},
{375,60,539311,570806,2369,356488},
{319,64.9873,433787,300772,8905,262179},
{376,54.9655,453659,385745,6073,258820},
{361,38.4405,278077,220703,5910,177188},
{361,56.9044,623811,483229,4068,369661},
{375,45.7414,385410,242287,5595,226434},
{404,60.0079,692009,653155,2502,399802},
{371,41.0433,312631,238343,6848,193729},
{428,55.6133,582316,442673,6602,293229},
{348,32.4388,267692,182172,5057,144844},
{395,59.1071,796948,569401,4509,425676},
{345,33.31,329798,203863,4603,176690},
{429,62,846026,696401,2730,418710},
{12,4,-2689,9,14,5},
}; return all; }
} // namespace genesis::world::abode::grown
