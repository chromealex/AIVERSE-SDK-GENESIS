set -eu
d=research/ms10q-r41-c25
root="${BUILD_ROOT:?}/synthetic"
mkdir -p "$root"
cp -R "$BUILD_ROOT/control/." "$root/"
cp "$root/morphospace/r4/contacts.py" "$root/control_contacts.py"
git show 34d7d4ffd438eae62f904fa209878eb396064c9b:morphospace/r4/contacts.py > "$root/morphospace/r4/contacts.py"
git show faf202f1617e9cdbff60a20873ebebb574fce68f:morphospace/r4/union.py > "$root/morphospace/r4/union.py"
cp "$d"/*.py "$root/"
cd "$root"
export PYTHONPATH=.
python3.11 -B controls.py
python3.11 -B extra.py
python3.11 -B axis.py
