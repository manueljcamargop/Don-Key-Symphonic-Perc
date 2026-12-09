#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="$(sed -nE 's/^project\(DonKeySymphonicPerc VERSION ([0-9.]+).*/\1/p' "$ROOT/CMakeLists.txt")"
NAME="Don Key Symphonic Perc"
ARTEFACTS="$ROOT/build/DonKeySymphonicPerc_artefacts/Release"
VST3="$ARTEFACTS/VST3/$NAME.vst3"
SO="$VST3/Contents/x86_64-linux/$NAME.so"
STANDALONE="$ARTEFACTS/Standalone/$NAME"
OUT="$ROOT/dist"
P="$OUT/deb-work"

[ -n "$VERSION" ] || { echo "No se pudo leer la version de CMakeLists.txt"; exit 1; }
[ -f "$SO" ] || { echo "Falta $SO (compila primero)"; exit 1; }

rm -rf "$P"
mkdir -p "$P/usr/lib/vst3" "$P/usr/bin" "$P/usr/share/doc/don-key-symphonic-perc" "$P/DEBIAN"
cp -R "$VST3" "$P/usr/lib/vst3/"
strip --strip-unneeded "$P/usr/lib/vst3/$NAME.vst3/Contents/x86_64-linux/$NAME.so" || true

if [ -f "$STANDALONE" ]; then
    cp "$STANDALONE" "$P/usr/bin/don-key-symphonic-perc"
    strip --strip-unneeded "$P/usr/bin/don-key-symphonic-perc" || true
    chmod 755 "$P/usr/bin/don-key-symphonic-perc"
fi

cp "$ROOT/LICENSE" "$P/usr/share/doc/don-key-symphonic-perc/copyright"
cp "$ROOT/ASSETS_LICENSE.md" "$P/usr/share/doc/don-key-symphonic-perc/ASSETS_LICENSE.md"
cp "$ROOT/assets/branding/CREDITS.txt" "$P/usr/share/doc/don-key-symphonic-perc/CREDITS.txt"

SIZE="$(du -sk "$P" | cut -f1)"
cat > "$P/DEBIAN/control" <<CTRL
Package: don-key-symphonic-perc
Version: $VERSION
Section: sound
Priority: optional
Architecture: amd64
Depends: libc6, libstdc++6, libfreetype6, libfontconfig1, libasound2 | libasound2t64
Installed-Size: $SIZE
Maintainer: Manuel Camargo (Don-Key Plugins)
Homepage: https://github.com/manueljcamargop/Don-Key-Symphonic-Perc
Description: Don-Key Symphonic Perc: instrumento VST3 de percusion sinfonica
 Timbales sinfonicos (hits y redobles), triangulos, xilofono, marimba,
 glockenspiel, vibrafono, campanas tubulares, bombo gran cassa, caja sinfonica,
 platillos piatti, suspendido, tam-tam y pandereta con muestras CC0. by Manuel Camargo.
CTRL

chmod -R a+rX,go-w "$P"
find "$P" -type d -exec chmod 755 {} +
mkdir -p "$OUT"
DEB="$OUT/don-key-symphonic-perc_${VERSION}_amd64.deb"
dpkg-deb --root-owner-group --build "$P" "$DEB" >/dev/null
rm -rf "$P"
echo "Paquete: $DEB ($(du -h "$DEB" | cut -f1))"
