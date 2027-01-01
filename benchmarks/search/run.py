"""Measure the reducers in fresh processes with identical wall limits."""

import argparse
import subprocess
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("build", type=Path)
parser.add_argument("--repeat", type=int, default=3)
args = parser.parse_args()
tests = args.build / "tests"
print("packet,run,mode,in_terms,out_terms,nodes,candidates,states,steps,stop,cpu_ms,wall_ms,peak_KiB")
for name, legs in (("e100_plateau11.json", 5), ("feyncalc5.json", 5),
                   ("tree6_nmhv_split.json.gz", 6)):
    modes = (("legacy", "direct", "greedy", "explore") if legs == 6
             else ("legacy", "greedy", "explore"))
    for run in range(1, args.repeat + 1):
        for mode in modes:
            command = [tests / "measure_search", tests / (name + ".jsonl"), str(legs), mode]
            result = subprocess.run(command, timeout=60, text=True, check=True, stdout=subprocess.PIPE)
            print(f"{name},{run},{result.stdout.strip()}", flush=True)
