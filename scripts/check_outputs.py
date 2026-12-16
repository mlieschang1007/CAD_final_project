"""Independent audit of CLI outputs. Runs outside the timed experiment."""
import json
import subprocess
from collections import defaultdict
from pathlib import Path
from summarize import read, save, folder, METHODS, metrics


def audit(meta, summary):
    name = meta["case"]
    path = folder/"cases"/(name+".txt")
    lines = iter(path.read_text().splitlines())
    assert next(lines) == "CAD5 1"
    def block():
        return [next(lines).split() for _ in range(int(next(lines).split()[1]))]
    units = dict(block())
    values = {v:(u,int(b),int(d)) for v,u,b,d in block()}
    ops = {op:(u,a,b) for op,t,u,a,b,z in block()}
    ports = defaultdict(set)
    for u,a,b in ops.values():
        ports[a].add((u,0))
        ports[b].add((u,1))
    peak = max(sum(l <= t <= h for _,l,h in values.values()) for _,t,_ in values.values())
    records = []
    for i,method in enumerate(METHODS):
        binding = "leftedge" if i<2 else "cofamily"
        mode = "none" if i%2 == 0 else "greedy"
        output = Path("build/audit.json")
        subprocess.run(["build/cad5","solve","--method",binding,"--pa",mode,
                        "--input",str(path),"--output",str(output)],check=True,timeout=60)
        obj = json.loads(output.read_text())
        assert (obj["method"],obj["pa"]) == (binding,mode)
        regs, flags = obj["binding"],obj["swap"]
        assert regs.keys() == values.keys() and flags.keys() == ops.keys()
        assert set(regs.values()) == set(range(peak))
        chains, sources = defaultdict(list), defaultdict(set)
        for v,(unit,b,d) in values.items():
            chains[regs[v]].append((b,d,v))
            if unit != "-":
                sources[regs[v]].add(unit)
        savings = bonus = 0
        for chain in chains.values():
            chain.sort()
            for (_,end,x),(start,_,y) in zip(chain,chain[1:]):
                assert end < start
                writers = {values[x][0],values[y][0]} - {"-"}
                savings += len(ports[x] & ports[y]) - int(len(writers)>1)
                bonus += 2*(len(ports[x])+len(ports[y])) + len({u for u,p in ports[x]|ports[y]})
        reads = defaultdict(set)
        for op,(unit,a,b) in ops.items():
            if flags[op]:
                assert mode == "greedy" and units[unit] in ("ADD","MUL")
                a,b = b,a
            reads[unit,0].add(regs[a])
            reads[unit,1].add(regs[b])
        dual = {(u,r) for u in units for r in reads[u,0] & reads[u,1]}
        if i%2 == 0:
            original, before = regs, dual
        else:
            assert regs == original and dual <= before
        def counts(groups,prefix):
            widths = [len(s) for s in groups.values() if len(s)>1]
            assert obj[prefix+"_mux_count"] == len(widths) and obj[prefix+"_mux_inputs"] == sum(widths)
            return sum(map(len,groups.values())),widths
        w,ww = counts(sources,"write")
        r,rw = counts(reads,"read")
        widths = ww+rw
        actual = [peak,w,r,w+r,len(widths),sum(widths),max(widths,default=0),len(dual)]
        keys = ("register_count write_connections read_connections connectivity_total "
                "physical_mux_count physical_mux_inputs max_mux_width dual_port_count").split()
        assert actual == [obj[k] for k in keys] == [int(summary[name,method][k]) for k in metrics]
        if i == 0:
            left = savings,bonus
        if i >= 2:
            scale = obj["cost_scale"]
            left_cost = -scale*left[0]-left[1]
            cost = -scale*savings-bonus
            assert cost == obj["pairwise_cost"] and cost <= left_cost
        records.append(dict(case=name,method=method,status="PASS",swaps=sum(flags.values()),
                            pair_savings=savings,secondary=bonus))
    for row in records:
        row.update(scale=scale,chain_cost=-scale*row["pair_savings"]-row["secondary"])
    return records


if __name__ == "__main__":
    summary = {(r["case"],r["method"]):r for r in read("summary.csv")}
    records = []
    for meta in read("benchmarks.csv"):
        records.extend(audit(meta,summary))
    save(folder/"verification.csv",records)
    print("CLI checks passed:",len(records))
