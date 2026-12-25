# Dave Gnukem: C++ on SDL 2; its pictures, levels and sounds are in a place of their own.
src davidjoffe/dave_gnukem fbda206d0aac575146b01179330484ccf1569aab
for f in 'g_pFont2->GetImage()' g_pFont8x8; do swap src/game.cpp "GraphDrawString( pVisBack, $f, 12, 4, (unsigned char*)szBufFPS );" ';'; done      # (how many pictures a second: for its makers)
swap src/game.cpp '					iEscape = 1;
					break;
				}
			}// while (pollevents)' '					exit(0);
				}
			}// while (pollevents)'      # (told to end, it brought its menu)
compile gnukem '-DDATA_DIR="\"share/\"" -DVERSION="\"1.0.3\"" -Isrc' mixer $(sed -n '/^OBJ = /,/^ *$/p' Makefile | grep -oE 'src/[^ ]*\.o' | sed 's/\.o$/.cpp/')
src davidjoffe/gnukem_data b50a69cbe864f6f8e30c82d719f7e46c57d9ad38 data; rm -rf .git*; mkdir -p "$O/share"; cp -R . "$O/share/"; licence "$W/src/COPYING" "$W/src/MIT-LICENSE.txt" README.md
