"""Run from the repository root with the project virtual environment."""
import argparse
import csv
import random
import subprocess
from collections import Counter
from pathlib import Path
from statistics import mean

ROOT = Path("results")
METHODS = ["M1", "M2", "M3", "M4"]
FIELDS = "binding_ns pa_ns registers write read total mux inputs width dual pairwise".split()
DEFAULT = (12, 8, 1, 0.5)
# window, FU count, additional sink reads per pair, commutative FU fraction
VARIANTS = {"short": (4,8,1,.5), "long": (40,8,1,.5),
            "few_fu": (12,4,1,.5), "many_fu": (12,16,1,.5),
            "sparse": (12,8,0,.5), "dense": (12,8,2,.5),
            "fixed": (12,8,1,0), "comm": (12,8,1,1)}


def generate(n, seed, variant, folder):
    window, units, extra, ratio = VARIANTS.get(variant, DEFAULT)
    name = f"{variant}_{n}_{seed}"
    path = folder / (name + ".txt")
    rng = random.Random(seed)
    types = ["ADD" if i < units*ratio else "SUB" for i in range(units)]
    random.Random(seed+100).shuffle(types)
    births, ends, producers = [0,0], [0,0], ["-","-"]
    ops, uses = [], Counter()
    # Independent streams keep the main schedule and FU choices paired.
    fu_rng = [random.Random(seed+200+j) for j in range(3)]
    for i in range(2,n):
        a, b = i-1, int(rng.random()*min(i-1,window))
        b = i-2-b
        if rng.random() < .5:
            a,b = b,a
        cycle = 3*(i-1)
        for j in reversed(range(extra+1)):
            u = fu_rng[j].randrange(units)
            ops.append((cycle-j,u,a,b,"-" if j else f"v{i}"))
            uses.update([a,b])
        births.append(cycle)
        ends.append(cycle)
        ends[a] = ends[b] = cycle
        producers.append(f"u{u}")
    lines = ["CAD5 1",f"FU {units}"] + [f"u{i} {t}" for i,t in enumerate(types)]
    lines += [f"VALUE {n}"] + [f"v{i} {producers[i]} {births[i]} {ends[i]}" for i in range(n)]
    lines += [f"OP {len(ops)}"] + [f"o{i} {t} u{u} v{a} v{b} {z}"
                                   for i,(t,u,a,b,z) in enumerate(ops)]
    path.write_text("\n".join(lines+["END",""]), encoding="ascii")
    k = max(sum(b <= t <= d for b,d in zip(births,ends)) for t in births)
    overlaps = sum(d >= births[j] for i,d in enumerate(ends) for j in range(i+1,n))
    active = len({op[1] for op in ops})
    meta = dict(case=name,variant=variant,n=n,seed=seed,window=window,units=units,
                extra=extra,comm_setting=ratio,ops=len(ops),active_fu=active,k=k,
                overlap=overlaps/(n*(n-1)/2),reuse=len(ops)/active,
                fanout=sum(uses.values())/n,max_fanout=max(uses.values()),
                comm=mean(types[u]=="ADD" for _,u,*_ in ops))
    return path,meta


def save(path, rows, fields=None):
    with path.open("w",newline="",encoding="utf-8") as out:
        writer = csv.DictWriter(out,fieldnames=fields or list(rows[0]),lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


def run(path, meta, repeat, timeout):
    rows, references = [], {}
    for trial in range(repeat):
        for slot in range(4):
            method = METHODS[(slot+trial)%4]
            row = dict(case=meta["case"],method=method,trial=trial+1,status="PASS",error="")
            rows.append(row)
            try:
                proc = subprocess.run(["build/measure",str(path),method],check=True,
                                      capture_output=True,text=True,timeout=timeout)
                parts = proc.stdout.splitlines()
                data = dict(zip(FIELDS,parts[0].split()))
                binding = tuple(parts[1:1+meta["n"]])
                flags = tuple(parts[1+meta["n"]:])
                if int(data["registers"]) != meta["k"] or len(flags) != meta["ops"]:
                    raise ValueError("peak or operation mismatch")
                key = "left" if method in ("M1","M2") else "weighted"
                if references.setdefault(key,binding) != binding:
                    raise ValueError("binding mismatch")
                signature = (parts[0].split()[2:],flags)
                if references.setdefault(method,signature) != signature:
                    raise ValueError("non-deterministic solution")
                row.update(data,total_ns=int(data["binding_ns"])+int(data["pa_ns"]))
            except subprocess.TimeoutExpired:
                row["status"] = "TIMEOUT"
            except (subprocess.CalledProcessError, ValueError) as e:
                row.update(status="FAIL",error=getattr(e,"stderr",str(e)).strip())
    return rows


if __name__ == "__main__":
    arg = argparse.ArgumentParser()
    arg.add_argument("phase",choices=["pilot","formal"])
    arg.add_argument("--timeout",type=float,default=60)
    arg.add_argument("--sizes",type=int,nargs="+",default=[20,50,100,200,500,1000])
    args = arg.parse_args()
    pilot = args.phase == "pilot"
    seeds = [42] if pilot else [42,43,44]
    plan = [(n,s,"base") for n in args.sizes for s in seeds]
    if not pilot:
        plan += [(100,s,v) for v in VARIANTS for s in seeds]
    folder = ROOT / args.phase
    cases = folder / "cases"
    cases.mkdir(parents=True,exist_ok=True)
    raw, manifest = [], []
    for n,seed,variant in plan:
        path,meta = generate(n,seed,variant,cases)
        manifest.append(dict(meta,timeout_s=args.timeout))
        save(folder/"benchmarks.csv",manifest)
        rows = run(path,meta,1 if pilot else 3,args.timeout)
        raw.extend(rows)
        save(folder/"raw.csv",raw,["case","method","trial","status","error"]+FIELDS+["total_ns"])
        print(meta["case"],Counter(r["status"] for r in rows),
              [round(r.get("total_ns",0)/1e6,3) for r in rows[:4]],flush=True)
