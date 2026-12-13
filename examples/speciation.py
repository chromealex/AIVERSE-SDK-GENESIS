"""Extract a checked subset of the USGS PHREEQC aqueous association data."""
from collections import Counter
from decimal import Decimal
import hashlib
from pathlib import Path
import re
import sys

from properties import SYMBOLS

ROOT=Path(__file__).resolve().parents[1]
REVISION="6c411993d25de7443d043fe332b2fb2f4070a460"
SOURCE=f"https://raw.githubusercontent.com/usgs-coupled-subtrees/phreeqc3-database/{REVISION}/minteq.v4.dat"
DIGEST="499955bb9fa076feabca3b79c28caf90ba0f80a38664ac4d58a881258b9dfe89"
ALLOWED=set(SYMBOLS)
LLNL=SOURCE.replace("minteq.v4.dat","llnl.dat")
LLNL_DIGEST="1324b807f0f864806fc42df308f6ca7c5e8ce2ed8060d76351452f76beeb819b"


def species(text):
    """Parse explicit formulae only. Alias names and free electrons are rejected."""
    m=re.fullmatch(r"([A-Z(][A-Za-z0-9()]*)(?:([+-])([1-9]\d*)?)?",text)
    if not m:
        raise ValueError("Unsupported species")
    formula,sign,n=m.groups()
    charge=0 if not sign else (1 if sign=="+" else -1)*int(n or 1)
    stack=[Counter()]
    i=0
    while i<len(formula):
        if formula[i]=="(":
            stack.append(Counter())
            i+=1
            continue
        token=re.compile(r"([A-Z][a-z]?|\))([1-9]\d*)?").match(formula,i)
        if not token:
            raise ValueError("Unknown notation")
        item,count=token.groups()
        if item==")" and len(stack)>1 and stack[-1]:
            atoms=stack.pop()
        elif item in ALLOWED:
            atoms={item:1}
        else:
            raise ValueError("Unknown element or grouping")
        for symbol,value in atoms.items():
            stack[-1][symbol]+=value*int(count or 1)
        i=token.end()
    if len(stack)!=1 or not stack[0]:
        raise ValueError("Unclosed grouping")
    return stack[0],charge


def side(text):
    atoms=Counter()
    terms=[]
    charge=0
    for term in text.split(" + "):
        match=re.fullmatch(r"(?:([1-9]\d*)\s*)?([A-Z(].*)",term)
        if not match:
            raise ValueError("Invalid term")
        coefficient=int(match[1] or "1")
        name=match[2]
        group,q=species(name)
        for symbol,count in group.items():
            atoms[symbol]+=count*coefficient
        charge+=q*coefficient
        terms.append((name,coefficient))
    return terms,atoms,charge


def equation(text):
    left,right=text.split(" = ")
    lhs,a,q=side(left)
    rhs,b,r=side(right)
    if a!=b or q!=r or sorted(lhs)==sorted(rhs):
        raise ValueError("Unbalanced or identity reaction")
    def render(terms):
        return " + ".join((str(n) if n!=1 else "")+name for name,n in terms)
    return render(lhs)+" = "+render(rhs)," ".join(s for s in SYMBOLS if s in a)


def extract(raw):
    if hashlib.sha256(raw).hexdigest()!=DIGEST:
        raise ValueError("Expected original minteq.v4.dat from "+SOURCE)
    source=raw.decode("latin1").splitlines()
    start=source.index("SOLUTION_SPECIES")
    stop=source.index("PHASES",start)
    boundaries=[i for i in range(start,stop) if "=" in source[i].split("#")[0]]+[stop]
    rows={}
    for i,j in zip(boundaries,boundaries[1:]):
        block=source[i+1:j]
        fields=[s.split("#")[0].strip().lower().split() for s in block]
        if any(f and f[0] in ("-no_check","-analytic") for f in fields):
            continue
        values=[f[1] for f in fields if len(f)==2 and f[0]=="log_k"]
        if len(values)!=1 or not Decimal(values[0]).is_finite():
            raise ValueError(f"Invalid log_k at line {i+1}")
        # log_k is nominally defined at 25 C. Exclude explicit metadata
        # inconsistent with the dilute, 25 C reference.
        metadata=[s.split(":",1)[1].split() for s in block if "#T and ionic strength:" in s]
        if any(pair and pair!=["0.00","25.0"] for pair in metadata):
            continue
        text=" ".join(source[i].split("#")[0].split())
        if re.search(r"(?:^| )(?:H2|O2|e-)(?: |$)",text):
            continue
        try:
            label,symbols=equation(text)
        except ValueError:
            continue
        value=Decimal(values[0])
        if label in rows and value!=rows[label][0]:
            raise ValueError(f"Conflicting constants for {label}")
        rows[label]=value,symbols
    return rows


