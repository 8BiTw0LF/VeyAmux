#!/usr/bin/env python3
"""Nexus 3 for the Code theme: cyberpunk. python3 cyberpunk.py original.wav out.wav"""
import sys, numpy as np, soundfile as sf
from synth import *; import nexus3 as N
ref, _ = sf.read(sys.argv[1]); n = len(ref); R = np.random.default_rng(5); bufs = {k: np.zeros((n, 2), np.float32) for k in ('bass', 'pad', 'arp', 'lead', 'drum', 'snare', 'fx')}; S = N.S16
def level(b):   # how much is going on: 0..3
    s = N.sec(b); return dict(intro=0, build=1, main1=2, main2=3, pause1=2, full1=3, pause2=1 if b < 144 else 2, full2=3, end=1 if b < 184 else 0)[s]
# drums
k_n = int(.42*SR); t = np.arange(k_n)/SR; kick = np.tanh(2.6*np.sin(2*np.pi*np.cumsum(47+210*np.exp(-t*42))/SR)*np.exp(-t*7.5))*.9+filt(noise(k_n, 1), 2500)*np.exp(-t*420)*.5
s_n = int(.5*SR); t = np.arange(s_n)/SR; sn = filt(noise(s_n, 2), 900, 9000)*np.exp(-t*17)*1.1+np.sin(2*np.pi*np.cumsum(182+90*np.exp(-t*50))/SR)*np.exp(-t*21)*.9; sn = np.tanh(sn*1.8)*.8
h_n = int(.09*SR); t = np.arange(h_n)/SR; hat = filt(noise(h_n, 3)+.7*np.sign(np.sin(2*np.pi*5311*t)*np.sin(2*np.pi*3767*t)), 7000)*np.exp(-t*75); o_n = int(.28*SR); t2 = np.arange(o_n)/SR; ohat = filt(noise(o_n, 4)+.6*np.sign(np.sin(2*np.pi*6121*t2)*np.sin(2*np.pi*4177*t2)), 6500)*np.exp(-t2*15)
m_n = int(.3*SR); t = np.arange(m_n)/SR; metal = np.sin(2*np.pi*417*t+5*np.exp(-t*20)*np.sin(2*np.pi*1163*t))*np.exp(-t*16)
pump = np.ones(n)
def duck(t0, depth, rel=.26):
    i = int(t0*SR); m = min(int(rel*SR), n-i)
    if m > 0: pump[i:i+m] = np.minimum(pump[i:i+m], 1-depth*(1-np.linspace(0, 1, m)**1.4))
