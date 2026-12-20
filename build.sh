#!/bin/bash
set -eu
mkdir -p "$1"
for f in "$PWD"/{bench,checks,design,ties_test}.cpp; do
 if test -f "$f"; then g++ -std=c++17 -O3 -pthread -Wall "$f" -o "$1/$(basename "$f" .cpp)" -lz -lexpat -lcrypto -lzstd; fi
done
g++ -std=c++17 -O3 -pthread -Wall sql.cpp -o "$1/sql" -lexpat -lcrypto -lz -l:libsqlite3.so.0
