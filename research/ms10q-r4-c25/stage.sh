set -eu
d=research/ms10q-r4-c25
root="${BUILD_ROOT:?}/probe"
mkdir -p "$root"
git archive 8558f9816f8e20aeef382d0cc75a3305467a0c5e morphospace | tar -xf - -C "$root"
mkdir -p "$root/morphospace/r4"
for entry in 1fce98fc28f9c8cb5ce74284a2ae5ebcdff40cd0:tree 6c0457ca780a09e3365e726ee78cb617ee7deb6c:refine c4d85e082c7330b2c6a12dafb2de27aa9dd0a215:field a72b9dc875d5506e3b87bf96513d5ea9323abfb3:union; do
    f=${entry#*:}.py
    git show "${entry%:*}:morphospace/r4/$f" > "$root/morphospace/r4/$f"
done
cp "$d/audit.py" "$root/"
cd "$root"
PYTHONPATH=. python3.11 -B audit.py > result.json
cat result.json
