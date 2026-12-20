# Supplement S1 · Data, code and reproducibility instructions

**When does selective trace aggregation reduce communication in parallel directly-follows graph construction?**

This archive accompanies the Information Systems manuscript by Zaynidin Karshiyev and Mirzabek Sattarov. Commands below run from the extracted directory. No network access is needed for the first two checks. The code was tested with assertions enabled, on little-endian Linux x86-64, CPython 3.12.16 and GNU g++ 14.2.0. Use Python 3.11 or later. Use a new output directory for each experiment. Do not overwrite the archived measurements. An output folder produced by Python is relative to the current directory.

## 1. Audit the archived results

    python3 verify.py --quick

The quick check uses only the standard library. It verifies SHA-256 checksums, regenerates the two worked counterexamples, checks the archived decision-only results, and validates all 2,752 timed pipeline observations against the archived optimal values. It compares decision codes, masks, block lengths, cut vectors, timings, application bytes and group summaries. The check of F, S and T at this step uses the stored pass flags. The original event logs are needed to re-execute the worker and merge code.

    python3 verify.py

This adds C++17 tests, including an undefined-behaviour sanitizer run. Install g++ with its standard headers and libubsan. The tests enumerate all allowable partitions on small inputs, compare rank updates with fresh components, and check the pipeline planners, cut reconstruction, local masks and path decisions against independent subset enumeration. The planner test includes AAABAAABBB and 2,000 generated examples (mt19937 seed 3351729, GCC). Temporary files are removed automatically.

## 2. Replay the public logs

The 19 entries in v13/catalog.json give source DOIs, download URLs, sizes and SHA-256 checksums. Keep the original bytes, including any gzip wrapper. In your input directory use the catalog key followed by .xes, such as c13.xes. Raw logs are distributed by their original repositories and are not copied into S1. Refer to the repository records for terms of use. Allow several gigabytes of temporary storage and RAM.

    python3 verify.py --input /absolute/path/to/xes

For a network-enabled alternative, use the following command.

    python3 verify.py --download

A changed repository URL or file can require restoring the exact version identified by the checksum. To retain downloads, use the helper below in a new destination.

    python3 fetch.py /absolute/path/to/xes

Replay rebuilds the ordered event triples and checks their hashes and SQLite counts. It also checks the packet stream, charge paths, partitions, ties, endpoint bounds and baseline comparisons. Runtime observations are not expected to match byte for byte. To generate fresh decision-only measurements, use an available logical processor in place of 2.

    python3 verify.py --input /absolute/path/to/xes --measure ../new_decisions --cpu 2

## 3. Re-measure the complete task

The pipeline needs Linux loopback TCP sockets, POSIX threads and development headers for Expat, zlib and OpenSSL. On Debian the corresponding packages include build-essential, libexpat1-dev, zlib1g-dev and libssl-dev. Use an otherwise idle machine. The program compiles the benchmark and creates source tables and the SQL oracle in a temporary directory. The raw XES measurements include any required gzip decompression. The three larger reference logs have table measurements only.

    python3 pipeline/measure.py --input /absolute/path/to/xes --out ../replicate
    python3 pipeline/analyse.py --data ../replicate --out ../replicate
    python3 pipeline/figure.py --data ../replicate --out ../new_figure

To regenerate Fig. 1 from the archived timings, run the command below. Plotting alone requires Matplotlib (tested with 3.10.8). The PDF embeds fonts and the PNG has 600 dpi. The optional --uz flag produces the Uzbek figure. The plotting code was prepared with assistance from OpenAI ChatGPT (Codex) and draws the measured pairs directly.

    python3 pipeline/figure.py --out ../figure

## 4. Read the observations

