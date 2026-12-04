"""Cache official CC0 packs outside the repository; imports select individual files."""
from pathlib import Path
import urllib.request,http.cookiejar,json,re,zipfile
CACHE=Path('/private/tmp/humanfishing-moon-sources')
def fetch(name):
 folder=CACHE/name;folder.mkdir(parents=True,exist_ok=True)
 archive=folder/(name+'.zip')
 if not archive.exists():
  page='https://kenney.nl/assets/'+name
  opener=urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))
  opener.addheaders=[('User-Agent','Mozilla/5.0')]
  html=opener.open(page,timeout=30).read().decode()
  identifier=re.search(r'data-download-id=[\'\"]([^\'\"]+)',html).group(1)
  request=urllib.request.Request('https://kenney.nl/download-link/'+identifier,headers={'Referer':page,'Accept':'application/json'})
  link=json.loads(opener.open(request,timeout=30).read())['url']
  with opener.open(link,timeout=60) as response:archive.write_bytes(response.read())
 with zipfile.ZipFile(archive) as z:
  for info in z.infolist():
   if not info.is_dir() and '..' not in Path(info.filename).parts:z.extract(info,folder)
 files=sorted(str(p.relative_to(folder)) for p in folder.rglob('*') if p.suffix.lower() in ['.fbx','.ogg'])
 print(name,json.dumps(files),flush=True)
 return folder
if __name__=='__main__':
 for name in ['castle-kit','casino-audio']:fetch(name)
