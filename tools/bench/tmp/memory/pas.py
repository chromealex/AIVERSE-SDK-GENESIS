import re,os,time,sys
exec(open('/root/ct/prof/sm.py').read().split('p=pid()')[0])
p=pid(); T=float(sys.argv[1]); t0=time.time()
while time.time()-t0<T:
    g=pas=x=f=0; cur=None
    try:
        for l in open(f'/proc/{p}/smaps'):
            m=re.match(r'([0-9a-f]+)-([0-9a-f]+) (\S+) \S+ \S+ \S+\s*(.*)',l)
            if m: cur=(int(m[1],16),int(m[2],16),m[3],m[4].strip())
            elif l.startswith('Rss:'):
                r=int(l.split()[1])/1024; a,b,pr,n=cur
                if n=='[heap]' or (not n and a%(1<<26)==0 and b-a<=1<<26 and 'x' not in pr): g+=r
                elif n: f+=r
                elif 'x' in pr: x+=r
                else: pas+=r
    except Exception as e: print(e); break
    j=[l for l in open('/tmp/wk.log',errors='replace') if '"film"' in l][-1]
    m=re.search(r'"film":([\d.]+|null),"gl":(\d+),"eng":(\d+),"wk":"([\d+]*)","alt":(-?\d+),"fr":(\d+)',j)
    print('film %s gl %s eng %s wk %s fr %s alt %s | page %d  exec %d  mesa %d file %d'%((m[1],m[2],m[3],m[4],m[6],m[5]) if m else ('?',)*6,*(int(v) for v in(pas,x,g,f))) if False else ('film %s gl %s eng %s wk %s fr %s alt %s'%(m[1],m[2],m[3],m[4],m[6],m[5]) if m else '?')+' | page %d exec %d mesa %d file %d'%(pas,x,g,f),flush=True)
    time.sleep(2.5)