for b in range(N.BARS):
    L = level(b); s = N.sec(b); full = s in ('full1', 'full2', 'main2'); fill = b % 8 == 7
    if L >= 2 or s == 'build' and b >= 20:
        for st4 in ((0, 4, 8, 12) if full else (0, 6, 10) if s == 'main1' else (0, 10)):
            if fill and st4 >= 12: continue
            add(bufs['drum'], kick, N.at(b, st4), .95); duck(N.at(b, st4), .62)
    if L >= 2:
        for q in (4, 12): add(bufs['snare'], sn, N.at(b, q), .62)
        if fill:
            for q, g in ((13, .3), (14, .42), (15, .55)): add(bufs['snare'], sn, N.at(b, q), g)
        for q in range(0, 16, 1 if full else 2):
            if q % 4 == 2: add(bufs['drum'], ohat, N.at(b, q), .22, .25)
            else: add(bufs['drum'], hat, N.at(b, q), .20 if q % 2 == 0 else .11+.05*R.random(), -.3 if q % 4 else .3)
    elif L == 1:
        for q in range(0, 16, 2): add(bufs['drum'], hat, N.at(b, q), .10+.05*(q % 4 == 2), .4*(-1)**(q//2))
        if s == 'build':
            for q in ((4, 12) if b < 22 else range(0, 16, 2 if b == 22 else 1)): add(bufs['snare'], sn, N.at(b, q), .16+.02*q)
    if L >= 2:
        for q in ((3, 11) if b % 2 else (7, 14)): add(bufs['fx'], metal, N.at(b, q), .13, .6 if q % 3 else -.6)
# bass: a driving sixteenth line, dirty; long and beating in the quiet parts
for b in range(8, N.BARS-3):
    root = N.CH[N.chord(b)][0]-12; root += 12 if root < 33 else 0; L = level(b); s = N.sec(b)
    if L >= 2:
        for q in range(16):
            if q % 4 == 0 and s != 'pause1': g = .75
            else: g = 1
            m = root+(12 if q in (3, 6, 11, 14) else 0)+(7 if q == 15 and b % 2 else 0); ln = int(S*.92*SR); nn = ln+int(.03*SR)
            x = saws(hz(m), nn, np.array([.996, 1.004]), R.random(2), hz(m), 1); x = x+st(np.sign(np.sin(2*np.pi*hz(m)*np.arange(nn)/SR)))*.35
            t = np.arange(nn)/SR; op = 260+(1500 if s in ('full1', 'full2') else 1000)*(.55+.45*np.sin(2*np.pi*(b*16+q)/64.))*np.exp(-t*(15 if q % 2 else 10)); x = np.tanh(svf(x, op, .55, 0)*2.6)*adsr(nn, .002, .3, .75, .02, ln)[:, None]; add(bufs['bass'], x, N.at(b, q), .42*g)
            if q % 2 == 0: add(bufs['bass'], np.sin(2*np.pi*hz(m if m < 45 else m-12)*t)*adsr(nn, .003, .5, .9, .03, ln), N.at(b, q), .30)
    else:
        ln = int(N.BAR*SR); x = saws(hz(root), ln+4000, np.array([.992, 1., 1.0085]), R.random(3), hz(root), 1); t = np.arange(len(x))/SR; x = np.tanh(svf(x, 240+220*(1+np.sin(2*np.pi*t/N.BAR*1.5+b)), .4, 0)*1.9)*adsr(len(x), .08, 1, .9, .08, ln)[:, None]; add(bufs['bass'], x, N.at(b), .30*(b >= 8 and min(1, (b-7)/6)))
# pads: wide saws, chopped into sixteenths when it drives
gate = np.array([1, .15, .8, .9, .1, 1, .2, .8, 1, .15, .8, .9, .1, 1, .7, .3])
for b in range(N.BARS-2):
    L = level(b); s = N.sec(b); ln = int(N.BAR*SR); nn = ln+int(.25*SR); op = dict(intro=500+90*b, build=1500+230*(b-16), main1=2100, main2=2900, pause1=1900+30*(b-64), full1=3900, pause2=900+80*(b-128), full2=4200, end=2600-190*(b-176))[s]
    x = np.zeros((nn, 2))
    for m in N.CH[N.chord(b)][1]: x += saws(hz(m), nn, np.array([.9895, .9945, .998, 1.0025, 1.006, 1.011]), R.random(6), hz(m), 1)
    x = svf(x, np.full(nn, float(op)), .15, 0)*adsr(nn, .12 if L < 2 else .02, 1, .95, .25, ln)[:, None]
    if L >= 2 and s != 'pause1': e = np.repeat(gate, int(S*SR)+1)[:nn]; e = np.pad(e, (0, nn-len(e)), 'edge'); x *= filt(e, None, 60, 1)[:, None]
    add(bufs['pad'], x, N.at(b), .17 if L >= 2 else .20)
# arpeggio, its filter opening and closing over eight bars
for b in range(8, N.BARS-5):
    s = N.sec(b); ns = N.CH[N.chord(b)][1]; seq = [ns[0]+12, ns[1]+12, ns[2]+12, ns[0]+24, ns[2]+12, ns[1]+12]
    for q in range(16):
        if s in ('intro', 'end') and q % 2: continue
        m = seq[(q+b*4) % 6]+(12 if q % 8 == 7 else 0); nn = int(.2*SR); t = np.arange(nn)/SR; x = st(pulse(hz(m), nn, .3, .22, 0., 1., 0, np.zeros(1), 480)); c = 500+(2600 if level(b) >= 2 else 1300)*(.5-.5*np.cos(2*np.pi*(b*16+q)/128)); x = svf(x, c*(1+2.2*np.exp(-t*24)), .62, 0)*(np.exp(-t*15)*np.minimum(1, t*900))[:, None]; add(bufs['arp'], x, N.at(b, q), .13, .55*(-1)**q)
# the theme: a singing, slightly dirty lead that slides from note to note
prev = None
for b, q, l, m in N.lead():
    s = N.sec(b); L = level(b); up = 12 if s in ('main2', 'full1', 'full2') else 0; ln = int(l*S*SR); nn = ln+int(.22*SR); t0 = N.at(b, q); f = hz(m+up); gf = hz(prev+up) if prev else f; prev = m
    x = saws(f, nn, np.array([.994, 1., 1.0062]), R.random(3), gf, int(.055*SR)); t = np.arange(nn)/SR; vib = 1+.0035*np.sin(2*np.pi*5.4*t)*np.minimum(1, np.maximum(0, t-.25)*4); idx = np.cumsum(vib); idx = np.minimum(idx, nn-1); x = np.column_stack([np.interp(idx, np.arange(nn), x[:, c]) for c in (0, 1)])
    x = x+.5*st(pulse(f, nn, .5, .5, .06, 5.4, 12000, np.zeros(1), 480)); x = np.tanh(svf(x, 1500+3600*np.exp(-t*2.6)+(1600 if L == 3 else 500), .32, 0)*1.7)*adsr(nn, .012, .5, .78, .16, ln)[:, None]; add(bufs['lead'], x, t0, dict(intro=.20, build=.22, main1=.29, main2=.30, pause1=.32, full1=.30, pause2=.32, full2=.31, end=.28)[s])
# risers and falls before and on the big entries
for b in (24, 40, 96, 152):
    nn = int(4*N.BAR*SR); t = np.linspace(0, 1, nn); add(bufs['fx'], svf(st(noise(nn, b)), 300+9000*t**2.5, .5, 1)*(t**2.2)[:, None], N.at(b-4), .20)
    nn = int(3.5*SR); t = np.arange(nn)/SR; add(bufs['fx'], svf(st(noise(nn, b+1)), 7000*np.exp(-t*1.1)+300, .1, 0)*np.exp(-t*1.3)[:, None], N.at(b), .34); add(bufs['fx'], np.tanh(2*np.sin(2*np.pi*np.cumsum(34+55*np.exp(-t*3))/SR))*np.exp(-t*1.2), N.at(b), .42)
P = pump[:, None]; B = bufs
import gc
gated = reverb(B['snare'], .55, .004, 300, 6500, 3); wet = reverb(B['lead']*.55+B['arp']*.7+B['pad']*.5+B['fx']*.6, 3.2, .03, 250, 6000, 7); e3 = echo(B['lead'], 3*S*1.0, .42, 4200, 350); ea = echo(B['arp'], 3*S, .5, 5000, 500)
mix = B['drum']+B['snare']*.8+gated*.42+B['bass']*(.35+.65*P)+(B['pad']*1.0+B['arp']*.9+ea*.42)*(.25+.75*P)+B['lead']*.95+e3*.30+wet*.34*(.4+.6*P)+B['fx']*.7
mix = np.tanh(filt(mix, 28)*.95)
finish(mix, ref, sys.argv[2], .5, .75)
