from c15 import sample
from adapter import inspect, validate

args = sample("multiple")
r = validate(*args)
assert r["scheduled"]==len(r["planes"])==3
assert validate(*args)==r
for key in ("narrow","wide","coplanar"):
    result = inspect(*sample(key))
    assert not result["accepted"] and len(result["planes"])==3
    assert sum(not p["accepted"] for p in result["planes"])==1
for key in ("lost","broken","false"):
    result = inspect(*sample(key))
    assert "blocked" in result and not result["planes"] and not result["accepted"]
    try:
        validate(*sample(key))
    except ValueError:
        pass
    else:
        raise AssertionError("map corruption")
assert validate(*sample("single"))["scheduled"]==0
print("R4 adapter controls passed")
