import struct,glob,os,re,urllib.request,ctypes,sys
def info(p):
    d=open(p,'rb').read(); i=d.find(b'RSDS'); 
    if i<0: return d,None
    g=d[i+4:i+20]; age=struct.unpack('<I',d[i+20:i+24])[0]; n=d[i+24:d.index(b'\0',i+24)].decode().split('\\')[-1]
    a,b,c=struct.unpack('<IHH',g[:8]); return d,(n,'%08X%04X%04X%s%X'%(a,b,c,g[8:].hex().upper(),age))
fs=glob.glob(r'C:\Windows\SystemApps\MicrosoftWindows.Client.C*\*.dll')+glob.glob(r'C:\Program Files\WindowsApps\MicrosoftWindows.Client*\**\*.dll',recursive=True)+[r'C:\Windows\explorer.exe']
for p in fs:
    b=os.path.basename(p).lower()
    if b not in('taskbar.view.dll','systemtray.dll','explorerextensions.dll','explorer.exe','taskbar.dll'): continue
    d,x=info(p); print('FILE',p,len(d),x)
    for w in(b'TrayInFrame',b'SystemTrayFrame',b'TaskbarExtensionElement'): print('  bin',w,d.count(w),d.count(w.decode().encode('utf-16le')))
    if not x: continue
    try: s=urllib.request.urlopen(f'https://msdl.microsoft.com/download/symbols/{x[0]}/{x[1]}/{x[0]}',timeout=60).read()
    except Exception as e: print('  pdb',e); continue
    t=set(re.findall(rb'[ -~]{4,300}',s)); print('  pdb size',len(s))
    for m in sorted(t):
        if b'TrayInFrame' in m or b'HostTray' in m or (b'Feature_' in m and (b'Tray' in m or b'Taskbar' in m)): print('  SYM',m[:260].decode())
    ids=sorted(set(re.findall(rb'Feature_\w*?\d{7,9}',s))); print('  features',len(ids),b' '.join(ids).decode()[:6000])
