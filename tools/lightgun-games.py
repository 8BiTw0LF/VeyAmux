#!/usr/bin/env python3
# Usage: tools/lightgun-games.py <FBNeo>/src/burn/drv > guns.json   (then src/LightgunGames.h is made from the names)
# FinalBurn Neo arcade games with a light gun: input lists with a gun / crosshair axis, and the drivers that use them
import re, os, sys, json
root = sys.argv[1]
skip = {'megadrive','nes','snes','pce','sms','sg1000','msx','spectrum','coleco','channelf','gba'}
gunname = re.compile(r'A\(\s*"P[12] (?:Light ?)?(?:Gun|Crosshair|Lightgun)[^"]*X"', re.I)
games = {}
for d in sorted(os.listdir(root)):
    if d in skip or not os.path.isdir(os.path.join(root, d)): continue
    for f in sorted(os.listdir(os.path.join(root, d))):
        if not f.endswith('.cpp'): continue
        src = open(os.path.join(root, d, f), errors='replace').read()
        if 'BurnGunInit' not in src: continue
        lists = set()
        for m in re.finditer(r'struct\s+BurnInputInfo\s+(\w+)InputList\s*\[\s*\]\s*=\s*\{(.*?)\n\};', src, re.S):
            body = m.group(2)
            mouse = [l for l in re.findall(r'A\(\s*"P1 ([^"]*)"[^\n]*"mouse x-axis"', body) if not re.search(r'track|spin|dial|paddle|steer|wheel|handle', l, re.I)]
            if gunname.search(body) or mouse: lists.add(m.group(1))
        for m in re.finditer(r'struct\s+BurnDriver\w*\s+BurnDrv\w+\s*=\s*\{(.*?)\};', src, re.S):
            body = m.group(1)
            name = re.search(r'"([^"]+)"', body)
            inp = re.search(r'\b(\w+)InputInfo\b', body)
            if name and inp and inp.group(1) in lists:
                games[name.group(1)] = f
print(len(games), file=sys.stderr)
json.dump(dict(sorted(games.items())), sys.stdout, indent=0)
