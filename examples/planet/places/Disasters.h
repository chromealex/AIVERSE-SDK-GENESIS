// Places of technical disasters where a model or a cut in the ground (Gorges.h, tools/landmarks) stands instead of what the map draws. Metres east and north of the line in Places.h.
#pragma once
namespace genesis::town::places {
/// The slot of the Vajont below its dam: the roads there run through tunnels and along ledges that the heights do not know.
inline constexpr Spot kVajont[]={{-110,-89},{-154,-126},{-287,-176},{-405,-205},{-481,-186},{-499,-172},{-551,-182},{-596,-178},{-657,-157},{-1290,-170},{-1419,-147},{-1385,25},{-1287,6},{-647,20},{-560,-4},{-490,9},{-418,-11},{-402,-23},{-245,28},{-212,81},{-173,116},{-121,122},{-26,112},{28,94},{23,65},{42,41},{46,-9},{0,-100},{-22,-106},{-23,-75},{-93,-62}};
/// The crest of the dam of Banqiao with its road, and the pool under the spillway.
inline constexpr Spot kBanqiao[]={{15,-575},{13,-151},{28,50},{20,157},{-45,371},{-64,479},{-170,796},{-277,1196},{-387,1576},{-470,1953},{-438,1959},{-356,1584},{-247,1204},{-140,805},{-32,487},{-16,390},{140,432},{200,205},{52,157},{60,49},{45,-152},{47,-575}};
/// The silos of Beirut: the map still has them whole.
inline constexpr Spot kSilos[]={{-15,-72},{34,-68},{47,-50},{30,165},{-35,160}};
}
