from certificates import validate,need
from replay import replay,match
from morphospace.r4 import contacts,field
import schedule41


def cylinder(owner,x,y):
    return dict(owner=owner,lo=(x-1.,y-1.,0.),hi=(x+1.,y+1.,1.),radius=1.,
                _data=((x,y,0.),(x,y,1.),(0.,0.,1.),(1.,0.,0.),(0.,1.,0.),0.,
                       (1.,1.),(1.,1.),1.,None,None))


def test():
    owners=("x","y")
    for x,y,kind in ((1.,0.,"overlap"),(2.,0.,"tangent"),(3.,0.,"gap"),(1.75,1.75,"gap")):
        ps=[cylinder("x",0.,0.),cylinder("y",x,y)]
        result=contacts.prepare(ps)(owners)
        need(result["kind"]==kind,"synthetic classification")
        validate(field,ps,owners,dict(result,owners=owners))
        expected=replay(field,schedule41,ps,owners)
        match(result,expected)
        for key,bad in (("sha256","0"*64),("reason","fake"),("nodes",9999)):
            try:
                match(dict(result,proof=dict(result["proof"],**{key:bad})),expected)
            except ValueError:
                continue
            raise ValueError("unrejected proof")
    print("four analytic cases and twelve corruption controls passed")


if __name__=="__main__":
    test()
