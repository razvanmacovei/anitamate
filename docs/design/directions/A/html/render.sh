#!/bin/bash
D=/Users/razvanmac/Repositories/Personal/anitamate/docs/design/directions/A
CH="/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"
for f in $D/html/screen-*.html; do n=$(basename $f .html)
"$CH" --headless=new --hide-scrollbars --allow-file-access-from-files --force-device-scale-factor=1 --window-size=480,480 --virtual-time-budget=2000 --screenshot=$D/png/$n.png file://$f 2>/dev/null; done
for n in web-dashboard-desktop; do [ -f $D/html/$n.html ] && "$CH" --headless=new --hide-scrollbars --allow-file-access-from-files --force-device-scale-factor=1 --window-size=1440,900 --virtual-time-budget=2000 --screenshot=$D/png/$n.png file://$D/html/$n.html 2>/dev/null; done
for n in web-dashboard-phone web-profiles-phone; do [ -f $D/html/$n.html ] && "$CH" --headless=new --hide-scrollbars --allow-file-access-from-files --force-device-scale-factor=2 --window-size=390,844 --virtual-time-budget=2000 --screenshot=$D/png/$n.png file://$D/html/$n.html 2>/dev/null; done
ls $D/png
