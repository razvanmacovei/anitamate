#!/usr/bin/env bash
# Regenerates the LVGL fonts of the Anita touch UI (src/display/ui/anita/fonts/).
# Spec: docs/design/v2/spec.md v3.1 (every word Nunito Regular 400, numerals Fraunces Soft 400). Needs Node (npx)
# and python3.
#
#   scripts/gen_anita_fonts.sh [path/to/fonts/dir]
#
# The font dir defaults to the Crema repo next to this workspace and must hold FrauncesSoft-Regular.ttf and
# Nunito-Regular.ttf (Google Fonts, static 400 cut; override with NUNITO_REGULAR=/path/to/file.ttf).
# After conversion the digit glyphs are rewritten to fixed cells (scripts/anita_font_cells.py), because Fraunces
# has no tabular figures and live numbers must not jitter.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
FONT_DIR="${1:-$ROOT/../../Crema/crema/assets/fonts}"
OUT="$ROOT/src/display/ui/anita/fonts"
CONV="npx -y lv_font_conv@1.5.3"
FRAUNCES="$FONT_DIR/FrauncesSoft-Regular.ttf"
NUNITO="${NUNITO_REGULAR:-$FONT_DIR/Nunito-Regular.ttf}"

for f in "$FRAUNCES" "$NUNITO"; do
    [ -f "$f" ] || { echo "missing font: $f" >&2; exit 1; }
done
mkdir -p "$OUT"

# Digits, decimal point, colon, minus (and space for padding).
DIGITS="0x20,0x2D-0x2E,0x30-0x3A"
# Latin-1 text, Romanian letters, right single quote and ellipsis.
TEXT="0x20-0x7E,0xA0-0xFF,0x102-0x103,0x15E-0x15F,0x162-0x163,0x218-0x21B,0x2019,0x2026"

gen() { # name font size range-args...
    local name="$1" font="$2" size="$3"
    shift 3
    echo "  $name"
    $CONV --bpp 4 --size "$size" --no-compress --format lvgl --lv-include lvgl.h \
        --font "$font" "$@" --lv-font-name "$name" -o "$OUT/$name.c" >/dev/null
    # Strip absolute paths from the header comment so the output does not depend on the machine.
    sed -i.bak -e "s#$(dirname "$font")/##g" -e "s#$OUT/##g" "$OUT/$name.c" && rm -f "$OUT/$name.c.bak"
}

echo "Converting fonts into $OUT"
gen am_fraunces_120 "$FRAUNCES" 120 -r "$DIGITS" --no-kerning   # hero
gen am_fraunces_92 "$FRAUNCES" 92 -r "$DIGITS" --no-kerning     # always-on clock
gen am_fraunces_64 "$FRAUNCES" 64 -r "0x20,0x2E,0x30-0x39" --no-kerning # shot pair
gen am_fraunces_36 "$FRAUNCES" 36 -r "0x20,0x25,0x30-0x39" --no-kerning # update percent
gen am_fraunces_32 "$FRAUNCES" 32 --symbols "AnitaMe"            # "AnitaMate"
gen am_nunito_16 "$NUNITO" 16 -r "$TEXT"
gen am_nunito_18 "$NUNITO" 18 -r "$TEXT"
gen am_nunito_20 "$NUNITO" 20 -r "$TEXT"
gen am_nunito_30 "$NUNITO" 30 -r "$TEXT"                        # profile picker name
gen am_nunito_22 "$NUNITO" 22 -r "$TEXT"
gen am_nunito_28u "$NUNITO" 28 --symbols "gsml~ "               # units after the hero (ml: Water, round 13)

echo "Fixing digit cells"
python3 "$ROOT/scripts/anita_font_cells.py" "$OUT/am_fraunces_120.c" 120 --punct
python3 "$ROOT/scripts/anita_font_cells.py" "$OUT/am_fraunces_92.c" 92 --punct
python3 "$ROOT/scripts/anita_font_cells.py" "$OUT/am_fraunces_64.c" 64 --punct
python3 "$ROOT/scripts/anita_font_cells.py" "$OUT/am_fraunces_36.c" 36
echo "Done"
