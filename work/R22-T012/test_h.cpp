/**
 * \file
 * \brief Boundary checks for h() defined in search/hash_search.cpp (task R22-T012)
 *
 * This harness does NOT re-implement h(). It textually includes the real
 * repository source (search/hash_search.cpp) with its `main` renamed, so the
 * assertions below exercise the *actual* h() and the *actual* HASHMAX macro.
 *
 * Contract under test (source: search/hash_search.cpp):
 *   - line 22: `#define HASHMAX 5`            -> modulus is 5
 *   - line 35: `node hashtab[HASHMAX];`       -> valid index range is [0, HASHMAX-1] = [0, 4]
 *   - line 45: `int h(int key){return key%HASHMAX;}` -> result = key % 5,
 *              sign follows the dividend (C++ truncated division).
 *
 * Supported domain (smallest supported domain around h): keys k with
 * h(k) in [0, HASHMAX-1], i.e. k >= 0. For k < 0 the result is <= 0 and a
 * negative result indexes hashtab out of bounds (undefined at the call site);
 * the source defines no rejection, so we record that as unsupported and add
 * NO rejection rule here.
 *
 * Build/run: see check.py (repository CMake/compiler settings:
 *            -std=c++17 -Wall -Wextra -Wno-register -Werror=vla).
 */
#define main hash_search_program_entrypoint
#include "../../search/hash_search.cpp"
#undef main

#include <cstdio>

static int g_failures = 0;
static int g_checks = 0;

/**
 * Assert actual == expected for one literal input, printing the source line
 * that establishes the precondition (the "contract").
 */
static void expect_eq(const char* label, int key, int expected,
                      const char* contract) {
    int actual = h(key);  // call the REAL h from search/hash_search.cpp
    ++g_checks;
    bool ok = (actual == expected);
    std::printf("%s | %-34s | h(%d) expected=%d actual=%d | %s\n",
                ok ? "PASS" : "FAIL", label, key, expected, actual, contract);
    if (!ok) {
        ++g_failures;
    }
}

int main() {
    std::printf("=== R22-T012 h() boundary checks (search/hash_search.cpp) ===\n");

    // --- Valid interior (ordinary input) ---
    // Precondition: line 45 (key % HASHMAX) + line 22 (HASHMAX == 5).
    // 7 % 5 == 2, an interior index of hashtab[HASHMAX] (line 35).
    expect_eq("valid interior (ordinary)", 7, 2,
              "hash_search.cpp:45 key%HASHMAX; :22 HASHMAX=5");

    // --- Valid boundary: smallest valid input ---
    // Precondition: line 45 + line 22; result 0 is the lower bound of the
    // valid index range established by line 35 (hashtab[HASHMAX]).
    // 0 is the smallest key whose h(key) is a valid index (0 % 5 == 0).
    expect_eq("valid boundary: smallest valid", 0, 0,
              "hash_search.cpp:45 key%HASHMAX; :35 index 0 valid");

    // --- Valid boundary: upper index bound (HASHMAX-1) ---
    // Precondition: line 45 + line 22; result 4 == HASHMAX-1, the upper
    // bound of the valid index range from line 35.
    expect_eq("valid boundary: upper index", 4, 4,
              "hash_search.cpp:45 key%HASHMAX; :35 index HASHMAX-1=4");

    // --- Valid boundary: wrap at a multiple of HASHMAX ---
    // Precondition: line 45 + line 22; 5 % 5 == 0 wraps to the lower bound.
    expect_eq("valid boundary: wrap multiple", 5, 0,
              "hash_search.cpp:45 key%HASHMAX; :22 HASHMAX=5");

    // --- Unsupported side, just below the supported region ---
    // Precondition: line 45 yields -1 for key -1 (sign follows dividend);
    // line 35 hashtab[HASHMAX] has no index -1, so this key is OUTSIDE the
    // supported domain. The source defines no rejection (no exception /
    // sentinel), so we only RECORD the value; we add no rejection rule.
    expect_eq("unsupported: negative index", -1, -1,
              "hash_search.cpp:45 h(-1)=-1; :35 hashtab[-1] OOB (undef)");

    std::printf("=== %d checks, %d failure(s) ===\n", g_checks, g_failures);
    return (g_failures == 0) ? 0 : 1;
}