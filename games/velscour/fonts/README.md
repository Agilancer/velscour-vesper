# The fonts of Velscour on the console

`cinzel*`, `sans*` and `serif*` are the game's own page fonts (Cinzel, Alegreya Sans, and Alegreya in the place of the Georgia it asks for), under the SIL Open Font License (`OFL-*.txt`). They were cut out of the variable
fonts of `google/fonts` (`ofl/cinzel`, `ofl/alegreyasans`, `ofl/alegreya`) with fontTools: `fonttools varLib.instancer <font> wght=<500|700|900>` where there is a weight to choose, then
`pyftsubset --unicodes=U+0020-017F,U+2010-2044,U+20AC,U+2122,U+2212 --layout-features='*'`.

`signs.ttf` holds the signs and arrows the others have not (swords, stars, arrows, a lock): a part of DejaVu Sans, whose terms are in `DejaVu.txt`.
