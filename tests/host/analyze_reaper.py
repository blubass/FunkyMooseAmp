"""Generate synthetic engineering input or verify native REAPER VST3 renders.

Usage: python3 analyze_reaper.py /absolute/path/fm-daw-reaper [--generate]
No installed plugin, audio device, music recording or third-party dependency needed.
"""
import hashlib
import json
import math
from pathlib import Path
import sys
import wave


def read_pcm24(path):
    with wave.open(str(path), 'rb') as stream:
        channels = stream.getnchannels()
        assert stream.getsampwidth() == 3, 'Expected 24-bit native DAW renders'
        rate = stream.getframerate()
        data = stream.readframes(stream.getnframes())
    samples = [int.from_bytes(data[i:i + 3], 'little', signed=True) / 8388608
               for i in range(0, len(data), 3 * channels)]
    return samples, rate


def generate(root):
    rate = 48000
    data = bytearray()
    for i in range(rate * 3):
        t = (i - rate * 1.2) / rate
        value = 0.25 if i == rate else 0.0
        if 0 <= t < 1:
            value += 0.12 * (math.sin(2 * math.pi * 55 * t)
                             + 0.4 * math.sin(2 * math.pi * 137 * t)) * min(1, t / .01, (1 - t) / .01)
        data += int(value * 8388607).to_bytes(3, 'little', signed=True)
    with wave.open(str(root / 'input.wav'), 'wb') as stream:
        stream.setnchannels(1)
        stream.setsampwidth(3)
        stream.setframerate(rate)
        stream.writeframes(data)


def maximum_error(a, b, begin=48000, end=144000):
    return max(abs(a[i] - b[i]) for i in range(begin, end))


def analyze(root):
    source, rate = read_pcm24(root / 'input.wav')
    assert rate == 48000 and len(source) == 144000
    result = {}
    for mode in ('live', 'studio'):
        paths = dict(line.split('\t') for line in (root / f'{mode}-renders.tsv').read_text().splitlines())
        assert len(paths) == 13
        cases = {}
        report = {}
        for name, path in paths.items():
            samples, render_rate = read_pcm24(path)
            assert render_rate == rate and len(samples) >= len(source)
            cases[name] = samples
            report[name] = {'sha256': hashlib.sha256(Path(path).read_bytes()).hexdigest(),
                            'frames': len(samples)}
        for name in ('dry', 'internal_bypass', 'wrapper_bypass', 'host_bypass', 'master_off'):
            error = maximum_error(cases[name], source)
            peak = max(range(47900, 49200), key=lambda i: abs(cases[name][i]))
            assert error < 2e-7 and peak == 48000, (mode, name, error, peak)
            report[name].update(input_error=error, compensated_impulse=peak)
        # Effect-bypassed wet route retains fixed level shaping; test timing only.
        peak = max(range(47900, 49200), key=lambda i: abs(cases['neutral'][i]))
        assert peak == 48000
        report['neutral']['compensated_impulse'] = peak
        for amount in (.25, .5, .75):
            name = f'blend{int(amount * 100)}'
            reference = [d + amount * (w - d) for d, w in zip(cases['dry'], cases['wet'])]
            error = maximum_error(cases[name], reference)
            assert error < 2e-7, (mode, name, error)
            report[name]['linear_error'] = error
        for name in ('internal_toggle', 'wrapper_toggle', 'blend_toggle'):
            samples = cases[name]
            dry_error = maximum_error(samples, cases['dry'], 74400, 79200)
            wet_error = maximum_error(samples, cases['wet'], 88800, 93600)
            step = max(abs(samples[i] - samples[i - 1]) for i in range(69000, 84000))
            assert dry_error < 2e-7 and wet_error < 2e-7 and step < .006, (mode, name, dry_error, wet_error, step)
            report[name].update(dry_error=dry_error, resumed_wet_error=wet_error, maximum_step=step)
        result[mode] = report
    print(json.dumps({'passed': True, 'rate': rate, 'renders': result}, indent=2))


if __name__ == '__main__':
    directory = Path(sys.argv[1])
    if len(sys.argv) > 2 and sys.argv[2] == '--generate':
        generate(directory)
    else:
        analyze(directory)
