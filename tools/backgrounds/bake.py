#!/usr/bin/env python3
"""VeyAmux: makes the start screens' pictures (assets/themes) from render.cpp's output and a font.
  g++ -O3 -march=native -ffast-math -std=c++20 -pthread render.cpp -o render
  ./render retro 1920 1080 64 retro.f32; ./render inferno 1920 1080 56 inferno.f32
  g++ -O3 -march=native -ffast-math -std=c++20 -pthread vice.cpp -o vice; python3 signs.py DejaVuSans-Bold.ttf signs.bin
  ./vice 1920 1080 176 signs.bin vice.f32
  python3 bake.py retro.f32 inferno.f32 NotoSansCJK-Bold.ttc ../../assets/themes vice.f32
Needs numpy, opencv-python-headless and pillow."""
import sys, numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont
W, H = 1920, 1080
retro, inferno, font, out, vice = sys.argv[1:6]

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
jpg('retro-plate.jpg', aces(A*.92)**(1/2.2), 97)
led = clean(np.repeat(a[..., 3:4], 3, 2), a, .8)[..., 0]; tv = clean(np.repeat(a[..., 4:5], 3, 2), a, .5)[..., 0]
jpg('retro-light.jpg', np.dstack([np.sqrt(np.clip(led/2.2, 0, 1)), np.sqrt(np.clip(tv/np.percentile(tv, 99.5), 0, 1)), 0*led]), 95)

# ---- Inferno: R lit by the lava (with the hall's haze), G by the fire bowls, B where the lava is
a = load(inferno); m = np.clip(a[..., 10], 0, 1)
A = clean(a[..., :3], a, .30) @ Y; B = clean(a[..., 3:6], a, .30) @ Y; z = a[..., 9]
fog = 1-np.exp(-z*.012); far = a[..., 9] > 80
A = np.where(m > .02, A*0, A); A = A*(1-fog)+.115*fog; A = np.where(far, 2.2, A)
glow = cv2.GaussianBlur(np.where(far, 1., 0).astype(np.float32), (0, 0), 60)*1.4+cv2.GaussianBlur(np.where(far, 1., 0).astype(np.float32), (0, 0), 190)*2.2
A = A+glow+cv2.GaussianBlur(m*np.exp(-z*.02), (0, 0), 45)*.10
jpg('inferno-light.jpg', np.dstack([np.sqrt(np.clip(A/1.2, 0, 1)), np.sqrt(np.clip(B/1.2, 0, 1)), m]), 90)

# ---- Vice: the street, what each colour of sign adds to it, the palms in two layers, and their cover
a = np.fromfile(vice, np.float32).reshape(H, W, 22)
g = np.concatenate([np.zeros((H, W, 6), np.float32), a[..., 15:18], a[..., 18:19], a[..., 14:15], a[..., 19:22]], 2)   # (as clean() wants it)
st = clean(a[..., :3], g, .22, 3); sg = clean(a[..., 3:6], g, .30, 3); sky = a[..., 14:15]
st = np.where(sky > .98, a[..., :3], st)
fog = np.where(sky > .5, 0, 1-np.exp(-a[..., 18:19]*.006)); st = st*(1-fog)+np.array([.20, .075, .235], np.float32)*fog; sg = sg*(1-fog)   # rain in the air, lit by the town
def bloom(c, low):
    b = cv2.resize(np.maximum(c-low, 0).astype(np.float32), (W//4, H//4), interpolation=cv2.INTER_AREA); o = c+cv2.GaussianBlur(np.maximum(c-low, 0).astype(np.float32), (0, 0), 3.5)*.24
    for s, k in ((3.5, .20), (11, .15), (32, .08)): o = o+cv2.resize(cv2.GaussianBlur(b, (0, 0), s), (W, H), interpolation=cv2.INTER_LINEAR)*k
    return o
cube = lambda c: np.clip(c/4, 0, 1)**(1/3)
jpg('vice-street.jpg', cube(bloom(st, 1.2)), 91); jpg('vice-signs.jpg', cube(bloom(sg, .8)), 90)
def layer(c, cov):                                    # single hot samples out, nothing where there is no palm
    m = cv2.medianBlur(c.astype(np.float32), 3); return np.where(c.sum(2, keepdims=True) > m.sum(2, keepdims=True)*2.2+.15, m, c)*(cov > 0)
jpg('vice-palms0.jpg', cube(layer(a[..., 6:9], a[..., 9:10])), 88); jpg('vice-palms1.jpg', cube(layer(a[..., 10:13], a[..., 13:14])), 88)
jpg('vice-cover.jpg', np.dstack([a[..., 9], a[..., 13], sky[..., 0]]), 90)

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

# ---- Code: 64 characters as a distance field (sharp at every size, and its glow comes from the same reading): katakana,
# figures and a few signs, all mirrored, from Noto Sans CJK JP (SIL OFL 1.1)
chars = 'アイウエオカキケコサシスセソタツテトナニヌネノハヒフホマミムメモヤヨラリルレワヲン日0123456789Z:・=*+-<>:"'
chars = (chars+'ミリスホ7845')[:64]; assert len(chars) == 64; S, up = 64, 4
atlas = np.zeros((S*8, S*8), np.uint8); f = ImageFont.truetype(font, 56*up, index=0)
for i, ch in enumerate(chars):
    im = Image.new('L', (S*up, S*up)); dr = ImageDraw.Draw(im); b = f.getbbox(ch); wide = ch.isdigit() or ch == 'Z'
    dr.text(((S*up-b[2]-b[0])/2, (S*up-56*up*1.448)/2+1*up), ch, 255, font=f)
    a = np.array(im)[:, ::-1]                                                   # mirrored
    if wide: a = cv2.warpAffine(a, np.float32([[1.28, 0, S*up*(1-1.28)/2], [0, 1, 0]]), (S*up, S*up))   # figures as wide as the kana
    g = (a > 127).astype(np.uint8); assert g.any() and not (g[0].any() or g[-1].any() or g[:, 0].any() or g[:, -1].any()), ch
    d = cv2.distanceTransform(g, cv2.DIST_L2, 5)-cv2.distanceTransform(1-g, cv2.DIST_L2, 5)
    d = cv2.resize(d.astype(np.float32), (S, S), interpolation=cv2.INTER_AREA)/up; atlas[i//8*S:i//8*S+S, i % 8*S:i % 8*S+S] = np.clip(128+d*9, 0, 255)
cv2.imwrite(f'{out}/code-glyphs.png', atlas)
