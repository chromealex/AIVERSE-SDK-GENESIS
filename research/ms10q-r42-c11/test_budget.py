import unittest
from budget import Meter, EXTRA, POPS


def start(n=0):
    m = Meter()
    m.event("owners", ("a","b"))
    for i in range(n):
        m.event("root", (i,n), (0.,)*3, (1.,)*3)
    return m


def pop(m, action, detail=None):
    ids, lo, hi, depth = m.queue[0]
    m.event("cell",ids,depth,lo,hi,(1.,0.) if action=="exclude" else (0.,0.),action,detail)


def end(m, kind, reason):
    nodes, depth = m.c["cell"], m.c["peakDepth"]
    m.event("end",kind,reason,nodes,depth,len(m.queue))
    return dict(kind=kind, proof=dict(nodes=nodes,depth=depth,reason=reason,sha256=m.hexdigest()))


class Accounting(unittest.TestCase):
    def test_limit(self):
        for hit in (False, True):
            m = start(POPS+1)
            for _ in range(POPS-1):
                pop(m,"exclude")
            pop(m,"inside" if hit else "exclude")
            record = end(m,"overlap","cell") if hit else end(m,"unknown","budget")
            self.assertEqual(m.finish(record)["admitted"],hit)
            record["proof"]["nodes"] -= 1
            with self.assertRaises(ValueError):
                m.finish(record)

    def test_excess(self):
        m = start()
        for _ in range(EXTRA):
            m.event("extra",(1,2),(),(),False)
        with self.assertRaises(ValueError):
            m.event("extra",(1,2),(),(),False)
        m = start(POPS+1)
        for _ in range(POPS):
            pop(m,"exclude")
        with self.assertRaises(ValueError):
            pop(m,"exclude")

    def test_unresolved(self):
        m = start(2)
        pop(m,"collapse")
        pop(m,"tangent")
        with self.assertRaises(ValueError):
            end(m,"tangent","exact")
        with self.assertRaises(ValueError):
            end(start(1),"unknown","budget")
        with self.assertRaises(ValueError):
            end(start(1),"gap","cover")

    def test_depth(self):
        m = start(1)
        for i in range(48):
            pop(m,"split",(0,1.-2.**(-i-1)))
            pop(m,"exclude")
        pop(m,"depth")
        self.assertFalse(m.finish(end(m,"unknown","depth"))["admitted"])

    def test_fifo(self):
        with self.assertRaises(ValueError):
            start(2).event("cell",(1,2),0,(0.,)*3,(1.,)*3,(0.,0.),"collapse",None)


if __name__ == "__main__":
    unittest.main()
