#!/bin/sh
# Renders every mockup in this folder to ../png with headless Chrome.
cd "$(dirname "$0")"
CH="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
OUT=../png
for f in screen-*.html; do
  "$CH" --headless=new --hide-scrollbars --force-device-scale-factor=1 --window-size=480,480 --allow-file-access-from-files --virtual-time-budget=2000 --screenshot="$OUT/${f%.html}.png" "file://$PWD/$f" 2>/dev/null
done
[ -f web-dashboard-desktop.html ] && "$CH" --headless=new --hide-scrollbars --force-device-scale-factor=1 --window-size=1440,900 --allow-file-access-from-files --virtual-time-budget=2000 --screenshot="$OUT/web-dashboard-desktop.png" "file://$PWD/web-dashboard-desktop.html" 2>/dev/null
for f in web-dashboard-phone web-profiles-phone; do
  [ -f $f.html ] && "$CH" --headless=new --hide-scrollbars --force-device-scale-factor=2 --window-size=390,844 --allow-file-access-from-files --virtual-time-budget=2000 --screenshot="$OUT/$f.png" "file://$PWD/$f.html" 2>/dev/null
done
ls -1 $OUT
