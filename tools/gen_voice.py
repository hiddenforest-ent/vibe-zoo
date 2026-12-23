#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Hidden Forest
"""app/voice.h: the names of the seven animals, said by a robot. Needs espeak-ng (its Klatt voice, a formant synthesiser), numpy and scipy.
   16 kHz, mu-law, 8 bits a sample (4-bit ADPCM was tried: 13 to 17 dB of its own noise, and Toco turned into token).  python3 tools/gen_voice.py [app/voice.h]"""
import shutil, subprocess, sys, tempfile, wave
import numpy as np
from scipy.signal import resample_poly, butter, sosfilt
SR = 16000
WORDS = [('Tusk', 'Tusk'), ('Stretch', 'Stretch'), ('Humphrey', 'Humphrey'), ('Sssven', "[[sv'En]]"), ('Squelch', 'Squelch'), ('Leroy', "[[l'i:rOI]]"), ('Toco', "[[t'oUkoU]]")]      # in the order of the animals' numbers
VOICE, SPEED, PITCH = 'en-us+klatt', 140, 30

def say(text, voice=VOICE, speed=SPEED, pitch=PITCH, path=None):
    with tempfile.NamedTemporaryFile(suffix='.wav') as f:
        subprocess.run(['espeak-ng'] + (['--path=' + path] if path else []) + ['-v', voice, '-s', str(speed), '-p', str(pitch), '-w', f.name, text], check=True)
        w = wave.open(f.name); a = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(float); sr = w.getframerate()
    a = resample_poly(a, SR, sr); a /= abs(a).max()
    on = np.flatnonzero(abs(a) > .002); a = a[max(0, on[0] - 80):on[-1] + 400]
    a = sosfilt(butter(2, 150, 'highpass', fs=SR, output='sos'), a)
    a = a + .7 * sosfilt(butter(1, 1800, 'highpass', fs=SR, output='sos'), a)          # the consonants forward
    p = np.sqrt(np.convolve(a * a, np.hanning(321) / np.hanning(321).sum(), 'same')); a = a * (p + .02) ** -.45      # quiet sounds up, so all of it is heard over a loop
    a = np.tanh(3.5 * a / abs(a).max()); n = 160; a[:32] *= np.linspace(0, 1, 32); a[-n:] *= np.linspace(1, 0, n)
    return a / abs(a).max() * .97

MU = 255
def mulaw(a): return np.round(np.sign(a) * np.log1p(MU * abs(a)) / np.log1p(MU) * 127).astype(int)
BACK = [int(round(np.sign(v) * np.expm1(abs(v) / 127 * np.log1p(MU)) / MU * 32767)) for v in range(-127, 128)]

def breath(a, h, **k):                                # its T is too short and sounds like a D: a longer breath after it, from the same word with an H
    h = say(h, **k); n = SR * 45 // 1000; return np.concatenate([a[:n], h[SR * 20 // 1000:SR * 40 // 1000], a[n:]])
def toco(text, f1=95, f2=75):
    """rhymes with loco. The voice's own oh begins as an uh (560 and 1190 Hz), so its two lowest resonances are moved down (530 and 890 Hz) for a round one"""
    with tempfile.TemporaryDirectory() as d:
        data = subprocess.run(['espeak-ng', '--version'], capture_output=True, text=True).stdout.split('Data at:')[1].strip(); shutil.copytree(data, d + '/espeak-ng-data')
        open(d + '/espeak-ng-data/voices/!v/oh', 'w').write(f'language variant\nname oh\nklatt 1\nformant 1 {f1}\nformant 2 {f2}\n'); k = dict(voice='en-us+oh', path=d, speed=120)
        return breath(say(text, **k), "[[h'oUkoU]]", **k)
def word(name, text):
    if name == 'Tusk': return breath(say(text), "[[h'Vsk]]")
    if name == 'Toco': return toco(text)
    return say(text)

def main():
    data = b''; at = [0]
    for n, w in WORDS: data += bytes((mulaw(word(n, w)) + 127).tolist()); at.append(len(data))
    o = open(sys.argv[1] if len(sys.argv) > 1 else 'app/voice.h', 'w')
    o.write('/* made by tools/gen_voice.py: ' + ', '.join(n for n, _ in WORDS) + '. 16 kHz, mu-law: VOICE_OUT has what each byte stands for */\n#pragma once\n#include <stdint.h>\n')
    o.write('static const int16_t VOICE_OUT[255] = {' + ','.join(map(str, BACK)) + '};\nstatic const uint32_t VOICE_AT[%d] = {' % len(at) + ','.join(map(str, at)) + '};\nstatic const uint8_t VOICE[%d] = {\n' % len(data))
    for i in range(0, len(data), 64): o.write(','.join(map(str, data[i:i + 64])) + ',\n')
    o.write('};\n'); print('voice.h', len(data), 'bytes', [round((at[i + 1] - at[i]) / SR, 2) for i in range(len(WORDS))], 's')
if __name__ == '__main__': main()
