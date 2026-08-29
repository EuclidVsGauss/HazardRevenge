#!/bin/sh
# make-icns.sh <icon-1024.png> <out.icns>: macOS app icon from one 1024x1024 PNG (sips + iconutil,
# both part of macOS). Used by the macOS app bundle in CMakeLists.txt.
set -e
src="$1"
out="$2"
set_dir="${out%.icns}.iconset"
rm -rf "$set_dir"
mkdir -p "$set_dir"
for size in 16 32 128 256 512; do
    sips -z $size $size "$src" --out "$set_dir/icon_${size}x${size}.png" > /dev/null
    double=$((size * 2))
    sips -z $double $double "$src" --out "$set_dir/icon_${size}x${size}@2x.png" > /dev/null
done
iconutil -c icns "$set_dir" -o "$out"
rm -rf "$set_dir"
