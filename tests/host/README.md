# Isolated REAPER VST3 checks

Use a new disposable directory whose name ends in `fm-daw-reaper`. The script
replaces tracks only inside that resource instance; do not use a music session.
No global VST3 installation is required. Native API reference:
https://www.reaper.fm/sdk/reascript/reascripthelp.html

1. Build the current VST3 with JUCE 8.0.10. Create a test `reaper.ini` containing
   `[reaper]`, `vstpath_arm64=/absolute/path/to/build/.../Release/VST3` and
   `renderclosewhendone=4` on separate lines (macOS arm64). Let REAPER scan it.
2. Generate `input.wav` with
   `python3 tests/host/analyze_reaper.py /absolute/path/fm-daw-reaper --generate`.
   This is a fixed engineering impulse/two-tone input, not a music recording.
3. Launch the installed REAPER with `-newinst -cfgfile
   /absolute/path/fm-daw-reaper/reaper.ini -nosplash` followed by the absolute path
   to `ReaperHostChecks.lua`. The script disconnects main/hardware sends.
4. Write `render_live` to `command.txt` in the resource directory. First verify
   that `status.txt` says `transport=0 pdc=18`. Wait for `RENDER COMPLETE live` in
   `host-checks.txt`. Do not send a new command while a render is running.
5. Click the plugin mode button with transport stopped; wait until host PDC and
   `status.txt` both report 1036. Write `render_studio` to `command.txt`; wait for
   its completion record. A wrong-mode assertion deliberately rejects the run.
6. Run `python3 tests/host/analyze_reaper.py /absolute/path/fm-daw-reaper`.
   The analyzer asserts 26 native PCM24 renders, compensated impulse locations,
   exact-window bypass endpoints and bounded linear blend/transition errors.
7. Optional UI deferral check: write `play`, request the other mode in the plugin
   editor, verify pending status and unchanged host PDC, then write `stop` and
   verify new PDC. Write `quitpoll` to end the deferred polling script before
   closing the disposable host normally. Save the test project if needed.

The script saves mode track chunks before rendering. To repeat a saved Studio
state in a fresh isolated instance, remove any flat `<PARMENV ...>` blocks from
that generated chunk and copy it to `initial-mode.rppchunk` in the test resource
folder before launching. This optional state restore replaces the fresh test
track. It is not a GUI-click test. Clear/move that optional file to start Live
again; do not use externally supplied chunks without inspection.

Each render case deactivates previous parameter envelopes before setting values.
The automated cases enable only their own curve. Earlier attempts that did not
reset envelopes are invalid. Keep attempts distinct from the final analyzer
receipt. The host chooses render block size; project 48 kHz does not measure
hardware roundtrip, live-input recording, subjective sound or other DAWs.
