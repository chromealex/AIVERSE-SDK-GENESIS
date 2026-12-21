# Forecast for TRAPPIST-1 e, 21 December 2026

Written before the results of JWST programmes GO 6456 and 9256: 15 transits of
TRAPPIST-1 e with NIRSpec PRISM, each next to a transit of the airless planet b
([Allen et al. 2025](https://arxiv.org/abs/2512.07695)). On this date we know of
published spectra from the four earlier transits
([Espinoza et al. 2025](https://arxiv.org/abs/2509.05414)) and from three of the 15,
with no air found; none of their data went into the airs below. The noise level
is taken from the four earlier transits. Do not edit the numbers: a later model gets a new file.

Numbers: `genesis_exoplanet --spectrum-program 15`. Model, checks and limits:
[spectrum.md](spectrum.md). They are expected significances in sigma, after a free
parabola for star spots, with a floor of 10 ppm and with planet b's noise added.

## What we expect

1. **The model's own answer is thin air.** From the catalogue values it keeps
   17 mbar of nearly pure CO2 and almost no water. Fifteen transits would show it at
   2.7 to 3.4 sigma: a hint, not a detection.
2. **If e kept 0.7 bar and a sea, the programme should see it** at 4 to 6 sigma, by CO2
   at 4.3 um above all. A flat spectrum at this precision would speak against such an air,
   except under clouds higher or haze thicker than assumed here.
3. **It cannot tell life from no life.** Even with that air the living and the lifeless planet
   differ by 1.2 to 3.8 sigma, and by 1.0 to 3.4 if lifeless air holds ten times less CO
   than our chemistry gives. At 3 sigma against every lifeless air at once this takes
   about 80 transits without planet b's noise. That count hangs on one weak case (little CO,
   clouds): a small change of our climate model on the same day moved it from 47 to 82.
4. **CO decides.** Strong CO at 4.6 um beside CO2 speaks against life, for microbes eat it.
   CH4 with CO2 and no CO would be worth more transits, and still no proof: rocks can
   give the same methane.
5. **No oxygen or ozone** will be seen either way.

## What would prove us wrong

* Air denser than about 0.1 bar with CO2 found: the thin-air answer of the model is wrong.
* O3 or O2 found: our oxygen budget for red dwarfs is wrong.

## Air by air, 15 transits

`nominal`, `least` and `most` oxygen and `methane` are the four lifeless runs of
[lifeless.md](lifeless.md). Columns of gases: sigma lost when that gas is taken away.

| air | clouds | against bare rock | CO2 | CO | CH4 | H2O |
|---|---|---|---|---|---|---|
| 17 mbar, dry, lifeless nominal | no | 3.3 | 2.6 | 2.6 | 0.1 | 0.0 |
| 17 mbar, dry, lifeless least | no | 3.4 | 3.1 | 2.3 | 0.3 | 0.1 |
| 17 mbar, dry, lifeless most | no | 2.7 | 2.7 | 0.9 | 0.0 | 0.0 |
| 17 mbar, dry, lifeless methane | no | 3.2 | 2.4 | 2.7 | 0.1 | 0.0 |
| 0.7 bar, sea, lifeless nominal | no | 5.9 | 5.3 | 3.4 | 1.5 | 1.1 |
| 0.7 bar, sea, lifeless least | no | 5.2 | 5.3 | 1.5 | 2.3 | 0.9 |
| 0.7 bar, sea, lifeless most | no | 6.1 | 5.2 | 2.9 | 0.5 | 1.2 |
| 0.7 bar, sea, lifeless methane | no | 5.1 | 5.3 | 2.6 | 3.7 | 0.6 |
| 0.7 bar, sea, living | no | 4.7 | 4.7 | 0.7 | 3.4 | 0.9 |
| 0.7 bar, sea, lifeless nominal | yes | 4.9 | 4.6 | 2.8 | 0.4 | 0.2 |
| 0.7 bar, sea, lifeless least | yes | 4.4 | 4.5 | 1.2 | 0.8 | 0.2 |
| 0.7 bar, sea, lifeless most | yes | 4.7 | 4.5 | 2.2 | 0.1 | 0.2 |
| 0.7 bar, sea, lifeless methane | yes | 4.4 | 4.5 | 2.3 | 1.7 | 0.2 |
| 0.7 bar, sea, living | yes | 3.8 | 4.0 | 0.4 | 1.3 | 0.2 |

## Life against no life, 15 transits

In brackets: the chance with a tenth of the CO.

| living air against lifeless | clouds | sigma | with a tenth of the CO | chance of 3 sigma |
|---|---|---|---|---|
| nominal | no | 3.5 | 2.9 | 70 % (46 %) |
| least | no | 1.8 | 1.6 | 11 % (8 %) |
| most | no | 3.8 | 3.4 | 80 % (67 %) |
| methane | no | 2.0 | 1.3 | 16 % (5 %) |
| nominal | yes | 2.6 | 2.0 | 36 % (16 %) |
| least | yes | 1.2 | 1.0 | 4 % (3 %) |
| most | yes | 2.3 | 1.9 | 26 % (13 %) |
| methane | yes | 1.9 | 1.2 | 13 % (4 %) |
