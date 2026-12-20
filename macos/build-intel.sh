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
# Qt 5's official macOS package contains optional server-SQL drivers with
# obsolete vendor-library references. The application stores all of its
# databases in SQLite. Check the actual checked-out source before omitting
# only the two unused server-SQL plug-ins from the deployed app.
if git -C "$ROOT" grep -n -E '"Q(ODBC|PSQL)(3)?"' -- '*.cpp' '*.h' '*.ui'; then
    echo "Un pilote SQL serveur est utilisé : vérifier son déploiement." >&2
    exit 1
else
    test "$?" -eq 1
fi
SQL_PLUGINS="$APP/Contents/PlugIns/sqldrivers"
test -f "$SQL_PLUGINS/libqsqlite.dylib"
rm -f -- "$SQL_PLUGINS/libqsqlodbc.dylib" "$SQL_PLUGINS/libqsqlpsql.dylib"
lipo "$SQL_PLUGINS/libqsqlite.dylib" -verify_arch x86_64
echo "SQLITE_PLUGIN_X86_64_PRESENT"
# Refuse to package a remaining absolute non-system dynamic-library reference.
while IFS= read -r -d '' binary; do
    if ! file "$binary" | grep -q 'Mach-O'; then continue; fi
    deps="$(otool -L "$binary")"
    if printf '%s\n' "$deps" | tail -n +2 | grep -E '^[[:space:]]+/' | grep -Ev '^[[:space:]]+(/System/Library/|/usr/lib/)' ; then
        echo "Dépendance externe non embarquée : $binary" >&2; exit 1
    fi
done < <(find "$APP" -type f -print0)
lipo "$APP/Contents/MacOS/ecu_mems_manager" -verify_arch x86_64
# If macdeployqt signed the bundle, removal of optional plug-ins changes its seal.
# Restore an ad-hoc signature only; no Developer ID signing or notarization.
if codesign -dv "$APP" >/dev/null 2>&1; then
    codesign --force --deep --sign - "$APP"
    codesign --verify --deep --strict "$APP"
fi
# Smoke-test the actual embedded eight-language catalogues after deployment.
# macdeployqt embeds the native Cocoa plug-in, not the SDK's offscreen plug-in.
test -f "$APP/Contents/PlugIns/platforms/libqcocoa.dylib"
lipo "$APP/Contents/PlugIns/platforms/libqcocoa.dylib" -verify_arch x86_64
QT_QPA_PLATFORM=cocoa "$APP/Contents/MacOS/ecu_mems_manager" --session-i18n-selftest
echo "MACOS_COCOA_I18N_STARTUP_PASS"
# Record compatibility metadata from the deployed binaries (not merely the requested target).
otool -l "$APP/Contents/MacOS/ecu_mems_manager" | grep -A5 -E "LC_BUILD_VERSION|LC_VERSION_MIN_MACOSX"
# Test artifact only; signing and notarization require the owner's identity.
DMG="$BUILD/ECU-MEMS-Manager-SESSION-$MEMS_BUILD_NUMBER-macOS-Intel.dmg"
# The DMG must contain the .app directory itself, not just its Contents.
STAGE="$(mktemp -d "$BUILD/dmg-stage.XXXXXX")"
trap 'rm -rf -- "$STAGE"' EXIT
ditto "$APP" "$STAGE/ECU MEMS Manager.app"
test -x "$STAGE/ECU MEMS Manager.app/Contents/MacOS/ecu_mems_manager"
hdiutil create -volname "ECU MEMS Manager" -srcfolder "$STAGE" -fs HFS+ -format UDZO "$DMG"
shasum -a 256 "$DMG"
