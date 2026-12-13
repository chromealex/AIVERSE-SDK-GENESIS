"""Two water guilds, no feeding. Run this file directly for synthetic tests.

All masses are integer mmol C. The result describes the chemical guild.
Supply, support, uptake_carry, detritus, bound and residual are system-wide.
Residual checks the reduced-C inventory including precursor and both guilds.
"""
if __package__:
    from .oracle import _check, _uint
else:
    from oracle import _check, _uint


def _snapshot(row):
    counts = [_uint(x["count"], 1_000_000) for x in row["lines"]]
    _check(len(counts) == 4 and not any(counts[2:]), "unexpected basal guild")
    for field in ("herbivores", "predators", "eatenBasalMilli", "eatenHerbivoreMilli"):
        _check(row.get("foodWeb", {}).get(field, 0) == 0, "feeding outside audit")
    b = row["biomass"]
    live = [_uint(x) for x in b["livingMmol"]]
    _check(len(live) == 6 and not any(live[2:]), "unexpected biomass")
    _check(all(live[i] <= 4*counts[i] for i in (0,1)), "over capacity")
    debris = _uint(b["detritusMmol"])
    bound = _uint(row["prebiotic"]["boundMmol"])
    _check(sum(live)+debris+bound == _uint(row["cMmol"]), "carbon partition")
    return counts[:2], live[:2], debris, bound


def _split(amount, photo_gap, chemical_gap):
    # With exactly two groups, largest-remainder apportionment rounds
    # the first share to nearest, breaking halves in favour of group 0.
    room = photo_gap + chemical_gap
    photo = (2*amount*photo_gap + room)//(2*room) if room else 0
    return photo, amount-photo


def audit_multi(previous, current, assimilation_permille=700):
    """Check a full adjacent pair. Raise ValueError on any discrepancy."""
    try:
        return _audit(previous, current, _uint(assimilation_permille, 1000))
    except (KeyError, TypeError, IndexError) as error:
        raise ValueError("Incomplete earthOcean row") from error


