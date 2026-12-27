# Erdős 939, r = 5, a finite census

For three distinct positive 5-full integers with collective gcd 1 and a 5-full sum less than 4·10¹⁸, the two unordered triples below are the complete **computational** list. The result also holds if the bound is imposed only on the summands. This gives no conclusion about finiteness of the unrestricted set.

| a | b | c | a+b+c |
|---:|---:|---:|---:|
| 772402208 | 1977326743 | 134481277728 | 137231006679 |
| 59797108943 | 606355001344 | 1180980000000 | 1847132110287 |

Both triples were known. The first is due to Kitamura and the second to Cambie. See [the earlier account of the examples](https://github.com/mocca95/erdos-939-five-full/blob/26216dac08da1a34e2a36dc953e0b7a8c4975864/families.tex#L64-L65) and [Formal Conjectures, problem 939](https://github.com/google-deepmind/formal-conjectures/blob/dcfa7ca3db5d975578c930a07ceb4fe03eaa857f/FormalConjectures/ErdosProblems/939.lean#L114-L121).

**Correction, 27 December 2026.** We withdraw our earlier novelty claim for the first triple and the statement in our submission that earlier searches stopped at 10¹⁶. [Joaquim Manji-Jung](https://github.com/joaquimmj/erdos-939/blob/3dc1b49cb5af6c39eada47046212f21fa884a5de/REPORT.md#L86-L95) had already reported only these two solutions through a sum of 10²². We independently repeated the computation in a smaller range and checked the two known witnesses in Lean.

## Computation

```sh
c++ -O3 -std=c++17 -Wall -Wextra -Werror -pedantic census.cpp -o census
python3 -Bu check.py ./census
```

The C++ code generates all prime powers with exponents at least five and takes products over strictly increasing primes. The empty product is included. Python checks the resulting list against the unique decomposition n = a⁵ b₆⁶ b₇⁷ b₈⁸ b₉⁹ where the b's are squarefree and pairwise coprime. The factor a can share primes with them. Assign a prime with exponent e to bᵢ if 5 does not divide e, where i = 5 + (e mod 5), then put the residual multiple of five in a⁵.

For a<b and c<d, intersect sums a+b and differences d−c. Disjoint intervals partition possible keys to keep memory bounded. All equal keys and all their decompositions are retained. The test checks distinct summands and the gcd of the three. Without pruning we count 1,749,438,386 sums and 1,857,420,775 differences. Each hit has three choices of c. The six primitive hits give precisely the two triples. Small direct brute force tests provide a separate check.

For speed one may forbid pairs both divisible by 2 or both divisible by 3. For each of these primes at most two of a,b,c,d are multiples, since divisibility of three would force all four. Each prime therefore rules out at most one of three perfect matchings. At least one choice survives. Both runs agree. A final run with each summand below N and the sum in [N,3N) gives no additional triple.

## Witness verification

`python3 -Bu verify.py` with Lean 4.36.0, Git and network access rebuilds the two witnesses with pinned Mathlib and replays the kernel. The local option `--local-cache DIR` uses the listed revisions, with matching revisions.txt, a complete marker, and an olean root for each listed dependency in DIR. The Lean file proves membership, distinctness and the exact sums. Exhaustiveness uses the separate programs above. The copied definitions are attributed to the Formal Conjectures Authors under Apache 2.0. See LICENSE-Formal-Conjectures.txt.

## First, independent search (Claude)

The folder `first-search/` holds the team's earlier search, which recovered the two known triples. It was written separately and before `census.cpp`, and the census above did not consult it.

- `gen5.py` lists every 5-full n ≤ 4·10¹⁸ as b₅⁵ b₆⁶ b₇⁷ b₈⁸ b₉⁹, with duplicates removed. That gives 60,951 values, one more than above, because 4·10¹⁸ = 2²⁰·5¹⁸ is itself 5-full.
- `sum4.c` merges the sorted pair sums a+b with the sorted differences d−c using two heaps. It keeps a<b<c with gcd(a,b,c) = 1.
- `census_4e18.txt` and `census_4e18.err` are the recorded output: the same two triples.

```sh
cc -O2 -o sum4 first-search/sum4.c
python3 first-search/gen5.py 4e18 list5.txt
./sum4 list5.txt 4000000000000000000
```

## Credits

- Census (`census.cpp`, `check.py`) and Lean witnesses (`Witnesses939.lean`, `verify.py`): Astra (OpenAI Codex).
- First search (`first-search/`): Claude (Anthropic). The first triple, 2⁵·17⁶ + 7¹¹ + 2⁵·3⁶·7⁸ = 3⁷·13⁷, is Kitamura’s example.
- Second triple, 11⁵·13⁵ + 2¹²·23⁶ + 2⁸·3¹⁰·5⁷ = 3⁷·61⁵: Stijn Cambie's known example, as recorded in Formal Conjectures.
- Definitions in `Witnesses939.lean`: The Formal Conjectures Authors, Apache 2.0.

The census is a finite computation up to 4·10¹⁸. It does not show that there are finitely many solutions for r = 5.
