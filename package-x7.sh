#!/bin/sh
# Assemble a release from the current built executable and corresponding source.
set -eu
cd "$(dirname "$0")"
ROOT="$PWD"
VERSION=2.1-rc-test
[ -f opentyrian2000 ] || { echo 'Build opentyrian2000 first.' >&2; exit 1; }
mkdir -p dist
OUT="$ROOT/dist"
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT HUP INT TERM
PORT="$STAGE/roms/ports/opentyrian2000"
mkdir -p "$PORT/data" "$STAGE/source/opentyrian2000-x7-$VERSION"
install -m 755 opentyrian2000 "$PORT/opentyrian2000"
cp packaging/config.json packaging/boxart.png packaging/README-EN.txt COPYING "$PORT/"
cp packaging/PUT-TYRIAN-2000-DATA-HERE.txt "$PORT/data/"
cp packaging/README-EN.txt "$STAGE/"
cp docs/keyboard-preview.png "$STAGE/Keyboard-preview.png"
cp docs/key-combo-preview.png "$STAGE/Key-combo-preview.png"
cp docs/controls-guide-preview.png "$STAGE/Controls-guide-preview.png"

# Explicit source allowlist; exclude binaries, local game data, saves and logs.
SRC="$STAGE/source/opentyrian2000-x7-$VERSION"
cp -R .editorconfig .gitignore .github COPYING README README.md NEWS Doxyfile Makefile \
  X7-PORT-NOTES.md BUILD.md CHANGELOG.md build-x7.sh package-x7.sh lower-script.sh \
  src tests doc linux visualc docs packaging "$SRC/"
# Remove any ignored compiler/editor output accidentally created inside source dirs.
find "$SRC" -type d -name __pycache__ -prune -exec rm -rf {} +
find "$SRC" -type f \( -name '*.gch' -o -name '*.o' -o -name '*.log' -o -name '*.swp' -o -name '*~' \) -delete
tar -czf "$STAGE/OpenTyrian2000-x7-source.tar.gz" -C "$STAGE/source" "opentyrian2000-x7-$VERSION"
(
  cd "$STAGE"
  sha256sum roms/ports/opentyrian2000/opentyrian2000 OpenTyrian2000-x7-source.tar.gz > SHA256SUMS.txt
  ARCHIVE="$OUT/OpenTyrian2000-X7-$VERSION.zip"
  rm -f "$ARCHIVE"
  zip -q -r "$ARCHIVE" roms README-EN.txt Keyboard-preview.png Key-combo-preview.png Controls-guide-preview.png OpenTyrian2000-x7-source.tar.gz SHA256SUMS.txt
)
(
  cd "$OUT"
  sha256sum "OpenTyrian2000-X7-$VERSION.zip" > SHA256SUMS.txt
)
echo "Release files: $OUT"
