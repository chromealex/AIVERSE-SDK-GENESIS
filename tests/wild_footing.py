"""Measure planted joints or rigid sole probes in a tracked Metal capture."""
from argparse import ArgumentParser
from itertools import groupby
from math import degrees, hypot, isfinite
from pathlib import Path


def frames(path, channel):
    records = []
    for line in Path(path).read_text().splitlines():
        if line.startswith("wild-track "):
            records.append((line.split()[1:], []))
        elif line.startswith(channel):
            records[-1][1].append(tuple(map(float, line.split()[1:])))
    unique = []
    for track, feet in records:
        if unique and track == unique[-1][0]:
            assert feet == unique[-1][1], "repeated draw changed the pose"
        else:
            unique.append((track, feet))
    assert len(unique) >= 90 and len({t[0] for t, _ in unique}) == 1
    assert all(t[2:4] == ["0", "cpu"] for t, _ in unique)
    return unique


def measure(rows, prev):
    slip = [0., 0.]
    error = [0., 0.]
    contacts = pairs = 0
    for _, feet in rows:
        assert [f[0] for f in feet] == [0, 1, 2, 3]
        for foot, stance, weight, *coords in feet:
            assert weight == 1 and all(map(isfinite, coords))
            if not stance:
                prev.pop(foot, None)
                continue
            contacts += 1
            for i, index in enumerate((0, 3)):
                error[i] += abs(coords[index+2])
                if foot in prev:
                    slip[i] += hypot(coords[index]-prev[foot][index], coords[index+1]-prev[foot][index+1])
            pairs += int(foot in prev)
            prev[foot] = coords
    print(f"{rows[0][0][4]} {len(rows)} poses, {pairs} stance pairs, "
          f"slip {1000*slip[0]/max(1,pairs):.3f} -> {1000*slip[1]/max(1,pairs):.3f} mm/frame, "
          f"gap {1000*error[0]/max(1,contacts):.3f} -> {1000*error[1]/max(1,contacts):.3f} mm")
    return pairs, contacts, slip, error


def check_bank(log, baseline):
    active = frames(log, "wild-bank ")
    control = frames(baseline, "wild-bank ")
    assert [r[0] for r in active] == [r[0] for r in control]
    angles = []
    for (_, (sample,)), (_, (old,)) in zip(active, control):
        angle, curvature, speed = sample
        assert old == (0., curvature, speed)
        assert all(map(isfinite, sample)) and abs(angle) <= .230001
        angles.append(angle)
    peak = max(map(abs, angles))
    assert angles[0] == 0 and peak > .01
    print(f"peak bank {degrees(peak):.2f} degrees across {len(angles)} poses")


def check_route(log, baseline, turntrot):
    """Measure actual contact even when a short recovery step changes its timing."""
    active, control = (frames(p, "wild-sole ") for p in (log, baseline))
    banks = frames(log, "wild-bank ")
    assert banks == frames(baseline, "wild-bank "), "changed curvature, speed or roll"
    assert len(active) == len(control) == len(banks)
    pairs, slip = [0, 0], [0., 0.]
    last = [{}, {}]
    changed = 0
    signs = []
    link_signs = []
    peak_gap = [0., 0.]
    clips = [clip for clip, _ in groupby(track[4] for track, _ in active)]
    assert clips == (["Walk", "WalkToTrot", "Trot"] if turntrot else ["Walk"]), clips
    for (track, feet), (old_track, old), (heading, ((angle, curvature, speed),)) in zip(active, control, banks):
        assert track == old_track == heading
        assert isfinite(angle) and isfinite(curvature) and speed > 0
        turning = abs(curvature) > .01
        if turning:
            signs.append(1 if curvature > 0 else -1)
            if track[4] == "WalkToTrot":
                link_signs.append(signs[-1])
        assert len(feet) == len(old) == 4
        for i, (new, before) in enumerate(zip(feet, old)):
            assert new[0] == before[0] == i and new[2:6] == before[2:6]
            changed += int(before[1] and not new[1] and new[-1] > .01)
        for j, samples in enumerate((old, feet)):
            contacts = {}
            for foot, planted, weight, *coords in samples:
                assert weight == 1 and all(map(isfinite, coords))
                x, z, gap = coords[3:]
                if planted:
                    peak_gap[j] = max(peak_gap[j], abs(gap))
                if j or not turntrot:
                    assert gap > -.003
                if gap <= .001:
                    contacts[foot] = x, z
                    if turning and (not turntrot or track[4] == "WalkToTrot") and foot in last[j]:
                        px, pz = last[j][foot]
                        pairs[j] += 1
                        slip[j] += 1000*hypot(x-px, z-pz)
            if turntrot:
                if j:
                    assert contacts
            else:
                assert len(contacts) >= 2
            last[j] = contacts
    if turntrot:
        assert [s for s, _ in groupby(signs)] == [1, -1]
        assert len(link_signs) >= 6 and set(link_signs) == {1, -1}
        print(f"Turning link {len(link_signs)} poses, max planted error "
              f"{1000*peak_gap[0]:.3f} -> {1000*peak_gap[1]:.3f} mm")
        assert peak_gap[1] < .003
    else:
        assert [s for s, _ in groupby(signs)] == [1, -1, 1] and changed
    assert pairs[1] >= .6*pairs[0] > 0
    before, after = (s/n for s, n in zip(slip, pairs))
    label = "WalkToTrot" if turntrot else "Slalom"
    print(f"{label} in {len(active)} poses, {pairs[0]} -> {pairs[1]} stance pairs, "
          f"slip {before:.3f} -> {after:.3f} mm/frame")
    assert after < .1*before and after < .5


