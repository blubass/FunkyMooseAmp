#!/usr/bin/env python3
"""Inspect synthetic 50 Hz Cubase PCM24 prints; optional plateau assertions.

Usage: analyze_print.py PRINT.wav [SEGMENTS.json]
Segments: {"di": [start, end], "wet": [...], "blend50": [...],
           "masteroff": [...], "hostbypass": [...]}, in file seconds.
All windows are from ONE continuous take; this preserves generator phase.
The script does not infer hardware latency or host PDC from a periodic tone.
"""
import hashlib
import json
import math
from pathlib import Path
import sys
import wave

f = Path(sys.argv[1])
with wave.open(str(f), "rb") as w:
    rate, channels, width, count = w.getframerate(), w.getnchannels(), w.getsampwidth(), w.getnframes()
    assert width == 3 and channels == 1 and rate == 48000, "Expected mono PCM24/48k"
    data = w.readframes(count)
values = [(data[i] | data[i+1] << 8 | data[i+2] << 16) for i in range(0, len(data), 3)]
audio = [(v - 16777216 if v & 8388608 else v) / 8388608 for v in values]
result = {"file": str(f), "sha256": hashlib.sha256(f.read_bytes()).hexdigest(),
          "frames": count, "seconds": count / rate, "sample_rate": rate,
          "peak": max(map(abs, audio)), "rms": math.sqrt(sum(x*x for x in audio) / count)}
assert result["peak"] > 1e-5, "Silent capture"
if len(sys.argv) > 2:
    spec = json.loads(Path(sys.argv[2]).read_text())
    templates = {}
    result["segments"] = {}
    period = rate // 50
    for name, (start, end) in spec.items():
        a, b = math.ceil(start * rate / period) * period, math.floor(end * rate / period) * period
        assert 0 <= a < b <= count and b-a >= rate, (name, "need at least one full second")
        cycles = (b-a) // period
        template = [sum(audio[i] for i in range(a+j, b, period)) / cycles for j in range(period)]
        templates[name] = template
        residual = max(abs(audio[i] - template[i % period]) for i in range(a, b))
        result["segments"][name] = {"start": a / rate, "end": b / rate,
            "cycles": cycles, "rms": math.sqrt(sum(x*x for x in template)/period),
            "max_cycle_residual": residual}
    errors = {}
    if {"di", "wet", "blend50"} <= templates.keys():
        errors["blend50"] = max(abs(m - (d+w)*0.5) for m,d,w in zip(templates["blend50"], templates["di"], templates["wet"]))
    for key in ["masteroff", "hostbypass", "internalbypass"]:
        if key in templates:
            errors[key] = max(abs(x-y) for x,y in zip(templates[key], templates["di"]))
    result["max_template_errors"] = errors
    # 2e-6 allows ~17 PCM24 LSB, well below a material blend/phase mismatch.
    result["plateau_tolerance"] = 2e-6
    result["plateau_pass"] = bool(errors) and all(v < 2e-6 for v in errors.values())
    print(json.dumps(result, indent=2))
    assert result["plateau_pass"], "DI/blend/bypass plateau mismatch"
else:
    print(json.dumps(result, indent=2))
