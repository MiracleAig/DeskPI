#!/usr/bin/env python3
"""Foreground development sampler; never installed as a service."""
import argparse,json,os,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--name',default='appdeskpi');p.add_argument('--seconds',type=float,default=10);args=p.parse_args()
pids=[]
for proc in Path('/proc').iterdir():
    try:
        if proc.name.isdigit() and (proc/'comm').read_text().strip()==args.name:pids.append(proc)
    except (OSError,ValueError):pass
if len(pids)!=1:raise SystemExit('Expected exactly one '+args.name+' process')
proc=pids[0]
def sample():
    stat=(proc/'stat').read_text().split();memory={line.split(':')[0]:int(line.split()[1]) for line in (proc/'status').read_text().splitlines() if line.startswith(('VmRSS:','VmHWM:'))}
    return int(stat[13])+int(stat[14]),memory
before=sample();start=time.monotonic();time.sleep(args.seconds);after=sample();elapsed=time.monotonic()-start
pss=None
try:pss=int(next(l for l in (proc/'smaps_rollup').read_text().splitlines() if l.startswith('Pss:')).split()[1])
except OSError:pass
memory={line.split(':')[0]:int(line.split()[1]) for line in Path('/proc/meminfo').read_text().splitlines()}
print(json.dumps({'process':args.name,'pid':int(proc.name),'seconds':round(elapsed,3),'rss_kib':after[1]['VmRSS'],'peak_rss_kib':after[1]['VmHWM'],'pss_kib':pss,'cpu_percent_one_core':round((after[0]-before[0])/os.sysconf('SC_CLK_TCK')/elapsed*100,3),'system_used_kib':memory['MemTotal']-memory['MemAvailable'],'swap_used_kib':memory['SwapTotal']-memory['SwapFree']},indent=2))
