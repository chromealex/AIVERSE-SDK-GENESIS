"""Reproduce the finite timed graph experiment and the separate SDK bounds."""
import argparse
import csv
from dataclasses import replace
from fractions import Fraction as Q
import io
from pathlib import Path
import sys
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[2] / "src"))
from population.transport import Link, Parcel, Patch, execute, plan


def controls():
    times = frozenset(range(9))
    slots = frozenset(range(8))
    # A and M unavailable during the disturbance. X is disconnected.
    patches = {s: Patch(2, times if s in "RX" else times-{3, 4, 5}, 1) for s in "AMRX"}
    links = [Link(a, b, d, slots) for a, b, d in
             (("A", "M", 1), ("M", "R", 2), ("R", "M", 2), ("M", "A", 1))]
    cargo = Parcel(2, 1, 1, 1, Q(1, 2))
    yield "reference", patches, links, cargo, 18
    yield "underfunded", patches, links, cargo, 17
    yield "no_portable", patches, links, cargo, 0
    yield "disconnected", patches, links[:1]+links[2:], cargo, 18
    yield "outward_block", patches, [links[0], replace(links[1], open_slots=slots-{2}),
                                     *links[2:]], cargo, 18
    yield "return_block", patches, [*links[:2], replace(links[2], open_slots=slots-{6}),
                                    links[-1]], cargo, 18
    yield "far", patches, [links[0], replace(links[1], length_m=3), *links[2:]], cargo, 50
    yield "slow", patches, links, replace(cargo, speed_m_s=Q(3, 4)), 50
    yield "double_cost", patches, links, replace(cargo, travel_J_mmol_m=2), 18
    small = dict(patches, R=replace(patches["R"], area_m2=1), X=replace(patches["X"], area_m2=3))
    yield "small_refuge", small, links, cargo, 18
    yield "small_parcel", small, links, replace(cargo, carbon_mmol=1), 18
    remote = dict(patches, R=replace(patches["R"], supply_W=0),
                  X=replace(patches["X"], supply_W=2))
    yield "remote_resource", remote, links, cargo, 18
    yield "remote_plus_reserve", remote, links, cargo, 20
    yield "dry_refuge", dict(patches, R=replace(patches["R"], wet=times-{4})), links, cargo, 18
    yield "no_recovery", dict(patches, A=replace(patches["A"], wet=times-{3,4,5,6,7,8})), links, cargo, 18


def experiment():
    summary, trace = [], []
    for case, patches, links, cargo, budget in controls():
        outbound = plan(patches, links, cargo, {0: "A", 3: "R"})
        path = plan(patches, links, cargo, {0: "A", 3: "R", 4: "R", 5: "R", 8: "A"})
        feasible = path is not None and path.required_J <= budget
        summary.append(dict(case=case, cargo_mmol=cargo.carbon_mmol, area_R_m2=patches["R"].area_m2,
                            area_total_m2=sum(p.area_m2 for p in patches.values()),
                            power_R_W=patches["R"].supply_W,
                            power_total_W=sum(p.supply_W for p in patches.values()),
                            speed_m_s=cargo.speed_m_s, cost_J_mmol_m=cargo.travel_J_mmol_m,
                            reserve_J=budget, outward_min_J=outbound.required_J if outbound else None,
                            outward_paid=int(outbound is not None and outbound.required_J <= budget),
                            return_min_J=path.required_J if path else None, round_trip_paid=int(feasible)))
        if feasible:
            for row in execute(path, cargo, budget, patches):
                stock = row.pop("stock_mmol")
                trace.append(dict(case=case, **row, **{s+"_mmol": n for s, n in stock.items()}))
    return summary, trace