def _audit(previous, current, efficiency):
    tick = _uint(current["tick"], 512)
    _check(tick == _uint(previous["tick"], 511)+1, "nonconsecutive snapshots")
    _, old, debris, old_bound = _snapshot(previous)
    counts, live, detritus, bound = _snapshot(current)
    g, p = current["geology"], current["prebiotic"]
    dark = _uint(current["hydrothermal"]["fixedMmol"])
    assigned = _uint(p["inputMmol"])
    released = _uint(p["releasedMmol"])
    transferred = _uint(p["transferredMmol"])
    founder = _uint(p["founderCarbonMmol"])
    _check(assigned <= dark and old_bound+assigned == released+transferred+bound,
           "precursor balance")
    _check(bool(founder) == bool(transferred) and founder % 4 == 0 and
           founder <= min(transferred, 4*counts[1]), "founder debit")
    if "marine" in current:
        sources = current["marine"]["sources"]
        for field in ("inputMmol","releasedMmol","transferredMmol","founderCarbonMmol","boundMmol"):
            _check(sum(_uint(site[field]) for site in sources) == p[field], "source sum "+field)
        for site in sources:
            f, t = site["founderCarbonMmol"], site["transferredMmol"]
            _check(f % 4 == 0 and f <= t and bool(f) == bool(t), "site transfer")
            if t:
                _check(site["firstPopulation"] == tick and not site["boundMmol"] and
                       t//4 == site["quota"], "source retirement")
                if "chemical" in current.get("ecosystems", {}):
                    k = _uint(site["region"], 64)-1
                    _check(k >= 0 and f <= 4*current["ecosystems"]["chemical"][k],
                           "survivor capacity")

    withdrawn = _uint(current["oxidizedMmol"])+_uint(g["burialFluxMmol"])
    _check(withdrawn <= debris, "opening detritus exhausted")
    incoming = _uint(current["fixedMmol"])+dark+_uint(g["returnedCMmol"])
    residual = current["cMmol"]-previous["cMmol"]-incoming+withdrawn
    _check(residual == 0, "reduced carbon balance")
    supply = debris-withdrawn+incoming+old_bound-bound-founder

    before, after = previous["biomass"], current["biomass"]
    ceiling = [4*n for n in counts]
    initial = [old[0], old[1]+founder]
    retired, gaps, carries = [], [], []
    for i, mass in enumerate(initial):
        aged, part = divmod(mass+_uint(before["turnoverCarry"][i],19),20)
        held = min(ceiling[i],mass-aged)
        retired.append(mass-held)
        gaps.append(ceiling[i]-held)
        carries.append(part if held else 0)

    room = sum(gaps)
    absorbed, fraction = divmod(min(supply,room)*efficiency+
                                _uint(before["assimilationCarry"][0],999),1000)
    fraction = fraction if efficiency and absorbed < room else 0
    shares = _split(absorbed,*gaps)
    for i in (0,1):
        _check(live[i] == initial[i]-retired[i]+shares[i], "guild allocation")
    _check(detritus == supply+sum(retired)-absorbed, "closing detritus")
    support = 1000*sum(live)//sum(ceiling) if sum(ceiling) else 0
    for field, wanted in (("supportPermille",support), ("turnoverMmol",sum(retired)),
                          ("uptakeMmol",absorbed), ("turnoverCarry",carries+[0]*4),
                          ("assimilationCarry",[fraction,0,0])):
        _check(after[field] == wanted, field)
    for field in ("grazedMmol","huntedMmol","herbivoreGainMmol","predatorGainMmol"):
        _check(after[field] == 0, "unexpected "+field)
    return dict(tick=tick, count=counts[1], opening=old[1], founder=founder,
                transferred=transferred, supply=supply, ceiling=ceiling[1],
                turnover=retired[1], uptake=shares[1], live=live[1], detritus=detritus,
                bound=bound, shortfall=ceiling[1]-live[1], support=support,
                turnover_carry=carries[1], uptake_carry=fraction, residual=residual)


if __name__ == "__main__":
    import unittest
    from test_oracle import snapshot, transfer
    from oracle import audit_pair

    def two(tick, photo, chemical, debris, counts=(1,1)):
        r = snapshot(tick,counts[1],chemical,debris,0)
        r["lines"][0]["count"] = counts[0]
        r["biomass"]["livingMmol"][0] = photo
        r["cMmol"] += photo
        return r

    class TestMulti(unittest.TestCase):
        def test_tie(self):
            a,b = two(0,0,0,2),two(1,1,0,1)
            b["biomass"].update(assimilationCarry=[400,0,0],uptakeMmol=1,supportPermille=125)
            result = audit_multi(a,b)
            self.assertEqual((result["uptake"],result["support"],result["uptake_carry"]),(0,125,400))
            b["biomass"]["livingMmol"][:2] = [0,1]
            with self.assertRaisesRegex(ValueError,"guild allocation"):
                audit_multi(a,b)

        def test_shared_carry(self):
            # Gaps 1:4. Three units yield 2.1 + 0.9 carried = 3 split 1:2.
            a,b = two(1,3,0,3),two(2,4,2,0)
            a["biomass"]["assimilationCarry"][0] = 900
            b["biomass"].update(turnoverCarry=[3,0,0,0,0,0],uptakeMmol=3,supportPermille=750)
            r = audit_multi(a,b)
            self.assertEqual((r["uptake"],r["shortfall"],r["uptake_carry"]),(2,2,0))

        def test_retirement_unavailable(self):
            a,b = two(1,1,4,0),two(2,0,0,5,(1,0))
            a["biomass"]["turnoverCarry"][:2] = [19,19]
            b["biomass"]["turnoverMmol"] = 5
            r = audit_multi(a,b,1000)
            self.assertEqual((r["turnover"],r["live"],r["supply"]),(4,0,0))

        def test_single_compatibility(self):
            a,b = transfer()
            self.assertEqual(audit_multi(a,b),audit_pair(a,b))

        def test_exact_remainders(self):
            for x in range(13):
                for y in range(13):
                    for amount in range(x+y+1):
                        a,b = _split(amount,x,y)
                        self.assertEqual(a+b,amount)
                        self.assertTrue(0 <= a <= x and 0 <= b <= y)
                        # Each share differs by at most half a unit. Exact ties round up for photo.
                        error = 2*(a*(x+y)-amount*x)
                        if x+y:
                            self.assertTrue(-(x+y) < error <= x+y)

    unittest.main()
