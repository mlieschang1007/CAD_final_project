"""Compact vector figures from the saved aggregates. No plotting dependencies."""
from math import log10
from html import escape
from summarize import read, folder, METHODS

out = folder / "figures"
out.mkdir(exist_ok=True)
quality = {(r["group"],r["method"]):r for r in read("quality.csv")}
gains = {(r["group"],r["pair"]):float(r["mean_pct"]) for r in read("contributions.csv")}
colors = ["#233c65","#007c83","#cb5e1c","#863d89"]
ink = "#172e44"
sizes = [20,50,100,200,500,1000]
svg = []


def text(x,y,label,size=16,anchor="start",color=ink,weight=400):
    svg.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}" '
               f'text-anchor="{anchor}" font-weight="{weight}">{escape(str(label))}</text>')


def rect(x,y,w,h,c):
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}"/>')


def line(x,y,u,v,c="#d4e0e6",w=1):
    svg.append(f'<path d="M{x},{y} L{u},{v}" stroke="{c}" stroke-width="{w}"/>')


def start(title,sub,h=420):
    svg.clear()
    svg.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="760" height="{h}" '
               f'viewBox="0 0 760 {h}" font-family="Arial, sans-serif">')
    rect(0,0,760,h,"white")
    text(20,29,title,23,weight=700)
    text(20,54,sub,16,color="#465c70")


def finish(name):
    (out/(name+".svg")).write_text("\n".join(svg+["</svg>",""]),encoding="utf-8")


def scale_chart(runtime):
    if runtime:
        start("Algorithm time (ms, log scale)","Median of 3 runs per input, then median across 3 seeds. Binding + optional PA.")
        ticks = [.001,.01,.1,1,10,100,1000,10000]
        def y(v): return 356 - (log10(v)+3)*36
    else:
        start("Total connectivity (distinct connections)","Mean across 3 seeds per size. Same scheduled graphs and initial port order.")
        ticks = range(0,251,50)
        def y(v): return 356-v
    for i,label in enumerate(["M1  Left-edge","M2  Left + PA","M3  k-cofamily","M4  k-cof. + PA"]):
        rect(51+175*i,73,13,13,colors[i])
        text(71+175*i,85,label)
    for t in ticks:
        line(72,y(t),735,y(t))
        text(64,y(t)+5,t,15,"end")
    for i,n in enumerate(sizes):
        text(120+111*i,379,n,16,"middle")
    for j,m in enumerate(METHODS):
        prev = None
        for i,n in enumerate(sizes):
            row = quality["base"+str(n),m]
            v = float(row["total_ms" if runtime else "total"])
            x = 120+111*i
            if runtime:
                if prev:
                    line(*prev,x,y(v),colors[j],4 if j==2 else 2)
                prev = (x,y(v))
                if j == 2:
                    rect(x-5,y(v)-5,10,10,colors[j])
                else:
                    svg.append(f'<circle cx="{x}" cy="{y(v)}" r="3.6" fill="{colors[j]}" stroke="white"/>')
            else:
                rect(x-39+20*j,y(v),17,356-y(v),colors[j])
    text(385,406,"Variables (n)"+("   ·   M3 and M4 nearly coincide" if runtime else ""),16,"middle")
    finish("runtime" if runtime else "connectivity")


scale_chart(False)
scale_chart(True)
start("Contribution to lower connectivity","Mean paired reduction (%) across 42 inputs. Positive values indicate fewer connections.",320)
for i,(pair,label) in enumerate([("M1-M3","Binding alone"),("M1-M2","PA on Left-edge"),
                               ("M3-M4","PA on k-cofamily"),("M2-M4","Binding after PA"),("M1-M4","Combined")]):
    y = 95+41*i
    text(20,y,pair.replace("-"," → "),16,weight=700)
    text(115,y,label)
    v = gains["all",pair]
    rect(270,y-15,39*v,19,colors[3 if i==4 else (1 if i in (1,2) else 0)])
    text(279+39*v,y,f"{v:.2f}%",17,weight=700)
for i in range(0,11,2):
    text(270+39*i,302,i,15,"middle")
line(270,68,270,275,ink)
finish("contributions")

start("Sensitivity to graph characteristics","100 variables · mean paired connectivity reduction (%) over 3 seeds per row",475)
for j,pair in enumerate(["M1-M3","M1-M2","M3-M4","M1-M4"]):
    text(328+115*j,86,pair.replace("-"," → "),16,"middle",weight=700)
features = {r["group"]:r for r in read("characteristics.csv")}
for i,tag in enumerate(["base100","short","long","many_fu","few_fu","sparse","dense","fixed","comm"]):
    r = features[tag]
    label = ["Reference",f'Overlap  {float(r["overlap"]):.1%}',
             f'Reuse  {float(r["reuse"]):g} ops/FU',f'Fanout  {float(r["fanout"]):.2f} reads/value',
             f'Commutative  {float(r["comm"]):.0%}'][(i+1)//2]
    y = 115+36*i
    text(20,y,label,16,weight=700 if not i else 400)
    for j,pair in enumerate(["M1-M3","M1-M2","M3-M4","M1-M4"]):
        v = gains[tag,pair]
        color = "#ffd8bd" if v<0 else "#007774" if v>=12 else "#a6ded7" if v>=8 else "#e4f3f1" if v>0 else "#eff2f5"
        rect(272+115*j,y-21,112,33,color)
        text(328+115*j,y,f"{v:+.2f}" if v else "0.00",17,"middle","white" if v>=12 else ink,700)
r = features["base100"]
text(20,451,f'Reference: {float(r["overlap"]):.1%} overlap, {float(r["reuse"]):g} ops/FU, '
     f'{float(r["fanout"]):.2f} reads/value, {float(r["comm"]):.1%} commutative.',16)
finish("characteristics")
