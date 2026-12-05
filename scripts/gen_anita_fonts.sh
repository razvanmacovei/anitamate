#!/usr/bin/env bash
# Regenerates the LVGL fonts of the Anita touch UI (src/display/ui/anita/fonts/).
# Spec: docs/design/final/spec.md section 6. Needs Node (npx) and python3.
#
#   scripts/gen_anita_fonts.sh [path/to/fonts/dir]
#
# The font dir defaults to the Crema repo next to this workspace and must hold
# FrauncesSoft-Regular.ttf and Nunito-SemiBold.ttf. After conversion the digit
# glyphs are rewritten to fixed cells (scripts/anita_font_cells.py), because
# Fraunces has no tabular figures and live numbers must not jitter.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
FONT_DIR="${1:-$ROOT/../../Crema/crema/assets/fonts}"
OUT="$ROOT/src/display/ui/anita/fonts"
CONV="npx -y lv_font_conv@1.5.3"
FRAUNCES="$FONT_DIR/FrauncesSoft-Regular.ttf"
NUNITO="$FONT_DIR/Nunito-SemiBold.ttf"

for f in "$FRAUNCES" "$NUNITO"; do
    [ -f "$f" ] || { echo "missing font: $f" >&2; exit 1; }
done
mkdir -p "$OUT"

# Digits, decimal point, colon, minus (and space for padding).
DIGITS="0x20,0x2D-0x2E,0x30-0x3A"
# Latin-1 text plus right single quote and ellipsis.
TEXT="0x20-0x7E,0xA0-0xFF,0x2019,0x2026"
# Units of hero and pair numerals: s g b a r C ° % / and A M P (12 h clock), m l.
UNITS_SYMBOLS="sgbarC°%/AMPml "

gen() { # name font size range-args...
    local name="$1" font="$2" size="$3"
    shift 3
    echo "  $name"
    $CONV --bpp 4 --size "$size" --no-compress --format lvgl --lv-include lvgl.h \
        --font "$font" "$@" --lv-font-name "$name" -o "$OUT/$name.c" >/dev/null
    # Strip absolute paths from the header comment so the output does not depend on the machine.
    sed -i.bak -e "s#$FONT_DIR/##g" -e "s#$OUT/##g" "$OUT/$name.c" && rm -f "$OUT/$name.c.bak"
}

echo "Converting fonts into $OUT"
gen am_fraunces_112 "$FRAUNCES" 112 -r "$DIGITS" --no-kerning
gen am_fraunces_92 "$FRAUNCES" 92 -r "$DIGITS" --no-kerning
gen am_fraunces_34 "$FRAUNCES" 34 -r "$TEXT"
gen am_fraunces_26 "$FRAUNCES" 26 -r "$TEXT"
gen am_nunito_22 "$NUNITO" 22 -r "$TEXT"
gen am_nunito_18 "$NUNITO" 18 -r "$TEXT"
gen am_nunito_32u "$NUNITO" 32 --symbols "$UNITS_SYMBOLS"

echo "Fixing digit cells"
python3 "$ROOT/scripts/anita_font_cells.py" "$OUT/am_fraunces_112.c" 112 --punct
python3 "$ROOT/scripts/anita_font_cells.py" "$OUT/am_fraunces_92.c" 92 --punct
python3 "$ROOT/scripts/anita_font_cells.py" "$OUT/am_fraunces_34.c" 34
python3 "$ROOT/scripts/anita_font_cells.py" "$OUT/am_fraunces_26.c" 26
echo "Done"
