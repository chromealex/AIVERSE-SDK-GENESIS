"""Validate every published lunar guide entry against its source date."""
import json
from pathlib import Path
from datetime import date

from web_cards import card, EXTRA, OUTCOMES

root = Path(__file__).resolve().parents[3] / "docs/lunar"
objects = json.loads((root / "sites.json").read_text())["objects"]
objects += json.loads((root / "extra-sites.json").read_text())
cards = {obj["id"]: card(obj) for obj in objects}
assert len(cards) == len(objects) == 110
assert OUTCOMES.keys() <= cards.keys()
for obj in objects:
    key = obj["id"]
    country, event, stamp, description, status, state = cards[key]
    day = date.fromisoformat(EXTRA.get(key, obj.get("date")))
    month = "janfebmaraprmayjunjulaugsepoctnovdec"[(day.month-1)*3:day.month*3]
    assert stamp == f"{day.year} {month} {day.day:02d}", key
    assert all(field.strip() for field in cards[key]), key
assert cards["Lunokhod1"][2] == "1970 nov 17"
assert cards["ChangE4"][2] == "2019 jan 03"
assert "active" in cards["ChangE4"][4]
assert "unconfirmed" in cards["Yutu2"][4]
assert "unknown" in cards["Surveyor4"][4]
assert "short circuit" in cards["Ranger6"][4]
assert "Passive" in cards["A11_LRRR"][4]
assert cards["Lunokhod1"][5] == "inactive"
assert cards["ChangE4"][5] == "operating"
assert cards["Yutu2"][5] == "unknown"
assert cards["Rashid"][5] == "failed"
print(len(cards), "lunar cards passed")
