"""Audit reserve access, chemical carbon allocation and both reaction ledgers."""


def audit_hydrothermal(rows, cfg):
    """Check a complete earthOrigins history, including its initial state."""
    assert rows and rows[0]["tick"] == 0
    reserve_share = cfg.get("ventReservePermille", 0)
    fraction = cfg.get("chemosynthesisPermille", 0)
    enabled = bool(reserve_share or fraction)
    initial = rows[0]["h2Mmol"] * reserve_share // 1000
    # Integrate the ideal requests over the complete prefix. Check both
    # carries independently of the remainders printed by the bridge.
    first_fixation = -1
    activity_sum = requested_c = released = retained_c = 0
    for tick, row in enumerate(rows):
        assert row["tick"] == tick, ("Expected interval 1", tick)
        assert ("hydrothermal" in row) == enabled, ("Unexpected hydrothermal fields", tick)
        vent = row.get("hydrothermal", {})
        methane = row["reducedMmol"]
        dark = vent.get("fixedMmol", 0)
        reactions = methane + dark
        assert 0 <= methane <= reactions <= cfg["chemicalCapacity"]
        assert row["anaerobicJ"] == 131 * methane + 80 * dark, ("Chemical energy", tick)
        activity = share = 0
        if tick:
            prev = rows[tick - 1]
            water = row["liquidPermille"][0]
            activity = min(row["planet"]["volcanismPermille"], water)
            activity_sum += activity
            membrane = prev.get("membranes", {})
            transport = membrane["transportPermille"] if any(membrane.get("sharesPpm", ())) else 1000
            nutrient = row["nutrients"]["limitationPermille"] if cfg.get("nutrientCycles") else 1000
            count = prev["lines"][1]["count"]
            limiter = min(transport, nutrient, cfg["assimilationPermille"], water, 1000 * count // (40 + count))
            share = fraction * limiter // 1000
            requested_c += reactions * share
        else:
            assert reactions == 0
        expected, carry = divmod(initial * cfg.get("ventRatePermille", 0) * activity_sum, 128000000)
        unlocked = min(expected, initial)
        remaining = initial - unlocked
        if dark and first_fixation < 0:
            first_fixation = tick
        retained_c += dark
        assert retained_c == requested_c // 1000, ("Light-independent carbon", tick)
        if enabled:
            report = dict(initialReserveMmol=initial, reserveMmol=remaining,
                          releasedTotalMmol=unlocked, releasedMmol=unlocked - released,
                          carry=carry if remaining else 0, activityPermille=activity,
                          fixationPermille=share, fixationCarry=requested_c % 1000,
                          firstFixation=first_fixation)
            for key, value in report.items():
                assert vent[key] == value, ("Hydrothermal mismatch", tick, key, vent[key], value)
        released = unlocked
        assert row["h2Mmol"] >= remaining, ("Shielded H2 consumed", tick)
        if not tick:
            continue
        # The vent is a subset of H2, not a second hydrogen pool. Volcanic
        # sink H2 belongs to geology and does not enter these four balances.
        spent = 4 * methane + 2 * dark
        assert spent <= prev["h2Mmol"] - remaining
        assert prev["h2Mmol"] - row["h2Mmol"] == spent, ("H2", tick)
        assert row["ch4Mmol"] - prev["ch4Mmol"] == methane, ("CH4", tick)
        assert row["h2oMmol"] - prev["h2oMmol"] == 2 * reactions, ("H2O", tick)
        geo = row["geology"]
        wet = row["liquidPermille"][0] or (cfg["alternatives"] and any(row["liquidPermille"][1:]))
        unused_co2 = prev["co2Mmol"] + geo["addedCO2Mmol"] - row["fixedMmol"] - reactions
        assert unused_co2 >= 0
        if not wet:
            assert reactions == 0
        elif unused_co2 and reactions < cfg["chemicalCapacity"]:
            # When CO2 is not binding, a further reaction must cost too much
            # H2, including any fractional assignment to C on that next act.
            extra_cost = 2 if requested_c % 1000 + share >= 1000 else 4
            assert row["h2Mmol"] - remaining < extra_cost, ("Unused H2 capacity", tick)
        net_photo = row["fixedMmol"] - row["oxidizedMmol"]
        assert row["cMmol"] - prev["cMmol"] == (
            net_photo + dark + geo["returnedCMmol"] - geo["burialFluxMmol"]), ("Reduced C", tick)
        oxygen = row["oxygenPpm"] + row.get("oceanOxygen", {}).get("totalMmol", 0)
        prior = prev["oxygenPpm"] + prev.get("oceanOxygen", {}).get("totalMmol", 0)
        assert oxygen - prior == (
            net_photo - geo["ironSinkMmol"] - geo["hydrogenSinkMmol"]), ("Free O2", tick)
        assert row["co2Mmol"] - prev["co2Mmol"] == (
            geo["addedCO2Mmol"] + geo["returnedCO2Mmol"] - geo["weatheredCO2Mmol"]
            - net_photo - reactions), ("CO2", tick)
