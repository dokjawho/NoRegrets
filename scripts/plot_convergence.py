import sys
import csv
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

args=sys.argv[1:]
out="results/plots/convergence.png"
files=[]
use_time=False
for a in args:
    if a=="--time":
        use_time=True
    elif a.endswith(".png"):
        out=a
    else:
        files.append(a)
if len(files)==0:
    files=["results/csv/kuhn_vanilla.csv","results/csv/kuhn_cfrplus.csv","results/csv/kuhn_linear.csv","results/csv/kuhn_dcfr.csv"]

plt.figure(figsize=(7,5))
for f in files:
    xs=[]
    ys=[]
    for row in csv.DictReader(open(f)):
        if use_time:
            x=float(row["seconds"])
        else:
            x=int(row["iter"])
        y=float(row["exploitability"])
        if y>0 and x>0:
            xs.append(x)
            ys.append(y)
    xs=np.array(xs)
    ys=np.array(ys)
    if use_time:
        big=xs>=xs.max()/100
    else:
        big=xs>=1000
    slope=np.polyfit(np.log10(xs[big]),np.log10(ys[big]),1)[0]
    name=f.split("/")[-1].replace(".csv","")
    print(name,"final exploitability",ys[-1],"slope",round(slope,3))
    plt.loglog(xs,ys,label=name+" (slope "+str(round(slope,2))+")")

if use_time:
    plt.xlabel("training time (seconds)")
else:
    x=np.array([1000,100000])
    plt.loglog(x,0.2*x**-0.5,"k--",alpha=0.5,label="1/sqrt(T) reference")
    plt.xlabel("iterations")
plt.ylabel("exploitability (chips per hand)")
plt.title("CFR convergence")
plt.grid(True,which="both",alpha=0.3)
plt.legend()
plt.savefig(out,dpi=150,bbox_inches="tight")
print("saved",out)