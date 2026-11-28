/**
 * \file
 * \brief Cross-check for math::quadraticEquation (task R22-T013).
 *
 * Uses an INDEPENDENT oracle that does NOT call the function under test.
 * Oracle method (different from the source's piecewise real/imag branches):
 *   compute the discriminant once, take a single std::complex sqrt of it,
 *   and apply one unified formula  (-b +/- sqrt(disc)) / (2a).
 * The source instead branches on sign(discriminant) and assembles real/imag
 * parts by hand (math/quadratic_equations_complex_numbers.cpp:60-88).
 *
 * Source contract (math/quadratic_equations_complex_numbers.cpp):
 *   - line 53 : quadraticEquation(long double a, long double b, long double c)
 *   - line 56 : precondition a != 0, else throws std::invalid_argument
 *   - line 60 : discriminant = b*b - 4*a*c
 *   - line 63 : disc == 0 -> two equal real roots -b*0.5/a
 *   - line 73 : disc  > 0 -> two real roots (-b -/+ sqrt(disc))*0.5/a
 *   - line 84 : disc  < 0 -> complex roots (-b*0.5/a, -/+ sqrt(-disc)*0.5/a)
 *   - no global state is mutated (pure); external deps: <array> <complex> <cmath>
 *
 * The two roots are mathematically a set; the source's own tests compare an
 * ordered array, but the docstring does not fix an order, so the oracle
 * comparison below is order-insensitive (canonicalised by rounding + sorting).
 */
#define main quadratic_program_entrypoint
#include "../../math/quadratic_equations_complex_numbers.cpp"
#undef main

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdio>
#include <stdexcept>

using cd = std::complex<long double>;
using arr = std::array<cd, 2>;

static int g_checks = 0;
static int g_failures = 0;

/** Independent oracle: single complex-sqrt formula (NOT the source method). */
static arr oracle(long double a, long double b, long double c) {
    long double disc = b * b - 4 * a * c;
    cd s = std::sqrt(cd(disc, 0));           // complex sqrt handles disc < 0
    cd r0 = (-b - s) / (2.0L * a);
    cd r1 = (-b + s) / (2.0L * a);
    return {r0, r1};
}

static long double round9(long double x) {
    long double e = 1e9L;
    return std::round(x * e) / e;
}

/** Canonical (rounded, sorted) form of a roots array for order-free compare. */
static std::array<cd, 2> canon(arr r) {
    for (auto& z : r) z = cd(round9(z.real()), round9(z.imag()));
    std::sort(r.begin(), r.end(), [](const cd& p, const cd& q) {
        if (p.real() != q.real()) return p.real() < q.real();
        return p.imag() < q.imag();
    });
    return r;
}

static void report(const char* label, long double a, long double b, long double c,
                   arr expected, arr actual, bool ok) {
    ++g_checks;
    if (!ok) ++g_failures;
    std::printf("%s | %-30s | a=%g b=%g c=%g\n", ok ? "PASS" : "FAIL", label, a, b, c);
    if (!ok) {
        std::printf("      expected: (%Lg,%Lg) (%Lg,%Lg)\n", expected[0].real(),
                    expected[0].imag(), expected[1].real(), expected[1].imag());
        std::printf("      actual  : (%Lg,%Lg) (%Lg,%Lg)\n", actual[0].real(),
                    actual[0].imag(), actual[1].real(), actual[1].imag());
    }
}

/** Compare function output against the independent oracle (order-free). */
static void check_against_oracle(long double a, long double b, long double c) {
    arr expected = oracle(a, b, c);
    arr actual = math::quadraticEquation(a, b, c);
    bool ok = (canon(expected) == canon(actual));
    report("oracle cross-check", a, b, c, expected, actual, ok);
}

/** Compare function output against a fixed, hand-calculated expected value. */
static void check_fixed(const char* label, long double a, long double b, long double c,
                        arr expected) {
    arr actual = math::quadraticEquation(a, b, c);
    bool ok = (canon(expected) == canon(actual));
    report(label, a, b, c, expected, actual, ok);
}

int main() {
    std::printf("=== R22-T013 quadraticEquation cross-check ===\n");

    // ---- Source anchors (literal, order-sensitive, exactly representable) ----
    // Mirrors the executable anchors in the task / source test().
    arr equalCase{cd{1, 0}, cd{1, 0}};
    assert(math::quadraticEquation(1, -2, 1) == equalCase);   // anchor 2
    arr complexCase{cd{-2, -1}, cd{-2, 1}};
    assert(math::quadraticEquation(1, 4, 5) == complexCase);  // anchor 3
    // anchor 1: assert(input == expected) form, via the fixed-value checker:
    check_fixed("anchor assert(input==exp)", 1, -2, 1, arr{cd{1, 0}, cd{1, 0}});

    // ---- Derived neighboring supported input (independently calculated) ----
    // Neighbor of anchor (1,4,5): (1,4,4). disc = 16 - 16 = 0 -> equal real
    // root -b/(2a) = -4/2 = -2. Expected {(-2,0), (-2,0)} computed by hand.
    check_fixed("derived neighbor (1,4,4)", 1, 4, 4, arr{cd{-2, 0}, cd{-2, 0}});

    // ---- >= 20 small valid inputs vs independent oracle ----
    // a != 0 (precondition, line 56). Covers disc>0, disc==0, disc<0.
    struct In { long double a, b, c; };
    const In inputs[] = {
        {1, 5, 1},   {1, 1, 1},   {1, 0, 1},   {1, 2, 1},   {1, -4, 4},
        {1, 3, 2},   {1, -3, 2},  {1, 0, -4},  {1, 0, 4},   {2, 4, 2},
        {2, -4, 2},  {2, 3, -2},  {1, -1, -1}, {1, 2, 5},   {3, 6, 3},
        {1, -6, 11}, {1, 6, 11},  {1, -5, 6},  {1, 7, 12},  {-1, 2, -1},
        {-1, 0, 1},  {2, 1, 3},   {1, -2, 0},  {1, 8, 16},
    };
    for (const auto& t : inputs) check_against_oracle(t.a, t.b, t.c);

    // ---- Documented boundary: a == 0 throws std::invalid_argument (line 56) ----
    ++g_checks;
    bool threw = false;
    try {
        math::quadraticEquation(0, 0, 0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    if (!threw) ++g_failures;
    std::printf("%s | %-30s | a=0 -> std::invalid_argument\n", threw ? "PASS" : "FAIL",
                "boundary a==0 throws");

    // ---- Determinism: repeated runs with fresh equivalent inputs agree ----
    ++g_checks;
    arr d1 = math::quadraticEquation(1, -6, 11);
    arr d2 = math::quadraticEquation(1, -6, 11);
    bool det = (d1 == d2);
    if (!det) ++g_failures;
    std::printf("%s | %-30s | repeated run identical\n", det ? "PASS" : "FAIL",
                "determinism");

    std::printf("=== %d checks, %d failure(s) ===\n", g_checks, g_failures);
    return (g_failures == 0) ? 0 : 1;
}