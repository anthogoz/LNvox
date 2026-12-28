"""Mesure LNvox sur de vraies voix chantees : python bench/evaluate.py build/lnvox-cli.exe dossier_vocadito [reglages...]
Ne dit pas si le son est beau : seulement le volume gagne, la compression, la crete et ce qui est ajoute au son."""
import subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np, soundfile as sf

FRAME = .005
db = lambda x: 20 * np.log10(np.maximum(np.abs(x), 1e-9))
def frames(x, w): return np.sqrt(np.mean(x[:len(x) // w * w].reshape(-1, w) ** 2, 1))
def added(x, y, w):
    """Ce qui reste dans y une fois retire le meilleur gain variant toutes les 2 ms, en dB sous le son."""
    m = min(len(x), len(y)) // w; x, y = x[:m * w], y[:m * w]; e = np.sum(x.reshape(m, w) ** 2, 1) + 1e-9; on = db(np.sqrt(e / w)) > -45
    g = np.interp(np.arange(m * w), np.arange(m) * w + w / 2, np.sum((x * y).reshape(m, w), 1) / e)
    return 10 * np.log10(np.sum((y - g * x).reshape(m, w)[on] ** 2) / np.sum(y.reshape(m, w)[on] ** 2))
def voice(path, seconds=12):
    x, fs = sf.read(path, always_2d=True); x = x[:int(seconds * fs), 0]; return x / np.max(np.abs(x)) * 10 ** (-6 / 20), fs

def measure(cli, x, fs, amount):
    with tempfile.TemporaryDirectory() as t:
        sf.write(f'{t}/i.wav', x, fs, subtype='FLOAT'); subprocess.run([cli, f'{t}/i.wav', f'{t}/o.wav', amount], check=True); y = sf.read(f'{t}/o.wav')[0]
    w = int(FRAME * fs); on = db(frames(x, w)) > -45; level = lambda z: 10 * np.log10(np.mean(frames(z, w)[on] ** 2))
    return level(y) - level(x), db(np.max(np.abs(y))), added(x, y, int(.002 * fs))

if __name__ == '__main__':
    cli, folder, amounts = str(Path(sys.argv[1]).resolve()), Path(sys.argv[2]), sys.argv[3:] or ['25', '50', '100']
    voices = [voice(p) for p in sorted(folder.glob('*.wav'))]
    print(f'{len(voices)} voix, crete a -6 dB\nreglage | volume moyen gagne | crete de sortie max | son ajoute, moyenne et pire voix')
    with ThreadPoolExecutor(8) as pool:
        for a in amounts:
            r = np.array(list(pool.map(lambda v: measure(cli, *v, a), voices)))
            print(f'{a:>7} | {r[:, 0].mean():+.1f} dB | {r[:, 1].max():.2f} dB | {r[:, 2].mean():.0f} dB, {r[:, 2].max():.0f} dB')
