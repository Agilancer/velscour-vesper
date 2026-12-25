# L'Abbaye des Morts: plain C on SDL 2. It knows game controllers by itself.
src nevat/abbayedesmorts-gpl c971eb008f4eec43100e3474512c5b625fef02a9
compile abbaye '-DDATADIR="\"share\""' "mixer image" src/*.c
share data graphics sounds; python3 "$R/shelf/abbaye/title.py" "$O/share/graphics"; licence COPYING ReadMe.md
