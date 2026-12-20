# Selective trace aggregation for directly-follows graphs · experiment 2.0

This research snapshot accompanies the DFG study by Zaynidin Karshiyev and Mirzabek Sattarov. It extends the earlier package at commit d5fa1de034125708272a5194b2dd5faba192349b. The implementations and analyses were prepared with OpenAI ChatGPT (Codex). The package contains derived measurements and identifiers of public data sources. The underlying XES files remain at their sources.

## Start here

- [Main findings and limitations](RESULTS.md)
- [Algorithm, proof, and limits](THEORY.md)
- [Original data, DOIs and trace counts](base/DATA.md)
- [Measured contrasts](summary/contrasts.csv), [per-setting medians](summary/per_setting.csv), [bytes](summary/bytes.csv)
- [Comparison of exact decisions](results/detail.csv), [sensitivity](results/matrix.csv), [synthetic](results/synthetic.csv), [10M rows](results/large.csv)
- [Environment](results/platform.json), [source checksums](base/v13/catalog.json)

### Check the recorded results without downloading any logs

On little-endian Linux with Python 3.11 or later, in the extracted package directory, use an environment with NumPy, pandas and Matplotlib. Specific test versions are in requirements.txt. Run Python with assertions enabled.

    sha256sum -c SHA256SUMS
    python3 analyse.py results rechecked
    python3 figures.py results rechecked

The calculation checks row counts, signs, raw and summary byte counts, canonical cuts, SQL equality flags, number of W solves, orders of execution and time accounting. Figures are generated from the measurements. The CSVs retain more precision than the report. Timing values vary by host and run.

### Replay from the original data

Use a separate directory for the 19 input files. The optional fetch command contacts the URLs in the catalog and accepts only matching SHA-256 digests. Existing matching files are reused. An offline replay is possible with the original files named as indicated in base/DATA.md. The replay directory must be new.

    python3 base/fetch.py ../xes
    bash reproduce.sh ../xes ../new-run

Requirements include g++ with C++17, POSIX threads and TCP loopback, Expat, OpenSSL libcrypto, zlib, Zstandard and SQLite 3.35+ (Linux libsqlite3.so.0). Use bash and GNU coreutils. Never compile with NDEBUG. The script checks input hashes, recreates the ordered streams with independent Python and C++ parsers, and compares both orders with archived digests. It generates fresh results, including a repeat under background activity. It can take many minutes. CPU contention, allocation and page caches are not controlled. Raw inputs, temporary binaries and intermediate tables are kept outside this package.

## Protocol

The benchmark is restricted to a static snapshot with known trace length and 16-byte separate entries, h=0. Each contiguous block contains between floor((1−s)N/K) and ceil((1+s)N/K) rows, with s=0.10 unless indicated. CASE preserves trace adjacency with stable timestamp ordering within trace. TIME applies an additional stable global timestamp sort. Source position breaks ties. Use a single Linux host with a coordinator and K worker threads over TCP loopback. Dispatch = 16N + 8K application bytes. Replies have a 16-byte header per worker. Transport headers and raw source downloads are outside the cost model.

The main comparison uses 16 logs × two orders × K in {8,10}. A setting means one such combination. Three larger logs are held out for independent checks, outside the main comparison. The planner returns one P-minimizing cut vector (least tied predecessor), an improvement flag, and all three count maps. It need not return the numeric baseline minimum.

| ID | Output and logic |
|---|---|
| E | Both W and P optimized in full |
| H | Path first, P always, W only if unresolved |
| L | E-prime, P first, then the local equality certificate, W on failure |
| C | L with Path after failure and W only if Path remains unresolved |
| J | Joint DP, one sweep per layer, no separate W optimization |
| P | Optimal P partition and graph only |
| F | Equal cuts floor(rN/K), P within each fixed block |
| S | Direct sequential scan of ordered rows, no dispatch or replies |
| T | Whole traces placed in descending length order on the least loaded worker, ties by trace and worker index. P within each bucket. No contiguous-order requirement. |

T copies N 24-byte rows into a regrouped local buffer and pays the same dispatch framing. This does not simulate a distributed shuffle. Reading and sorting, planning, regrouping, sending, receiving and reconstructing are timed. No costs are charged for comparison with the SQL reference after each trial. The separate SQLite benchmark reads the same source binary once per run, inserts into a new memory database, creates a covering index, and computes the three maps by window functions. SQL performs its own sorting and has no K. One warm-up and nine timings per log are kept separate from partition-based comparisons. The SQLite runtime in sql.csv is the C library, whereas platform.json records the Python SQLite used for the oracle.

### Execution and uncertainty

