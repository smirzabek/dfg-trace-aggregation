#!/bin/bash
# Run in this package directory. XES files are checked, never overwritten.
set -euo pipefail
test "$#" = 2 || { echo "Usage: bash reproduce.sh XES_DIRECTORY NEW_DIRECTORY"; exit 2; }
raw=$(realpath "$1")
mkdir "$2"
out=$(realpath "$2")
work="$out/work"
dest="$out/results"
mkdir -p "$dest" "$work/mixed"
bash build.sh "$work"
"$work/checks" > "$dest/brute.csv"
"$work/ties_test" > "$dest/ties_test.csv"
python3 example.py > "$dest/examples.txt"
python3 prepare.py "$raw" "$work"
python3 run.py "$work" "$raw" "$dest" prepare
python3 matrix.py "$work" "$dest" synthetic large matrix detail
python3 features.py "$work" "$dest"
python3 ref.py "$work" "$dest"
# Primary run is sequential with no concurrent experiment.
python3 run.py "$work" "$raw" "$dest" table
# Secondary runs probe input and background effects. Concurrent load varies by machine.
python3 run.py "$work" "$raw" "$dest" xes &
xespid=$!
python3 sqlrun.py "$work" "$dest"
python3 run.py "$work" "$raw" "$work/mixed" table
cp "$work/mixed/table.csv" "$dest/table_mixed.csv"
wait "$xespid"
python3 analyse.py "$dest" "$out/summary"
python3 figures.py "$dest" "$out/summary"
