#!/usr/bin/env bash
# Manual source build; run only after the project owner approves a build number.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
if [[ "$(uname -s)" != Darwin || "$(uname -m)" != x86_64 ]]; then
    echo "Ce script exige un environnement macOS Intel x86_64." >&2; exit 1
fi
: "${MEMS_BUILD_NUMBER:?Indiquer le numéro SESSION explicitement autorisé et vérifié}"
if [[ ! "$MEMS_BUILD_NUMBER" =~ ^[0-9]+$ ]]; then
    echo "Numéro SESSION invalide" >&2; exit 1
fi
: "${QT5_PREFIX:?Indiquer le préfixe de Qt 5 Intel}"
: "${OPENSSL_ROOT_DIR:?Indiquer le préfixe OpenSSL Intel}"
BUILD="${MEMS_BUILD_DIR:-$ROOT/build-macos-intel-$MEMS_BUILD_NUMBER}"
APP="$BUILD/ecu_mems_manager.app"
export GITHUB_SHA="${GITHUB_SHA:-$(git -C "$ROOT" rev-parse HEAD)}"
cmake -S "$ROOT" -B "$BUILD" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_OSX_ARCHITECTURES=x86_64 \
    -DCMAKE_OSX_DEPLOYMENT_TARGET="${MEMS_MACOS_TARGET:-11.0}" \
    -DCMAKE_CXX_STANDARD=17 \
    -DMEMS_RUN_REFERENCE_SELFTEST_POST_BUILD=OFF \
    -DCMAKE_PREFIX_PATH="$QT5_PREFIX" \
    -DOPENSSL_ROOT_DIR="$OPENSSL_ROOT_DIR" \
    -DMEMS_USE_BUNDLED_LIBROSCO_X64=OFF
cmake --build "$BUILD" --config Release --target ecu_mems_manager rosco_macos_transport_selftest mems_ecu_reference_routing_selftest --parallel "${MEMS_BUILD_JOBS:-3}"
ctest --test-dir "$BUILD" --output-on-failure --build-config Release --no-tests=error
"$BUILD/mems_ecu_reference_routing_selftest"
test -d "$APP"
"$QT5_PREFIX/bin/macdeployqt" "$APP" -always-overwrite
# Refuse to package a remaining absolute non-system dynamic-library reference.
while IFS= read -r -d '' binary; do
    if ! file "$binary" | grep -q 'Mach-O'; then continue; fi
    if otool -L "$binary" | tail -n +2 | grep -E '^[[:space:]]+(/usr/local/|/opt/|/Users/|/private/)' ; then
        echo "Dépendance externe non embarquée : $binary" >&2; exit 1
    fi
done < <(find "$APP" -type f -print0)
lipo -verify_arch x86_64 "$APP/Contents/MacOS/ecu_mems_manager"
# Smoke-test the actual embedded eight-language catalogues after deployment.
QT_QPA_PLATFORM=offscreen "$APP/Contents/MacOS/ecu_mems_manager" --session-i18n-selftest
# Record compatibility metadata from the deployed binaries (not merely the requested target).
otool -l "$APP/Contents/MacOS/ecu_mems_manager" | grep -A5 -E "LC_BUILD_VERSION|LC_VERSION_MIN_MACOSX"
# Test artifact only; signing and notarization require the owner's identity.
DMG="$BUILD/ECU-MEMS-Manager-SESSION-$MEMS_BUILD_NUMBER-macOS-Intel.dmg"
hdiutil create -volname "ECU MEMS Manager" -srcfolder "$APP" -format UDZO "$DMG"
shasum -a 256 "$DMG"