- v13/datasets.csv gives log sizes and checksums for the two orders. The 16 main logs have sample=new. The three earlier, larger reference logs have sample=original. Each setting pairs a log and an order (CASE or TIME) with K in {8,10}. There are 64 main settings and 12 reference settings. Shared logs make these settings dependent.
- v13/comparison.csv contains A, R, h_star, bound endpoints, classifications and reversed ties. Select H1=0 for this paper. The additional H1=1 sensitivity variant charges one bit per local trace, rounded up to bytes per block. It is distinct from the uniform charge h. v13/summary.csv tabulates fee=h. v13/plans.csv and v13/runs*.csv contain supporting optimum and timing records from the original algorithms.
- results/clock.csv and results/memory.csv contain the earlier decision-only measurements. S screens the endpoints. E solves both minima. H screens and then solves both only when needed. The platform and the pinned CPU appear in results/platform.json. Twelve timed runs per method follow a warm-up, using all six method orders twice. The memory measurement tracks peak concurrent requested allocations, excluding the input vector, allocator overhead and stack.
- pipeline/results/platform.json describes the separate complete-task environment. Each method starts with a fresh load. E and H both return the strict improvement flag and reconstruct an optimal P partition. P omits the flag. F uses floor(rN/K) cuts with selective aggregation within each block. F in this column is a method label, distinct from the transition-frequency map. The table schedule rotates EHFP, HPEF, PFHE, FEPH. The XES schedule alternates EH and HE. Each setting has one untimed run per method before timing.
- pipeline/results/timings.csv records nanoseconds. Total = load + order + plan + workers + merge. Screen and W are subintervals of plan. The workers interval combines socket setup, concurrent work, dispatch and replies. The construction of the source binary table, SQL oracle, verification and file downloads lie outside the timer. The table has 24 bytes per input row. Dispatch uses 16 bytes per row plus 8 bytes per block. Replies use a 16-byte header per block and 16-byte entries. Neither byte count includes transport headers. The elapsed times include loopback transfers. FST_ok=1 records exact equality to the SQL reference. Screen codes are 1 for yes, 0 for no, −1 for open and −2 for inapplicable.
- pipeline/results/local.csv stores the bit masks from independent block positions. Bit r−1 in must_mask denotes a gain at every feasible placement of block r. The bit in may_mask denotes a gain at some placement. pipeline/results/ablation.csv separates the coarsened grid, exact local and path tests.
- Both paired.csv files contain per-setting medians in ms. For each setting compute ratio = median(E) / median(H), then summarise ratios. Values above 1 favour H. The percentage reduction is 100 × (1 − H/E) within a setting. Quartiles use inclusive linear interpolation. The files summary.csv include leave-one-family-out checks. The pipeline reports load share as the median of each setting’s median E load divided by its median E total. Each log-level ratio is the median over its four settings. Sums weight one run per setting at that setting's median.
- The supplied implementations target these logs, with N ≤ 1,800,000 and the stated K. For larger inputs check integer and address-space limits. The parser assumes the event fields, timestamps and trace structure validated for these files. Use only the sources identified by their checksums.

## 5. Map the paper to the evidence

| Claim | Source |
| --- | --- |
| Two logs with the same endpoints | examples_review.py, results/twins_encoded.csv and v13/counterexample.csv |
| Strict minimax example and two-block threshold | v13/minimax.csv and results/graph_gap.csv |
| Block formula and threshold equality | equality.cpp, results/equality.csv, v13/exhaustive.csv |
| Rank and tree updates | invariants.cpp and results/independent.csv |
| Independent checks of the new planners | pipeline/test_plans.cpp and pipeline/results/test_plans.csv |
| Packet reconstruction | packets.py and results/packets.csv |
| Endpoint decisions, uniform fees and tied events | pipeline/results/ablation.csv, v13/summary.csv, v13/comparison.csv |
| Earlier decision-only CPU measurements | results/summary.csv |
| Pipeline cost, paired observations and figure | pipeline/results/summary.csv, pipeline/results/paired.csv and pipeline/figure.py |
| Archived run integrity | SHA256SUMS |

The supplement includes code and derived data prepared with assistance from OpenAI ChatGPT (Codex). Experimental values come from program runs. The archive contains no claim of independent third-party reproduction.

