"""Read/copy four supplied mono PCM24/44.1k/50 Hz Cubase engineering prints.

Usage: python3 analyze_rack_captures.py AUDIO_DIRECTORY SECURED_DIRECTORY
No sound is generated. Plateau bounds use waveform/action-order confirmation,
not exact synchronization to the approximate CUA timestamps in events.json.
"""
from pathlib import Path
import hashlib
import importlib.util
import json
import math
import shutil
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[3]
spec = importlib.util.spec_from_file_location('scan', ROOT / 'tests/host/analyze_cubase_transitions.py')
scan = importlib.util.module_from_spec(spec)
spec.loader.exec_module(scan)
scan.RATE = 44100
CASES = {
    'live64': (7, 882, {'di': (2, 10), 'half_phase_off': (14, 16),
                       'half_phase_on': (18, 19.5), 'wet': (23, 27),
                       'master_bypass': (31, 32.5), 'master_active': (35, 37),
                       'host_bypass': (40, 45), 'host_active': (49, 54)}),
    'studio64': (8, 882, {'di': (2, 4), 'half_phase_off': (6, 7.5),
                         'half_phase_on': (10, 16.5), 'wet': (20, 21.5),
                         'master_bypass': (23, 25), 'master_active': (28, 29),
                         'host_bypass': (33, 35), 'host_active': (40, 47)}),
    'live32_stress': (9, 1764, {'open_oct_off': (3, 20),
                              'closed_oct_off': (28, 45), 'open_oct_on': (56, 74)}),
    'studio32_stress': (10, 1764, {'open_oct_on': (3, 26), 'closed_oct_on': (35, 51)})}


def digest(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def main(source, secured):
    secured.mkdir(parents=True, exist_ok=True)
    report = {'input': '50Hz sine/-18dBFS peak; TestGenerator Input Gain OFF',
              'limits': ['Engineering print only, not real-bass listening/hardware loopback',
                         'Scan excludes initial 2 s and final 100 ms',
                         'Stopped mode reconfiguration is outside prints',
                         '32-sample comparisons are short observations, not proof of no intermittent xruns',
                         'No fixed dry/wet convex-envelope test applied to phase morphing'], 'cases': {}}
    for name, (number, period, bounds) in CASES.items():
        original = source / f'FM Capture_{number:02d}.wav'
        path = secured / original.name
        if path.exists():
            assert digest(path) == digest(original), 'Preserve differing secured capture'
        else:
            shutil.copy2(original, path)
        assert digest(original) == digest(path)
        result = scan.scan(path, period)
        plateaus = {}
        for label, (begin, end) in bounds.items():
            _, values = scan.window(path, begin, end)
            rms = math.sqrt(sum(x*x for x in values) / len(values))
            plateaus[label] = {'range_seconds': [begin, end],
                               'rms_dbfs': 20*math.log10(max(rms, 1e-15))}
        checks = {'no_flat_gap_at_least_1ms': result['longest_near_zero_run_samples'] < 44}
        if 'di' in plateaus:
            for values in plateaus.values():
                values['relative_to_di_db'] = values['rms_dbfs'] - plateaus['di']['rms_dbfs']
            checks.update({'max_step_below_0_003': result['max_adjacent_step'] < .003,
                           'half_phase_on_within_0_2db': abs(plateaus['half_phase_on']['relative_to_di_db']) < .2})
        result['plateaus'], result['diagnostics'] = plateaus, checks
        report['cases'][name] = result
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main(Path(sys.argv[1]), Path(sys.argv[2]))
