#!/usr/bin/env bash
# Manual-only test package. No deployment, no device access, no release signing.
set -euo pipefail
project="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$project"
if [[ $# != 2 ]]; then
  printf '%s\n' 'Usage: bash ci/build-apk.sh VERSION_CODE VERSION_NAME' 'Exemple futur : bash ci/build-apk.sh 101 0.1.0-test-101' >&2
  exit 2
fi
code="$1"
version="$2"
[[ "$code" =~ ^[1-9][0-9]{0,9}$ ]] && (( 10#$code <= 2100000000 )) || { echo 'Version code invalide' >&2; exit 2; }
[[ "$version" =~ ^[a-zA-Z0-9][a-zA-Z0-9._-]{0,63}$ ]] || { echo 'Version name invalide' >&2; exit 2; }
[[ -n "${JAVA_HOME:-}" && -x "$JAVA_HOME/bin/java" ]] || { echo 'Configurer JAVA_HOME vers JDK 17' >&2; exit 2; }
java_version="$("$JAVA_HOME/bin/java" -version 2>&1)"
[[ "$java_version" =~ version\ \"17([.\"]|$) ]] || { echo 'JDK 17 requis' >&2; exit 2; }
sdk="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[[ -n "$sdk" && -d "$sdk/platforms/android-35" ]] || { echo 'SDK Android 35 requis ; configurer ANDROID_HOME' >&2; exit 2; }
if [[ -n "${ANDROID_HOME:-}" && -n "${ANDROID_SDK_ROOT:-}" && "$ANDROID_HOME" != "$ANDROID_SDK_ROOT" ]]; then
  echo 'ANDROID_HOME / ANDROID_SDK_ROOT incohérents' >&2; exit 2
fi
tools="$sdk/build-tools/35.0.0"
[[ -x "$tools/aapt2" && -x "$tools/apksigner" ]] || { echo 'Build Tools 35.0.0 requis' >&2; exit 2; }
if [[ -f gradlew ]]; then gradle_cmd=(bash ./gradlew); else command -v gradle >/dev/null || { echo 'Gradle 8.9 requis' >&2; exit 2; }; gradle_cmd=(gradle); fi
gradle_version="$("${gradle_cmd[@]}" --version)"
grep -Eq '^Gradle 8\.9$' <<<"$gradle_version" || { echo 'Gradle 8.9 requis' >&2; exit 2; }
sha="$(git rev-parse HEAD)"
[[ -z "$(git status --porcelain --untracked-files=normal -- .)" ]] || { echo 'Modifications suivies non enregistrées : enregistrer le code avant de construire' >&2; exit 2; }
short="${sha:0:12}"
destination="$project/dist/ECU-MEMS-Android-$code-$short"
[[ ! -e "$destination" ]] || { echo 'Dossier de version déjà présent ; ne pas écraser un APK existant' >&2; exit 2; }
echo "Construction volontaire : $version ($code), source $sha"
"${gradle_cmd[@]}" --no-daemon clean :app:assembleDebug :app:testDebugUnitTest :app:lintDebug "-PandroidVersionCode=$code" "-PandroidVersionName=$version"
apk="$project/app/build/outputs/apk/debug/app-debug.apk"
[[ -s "$apk" ]] || { echo 'APK de test introuvable' >&2; exit 1; }
permissions="$("$tools/aapt2" dump permissions "$apk")"
if grep -Eq 'android\.permission\.(INTERNET|ACCESS_NETWORK_STATE|CHANGE_NETWORK_STATE|ACCESS_WIFI_STATE|CHANGE_WIFI_STATE|BLUETOOTH[A-Z_]*|NEARBY_WIFI_DEVICES)' <<<"$permissions"; then
  echo 'APK refusé : permission réseau, Wi-Fi ou Bluetooth détectée' >&2; exit 1
fi
badging="$("$tools/aapt2" dump badging "$apk")"
[[ "$badging" == *"package: name='fr.ecumems.manager' versionCode='$code' versionName='$version'"* ]] || { echo 'Identité APK inattendue' >&2; exit 1; }
# The launcher must use the original Windows application icon.
unzip -Z1 "$apk" | grep -E '^res/.*ecu_manager_icon\.png
mkdir -p "$project/dist"
tmp="$(mktemp -d "$project/dist/.package-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
file="ECU-MEMS-Android-$version-$code-$short.apk"
cp "$apk" "$tmp/$file"
(
  cd "$tmp"
  if command -v sha256sum >/dev/null; then sha256sum "$file" > SHA256.txt; else shasum -a 256 "$file" > SHA256.txt; fi
  printf '%s\n' "Source : $sha" "Version : $version ($code)" "Type : APK debug de test" "Validation matérielle : non réalisée" "" "$badging" "" "$permissions" "" "$certificate" > controle-apk.txt
)
mv "$tmp" "$destination"
echo "APK de test enregistré dans $destination"
 >/dev/null
grep -E "^application(-icon-[0-9]+)?:.*ecu_manager_icon" <<<"$badging" >/dev/null
certificate="$("$tools/apksigner" verify --verbose --print-certs "$apk")"
mkdir -p "$project/dist"
tmp="$(mktemp -d "$project/dist/.package-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
file="ECU-MEMS-Android-$version-$code-$short.apk"
cp "$apk" "$tmp/$file"
(
  cd "$tmp"
  if command -v sha256sum >/dev/null; then sha256sum "$file" > SHA256.txt; else shasum -a 256 "$file" > SHA256.txt; fi
  printf '%s\n' "Source : $sha" "Version : $version ($code)" "Type : APK debug de test" "Validation matérielle : non réalisée" "" "$badging" "" "$permissions" "" "$certificate" > controle-apk.txt
)
mv "$tmp" "$destination"
echo "APK de test enregistré dans $destination"
