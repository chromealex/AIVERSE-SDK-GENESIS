#pragma once
// Written by tools/world/tall_told.cpp out of src/Rise.h and src/Tall.h: what the model has grown for Verna. Not to be edited by hand.
#include <vector>
namespace genesis::world::abode::grown {
inline constexpr int kLevels=7, kKinds=6;
inline constexpr double kBase=4.5, kUp=0.36, kNear=0.00211227, kStorey=3.2375;      // what a m2 is worth where nothing is near, from level to level, for a metre nearer to where many go; metres of a storey
struct Hall { double radius, foot, rise, thick; int doors; }; inline constexpr Hall kHalls[]{{22.0684,2.8,3.31026,0.08,2},{44.7812,2.8,12.688,0.08,6},{131.106,2.8,67.738,0.168829,44}};      // at a node of each rank
inline constexpr double kSolid=71.225, kDark=0.4, kGravity=8.87805, kLift=15;      // metres up of what needs no day, stores and works
/// Houses round courts: metres from court to court, across a court, up; places for craft on a hectare; what a m2 of land brings a year; m2 of floor on it. From level to level, the first at kBase.
struct Mat { double each, court, high, places, net, floors; }; inline constexpr Mat kMat[]{{48.6804,40.7964,19.425,1.49756,0.245673,1.91688},{54.9638,46.953,29.1375,2.09245,0.896737,2.67834},{59.6715,51.3533,38.85,2.70848,1.70682,3.46686},{60.7879,51.7698,45.325,3.29373,2.68651,4.21597},{66.8461,57.0487,58.275,4.20059,3.84979,5.37676},{68.6157,57.6435,67.9875,5.19651,5.2271,6.65153},{70.0871,57.5724,80.9375,6.6694,6.86974,8.53683},{70.9453,55.9049,100.362,9.31034,8.89206,11.9172}};
/// What a tower is for: what share of it needs no day, how much room one takes and how often they come and go, against the people as a whole, what a m2 is worth to them against the others.
struct Use { double dark, room, trips, bids; }; inline constexpr Use kUses[]{{0.4,1,1,0.998926},{0.22,1.1,0.9,1.20713},{0.62,0.55,0.8,0.871973},{0.3,0.7,1.2,1.296},{0.8,0.9,0.6,0.706934},{0.17,1.2,0.8,1.18936}};
/// What stands free, for whoever looks where it pays to build: metres up and from the middle outwards, what it brings a year before it pays for land and light, m2 lived on, m2 of wall and roof in the light of others, m2 as good as by a window at what others pay. kKinds for a level, the first level at kBase+kUp. What is built there is grown anew for the place: AbodeTallPlaces.h.
struct Rise { double high, reach, net, m2, dims, good; };
inline const std::vector<Rise>& rises() { static const std::vector<Rise> all{
{314,49.9214,105854,194454,4368,147748},
{219,64.986,126440,157186,5780,143292},
{273,42.4257,84233,200868,2291,161646},
{268,39.8506,98620,139644,3787,123319},
{235,49.2385,85768,268332,1443,172632},
{218,64.988,121117,157457,6391,140243},
{328,49.617,160290,248305,4718,181621},
{267,64.9771,189876,196511,6821,173587},
{291,45.8271,149851,256478,2686,203252},
{266,51.0741,151749,162441,5239,159071},
{263,55.8983,168809,356200,1803,223645},
{257,59.6753,134504,176333,6826,148208},
{379,54.8835,252505,316310,5659,228096},
{302,64.9647,264386,250961,7577,218362},
{332,49.0179,244931,334154,3177,259838},
{283,56.3113,216751,198687,5685,190408},
{308,62,267490,468721,2231,285561},
{286,64.9918,247136,229458,7790,200026},
{365,51.9845,313009,351450,5625,243489},
{376,42.7937,241463,239038,6643,194211},
{343,52.0332,345893,390922,3538,299505},
{336,35.1968,238931,212202,4313,175679},
{317,60,353596,514236,2239,310931},
{353,44.6007,216581,230646,7168,183766},
{424,60,467119,431696,6943,294144},
{370,44.1526,314808,268363,7033,222470},
{385,53.6114,481980,467877,3961,351673},
{334,51.0655,358423,257514,6423,245101},
{325,61.3123,474911,538977,2316,323813},
{337,64.6685,411883,306256,9140,259080},
{414,52.5077,502209,462883,6412,305422},
{400,42.3774,367782,293464,7135,229525},
{384,55.78,609254,513286,4250,379820},
{375,38.3027,381014,280224,5195,223009},
{432,62,634750,694700,2634,402153},
{388,39.9293,305230,254878,6991,195076},
{446,58.6241,661648,498029,7210,327105},
{373,35.1631,361050,230258,5914,183432},
{336,48.7727,527573,424624,3613,290366},
{417,42.1299,487846,295172,6479,273552},
{424,62,788607,699558,2730,402165},
{12,4,-1386,8,14,5},
}; return all; }
} // namespace genesis::world::abode::grown
