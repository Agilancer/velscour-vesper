# OpenGL ES 2 by name, for a game that links with it (gles.c); say with=gles in its `about`
gles() {
  sed -n 's/^GL_APICALL.*GL_APIENTRY *\(gl[A-Z][A-Za-z0-9]*\) *(.*/G(\1)/p' "$LIBS/include/SDL2/SDL_opengles2_gl2.h" | sort -u >"$W/gls.h"; [ "$(wc -l <"$W/gls.h")" -gt 140 ]
  cc $FLAGS -DGLS="\"$W/gls.h\"" -c "$R/shelf/gles/gles.c" -o "$W/gles.o"; export EXTRA="${EXTRA:-} $W/gles.o"; }
