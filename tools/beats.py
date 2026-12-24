#!/usr/bin/env python3
"""tools/beats.py <sound.wav> [seconds between lines, .1]: a sound as numbers, for whoever has to cut a picture to it and cannot hear it: how loud it is, in five bands from the floor
up, where its middle lies, its loudest notes; then where something begins, and what stands left or right. The start-up film's cues (share/sounds/start-up.cues) were checked with it. Needs numpy and scipy."""
import sys, numpy as np
from scipy.io import wavfile
from scipy import signal
f = sys.argv[1]; step = max(1, round(float(sys.argv[2] if len(sys.argv) > 2 else .1) * 100)); r, a = wavfile.read(f); a = a.astype(float) / 32768; a = a if a.ndim > 1 else np.stack([a, a], 1); m = a.mean(1)
h = r // 100; n = len(m) // h; loud = np.array([np.sqrt((a[i * h:(i + 1) * h] ** 2).mean()) for i in range(n)]); F, at, Z = signal.stft(m, r, nperseg=2048, noverlap=2048 - h); P = abs(Z)
B = {k: np.sqrt((P[(F >= lo) & (F < hi)] ** 2).sum(0)) for k, lo, hi in (('sub', 20, 90), ('low', 90, 300), ('mid', 300, 1500), ('high', 1500, 5000), ('air', 5000, 16000))}
print(f'{f}: {len(a) / r:.2f} s, peak {abs(a).max():.3f}\n    t   loud ' + ' '.join(f'{k:>6}' for k in B) + '  middle  loudest notes (Hz)')
for i in range(0, n, step):
    j = slice(i, i + step); s = P[:, j].mean(1); top = sorted(sorted(signal.find_peaks(s, height=s.max() * .18)[0], key=lambda q: -s[q])[:6])
    print(f'{i / 100:5.2f}  {loud[j].mean():.3f} ' + ' '.join(f'{v[j].mean():6.3f}' for v in B.values()) + f' {(s * F).sum() / (s.sum() + 1e-9):7.0f}  ' + ' '.join(f'{F[q]:.0f}' for q in top))
new = np.maximum(0, np.diff(np.log1p(P * 200), axis=1)).sum(0); new /= new.max(); print('something begins at:', ', '.join(f'{at[q + 1]:.2f} ({new[q]:.2f})' for q in signal.find_peaks(new, height=.16, distance=6, prominence=.08)[0]))
side = [(i / 100, (lambda l, r_: (r_ - l) / (l + r_ + 1e-9))(*np.sqrt((a[i * h:(i + step) * h, :2] ** 2).mean(0)))) for i in range(0, n, step)]; print('to the left (-) or the right:', ', '.join(f'{t:.2f} {v:+.2f}' for t, v in side if abs(v) > .06) or 'nothing')
