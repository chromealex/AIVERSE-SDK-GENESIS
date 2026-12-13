"""One-way, local demographic replays. No write-back into GENESIS or Ecology."""
import argparse
import csv
import io
from pathlib import Path
from typing import NamedTuple

HERE = Path(__file__).resolve().parent
SCENARIOS = ("base", "iceOff", "exchangeOff")
SCALES = (1, 10, 100, 1000)
ORDERS = ("joint", "growth_first", "death_first")
STEPS = (1, 2, 4, 8, 16, 32, 64)


def logistic(n, capacity, growth):
    """Signed milli-units per parent tick, preserving Ecology truncation toward zero."""
    if not capacity:
        return -n * growth
    ratio = min(1000, abs(capacity - n) * 1000 // capacity)
    magnitude = n * growth * ratio // 1000
    return magnitude if n <= capacity else -magnitude


class Balance(NamedTuple):
    count: int
    carry: int
    growth_num: int
    loss_num: int
    zero_substep: int
    zero_stage: str


def advance(n, carry, capacity, growth, mortality, order, steps):
    """One parent tick. Carry and both integrated fluxes have denominator 1000*steps."""
    denominator = 1000 * steps
    if (steps < 1 or order not in ORDERS or not 0 <= carry < denominator
            or min(n, capacity, growth, mortality) < 0):
        raise ValueError("Invalid local demographic input")
    start = n * denominator + carry
    g_sum = d_sum = zero = 0
    stage_zero = ""
    stages = {"joint": ("both",), "growth_first": ("growth", "death"),
              "death_first": ("death", "growth")}[order]
    for j in range(1, steps+1):
        if not n:
            break
        for stage in stages:
            g = logistic(n, capacity, growth) if stage != "death" else 0
            d = n * mortality if stage != "growth" else 0
            g_sum += g
            d_sum += d
            n, carry = divmod(n * denominator + carry + g - d, denominator)
            if not 0 <= n <= 10**9:
                raise ValueError("Replay would require an Ecology count clamp")
            if n == 0:
                zero, stage_zero = j, stage
                break
    if start + g_sum - d_sum != n * denominator + carry:
        raise ArithmeticError("Local budget mismatch")
    return Balance(n, carry, g_sum, d_sum, zero, stage_zero)


def inputs(path):
    groups = {name: {} for name in SCENARIOS}
    with path.open(newline="") as src:
        for row in csv.DictReader(src):
            if int(row["scale"]) != 1:
                continue
            group = groups[row["scenario"]]
            tick = int(row["tick"])
            if tick in group:
                raise ValueError("Duplicate opening conditions")
            group[tick] = {k: int(row[k]) for k in (
                "founders", "capacity", "growth", "mortality", "closing", "carry_out")}
    for name, group in groups.items():
        if sorted(group) != list(range(513)) or group[0]["closing"]:
            raise ValueError(f"{name}: expected initial zero and 512 intervals")
        if sum(row["founders"] > 0 for row in group.values()) != 1 or group[0]["founders"]:
            raise ValueError("Expected exactly one founding event after initialization")
    return groups


def trajectory(rows, scale, order, steps):
    n = carry = 0
    result = []
    for tick in range(1, 513):
        r = rows[tick]
        if r["founders"]:
            if n or carry:
                raise ValueError("Founding a nonempty population")
            n = scale * r["founders"]
        b = advance(n, carry, r["capacity"] * scale, r["growth"],
                    r["mortality"], order, steps)
        if scale == steps == 1 and order == "joint":
            if b.count != r["closing"] or b.carry != r["carry_out"]:
                raise ValueError(f"Single-step local replay differs at {tick}")
        n, carry = b.count, b.carry
        result.append(b)
    return result


def compare(groups):
    for name, rows in groups.items():
        birth = next(t for t in sorted(rows) if rows[t]["founders"])
        for scale in SCALES:
            runs = {(order, steps): trajectory(rows, scale, order, steps)
                    for order in ORDERS for steps in STEPS}
            reference = runs["joint", 1]
            for (order, steps), series in runs.items():
                denominator = 1000 * steps
                closing = series[-1]
                founded = scale * rows[birth]["founders"]
                g = sum(b.growth_num for b in series)
                d = sum(b.loss_num for b in series)
                if denominator * (closing.count - founded) + closing.carry != g - d:
                    raise ArithmeticError("Trajectory budget mismatch")
                empty = next((t for t, b in enumerate(series, 1) if b.zero_substep), None)
                event = series[empty-1] if empty else None
                delta = [abs(b.count - base.count) for b, base in zip(series, reference)]
                finer = runs[order, STEPS[-1]]
                error = max(abs(b.count - other.count) for b, other in zip(series, finer))
                yield dict(scenario=name, scale=scale, order=order, substeps=steps,
                           founder_tick=birth, founders=founded, after_entry=series[birth-1].count,
                           first_zero=empty, substep_zero=event.zero_substep if event else None,
                           stage_zero=event.zero_stage if event else None,
                           active_ticks=sum(b.count > 0 for b in series),
                           final=closing.count, sum_count_ticks=sum(b.count for b in series),
                           first_count_difference=next((t for t, x in enumerate(delta, 1) if x), None),
                           max_abs_vs_joint1=max(delta)/scale, max_abs_vs_same64=error/scale,
                           growth_num=g, loss_num=d, final_carry_num=closing.carry,
                           denominator=denominator)


def refinement(rows):
    if rows[135]["capacity"] != 0 or rows[136]["capacity"] <= 0:
        raise ValueError("Expected return of positive capacity at tick 136")
    for scale in (100, 1000):
        for order in ORDERS:
            for steps in (16, 32, 64, 128, 256, 512):
                series = trajectory(rows, scale, order, steps)
                empty = next((t for t, b in enumerate(series, 1) if b.zero_substep), None)
                yield dict(scenario="iceOff", scale=scale, order=order, substeps=steps,
                           count135=series[134].count, carry135_num=series[134].carry,
                           denominator=1000*steps, capacity136=rows[136]["capacity"]*scale,
                           count136=series[135].count, first_zero=empty, final=series[-1].count)


def verify(dest, rows, write):
    rows = list(rows)
    output = io.StringIO()
    writer = csv.DictWriter(output, fieldnames=rows[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(rows)
    data = output.getvalue().encode()
    if write:
        dest.write_bytes(data)
    if data != dest.read_bytes():
        raise ValueError(f"{dest.name} differs from replay")
    print(f"{dest.name}: {len(rows)} demographic replays, {len(rows)*512} checked intervals")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ledger", type=Path, default=HERE.parent / "ledger.csv")
    parser.add_argument("--write", action="store_true")
    args = parser.parse_args()
    groups = inputs(args.ledger)
    verify(HERE / "timing.csv", compare(groups), args.write)
    verify(HERE / "refinement.csv", refinement(groups["iceOff"]), args.write)


if __name__ == "__main__":
    main()
