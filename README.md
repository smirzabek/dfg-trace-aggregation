# Selective trace aggregation for directly-follows graphs

**Zaynidin Karshiyev and Mirzabek Sattarov** · Replication package 1.0.0

Companion to the manuscript *When does selective trace aggregation reduce communication in parallel directly-follows graph construction?*

When an event table is split into contiguous blocks, a worker can replace some complete trace identifiers with start and end counts. Whether this reduces the minimum total reply size depends on the cuts chosen for neighbouring blocks. This repository implements an endpoint test, an exact planner, a two-stage planner and two graph-only baselines.

## Start with the archived measurements

Use Python 3.11 or later on a little-endian system. From the root of an extracted copy or clone, run the following offline check.

```bash
python3 verify.py --quick
```

This command checks file digests, worked examples, decisions, packet sizes and summaries. It reads the archived timing observations. It does not download logs or execute a new timing benchmark.

For the C++ enumeration tests, use Linux with GNU g++, C++17 and libubsan.

```bash
python3 verify.py
```

The [reproduction guide](REPRODUCIBILITY.md) describes the original XES replay, fresh timings and figure regeneration. The [data index](docs/DATA.md) links to all 19 source records used in these experiments.

## What the benchmark measures

The direct method **E** and the screened method **H** both give a strict improvement decision and execute the same optimal selective plan. E computes both optima. H tests trace endpoints first and omits the baseline optimum when the test settles the question. The main workload consists of 16 logs, two event orders and two block counts. Three additional logs are reported separately.

| Input at the start of the timer | Settings | H faster | Median E/H | Median paired time reduction |
| --- | ---: | ---: | ---: | ---: |
| Stored event table | 64 | 45 | 1.4537 | 31.20% |
| Original XES file | 64 | 41 | 1.0200 | 1.96% |
| Stored table, larger reference logs | 12 | 8 | 1.4169 | 29.22% |

The endpoint test resolved 45 of 64 main settings. At zero extra charge selective aggregation reduced the optimum in 20 settings by 16–144 bytes, at most 0.1504% of baseline replies. When only the graph and its optimal selective partition were required, omitting the decision was faster in every main table setting. All elapsed times include local TCP execution on a single host. The settings reuse the same logs and do not estimate speedup on a cluster.

![Paired E/H elapsed time ratios for event tables and XES inputs. Dashed lines mark equal time.](docs/figure-1.png)

Each point represents a setting. Values above one favour H. The circles show conclusive endpoint decisions and the triangles show settings that required the full comparison. The [plotting script](pipeline/figure.py) draws the measured pairs using Matplotlib. OpenAI ChatGPT (Codex) assisted with code and documentation.

## Evidence and reuse

| Question | Direct evidence |
| --- | --- |
| Which settings were resolved? | [Grid, local and path decisions](pipeline/results/ablation.csv) |
| Which plans reduced reply size? | [Exact solutions, thresholds and ties](v13/comparison.csv), with H1 equal to 0 |
| How long did each execution take? | [2,752 timed runs](pipeline/results/timings.csv) and [paired summaries](pipeline/results/paired.csv) |
| How sensitive are the ratios to the log mix? | [Group summaries](pipeline/results/summary.csv) |
| Where are the earlier decision-only measurements? | [2,736 original runs](results/clock.csv) |
| How do I regenerate the numbers? | [Instructions and evidence map](REPRODUCIBILITY.md) |

Use [CITATION.cff](CITATION.cff) for authorship and version information. Cite the exact commit or archived release used. Raw event logs remain at 4TU.ResearchData under the terms of their respective records. This package contains code, aggregate measurements, cut vectors and checksums. No manuscript files, author consent forms or raw XES files are included.