def supplements(raw,primary):
    if hashlib.sha256(raw).hexdigest()!=LLNL_DIGEST:
        raise ValueError("Expected original llnl.dat from "+LLNL)
    source=raw.decode("latin1").splitlines()
    start=source.index("SOLUTION_SPECIES")
    stop=source.index("PHASES",start)
    boundaries=[i for i in range(start,stop) if "=" in source[i].split("#")[0]]+[stop]
    covered=set(s for _,v in primary.values() for s in v.split())
    rows={}
    for i,j in zip(boundaries,boundaries[1:]):
        block=source[i+1:j]
        fields=[s.split("#")[0].strip().lower().split() for s in block]
        if any(f and f[0] in ("-no_check","-mass_balance","-add_logk") for f in fields):
            continue
        if any("Range:" in s and not re.search(r"Range:\s*(?:0|25)-(?:150|200|300)\s*$",s) for s in block):
            continue
        text=" ".join(source[i].split("#")[0].split())
        if re.search(r"(?:^| )(?:H2|O2|e-)(?: |$)",text):
            continue
        try:
            label,symbols=equation(text)
        except ValueError:
            continue
        if set(symbols.split())<=covered:
            continue
        values=[f[1] for f in fields if len(f)==2 and f[0]=="log_k"]
        if len(values)!=1 or not Decimal(values[0]).is_finite():
            raise ValueError(f"Invalid LLNL log_k at line {i+1}")
        value=Decimal(values[0])
        if label in primary or (label in rows and value!=rows[label][0]):
            raise ValueError(f"Conflicting constants for {label}")
        rows[label]=value,symbols
    return rows


def masters(raw):
    source=raw.decode("latin1").splitlines()
    start=source.index("SOLUTION_MASTER_SPECIES")
    stop=source.index("SOLUTION_SPECIES",start)
    return {f[0] for s in source[start+1:stop] if (f:=s.split("#")[0].split()) and f[0] in SYMBOLS}


def checks(rows):
    for text in ("H2O = OH-","H2O = OH- + H","2H+ = 2H+","Fe+3 + e- = Fe+2",
                 "Xx = Xx+ + H+","(NH4 = NH4+","0H2O = H2O"):
        try:
            equation(text)
        except ValueError:
            continue
        raise ValueError("Accepted invalid reaction "+text)
    if species("Al2(SO4)3")!=({"Al":2,"S":3,"O":12},0):
        raise ValueError("Bad group count")
    for label,(value,symbols) in rows.items():
        if equation(label)!=(label,symbols):
            raise ValueError("Round-trip failure")
    if rows["H+ + CO3-2 = HCO3-"]!=(Decimal("10.329"),"H C O"):
        raise ValueError("Carbonate benchmark failed")
    if rows["H2O = OH- + H+"]!=(Decimal("-13.997"),"H O"):
        raise ValueError("Water benchmark failed")


def generate(rows,first):
    out=["#pragma once","// Generated by examples/speciation.py from "+SOURCE,
         "// SHA256 "+DIGEST,"// Supplement from "+LLNL,"// SHA256 "+LLNL_DIGEST,
         "#include <array>","#include <cstddef>","#include <string_view>","",
         "namespace aiverse::genesis {","struct Equilibrium {",
         "    std::string_view equation;","    double logK;","    std::string_view symbols;",
         "};","inline constexpr std::size_t minteqCount="+str(first)+";",
         "inline constexpr std::array<Equilibrium,"+str(len(rows))+"> equilibria{{"]
    for index,(label,(value,symbols)) in enumerate(rows.items()):
        if index==first:
            out.append("    // LLNL supplementary systems")
        out.append(f'    {{"{label}",{value:f},"{symbols}"}},')
    out.extend(["}};","inline constexpr std::string_view equilibriumSource(std::size_t i) {",
                '    return i<minteqCount ? "minteq.v4.dat" : i<equilibria.size() ? "llnl.dat" : "";',
                "}","} // namespace aiverse::genesis",""])
    return "\n".join(out)


if __name__=="__main__":
    if len(sys.argv)!=3:
        raise SystemExit("Pass original files from "+SOURCE+" and "+LLNL)
    raw,second=[Path(p).read_bytes() for p in sys.argv[1:]]
    primary=extract(raw)
    extra=supplements(second,primary)
    rows=primary|extra
    checks(rows)
    symbols=set(s for _,v in rows.values() for s in v.split())
    known=masters(raw)|masters(second)
    if not symbols<=known:
        raise ValueError("Unexpected element "+str(symbols-known))
    (ROOT/"src/SpeciationData.h").write_text(generate(rows,len(primary)),encoding="utf-8")
    print(len(primary),"MINTEQ +",len(extra),"LLNL for",len(symbols),"elements")
    for label,group in [("included",symbols),("filtered",known-symbols),("absent",set(SYMBOLS)-known)]:
        print(label,len(group)," ".join(s for s in SYMBOLS if s in group))
