"""One line of reasons for every house of peoples_ways, out of its numbers alone.  peoples_why.py NAME      ; reads NAME.*.txt, writes NAME.lines.txt and NAME.why.tsv for peoples_sheet.py"""
import re,glob,os,sys
d=sys.argv[1]; T={}
for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'peoples_table.h')):
    m=re.match(r'\s*\{"(\w+)","[^"]+",(.*)',l)
    if m: T[m[1]]=m[2].split(',')
N=dict(warm='тепло',cool='прохлада',rain='сухость в дождь',beasts='защита от зверей',rays='защита от излучения',light='свет',ease='удобство',seen='своё место для сна',keep='хранение')
S=dict(timber='дерево',cob='глина с соломой',thatch='солома',living='солома, сросшаяся с грибницей',woven='плетёнка',thread='нить, которую прядут сами',turf='дёрн',fired='обожжённая глина',adobe='сырец')
W={'shell':'цельная оболочка','outlines':'комнаты по плану'}; tot={'shell':0,'outlines':0,'bred':0}
out=open(d+'.why.tsv','w'); lines=open(d+'.lines.txt','w'); n=0
for f in glob.glob(d+'.*.txt'):
    if 'lines' in f: continue
    for l in open(f):
        c=l.rstrip('\n').split('\t'); q=dict(x.split('=',1) for x in c[1:]); w=c[0]; lines.write(l); n+=1
        need={a:max(0,int(b)) for a,b in (x.split(':') for x in q['need'].split(',') if x)}; s=sum(need.values()); top=[k for k in sorted(need,key=need.get,reverse=True)][:2]
        fam=lambda x:x.split()[0]; me=fam(q['way']); tot[me]+=1; best={}
        for x in q['all'].split(','):
            if x and x[-1]!='!': a,b=x.rsplit(':',1); best[fam(a)]=max(best.get(fam(a),0),int(b))
        others={k:v for k,v in best.items() if k!=me}; o=max(others,key=others.get); per=100*(int(q['net'])/others[o]-1)
        st=[x for x in q['stuff'].split(',') if x]; 
        st=['living'] if q['way']=='bred bound' else ['thread'] if q['way']=='bred silk' else st
        t=T[w]; name={'shell':'Цельная оболочка','outlines':'Комнаты по плану','bred':'Выращенный дом'}[me]; than={'shell':'цельной оболочки','outlines':'комнат по плану','bred':'выращенного дома'}[o]
        cmp=(f'в {1+per/100:.1f} раза выгоднее {than}' if per>100 else f'на {per:.0f}% выгоднее {than}') if per>=1.5 else f'почти вровень с домом другого способа'
        g=float(t[2]); say=f"{t[3]}°C, тяжесть {t[2].lstrip('0') if 0 else g:g}. Нужнее всего {N[top[0]]} ({100*need[top[0]]//s}%) и {N[top[1]]} ({100*need[top[1]]//s}%). {name}: {', '.join(S.get(x,x) for x in st)}, {cmp}.".replace('.',',') 
        say=re.sub(r',( |$)(?=[А-Я]|$)',r'. ',say).strip().rstrip(',')
        out.write(f'{w}\t{say}\n')
print(n,tot)
