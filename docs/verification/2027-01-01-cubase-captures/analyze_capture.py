"""Analyze the dated user-owned mono PCM24/44.1k 50Hz engineering prints.

Usage: python3 analyze_capture.py AUDIO_DIRECTORY > analysis.json
No audio is generated. Criteria are diagnostics, not universal audibility limits.
Reuses the existing bounded PCM scanner; JSON includes failures without hiding them.
"""
import datetime
import importlib.util
import json
import math
from pathlib import Path
import sys
import wave

HERE = Path(__file__).resolve().parent
sys.dont_write_bytecode = True
spec = importlib.util.spec_from_file_location(
    "capture_scan", HERE.parents[2] / "tests/host/analyze_cubase_transitions.py")
scan = importlib.util.module_from_spec(spec)
spec.loader.exec_module(scan)
scan.RATE = 44100
scan.PERIOD = 882


def db(value):
    return 20 * math.log10(max(value, 1e-15))


def rms(values):
    return math.sqrt(sum(x*x for x in values) / len(values))


def phase(values):
    re = sum(x*math.cos(2*math.pi*i/882) for i, x in enumerate(values))
    im = sum(x*math.sin(2*math.pi*i/882) for i, x in enumerate(values))
    return math.atan2(im, re)


def seconds(value):
    return datetime.datetime.fromisoformat(value.replace("Z", "+00:00")).timestamp()


def ramp(path, dry, wet, event, record_utc):
    name, utc, a0, a1 = event
    requested = seconds(utc) - seconds(record_utc)
    # CUA timestamps are approximate; find the actual waveform transition in a
    # bounded neighbourhood. Fit only the known dry/wet blend, not phase/gain.
    start, values = scan.window(path, max(2, requested-1), requested+3)
    estimates = []
    stride = 44
    for offset in range(0, len(values)-stride+1, stride):
        numerator = denominator = 0.0
        for j in range(stride):
            k = (start+offset+j) % 882
            delta = wet[k]-dry[k]
            numerator += delta*(values[offset+j]-dry[k])
            denominator += delta*delta
        alpha = numerator/denominator
        estimates.append(((start+offset+stride/2)/44100, (alpha-a0)/(a1-a0)))
    t10 = next((t for t, p in estimates if p >= .1), None)
    t90 = next((t for t, p in estimates if p >= .9), None)
    return {"name": name, "request_seconds_approx": requested,
            "crossing10": t10, "crossing90": t90,
            "duration10_90_ms": None if t10 is None or t90 is None else (t90-t10)*1000}


def locate_envelope_deviation(path, dry, wet, ramps):
    worst, at, offset = 0.0, 0, 0
    with wave.open(str(path), 'rb') as stream:
        frames = stream.getnframes()
        while raw := stream.readframes(16384):
            data = scan.decode(raw)
            for j, value in enumerate(data):
                i = offset+j
                if 88200 <= i < frames-4410:
                    low, high = sorted((dry[i % 882], wet[i % 882]))
                    error = max(low-value, value-high, 0)
                    if error > worst:
                        worst, at = error, i
            offset += len(data)
    t = at/44100
    return {"error": worst, "time_seconds": t,
            "within_50ms_of_transition": any(
                r['crossing10'] is not None and r['crossing90'] is not None
                and r['crossing10']-.05 <= t <= r['crossing90']+.05 for r in ramps),
            "distance_to_nearest_transition_seconds": min(
                abs(t-r['crossing10']) for r in ramps if r['crossing10'] is not None)}


def main(root):
    cases = json.loads((HERE / "events.json").read_text())
    report = {"input": "50Hz sine/-18dBFS; mono PCM24/44100Hz post-amp prints",
              "limits": ["Stationary engineering signal only; not a listening acceptance",
                         "Internal capture stops before stop-time mode reconfiguration",
                         "Host audio output and interface timing are not loopback-captured"],
              "cases": {}}
    for name, case in cases.items():
        path = root / case["file"]
        dry = scan.template(path, case["di"])
        wet = scan.template(path, case["wet"])
        half = scan.template(path, case["half"])
        result = scan.scan(path, 882, dry, wet)
        result["path"] = path.name
        result["blend50_template_error"] = max(
            abs(m-.5*(d+w)) for m, d, w in zip(half, dry, wet))
        difference = (phase(wet)-phase(dry)+math.pi) % (2*math.pi)-math.pi
        result["plateaus"] = {"di_rms_dbfs": db(rms(dry)),
                              "wet_rms_dbfs": db(rms(wet)),
                              "half_rms_dbfs": db(rms(half)),
                              "half_vs_di_db": db(rms(half)/rms(dry)),
                              "wet_di_phase_degrees_at_50Hz": math.degrees(difference)}
        result["ramps"] = [ramp(path, dry, wet, e, case["record_utc_approx"])
                           for e in case["events"]]
        result["checks"] = {
            "blend_matches_linear_sum_2e_4": result["blend50_template_error"] < 2e-4,
            "bounded_adjacent_step_0_003": result["max_adjacent_step"] < .003,
            "no_flat_gap_1ms": result["longest_near_zero_run_samples"] < 44,
            "within_dry_wet_envelope_2e_4": result["max_convex_envelope_error"] < 2e-4,
            "ramps_8_to_26ms": all(r["duration10_90_ms"] is not None
                                   and 8 <= r["duration10_90_ms"] <= 26
                                   for r in result["ramps"])}
        if not result["checks"]["within_dry_wet_envelope_2e_4"]:
            result["envelope_deviation_location"] = locate_envelope_deviation(
                path, dry, wet, result["ramps"])
        report["cases"][name] = result
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main(Path(sys.argv[1]))
