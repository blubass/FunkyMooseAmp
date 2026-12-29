"""Inspect the dated mono PCM24/48k engineering-tone Cubase captures.

Usage: python3 analyze_cubase_transitions.py AUDIO_DIRECTORY
Only 50Hz synthetic test files named in CASES are supported. Output is JSON;
assertions cover the DI/bypass transitions, not subjective audibility or PDC.
Sample buffers are bounded; per-second summaries grow with duration. No audio is generated.
"""
import array
import hashlib
import json
import math
from pathlib import Path
import sys
import wave

RATE = 48000
PERIOD = 960
# Request offsets use observed CUA wall timestamps relative to Record. The
# recorder includes approximately one second before the event; locate the ramp
# in a broad window instead of assuming exact host/UI time alignment.
CASES = {
    'live128': {'file': 14, 'di': (17, 26), 'wet': (4, 10),
                'blend': (34, 41), 'events': [
                    ('wet_to_di', 12.567, 1, 0),
                    ('di_to_half', 30.373, 0, .5),
                    ('half_to_wet', 43.551, .5, 1),
                    ('master_off', 49.239, 1, 0),
                    ('master_on', 60.624, 0, 1),
                    ('host_bypass_on', 75.077, 1, 0),
                    ('host_bypass_off', 89.902, 0, 1)]},
    'studio32': {'file': 15, 'di': (20, 26), 'wet': (4, 10),
                 'blend': (33, 40), 'events': [
                     ('wet_to_di', 15.787, 1, 0),
                     ('di_to_half', 28.290, 0, .5),
                     ('half_to_wet', 42.665, .5, 1)]}
}


def open_pcm(path):
    stream = wave.open(str(path), 'rb')
    assert (stream.getframerate(), stream.getnchannels(), stream.getsampwidth()) == (RATE, 1, 3)
    return stream


def decode(data):
    return array.array('f', (int.from_bytes(data[i:i+3], 'little', signed=True)
                             / 8388608.0 for i in range(0, len(data), 3)))


def window(path, begin, end):
    with open_pcm(path) as stream:
        start, stop = int(begin*RATE), int(end*RATE)
        assert 0 <= start < stop <= stream.getnframes()
        stream.setpos(start)
        return start, decode(stream.readframes(stop-start))


def template(path, bounds):
    start, data = window(path, *bounds)
    sums, counts = [0.0]*PERIOD, [0]*PERIOD
    for i, value in enumerate(data, start):
        sums[i % PERIOD] += value
        counts[i % PERIOD] += 1
    return [s/n for s, n in zip(sums, counts)]


def scan(path, period, di=None, wet=None):
    with path.open('rb') as source:
        digest = hashlib.file_digest(source, 'sha256').hexdigest()
    ring = array.array('f', [0.0])*period
    peak = step = lag_peak = envelope_error = energy = 0.0
    zero_run = longest_zero = count = offset = 0
    largest_lag_at = largest_step_at = 0
    seconds = {}
    with open_pcm(path) as stream:
        frames = stream.getnframes()
        previous = 0.0
        while raw := stream.readframes(16384):
            data = decode(raw)
            for j, value in enumerate(data):
                i = offset+j
                if 2*RATE <= i < frames-int(.1*RATE):
                    peak = max(peak, abs(value))
                    difference = abs(value-previous)
                    if difference > step:
                        step, largest_step_at = difference, i
                    lag = abs(value-ring[i % period])
                    if lag > lag_peak:
                        lag_peak, largest_lag_at = lag, i
                    second = i//RATE
                    seconds[second] = max(seconds.get(second, 0), lag)
                    energy += value*value
                    count += 1
                    zero_run = zero_run+1 if abs(value) <= 2/8388608 else 0
                    longest_zero = max(longest_zero, zero_run)
                    if di is not None:
                        d, w = di[i % PERIOD], wet[i % PERIOD]
                        envelope_error = max(envelope_error, min(d, w)-value,
                                             value-max(d, w))
                ring[i % period] = value
                previous = value
            offset += len(data)
    return {'path': str(path), 'sha256': digest, 'frames': frames,
            'seconds': frames/RATE, 'scan_begin': 2, 'scan_end': (frames-int(.1*RATE))/RATE,
            'peak': peak, 'rms': math.sqrt(energy/count), 'max_adjacent_step': step,
            'max_step_at': largest_step_at/RATE, 'max_cycle_difference': lag_peak,
            'max_cycle_difference_at': largest_lag_at/RATE, 'period': period,
            'longest_near_zero_run_samples': longest_zero,
            'max_convex_envelope_error': envelope_error if di is not None else None,
            'per_second_max_cycle_difference': seconds}


def ramp(path, di, wet, event):
    name, requested, a0, a1 = event
    begin, end = max(2, requested-3), requested+4
    start, data = window(path, begin, end)
    estimates = []
    # One millisecond weighted least-squares estimates, with fixed DI/Wet
    # templates from the same continuous file. There is no output phase/gain fit.
    for offset in range(0, len(data)-48+1, 48):
        numerator = denominator = 0.0
        for j in range(48):
            k = (start+offset+j) % PERIOD
            delta = wet[k]-di[k]
            numerator += delta*(data[offset+j]-di[k])
            denominator += delta*delta
        alpha = numerator/denominator
        estimates.append(((start+offset+24)/RATE, (alpha-a0)/(a1-a0)))
    t10 = next(t for t, p in estimates if p >= .1)
    t90 = next(t for t, p in estimates if p >= .9)
    return {'name': name, 'request_seconds_approx': requested,
            'crossing10': t10, 'crossing90': t90, 'duration10_90_ms': (t90-t10)*1000}


def main(root):
    report = {'transition_cases': {}, 'stress_cases': {}, 'passed': True,
              'limits': 'Synthetic stationary 50Hz. Ramp fits and bounded steps do not prove subjective inaudibility, all dropouts, hardware timing, or the uncaptured stopped-mode restart.'}
    for name, spec in CASES.items():
        path = root/f"FM Capture_{spec['file']:02d}.wav"
        di, wet = template(path, spec['di']), template(path, spec['wet'])
        blend = template(path, spec['blend'])
        linear_error = max(abs(m-.5*(d+w)) for m,d,w in zip(blend,di,wet))
        result = scan(path, PERIOD, di, wet)
        result['blend50_template_error'] = linear_error
        result['ramps'] = [ramp(path, di, wet, e) for e in spec['events']]
        # Explicit diagnostic criteria for this input/level. These are not
        # universal audibility thresholds. Intended fades are 20ms (16ms 10..90%).
        checks = {'blend_plateau': linear_error < 2e-6,
                  'bounded_step': result['max_adjacent_step'] < .003,
                  'no_flat_gap_1ms': result['longest_near_zero_run_samples'] < 48,
                  'within_di_wet_envelope': result['max_convex_envelope_error'] < 2e-4,
                  'gradual_ramps': all(8 <= r['duration10_90_ms'] <= 26 for r in result['ramps'])}
        result['checks'] = checks
        report['passed'] &= all(checks.values())
        report['transition_cases'][name] = result
    for suffix in (16, 17, 18):
        report['stress_cases'][f'capture{suffix}'] = scan(root/f'FM Capture_{suffix}.wav', 1920)
        report['stress_cases'][f'raw{suffix-2}'] = scan(root/f'FM Live Cubase Test_{suffix-2:02d}.wav', 960)
    print(json.dumps(report, indent=2))
    assert report['passed'], 'Transition diagnostic criteria failed; inspect evidence before claiming success'


if __name__ == '__main__':
    main(Path(sys.argv[1]))
