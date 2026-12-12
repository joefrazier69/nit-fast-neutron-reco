#!/usr/bin/env python3
"""
stage1_to_stage2.py — convert the Stage-1 ROOT histogram of neutrons
crossing the scoring plane into a plain text PDF that the Stage-2
PrimaryGenerator can read.

Usage:
    python3 stage1_to_stage2.py STAGE1_spectrum.root > stage2_source.dat
"""

import sys
import uproot
import numpy as np


def main():
    if len(sys.argv) != 2:
        sys.stderr.write(__doc__)
        sys.exit(1)

    fn = sys.argv[1]
    f  = uproot.open(fn)
    if "hScoringE" not in f and "hScoringE;1" not in f:
        sys.stderr.write(
            "ERROR: histogram 'hScoringE' not found in "
            f"{fn}.\nAvailable keys: {list(f.keys())}\n")
        sys.exit(2)

    h  = f["hScoringE"]
    counts = h.values()
    edges  = h.axis().edges()
    centres = 0.5 * (edges[:-1] + edges[1:])

    n_total = counts.sum()
    sys.stderr.write(f"[stage1_to_stage2] Scoring entries: {int(n_total)}\n")
    sys.stderr.write(
        f"[stage1_to_stage2] Mean E (scoring): "
        f"{(counts*centres).sum() / max(n_total,1):.3f} MeV\n")

    # Header
    print("# Stage-1 -> Stage-2 source spectrum")
    print(f"# Scored from {fn}")
    print(f"# Total scoring entries: {int(n_total)}")
    print("# E_centre[MeV]   counts")

    for E, c in zip(centres, counts):
        if c > 0:
            print(f"{E:.4f}  {int(c)}")


if __name__ == "__main__":
    main()
