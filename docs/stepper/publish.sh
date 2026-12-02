#!/bin/sh
# Copy a new firmware build into docs/stepper for the web installer and the GitHub update check.
# Usage (from anywhere):  sh docs/stepper/publish.sh <sketch build folder> <version> "<one-line notes>"
# e.g. sh docs/stepper/publish.sh Contributed/OpenGauges_Stepper_Firmware/firmware/OpenGauges_ESP32C3_v14/build/esp32.esp32.esp32c3 14 "What's new"
# Build first in the Arduino IDE: Partition Scheme "Minimal SPIFFS (1.9MB APP with OTA)", then
# Sketch > Export Compiled Binary. Then commit and push docs/stepper.
set -e
B="$1"; V="$2"; N="$3"; D="$(cd "$(dirname "$0")" && pwd)"
[ -d "$B" ] && [ -n "$V" ] || { echo "Usage: sh publish.sh <build folder> <version> \"notes\""; exit 1; }
grep -q '0x3D0000' "$B/partitions.csv" || { echo "This build isn't Minimal SPIFFS: change Tools > Partition Scheme and export again"; exit 1; }
APP=$(ls "$B"/*.ino.bin | head -1)
cp "$(ls "$B"/*.ino.bootloader.bin | head -1)" "$D/opengauges-stepper.bootloader.bin"
cp "$(ls "$B"/*.ino.partitions.bin | head -1)" "$D/opengauges-stepper.partitions.bin"
cp "$B/boot_app0.bin" "$D/opengauges-stepper.boot_app0.bin"
cp "$APP" "$D/opengauges-stepper.bin"
SIZE=$(wc -c < "$D/opengauges-stepper.bin" | tr -d ' ')
N=$(printf '%s' "$N" | sed 's/"/\\"/g')
printf '{\n  "version": %s,\n  "bin": "opengauges-stepper.bin",\n  "size": %s,\n  "notes": "%s"\n}\n' "$V" "$SIZE" "$N" > "$D/ota.json"
M=$(sed "s/\"version\": \"[0-9]*\"/\"version\": \"$V\"/" "$D/manifest.json") && printf '%s\n' "$M" > "$D/manifest.json"
echo "docs/stepper now holds v$V ($SIZE bytes). Check FW_VERSION in the sketch is $V, then commit and push docs/stepper."
