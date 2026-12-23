# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
import base64, json
b=lambda f: base64.b64encode(open(f,'rb').read()).decode()
open('data.js','w').write('// Made by pack.py: the engine and worklet.js (hp.c and dsp.h, built by build.sh) and the six poses of each animal (tusk_sheet.py, cast_sheet.py)\nconst HP_WASM = "%s";\nconst HP_WORKLET = %s;\nconst CAST_PNG = %s;\n'%(b('hp.wasm'),json.dumps(open('worklet.js').read()),json.dumps(['data:image/png;base64,'+b(n+'.png') for n in ('tusk','stretch','humphrey','sssven','squelch','leroy','toco')])))
# one file, so nothing depends on a second download inside an app's frame
h=open('page.html').read().replace('@FONT@',b('barlow800.woff2'))
for f in ('data.js','app.js'):
    t=open(f).read(); assert '</script' not in t; h=h.replace('<script src="%s"></script>'%f,'<script>\n'+t+'</script>')
open('index.html','w').write(h)
