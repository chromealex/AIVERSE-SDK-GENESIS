"""Fetch the LRO selenographic ground point and range from JPL Horizons."""
import csv
import json
import sys
from datetime import datetime, timedelta, timezone
from urllib.parse import urlencode
from urllib.request import urlopen


def fetch(day):
    start = day - timedelta(hours=1)
    stop = day + timedelta(days=3)
    params = dict(COMMAND="301", CENTER="500@-85", EPHEM_TYPE="OBSERVER",
                  START_TIME=start.strftime("%Y-%m-%d %H:%M"),
                  STOP_TIME=stop.strftime("%Y-%m-%d %H:%M"),
                  STEP_SIZE="1 m", QUANTITIES="14,20", RANGE_UNITS="KM", CSV_FORMAT="YES")
    url = "https://ssd.jpl.nasa.gov/api/horizons.api?format=json&"
    with urlopen(url + urlencode({k: f"'{v}'" for k, v in params.items()}), timeout=80) as r:
        result = json.load(r)["result"]
    header, data = result.split("$$SOE")
    if "East-longitude positive" not in header or "-85" not in header or "ObsSub-LON" not in header:
        raise ValueError("Unexpected observer or coordinates")
    samples = []
    for row in csv.reader(data.split("$$EOE")[0].strip().splitlines()):
        t = start + timedelta(minutes=len(samples))
        lon, lat, radius = map(float, row[3:6])
        if (row[0].strip() != t.strftime("%Y-%b-%d %H:%M") or not
                (-360 <= lon <= 360 and -90 <= lat <= 90 and 1737.4 < radius < 2300)):
            raise ValueError("Invalid LRO sample")
        samples.append([lon, lat, round(radius, 4)])
    if len(samples) != 4381:
        raise ValueError("Incomplete ephemeris")
    return dict(start=int(start.timestamp()), lro=samples)


if __name__ == "__main__":
    day = datetime.now(timezone.utc).replace(hour=0, minute=0, second=0, microsecond=0)
    json.dump(fetch(day), sys.stdout, separators=(",", ":"))
