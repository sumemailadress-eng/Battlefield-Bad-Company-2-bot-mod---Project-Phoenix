import time,sys,ctypes,os,re,math
from pathlib import Path
from collections import Counter
p=Path(sys.argv[1]);k=ctypes.windll.kernel32
k.OpenProcess.restype=ctypes.c_void_p
h=ctypes.c_void_p(k.OpenProcess(0x100000,0,int(sys.argv[2])))
assert h
rounds=[];current=None
def read(s):
 global current,stamp
 stamp=s[1:13];s=s[15:].strip()
 if s.startswith('level: Levels/'):
  current=(stamp+' '+s[7:],Counter(),{})
  rounds.append(current)
 if not current:return
 name,c,ts=current
 if s.startswith('killfeed:'):
  m=re.search(r'\[((?:M1A2|T90R)#\w+)\]',s,re.I)
  if m:c[m[1]]+=1
 if s.startswith('status:'):c['humans']=sum(map(int,re.findall(r'humans (\d+)',s)))
 if s.startswith('mg infantry: ') and s.endswith('trigger 1'):
  c[s.split()[2]+' infantry MG trigger samples']+=1
 if s.startswith('tank pass: '):
  c['passes started']+=1
  if s.split()[5] in ('T90','Abrams','T54','M48','Bradley'):c['tank blockers']+=1
 if s.startswith('tank merged: '):c['merges']+=1
 if s.startswith('tank pass expired: '):c['expired']+=1
 if s.startswith('tank clearance: '):c['clearance']+=1
 if s.startswith('tank audit '):
  a=s.split();id=a[2];x,z=map(float,a[7:9])
  t=ts.setdefault(id,dict(model=a[3],cross=False,best=9999,gate=-999))
  c[a[3]+' driver samples']+=1
  if a[9]=='hp' and float(a[10])>0:c[a[3]+' readable health']+=1
  if a[12]!='00000000':c[a[3]+' with target']+=1
  if a[14]=='1':c[a[3]+' traffic']+=1
  if 'MP_006 ' in name and a[5]=='1':
   d=.669*(419-x)+.743*(z-207.5);w=.743*(x-419)+.669*(z-207.5)
   if abs(d)<8 and abs(w)<10:t['gate']=t.get('ticks',0)
   if 8<d<60 and abs(w)<19 and t.get('ticks',0)-t['gate']<9:t['cross']=True
   t['best']=min(t['best'],math.hypot(x-356,z-245),math.hypot(x-317,z-234))
  t.update(last=stamp,pos=(x,z),ticks=t.get('ticks',0)+1)
 if s.startswith('tank aim:'):
  a=s.split()
  if a[5]=='0':
   model=a[2];dist=float(a[a.index('range')+1]);state=a[-1]
   c[model+' '+state]+=1
   if dist<=100:c[model+' within 100m '+state]+=1
   if abs(float(a[a.index('error')+1]))>10:c[model+' yaw>10']+=1
 if 'driver using level fallback' in s:c[s.split()[1]+' elevation failures']+=1
 if 'seat 0 - no input turned' in s:c[s.split()[1]+' traverse failures']+=1
 if s.startswith('tank trigger:') and 'seat 0' in s:c[s.split()[2]+' trigger logs']+=1
def save(state):
 lines=[state+' | '+stamp,'Native weapon kills only. Driver samples ~1s, aim reports ~5s while tracking. Trigger logs are not hits.']
 for name,c,ts in reversed(rounds):
  lines+=['',name+' | humans at last sample '+str(c['humans']),str({a:b for a,b in c.items() if '#' in a or a in ('passes started','tank blockers','merges','expired','clearance')})]
  for model in ('Abrams','T90'):
   lines.append(model+' '+str({a.split(' ',1)[1]:b for a,b in sorted(c.items()) if a.startswith(model+' ')}))
  for id,t in ts.items():
   if t['best']<9999:lines.append(f"{id} last {t['last']} {t['pos']} | gate crossed {t['cross']} | closest A/B {t['best']:.0f}m")
 tmp=p/'rotation.tmp';tmp.write_text('\n'.join(lines))
 try:os.replace(tmp,p/'rotation.txt')
 except PermissionError:pass
stamp=''
with (p/'runtime.log').open(encoding='utf8',errors='replace') as f:
 while True:
  while True:
   off=f.tell();s=f.readline()
   if not s.endswith('\n'):f.seek(off);break
   if s[15:].startswith(('level: Levels/','tank ','killfeed:','status:','vehicles:','mg infantry:')):read(s)
  if k.WaitForSingleObject(h,0)!=258:save('stopped');break
  save('monitoring');time.sleep(2)
