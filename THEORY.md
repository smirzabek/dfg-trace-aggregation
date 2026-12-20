# Exact decision from a single dynamic program

## Contract

Fix an ordered snapshot, complete trace membership, the number K of contiguous blocks, and a lower and upper row limit. All entries and the common per-worker header occupy 16 bytes. No additional fee is charged (h = 0). On each block U keeps all identifiers, G replaces all complete traces with separate start and end counts, W chooses the smaller of U and G, and P chooses the best subset. Let A be the least W cost and R the least P cost, including headers. The required output is the flag R < A, one P-optimal partition and the exact transition, start and end maps. The numeric value A is optional and the shortcuts do not generally return it.

## Zero-loss criterion

For any partition π, set Δ(B) = W(B) − P(B) in records. Every term is nonnegative. If some P minimizer has zero loss on all its blocks, its W cost is R, hence A = R. Conversely if A = R, take any W minimizer. Its P cost lies between R and A, so it is a P minimizer and every block has zero loss. A single nonzero loss on one chosen P minimizer does not settle the question. In AAABAA (six separate one-event traces, K = 2, lengths between 2 and 4), P costs 112 bytes at all three cuts. W costs 128, 112 and 128 bytes. A leftmost-only comparison would give the wrong answer if it treated failure of the equality check as evidence of a strict improvement.

## L (E-prime) and C (combined)

Compute a P optimum with the existing smallest-predecessor tie rule. Scan its blocks in order using the existing endpoint change tuples. Zero loss on every block certifies equality. L computes W whenever that certificate fails. C first tries the all-path endpoint test, computing W only for an unresolved case. The fixed-partition scan takes O(N) time and O(1) extra counters beyond the index and cut vector. It may stop on the first profitable block. The full fallback remains necessary with these rules.

## J (joint optimization and decision)

Use the manuscript's local identity Δ = min(ξ, τ), where ξ is the sum of positive component excesses and τ counts tree components of the bipartite endpoint multigraph. For a prefix ending at j with r blocks, let D(r,j) be the minimum P cost in records, excluding common headers. Let B(r,j) indicate the existence of a minimizing path with every loss zero. Set D(0,0) = 0 and B(0,0) true. At each feasible endpoint j, minimize D(r−1,t)+P(t,j) over feasible predecessors t. For all tied minimizers t with B(r−1,t) true, retain the minimum τ(t,j) and the largest t. Empty aggregates are +infinity and −1.

The endpoint index emits a nonnegative rejected start weight h_j at each right endpoint, zero otherwise. This symbol is unrelated to a format fee. By the index invariant, ξ(t,j) counts discarded weights greater than t up to j. Therefore ξ = 0 iff t is at least the maximum such weight. Weights from rows no later than the layer's smallest predecessor cannot affect this test. The new Boolean is true iff the retained minimum τ is zero OR the retained largest t reaches that maximum. These two tests can use different witnesses. The decision is the negation of B(K,N).

Proof by induction. Any prefix of an optimal path is optimal for its own endpoint and layer, or replacing it would lower the total. A zero-loss minimizer exists precisely when a minimizing predecessor already admits one and the added block has zero loss. The two aggregate tests encode the two alternatives of that local condition. The base case holds by construction. The zero-loss criterion proves the final decision. Traceback may return any P minimizer, including one different from a zero-loss witness. The flag concerns the two global minima.

### Implementation invariants

Each leaf for predecessor t stores (cost, t, clean ? τ : infinity, clean ? t : −1). Merge by least cost. On a tie take the least traceback cut, least tree count and greatest eligible cut. Apply price and tree-count lazy tags to the corresponding columns, preserving the infinity sentinel. For a row j the predecessor-index update adds one on [inc[j],j) for the distinct trace or transition. At a trace end with change tuple (f,x,y,h_j), subtract one from price on [0,h_j). Add −1 on [h_j,f) and +1 on each of [x,f), [y,f) for τ. Empty intervals are skipped. A range shift adds the same amount to the corresponding value at all leaves, so the aggregate remains valid. See decision.hpp and base/v13/limits.cpp.

With a precomputed endpoint index, each layer sweeps at most N rows with a constant number of logarithmic operations per row. Total amortized time is O(KN log(N+1)). Space is O(N) for rolling values, index and tree, plus O(KN) for the retained predecessors. J makes no separate W optimization, but the augmented nodes incur overhead. No timing guarantee follows from the number of sweeps. No priority or novelty claim is made. The zero-fee test is not a solver for compressed bytes, a positive fee, or a requirement to return A.

### Charge example

For ABAACCAC, K = 2 and bounds [3,5], the best costs with 0, 1 and 2 designated blocks are 144, 144 and 128 bytes. The break-even charge is 8 bytes per designated block. This arithmetic example uses the full cost curve. It is separate from the h = 0 benchmark.