def check(log, baseline=None, alarm=False, sole=False, turn_control=False, bank=False, slalom=False, turntrot=False):
    if slalom or turntrot:
        assert baseline and not (alarm or sole or turn_control or bank or (slalom and turntrot))
        return check_route(log, baseline, turntrot)
    if bank:
        assert baseline and alarm and turn_control, 'use --bank with --alarm --turn-control'
        check_bank(log, baseline)
    if turn_control:
        assert baseline and alarm, 'use --turn-control with --alarm and the control log'
    channel = "wild-sole " if alarm or sole else "wild-foot "
    rows = frames(log, channel)
    if baseline:
        reference = frames(baseline, channel)
        assert [r[0] for r in reference] == [r[0] for r in rows], "different trajectory or clip"
        if turn_control:
            # Both runs plant feet. Keep the same stance pairs and compare
            # submitted soles, with the selected turning adjustments toggled.
            planted = set()
            shifts = []
            for (_, feet), (_, control) in zip(rows, reference):
                assert len(feet) == len(control) == 4
                for i, (new, old) in enumerate(zip(feet, control)):
                    assert old[:6] == new[:6], "different clip samples or contacts"
                    if new[1]:
                        if i not in planted:
                            shifts.append(hypot(new[6]-old[6], new[7]-old[7]))
                        planted.add(i)
                    else:
                        planted.discard(i)
                    feet[i] = new[:3] + old[6:] + new[6:]
            changed = [d for d in shifts if d > .001]
            assert changed, "no landing moved by more than 1 mm"
            print(f"{len(changed)} of {len(shifts)} contacts shifted, max {1000*max(changed):.1f} mm")
        else:
            assert not any(feet for _, feet in reference)
    prev = {}
    sequence = []
    for clip, group in groupby(rows, lambda row: row[0][4]):
        sequence.append(clip)
        pairs, contacts, slip, error = measure(list(group), prev)
        # At 30 Hz a sprint may leave fewer than two feet on the ground.
        assert pairs >= (6 if alarm else 2*len(rows))
        assert error[1]/contacts < .005
        if turn_control:
            assert (slip[1]-slip[0])/pairs < .0001
        else:
            assert slip[1] < .25*slip[0]
    if alarm:
        assert sequence == ["Walk", "WalkToTrot", "Trot", "TrotToGallop", "Gallop"], sequence
    else:
        assert sequence == ["Walk"]


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("log")
    parser.add_argument("baseline", nargs="?")
    parser.add_argument("--turntrot", action="store_true", help="compare a turning walk-to-trot link with its control")
    parser.add_argument("--slalom", action="store_true", help="compare two mirrored walking turns with recovery enabled and disabled")
    parser.add_argument("--alarm", action="store_true", help="check the grazer escape and sole probes")
    parser.add_argument("--turn-control", action="store_true", help="compare two planted runs, adaptive first")
    parser.add_argument("--bank", action="store_true", help="compare against a run with banking disabled")
    parser.add_argument("--sole", action="store_true", help="measure sole probes during a calm walk")
    check(**vars(parser.parse_args()))
