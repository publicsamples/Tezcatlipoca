#!/bin/bash
set -euo pipefail

for name in APP_CERT_BASE64 APP_CERT_PASSWORD INSTALLER_CERT_BASE64 INSTALLER_CERT_PASSWORD APPLE_ID APPLE_TEAM_ID APPLE_APP_SPECIFIC_PASSWORD; do
  if [[ -z "${!name:-}" ]]; then
    echo "Missing required signing or notarization secret: $name" >&2
    exit 1
  fi
done

au="$GITHUB_WORKSPACE/build-ci/Tezcatlipoca_artefacts/Release/AU/Tezcatlipoca.component"
vst3="$GITHUB_WORKSPACE/build-ci/Tezcatlipoca_artefacts/Release/VST3/Tezcatlipoca.vst3"
app="$GITHUB_WORKSPACE/build-ci/Tezcatlipoca_artefacts/Release/Standalone/Tezcatlipoca.app"
for bundle in "$au" "$vst3" "$app"; do
  [[ -d "$bundle" ]] || { echo "Missing bundle: $bundle" >&2; exit 1; }
  lipo "$bundle/Contents/MacOS/Tezcatlipoca" -verify_arch arm64 x86_64
done

work="$(mktemp -d "$RUNNER_TEMP/tez-sign.XXXXXX")"
keychain="$work/signing.keychain-db"
keychain_password="$(openssl rand -hex 24)"
cleanup() { security delete-keychain "$keychain" >/dev/null 2>&1 || true; rm -rf "$work"; }
trap cleanup EXIT
security create-keychain -p "$keychain_password" "$keychain"
security set-keychain-settings -lut 21600 "$keychain"
security unlock-keychain -p "$keychain_password" "$keychain"
security list-keychains -d user -s "$keychain"
printf '%s' "$APP_CERT_BASE64" | base64 -D > "$work/app.p12"
printf '%s' "$INSTALLER_CERT_BASE64" | base64 -D > "$work/installer.p12"
security import "$work/app.p12" -k "$keychain" -P "$APP_CERT_PASSWORD" -T /usr/bin/codesign -T /usr/bin/security
security import "$work/installer.p12" -k "$keychain" -P "$INSTALLER_CERT_PASSWORD" -T /usr/bin/productbuild -T /usr/bin/pkgbuild -T /usr/bin/security
security set-key-partition-list -S apple-tool:,apple: -s -k "$keychain_password" "$keychain"
app_identity="$(security find-identity -v -p codesigning "$keychain" | sed -n 's/.*"\(Developer ID Application: .*\)".*/\1/p' | head -n 1)"
installer_identity="$(security find-identity -v -p basic "$keychain" | sed -n 's/.*"\(Developer ID Installer: .*\)".*/\1/p' | head -n 1)"
[[ -n "$app_identity" ]] || { echo 'No Developer ID Application identity found.' >&2; exit 1; }
[[ -n "$installer_identity" ]] || { echo 'No Developer ID Installer identity found.' >&2; exit 1; }
for bundle in "$au" "$vst3"; do
  codesign --force --sign "$app_identity" --keychain "$keychain" --options runtime --timestamp "$bundle"
  codesign --verify --deep --strict --verbose=2 "$bundle"
done
codesign --force --sign "$app_identity" --keychain "$keychain" --options runtime --entitlements "$GITHUB_WORKSPACE/JUCE/ci/standalone-entitlements.plist" --timestamp "$app"
codesign --verify --deep --strict --verbose=2 "$app"

mkdir -p "$work/docs" "$GITHUB_WORKSPACE/dist"
cp "$GITHUB_WORKSPACE/LICENSE.txt" "$work/docs/LICENSE.txt"
cp "$GITHUB_WORKSPACE/JUCE/third_party/signalsmith/LICENSE.txt" "$work/docs/SIGNALSMITH-STRETCH-LICENSE.txt"
cp "$GITHUB_WORKSPACE/JUCE/third_party/signalsmith/signalsmith-linear/LICENSE.txt" "$work/docs/SIGNALSMITH-LINEAR-LICENSE.txt"
pkgbuild --component "$au" --install-location /Library/Audio/Plug-Ins/Components --identifier com.modularsamples.tezcatlipoca.au --version 0.3.1 --sign "$installer_identity" --keychain "$keychain" "$work/au.pkg"
pkgbuild --component "$vst3" --install-location /Library/Audio/Plug-Ins/VST3 --identifier com.modularsamples.tezcatlipoca.vst3 --version 0.3.1 --sign "$installer_identity" --keychain "$keychain" "$work/vst3.pkg"
pkgbuild --component "$app" --install-location /Applications --identifier com.modularsamples.tezcatlipoca.standalone --version 0.3.1 --sign "$installer_identity" --keychain "$keychain" "$work/app.pkg"
pkgbuild --root "$work/docs" --install-location '/Library/Application Support/modularsamples/Tezcatlipoca' --identifier com.modularsamples.tezcatlipoca.notices --version 0.3.1 --sign "$installer_identity" --keychain "$keychain" "$work/notices.pkg"
installer="$GITHUB_WORKSPACE/dist/Tezcatlipoca-0.3.1-macOS-Universal.pkg"
productbuild --package "$work/au.pkg" --package "$work/vst3.pkg" --package "$work/app.pkg" --package "$work/notices.pkg" --sign "$installer_identity" --keychain "$keychain" "$installer"
pkgutil --check-signature "$installer"
xcrun notarytool submit "$installer" --apple-id "$APPLE_ID" --team-id "$APPLE_TEAM_ID" --password "$APPLE_APP_SPECIFIC_PASSWORD" --wait
xcrun stapler staple "$installer"
xcrun stapler validate "$installer"
pkgutil --check-signature "$installer"
