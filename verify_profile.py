"""Validate a profiler run using the standard library only."""
import argparse
import csv
from collections import Counter
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("output", type=Path, help="Directory containing the four output files")
parser.add_argument("--input", type=Path, default=Path("input.txt"))
args = parser.parse_args()

def rows(filename):
    with (args.output / filename).open() as file:
        return list(csv.DictReader(file, delimiter="\t"))

def require(condition, message):
    if not condition:
        raise SystemExit("FAIL: " + message)

pairs, extra, rounds, skip, repeats = map(int, args.input.read_text().split())
f2 = max(0, rounds - skip)
expected = {
    "main calls square": pairs + extra,
    "main calls cube": pairs,
    "main calls f1 calls square": rounds * repeats,
    "main calls f1 calls cube": rounds * repeats,
    "main calls f2 calls square": f2 * repeats,
    "main calls f2 calls cube": 2 * f2 * repeats,
}
expected = {path: count for path, count in expected.items() if count}
if not expected:
    expected = {"main": 1}
paths = {r["Path"]: int(r["Frequency"]) for r in rows("path_profiles.txt")}
require(paths == expected, "path counts differ from expected values")

stack, calls, edges = [], Counter(), Counter()
previous = -1
events = rows("event_log.txt")
for event in events:
    action, name, caller = event["Event"], event["Function"], event["Caller"]
    timestamp = int(event["Time_ns"])
    require(timestamp >= previous, "timestamps are not chronological")
    previous = timestamp
    if action == "start":
        require(caller == (stack[-1] if stack else "-"), "incorrect start caller")
        if stack:
            edges[(caller, name)] += 1
        stack.append(name)
        calls[name] += 1
    elif action == "end":
        require(bool(stack) and stack.pop() == name, "mismatched exit")
        require(caller == (stack[-1] if stack else "-"), "incorrect end caller")
    else:
        require(False, "unknown event action")
require(not stack, "unclosed function")
leaf_calls = pairs * 2 + extra + 2 * rounds * repeats + 3 * f2 * repeats
require(len(events) == 2 * (1 + rounds + f2 + leaf_calls), "unexpected event count")
observed_edges = {(r["Caller"], r["Callee"]): int(r["Frequency"])
                  for r in rows("call_counts.txt")}
require(dict(edges) == observed_edges, "direct call counts disagree")
timings = {r["Function"]: r for r in rows("timings.txt")}
require({name: int(r["Calls"]) for name, r in timings.items()} == dict(calls),
        "timing call counts disagree")
require(all(0 <= int(r["Exclusive_ns"]) <= int(r["Inclusive_ns"])
            for r in timings.values()), "invalid duration")
require(sum(int(r["Exclusive_ns"]) for r in timings.values()) ==
        int(timings["main"]["Inclusive_ns"]), "exclusive times do not sum to main")
print(f"PASS: {len(paths)} paths, {sum(calls.values())} calls, {len(events)} events.")
