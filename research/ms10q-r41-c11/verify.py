from pathlib import Path
import json
import sys
import unittest
from morphospace.r4.search_cost import Query,Refinement,profile,LIMITS

folder=Path(__file__).parent


def read(path):
    data={}
    for line in path.read_text().splitlines():
        r=json.loads(line)
        key=r['version'],r['case']
        if key in data or r['stats']['elapsed_ns']<=0 or r['stats']['python_peak_bytes']<=0:
            raise ValueError('invalid synthetic record')
        data[key]=r['report']
    return data


class Test(unittest.TestCase):
    def test_limit(self):
        for kind in ('unknown','overlap'):
            q=Query()
            for phase,n in [('legacy',27),('analytic',124),('dyadic',3972)]:
                for _ in range(n):
                    q.point(phase)
                    q.field()
            self.assertEqual(q.remaining,0)
            self.assertEqual(q.finish(kind)['exhausted'],kind=='unknown')
            self.assertRaises(ValueError,q.point,'dyadic')
        q=Query()
        for _ in range(4096):
            q.point('dyadic',8)
        self.assertRaises(ValueError,q.point,'dyadic',8)
        self.assertEqual(q.report()['kind'],'unknown')
        self.assertEqual(q.report()['extra'],4096)

    def test_invalid(self):
        for depth in (-1,True,9,1.5):
            self.assertRaises(ValueError,Query().point,'dyadic',depth)
        q=Query()
        q.point('dyadic')
        self.assertRaises(ValueError,q.point,'legacy')
        self.assertRaises(ValueError,Query().finish,'overlap')
        self.assertRaises(ValueError,Query().field)
        self.assertRaises(ValueError,Refinement,dict({'max_'+k:n for k,n in LIMITS.items()},max_nodes=1000001))
        stats={}
        self.assertRaises(ZeroDivisionError,profile,lambda:1/0,stats)
        self.assertFalse(stats['completed'])

    def test_totals(self):
        r=json.loads((folder/'aggregate.json').read_text())
        c=r['counts']
        self.assertEqual((r['jobs'],r['links'],r['contact_refusals'],r['trees_started']),(6,109,6,0))
        self.assertIsNone(r['measured_tree_cost'])
        self.assertEqual((c['overlap_overlap'],c['unknown_overlap'],c['unknown_unknown']),(92,8,9))
        self.assertEqual(c['field_calls'],2*(c['legacy']+c['analytic']+c['dyadic']))
        self.assertEqual(c['exhausted'],9)
        self.assertLessEqual(c['max_depth'],8)
        self.assertEqual(c['max_extra'],4096)

    def test_synthetic(self):
        rows=read(folder/'runs.jsonl')
        self.assertEqual(len(rows),22)
        if repeat:
            self.assertEqual(read(Path(repeat)),rows)
        for version in ('r4','r41'):
            self.assertEqual(rows[version,'gap']['kind'],'gap')
            self.assertEqual(rows[version,'touch']['kind'],'unknown')
            self.assertEqual(rows[version,'early']['extra'],0)
            self.assertEqual(rows[version,'early']['kind'],'overlap')
            for name in LIMITS:
                r=rows[version,name]
                self.assertEqual(r[name],10)
                self.assertNotEqual(r['outcome'],'ok')
            m=rows[version,'mesh']
            self.assertEqual(m['nodes'],1+8*m['split'])
            self.assertEqual(m['nodes'],m['leaves']+m['split']+m['skip'])
        for name in ('centre','axis'):
            self.assertEqual(rows['r4',name]['kind'],'unknown')
            self.assertEqual(rows['r41',name]['kind'],'overlap')
        m=rows['r41','multi']
        self.assertEqual(m['analytic']+m['dyadic'],4096)
        self.assertTrue(m['exhausted'])
        self.assertEqual(m['kind'],'unknown')
        self.assertEqual(m['field_calls'],2*(m['legacy']+4096))


if __name__=='__main__':
    repeat=sys.argv.pop() if len(sys.argv)>1 else None
    unittest.main()
