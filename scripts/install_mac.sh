#!/usr/bin/env bash
set -euo pipefail

URL="https://github.com/manueljcamargop/Don-Key-Symphonic-Perc/releases/latest/download/DonKeySymphonicPerc-macOS-Universal.zip"
TMP_DIR="$(mktemp -d)"
trap 'rm -rf "$TMP_DIR"' EXIT

echo ">>> Descargando Don Key Symphonic Perc (macOS Universal)..."
curl -fL "$URL" -o "$TMP_DIR/plugin.zip"

echo ">>> Descomprimiendo..."
ditto -xk "$TMP_DIR/plugin.zip" "$TMP_DIR/extracted"

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
APP_DIR="$HOME/Applications"
mkdir -p "$VST3_DIR" "$AU_DIR" "$APP_DIR"

echo ">>> Instalando VST3, Audio Unit (.component) y App..."
rm -rf "$VST3_DIR/Don Key Symphonic Perc.vst3"
rm -rf "$AU_DIR/Don Key Symphonic Perc.component"
rm -rf "$APP_DIR/Don Key Symphonic Perc.app"

cp -R "$TMP_DIR/extracted/macOS/Don Key Symphonic Perc.vst3" "$VST3_DIR/"
cp -R "$TMP_DIR/extracted/macOS/Don Key Symphonic Perc.component" "$AU_DIR/"
cp -R "$TMP_DIR/extracted/macOS/Don Key Symphonic Perc.app" "$APP_DIR/"

echo ">>> Limpiando cuarentena de macOS..."
xattr -cr "$VST3_DIR/Don Key Symphonic Perc.vst3" || true
xattr -cr "$AU_DIR/Don Key Symphonic Perc.component" || true
xattr -cr "$APP_DIR/Don Key Symphonic Perc.app" || true

codesign --force --deep --sign - "$VST3_DIR/Don Key Symphonic Perc.vst3" >/dev/null 2>&1 || true
codesign --force --deep --sign - "$AU_DIR/Don Key Symphonic Perc.component" >/dev/null 2>&1 || true
codesign --force --deep --sign - "$APP_DIR/Don Key Symphonic Perc.app" >/dev/null 2>&1 || true

echo ""
echo "Instalacion completa:"
echo "  VST3: $VST3_DIR/Don Key Symphonic Perc.vst3"
echo "  AU:   $AU_DIR/Don Key Symphonic Perc.component"
echo "  App:  $APP_DIR/Don Key Symphonic Perc.app"
echo ""
echo ">>> Abriendo Don Key Symphonic Perc..."
open "$APP_DIR/Don Key Symphonic Perc.app"
