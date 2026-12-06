#!/bin/sh
# Renders every mockup in this folder to ../png with headless Chrome.
cd "$(dirname "$0")"
CH="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
OUT=../png
for f in screen-*.html; do
  "$CH" --headless=new --hide-scrollbars --force-device-scale-factor=1 --window-size=480,480 \
    --screenshot="$OUT/${f%.html}.png" "file://$PWD/$f" 2>/dev/null &
done
wait
for f in web-*-desktop.html; do
  "$CH" --headless=new --hide-scrollbars --force-device-scale-factor=1 --window-size=1440,900 \
    --screenshot="$OUT/${f%.html}.png" "file://$PWD/$f" 2>/dev/null &
done
for f in web-*-phone.html; do
  "$CH" --headless=new --hide-scrollbars --force-device-scale-factor=2 --window-size=390,844 \
    --screenshot="$OUT/${f%.html}.png" "file://$PWD/$f" 2>/dev/null &
done
wait
