set -eu
d=research/ms10q-r42-c25
root="${BUILD_ROOT:?}/synthetic"
mkdir -p "$root"
cp -R "$BUILD_ROOT/r41/." "$root/"
cp "$root/morphospace/r4/contacts.py" "$root/schedule41.py"
git show 5c26b99337bec28ab9bbeb1a44c3f8051b2883e5:morphospace/r4/contacts.py > "$root/morphospace/r4/contacts.py"
git show 7abcc3ba93534bb20768c7809ca859dbc6ba7fed:morphospace/r4/field.py > "$root/morphospace/r4/field.py"
git show c32e170928d0958d89f301014850a8e201a5ffe8:morphospace/r4/union.py > "$root/morphospace/r4/union.py"
cp "$d"/*.py "$root/"
cd "$root"
export PYTHONPATH=.
python3 -B controls.py
python3 -B check_stream.py
