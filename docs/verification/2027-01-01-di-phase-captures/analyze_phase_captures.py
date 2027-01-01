"""Analyze supplied 50 Hz mono PCM24/44.1k Cubase phase-test prints.

Usage: python3 analyze_phase_captures.py AUDIO_DIRECTORY SECURED_DIRECTORY
Only the two dated engineering captures are read/copied; no audio is generated.
Plateau ranges are inferred from the recorded waveform and observed action order.
This is not a listening, hardware-loopback, or stopped-mode transition test.
"""
from pathlib import Path
import hashlib
import importlib.util
import json
import math
import shutil
import sys
import wave

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location(
    'capture_scan', ROOT / 'tests/host/analyze_cubase_transitions.py')
scan = importlib.util.module_from_spec(spec)
spec.loader.exec_module(scan)
scan.RATE, scan.PERIOD = 44100, 882
CASES = {
    'live32': (5, {'di': (2, 80), 'half_phase_off': (98, 109),
                  'half_phase_on': (115, 119), 'wet': (124, 127),
                  'master_bypass': (131, 135), 'master_active': (141, 150)}),
    'studio32': (6, {'di': (2, 7), 'half_phase_off': (10, 15),
                    'half_phase_on': (18, 23), 'wet': (26, 33),
                    'master_bypass': (35, 35.9), 'master_active': (40, 50),
                    'host_bypass': (57, 62), 'host_active': (66, 73)})}


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def db(value):
    return 20 * math.log10(max(value, 1e-15))


def main(source, secured):
    secured.mkdir(parents=True, exist_ok=True)
    report = {
        'input': 'TestGenerator 50 Hz sine, -18 dBFS peak, Input Gain OFF',
        'rate': 44100, 'case_bounds': CASES,
        'limits': [
            'Stationary engineering signal, not listening acceptance or real bass',
            'Event timestamps were not exported before a CUA reset; bounds inferred from waveform/action order',
            'Both scans exclude first 2 s and last 100 ms; no claim about those edges',
            'Capture ends before stopped mode reconfiguration; host output is not loopback-captured',
            '64-sample print not performed; 128-sample driver readback and save command observed',
            'No legacy linear DI/Wet-envelope criterion used for phase-morph transitions'],
        'cases': {}}
    for name, (number, bounds) in CASES.items():
        original = source / f'FM Capture_{number:02d}.wav'
        path = secured / original.name
        if path.exists():
            assert digest(path) == digest(original), 'Preserve differing secured print'
        else:
            shutil.copy2(original, path)
        assert digest(path) == digest(original)
        result = scan.scan(path, 882)
        plateaus = {}
        for label, (begin, end) in bounds.items():
            _, values = scan.window(path, begin, end)
            rms = math.sqrt(sum(x*x for x in values) / len(values))
            plateaus[label] = {'range_seconds': [begin, end], 'rms_dbfs': db(rms)}
        di = plateaus['di']['rms_dbfs']
        for values in plateaus.values():
            values['relative_to_di_db'] = values['rms_dbfs'] - di
        result['plateaus'] = plateaus
        result['diagnostics'] = {
            'max_step_below_0_003': result['max_adjacent_step'] < .003,
            'no_flat_gap_at_least_1ms': result['longest_near_zero_run_samples'] < 44,
            'half_phase_on_within_0_2db_of_di': abs(plateaus['half_phase_on']['relative_to_di_db']) < .2}
        # Per-second data keep the full nonstationarity evidence, including bypass transitions.
        report['cases'][name] = result
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main(Path(sys.argv[1]), Path(sys.argv[2]))
