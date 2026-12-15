#!/usr/bin/env bash
# Build genesis_wild as an Android APK (arm64-v8a, Release) without Gradle: CMake + NDK for libmain.so,
# javac + d8 for the engine's NativeActivity subclass, aapt2 for the manifest, apksigner with the
# debug key. Settings come from a file on the phone (examples/scene/AndroidEnv.h, tools/android/wild_run.sh).
#
#   AIVERSE_ROOT=<pinned engine> tools/android/wild_apk.sh <build dir>      -> <build dir>/genesis_wild.apk
#
# Env: ANDROID_HOME (default ~/Library/Android/sdk), ANDROID_NDK_HOME (newest ndk/ there), BUILD_TOOLS
# (newest build-tools/), JAVA_HOME (a JDK 11+; Android Studio's bundled one on macOS), APP_ID
# (com.aiverse.genesis.wild), JOBS.
set -euo pipefail
out="${1:?build dir}"; mkdir -p "$out"; out="$(cd "$out" && pwd)"
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
genesis="$(cd "$here/../.." && pwd)"
: "${AIVERSE_ROOT:?set AIVERSE_ROOT to the pinned AIVERSE checkout}"
sdk="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}}"
ndk="${ANDROID_NDK_HOME:-$(ls -d "$sdk"/ndk/* | sort -V | tail -1)}"
bt="$sdk/build-tools/${BUILD_TOOLS:-$(ls "$sdk/build-tools" | sort -V | tail -1)}"
jar="$sdk/platforms/$(ls "$sdk/platforms" | sort -V | tail -1)/android.jar"
if [[ -z "${JAVA_HOME:-}" && -d "/Applications/Android Studio.app/Contents/jbr/Contents/Home" ]]; then
  export JAVA_HOME="/Applications/Android Studio.app/Contents/jbr/Contents/Home"
fi
javac="${JAVA_HOME:+$JAVA_HOME/bin/}javac"
app="${APP_ID:-com.aiverse.genesis.wild}"
cmake_bin="$(ls -d "$sdk"/cmake/*/bin 2>/dev/null | sort -V | tail -1)"
gen=(); [[ -x "$cmake_bin/ninja" ]] && gen=(-G Ninja "-DCMAKE_MAKE_PROGRAM=$cmake_bin/ninja")

# 1. libmain.so
cmake -S "$genesis/examples/scene" -B "$out/native" ${gen[@]+"${gen[@]}"} \
  -DCMAKE_TOOLCHAIN_FILE="$ndk/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a \
  -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release -DAIVERSE_ROOT="$AIVERSE_ROOT"
cmake --build "$out/native" --target genesis_wild -j "${JOBS:-8}"
so="$out/native/libmain.so"

# 2. Java: the engine's activity (IME, safe area, haptics) and plugin base class
tpl="$AIVERSE_ROOT/platform/android/template/app/src/main"
rm -rf "$out/java" && mkdir -p "$out/java/classes" "$out/java/dex"
"$javac" --release 11 -nowarn -classpath "$jar" -d "$out/java/classes" "$tpl"/java/com/aiverse/platform/*.java
"$bt/d8" --release --min-api 26 --lib "$jar" --output "$out/java/dex" $(find "$out/java/classes" -name '*.class')

# 3. Manifest from the engine template (no plugins, no AR, no launcher icon), landscape; its comments go
#    (one holds "--", which aapt2 rejects)
sed -e "s/\r$//; s|@APP_NAME@|GENESIS wild|; s|@ORIENTATION@|sensorLandscape|; s/@[A-Z_]*@//g; /android:icon=/d; /^ *<!--.*--> *$/d" \
    -e "s|<manifest |<manifest package=\"$app\" |" "$tpl/AndroidManifest.xml" > "$out/AndroidManifest.xml"
"$bt/aapt2" link -o "$out/unsigned.apk" --manifest "$out/AndroidManifest.xml" -I "$jar" \
  --min-sdk-version 26 --target-sdk-version 35 --version-code 1 --version-name 1.0

# 4. dex + native library, align, sign with the debug key
rm -rf "$out/pkg" && mkdir -p "$out/pkg/lib/arm64-v8a"
cp "$out/java/dex/classes.dex" "$out/pkg/"
"$ndk"/toolchains/llvm/prebuilt/*/bin/llvm-strip -o "$out/pkg/lib/arm64-v8a/libmain.so" "$so"
(cd "$out/pkg" && zip -q -r "$out/unsigned.apk" classes.dex lib)
"$bt/zipalign" -f -p 4 "$out/unsigned.apk" "$out/aligned.apk"
ks="${DEBUG_KEYSTORE:-$HOME/.android/debug.keystore}"
if [[ ! -f "$ks" ]]; then
  mkdir -p "$(dirname "$ks")"
  "${JAVA_HOME:+$JAVA_HOME/bin/}keytool" -genkeypair -keystore "$ks" -storepass android -keypass android -alias androiddebugkey \
    -dname "CN=Android Debug,O=Android,C=US" -keyalg RSA -validity 10000 >/dev/null
fi
"$bt/apksigner" sign --ks "$ks" --ks-pass pass:android --key-pass pass:android --out "$out/genesis_wild.apk" "$out/aligned.apk"
rm -f "$out/unsigned.apk" "$out/aligned.apk"
echo "$out/genesis_wild.apk ($app)"
