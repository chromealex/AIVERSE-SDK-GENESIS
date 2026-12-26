#pragma once
// Why every number of the `exoplanet` reply is what it is: the formula behind
// each derived quantity, the papers it comes from, and a link (DOI or page)
// for every source. Model: Exoplanet.h; docs: docs/exoplanet.md.
#include "Exoplanet.h"
#include "ExoplanetCatalog.h"
#include "ExoplanetEnvelope.h"
#include <string>
#include <string_view>
#include <vector>

namespace aiverse::genesis::exoplanet::sources {
namespace r=detail::ref;
namespace s=solvent::ref;

// DOI (or page) of every source cited by the model.
struct Link { const char* cite; const char* url; };
inline const std::vector<Link>& links() {
    static const std::vector<Link> v{
        {r::kippenhahn,"https://doi.org/10.1007/978-3-642-30304-3"},
        {r::gough81,"https://doi.org/10.1007/BF00151270"},
        {r::dodd17,"https://doi.org/10.1038/nature21377"},
        {r::planavsky14,"https://doi.org/10.1038/ngeo2122"},
        {r::kopparapu13,"https://doi.org/10.1088/0004-637X/765/2/131"},
        {r::leconte13,"https://doi.org/10.1038/nature12827"},
        {r::segura03,"https://doi.org/10.1089/153110703322736024"},
        {r::rugheimer15,"https://doi.org/10.1088/0004-637X/809/1/57"},
        {r::kopparapu14,"https://doi.org/10.1088/2041-8205/787/2/L29"},
        {r::zeng16,"https://doi.org/10.3847/0004-637X/819/2/127"},
        {r::zahnle17,"https://doi.org/10.3847/1538-4357/aa7846"},
        {r::ribas05,"https://doi.org/10.1086/427977"},
        {r::king18,"https://doi.org/10.1093/mnras/sty1110"},
        {r::judge03,"https://doi.org/10.1086/376405"},
        {r::pass22,"https://ui.adsabs.harvard.edu/abs/2022ApJ...936..109P"},
        {r::nguyen26,"https://doi.org/10.3847/2041-8213/ae9743"},
        {r::hirschmann00,"https://doi.org/10.1029/2000GC000070"},
        {r::wheatley17,"https://doi.org/10.1093/mnrasl/slw192"},
        {r::ribas17,"https://doi.org/10.1051/0004-6361/201730582"},
        {r::foster22,"https://doi.org/10.1051/0004-6361/202141097"},
        {r::fuhrmeister24,"https://doi.org/10.1051/0004-6361/202451697"},
        {r::rukdee26,"https://doi.org/10.1051/0004-6361/202557601"},
        {r::diamondlowe21,"https://ui.adsabs.harvard.edu/abs/2021AJ....162...10D"},
        {r::diamondlowe24,"https://doi.org/10.1051/0004-6361/202450107"},
        {r::moralescalderon24,"https://doi.org/10.1051/0004-6361/202449832"},
        {r::poppenhaeger24,"https://doi.org/10.1051/0004-6361/202449351"},
        {r::sanzforcada11,"https://arxiv.org/abs/1105.0550"},
        {r::jackson12,"https://doi.org/10.1111/j.1365-2966.2012.20657.x"},
        {r::howard18,"https://doi.org/10.3847/2041-8213/aacaf3"},
        {r::glazer20,"https://doi.org/10.3847/1538-4357/aba4a6"},
        {r::tilley19,"https://doi.org/10.1089/ast.2017.1794"},
        {r::hunten73,"https://doi.org/10.1175/1520-0469(1973)030<1481:TEOLGF>2.0.CO;2"},
        {r::ramirez14,"https://doi.org/10.1038/ngeo2000"},
        {r::watson81,"https://doi.org/10.1016/0019-1035(81)90101-9"},
        {r::walker81,"https://doi.org/10.1029/JC086iC10p09776"},
        {r::abbot12,"https://doi.org/10.1088/0004-637X/756/2/178"},
        {r::manabe67,"https://doi.org/10.1175/1520-0469(1967)024%3C0241:TEOTAW%3E2.0.CO;2"},
        {r::pierrehumbert10,"https://doi.org/10.1017/CBO9780511780783"},
        {r::forster21,"https://doi.org/10.1017/9781009157896.009"},
        {r::hansen74,"https://doi.org/10.1007/BF00168069"},
        {r::iacono08,"https://doi.org/10.1029/2008JD009944"},
        {r::yang13,"https://doi.org/10.1088/2041-8205/771/2/L45"},
        {r::yang23,"https://doi.org/10.1038/s41550-023-02015-8"},
        {r::yang14,"https://doi.org/10.1088/2041-8205/787/1/L2"},
        {r::karman19,"https://doi.org/10.1016/j.icarus.2019.02.034"},
        {r::gordon17,"https://doi.org/10.1016/j.jqsrt.2017.06.038"},
        {r::richard12,"https://doi.org/10.1016/j.jqsrt.2011.11.004"},
        {r::yang14b,"https://doi.org/10.1088/0004-637X/784/2/155"},
        {r::hoffman98,"https://doi.org/10.1126/science.281.5381.1342"},
        {r::kite09,"https://doi.org/10.1088/0004-637X/700/2/1732"},
        {r::marty98,"https://doi.org/10.1016/S0009-2541(97)00145-9"},
        {r::borysow93,"https://doi.org/10.1006/icar.1993.1117"},
        {r::perrin89,"https://doi.org/10.1016/0022-4073(89)90077-0"},
        {r::niemann10,"https://doi.org/10.1029/2010JE003659"},
        {r::tomasko08,"https://doi.org/10.1016/j.pss.2007.10.012"},
        {r::mckay91,"https://doi.org/10.1126/science.11538492"},
        {r::turbet20,"https://doi.org/10.1016/j.icarus.2020.113762"},
        {r::mlawer12,"https://doi.org/10.1098/rsta.2011.0295"},
        {r::koll18,"https://doi.org/10.1073/pnas.1809868115"},
        {r::loeb18,"https://doi.org/10.1175/JCLI-D-17-0208.1"},
        {r::turbet22,"https://doi.org/10.3847/PSJ/ac6cf0"},
        {r::sergeev22,"https://arxiv.org/abs/2109.11459"},
        {r::goldblatt13,"https://doi.org/10.1038/ngeo1892"},
        {r::menou15,"https://doi.org/10.1016/j.epsl.2015.07.046"},
        {r::shields13,"https://doi.org/10.1089/ast.2012.0961"},
        {r::gladman96,"https://doi.org/10.1006/icar.1996.0117"},
        {r::cowan11,"https://doi.org/10.1088/0004-637X/729/1/54"},
        {r::kahn85,"https://ntrs.nasa.gov/citations/19850056130"},
        {r::agol21,"https://doi.org/10.3847/PSJ/abd022"},
        {r::koll22,"https://doi.org/10.3847/1538-4357/ac3b48"},
        {r::kharecha05,"https://doi.org/10.1111/j.1472-4669.2005.00049.x"},
        {r::arney16,"https://doi.org/10.1089/ast.2015.1422"},
        {r::lehmer18,"https://doi.org/10.3847/1538-4357/aac104"},
        {r::lyons14,"https://doi.org/10.1038/nature13068"},
        {r::catling05,"https://doi.org/10.1089/ast.2005.5.415"},
        {r::kiang07,"https://doi.org/10.1089/ast.2006.0105"},
        {r::kiang07b,"https://doi.org/10.1089/ast.2006.0108"},
        {r::lehmer21,"https://doi.org/10.3389/fspas.2021.689441"},
        {r::takai08,"https://doi.org/10.1073/pnas.0712334105"},
        {r::mykytczuk13,"https://doi.org/10.1038/ismej.2013.8"},
        {r::gillooly01,"https://doi.org/10.1126/science.1061967"},
        {r::nrc07,"https://doi.org/10.17226/11919"},
        {r::bains04,"https://doi.org/10.1089/153110704773600203"},
        {r::stevenson15,"https://doi.org/10.1126/sciadv.1400067"},
        {r::sandstrom20,"https://doi.org/10.1126/sciadv.aax0272"},
        {r::mccollom13,"https://doi.org/10.2113/gselements.9.2.129"},
        {s::nist,"https://webbook.nist.gov/chemistry/"},
        {s::schulze08,"https://doi.org/10.1007/978-3-540-76817-3"},
        {s::kuhn79,"https://doi.org/10.1016/0019-1035(79)90126-X"},
        {s::mckay05,"https://doi.org/10.1016/j.icarus.2005.05.018"},
        {s::budisa14,"https://doi.org/10.3390/life4030331"},
        {s::hallsworth21,"https://doi.org/10.1038/s41550-021-01391-3"},
        {s::stevenson17,"https://doi.org/10.1111/1462-2920.13597"},
        {s::seager21,"https://doi.org/10.1089/ast.2020.2244"},
        {s::seager23,"https://doi.org/10.1073/pnas.2220007120"},
        {s::madhusudhan21,"https://doi.org/10.3847/1538-4357/abfd9c"},
        {s::shorttle24,"https://doi.org/10.3847/2041-8213/ad206e"},
        {s::wogan24,"https://doi.org/10.3847/2041-8213/ad2616"},
        {envelope::ref::thorngren16,"https://doi.org/10.3847/0004-637X/831/1/64"},
        {envelope::ref::asplund09,"https://doi.org/10.1146/annurev.astro.46.060407.145222"},
        {envelope::ref::zahnle14,"https://doi.org/10.1088/0004-637X/797/1/41"},
        {envelope::ref::janaf98,"https://janaf.nist.gov/"},
        {envelope::ref::guillot10,"https://doi.org/10.1051/0004-6361/200913396"},
        {envelope::ref::sander15,"https://doi.org/10.5194/acp-15-4399-2015"},
        {envelope::ref::wagner11,"https://doi.org/10.1063/1.3657937"},
        {s::leconte24,"https://doi.org/10.1051/0004-6361/202348928"},
        {s::hu25,"https://arxiv.org/abs/2507.12622"},
        {s::davies10,"https://doi.org/10.5194/se-1-5-2010"},
        {s::petrenko99,""},
        {r::luger15,"https://doi.org/10.1089/ast.2014.1231"},
        {r::baraffe15,"https://doi.org/10.1051/0004-6361/201425481"},
        {r::barnes16,"https://arxiv.org/abs/1608.06919"},
        {r::bourrier17,"https://doi.org/10.3847/1538-3881/aa859c"},
        {tide::ref::barr18,"https://doi.org/10.1051/0004-6361/201731992"},
        {tide::ref::lainey09,"https://doi.org/10.1038/nature08108"},
        {orbits::ref::holman99,"https://doi.org/10.1086/300695"},
        {orbits::ref::haghighipour13,"https://doi.org/10.1088/0004-637X/777/2/166"},
        {orbits::ref::eggl12,"https://doi.org/10.1088/0004-637X/752/1/74"},
        {orbits::ref::moriwaki04,"https://doi.org/10.1086/421342"},
        {orbits::ref::heppenheimer78,""},
        {orbits::ref::lurie17,"https://doi.org/10.3847/1538-3881/aa974d"},
        {orbits::ref::wright11,"https://doi.org/10.1088/0004-637X/743/1/48"},
        {orbits::ref::domingos06,"https://doi.org/10.1111/j.1365-2966.2006.11104.x"},
        {orbits::ref::barnes02,"https://doi.org/10.1086/341477"},
        {orbits::ref::heller13,"https://doi.org/10.1089/ast.2012.0859"},
        {orbits::ref::heller15,"https://doi.org/10.1017/S1473550413000463"},
        {orbits::ref::burrows01,"https://doi.org/10.1103/RevModPhys.73.719"},
        {orbits::ref::li18,"https://doi.org/10.1038/s41467-018-06107-2"},
        {orbits::ref::chen17,"https://doi.org/10.3847/1538-4357/834/1/17"},
    };
    return v;
}
inline const char* url(const char* cite) {
    for (const auto& l : links()) if (l.cite==cite || std::string_view(l.cite)==cite) return l.url;
    return "";
}

// How a derived quantity is computed, and from which papers.
struct How { const char* key; const char* formula; std::vector<const char*> sources; };
inline const std::vector<How>& table() {
    static const std::vector<How> v{
        {"starTemperatureK","T = 5772 K (L / R^2)^(1/4) from luminosity and radius (Stefan-Boltzmann)",{r::kippenhahn}},
        {"starLuminositySun","L = R^2 (T / 5772 K)^4, or main sequence L = M^4 (M > 0.43), 0.23 M^2.3 below",{r::kippenhahn}},
        {"starMassSun","main-sequence mass-luminosity relation inverted: M = L^(1/4), or (L / 0.23)^(1/2.3) for L < 0.033",{r::kippenhahn}},
        {"mainSequenceGyr","t_ms = 10 Gyr M^-2.5",{r::kippenhahn}},
        {"luminosityAtAgeSun","L(t) = L_now (1 - 0.625 t_now / t_ms) / (1 - 0.625 t / t_ms): the Sun's brightening (70 % at birth) scaled to the star's lifetime",{r::gough81}},
        {"redPermille","share of 565-780 nm in 380-780 nm of a Planck spectrum at T_eff, Sun = 500",{r::kiang07}},
        {"semiMajorAU","Kepler III: a^3 = M P^2 (AU, M_sun, years)",{}},
        {"periodDays","Kepler III: P = 365.25 d sqrt(a^3 / M)",{}},
        {"fluxEarth","S = L / a^2 / sqrt(1 - e^2): orbit-mean starlight vs Earth's",{}},
        {"massEarth","m = m sin i / 0.866 (median random orientation), or Earth-like rock (32.5 % iron core) of this radius",{r::zeng16}},
        {"radiusEarth","Earth-like rock (32.5 % iron core) of this mass",{r::zeng16}},
        {"gravityG","g = M / R^2 (Earth units)",{}},
        {"escapeKmS","v_esc = 11.19 km/s sqrt(M / R)",{}},
        {"densityEarth","rho = M / R^3 (Earth units)",{}},
        {"waterMassPermille","water the density needs: 0 while rock without iron is as large, else the share over an Earth-like core (50 % at most); envelope beyond +30 % of rock",{r::zeng16,r::agol21}},
        {"waterMassAllowedPermille","water that would explain the radius over an Earth-like core; less iron explains it too, so it is not assumed",{r::zeng16,r::agol21}},
        {"runawayFluxEarth","S_eff,runaway(T_eff) for 0.1, 1 and 5 M_earth, linear in log mass between them (as published, no 3D factor)",{r::kopparapu14}},
        {"lockedRunawayFluxEarth","locked water planet: the flux at which, under its day-side deck, it absorbs more than its saturated day side (what a planet with Earth's clouds absorbs at the runaway edge) and its dry night side (nightRadiatorWm2) emit together",{r::yang13,r::yang14,r::yang14b,r::yang23}},
        {"nightRadiatorWm2","locked water planet near the runaway: clear-sky emission of the night side, 30 % free-tropospheric humidity under the day side's temperatures (330 K moist adiabat)",{r::yang14b}},
        {"maxGreenhouseFluxEarth","S_eff,max-greenhouse(T_eff) polynomial",{r::kopparapu14}},
        {"recentVenusFluxEarth","S_eff,recent-Venus(T_eff) polynomial: inner edge of the optimistic zone",{r::kopparapu14,r::kopparapu13}},
        {"earlyMarsFluxEarth","S_eff,early-Mars(T_eff) polynomial: outer edge of the optimistic zone",{r::kopparapu14,r::kopparapu13}},
        {"zonePermille","(S_inner - S) / (S_inner - S_outer): position in the conservative zone, 0 at the runaway edge, 1000 at the maximum-greenhouse edge",{r::kopparapu14}},
        {"xuvTodayPerBolPpm","measured X-ray L_X plus EUV = L_X 460 F_X^-0.425 (surface flux), over L_bol; the Sun 3.7 ppm at L_X = 10^27.35",{r::king18,r::judge03,r::wheatley17,r::ribas17,r::foster22,r::fuhrmeister24,r::rukdee26}},
        {"saturationGyr","t_sat = 0.1 Gyr M^-2.5 (0.03-7 Gyr), fitted with the shoreline; the lifetime dose does not use the measured X-ray (xrayHistory does)",{r::jackson12,r::pass22}},
        {"xuvDeclineIndex","after saturation XUV ~ t^-1.23 (Sun); with xrayHistory the power law from saturation down to the measured output today",{r::ribas05,r::king18}},
        {"xuvTotalEarth","lifetime X-ray + EUV dose: 1e-3 L saturated for t_sat = 0.1 Gyr M^-2.5, then t^-1.23, at a^-2, vs Earth's",{r::ribas05,r::jackson12}},
        {"xuvNowEarth","present XUV flux: the star's measured X-ray + EUV from it vs the Sun's, else (t / t_sat)^-1.23 after saturation, at a^-2, vs Earth's",{r::ribas05,r::jackson12,r::king18}},
        {"shorelinePermille","r = 2.82 (v_esc / v_earth)^3.25 / XUV dose, fitted on JWST rocky planets (bare and lava), Mercury, Moon, Mars, Earth, Venus; kept air r^4 / (1 + r^4)",{r::zahnle17}},
        {"meltEquilibriumK","(S 1361 W/m2 / 4 sigma)^(1/4): black ground, heat spread round the planet; above the 1393 K peridotite solidus a global magma ocean, whose melt holds 400 times the air's volatiles (r x 401)",{r::hirschmann00,r::nguyen26}},
        {"magmaOcean","1 when meltEquilibriumK reaches the solidus",{r::hirschmann00,r::nguyen26}},
        {"lockingGyr","t = w a^6 I Q / (3 G M*^2 k2 R^5), Q = 100, k2 = 0.3, I = 0.33 m R^2; w is drawn from the spins giant impacts leave (Spin.h)",{r::gladman96,r::kokubo10}},
        {"locked","tidally locked when the despinning time is shorter than the age",{r::gladman96}},
        {"dayHours","a locked planet's day is its year; one still free whose day nobody measured gets one drawn from the spins giant impacts leave, slowed by its star and by a moon made of the debris (Spin.h)",{r::gladman96,r::kokubo10}},
        {"tiltDeg","tides erase a locked planet's tilt; an unmeasured lean of a free one is drawn: giant impacts leave any direction as likely as any other (Spin.h)",{r::gladman96,r::kokubo10}},
        {"waterOceans","energy-limited escape: W = W0 exp(-0.4 (XUV R^3 / M^2 - 1)), Mars keeps ~15 %; above the runaway edge the steam air's escape (youngWaterLossOceans) up to this age, or the vapour measured",{r::watson81}},
        {"pressurePa","Earth's inventory per mass: p = 1 atm g^2 x kept share, plus the CO2 of the carbonate-silicate balance",{r::zahnle17,r::walker81}},
        {"carbonDioxidePpm","CO2 where weathering (p/p_e)^0.5 e^(0.09 dT) (1 + 0.045 dT)^0.65 x land balances outgassing M (t/4.57)^-0.5",{r::walker81,r::abbot12,r::menou15,r::hoffman98,r::marty98,r::kite09}},
        {"starMetallicity","given: iron of the star against the Sun's, [Fe/H]; decides what the rock of its planets is made of",{}},
        {"volcanismEarth","posed: outgassing against M (t/4.57)^-0.5, what the mass and the age give",{r::walker81}},
        {"methanePpm","measured (Titan) plus biogenic CH4 = productivity x 1000 / (1 + 554 O2/O2_e) ppm, <= 0.1 CO2 (haze), solved with the climate",{r::kharecha05,r::arney16,r::niemann10}},
        {"bondAlbedo","14-band shortwave tables (RRTMG-SW on this column: Rayleigh, H2O, CO2, O2/O3 absorption, a liquid cloud deck) weighted by the star's spectrum, over the ground (Earth's clear-sky albedo) plus ice; Earth's cloud cover x wetness gives 45.8 W/m2 of cloud reflection under the Sun, less under a red star; a locked water planet carries a thick day-side deck whose cover grows with the flux (fitted on cloud-permitting runs), and its night-side ice stays dark; an air thinner than 0.3 of Earth's keeps its clouds",{r::zhang20,r::iacono08,r::hansen74,r::shields13,r::loeb18,r::yang13,r::yang23}},
        {"equilibriumK","T_eq = (S 1361 W/m2 (1 - A) / 4 sigma)^(1/4)",{}},
        {"surfaceK","radiative-convective column: absorbed = emitted; HITRAN 2016 correlated-k H2O/CO2, MT_CKD continuum, CH4 bands, N2/H2/CO2/CH4 collision-induced pairs on a moist adiabat; CO2 lines broadened by CO2 with sub-Lorentzian far wings in a CO2 air; methane cold trap; Earth's cloud longwave share; a high haze returns half its sunlight to space; warm stable root; on a frozen planet CO2 above its frost point freezes out on the ground",{r::turbet17,r::manabe67,r::pierrehumbert10,r::gordon17,r::mlawer12,r::karman19,r::richard12,r::turbet20,r::perrin89,r::borysow93,r::mckay91,r::loeb18}},
        {"hazeAbsorbedShare","measured share of the absorbed sunlight taken up by a high haze clear in the infrared (Titan ~0.5): half of it goes back to space, the anti-greenhouse",{r::tomasko08,r::mckay91}},
        {"flareSuperPerYear","superflares (>= 1e33 erg, bolometric) per year from the star's measured flare frequency, log nu = b - s log E",{r::howard18,r::glazer20}},
        {"flareDoseProxima","flare energy from 10^30.5 to 10^34 erg per day over a^2, the integral of E dnu, against Proxima b's (s 0.98, b 30.6 at 0.0485 AU)",{r::howard18,r::glazer20}},
        {"flareOzoneLossPermille","Earth-like ozone lost in 5 years if the flares carry proton events as Proxima's: 1 - 0.1^dose (Proxima b 90 %, Howard et al. 2018 with Tilley et al. 2019's photochemistry); reported, not applied",{r::howard18,r::tilley19}},
        {"hydrogenEscape","escape of a posed H2 share: the lower of the diffusion limit 2.5e13 f/(1+f) cm-2 s-1 x (g/g_earth)(mu/28)(T_skin/250 K)^-1/4 and energy-limited 0.15 F_XUV R / (4 G M m_H2) on today's XUV",{r::hunten73,r::ramirez14,r::watson81}},
        {"hydrogenSupplyEarth","the H2 supply that holds that share, in Earth's volcanic H2 (~1e10 cm-2 s-1)",{r::ramirez14}},
        {"hydrogenLifetimeMyr","the H2 column over its escape: how long the share lasts without resupply",{r::hunten73}},
        {"hydrogenPpm","measured or posed share of H2 in the air (not derived): its pairs with N2, CO2 and itself absorb the far infrared",{r::richard12,r::turbet20}},
        {"greenhouseK","T_surface - T_eq",{r::pierrehumbert10}},
        {"longwaveTau","grey-equivalent infrared optical depth of the column",{r::pierrehumbert10}},
        {"warmestK","spinning: mean + 15 K tropics; locked: day side (4 f)^(1/4) x mean with Koll's redistribution f",{r::koll22}},
        {"nightK","locked night side: eps^(1/4) x mean, eps = X / (2 + X) of the evenly spread heat reaches it",{r::koll22,r::cowan11}},
        {"areaMeanK","locked: the temperature averaged over the sphere, each place sending out eps / 4 + (1 - eps) cos z of the starlight (night eps / 4); compare with 3D models",{r::koll22,r::cowan11}},
        {"oceanPermille","1 - exp(-1.238 W g): Earth's oceans cover 71 %",{}},
        {"photonsEarth","S x photons of 400 nm..edge per watt of a Planck spectrum vs the Sun's 400-750 nm",{r::lehmer18,r::kiang07}},
        {"photosynthesisPermille","photons x warmth of the producer belt x water x thawed area",{r::lehmer18}},
        {"oxygenPermille","photosynthesis only (the trace starlight splits from CO2 is oxygenChemistryPermille of the `lifeless` key): O2 = 21 % x logistic((t - 0.7 Gyr) / tau_ox) / Earth's, tau_ox ~ 1 / productivity",{r::lyons14,r::lehmer18}},
        {"animalsFromAgeGyr","the age when O2 passes 2.1 kPa on the same logistic (oxygen alone: CO2 above 5 kPa or heat above 50 C still keep large animals out)",{r::catling05}},
        {"radiationPermille","surface dose ~ XUV_now^(1/4) / (air column + 0.05)",{}},
        {"magneticPermille","field ~ sqrt(M) min(1, (24 h / day)^0.2), rough",{}},
        {"uvbEarthTop","S x Planck share of 280-315 nm vs the Sun's: UV-B at the top of the air",{r::rugheimer15,r::segura03}},
        {"rainMm","900 mm S (1 - A) / 0.70 e^(0.02 dT) sqrt(ocean / 0.71)",{}},
        {"envelopeMetallicity","metals of the hydrogen envelope Z_p / Z_* = 9.7 (M / M_jup)^-0.45, the star solar; C, N, O in the Sun's ratios",{envelope::ref::thorngren16,envelope::ref::asplund09}},
        {"quenchCarbonK","temperature where CO -> CH4 (t = 1.5e-6 s / P m^-0.7 e^(42000/T)) becomes faster than mixing H^2 / K_zz, K_zz = 1e8 cm2/s, down a grey Milne-Eddington profile (tau = (P / 0.1 bar)^2) on the H2 adiabat",{envelope::ref::zahnle14,envelope::ref::guillot10}},
        {"quenchCarbonBar","pressure of quenchCarbonK",{envelope::ref::zahnle14,envelope::ref::guillot10}},
        {"quenchNitrogenK","temperature where N2 -> NH3 (t = 1e-7 s / P e^(52000/T)) becomes faster than mixing, same profile",{envelope::ref::zahnle14,envelope::ref::guillot10}},
        {"coldTrapK","temperature of the level where water's saturated share is lowest (envelope), or the skin T_eq 2^-1/4 (hycean)",{envelope::ref::guillot10}},
        {"liquidOceanKm","liquid water under a hycean layer down to ice VI / VII (melting 0.632 GPa at 273 K, 2.216 GPa at 355 K), depth = P_melt / (rho g)",{envelope::ref::wagner11}},
        {"spectrumMethanePpm","CH4 above the cold trap: CO + 3 H2 = CH4 + H2O at the carbon quench (envelope) or at the ocean surface (hycean), JANAF free energies",{envelope::ref::janaf98,envelope::ref::zahnle14}},
        {"spectrumCarbonDioxidePpm","CO2 above the cold trap: CO + H2O = CO2 + H2 at the same point; under a hycean layer dissolved by Henry's law into the liquid ocean",{envelope::ref::janaf98,envelope::ref::sander15}},
        {"spectrumCarbonMonoxidePpm","CO above the cold trap, same equilibrium",{envelope::ref::janaf98}},
        {"spectrumWaterPpm","H2O above the cold trap: the lower of the equilibrium share and saturation at the cold trap",{envelope::ref::janaf98}},
        {"spectrumAmmoniaPpm","NH3 above the cold trap: N2 + 3 H2 = 2 NH3 at the nitrogen quench (envelope) or at the surface, dissolved into the ocean by Henry's law (hycean; no NH4+ speciation)",{envelope::ref::janaf98,envelope::ref::zahnle14,envelope::ref::sander15}},
        {"heatFluxMilliW","Earth's 87 mW/m2 x M / R^2 x (age / 4.57 Gyr)^-0.5 (radiogenic heat per mass, decaying), plus tidalHeatMilliW",{s::davies10,tide::ref::barr18}},
        {"tidalHeatMilliW","locked eccentric orbit: E = (21/2) (-Im k2) R^5 w^5 e^2 / G over 4 pi R^2, Maxwell mantle at the stable temperature where tide meets convection (melt-weakened rock, B = 25, core left out); a floor: Io comes out 0.37 W/m2 against ~2 observed",{tide::ref::barr18,tide::ref::lainey09}},
        {"youngRunawayMyr","the age until which L(t) / a^2 stayed above the runaway edge (BHAC15 track scaled to today's luminosity, T_eff(t), this planet's mass), from 10 Myr",{r::baraffe15,r::kopparapu14,r::barnes16,r::bourrier17}},
        {"youngWaterLossOceans","hydrogen escape from the steam air in that phase (Luger & Barnes 2015): energy-limited reference flux 0.15 F_XUV R / (4 G M m_H), slowed where it drags oxygen along, capped by diffusion through oxygen where it does not; 9 kg of water per kg of hydrogen, F_XUV = 1e-3 L(t) / 4 pi a^2 on the star's XUV track, in Earth oceans (1.39e21 kg); waterOceans keeps the lower of this and the dose scaling",{r::luger15,r::barnes16}},
        {"youngWaterLossCapacityOceans","the same phase without the oxygen: 9 x 0.15 pi F_XUV R^3 / (G M), all of the energy-limited flux taken as hydrogen",{r::luger15}},
        {"youngOxygenKept","share of the lost water's oxygen that stayed: 1 - (F_ref - F_H) / (8 F_H), F_ref the energy-limited flux in hydrogen masses, F_H the hydrogen leaving",{r::luger15}},
        {"youngDiffusionMyr","how long in that phase hydrogen was capped by diffusion through the oxygen left behind: b g (m_O - m_H) / (k T (1 + X_O/X_H)), b = 4.8e17 T^0.75 cm^-1 s^-1, T = 400 K",{r::luger15}},
        {"shellTidalMilliW","tides inside the ice shell of a locked eccentric planet: Maxwell ice (3.5 GPa, 1e14 Pa s at 260 K, 60 kJ/mol), thin membrane over the ocean k2 = xi / (1 - xi + Lambda), 10.5 (nR)^5 e^2 (-Im k2) / G; thins iceShellKm (S21 model)",{tide::ref::beuthe15,tide::ref::barr18}},
        {"mantleK","the mantle temperature of that tidal-convective equilibrium (solidus 1600 K, melt breakdown 1800 K)",{tide::ref::barr18}},
        {"iceShellKm","conductive ice: d = 2.5 W/m/K (273 K - T_surface) / heat flux; on a locked eccentric orbit the heat flux includes the shell's own tide (shellTidalMilliW)",{s::petrenko99,s::davies10}},
        {"lightTemperatureK","several stars: the temperature of one star with the same share of red in its visible light as all of them together",{}},
        {"fluxFaintestEarth","several stars: the least light over every phase of the stars and the planet, eclipses between the stars left out",{orbits::ref::eggl12}},
        {"fluxBrightestEarth","several stars: the most light over every phase of the stars and the planet",{orbits::ref::eggl12}},
        {"otherStarsFluxEarth","part of fluxEarth from the other stars: L <1/r^2>, the orbit mean 1 / |A^2 - a^2| of circular coplanar orbits, 1 / sqrt(1 - e^2) for the eccentric one",{}},
        {"orbitLimitAU","the critical orbit of Holman & Wiegert: a_b (0.464 - 0.380 mu - 0.631 e + 0.586 mu e + 0.150 e^2 - 0.198 mu e^2) round one star, a_b (1.60 + 5.10 e - 2.22 e^2 + 4.12 mu - 4.27 e mu - 5.09 mu^2 + 4.61 e^2 mu^2) round both",{orbits::ref::holman99}},
        {"orbitRoom","orbitLimitAU / a round one star, a / orbitLimitAU round both, the tightest star: over 1 the orbit lasts, under 0.9 the verdict is that no planet is there",{orbits::ref::holman99}},
        {"eccentricity","given; else in a system of several stars what the others force on a circle: (5/4) (a / a_b) e_b / (1 - e_b^2) round one, (5/4) (m1 - m2) / (m1 + m2) (a_b / a) e_b round both",{orbits::ref::heppenheimer78,orbits::ref::moriwaki04}},
        {"hostRadiusEarth","mean mass-radius relation of planets: 1.008 M^0.279, 0.808 M^0.589 from 2 M_earth, 17.74 M^-0.044 from 132",{orbits::ref::chen17}},
        {"moonDistanceKm","Kepler III round the planet",{}},
        {"moonPeriodDays","Kepler III round the planet",{}},
        {"moonFarthestKm","0.4895 R_H (1 - 1.0305 e_p - 0.2738 e_m), retrograde 0.9309 R_H (1 - 1.0764 e_p - 0.9812 e_m), R_H = a (M_p / 3 M_*)^(1/3)",{orbits::ref::domingos06}},
        {"moonNearestKm","fluid Roche limit 2.44 R_m (M_p / M_m)^(1/3), or the planet's surface",{}},
        {"moonLifeGyr","longest tidal life of a moon of this mass: (2/13) a_max^6.5 Q / (3 k2 R_p^5 M_m) sqrt(M_p / G), Q / k2 = 2e5 for giants, 330 for rock; uncertain by a factor of ten",{orbits::ref::barnes02}},
        {"eclipsePermille","starlight lost in the planet's shadow over its year: asin(sqrt((R_p^2 - h^2) / (d^2 - h^2))) / pi, h = d sin(tilt) sin(phase)",{orbits::ref::heller13}},
        {"hostLightEarth","starlight the planet reflects on the moon: a Lambert sphere averaged round the orbit, (8 / 3 pi^2) A (R_p / d)^2 of the starlight",{orbits::ref::heller13}},
        {"hostHeatWm2","the planet's infrared per m2 of the moon's surface: (S (1 - A) / 4 + own heat) (R_p / d)^2 / 4; the own heat is Jupiter's 7.5 W/m2 scaled as M^1.77 t^-1.3 unless given",{orbits::ref::heller13,orbits::ref::heller15,orbits::ref::burrows01,orbits::ref::li18}},
        {"heatAsFluxEarth","the planet's heat and the tides (tidalHeatMilliW) as the starlight that would be absorbed as much; it counts towards the runaway edge",{orbits::ref::heller13}},
        {"cloudDeckPa","dry adiabat T = T_s (p/p_s)^(R/c_p), R/c_p 0.19 (CO2) .. 0.286 (N2): the level at 300 K",{r::pierrehumbert10}},
    };
    return v;
}
inline const How* how(std::string_view key) {
    for (const auto& h : table()) if (key==h.key) return &h;
    return nullptr;
}

// In a system of several stars, or on a moon, the same keys follow longer rules.
inline const How* how(std::string_view key,bool severalStars,bool moon) {
    static const std::vector<How> moons{
        {"fluxEarth","starlight less the planet's shadow (eclipsePermille), plus the light the planet reflects (hostLightEarth)",{orbits::ref::heller13}},
        {"dayHours","the moon keeps one face to its planet: the star's day is 1 / (1 / moonPeriodDays - 1 / periodDays), plus for a retrograde moon",{r::gladman96}},
        {"tidalHeatMilliW","E = (21/2) (-Im k2) R^5 w^5 e^2 / G over 4 pi R^2 on the moon's own orbit, Maxwell mantle at the stable temperature where tide meets convection; a floor: Io comes out 0.37 W/m2 against ~2 observed",{tide::ref::barr18,tide::ref::lainey09}},
    };
    static const std::vector<How> stars{
        {"fluxEarth","sum over the stars of L <1 / r^2>: 1 / |a^2 - r^2| for circular coplanar orbits, over sqrt(1 - e^2)",{}},
        {"runawayFluxEarth","1 / S = sum of share_i / S_i over the stars, each with its own runaway edge for this mass",{orbits::ref::haghighipour13,r::kopparapu14}},
        {"maxGreenhouseFluxEarth","1 / S = sum of share_i / S_i over the stars, each with its own maximum-greenhouse edge",{orbits::ref::haghighipour13,r::kopparapu14}},
        {"recentVenusFluxEarth","1 / S = sum of share_i / S_i over the stars, each with its own recent-Venus edge",{orbits::ref::haghighipour13,r::kopparapu14}},
        {"earlyMarsFluxEarth","1 / S = sum of share_i / S_i over the stars, each with its own early-Mars edge",{orbits::ref::haghighipour13,r::kopparapu14}},
        {"redPermille","share of 565-780 nm in 380-780 nm of the light of all the stars together, Sun = 500",{r::kiang07}},
        {"xuvTotalEarth","lifetime X-ray + EUV dose of every star with its own saturation time; a star held by a close companion's tides (under 10 days) keeps the level of its Rossby number for good",{r::ribas05,r::jackson12,orbits::ref::wright11,orbits::ref::lurie17}},
        {"xuvNowEarth","present X-ray + EUV flux of every star; a star held by a close companion's tides (under 10 days) keeps the level of its Rossby number for good",{r::ribas05,r::jackson12,orbits::ref::wright11,orbits::ref::lurie17}},
    };
    if (moon) for (const auto& h : moons) if (key==h.key) return &h;
    if (severalStars) for (const auto& h : stars) if (key==h.key) return &h;
    return how(key);
}

// Where an observed catalogue value comes from.
inline std::string archive(std::string_view id,const char* name) {
    if (id=="earth" || id=="mars" || id=="venus") return "https://nssdc.gsfc.nasa.gov/planetary/factsheet/"+std::string(id)+"fact.html";
    std::string u="https://exoplanetarchive.ipac.caltech.edu/overview/";
    for (const char* c=name; *c; ++c) {
        if (*c==' ') u+="%20";
        else if (*c=='\'') u+="%27";
        else u+=*c;
    }
    return u;
}
} // namespace aiverse::genesis::exoplanet::sources
