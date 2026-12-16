"""Recheck the saved benchmark files and summarize paired measurements."""
from collections import Counter
from csv import DictReader
from statistics import median, mean
from experiment import METHODS, ROOT, save

folder = ROOT / "formal"
pairs = [(1,3),(1,2),(3,4),(2,4),(1,4)]
metrics = "registers write read total mux inputs width dual".split()


def read(name):
    with (folder/name).open(encoding="utf-8") as f:
        return list(DictReader(f))


def audit(meta):
    rows = iter((folder/"cases"/(meta["case"]+".txt")).read_text().splitlines())
    assert next(rows) == "CAD5 1"
    def section(label):
        tag, n = next(rows).split()
        assert tag == label
        return [next(rows).split() for _ in range(int(n))]
    units = dict(section("FU"))
    periods = {v: (int(b),int(d)) for v,_,b,d in section("VALUE")}
    ops = section("OP")
    counts = Counter(v for _,_,_,a,b,_ in ops for v in (a,b))
    last = {v:b for v,(b,_) in periods.items()}
    for _,t,u,a,b,_ in ops:
        for v in (a,b):
            last[v] = max(int(t),last[v])
    assert all(last[v] == d for v,(_,d) in periods.items())
    n = len(periods)
    active = len({o[2] for o in ops})
    intervals = list(periods.values())
    disjoint = sum(d < start for _,d in intervals for start,_ in intervals)
    stats = dict(n=n,units=len(units),ops=len(ops),active_fu=active,
                 overlap=1-2*disjoint/(n*(n-1)),reuse=len(ops)/active,
                 fanout=sum(counts.values())/n,max_fanout=max(counts.values()),
                 comm=mean(units[o[2]] in ("ADD","MUL") for o in ops))
    for key,value in stats.items():
        assert abs(float(meta[key])-value) < 1e-9, (meta["case"],key)


def ratio(x,y):
    return x/y if y else "N/A"


def pct(x,y):
    return 100*(x-y)/x if x else "N/A"


def main():
    manifest, raw = read("benchmarks.csv"), read("raw.csv")
    print("status",Counter(r["status"] for r in raw))
    summary, changes, pa, complete = [], [], [], {}
    for meta in manifest:
        audit(meta)
        name = meta["case"]
        by_method = {}
        for i,m in enumerate(METHODS,1):
            runs = [r for r in raw if r["case"] == name and r["method"] == m]
            if len(runs) != 3 or any(r["status"] != "PASS" for r in runs):
                print("incomplete",name,m)
                continue
            assert {r["trial"] for r in runs} == {"1","2","3"}
            s = dict(case=name,method=m,status="PASS",runs=len(runs))
            for key in metrics:
                assert len({r[key] for r in runs}) == 1
                s[key] = int(runs[0][key])
            assert s["registers"] == int(meta["k"]) and s["write"]+s["read"] == s["total"]
            for key in ["binding","pa","total"]:
                times = [int(r[key+"_ns"])/1e6 for r in runs]
                s[key+"_ms"] = median(times)
                if key == "total":
                    s.update(min_ms=min(times),max_ms=max(times),spread_pct=100*(max(times)-min(times))/median(times))
            summary.append(s)
            by_method[i] = s
        if len(by_method) != 4:
            continue
        complete[name] = by_method
        for a,b in pairs:
            x,y = by_method[a],by_method[b]
            changes.append(dict(case=name,pair=f"M{a}-M{b}",baseline=x["total"],method=y["total"],
                                pct=pct(x["total"],y["total"]),normalized=ratio(y["total"],x["total"])))
            if b == a+1:
                reduction = x["total"]-y["total"]
                assert x["write"] == y["write"] and reduction == x["dual"]-y["dual"] >= 0
                pa.append(dict(case=name,pair=f"M{a}-M{b}",initial_dual=x["dual"],final_dual=y["dual"],
                               upper=x["dual"],reduction=reduction,
                               achieved_pct=100*reduction/x["dual"] if x["dual"] else "N/A"))
    save(folder/"summary.csv",summary)
    save(folder/"paired.csv",changes)
    save(folder/"pa.csv",pa)
    groups = {"all":list(complete)}
    for row in manifest:
        if row["case"] not in complete:
            continue
        tag = row["variant"]
        if tag == "base":
            groups.setdefault("scale",[]).append(row["case"])
            tag += row["n"]
        groups.setdefault(tag,[]).append(row["case"])
    quality, contributions, characteristics = [], [], []
    for group,names in groups.items():
        subset = [r for r in manifest if r["case"] in names]
        stats = {k:mean(float(r[k]) for r in subset) for k in
                 "n ops active_fu k overlap reuse fanout max_fanout comm".split()}
        characteristics.append(dict(group=group,cases=len(names),**stats))
        for i,m in enumerate(METHODS,1):
            rows = [complete[name][i] for name in names]
            results = {k:mean(r[k] for r in rows) for k in metrics}
            for key in ["binding_ms","pa_ms","total_ms","spread_pct"]:
                results[key] = median(r[key] for r in rows)
            results["seed_min_ms"] = min(r["total_ms"] for r in rows)
            results["seed_max_ms"] = max(r["total_ms"] for r in rows)
            quality.append(dict(group=group,method=m,cases=len(names),**results))
        for a,b in pairs:
            label = f"M{a}-M{b}"
            rows = [r for r in changes if r["case"] in names and r["pair"] == label]
            rates = [r["pct"] for r in rows if r["pct"] != "N/A"]
            x,y = [sum(r[key] for r in rows) for key in ["baseline","method"]]
            contributions.append(dict(group=group,pair=label,cases=len(names),valid=len(rates),
                mean_pct=mean(rates) if rates else "N/A",total_pct=pct(x,y),normalized=ratio(y,x),
                wins=sum(v>0 for v in rates),ties=rates.count(0),losses=sum(v<0 for v in rates)))
    save(folder/"quality.csv",quality)
    save(folder/"contributions.csv",contributions)
    save(folder/"characteristics.csv",characteristics)
    for group in ["M1-M2","M3-M4"]:
        rows = [r for r in pa if r["pair"] == group]
        print(group,"upper/reduction",sum(r["upper"] for r in rows),sum(r["reduction"] for r in rows),
              "N/A",sum(not r["upper"] for r in rows))
    print("paired cases",len(complete),"of",len(manifest))


if __name__ == "__main__":
    main()
