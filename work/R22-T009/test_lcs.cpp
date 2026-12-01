/**
 * \file
 * \brief Correctness + scaling measurement for longest_common_string_length
 *        (task R22-T009).
 *
 * Source contract (dynamic_programming/longest_common_string.cpp):
 *   - line 28 : std::size_t longest_common_string_length(const std::string& a,
 *                                                          const std::string& b)
 *   - line 33-46 : bottom-up DP over an (size_a+1) x (size_b+1) table
 *   - returns the length of the longest common SUBSEQUENCE
 *   - pure (const refs, local table only); deps <vector> <string> <utility>
 *   - complexity (docstring line 23): O(size_a * size_b) time and memory
 *
 * Input-size variable for this algorithm: n = |a| = |b| (square inputs).
 * The DP always fills the whole (n+1)x(n+1) table, so the operation count is
 * exactly (n+1)^2 cells for every input of size n: worst-case == observed.
 *
 * Measurement policy (per the task):
 *   - Only the algorithm call is timed (std::chrono around the call); process
 *     startup, I/O and compilation are excluded (compilation is the separate
 *     build step in check.py; no printing happens inside the timed region).
 *   - Three increasing sizes, five repetitions each, FIXED seeds, fresh inputs
 *     per repetition; report median and range (min..max).
 *   - Correctness of measured cases is checked OUTSIDE the timed interval via
 *     properties the source's own tests rely on (symmetry, reversal, bounds).
 *   - No pass/fail threshold depends on wall-clock speed; only correctness
 *     assertions can fail the run.
 */
#define main lcs_program_entrypoint
#include "../../dynamic_programming/longest_common_string.cpp"
#undef main

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

static int g_checks = 0;
static int g_failures = 0;

static void expect_eq(const char* label, unsigned long long actual,
                      unsigned long long expected, const char* contract) {
    ++g_checks;
    bool ok = (actual == expected);
    std::printf("%s | %-40s | actual=%llu expected=%llu | %s\n",
                ok ? "PASS" : "FAIL", label, actual, expected, contract);
    if (!ok) ++g_failures;
}

using lcs_t = std::size_t (*)(const std::string&, const std::string&);
static lcs_t F = &longest_common_string_length;

int main() {
    std::printf("=== R22-T009 longest_common_string_length checks ===\n");

    // ---- Correctness: literal inputs with explicit expected values ----
    // (a, b, expectedLCS). Covers the source anchors: forward, symmetric
    // (b,a), and reversed inputs all asserted to the same expected value.
    struct TC { const char* a; const char* b; unsigned long long exp; };
    const TC cases[] = {
        {"", "", 0},          {"ab", "ab", 2},        {"ab", "ba", 1},
        {"", "xyz", 0},       {"abcde", "ace", 3},    {"BADANA", "ANADA", 3},
        {"BADANA", "CANADAS", 3},
        {"a1a234a5aaaa6", "A1AAAA234AAA56AAAAA", 6},
        {"123x", "123", 3},   {"12x3x", "123", 3},    {"1x2x3x", "123", 3},
        {"x1x2x3x", "123", 3},{"x12x3x", "123", 3},
    };
    for (const auto& t : cases) {
        std::string a = t.a, b = t.b;
        expect_eq("anchor LCS(a,b)", F(a, b), t.exp, "longest_common_string.cpp:28");
        expect_eq("anchor LCS(b,a) symmetric", F(b, a), t.exp,
                  "symmetry (source test_..._is_symmetric)");
        expect_eq("anchor LCS(reverse a,rev b)", F(reverse_str(a), reverse_str(b)),
                  t.exp, "reversed inputs (source test_..._reversed_inputs)");
    }

    // ---- Derived neighboring supported input (hand-calculated) ----
    // Neighbor of ("abcde","ace",3): ("abcde","abce"). LCS = "abce" -> 4.
    expect_eq("derived neighbor (abcde,abce)", F("abcde", "abce"), 4,
              "hand: LCS(abcde,abce)=abce=4; :28");

    // ---- Scaling measurement (correctness checked outside timed region) ----
    std::printf("\n-- scaling (n = |a| = |b|; work = (n+1)^2 DP cells) --\n");
    std::printf("%-6s %-12s %-14s %-16s %-14s %-8s\n", "n", "cells", "median_ms",
                "range_ms", "correct", "reps");
    const std::vector<std::size_t> sizes = {200, 400, 800};
    const std::string alphabet = "abcd";
    for (std::size_t n : sizes) {
        std::vector<double> ms;
        bool correct = true;
        for (int rep = 0; rep < 5; ++rep) {
            // fixed seed per (size, rep): reproducible, fresh input each rep
            std::mt19937 rng(1234567u + static_cast<unsigned>(n) * 31u +
                             static_cast<unsigned>(rep));
            std::string a(n, 'a'), b(n, 'a');
            for (std::size_t i = 0; i < n; ++i) a[i] = alphabet[rng() % 4];
            for (std::size_t i = 0; i < n; ++i) b[i] = alphabet[rng() % 4];

            // TIMED REGION: only the algorithm call(s) for the forward result.
            auto t0 = std::chrono::steady_clock::now();
            std::size_t r = F(a, b);
            auto t1 = std::chrono::steady_clock::now();
            ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());

            // CORRECTNESS (outside timed region): symmetry, reversal, bounds.
            bool ok = (F(b, a) == r) &&
                      (F(reverse_str(a), reverse_str(b)) == r) &&
                      (r <= std::min(a.size(), b.size()));
            correct = correct && ok;
        }
        std::sort(ms.begin(), ms.end());
        double median = ms[ms.size() / 2];
        double lo = ms.front(), hi = ms.back();
        std::printf("%-6zu %-12zu %-14.4f %-16s %-8s %-8d\n", n, (n + 1) * (n + 1),
                    median, (std::to_string(lo) + ".." + std::to_string(hi)).c_str(),
                    correct ? "PASS" : "FAIL", 5);
        ++g_checks;
        if (!correct) ++g_failures;
    }

    std::printf("\n=== %d checks, %d failure(s) ===\n", g_checks, g_failures);
    return (g_failures == 0) ? 0 : 1;
}