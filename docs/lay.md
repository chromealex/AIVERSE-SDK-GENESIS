# A town as a whole

`src/Lay.h`, test `lay`, picture `examples/world/lay_told.cpp`. No plan of a town is written anywhere. Given are the ground, the body of a people, how many live there, and how much ground a head takes in the houses they have found. The town grows from its first houses in a few steps of time; what stands stays.

**Streets.** Every day people go for water, to work, to deal, to meet, to their rites, to each other and out to the fields. Each goes the way that is shortest just then ([uphill.md](uphill.md)). A trodden way is quicker than rough ground, and quicker still than going through yards, so ways join. What is walked by enough is a street, as wide as its feet and carts ask. Whoever lives farther from a street than a house and its yard are deep gets a lane. Two ends are joined where the ways this saves are worth the ground.

**Homes** go where the day costs the fewest hours. The nearer, the dearer the ground, and the less of it a head takes.

**Places.** Another well, market or shrine is opened when the ways it saves in a year are worth more than keeping it. Of all spots it takes the one that saves the most; who deals also looks for the crowd, so markets stand where ways meet. Works lie where the fewest live in their smoke and where little runs down on those below. Goods wait where the way in meets the town, or at the landing on the water. Each place carries its reason in words.

**What is found nowhere else in the town** has a cause too: the spring where the water of the slopes comes together; the height from which the whole town is seen; graves that lay outside once and lie among houses now; a bridge where the water is narrow and the way round long; an old wall inside a new one.

**Bodies differ.** Fliers go through the air unless it is quicker on foot, but their loads go over the ground. So they have fewer and larger places, few wells, and no wall, for it would keep nobody out.

## Held against real towns

Nothing was set by these.

| | here | measured |
|---|---|---|
| ground grows as heads to the power | 0.98 | 0.71 (0.66 to 0.77), 173 towns of about 1300 ([Cesaretti and others 2016](https://pmc.ncbi.nlm.nih.gov/articles/PMC5051806)) |
| squares to deal on, 6000 heads, m² over heads to ⅔ | 10 | about 10, Roman towns ([Hanson and others 2019](https://www.cambridge.org/core/product/0A1433E14B6469E08B2B027B7C54ED6B)) |
| narrowest street | about 2 m | slightly over 2 m, the same |

The first line misses. With beds beside the house where ground is cheap, and makers who live by passers-by near the middle, the test comes to 0.89, still above what was measured. With the late houses of Vihor it stays at 0.98: they are high in a small town already, so a large one has little left to gain.

## On the ground of two planets

`tools/world/metro_city.cpp` with `LAY=heads` puts houses that a people has found along these streets, on the real ground of its city. A house takes the ground it covers and a strip round it, not a circle round its longest arm. Houses leave gaps between them, and how much is seen only when they stand: the town is laid out again with more ground for a head until more than 97 of a hundred have a bed.

| | Aera, they fly | Vihor, they walk |
|---|---|---|
| heads asked for, with a bed | 60,000, 60,002 | 40,000, 39,249 |
| houses, all that stands | 1230, 3066 | 846, 1110 |
| heads a hectare | 1148 | 475 |
| ground, times what the houses cover | 5.2 | 2.3 |
| yards | 540 | none pays once water and heat come by pipe |

Between the houses stand the shafts, stalls, stacks and heaps of `Street.h` and the yards of `Yard.h`, as many as pay and as find room. The hall, the houses of rites, the courts, the treasury and the seat of power come from `Civic.h`. The ways of Vihor are those `Trips.h` gives for its people (`Also::given`); those of Aera are still guesses. A straight edge of a town is no mistake: between two quick roads the line of equal hours is straight.

## Set by hand

`lay-trips`, `lay-trodden`, `lay-share` in [given.md](given.md). Not reckoned yet: how fast a town grew (evenly in its powers), where its neighbours lie, floods, and who owns the ground.
