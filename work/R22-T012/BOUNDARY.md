# R22-T012 — Supported boundaries of `h` (search/hash_search.cpp)

## Function under test
`search/hash_search.cpp:45`
```cpp
int h(int key) { return key % HASHMAX; }
```

| Aspect | Finding | Source |
| --- | --- | --- |
| Public input | one `int key` | `hash_search.cpp:45` |
| Result | `int` = `key % HASHMAX` (C++ truncated division; sign follows the dividend) | `hash_search.cpp:45` |
| Mutation | none — pure function, no global state written | `hash_search.cpp:45` |
| External dependency | macro `HASHMAX` | `hash_search.cpp:22` (`#define HASHMAX 5`) |
| Result is consumed as | index into `hashtab[HASHMAX]` (array of `HASHMAX` nodes) | `hash_search.cpp:35`, used at `:57` and `:79` |

## Supported domain
The result of `h` is used as an index into `hashtab[HASHMAX]` (line 35), whose
valid indices are `0 .. HASHMAX-1` (`0 .. 4`). Therefore the **smallest
supported domain** around `h` is:

> keys `k` with `h(k) ∈ [0, HASHMAX-1]`, i.e. `k >= 0`.

For `k < 0`, C++ `%` yields a non-positive result; a negative result indexes
`hashtab` out of bounds (undefined at the call site). The source defines **no**
rejection (no exception, no sentinel), so negative keys are recorded as
**explicitly unsupported** and no rejection rule is added.

## Boundary table (each supported boundary is asserted in `test_h.cpp`)

| Class | Input `key` | Expected `h(key)` | Contract / source line | Side of boundary |
| --- | --- | --- | --- | --- |
| valid interior (ordinary) | `7` | `2` | `:45` `key%HASHMAX`; `:22` `HASHMAX=5` | interior |
| valid boundary — smallest valid input | `0` | `0` | `:45`; `:35` index `0` valid (lower bound) | lower edge (supported) |
| valid boundary — upper index | `4` | `4` | `:45`; `:35` index `HASHMAX-1=4` (upper bound) | upper edge (supported) |
| valid boundary — wrap multiple | `5` | `0` | `:45`; `:22` `HASHMAX=5` | wraps to lower bound |
| unsupported — negative index | `-1` | `-1` | `:45` `h(-1)=-1`; `:35` `hashtab[-1]` OOB (undefined) | just outside (unsupported) |

The pair `key=0` (supported, → index 0) and `key=-1` (unsupported, → index -1)
sit on opposite sides of the documented lower boundary; `key=4`/`key=5` sit on
opposite sides of the wrap boundary.

## How to run
```sh
python3 work/R22-T012/check.py
```
Builds `search/hash_search.cpp` with the repository CMake/compiler settings
(`-std=c++17 -Wall -Wextra -Wno-register -Werror=vla`) through
`work/R22-T012/test_h.cpp` (which `#include`s the real source with `main`
renamed) and runs the assertions. Exits non-zero on any assertion failure.

Artifacts: `results.txt` (inputs, expected vs actual), `tool_versions.txt`,
`build.log` (actual command).