from pathlib import Path
import json,hashlib,urllib.request,concurrent.futures,subprocess
root=Path('/private/tmp/fm-release-1.42.0-20261231');release=json.loads((root/'published-api.json').read_text());expected=json.loads((root/'draft-assets/verified-packages.json').read_text());hashes={x['file']:x['sha256'] for x in expected};hashes['SHA256SUMS.txt']=hashlib.sha256((root/'draft-assets/SHA256SUMS.txt').read_bytes()).hexdigest()
assert release['tag_name']=='v1.42.0' and not release['draft'] and not release['prerelease'];assert set(hashes)=={x['name'] for x in release['assets']}
dest=root/'public-assets';dest.mkdir(exist_ok=True)
def get(asset):
 name=asset['name'];url=asset['browser_download_url'];assert url.startswith('https://github.com/blubass/FunkyMooseAmp/releases/download/v1.42.0/');req=urllib.request.Request(url,headers={'User-Agent':'FunkyMooseAmp-release-verification'})
 with urllib.request.urlopen(req,timeout=120) as response:
  status=response.status;data=response.read()
 assert status==200 and len(data)==asset['size'],name
 digest=hashlib.sha256(data).hexdigest();assert digest==hashes[name],name
 if asset.get('digest'):assert asset['digest']=='sha256:'+digest,name
 (dest/name).write_bytes(data);return {'name':name,'url':url,'HTTP':status,'bytes':len(data),'sha256':digest,'github_digest':asset.get('digest')}
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:records=list(pool.map(get,release['assets']))
subprocess.run(['python3',str(root/'verify_packages.py'),str(dest)],check=True)
assert (dest/'SHA256SUMS.txt').read_bytes()==(root/'draft-assets/SHA256SUMS.txt').read_bytes()
output={'release_id':release['id'],'url':release['html_url'],'tag':release['tag_name'],'published_at':release['published_at'],'draft':release['draft'],'prerelease':release['prerelease'],'downloads':records}
(root/'public-verification.json').write_text(json.dumps(output,indent=2)+'\n');print(json.dumps(output,indent=2))
