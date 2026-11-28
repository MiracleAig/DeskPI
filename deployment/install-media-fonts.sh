#!/bin/sh
# Debian/Pi OS: extract only the required Noto faces, without root or a GUI toolkit.
set -eu
if [ "$(id -u)" = 0 ]; then echo 'Run as the user that runs DeskBuddy.' >&2; exit 1; fi
for command in apt dpkg-deb fc-cache; do command -v "$command" >/dev/null || { echo "Missing $command" >&2; exit 1; }; done
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT HUP INT TERM
cd "$work"
apt download fonts-noto-core fonts-noto-cjk
mkdir unpack
for package in ./*.deb; do dpkg-deb -x "$package" unpack; done
dest="${XDG_DATA_HOME:-$HOME/.local/share}/fonts/deskbuddy"
mkdir -p "$dest"
for face in NotoSans-Regular.ttf NotoSans-Bold.ttf NotoSansArabic-Regular.ttf NotoSansDevanagari-Regular.ttf NotoSansCJK-Regular.ttc; do
    source=$(find unpack/usr/share/fonts -name "$face" -print -quit)
    test -n "$source" || { echo "Required font missing in distribution package: $face" >&2; exit 1; }
    install -m 644 "$source" "$dest/$face"
done
mkdir -p "$dest/licenses"
for package in fonts-noto-core fonts-noto-cjk; do
    install -m 644 "unpack/usr/share/doc/$package/copyright" "$dest/licenses/$package-copyright"
done
fc-cache -f "$dest"
printf 'Installed selected multilingual faces in %s\n' "$dest"
du -sh "$dest"
