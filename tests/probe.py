import struct,glob,os,re,urllib.request,ctypes
ids={}
for p in glob.glob(r'C:\Windows\SystemApps\MicrosoftWindows.Client.C*\*.dll')+[r'C:\Windows\System32\Taskbar.dll']:
    if os.path.basename(p).lower() not in('taskbar.view.dll','systemtray.dll','taskbar.dll'): continue
    d=open(p,'rb').read(); i=d.find(b'RSDS'); g=d[i+4:i+20]; age=struct.unpack('<I',d[i+20:i+24])[0]; n=d[i+24:d.index(b'\0',i+24)].decode().split('\\')[-1]
    a,b,c=struct.unpack('<IHH',g[:8]); k='%08X%04X%04X%s%X'%(a,b,c,g[8:].hex().upper(),age)
    s=urllib.request.urlopen(f'https://msdl.microsoft.com/download/symbols/{n}/{k}/{n}',timeout=60).read()
    pe=struct.unpack('<I',d[60:64])[0]; ns=struct.unpack('<H',d[pe+6:pe+8])[0]; o=pe+24+struct.unpack('<H',d[pe+20:pe+22])[0]
    sec=[struct.unpack('<4I',d[o+40*j+8:o+40*j+24]) for j in range(ns)]
    for m in re.finditer(rb'\x0e\x11.{4}(.{4})(.{2})(Feature_\w+__descriptor)\0',s,re.S):
        off=struct.unpack('<I',m[1])[0]; sg=struct.unpack('<H',m[2])[0]
        if not 0<sg<=ns: continue
        r=sec[sg-1][3]+off; w=struct.unpack('<8I',d[r:r+32]); name=m[3].decode()[8:-12]
        if 'explorer' not in n.lower(): print('OWN',n,name,hex(r),w)
        ids.setdefault(name,set()).add(w[2])
    names=set(re.findall(rb'[?@\w]*(?:TrayInFrame|TrayExtension|IsTrayIn|SystemTrayIn|TrayHost|ExtensionElement|SystemTrayExt|TrayFrame|XamlTray|FrameTray)[ -~]{0,160}',s)); [print('NAME',n,q.decode()[:230]) for q in sorted(names)[:140]]
    print('scanned',n,len(ids))
nt=ctypes.WinDLL('ntdll')
class C(ctypes.Structure): _fields_=[('id',ctypes.c_uint32),('state',ctypes.c_uint32),('payload',ctypes.c_uint32)]
for name in sorted(ids):
    for x in ids[name]:
        c=C(); st=ctypes.c_uint64(); r=nt.RtlQueryFeatureConfiguration(x,1,ctypes.byref(st),ctypes.byref(c))
        print('FEATURE',name,x,'none' if r else 'state %d priority %d'%((c.state>>4)&3,c.state&15))
