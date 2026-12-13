#!/usr/bin/env bash
# Native Vulkan for Android: NativeActivity + libvulkan.so, arm64-v8a,
# compiled with the official Android NDK clang. No Java/Kotlin, no
# WebView, no ANGLE. Output: dist/ObsessiveHeart-Vulkan.apk
# (package com.obsessiveheart.vulkan, minSdk 26, debug-signed).
set -euo pipefail
cd "$(dirname "$0")/.."
TOOLS="${YD_TOOLS:-$PWD/builds/.tools}"
NDK="${ANDROID_NDK:-$TOOLS/android-ndk-r27c}"
BT="$TOOLS/android-build-tools"
PLATFORM="$TOOLS/android-platform"
VK_INCLUDE="${VK_INCLUDE:-$HOME/workspace/.vktools/Vulkan-Headers-main/include}"
WORK="$TOOLS/vulkan-apk-work"
export JAVA_HOME="$TOOLS/jdk"
export PATH="$JAVA_HOME/bin:$PATH"
mkdir -p "$WORK/lib/arm64-v8a" dist

if [ ! -d "$NDK" ]; then
  echo "Downloading Android NDK r27c (official, dl.google.com)..."
  curl -fsSL -o "$TOOLS/ndk.zip" \
    https://dl.google.com/android/repository/android-ndk-r27c-linux.zip
  (cd "$TOOLS" && unzip -qo ndk.zip)
fi

bash builds/build-vulkan-common.sh

CLANGXX="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang++"
"$CLANGXX" -O2 -std=c++17 -fPIC -shared \
  -I"$VK_INCLUDE" \
  native/vulkan/vulkan_app.cpp \
  -static-libstdc++ -lvulkan -landroid -llog \
  -o "$WORK/lib/arm64-v8a/libobsessiveheart.so"

echo "Packaging APK (aapt2)..."
"$BT/aapt2" link -o "$WORK/unsigned.apk" -I "$PLATFORM/android.jar" \
  --manifest builds/android-vulkan/AndroidManifest.xml \
  --min-sdk-version 26 --target-sdk-version 35 \
  --version-code 1 --version-name "0.5.0"
(cd "$WORK" && zip -q unsigned.apk lib/arm64-v8a/libobsessiveheart.so)

echo "Aligning and signing (debug key)..."
"$BT/zipalign" -f -p 4 "$WORK/unsigned.apk" "$WORK/aligned.apk"
"$BT/apksigner" sign --ks "$TOOLS/debug.keystore" --ks-pass pass:android \
  --key-pass pass:android --out dist/ObsessiveHeart-Vulkan.apk "$WORK/aligned.apk"
rm -f dist/ObsessiveHeart-Vulkan.apk.idsig

echo "Verifying signature..."
"$BT/apksigner" verify --verbose dist/ObsessiveHeart-Vulkan.apk | head -5
echo "Done: dist/ObsessiveHeart-Vulkan.apk"
ls -lh dist/ObsessiveHeart-Vulkan.apk
