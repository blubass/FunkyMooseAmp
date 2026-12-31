from pathlib import Path
import subprocess,shlex,concurrent.futures
r=Path('/Users/uwearthurfelchle/Developer/WalterApp/FunkyMooseAmp');t=Path('/private/tmp/fm-implementation-20261229');b=t/'build818'
(t/'IntelSnapOverride.h').write_text('#define JUCE_SNAP_TO_ZERO(n) if (! ((n) < -1.0e-8f || (n) > 1.0e-8f)) (n) = 0;\n')
s=(b/'CMakeFiles/FUNKY_MOOSE_AMP.dir/flags.make').read_text().splitlines();fields={l.split(' = ',1)[0]:l.split(' = ',1)[1] for l in s if ' = ' in l}
args=shlex.split(fields['CXX_DEFINES'])+shlex.split(fields['CXX_INCLUDES'])+shlex.split(fields['CXX_FLAGSarm64'])+['-include',str(t/'IntelSnapOverride.h')]
sources=[r/'Source/PluginProcessor.cpp',r/'tests/LiveTests.cpp',t/'JUCE818/modules/juce_dsp/juce_dsp.mm']
def build(source):
 obj=t/('forced-'+source.stem+'.o');subprocess.run(['/usr/bin/c++',*args,'-c',str(source),'-o',str(obj)],cwd=b,check=True);return str(obj)
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:objects=list(pool.map(build,sources))
a=shlex.split((b/'tests/CMakeFiles/FunkyMooseLiveTests.dir/link.txt').read_text());i=a.index('x86_64');del a[i-1:i+1];i=next(i for i,v in enumerate(a) if v.endswith('LiveTests.cpp.o'));a[i:i+1]=objects;a[a.index('-o')+1]=str(t/'live-intel-snap');subprocess.run(a,cwd=b/'tests',check=True)
with (t/'live-intel-snap.txt').open('w') as f:result=subprocess.run([str(t/'live-intel-snap')],stdout=f,stderr=subprocess.STDOUT)
print('Forced Intel snapshot Live exit:',result.returncode)
for line in (t/'live-intel-snap.txt').read_text().splitlines():
 if any(s in line for s in ['FAIL','Auto-Gain reference','Time-aligned','failures=']):print(line)
raise SystemExit(result.returncode)
