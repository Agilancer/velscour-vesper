// large opaque pictures at 16 bits a dot (part of renderergl1/tr_image.c): half the memory and half of what a Pi's graphics chip has to read. Dithered by a 4 x 4 pattern, so that nothing is seen of it
#ifndef GL_RGB565
#define GL_RGB565 0x8D62
#endif
static void VV_Tex16( int level, int w, int h, const byte *p ) {
	static const byte t[16] = { 8, 136, 40, 168, 200, 72, 232, 104, 56, 184, 24, 152, 248, 120, 216, 88 }; static int inside; int x, y; unsigned short *o = ri.Hunk_AllocateTempMemory( ( w + 1 & ~1 ) * h * 2 ), *q = o;
	if ( !inside ) inside = strstr( glConfig.extensions_string, "GL_ARB_ES2_compatibility" ) ? GL_RGB565 : GL_RGB5;
	for ( y = 0; y < h; y++, q += w & 1 ) for ( x = 0; x < w; x++, p += 4 ) { int d = t[( y & 3 ) * 4 + ( x & 3 )]; *q++ = ( p[0] * 31 + d ) / 255 << 11 | ( p[1] * 63 + d ) / 255 << 5 | ( p[2] * 31 + d ) / 255; }
	qglTexImage2D( GL_TEXTURE_2D, level, inside, w, h, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5, o );
	ri.Hunk_FreeTempMemory( o ); }
