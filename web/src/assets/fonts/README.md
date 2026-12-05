# Web fonts

Latin subsets of the Crema fonts (spec 5.9), self-hosted so the firmware serves them from
`/assets/<hash>.woff2`. Declared in `src/ui/tokens.css`; Fraunces and Nunito 600 are preloaded from
`index.html`.

| File | Source | Size |
|---|---|---|
| FrauncesSoft-Regular.woff2 | Crema `assets/fonts/FrauncesSoft-Regular.ttf` (static) | 16.9 KB |
| Nunito-Medium.woff2 | Crema `assets/fonts/Nunito-Medium.ttf` | 12.7 KB |
| Nunito-SemiBold.woff2 | Crema `assets/fonts/Nunito-SemiBold.ttf` | 12.8 KB |

Regenerate (fonttools and brotli: `pip install fonttools brotli`):

```sh
SRC=~/Repositories/Crema/crema/assets/fonts
U="U+0020-007E,U+00A0-00FF,U+0131,U+0152-0153,U+2009,U+2018-201A,U+201C-201E,U+2022,U+2026,U+2039-203A,U+202F,U+20AC,U+2212"
for f in FrauncesSoft-Regular Nunito-Medium Nunito-SemiBold; do
  pyftsubset "$SRC/$f.ttf" --unicodes="$U" --flavor=woff2 \
    --layout-features='kern,liga,tnum' --output-file="$f.woff2"
done
```

ja and zh fall back to the system CJK faces (see `--am-font-sans` / `--am-font-display`).
