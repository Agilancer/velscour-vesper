#!/bin/bash
# tools/film.sh <out.png> <frames> <seconds between> [columns]: what the desk's screen shows, frame by frame, on one sheet
O=$1 N=$2 W=$3 C=${4:-4}; T=$(mktemp -d); for i in $(seq 1 "$N"); do "$(dirname "$0")/desk.sh" shot "$T/$(printf %03d "$i").png"; sleep "$W"; done
python3 - "$T" "$O" "$C" <<'P'
import sys,glob; from PIL import Image
f=sorted(glob.glob(sys.argv[1]+'/*.png')); c=int(sys.argv[3]); w,h=480,270; o=Image.new('RGB',(w*c,h*((len(f)+c-1)//c)))
for i,p in enumerate(f): o.paste(Image.open(p).convert('RGB').resize((w,h),Image.LANCZOS),(i%c*w,i//c*h))
o.save(sys.argv[2])
P
rm -rf "$T"
