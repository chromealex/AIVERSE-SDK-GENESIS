from pathlib import Path
import json
import re
import sys
import tracemalloc
import unittest
from morphospace.r4 import budget as b


def signatures(path):
    rows=[json.loads(line) for line in path.read_text().splitlines()]
    result=[]
    for row in rows:
        for key in ('elapsed_ns','python_peak_bytes','rss_peak_bytes'):
            if row.pop(key)<=0:
                raise ValueError('missing observation')
        result.append(row)
    return result


class Tests(unittest.TestCase):
    def test_registered_caps(self):
        names={'cactus-like':'cactus','terrestrial hexapod':'hexapod'}
        table=re.findall(r'^\| ([^|]+) \| (\d+) \|$',Path('docs/morphospace-q1.md').read_text(),re.M)
        self.assertEqual(len(table),14)
        self.assertEqual({names.get(k.lower(),k.lower()):int(n) for k,n in table},b.CAPS)
        for a,x in b.CAPS.items():
            self.assertEqual(b.limit(a),x)
            for c,y in b.CAPS.items():
                self.assertEqual(b.limit(a,c),min(900000,x+y))

    def test_boundary(self):
        for k,n in b.LIMITS.items():
            name=k[4:]
            c=b.Counter(b.LIMITS,900000)
            c.charge(name,n)
            self.assertRaises(ValueError,c.charge,name)
            self.assertRaises(ValueError,c.acquire,1)
            self.assertEqual(c.report()[name],n)
            self.assertEqual(c.report()['failure'],dict(reason=k,attempted=n+1))
            self.assertRaises(ValueError,b.Counter,dict(b.LIMITS,**{k:n+1}),900000)
        for invalid in (True,0,-1,1.5):
            self.assertRaises(ValueError,b.Counter,b.LIMITS,invalid)
            self.assertRaises(ValueError,b.Counter(b.LIMITS,1).charge,'nodes',invalid)
        c=b.Counter(b.LIMITS,1)
        self.assertRaises(ValueError,c.charge,'triangles',2)
        self.assertEqual(c.report()['triangles'],0)

    def test_memory(self):
        c=b.Counter(b.LIMITS,100)
        c.acquire(24)
        c.acquire(12)
        c.release(36)
        self.assertEqual(c.report()['payload_peak_bytes'],36)
        self.assertEqual(c.report()['payload_live_bytes'],0)
        self.assertRaises(ValueError,c.release,1)
        stats={}
        self.assertRaises(ZeroDivisionError,b.measure,lambda:1/0,stats)
        self.assertFalse(stats['completed'])
        self.assertFalse(tracemalloc.is_tracing())
        self.assertRaises(ValueError,b.measure,lambda:1,stats)

    def test_record(self):
        rows=signatures(Path(__file__).with_name('runs.jsonl'))
        self.assertEqual(len(rows),8)
        self.assertEqual(rows[0],rows[5])
        self.assertEqual(rows[6],rows[7])
        for i in (0,6):
            self.assertTrue(rows[i]['completed'])
            self.assertEqual(rows[i]['triangles'],540)
        for r,k in zip(rows[1:5],b.LIMITS):
            self.assertEqual(r['failure'],dict(reason=k,attempted=11))
            self.assertFalse(r['completed'])
            self.assertEqual(r[k[4:]],10)
        if replay:
            self.assertEqual(rows,signatures(Path(replay)))


if __name__=='__main__':
    replay=sys.argv.pop() if len(sys.argv)>1 else None
    unittest.main()
