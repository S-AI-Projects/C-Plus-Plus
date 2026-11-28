# R22-T013 — Cross-check of `quadraticEquation` (math/quadratic_equations_complex_numbers.cpp)

## Function under test
`math/quadratic_equations_complex_numbers.cpp:53`
```cpp
std::array<std::complex<long double>, 2> quadraticEquation(long double a,
                                                           long double b,
                                                           long double c);
```

| Aspect | Finding | Source |
| --- | --- | --- |
| Public inputs | three `long double` coefficients `a, b, c` | `:53` |
| Precondition | `a != 0` (else throws `std::invalid_argument`) | `:56`–`:58` |
| Result | `std::array<std::complex<long double>, 2>` — the two roots | `:53` |
| Discriminant | `b*b - 4*a*c` | `:60` |
| Branch `disc == 0` | two equal real roots `-b*0.5/a` | `:63`–`:66` |
| Branch `disc  > 0` | real roots `(-b -/+ sqrt(disc))*0.5/a`, imag `0` | `:73`–`:80` |
| Branch `disc  < 0` | complex roots `(-b*0.5/a, -/+ sqrt(-disc)*0.5/a)` | `:84`–`:88` |
| Mutation | none — pure, no global state written | whole function |
| External deps | `<array> <complex> <cmath> <exception>` | includes `:33`–`:41` |

## Oracle (independent, does NOT call the function under test)
`test_quadratic.cpp` computes the expected roots with a **different method**
than the source: it forms the discriminant once, takes a single
`std::complex<long double>` square root of it (which natively handles a
negative discriminant), and applies one unified formula
`(-b ± sqrt(disc)) / (2a)`. The source instead branches on the sign of the
discriminant and assembles real/imaginary parts by hand (`:60`–`:88`).

The two roots are mathematically a set and the docstring fixes no order, so the
comparison canonicalises (round to 1e9, sort by `(real, imag)`) and compares
order-insensitively. This ignores only the ordering the contract leaves
unspecified.

## Coverage (28 checks, all expected values explicit)
- **Source anchors** (literal, order-sensitive, exactly representable):
  - `assert(math::quadraticEquation(1, -2, 1) == equalCase)` → `{(1,0),(1,0)}` (`:132`)
  - `assert(math::quadraticEquation(1, 4, 5) == complexCase)` → `{(-2,-1),(-2,1)}` (`:143`)
  - `assert(input == expected)` form via the fixed-value checker.
- **Derived neighboring supported input** (hand-calculated): `(1,4,4)` — neighbor
  of anchor `(1,4,5)`; `disc = 16-16 = 0` → equal real root `-4/2 = -2` →
  `{(-2,0),(-2,0)}`.
- **24 small valid inputs** (`a != 0`) spanning `disc>0`, `disc==0`, `disc<0`,
  including negative `a`, compared against the independent oracle.
- **Documented boundary**: `a == 0` throws `std::invalid_argument` (`:56`).
- **Determinism**: repeated runs with fresh equivalent inputs give identical
  results.

## How to run
```sh
python3 work/R22-T013/check.py
```
Builds the real source with repository CMake/compiler settings
(`-std=c++17 -Wall -Wextra -Wno-register -Werror=vla`) through the harness
(which `#include`s the source with `main` renamed) and runs the checks.
Exits non-zero on any assertion failure (verified: a wrong expected value →
exit 1).

Artifacts: `results.txt` (inputs, expected vs actual), `tool_versions.txt`,
`build.log` (actual command). The source file is **unchanged** (no defect
demonstrated).