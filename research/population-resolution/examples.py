"""Small arithmetic examples, with optional per-tick export for any timing control."""
import argparse
import csv
from pathlib import Path
import sys
from timing.replay import advance, inputs, trajectory, ORDERS, SCENARIOS, SCALES

HERE = Path(__file__).resolve().parent


def examples():
    # Minimal wet loss. Start with one founder, then update twice.
    a = advance(1, 0, 9, 108, 94, 'joint', 1)
    b = advance(a.count, a.carry, 14, 84, 93, 'joint', 1)
    early = advance(1, 0, 9, 108, 94, 'death_first', 1)
    assert a[:4] == (1, 1, 95, 94) and b[:4] == (0, 985, 77, 93)
    assert early[:2] == (0, 906)
    print('exchangeOff 56,57 (N,carry):', a[:2], b[:2], 'death first at 56:', early[:2])

    # The same two steps at higher resolution. The second carry comes from step one.
    a = advance(10, 0, 90, 108, 94, 'joint', 1)
    b = advance(a.count, a.carry, 140, 84, 93, 'joint', 1)
    assert b[:2] == (9, 868)
    print('exchangeOff x10 at tick 57:', b[:2])

    # Actual dry transition, no founders. One milli-unit separates two outcomes.
    for carry, expected in [(146,(0,983)),(162,(0,999)),(163,(1,0))]:
        assert advance(1,carry,0,70,93,'joint',1)[:2] == expected
    assert advance(0,983,27,104,93,'joint',1)[:2] == (0,983)
    print('base dry tick 64: (0,983), wet K=27 cannot recruit from carry alone')


def check_tables(groups):
    with (HERE/'environment.csv').open() as f:
        env = {(r['scenario'],int(r['tick'])):r for r in csv.DictReader(f)}
    assert len(env)==1539
    with (HERE/'ledger.csv').open() as f, (HERE/'carbon.csv').open() as g:
        count = 0
        for r,c in zip(csv.DictReader(f),csv.DictReader(g),strict=True):
            count += 1
            case, t, s = r['scenario'], int(r['tick']), int(r['scale'])
            x = env[case,t]
            assert all(c[k]==r[k] for k in ('scenario','tick','scale'))
            assert all(int(r[k])==s*int(x[j]) for k,j in
                       [('capacity','capacity'),('founders','introduced'),('quota','quota')])
            assert int(c['quota'])==4*int(r['closing'])
            assert int(c['live_out'])+int(c['detritus_out'])+int(c['bound'])==s*int(x['organic_C'])
            assert int(c['live_in'])+int(c['founder'])+int(c['uptake'])-int(c['turnover'])==int(c['live_out'])
            assert (int(c['detritus_in'])+int(c['net_supply'])-int(c['withdrawals'])-int(c['founder'])
                    -int(c['uptake'])+int(c['turnover'])==int(c['detritus_out']))
            assert (int(r['closing'])-int(r['opening'])-int(r['founders']))*1000 == (
                int(r['carry_in'])+int(r['logistic'])-int(r['loss'])-int(r['carry_out']))
            if s==1:
                assert r['closing']==x['observed'] and c['live_out']==x['living_C']
        assert count==6156
    for case,steps in zip(SCENARIOS,[(64,78,92,104),(106,119,132,None),(57,75,88,101)],strict=True):
        for scale,expected in zip(SCALES,steps,strict=True):
            runs = trajectory(groups[case],scale,'joint',1)
            assert next((i for i,b in enumerate(runs,1) if b.zero_substep),None)==expected
    for n,expected in [(16,(0,15853)),(32,(1,138))]:
        assert trajectory(groups['iceOff'],100,'joint',n)[134][:2]==expected
    assert sum(int(x['remaining_H2'])==0 for (case,t),x in env.items()
               if case=='iceOff' and t>=64)==51
    print(count, 'demographic and carbon balances checked')


def export(rows, scale, order, steps):
    writer = csv.writer(sys.stdout,lineterminator='\n')
    writer.writerow('tick opening founders K growth mortality carry_in logistic loss closing carry_out denominator zero_substep zero_stage'.split())
    n = carry = 0
    for t,b in enumerate(trajectory(rows,scale,order,steps),1):
        x = rows[t]
        writer.writerow([t,n,x['founders']*scale,x['capacity']*scale,x['growth'],x['mortality'],
                         carry,b.growth_num,b.loss_num,b.count,b.carry,1000*steps,b.zero_substep,b.zero_stage])
        n,carry = b.count,b.carry


if __name__ == '__main__':
    if not __debug__:
        raise SystemExit('Run with assertions enabled')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--trace',choices=SCENARIOS)
    parser.add_argument('--scale',type=int,choices=SCALES,default=1)
    parser.add_argument('--order',choices=ORDERS,default='joint')
    parser.add_argument('--steps',type=int,choices=[2**i for i in range(10)],default=1)
    args = parser.parse_args()
    if args.trace:
        export(inputs(HERE/'ledger.csv')[args.trace],args.scale,args.order,args.steps)
    else:
        examples()
        check_tables(inputs(HERE/'ledger.csv'))
