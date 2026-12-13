"""Local arithmetic microbenchmark only. Timing varies, no pass/fail threshold."""
import statistics
import timeit
import sys
from grid import HERE
sys.path.insert(0,str(HERE.parent/"biosphere"))
from audit import balance
from population.budget import Stock, integrate, adaptive
from population.stochastic import Process

def run():
    x = Stock(8.,4.,2.)
    jobs = {"legacy": lambda:balance(1,14,84,93,1),
            "continuous":lambda:integrate(x,1.,500.,1.,8.),
            "packet":lambda:integrate(x,1.,500.,1.,8.,quantum=.004),
            "packet16":lambda:integrate(x,1.,500.,1.,8.,quantum=.004,steps=16),
            "adaptive":lambda:adaptive(x,1.,500.,1.,8.),
            "birth_death":lambda:Process(.077,.093,1.).moments(1)}
    for name,job in jobs.items():
        n = 30 if name=="adaptive" else 1000
        us = 1e6*statistics.median(timeit.repeat(job,number=n,repeat=5))/n
        print(name,round(us,3),"microseconds")

if __name__=="__main__":
    run()
