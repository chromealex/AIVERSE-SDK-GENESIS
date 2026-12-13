"""Join the two accounting scopes at the same tick without mixing their units."""
import csv
import sys
import xml.etree.ElementTree as ET
from replay import HERE, inputs, save


def draw(data,write):
    samples=[r for r in data if (r["seed"],r["ice"])==(42,0)]
    assert [r["tick"] for r in samples]==list(range(66,513))
    x=lambda tick: 94+(tick-66)*2.1
    navy,blue,red,green="#173045","#4054b2","#b34221","#006b66"
    parts=['<svg xmlns="http://www.w3.org/2000/svg" width="1090" height="570" viewBox="0 0 1090 570">',
           '<title>Углерод химической группы и остаток Ecology в районе 47</title>',
           '<rect width="1090" height="570" fill="white"/><g font-family="Arial,sans-serif">']
    def label(a,b,s,col=navy,anchor="start",size=16):
        parts.append(f'<text x="{a}" y="{b}" font-size="{size}" fill="{col}" text-anchor="{anchor}">{s}</text>')
    def line(a,b,c,d,col="#d8e2eb"):
        parts.append(f'<path d="M{a},{b} L{c},{d}" stroke="{col}" stroke-width="1"/>')
    label(35,38,"Химическая группа в районе 47   /   seed 42   /   ледовая связь 0‰",size=24)
    label(35,80,"Живой углерод, ммоль C")
    label(400,80,"GENESIS · метка",red)
    label(635,80,"Локальный бюджет · 4 ммоль C, 16 подшагов",green)
    label(35,365,"Остаток Ecology, тысячные единицы численности",blue)
    for base,mult,axis in [(315,6.6,[0,10,20,30]),(493,.105,[0,500,1000])]:
        for v in axis:
            y=base-mult*v
            label(81,y+5,v,anchor="end",size=14)
            line(94,y,x(512),y)
    for t in (66,94,150,200,250,297,350,400,450,512):
        label(x(t),520,t,anchor="middle",size=14)
    for t in (94,297):
        line(x(t),100,x(t),320,navy)
        line(x(t),380,x(t),495,navy)
    for field,col,b,h in [("sdk_live_C",red,315,6.6),("local_live_C",green,315,6.6),
                          ("carry_out",blue,493,.105)]:
        pts=" ".join(f'{x(r["tick"]):.1f},{b-h*float(r[field]):.2f}' for r in samples)
        parts.append(f'<polyline points="{pts}" fill="none" stroke="{col}" stroke-width="2.3"/>')
    label(x(297)+11,290,"297 · ноль целых единиц",red)
    label(x(297)+11,420,"Остаток 990 сохраняется при N=0",blue)
    label(33,552,"Вертикальные линии отмечают переходы 2 → 1 и 1 → 0. По горизонтали — шаг SDK.",size=15)
    parts.append("</g></svg>")
    encoded=("\n".join(parts)+"\n").encode()
    ET.fromstring(encoded)
    path=HERE/"timeline.svg"
    if write:
        path.write_bytes(encoded)
    assert path.read_bytes()==encoded


def compare(write):
    rows=[]
    with (HERE/"local.csv").open() as f:
        local=csv.DictReader(f)
        for group in inputs().values():
            for r in group:
                c=next(local)
                assert [int(c[k]) for k in ("seed","ice","tick","sdk_N","sdk_live")]==[
                    r.seed,r.ice,r.tick,r.closing,r.live]
                rows.append(dict(seed=r.seed,ice=r.ice,tick=r.tick,water=r.water,
                    local_J=r.local_J,copy_J=r.copy_J,post_membrane_J=r.potential_J,
                    K=r.K,opening=r.opening,added=r.added,growth=r.growth,mortality=r.mortality,
                    carry_in=r.carry_in,births_milli=r.births,deaths_milli=r.deaths,
                    sdk_N=r.closing,carry_out=r.carry_out,sdk_open_C=r.opening_C,founder_C=r.founder,
                    uptake_C=r.uptake,turnover_C=r.turnover,sdk_live_C=r.live,photo47=r.photo47,
                    budget_J=c["input_J"],service_J=c["service_J"],build_J=c["growth_J"],
                    local_open_C=c["C2_open"],gain_C=c["gain"],loss_C=c["loss"],
                    local_live_C=c["C2_live"],packets=c["C2_N"],incomplete_C=c["incomplete_C"],
                    loss_carry_in=c["opening_loss_carry"],loss_carry_out=c["loss_carry"]))
        assert next(local,None) is None
    save("comparison",rows,write)
    draw(rows,write)


if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Enable assertions")
    compare("--write" in sys.argv)
