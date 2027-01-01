from pathlib import Path as P
import hashlib,zipfile
d=P('delivery')
z=d/'Yohaku-RC4-Upgrade.zip'
path='koreader/plugins/yohaku_rc1.koplugin/main.lua'
s=P('main.lua').read_bytes()
with zipfile.ZipFile(z,'x') as out:
 i=zipfile.ZipInfo(path);i.create_system=3;i.external_attr=0o100644<<16
 out.writestr(i,s,compress_type=zipfile.ZIP_DEFLATED)
with zipfile.ZipFile(z) as f:
 assert f.namelist()==[path] and f.testzip() is None and f.read(path)==s
manifest=''.join(hashlib.sha256(b).hexdigest()+'  '+n+'\n' for b,n in [(z.read_bytes(),z.name),(s,path),((d/'升级与回退.md').read_bytes(),'升级与回退.md')])
(d/'SHA256.txt').write_text(manifest)
print(manifest,z.stat().st_size)
