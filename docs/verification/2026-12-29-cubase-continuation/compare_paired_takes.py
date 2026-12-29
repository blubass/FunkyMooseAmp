"""Compare stationary 50Hz takes using only the simultaneously recorded raw DI.

Each pair is captured at the same host buffer/mode. Aligning the raw references
permits comparison modulo one tone period, not an absolute delay/PDC claim.
No output-dependent alignment or gain fit is used for blend/bypass assertions.
"""
import hashlib
import json
import math
from pathlib import Path
import wave

BASE = Path('/Users/uwearthurfelchle/Music/Cubase Songs/Try/Audio')
CASES = {'blend50': (4, 6), 'di': (5, 7), 'wet': (6, 8),
         'masteroff': (7, 9), 'hostbypass': (8, 10)}
PERIOD = 960

def read_template(path):
    with path.open('rb') as f:
        sha = hashlib.file_digest(f, 'sha256').hexdigest()
    with wave.open(str(path), 'rb') as w:
        assert (w.getframerate(), w.getnchannels(), w.getsampwidth()) == (48000, 1, 3)
        frames = w.getnframes()
        w.setpos(3*48000)
        raw = w.readframes(5*48000)
    assert len(raw) == 5*48000*3
    audio = [int.from_bytes(raw[i:i+3], 'little', signed=True)/8388608.0 for i in range(0,len(raw),3)]
    t = [sum(audio[j::PERIOD])/250 for j in range(PERIOD)]
    return t, {'path': str(path), 'sha256': sha, 'frames': frames, 'seconds': frames/48000}

def rotate(t, shift):
    return [t[(j+shift) % PERIOD] for j in range(PERIOD)]

def fundamental(t):
    return [2*sum(v*math.cos(2*math.pi*i/PERIOD) for i,v in enumerate(t))/PERIOD,
            2*sum(v*math.sin(2*math.pi*i/PERIOD) for i,v in enumerate(t))/PERIOD]

def main():
    raw, post, facts = {}, {}, {}
    for name,(a,b) in CASES.items():
        raw[name], rf = read_template(BASE/f'FM Live Cubase Test_{a:02d}.wav')
        post[name], pf = read_template(BASE/f'FM Capture_{b:02d}.wav')
        facts[name] = {'raw': rf, 'post': pf}
    reference = raw['di']
    for name in CASES:
        costs = [sum((reference[j]-raw[name][(j+s)%PERIOD])**2 for j in range(PERIOD)) for s in range(PERIOD)]
        shift = min(range(PERIOD), key=costs.__getitem__)
        facts[name]['raw_alignment_shift_mod_960'] = shift
        facts[name]['raw_alignment_peak_error'] = max(abs(a-b) for a,b in zip(reference,rotate(raw[name],shift)))
        assert facts[name]['raw_alignment_peak_error'] < 2e-7, 'Raw references differ'
        post[name] = rotate(post[name],shift)
        facts[name]['aligned_post_fundamental'] = fundamental(post[name])
        facts[name]['post_template_rms'] = math.sqrt(sum(x*x for x in post[name])/PERIOD)
    errors = {'blend50': max(abs(m-0.5*(d+w)) for m,d,w in zip(post['blend50'],post['di'],post['wet']))}
    for name in ['masteroff','hostbypass']:
        errors[name] = max(abs(a-b) for a,b in zip(post[name],post['di']))
    result = {'cases': facts, 'template_peak_errors': errors, 'tolerance': 2e-6,
              'within_tolerance': {k:v<2e-6 for k,v in errors.items()},
              'limitations': 'Stationary 50Hz, raw-reference alignment modulo 960 samples, 3..8s windows. No absolute host/hardware latency, transitions, or broadband test.'}
    print(json.dumps(result,indent=2))
    assert all(result['within_tolerance'].values()), 'Blend/bypass plateau mismatch'

if __name__ == '__main__':
    main()
