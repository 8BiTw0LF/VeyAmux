#!/usr/bin/env python3
"""Nexus 3 for the Inferno theme: an orchestra with choir, organ and harpsichord. Needs fluidsynth and FluidR3_GM.sf2 (MIT).
python3 classical.py original.wav out.wav"""
import sys, os, subprocess, tempfile, numpy as np, soundfile as sf, pretty_midi as pm
from synth import *; import nexus3 as N
SF2 = os.environ.get('SF2', '/usr/share/sounds/sf2/FluidR3_GM.sf2'); ref, _ = sf.read(sys.argv[1]); n = len(ref); R = np.random.default_rng(11)
P = dict(harpsi=6, organ=19, violin=40, cello=42, trem=44, pizz=45, harp=46, timp=47, strings=48, slow=49, choir=52, trumpet=56, trombone=57, horn=60, oboe=68, flute=73, bell=14, basses=43)
notes = {k: [] for k in list(P)+['kit']}
def play(i, t, l, m, v, human=.006): t += R.normal(0, human) if human else 0; notes[i].append(pm.Note(int(np.clip(v+R.normal(0, 2), 8, 124)), int(m), max(0, t), max(.03, t+l)))
def bar(i, b, m, v, bars=1, start=0, over=.12): play(i, N.at(b, start), bars*N.BAR-start*N.S16+over, m, v, .01)
def swell(b, a, e, lo, hi): return lo+(hi-lo)*np.clip((b-a)/max(1, e-a), 0, 1)
for b in range(N.BARS-2):
    s = N.sec(b); root, ns = N.CH[N.chord(b)]; low = root-12; same = b > 0 and N.chord(b-1) == N.chord(b)
    big = s in ('full1', 'full2')
    # what lies underneath
    if s == 'intro':
        bar('basses', b, 38, swell(b, 0, 16, 46, 70)); bar('trem', b, 50, swell(b, 0, 16, 34, 62))
        if b >= 4: bar('choir', b, 62 if b % 4 < 2 else 60, swell(b, 4, 16, 34, 58)); bar('choir', b, 57, swell(b, 4, 16, 34, 58))
        if b % 4 == 0: play('bell', N.at(b), 4, 50, 54+b)
        if b >= 8:
            for q, m in zip(range(0, 16, 2), (50, 57, 62, 65, 69, 65, 62, 57)): play('harp', N.at(b, q), 1.2, m, swell(b, 8, 16, 40, 62))
    elif s in ('pause1', 'pause2'):
        g = swell(b, 64, 96, 48, 78) if s == 'pause1' else swell(b, 128, 152, 44, 80)
        bar('basses', b, low, g); bar('cello', b, root, g*.8)
        for m in ns: bar('slow', b, m, g*.85)
        for q, m in zip(range(0, 16, 2), (root, ns[0], ns[1], ns[2], ns[0]+12, ns[2], ns[1], ns[0])): play('harp', N.at(b, q), 1.4, m, g*.88)
        if b >= (80 if s == 'pause1' else 140):
            for m in ns[1:]: bar('choir', b, m, g*.85)
        if s == 'pause1' and b >= 80:
            for q in range(0, 16, 2): play('pizz', N.at(b, q), .3, (root, ns[0], ns[1], ns[2])[(q//2) % 4], g*.8)
    elif s == 'end':
        g = swell(b, 176, 185, 72, 34); bar('basses', b, low, g)
        for m in ns: bar('slow', b, m, g*.9); bar('choir', b, m, g*.7)
        if b < 182:
            for q, m in zip(range(0, 16, 2), (root, ns[0], ns[1], ns[2], ns[0]+12, ns[2], ns[1], ns[0])): play('harp', N.at(b, q), 1.4, m, g*.9)
        if b in (176, 184): play('bell', N.at(b), 5, 50, 60)
    else:   # driving: strings in eighths and sixteenths, basses, harpsichord figures, drums
        g = dict(build=swell(b, 16, 24, 50, 82), main1=80, main2=90, full1=100, full2=104)[s]
        bar('basses', b, low, g*.8); play('basses', N.at(b, 8), .5, low, g*.9)
        fig = (root, root+12, ns[1], root+12, ns[0], root+12, ns[1], root+12)
        for q in range(0, 16, 2): play('cello', N.at(b, q), N.S16*1.5, fig[q//2], g*(.95 if q % 8 == 0 else .78)); play('strings', N.at(b, q), N.S16*1.3, fig[q//2]+12, g*(.92 if q % 4 == 0 else .72))
        if s != 'build':
            c = [ns[0], ns[1], ns[2], ns[0]+12]; pat = (0, 1, 2, 3, 2, 1, 2, 1, 0, 1, 2, 3, 2, 3, 2, 1)
            for q in range(16): play('harpsi', N.at(b, q), N.S16*1.6, c[pat[q]]+12, g*(.80 if q % 4 == 0 else .62), .003)
            for m in ns: bar('slow', b, m, g*.66)
        if big or s == 'main2' and b >= 48:
            for m in ns: bar('choir', b, m+(12 if big and m == ns[0] else 0), g*.80)
        if big:
            for m in (low, root, *ns): bar('organ', b, m, g*.78)
            bar('trombone', b, root, g*.62, over=0); bar('horn', b, ns[0], g*.62); bar('horn', b, ns[2], g*.58)
        if s != 'build' or b >= 20:
            for q, v in (((0, 1.0), (6, .6), (8, .85), (14, .55)) if big else ((0, .85), (8, .6)) if s == 'main2' else ((0, .75),)): play('timp', N.at(b, q), .5, 38+(5 if N.chord(b) == 'Gm' else 8 if N.chord(b) == 'Bb' else 0) if q in (0, 8) else 45, g*v, .004)
            if big or s == 'main2':
                for q in (4, 12): play('kit', N.at(b, q), .3, 38, g*.55); 
    # into the big entries: a roll on the timpani and a cymbal
    if b in (23, 39, 95, 151):
        for q in np.arange(0, 16, .5): play('timp', N.at(b, q), .12, 45, 34+q*4.6, .003)
        for q in np.arange(8, 16, .5): play('kit', N.at(b, q), .1, 38, 26+(q-8)*7, .003)
    if b in (24, 40, 96, 112, 152, 164): play('kit', N.at(b), 3, 49, 104 if b in (96, 152) else 84, 0); play('timp', N.at(b), 1.2, 38, 112, 0)
for b, q, l, m in N.lead():
    s = N.sec(b); t = N.at(b, q); d = l*N.S16; leg = d*1.02+.04
    if s == 'intro': play('cello', t, leg, m-12 if m > 62 else m, 74); play('oboe', t, leg, m, 50) if b >= 8 else None
    elif s == 'build': play('oboe', t, leg, m+12, 58); play('horn', t, leg, m, 56)
    elif s == 'main1': play('oboe', t, leg, m+12, 90); play('violin', t, leg, m+12, 74)
    elif s == 'main2': play('violin', t, leg, m+12, 96); play('strings', t, leg, m+12, 92); play('flute', t, leg, m+24, 66)
    elif s == 'pause1': play('violin', t, leg, m+12, 88); play('flute', t, leg, m+12, 62) if b >= 80 else None; play('cello', t, leg, m-12, 58) if b >= 80 else None
    elif s in ('full1', 'full2'): play('strings', t, leg, m+12, 106); play('strings', t, leg, m+24, 92); play('trumpet', t, d*.94, m+12 if m < 70 else m, 84); play('horn', t, leg, m, 88); play('violin', t, leg, m+12, 96)
    elif s == 'pause2': play('cello', t, leg, m-12 if m > 64 else m, 90); play('oboe', t, leg, m, 64); play('violin', t, leg, m+12, 68) if b >= 144 else None
    else: play('violin', t, leg, m+12, 80); play('cello', t, leg, m-12, 54)
#        gain, pan, hall
MIX = dict(harpsi=(.55, .30, .25), organ=(.55, 0, .45), violin=(.62, -.25, .38), cello=(.70, .30, .32), trem=(.55, -.1, .5), pizz=(.7, .2, .4), harp=(.75, -.35, .42), timp=(.85, .1, .38), strings=(.80, -.12, .38), slow=(.55, .1, .5), choir=(.62, 0, .55), trumpet=(.40, .25, .5), trombone=(.42, .35, .5), horn=(.55, -.35, .55), oboe=(.60, .12, .42), flute=(.42, -.1, .5), bell=(.40, 0, .6), basses=(.75, .25, .28), kit=(.55, 0, .45))
dry = np.zeros((n, 2)); send = np.zeros((n, 2)); tmp = tempfile.mkdtemp()
for k, v in notes.items():
    if not v: continue
    p = pm.PrettyMIDI(initial_tempo=N.BPM, resolution=960); i = pm.Instrument(48 if k == 'kit' else P[k], is_drum=k == 'kit'); i.notes = v; p.instruments.append(i); mid = f'{tmp}/{k}.mid'; p.write(mid); w = f'{tmp}/{k}.wav'
    subprocess.run(['fluidsynth', '-ni', '-q', '-R', '0', '-C', '0', '-g', '0.35', '-r', str(SR), '-O', 'float', '-T', 'wav', '-F', w, SF2, mid], check=True, stdout=subprocess.DEVNULL)
    x, r = sf.read(w); assert r == SR; x = np.pad(x[:n], ((0, max(0, n-len(x))), (0, 0))); g, pan, wet = MIX[k]; m = x.mean(1, keepdims=True); x = np.hstack([x[:, :1]*.6+m*.4, x[:, 1:]*.6+m*.4])*[min(1, 1-pan), min(1, 1+pan)]*g; dry += x; send += x*wet; os.remove(w); print(k, len(v), 'notes', round(float(np.sqrt((x**2).mean())), 4), flush=True)
mix = dry+reverb(send, 3.4, .028, 120, 6200, 21)*1.15
finish(mix, ref, sys.argv[2], .5, .4)
