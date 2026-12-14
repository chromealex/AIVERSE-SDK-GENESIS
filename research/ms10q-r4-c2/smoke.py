from morphospace.r4.refine import prepare

p=dict(lo=(0,)*3,hi=(.25,)*3,radius=.125)
f=prepare([p],dict(samples_per_radius=4))
assert f((0,)*3,1,(1,)*8)=="split"
assert f((0,)*3,.03125,(1,)*8)=="leaf"
assert f((2,)*3,1,(1,)*8)=="skip"
assert f((0,)*3,1,(-1,)*8)=="split"
print("R4 C2 smoke OK")
