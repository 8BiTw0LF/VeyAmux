#!/usr/bin/env python3
"""VeyAmux: the Vice street's neon signs as pictures of their tubes. python3 signs.py <font.ttf> <signs.bin>"""
import sys, struct, numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
f = ImageFont.truetype(sys.argv[1], 300); out = []
for word in ('HOTEL', 'OCEAN', 'ARCADE', 'CLUB', 'DINER', 'MIAMI'):
    S = 300; w, h = S+70, S*len(word)*92//100+110; im = Image.new('L', (w, h)); d = ImageDraw.Draw(im)
    for i, ch in enumerate(word):
        b = d.textbbox((0, 0), ch, font=f); d.text((w/2-(b[0]+b[2])/2, 55+(i+.5)*S*.92-(b[1]+b[3])/2), ch, 255, font=f)
    g = (np.array(im) > 127).astype(np.uint8); inside = cv2.distanceTransform(g, cv2.DIST_L2, 5)
    tube = np.clip(1.6-np.abs(inside-10)/6, 0, 1)*(g > 0)                      # the letter drawn by one tube along its edge
    yy, xx = np.mgrid[0:h, 0:w]; r = 60; dx = np.maximum(np.abs(xx-w/2)-(w/2-22-r), 0); dy = np.maximum(np.abs(yy-h/2)-(h/2-22-r), 0)
    frame = np.clip(1.6-np.abs(np.hypot(dx, dy)-r)/5, 0, 1)*((np.abs(xx-w/2) < w/2-10) & (np.abs(yy-h/2) < h/2-10))*((dx > 0) | (dy > 0))
    out.append((np.clip(np.maximum(tube, frame*.75), 0, 1)*255).astype(np.uint8))
with open(sys.argv[2], 'wb') as o:
    o.write(struct.pack('<i', len(out)))
    for a in out: o.write(struct.pack('<ii', a.shape[1], a.shape[0])); o.write(a.tobytes())
