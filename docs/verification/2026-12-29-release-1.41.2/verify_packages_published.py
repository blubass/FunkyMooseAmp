import pathlib,zipfile,hashlib,struct,plistlib,json,sys,stat,subprocess
root=pathlib.Path(sys.argv[1]);version=(1,41,2);reports=[]
def pe_version(data):
 pe=struct.unpack_from('<I',data,0x3c)[0];assert data[pe:pe+4]==b'PE\0\0'
 machine,sections=struct.unpack_from('<HH',data,pe+4);assert machine==0x8664,'Expected Windows x64'
 optsize=struct.unpack_from('<H',data,pe+20)[0];opt=pe+24
 magic=struct.unpack_from('<H',data,opt)[0];assert magic in (0x20b,0x10b)
 resource_rva=struct.unpack_from('<I',data,opt+(112 if magic==0x20b else 96)+16)[0]
 table=opt+optsize
 def offset(rva):
  for i in range(sections):
   vs,va,size,raw=struct.unpack_from('<IIII',data,table+i*40+8)
   if va<=rva<va+max(vs,size):return raw+rva-va
  raise AssertionError('RVA outside PE sections')
 base=offset(resource_rva)
 def entries(at):
  named,ids=struct.unpack_from('<HH',data,base+at+12)
  return [struct.unpack_from('<II',data,base+at+16+8*i) for i in range(named+ids)]
 entry=next(target for key,target in entries(0) if key==16)
 for _ in range(4):
  if not entry&0x80000000:break
  entry=entries(entry&0x7fffffff)[0][1]
 assert not entry&0x80000000,'Excessive resource directory depth'
 rva,size=struct.unpack_from('<II',data,base+entry);payload=data[offset(rva):offset(rva)+size]
 assert payload[6:6+len('VS_VERSION_INFO'.encode('utf-16le'))]=='VS_VERSION_INFO'.encode('utf-16le')
 end=6+len('VS_VERSION_INFO'.encode('utf-16le'))+2;fixed=(end+3)&~3
 assert struct.unpack_from('<I',payload,fixed)[0]==0xfeef04bd
 fms,fls,pms,pls=struct.unpack_from('<IIII',payload,fixed+8)
 def unpack(ms,ls):return (ms>>16,ms&65535,ls>>16,ls&65535)
 fv,pv=unpack(fms,fls),unpack(pms,pls);assert fv[:3]==version,fv
 # JUCE 8.0.10 ResourceRc sets numeric FILEVERSION, and string FileVersion /
 # ProductVersion. It omits numeric PRODUCTVERSION, which Windows initializes to 0.
 strings={}
 def block(at,limit):
  length,value_length,kind=struct.unpack_from('<HHH',payload,at);end=at+length
  assert length>=6 and end<=limit
  cursor=at+6;key_end=cursor
  while payload[key_end:key_end+2]!=b'\x00\x00':
   key_end+=2;assert key_end+2<=end
  key=payload[cursor:key_end].decode('utf-16le');value_start=(key_end+2+3)&~3
  value_bytes=value_length*(2 if kind==1 else 1);value_end=value_start+value_bytes
  assert value_end<=end
  if key in ('FileVersion','ProductVersion'):
   assert kind==1;strings[key]=payload[value_start:value_end].decode('utf-16le').rstrip('\x00')
  child=(value_end+3)&~3
  while child+6<=end:
   child_end=block(child,end);assert child_end>child;child=(child_end+3)&~3
  return end
 block(0,len(payload))
 assert strings=={'FileVersion':'1.41.2','ProductVersion':'1.41.2'},strings
 assert pv in ((0,0,0,0),(*version,0)),pv
 return {'architecture':'x86_64','file_version':fv,'fixed_product_version':pv,'string_versions':strings}
for name in ['FunkyMooseAmp-macOS-VST3.zip','FunkyMooseAmp-macOS-AU.zip','FunkyMooseAmp-macOS-Standalone.zip','FunkyMooseAmp-Windows-VST3.zip','FunkyMooseAmp-Windows-Standalone.zip']:
 p=root/name
 with p.open('rb') as f:digest=hashlib.file_digest(f,'sha256').hexdigest()
 with zipfile.ZipFile(p) as z:
  assert z.testzip() is None,'ZIP CRC failure'
  names=[n for n in z.namelist() if not n.endswith('/')]
  assert all(not pathlib.PurePosixPath(n).is_absolute() and '..' not in pathlib.PurePosixPath(n).parts for n in z.namelist())
  item={'file':name,'sha256':digest,'bytes':p.stat().st_size,'CRC':'pass'}
  if 'macOS' in name:
   plists=[n for n in names if n.endswith('/Contents/Info.plist')];assert len(plists)==1
   info=plistlib.loads(z.read(plists[0]));assert info['CFBundleVersion']==info['CFBundleShortVersionString']=='1.41.2'
   binaries=[n for n in names if '/Contents/MacOS/' in n];assert len(binaries)==1
   data=z.read(binaries[0]);magic=data[:4];assert magic in (b'\xca\xfe\xba\xbe',b'\xca\xfe\xba\xbf')
   count=struct.unpack_from('>I',data,4)[0];stride=20 if magic[-1]==0xbe else 32
   cpus={struct.unpack_from('>I',data,8+i*stride)[0] for i in range(count)};assert {0x01000007,0x0100000c}<=cpus
   assert (z.getinfo(binaries[0]).external_attr>>16)&0o111,'Mac executable bit missing'
   dest=root/'checked-macos'/name.removesuffix('.zip');dest.mkdir(parents=True,exist_ok=True)
   for member in z.infolist():
    assert not stat.S_ISLNK(member.external_attr>>16),'Unexpected symlink in self-contained bundle'
    target=dest/member.filename
    if member.is_dir():target.mkdir(parents=True,exist_ok=True);continue
    target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(member));mode=(member.external_attr>>16)&0o777
    if mode:target.chmod(mode)
   bundle=dest/plists[0].split('/Contents/Info.plist')[0]
   check=subprocess.run(['codesign','--verify','--deep','--strict','--verbose=2',str(bundle)],capture_output=True,text=True)
   assert check.returncode==0,check.stderr
   item.update(version='1.41.2',architectures=['arm64','x86_64'],signature_exit_code=check.returncode,signature_output=check.stderr)
  else:
   suffix='.exe' if 'Standalone' in name else '.vst3';binaries=[n for n in names if n.lower().endswith(suffix)];assert len(binaries)==1,binaries
   item.update(pe_version(z.read(binaries[0])))
  reports.append(item)
(root/'verified-packages.json').write_text(json.dumps(reports,indent=2)+'\n')
(root/'SHA256SUMS.txt').write_text(''.join(x['sha256']+'  '+x['file']+'\n' for x in reports))
print(json.dumps(reports,indent=2))
