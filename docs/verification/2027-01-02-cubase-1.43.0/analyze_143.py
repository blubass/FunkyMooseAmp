"""Analyze only the four mono PCM24/44.1k generated-tone 1.43.0 host prints.

Usage: python3 analyze_143.py REPOSITORY HOST_EVIDENCE_DIRECTORY
No audio generation. Event UTC times are approximate UI completion times, not
sample-synchronous. Conservative cycle-aligned plateau windows avoid transitions.
Original captures remain unchanged; full scalar scan uses the existing analyzer.
"""
from pathlib import Path
import datetime,importlib.util,json,math,sys,wave
sys.dont_write_bytecode=True
repo,root=map(Path,sys.argv[1:]);spec=importlib.util.spec_from_file_location('scan',repo/'tests/host/analyze_cubase_transitions.py');scan=importlib.util.module_from_spec(spec);spec.loader.exec_module(scan);scan.RATE=44100
manifest=json.loads((root/'prints-manifest.json').read_text());events=json.loads((root/'events.json').read_text())['events']
def stamp(s):return datetime.datetime.fromisoformat(s.replace('Z','+00:00')).timestamp()
report={'limits':['Stationary generated50Hz only; no real bass/listening/hardware loopback','Scan excludes first2s and final100ms','UI timestamps approximate; duration-derived constant offset used only to locate conservative plateaus, not to infer switch timing','Stopped mode-path restart is outside the prints','Max-step/flat-gap criteria are engineering diagnostics, not universal inaudibility','No obsolete linear DI/Wet convex-envelope criterion applied to phase morphing','Octaver intended spectral changes are not classified as xruns'],'cases':{}}
for case,number in [('live64',11),('studio64',12),('live32',13),('studio32',14)]:
 path=root/'secured-prints'/f'FM Capture_{number:02d}.wav';ev=[e for e in events if e['action'].startswith(case+' ')];start=next(e for e in ev if 'start ' in e['action']);stop=next(e for e in ev if ' stop ' in e['action']);t0=stamp(start['utc']);duration=next(v['seconds'] for v in manifest if v['file'].endswith(path.name));offset=duration-(stamp(stop['utc'])-t0)
 # Choose windows with >1s settling after the approximate control event and
 # >0.3s margin before the next control. Clamp to whole50Hz cycles.
 labels=['DI0 phase_on','DI0 phase_off','Amp50 phase_off','Amp50 phase_on','Amp100 phase_on','master_bypass','master_active','host_bypass','host_active']
 controls=[start]+[next(e for e in ev if e['action']==case+' '+label) for label in labels[1:]]
 plateaus={}
 for i,(label,event) in enumerate(zip(labels,controls)):
  a=stamp(event['utc'])-t0+offset+1.1
  b=(stamp(controls[i+1]['utc'])-t0+offset-.35) if i+1<len(controls) else a+2
  if label=='DI0 phase_on':a=max(a,2.1)
  begin=math.ceil(a*50)/50;end=math.floor(b*50)/50;assert end>begin+.15,(case,label,begin,end)
  n,x=scan.window(path,begin,end);rms=math.sqrt(sum(v*v for v in x)/len(x));real=sum(v*math.cos(2*math.pi*(n+j)/882) for j,v in enumerate(x))*2/len(x);imag=-sum(v*math.sin(2*math.pi*(n+j)/882) for j,v in enumerate(x))*2/len(x)
  plateaus[label]={'seconds':[begin,end],'rms_dbfs':20*math.log10(max(rms,1e-15)),'fundamental_peak':math.hypot(real,imag),'phase_radians':math.atan2(imag,real),'cycle_stationarity_max':max(abs(x[j]-x[j-882]) for j in range(882,len(x))) if len(x)>882 else None}
 di=plateaus['DI0 phase_on'];wet=plateaus['Amp100 phase_on'];coherent=.5*(di['fundamental_peak']+wet['fundamental_peak'])
 for p in plateaus.values():p['rms_relative_to_di_db']=p['rms_dbfs']-di['rms_dbfs']
 for label in ['Amp50 phase_off','Amp50 phase_on']:plateaus[label]['fundamental_loss_vs_coherent_db']=20*math.log10(plateaus[label]['fundamental_peak']/coherent)
 result=scan.scan(path,1764 if number>=13 else 882);result['approx_record_offset_seconds']=offset;result['plateaus']=plateaus
 result['diagnostics']={'no_flat_gap_at_least1ms':result['longest_near_zero_run_samples']<44,'max_adjacent_step_below0_003':result['max_adjacent_step']<.003,'phase_on_halfblend_within1_5db_coherent':abs(plateaus['Amp50 phase_on']['fundamental_loss_vs_coherent_db'])<=1.5,'raw_di_phase_toggle_level_equal_within0_001db':abs(plateaus['DI0 phase_off']['rms_relative_to_di_db'])<.001,'internal_bypass_level_within0_01db':abs(plateaus['master_bypass']['rms_relative_to_di_db'])<.01,'host_bypass_level_within0_01db':abs(plateaus['host_bypass']['rms_relative_to_di_db'])<.01}
 report['cases'][case]=result
 print(json.dumps({'case':case,'duration':duration,'max_step':result['max_adjacent_step'],'longest_near_zero_run_samples':result['longest_near_zero_run_samples'],'phase_off_loss':plateaus['Amp50 phase_off']['fundamental_loss_vs_coherent_db'],'phase_on_loss':plateaus['Amp50 phase_on']['fundamental_loss_vs_coherent_db'],'diagnostics':result['diagnostics']}),flush=True)
(root/'analysis.json').write_text(json.dumps(report,indent=2)+'\n');assert all(all(c['diagnostics'].values()) for c in report['cases'].values()),'Diagnostic failure; preserve and inspect original cause, do not relax thresholds'
print('All retained engineering diagnostics passed; limitations above remain.')
