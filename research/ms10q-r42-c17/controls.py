from copy import deepcopy
from certificates import need,validate


class Fixture:
    @staticmethod
    def distance(pr,p):
        return p[0]-1

    @staticmethod
    def bounds(pr,p,q):
        return p[0]-1,q[0]-1

    @staticmethod
    def witness(pr,p):
        v=p[0]-1
        return dict(kind="inside",value=v,lower=v,upper=v,margin=-v)

    @staticmethod
    def interior(pr,p):
        return p[0]<1


def synthetic():
    owners=("x","y")
    prim=[dict(owner=o,lo=(-2,)*3,hi=(2,)*3) for o in owners]
    row=dict(kind="overlap",point=(0,)*3,indices=(0,1),owners=owners,values=(-1,-1),
             proof=dict(nodes=0,depth=0,sha256="0"*64,reason="fixture"))
    need(validate(Fixture,prim,owners,row)==1,"positive")
    mutations=[("indices",(1,0)),("indices",(-1,0)),("point",(1,0,0)),
               ("point",(0,2,0)),("point",(float("nan"),0,0)),("values",(-1,0)),
               ("kind","gap"),("kind","tangent"),("kind","unknown"),("nodes",16385),
               ("depth",49),("nodes",True),("sha256","1"*63),("reason","")]
    for k,v in mutations:
        copy=deepcopy(row)
        (copy["proof"] if k in row["proof"] else copy)[k]=v
        try:
            validate(Fixture,prim,owners,copy)
        except ValueError:
            continue
        raise AssertionError("mutation passed")
    print("synthetic negative checks",len(mutations))


if __name__=="__main__":
    synthetic()
