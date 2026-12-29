"""Bounded-memory PCM24 synthetic-tone continuity inspection, not an xrun proof."""
import hashlib
import json
import math
from pathlib import Path
import sys
import wave

def inspect(path):
    p = Path(path)
    with p.open('rb') as f:
        h = hashlib.file_digest(f, 'sha256').hexdigest()
    with wave.open(str(p), 'rb') as w:
        rate, frames = w.getframerate(), w.getnframes()
        assert (rate, w.getnchannels(), w.getsampwidth()) == (48000, 1, 3)
        period, offset = 960, 0
        prev, peak, energy, n = [], 0.0, 0.0, 0
        lag_peak, lag_sum, lag_n, over = 0.0, 0.0, 0, 0
        max_step = 0.0
        per_second = []
        template, cycles = [0.0] * period, 0
        while raw := w.readframes(rate):
            a = []
            for i in range(0, len(raw), 3):
                v = int.from_bytes(raw[i:i+3], 'little', signed=True) / 8388608.0
                a.append(v)
            peak = max(peak, max(map(abs, a)))
            energy += sum(x*x for x in a)
            n += len(a)
            if 2*rate <= offset < min(18*rate, frames-rate):
                joint = prev + a
                errors = [abs(joint[i+period]-joint[i]) for i in range(len(a))]
                lag_peak = max(lag_peak, max(errors))
                lag_sum += sum(x*x for x in errors)
                lag_n += len(errors)
                over += sum(x > 1e-4 for x in errors)
                max_step = max(max_step, max(abs(joint[i+period]-joint[i+period-1]) for i in range(len(a))))
                per_second.append({'second': offset/rate, 'peak_cycle_difference': max(errors)})
                for j, v in enumerate(a):
                    template[j % period] += v
                cycles += len(a) // period
            prev = a[-period:]
            offset += len(a)
        template = [x/cycles for x in template] if cycles else []
        c = sum(v*math.cos(2*math.pi*i/period) for i,v in enumerate(template))*2/period
        s = sum(v*math.sin(2*math.pi*i/period) for i,v in enumerate(template))*2/period
    return {'path': str(p), 'sha256': h, 'frames': frames, 'seconds': frames/rate,
            'peak': peak, 'rms': math.sqrt(energy/n), 'steady_lag960_peak': lag_peak,
            'steady_lag960_rms': math.sqrt(lag_sum/lag_n) if lag_n else None,
            'steady_lag960_samples_above_1e-4': over, 'steady_max_adjacent_step': max_step,
            'fundamental_complex': [c, s], 'per_second': per_second,
            'limitations': 'Synthetic stationary 50Hz; fixed 2..18s steady windows only. Does not prove hardware latency, PDC, every dropout, bypass or blend.'}

if __name__ == '__main__':
    print(json.dumps([inspect(x) for x in sys.argv[1:]], indent=2))
