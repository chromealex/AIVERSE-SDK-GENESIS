#!/usr/bin/env bash
# Builds GENESIS.app for macOS with all its data and packs it into a disk image. On a Mac with the command line tools of Xcode and Python 3:
#   tools/desktop/build.sh WORK
# WORK: an empty folder on a disk with 8 GB free that knows links and rights (APFS). A second run takes what is there.
# The heights of the Earth (a gigabyte) are downloaded once into WORK/heights.
set -euo pipefail
work=$(mkdir -p "${1:?Where to build}" && cd "$1" && pwd); here=$(cd "$(dirname "$0")" && pwd); from=https://github.com/chromealex/AIVERSE-SDK-GENESIS.git
export TMPDIR="$work/tmp" PIP_CACHE_DIR="$work/tmp/pip" CLANG_MODULE_CACHE_PATH="$work/tmp/modules"; mkdir -p "$TMPDIR"
for b in gh-pages cities; do
  [ -d "$work/$b/.git" ] || git clone -q -c core.autocrlf=false --depth 1 --single-branch -b "$b" "$from" "$work/$b"
  git -C "$work/$b" fetch -q --depth 1 origin "$b" && git -C "$work/$b" reset -q --hard FETCH_HEAD
done
[ -x "$work/py/bin/python3" ] || { python3 -m venv "$work/py"; "$work/py/bin/pip" -q install numpy pillow; }
"$work/py/bin/python3" "$here/relief.py" "$work/heights" "$work/relief" --whole "${WHOLE:-6}" --site "$work/gh-pages" --shelf "$work/cities"
app="$work/GENESIS.app"; rm -rf "$app"; mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
"$work/py/bin/python3" "$here/bundle.py" --site "$work/gh-pages" --shelf "$work/cities" --relief "$work/relief" --out "$app/Contents/Resources/site"
cp "$here/GENESIS.icns" "$app/Contents/Resources/"
for cpu in arm64 x86_64; do swiftc -O -target "$cpu-apple-macos14.0" -module-cache-path "$work/tmp/modules" "$here/GENESIS.swift" -o "$work/tmp/GENESIS-$cpu"; done
lipo -create "$work/tmp/GENESIS-arm64" "$work/tmp/GENESIS-x86_64" -output "$app/Contents/MacOS/GENESIS"
stamp=$(git -C "$work/gh-pages" log -1 --format=%cd --date=format:%Y.%m.%d)
cat > "$app/Contents/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
<key>CFBundleName</key><string>GENESIS</string><key>CFBundleDisplayName</key><string>GENESIS</string><key>CFBundleExecutable</key><string>GENESIS</string>
<key>CFBundleIdentifier</key><string>io.github.chromealex.genesis</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleIconFile</key><string>GENESIS</string>
<key>CFBundleShortVersionString</key><string>$stamp</string><key>CFBundleVersion</key><string>$stamp</string><key>LSMinimumSystemVersion</key><string>14.0</string>
<key>CFBundleDevelopmentRegion</key><string>ru</string><key>CFBundleLocalizations</key><array><string>ru</string><string>en</string><string>es</string><string>pt</string><string>fr</string><string>de</string><string>zh</string><string>ja</string></array><key>NSHighResolutionCapable</key><true/><key>LSApplicationCategoryType</key><string>public.app-category.education</string>
<key>NSAppTransportSecurity</key><dict><key>NSAllowsLocalNetworking</key><true/></dict>
<key>NSHumanReadableCopyright</key><string>GENESIS, powered by AIVERSE. Продавать нельзя: PolyForm Noncommercial 1.0.0, CC BY-NC 4.0</string>
</dict></plist>
P
xattr -cr "$app"; codesign --force --sign "${SIGN:--}" "$app"; codesign --verify --strict "$app"      # SIGN: a Developer ID, when there is one
rm -rf "$work/image" "$work/GENESIS.dmg"; mkdir "$work/image"; mv "$app" "$work/image/"; ln -s /Applications "$work/image/Applications"
hdiutil create -quiet -volname GENESIS -srcfolder "$work/image" -fs APFS -format ULFO "$work/GENESIS.dmg"; mv "$work/image/GENESIS.app" "$app"; rm -rf "$work/image"
du -sh "$app" "$work/GENESIS.dmg"; shasum -a 256 "$work/GENESIS.dmg"
