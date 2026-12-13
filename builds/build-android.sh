#!/usr/bin/env bash
# Build Android: APK instalável (assinado com chave debug) sem Gradle/Android Studio.
# Baixa oficialmente: Temurin JDK 21 (Adoptium) + build-tools/platform (dl.google.com).
# App: WebView com o jogo HTML5 em builds/android/assets/game.html.
set -euo pipefail
cd "$(dirname "$0")/.."
TOOLS="${YD_TOOLS:-$PWD/builds/.tools}"
mkdir -p "$TOOLS" dist
export JAVA_HOME="$TOOLS/jdk"
export PATH="$JAVA_HOME/bin:$PATH"
BT="$TOOLS/android-build-tools"
PLATFORM="$TOOLS/android-platform"

if [ ! -x "$JAVA_HOME/bin/javac" ]; then
  echo "Baixando Temurin JDK 21..."
  curl -fsSL "https://api.adoptium.net/v3/binary/latest/21/ga/linux/x64/jdk/hotspot/normal/eclipse" \
    -o "$TOOLS/jdk.tar.gz"
  mkdir -p "$JAVA_HOME"
  tar -xzf "$TOOLS/jdk.tar.gz" -C "$JAVA_HOME" --strip-components=1
fi
if [ ! -x "$BT/aapt2" ]; then
  echo "Baixando Android build-tools 36.1..."
  curl -fsSL https://dl.google.com/android/repository/build-tools_r36.1_linux.zip \
    -o "$TOOLS/build-tools.zip"
  mkdir -p "$BT"
  unzip -qo "$TOOLS/build-tools.zip" -d "$TOOLS/bt-extract"
  cp -r "$TOOLS"/bt-extract/android-*/. "$BT"/
fi
if [ ! -f "$PLATFORM/android.jar" ]; then
  echo "Baixando plataforma Android 35..."
  curl -fsSL https://dl.google.com/android/repository/platform-35_r02.zip \
    -o "$TOOLS/platform.zip"
  mkdir -p "$PLATFORM"
  unzip -qo "$TOOLS/platform.zip" -d "$TOOLS/platform-extract"
  cp -r "$TOOLS"/platform-extract/android-*/. "$PLATFORM"/
fi

WORK="$TOOLS/apk-work"
rm -rf "$WORK"; mkdir -p "$WORK/classes" "$WORK/dex"

echo "Compilando Java..."
"$JAVA_HOME/bin/javac" -source 17 -target 17 -cp "$PLATFORM/android.jar" \
  -d "$WORK/classes" builds/android/src/com/yanderedemonia/game/MainActivity.java

echo "Convertendo para DEX (d8)..."
"$BT/d8" --lib "$PLATFORM/android.jar" --min-api 24 --output "$WORK/dex" \
  "$WORK/classes/com/yanderedemonia/game/MainActivity.class"

echo "Empacotando APK (aapt2)..."
"$BT/aapt2" link -o "$WORK/unsigned.apk" -I "$PLATFORM/android.jar" \
  --manifest builds/android/AndroidManifest.xml \
  -A builds/android/assets \
  --min-sdk-version 24 --target-sdk-version 35 \
  --version-code 3 --version-name "0.4.0"
(cd "$WORK/dex" && zip -q "$WORK/unsigned.apk" classes.dex)

echo "Alinhando e assinando (chave debug)..."
"$BT/zipalign" -f -p 4 "$WORK/unsigned.apk" "$WORK/aligned.apk"
if [ ! -f "$TOOLS/debug.keystore" ]; then
  "$JAVA_HOME/bin/keytool" -genkeypair -keystore "$TOOLS/debug.keystore" \
    -storepass android -keypass android -alias androiddebugkey \
    -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=Android Debug,O=YandereDemonia,C=BR" >/dev/null 2>&1
fi
"$BT/apksigner" sign --ks "$TOOLS/debug.keystore" --ks-pass pass:android \
  --key-pass pass:android --out dist/YandereDemonia.apk "$WORK/aligned.apk"

rm -f dist/YandereDemonia.apk.idsig
echo "Verificando assinatura..."
"$BT/apksigner" verify --verbose dist/YandereDemonia.apk | head -5
echo "Pronto: dist/YandereDemonia.apk"
ls -lh dist/YandereDemonia.apk