def observations():
    with (HERE.parents[1] / "population-resolution/environment.csv").open(newline="") as src:
        data = list(csv.DictReader(src))
    for scenario in ("base", "iceOff", "exchangeOff"):
        rows = [{k: int(v) for k, v in r.items() if k != "scenario"}
                for r in data if r["scenario"] == scenario]
        if [r["tick"] for r in rows] != list(range(513)):
            raise ValueError("Missing or repeated frames")
        first = next(r["tick"] for r in rows if r["introduced"])
        dry = next(r["tick"] for r in rows[first:] if not r["water"])
        gap = next(r["tick"] for r in rows[first:] if not r["wet_ocean"])
        loss = next(r["tick"] for r in rows[first:] if not r["observed"])
        back = next(r["tick"] for r in rows[dry:] if r["water"])
        if any(r["supplied_paths"] > r["wet_paths"] or r["wet_paths"] > r["wet_ocean"]
               for r in rows[first:]):
            raise ValueError("Inconsistent route bound")
        if any(r["wet_paths"] or r["supplied_paths"] for r in rows[gap:]):
            raise ValueError("Reopened a disconnected continuous-water path")
        yield dict(scenario=scenario, entry=first, source_area_cells=rows[first]["area"],
                   water_neighbours=rows[first]["neighbours"], living_entry_mmol=rows[first]["living_C"],
                   work_after_copy_J=rows[first]["work_J"]-rows[first]["copy_J"],
                   dry=dry, supplied_paths_at_dry=rows[dry]["supplied_paths"],
                   all_ocean_dry=gap, first_zero=loss, supplied_paths_at_zero=rows[loss]["supplied_paths"],
                   local_rewet=back, living_rewet_mmol=rows[back]["living_C"],
                   work_rewet_J=rows[back]["work_J"], water_neighbours_rewet=rows[back]["neighbours"])


class TestTransport(unittest.TestCase):
    def test_controls(self):
        rows, trace = experiment()
        self.assertEqual([x["case"] for x in rows if x["round_trip_paid"]],
                         ["reference", "small_parcel", "remote_plus_reserve"])
        self.assertEqual({x["area_total_m2"] for x in rows}, {8})
        self.assertEqual({x["power_total_W"] for x in rows}, {4})
        self.assertEqual(rows[0]["outward_min_J"], 9)
        self.assertEqual(rows[0]["return_min_J"], 18)
        self.assertEqual(len(trace), 24)
        self.assertEqual([x["transit_mmol"] for x in trace[:8]], [0,2,0,0,0,2,0,0])
        self.assertEqual(sum(r["motion_J"] for r in trace[:8]), 12)
        self.assertEqual(sum(r["upkeep_J"] for r in trace[:8]), 8)
        self.assertEqual(trace[7]["reserve_J"], 0)

    def test_no_borrowing(self):
        _, patches, links, cargo, _ = next(controls())
        route = plan(patches, links, cargo, {0:"A", 3:"R"})
        with self.assertRaises(ValueError):
            execute(route, cargo, 8, patches)
        with self.assertRaises(ValueError):
            plan(patches, links, replace(cargo, speed_m_s=0), {0:"A"})

    def test_cost_corruption(self):
        _, patches, links, cargo, _ = next(controls())
        route = plan(patches, links, cargo, {0:"A", 3:"R"})
        wrong = replace(route.legs[0], motion_J=0)
        damaged = replace(route, legs=(wrong, *route.legs[1:]), required_J=7)
        with self.assertRaises(ValueError):
            execute(damaged, cargo, 7, patches)

    def test_cheaper_alternative(self):
        _, patches, links, cargo, _ = next(controls())
        links.append(Link("A", "R", 2, frozenset(range(3))))
        for order in [links, links[::-1]]:
            route = plan(patches, order, cargo, {0:"A", 3:"R"})
            self.assertEqual(route.required_J, 6)

    def test_waypoint_not_skipped(self):
        _, p, links, cargo, _ = next(controls())
        links = [Link("A", "R", 3, frozenset(range(3)))]
        self.assertIsNone(plan(p, links, cargo, {0:"A", 1:"M", 3:"R"}))

    def test_sdk_bounds(self):
        rows = list(observations())
        self.assertEqual([r["all_ocean_dry"] for r in rows], [55,106,60])
        self.assertEqual([r["supplied_paths_at_zero"] for r in rows], [0,0,5])


def verify(name, rows, write):
    doc = io.StringIO()
    writer = csv.DictWriter(doc, fieldnames=rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    file = HERE / (name+".csv")
    if write:
        file.write_bytes(doc.getvalue().encode())
    if file.read_bytes() != doc.getvalue().encode():
        raise ValueError("Different output in "+name)
    print(name, len(rows))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(TestTransport)
    if not unittest.TextTestRunner().run(suite).wasSuccessful():
        raise SystemExit(1)
    summary, trace = experiment()
    verify("bounds", list(observations()), args.write)
    verify("routes", summary, args.write)
    verify("ledger", trace, args.write)
