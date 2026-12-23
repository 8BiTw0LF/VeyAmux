#!/usr/bin/env python3
"""Nexus 3 for the Retro theme: 8-bit (two pulses, a stepped triangle, shift-register noise) mixed with 16-bit (FM bells and
bass, soft strings, an echo). python3 chiptune.py original.wav out.wav"""
import sys, numpy as np, soundfile as sf
from synth import *; import nexus3 as N
ref, _ = sf.read(sys.argv[1]); n = len(ref); R = np.random.default_rng(9); S = N.S16; F = SR//60; z = np.zeros(1)
bufs = {k: np.zeros((n, 2), np.float32) for k in ('p1', 'p2', 'tri', 'drum', 'bell', 'fmb', 'str')}
vol15 = lambda e: np.floor(np.clip(e, 0, 1)*15+.5)/15                       # sixteen loudness steps, changed once a frame
def env(nn, a, d, s, hold):  # in frames
    k = np.arange(nn//F+1)/60; e = np.where(k < a, k/max(a, 1e-3), s+(1-s)*np.exp(-(k-a)/d)); e = np.where(k > hold/SR, e*np.exp(-(k-hold/SR)*16), e); return np.repeat(vol15(e), F)[:nn]
def drum8(kind):
    if kind == 'k': nn = int(.16*SR); t = np.arange(nn)/SR; return np.pad(tri4(230., 44., nn), 0)*env(nn, 0, .09, 0, nn)*1.0+lfsr(nn, 9000., False)*np.exp(-t*160)*.35
    if kind == 's': nn = int(.20*SR); return lfsr(nn, 14000., False)*env(nn, 0, .055, 0, nn)*.62+tri4(260., 120., nn)*env(nn, 0, .04, 0, nn)*.5
    if kind == 'h': nn = int(.05*SR); return lfsr(nn, 44000., False)*env(nn, 0, .018, 0, nn)*.36
    if kind == 'o': nn = int(.16*SR); return lfsr(nn, 40000., False)*env(nn, 0, .07, 0, nn)*.32
    nn = int(.05*SR); return lfsr(nn, 21000., True)*env(nn, 0, .02, 0, nn)*.3
D = {k: drum8(k) for k in 'kshot'}
def crush(x, bits=6, step=3): i = (np.arange(len(x))//step)*step; return np.round(x[np.minimum(i, len(x)-1)]*2**bits)/2**bits
t = np.arange(int(.32*SR))/SR; bigk = crush(np.tanh(2.2*np.sin(2*np.pi*np.cumsum(50+170*np.exp(-t*38))/SR)*np.exp(-t*9))); bigs = crush(np.tanh((filt(noise(len(t), 8), 700, 9000)*np.exp(-t*16)+np.sin(2*np.pi*190*t)*np.exp(-t*24)*.8)*1.5))
def tom(m): t = np.arange(int(.26*SR))/SR; return crush(np.sin(2*np.pi*np.cumsum(hz(m)*(1+1.2*np.exp(-t*24)))/SR)*np.exp(-t*11))
BELL = np.array([[3.5, 1.9, 5.], [1., .8, 2.6], [7., .6, 14.], [2., .30, 4.]]); BASS = np.array([[1., 2.4, 9.], [1., .9, 2.2], [2., 1.4, 16.], [1., .4, 5.]]); KEYS = np.array([[1., 1.1, 4.], [1., .7, 1.6], [14., .28, 9.], [1., .35, 2.5]])
def fmn(buf, ops, m, t0, l, g, pan=0., fb=.0): nn = int(l*SR)+2400; x = fm(hz(m), nn, ops, fb); r = np.minimum(1, (nn-np.arange(nn))/2400); add(buf, np.round(x*r*256)/256, t0, g, pan)
def lvl(b): return N.sec(b)
for b in range(N.BARS-3):
    s = N.sec(b); root, ns = N.CH[N.chord(b)]; full = s in ('full1', 'full2'); go = s in ('main1', 'main2', 'full1', 'full2'); soft = s in ('pause1', 'pause2')
    # drums: the small console's, the big one's under them when it is full
    if go or s == 'build' and b >= 20 or s == 'pause1' and b >= 72:
        pat = 'k.h.s.hkk.h.s.h.' if not full else 'k.hks.hhk.hks.oh'
        if soft: pat = 'k...h...k...h...' if b < 88 else 'k.h.s.h.k.h.s.h.'
        if b % 8 == 7 and not soft: pat = pat[:12]+'ssss' if full else pat[:12]+'s.ss'
        for q, c in enumerate(pat):
            if c != '.': add(bufs['drum'], D[c], N.at(b, q), .60 if c in 'ks' else .5, {'h': .2, 'o': -.2}.get(c, 0))
            if c == 'k' and (full or s == 'main2'): add(bufs['drum'], bigk, N.at(b, q), .42)
            if c == 's' and (full or s == 'main2'): add(bufs['drum'], bigs, N.at(b, q), .34)
        if b % 8 == 7 and full:
            for q, m in ((8, 57), (9, 55), (10, 52), (11, 50)): add(bufs['drum'], tom(m), N.at(b, q), .42, (q-9.5)*.3)
    elif s in ('intro', 'build', 'pause2') and b >= 8:
        for q in range(0, 16, 4): add(bufs['drum'], D['t' if q % 8 else 'h'], N.at(b, q), .32, .4*(-1)**(q//4))
    # bass: triangle in octaves; FM bass from the second part on
    low = root-12 if root-12 >= 33 else root
    if s != 'intro' or b >= 12:
        steps = [(q, low+(12 if q % 4 == 2 else 0), 1.7) for q in range(0, 16, 2)] if go or s == 'build' else [(0, low, 7), (8, low+7 if N.chord(b) == 'Dm' else low, 7)]
        for q, m, l in steps:
            nn = int(l*S*SR); x = tri4(hz(m), hz(m), nn); x[-200:] *= np.linspace(1, 0, 200); add(bufs['tri'], x, N.at(b, q), .56 if go else .44)
            if (s in ('main2',) or full) : fmn(bufs['fmb'], BASS, m, N.at(b, q), l*S*.9, .30, 0, .35)
    # second pulse: the chord as one very fast broken note (8-bit), or a bouncing figure
    if s != 'intro' or b >= 4:
        a = np.array([0, ns[1]-ns[0], ns[2]-ns[0], 12], float); g = dict(intro=.10, build=.15, main1=.19, main2=.17, pause1=.10, full1=.17, pause2=.09, full2=.17, end=.13)[s]
        for q in ((0, 3, 6, 8, 11, 14) if go else range(0, 16, 4) if s != 'pause1' else (0, 8)):
            l = {0: 2.6, 3: 2.6, 6: 1.7, 8: 2.6, 11: 2.6, 14: 1.7}[q] if go else 3.4 if s != 'pause1' else 7; nn = int(l*S*SR); add(bufs['p2'], pulse(hz(ns[0]+12), nn, .125, .25, 0., 1., 0, a, F*(2 if not soft else 4))*env(nn, 0, .22, .35, nn-2*F), N.at(b, q), g, .35)
    # 16-bit: bells in the quiet parts, electric piano chords, strings
    if soft or s in ('intro', 'end') and b >= 8:
        sq = (ns[0]+12, ns[1]+12, ns[2]+12, ns[0]+24, ns[2]+12, ns[1]+12, ns[2]+12, ns[1]+12)
        for q in range(0, 16, 2): fmn(bufs['bell'], BELL, sq[q//2], N.at(b, q), .5, .135 if soft else .10, .5*(-1)**(q//2))
    if s in ('pause1', 'pause2', 'main2', 'end'):
        for q in (0, 6, 12) if s == 'main2' else (0,):
            for m in ns: fmn(bufs['bell'], KEYS, m+(12 if s == 'main2' else 0), N.at(b, q), (4 if s == 'main2' else 14)*S, .085, -.2)
    if s in ('pause1', 'pause2', 'full1', 'full2', 'end') or s == 'main2' and b >= 48:
        nn = int(N.BAR*SR)+4800
        for m in ns: x = saws(hz(m+12), nn, np.array([.9955, 1.0045]), R.random(2), hz(m+12), 1); x = filt(x, 200, 3200, 1)*adsr(nn, .10, 1, .9, .1, nn-4800)[:, None]; add(bufs['str'], np.round(x*96)/96, N.at(b), .085)
    if s == 'build' and b >= 22 or b in (95, 151, 39):   # a climbing run into the next part
        for q in range(16): m = 50+[0, 3, 5, 7, 10, 12, 15, 17, 19, 22, 24, 27, 29, 31, 34, 36][q]; nn = int(S*.9*SR); add(bufs['p2'], pulse(hz(m), nn, .25, .25, 0., 1., 0, z, F)*env(nn, 0, .1, .3, nn-F), N.at(b, q), .12, -.3)
# the theme on the first pulse: thin and nasal, wider when it is full, with a late vibrato; FM doubles it in the big parts
prev = None
for b, q, l, m in N.lead():
    s = N.sec(b); up = 12; d = l*S; nn = int(d*SR*.97); t0 = N.at(b, q); duty = dict(intro=.5, build=.25, main1=.25, main2=.5, pause1=.5, full1=.25, pause2=.5, full2=.25, end=.5)[s]; g = dict(intro=.17, build=.20, main1=.26, main2=.25, pause1=.20, full1=.25, pause2=.20, full2=.25, end=.20)[s]
    x = pulse(hz(m+up), nn, duty, duty, .28, 5.8, 11000, z, F)*env(nn, 0, .5, .55, nn-2*F); add(bufs['p1'], x, t0, g, -.12)
    if l >= 4 and s in ('main1', 'main2', 'full1', 'full2') and prev and prev != m: k = int(2*F); add(bufs['p1'], pulse(hz(prev+up+(m-prev)/2), k, duty, duty, 0., 1., 0, z, F), t0-k/SR, g*.55, -.12)   # a quick slide up to it
    if s in ('main2', 'full1', 'full2'): fmn(bufs['bell'], KEYS, m+up, t0, d*.95, .20, .2); 
    if s in ('full1', 'full2'): x = pulse(hz(m+up+(3 if (m % 12) in (2, 4, 9, 7) else 4)), nn, .125, .125, .2, 5.8, 11000, z, F)*env(nn, 0, .4, .4, nn-2*F); add(bufs['p2'], x, t0, .085, .3)   # a third above
    if s in ('pause1', 'pause2'): fmn(bufs['bell'], BELL, m+up, t0, d+.4, .17, 0)
    prev = m
B = bufs; wet16 = B['bell']+B['str']*.6; e1 = echo(B['p1'], 3*S, .42, 3400, 400); e2 = echo(wet16, 3*S, .46, 3600, 300)
mix = B['p1']+e1*.30+B['p2']*.9+B['tri']*.9+B['drum']*.95+B['fmb']+wet16+e2*.34+reverb(wet16+B['p1']*.2, 1.3, .015, 300, 5500, 4)*.16
finish(np.tanh(filt(mix, 30)*.9), ref, sys.argv[2], .55, .45)
