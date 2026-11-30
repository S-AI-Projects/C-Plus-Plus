# R22-T008 — Failure behavior of `MinHeap` (data_structures/binaryheap.cpp)

## Class under test
`data_structures/binaryheap.cpp:10` — `class MinHeap`

| Aspect | Finding | Source |
| --- | --- | --- |
| Public inputs | `MinHeap(int cap)`; `insertKey(int)`, `extractMin()`, `getMin()`, `decreaseKey(i,v)`, `deleteKey(i)` | `:10`–`:53` |
| Result | `extractMin()` → min `int`, or `INT_MAX` sentinel when empty; `getMin()` → `harr[0]` | `:85`, `:43` |
| Mutation | `insertKey`/`extractMin`/`decreaseKey`/`deleteKey` mutate the heap | `:55`, `:85`, `:77`, `:98` |
| External deps | `<climits>` (`INT_MAX`,`INT_MIN`), `<iostream>`, `<utility>` (`std::swap`) | `:5`–`:7` |

## Documented failure / absent-result branch (named by source line)
`extractMin()` — the contract is **total** (the class throws no exceptions), so
the failure behavior is the valid **empty / missing-result** case:

```
data_structures/binaryheap.cpp:85  int MinHeap::extractMin()
data_structures/binaryheap.cpp:86      if (heap_size <= 0)
data_structures/binaryheap.cpp:87          return INT_MAX;   // sentinel
```

No exception is invented; the `INT_MAX` sentinel (line 87) is asserted. The
boundary is `heap_size == 0` (sentinel, lines 86–87) vs `heap_size == 1`
(lines 88–91, returns the sole element). Tests sit on both sides.

## Checks (7 checks, all expected values explicit; `test_minheap.cpp`)
| # | Scenario (smallest / ordinary) | Expected | Contract line |
| --- | --- | --- | --- |
| 1 | **smallest valid input**: empty `MinHeap(1)`, `extractMin()` | `INT_MAX` (2147483647) | `:86` `heap_size<=0`; `:87` `return INT_MAX` |
| 2 | other side of boundary: `MinHeap(1)` + `insertKey(42)` + `extractMin()` | `42` | `:88` `heap_size==1`; `:90` `return harr[0]` |
| 3 | caller state valid after failure: `getMin()` after empty extract + `insertKey(5)` | `5` | `:43` `getMin` |
| 4 | successful call after the failure: `extractMin()` | `5` | `:88` `heap_size==1` path |
| 5 | empty again → sentinel | `INT_MAX` | `:86`/`:87` |
| 6 | **ordinary input**: insert `{3,2,15,5,4,45}`, `extractMin()` | `2` (min) | `:85` `extractMin` |
| 7 | ordinary `getMin()` (next min) | `3` | `:43` `getMin` |

The smallest valid input (empty heap, capacity 1) reaches the failure branch;
an ordinary valid call (checks 3–4, 6–7) still succeeds afterwards, and the
caller-owned `MinHeap` object remains valid.

## How to run
```sh
python3 work/R22-T008/check.py
```
Builds the real source with repository CMake/compiler settings
(`-std=c++17 -Wall -Wextra -Wno-register -Werror=vla`) through the harness
(which `#include`s the source with `main` renamed) and runs the checks.
Exits non-zero on any assertion failure (verified: a wrong expected value →
exit 1).

Artifacts: `results.txt` (inputs, expected vs actual), `tool_versions.txt`,
`build.log` (actual command). The source file is **unchanged** (no defect
demonstrated).