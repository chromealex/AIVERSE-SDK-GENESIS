set -eu
d=research/ms10q-r4-c25
root="${BUILD_ROOT:?}/probe"
for e in b8dfa9c59e340b9f83cf07418d48de37f3808f03:__init__ e07733912c66c909793f4c527ddfd26bccb855a4:union a322e6a4ddc0ad82aa1aeca150656a06fa22b7c8:extract; do
 f=${e#*:}.py
 git show "${e%:*}:morphospace/r4/$f" > "$root/morphospace/r4/$f"
done
cp "$d/integration.py" "$root/"
git show 6c0457ca780a09e3365e726ee78cb617ee7deb6c:morphospace/r4/refine.py > "$root/morphospace/r4/refine.py"
git show 560a38d228cf65481e418e44923d958e4eee1633:morphospace/r4/refine.py > "$root/new.py"
cd "$root"
PYTHONPATH=. python3.11 -B integration.py > integration.json
cat integration.json
cp new.py morphospace/r4/refine.py
PYTHONPATH=. python3.11 -B integration.py > revised.json
cat revised.json
