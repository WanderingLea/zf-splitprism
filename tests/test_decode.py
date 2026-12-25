"""Consume the binary emitted by test_trace.c, including interrupted copies."""
import csv
from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from read_trace import export

src = Path("build/mock-sp713.log")
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    assert export(src, root)
    with (root / (src.stem + ".csv")).open(encoding="utf-8-sig", newline="") as f:
        rows = list(csv.DictReader(f))
    assert rows[0]["event"] == "start" and rows[-1]["stop"] == "manual"
    assert rows[0]["module_version"] == "7.17"
    assert any(r["control"] == "peaking" and r["new_value"] == "2" for r in rows)
    assert any(r["peaking"] == "2" and r["step"] == "yield" and r["visible"] == "1" and
               r["enabled"] == "0" and r["last_pause"] == "plane" and r["pause_rf"] == "4"
               and r["device"] == "LCD" for r in rows)
    partial = root / "cut.log"
    partial.write_bytes(src.read_bytes()[:-8])
    assert not export(partial, root)
    assert len((root / "cut.csv").read_bytes().splitlines()) == len(rows)
    bad = root / "gap.log"
    raw = src.read_bytes()
    bad.write_bytes(raw[:128] + raw[256:])
    assert not export(bad, root)
    for scenario, content in (("flip", raw[:160]+bytes([raw[160]^1])+raw[161:]),
                              ("first", raw[128:]), ("shift", raw[:130]+raw[145:])):
        damaged = root / (scenario+".log")
        damaged.write_bytes(content)
        assert not export(damaged, root)
        with damaged.with_suffix(".csv").open(encoding="utf-8-sig", newline="") as f:
            recovered = list(csv.DictReader(f))
        assert len(recovered)==len(rows)-1 and recovered[-1]["stop"]=="manual"
        assert sum(int(d["missing"]) for d in recovered)==1
    old=root/"old.log"
    old.write_bytes(b"".join(b"SP11"+raw[i+4:i+112] for i in range(0,len(raw),128)))
    assert export(old,root)
print("PASS: controller log to CSV, P7, config, missing tail and sequence gap")
