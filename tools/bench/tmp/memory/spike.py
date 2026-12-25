import os,time,sys,re
t0=time.time(); best={}; f=open(sys.argv[1],'w')
while time.time()-t0<float(sys.argv[2]):
  o={}
  for d in os.listdir('/proc'):
    if d.isdigit():
      try:
        c=open(f'/proc/{d}/cmdline').read(); m=re.search('--type=(renderer|gpu-process)',c)
        if not m: continue
        s=open(f'/proc/{d}/statm').read().split(); v=(int(s[1])-int(s[2]))*4096/1e6; o[m[1]]=max(o.get(m[1],0),v)
      except Exception: pass
  f.write('%.2f %d %d\n'%(time.time(),o.get('renderer',0),o.get('gpu-process',0))); f.flush(); time.sleep(.2)
