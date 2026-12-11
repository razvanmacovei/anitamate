# Web fonts

Latin subsets of the v3 fonts, self-hosted. Declared in `src/ui/tokens.css`; the build inlines
both into the one CSS file as data URLs (`assetsInlineLimit` in `vite.config.js`), so the machine
serves no separate font files.

| File                       | Source                                                                     | Size    | Weights it answers            |
| -------------------------- | -------------------------------------------------------------------------- | ------- | ----------------------------- |
| FrauncesSoft-Regular.woff2 | Crema `assets/fonts/FrauncesSoft-Regular.ttf` (static)                     | 16.9 KB | 100 to 900 (numerals, titles) |
| Nunito-Regular.woff2       | `@expo-google-fonts/nunito` 0.4.2 `400Regular/Nunito_400Regular.ttf` (OFL) | 12.7 KB | 100 to 900 (every v3 word)    |

Every v3 word is Nunito 400, so there is no bold face. The root sets `font-synthesis-weight: none`,
so any leftover bold markup renders regular instead of a faked bold.

Measured baselines with `line-height: 1` (from the hhea metrics, used by `src/ui/Stage.jsx`):
Fraunces Soft 0.8615 em below the top of the line box, Nunito 0.8290 em.

Regenerate (fonttools and brotli: `pip install fonttools brotli`):

```sh
U="U+0020-007E,U+00A0-00FF,U+0131,U+0152-0153,U+2009,U+2018-201A,U+201C-201E,U+2022,U+2026,U+2039-203A,U+202F,U+20AC,U+2212"
# Fraunces: Crema source
SRC=~/Repositories/Crema/crema/assets/fonts
for f in FrauncesSoft-Regular; do
  pyftsubset "$SRC/$f.ttf" --unicodes="$U" --flavor=woff2 \
    --layout-features='kern,liga,tnum' --output-file="$f.woff2"
done
# Nunito Regular: the Google Fonts static instance (any copy of Nunito_400Regular.ttf)
pyftsubset path/to/Nunito_400Regular.ttf --unicodes="$U" --flavor=woff2 \
  --layout-features='kern,liga,tnum' --output-file=Nunito-Regular.woff2
```

ja and zh fall back to the system CJK faces (see `--am-font-sans` / `--am-font-display`).
