#!/usr/bin/env python3
"""tools/sheet.py <out.png> <columns> <width> <picture> ...: pictures side by side"""
import sys; from PIL import Image
o, c, w, f = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4:]; h = w * 9 // 16; s = Image.new('RGB', (w * c, h * ((len(f) + c - 1) // c)))
for i, p in enumerate(f): s.paste(Image.open(p).convert('RGB').resize((w, h), Image.LANCZOS), (i % c * w, i // c * h))
s.save(o)