Each method has one warm-up per setting. Invocation order starts with a seeded shuffle, then rotates through every position. Table runs have nine methods and nine rounds. XES has five decision methods and five rounds including a complete fresh parse. Each timed invocation builds its own graph and validates all counts. The worker phase includes serialization, TCP setup, scheduling and transfer. stage times are nanoseconds. Only load + order + plan + workers + merge add to total. local, path and W are subintervals of plan. eq and path record screen results, −2 is not invoked, −1 is open for Path. full marks a complete optimization of W. For S, partition fields are inapplicable. SQL checks in base/v13/prep.py use a separate ordered reference compared to Python counts.

The primary table run was collected after the other experiment processes finished. table_mixed repeats the table protocol alongside XES work. The XES series also overlapped parts of data preparation, validation, compilation, SQL and the mixed run. It is a secondary sensitivity experiment. No attempt is made to reproduce the exact background load in the replay. The archived XES series used two builds differing only in the initialization of the non-planning output sentinel, which is overwritten on every decision path. The supplied build initializes it on every path. No failed or partial measurements are included in the summaries.

Take method medians within each setting. For reference A and alternative B, compute 100(1−B/A) in each setting and then take the median. Positive values favor B. A paired percentile bootstrap resamples 16 logs with replacement, keeping four settings together per log (NumPy default_rng seed 20261219, 50,000 draws). The intervals are descriptive, not simultaneous, and do not model within-family dependence. E versus C is the primary applied comparison. Use L versus C and H versus C to check the added value. Results for S, T, P and F concern different tasks.

### Deterministic experiments

- detail.csv contains 64 settings. U keeps all trace IDs, G aggregates all complete traces, W chooses the shorter by block, P selects any subset. Columns with lower-case prefixes even, u, g, w, p use equal cuts or cuts optimized for the indicated uncompressed format. Upper-case suffixes indicate the encoder. Appending _z reports independent Zstandard frames per reply at level 3, with numeric ordering of identifiers and count keys within sections. W ties choose U. P aggregates positive-excess components. Every compressed packet was decompressed, checked byte-for-byte and each set of uncompressed replies reconstructed. Compression is a post-processing test. Uncompressed cuts and encoder choices are retained. No optimality claim applies to compressed lengths.
- Grid outputs use 1, 4, 16 and 64 bins. Codes are −1 unresolved, 0 no, 1 yes. matrix.csv crosses 16 logs, two orders, five K choices and three tolerances (percentage points). broken counts distinct split traces at P cuts. features.csv reports lengths and split shares at equal cuts, independent of the optimized solution. The original 64 settings are a subset of 480.
- In synthetic.csv, S_seed_length_batch_private names 1,024 traces. A batch interleaves traces by round-robin. A pseudorandom percentage of traces gets private endpoint symbols (0, 5, 25 or 100). Others share one endpoint label. Internal events follow a fixed eight-symbol cycle. The design crosses three seeds, three lengths, four batch sizes, four endpoint regimes and 15 balance configurations. Some controls are identical, especially length one and the two extreme endpoint regimes. These are design cells, not independent samples. The two large cases keep 100,000 traces of length 100 and seed 1103 fixed, changing only the batch size. These are exact planning checks, not full network timings.
- checks.cpp compares five methods to independent subset and cut enumeration on 12,001 inputs. ties_test.cpp checks all 88,452 single-event words over three symbols of lengths 5–10 (K=2, lower limit 2, upper limit N−2). miss_if_stop counts false positive decisions if failed equality were taken to mean success. The extra examples use a separate counter-based calculation.
- The time and sensitivity designs were chosen after inspecting the earlier data. This is an exploratory extension, not prospective validation.

## Supplement S1 and earlier results

For the current paper use results/ and summary/ at the root. In the main tables, E-prime is L, method C denotes the combined algorithm and C(q) denotes the separate fee curve. Figure 1 is summary/K_slack.pdf and Figure 2 is summary/timing.pdf. The matching PNG files supply the embedded article images. The source files for the plots are results/matrix.csv and summary/contrasts.csv. The latter is generated from the recorded trial times by analyse.py.

The legacy/ subdirectory preserves the complete version 1.0.0 snapshot for reproducibility. It contains the original fee solver and archived cost curves (v13/), verification of Local versus Path (pipeline/results/ablation.csv), and earlier timing experiments, including the decision-only Xeon run. Do not pool those times with the root results. Run the following checks after the main analysis.

    python3 study_check.py
    (cd legacy && python3 verify.py --quick)

For a full replay of the fee curves, tie-order checks and other earlier tests see legacy/REPRODUCIBILITY.md. This publication package excludes source logs, personal author documents and the manuscript. The data source records list use conditions. The versioned repository is https://github.com/smirzabek/dfg-trace-aggregation.
