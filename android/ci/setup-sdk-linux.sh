#!/usr/bin/env bash
# GitHub Linux test runner. Official Google command-line tools, verified before use.
set -euo pipefail
: "${RUNNER_TEMP:?Runner temporaire requis}"
: "${GITHUB_ENV:?Environnement GitHub Actions requis}"
: "${GITHUB_PATH:?Chemin GitHub Actions requis}"
# Android Developers, command line tools only, Linux (22.0 / 15859902).
sdk="$RUNNER_TEMP/ecu-android-sdk"
version=15859902
checksum=4e4c464f145a7512b57d088ac6c278c03c9eea610886b35a5e0804e74eedf583
archive="$RUNNER_TEMP/commandlinetools-linux-${version}_latest.zip"
staging="$(mktemp -d "$RUNNER_TEMP/ecu-sdk-tools-XXXXXX")"
trap 'rm -rf "$staging" "$archive"' EXIT
mkdir -p "$sdk/cmdline-tools"
if [[ ! -x "$sdk/cmdline-tools/latest/bin/sdkmanager" ]]; then
  curl --fail --location --retry 3 --connect-timeout 20 \
    "https://dl.google.com/android/repository/commandlinetools-linux-${version}_latest.zip" \
    --output "$archive"
  printf '%s  %s\n' "$checksum" "$archive" | sha256sum --check -
  unzip -q "$archive" -d "$staging"
  test -x "$staging/cmdline-tools/bin/sdkmanager"
  mv "$staging/cmdline-tools" "$sdk/cmdline-tools/latest"
fi
manager="$sdk/cmdline-tools/latest/bin/sdkmanager"
export ANDROID_HOME="$sdk" ANDROID_SDK_ROOT="$sdk"
"$manager" --sdk_root="$sdk" --version
# Accept the SDK package licenses for this isolated build runner. Ignore only
# SIGPIPE from yes when sdkmanager closes stdin; preserve sdkmanager failure.
set +o pipefail
yes | "$manager" --sdk_root="$sdk" --licenses
yes | "$manager" --sdk_root="$sdk" "platforms;android-35" "build-tools;35.0.0"
set -o pipefail
test -s "$sdk/platforms/android-35/android.jar"
test -x "$sdk/build-tools/35.0.0/aapt2"
test -x "$sdk/build-tools/35.0.0/apksigner"
printf 'ANDROID_HOME=%s\nANDROID_SDK_ROOT=%s\n' "$sdk" "$sdk" >> "$GITHUB_ENV"
printf '%s\n' "$sdk/cmdline-tools/latest/bin" "$sdk/build-tools/35.0.0" >> "$GITHUB_PATH"
echo "Android SDK 35 et Build Tools 35.0.0 prêts."
