#!/usr/bin/env python3
"""Give the digits of an lv_font_conv font fixed advance widths (tabular cells).

Fraunces has no tabular figures, so live numbers would jitter as they change.
Per docs/design/final/spec.md section 6, digits 0 to 9 get a cell of 0.56 em with
each glyph centred in it; with --punct, "." and ":" get a 0.26 em cell.

usage: anita_font_cells.py <font.c> <size_px> [--punct]
"""
import re
import sys

DIGIT_EM = 0.56
PUNCT_EM = 0.26


def main():
    path, size = sys.argv[1], int(sys.argv[2])
    punct = "--punct" in sys.argv[3:]
    src = open(path, encoding="utf-8").read()

    # Glyph order: lv_font_conv writes one "/* U+XXXX ..." comment per glyph in the bitmap array,
    # in the same order as glyph_dsc (after the reserved id 0).
    bitmap_part = src[: src.index("glyph_dsc[]")]
    codepoints = [int(cp, 16) for cp in re.findall(r"/\* U\+([0-9A-F]+) ", bitmap_part)]

    dsc_re = re.compile(
        r"\{\.bitmap_index = (\d+), \.adv_w = (\d+), \.box_w = (\d+), \.box_h = (\d+), \.ofs_x = (-?\d+), \.ofs_y = (-?\d+)\}"
    )
    start = src.index("glyph_dsc[]")
    end = src.index("};", start)
    table = src[start:end]
    entries = list(dsc_re.finditer(table))
    if len(entries) != len(codepoints) + 1:
        sys.exit(f"{path}: {len(entries)} glyph entries but {len(codepoints)} glyph comments")

    cells = {cp: round(DIGIT_EM * size) for cp in range(0x30, 0x3A)}
    if punct:
        cells[0x2E] = round(PUNCT_EM * size)
        cells[0x3A] = round(PUNCT_EM * size)

    out = []
    last = 0
    for i, m in enumerate(entries[1:]):
        cp = codepoints[i]
        if cp not in cells:
            continue
        cell = cells[cp]
        box_w = int(m.group(3))
        ofs_x = (cell - box_w) // 2
        new = (
            f"{{.bitmap_index = {m.group(1)}, .adv_w = {cell * 16}, .box_w = {box_w}, .box_h = {m.group(4)}, "
            f".ofs_x = {ofs_x}, .ofs_y = {m.group(6)}}}"
        )
        out.append(table[last : m.start()])
        out.append(new)
        last = m.end()
    out.append(table[last:])
    src = src[:start] + "".join(out) + src[end:]
    open(path, "w", encoding="utf-8").write(src)


if __name__ == "__main__":
    main()
