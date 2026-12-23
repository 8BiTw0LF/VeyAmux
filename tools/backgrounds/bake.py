#!/usr/bin/env python3
"""VeyAmux: makes the start screens' pictures (assets/themes) from render.cpp's output and a font.
  g++ -O3 -march=native -ffast-math -std=c++20 -pthread render.cpp -o render
  ./render retro 1920 1080 64 retro.f32; ./render inferno 1920 1080 56 inferno.f32
  python3 bake.py retro.f32 inferno.f32 DejaVuSansMono-Bold.ttf ../../assets/themes
Needs numpy, opencv-python-headless and pillow."""
import sys, numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
W, H = 1920, 1080
retro, inferno, font, out = sys.argv[1:5]

def load(p): return np.fromfile(p, np.float32).reshape(H, W, 14)
def clean(c, a, sig, iters=5):
    """Edge-stopping a-trous filter: the light is smoothed, never across an edge of shape or distance."""
    n, z, al = a[..., 6:9], a[..., 9:10], a[..., 11:14]; n = n/np.maximum(np.linalg.norm(n, axis=2, keepdims=True), 1e-4)
    k = [1/16, 1/4, 3/8, 1/4, 1/16]; c = c.astype(np.float32)
    # single hot samples first
    m = cv2.medianBlur(c, 3); lum = c.sum(2, keepdims=True); ml = m.sum(2, keepdims=True); c = np.where(lum > ml * 2.0 + .02, m, c)
    for it in range(iters):
        s = 1 << it; acc = np.zeros_like(c); ws = np.zeros((H, W, 1), np.float32); l0 = np.sqrt(np.maximum(c.sum(2, keepdims=True), 0))
        l0b = cv2.GaussianBlur(l0, (0, 0), 1.2)[..., None]
        for j in range(5):
            for i in range(5):
                M = np.float32([[1, 0, (i-2)*s], [0, 1, (j-2)*s]])
                sh = lambda x: cv2.warpAffine(x, M, (W, H), flags=cv2.INTER_NEAREST, borderMode=cv2.BORDER_REPLICATE).reshape(H, W, -1)
                w = k[i]*k[j]*np.maximum((n*sh(n)).sum(2, keepdims=True), 0)**48*np.exp(-np.abs(z-sh(z))/(.012*z*s+.01))*np.exp(-np.abs(l0b-sh(l0b))/(sig/(it+1)+1e-3))*np.exp(-np.abs(al-sh(al)).sum(2, keepdims=True)*14)
                acc += w*sh(c); ws += w
        c = acc/np.maximum(ws, 1e-6)
    return c
def aces(c): return np.clip(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14), 0, 1)
def jpg(name, rgb, q=90): cv2.imwrite(f'{out}/{name}', np.clip(rgb[..., ::-1]*255+.5, 0, 255).astype(np.uint8), [cv2.IMWRITE_JPEG_QUALITY, q, cv2.IMWRITE_JPEG_SAMPLING_FACTOR, cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444, cv2.IMWRITE_JPEG_OPTIMIZE, 1])
Y = np.array([.2126, .7152, .0722], np.float32)

# ---- Retro: the plastic in the window's light; R the power light, G the television, apart
a = load(retro); A = clean(a[..., :3], a, .35, 4)
jpg('retro-plate.jpg', aces(A*.92)**(1/2.2), 88)
led = clean(np.repeat(a[..., 3:4], 3, 2), a, .8)[..., 0]; tv = clean(np.repeat(a[..., 4:5], 3, 2), a, .5)[..., 0]
jpg('retro-light.jpg', np.dstack([np.sqrt(np.clip(led/2.2, 0, 1)), np.sqrt(np.clip(tv/np.percentile(tv, 99.5), 0, 1)), 0*led]), 88)

# ---- Inferno: R lit by the lava (with the hall's haze), G by the fire bowls, B where the lava is
a = load(inferno); m = np.clip(a[..., 10], 0, 1)
A = clean(a[..., :3], a, .30) @ Y; B = clean(a[..., 3:6], a, .30) @ Y; z = a[..., 9]
fog = 1-np.exp(-z*.012); far = a[..., 9] > 80
A = np.where(m > .02, A*0, A); A = A*(1-fog)+.115*fog; A = np.where(far, 2.2, A)
glow = cv2.GaussianBlur(np.where(far, 1., 0).astype(np.float32), (0, 0), 60)*1.4+cv2.GaussianBlur(np.where(far, 1., 0).astype(np.float32), (0, 0), 190)*2.2
A = A+glow+cv2.GaussianBlur(m*np.exp(-z*.02), (0, 0), 45)*.10
jpg('inferno-light.jpg', np.dstack([np.sqrt(np.clip(A/1.2, 0, 1)), np.sqrt(np.clip(B/1.2, 0, 1)), m]), 90)

# ---- tileable noise for the lava: R cracks between plates, G and B soft noise
N = 256; rng = np.random.default_rng(7)
def soft(cells):
    v = np.zeros((N, N)); amp = 1
    while cells <= 64:
        g = rng.random((cells, cells)); g = np.tile(g, (3, 3)); v += amp*cv2.resize(g, (N*3, N*3), interpolation=cv2.INTER_CUBIC)[N:2*N, N:2*N]; amp *= .5; cells *= 2
    return (v-v.min())/(v.max()-v.min())
pts = rng.random((34, 2))*N; yy, xx = np.mgrid[0:N, 0:N]; w1, w2 = soft(4), soft(4); xx = xx+(w1-.5)*34; yy = yy+(w2-.5)*34
d = np.stack([np.hypot((xx-p[0]+N/2) % N-N/2, (yy-p[1]+N/2) % N-N/2) for p in pts]); d.sort(0)
crack = np.exp(-(d[1]-d[0])/5.5)
cv2.imwrite(f'{out}/noise.png', (np.dstack([soft(8), soft(4), crack])*255).astype(np.uint8))

# ---- Code: 64 characters as a distance field (sharp at every size, and its glow comes from the same reading)
chars = '0123456789ABCDEFGHKLMNPRSTUVXYZ<>{}[]()/\\|=+-*#$%&;:?!@^~_"abdefgw'[:64]; S, up = 64, 4
atlas = np.zeros((S*8, S*8), np.uint8); f = ImageFont.truetype(font, int(50*up))
for i, ch in enumerate(chars):
    im = Image.new('L', (S*up, S*up)); dr = ImageDraw.Draw(im); b = dr.textbbox((0, 0), ch, font=f); dr.text(((S*up-b[2]-b[0])/2, 5*up), ch, 255, font=f)
    g = (np.array(im) > 127).astype(np.uint8); d = cv2.distanceTransform(g, cv2.DIST_L2, 5)-cv2.distanceTransform(1-g, cv2.DIST_L2, 5)
    d = cv2.resize(d.astype(np.float32), (S, S), interpolation=cv2.INTER_AREA)/up; atlas[i//8*S:i//8*S+S, i % 8*S:i % 8*S+S] = np.clip(128+d*9, 0, 255)
cv2.imwrite(f'{out}/code-glyphs.png', atlas)
