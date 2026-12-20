# Findings from the archived measurements

## Exact decision and graph

The main measurements cover 16 event logs, two orderings and two worker counts. All five decision procedures returned identical transition, start and end counts, the same canonical P cuts and the same decision in each of the 64 settings. The number of full W optimizations was 64 for E, 19 for H, 20 for E-prime (L), 5 for C and 0 for J. J answers a Boolean question at zero fee. Computing the exact numerical saving generally still requires the W optimum.

The following percentages summarize total measured time from a stored event table. The metric is the median of the 64 paired relative reductions. The 95% percentile intervals resample whole logs. See [the paired estimates](summary/contrasts.csv) and [protocol](README.md).

| Comparison | Faster settings for the alternative | Median reduction | 95% interval |
|---|---:|---:|---:|
| E to C | 59/64 | 41.84% | 39.33 to 45.43% |
| E to J | 64/64 | 35.26% | 31.34 to 37.44% |
| H to C | 55/64 | 13.35% | 6.20 to 16.87% |
| E-prime to C | 34/64 | 0.15% | −1.12 to 2.40% |

There is little evidence of a typical speed advantage for C over E-prime. [An exploratory breakdown](summary/C_vs_L_by_branch.csv) shows why. In 44 settings both stopped at equality. In 15 the additional path test avoided a full W optimization. C was faster in all 15 with a median reduction of 41.52%. In the five unresolved settings C always incurred extra time, a median increase of 8.61%. These groups describe the observed algorithm paths and were selected after the runs.

When timing from XES, C improved on E in 50 settings, with a median reduction of 3.76% (95% interval 2.19 to 5.31%). Some XES trials overlapped other workloads. This comparison includes XML parsing and is secondary. The background-load table repeat gave a median reduction of 41.47% for C relative to E. All results are for one host using loopback. A sequential scan was the fastest by median time when only the graph was requested.

## Communication and applicability

The 64 settings yielded 20 strict savings. Summed across settings, optimized W and P replies used 6,108,496 and 6,107,696 bytes respectively. The difference was 800 bytes, or 0.00111% of 72,358,736 bytes including dispatch. With post hoc level-3 Zstandard compression, P replies instead used 373 more bytes in total. The costs used to select the cuts were uncompressed in both tests. [Counts by cuts and format](summary/bytes.csv) separate this effect from moving the boundaries.

Across 480 settings including the original 64, P saved bytes in 150. The synthetic study found savings in 792 of 2,160 design cells. In two planning tests on ten million events, keeping whole traces together allowed a reduction from 329,296 to 248,160 bytes. Fully interleaving those same traces gave 16,164,256 bytes for both. These examples illustrate sensitivity to trace layout and endpoint diversity. The synthetic fractions do not estimate a population frequency.

The [archived fee analysis](summary/archived_costs.csv) uses q = 0 through K in base/v13/plans.csv, excluding the separate q = −1 marker. At q = 1 the break-even fee was attained for all 64 settings, but the full zero-fee saving was attained with just one designated block in only 10 of the 20 positive cases. The ABAACCAC example in [the derivation](THEORY.md) demonstrates that even the break-even result cannot be generalized. No positive-fee solver was timed here.

## Validation

The small-instance checks covered 12,001 inputs and 178,465 partitions. A separate exhaustive tie test covered 88,452 words and exposed 8,430 false positives for a shortcut that stops at the first failed equality check. The 12 additional settings across three larger logs had no strict improvement and were kept outside the timing study. All statements concern the specific implementations and inputs recorded here.
