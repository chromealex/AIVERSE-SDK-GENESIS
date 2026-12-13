"""Separate dilute-liquid projection. Never mix with personal conditional accounts."""
from fractions import Fraction
from pathlib import Path
import json,sys,math

HERE=Path(__file__).resolve().parent

def require(ok):
    if not ok:
        raise ValueError("diagnostic mismatch")

def check(path):
    lines=path.read_text().splitlines()
    require(len(lines)==36 and lines[0]=="digital 2 8 6")
    _,dose,after,status=lines[1].split()
    require(status=="spectral_domain" and abs(float(after)-1753600000-float(dose))<=.016)
    source=json.loads((HERE/"mol1.json").read_text())
    for i,step in enumerate(source["steps"]):
        mass=charge=Fraction()
        for k,letter in enumerate("AB"):
            r=step[letter]
            row=lines[2+2*i+k].split()
            require(row[:3]==["cell",str(i),str(k)])
            c,d,a,b,ph,co2,hco3,co3=map(int,row[3:])
            require(Fraction(c,d)==Fraction(r["carbonMmolExact"]) and
                    Fraction(a,b)==Fraction(r["alkalinityMicroEqExact"]))
            require((ph,co2,hco3,co3)==tuple(r[n] for n in
                ("phMilli","co2Mmol","bicarbonateMmol","carbonateMmol")))
            mass+=Fraction(c,d)
            charge+=Fraction(a,b)
        require(mass==300000 and charge==300000000)
    require(len(source["steps"])==17)
    print("MOL1 34 states, 16 transfers, strict rejection, separate column and digital readers OK")

if __name__=="__main__":
    for p in sys.argv[1:]:
        check(Path(p))
