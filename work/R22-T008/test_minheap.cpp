/**
 * \file
 * \brief Failure-behavior checks for MinHeap (task R22-T008).
 *
 * Exercises the documented absent-result branch of MinHeap::extractMin():
 *   data_structures/binaryheap.cpp:85  int MinHeap::extractMin()
 *   data_structures/binaryheap.cpp:86      if (heap_size <= 0)
 *   data_structures/binaryheap.cpp:87          return INT_MAX;   // sentinel
 *
 * The contract is TOTAL (no exceptions are thrown anywhere in the class), so
 * the "failure" is the valid empty/missing-result case: extracting from an
 * empty heap returns the INT_MAX sentinel (line 87). No exception is invented.
 *
 * Boundary: heap_size == 0 (sentinel, line 86-87) vs heap_size == 1
 * (line 88-91, returns the sole element). Tests sit on both sides.
 *
 * Build/run: see check.py (repository CMake/compiler settings:
 *            -std=c++17 -Wall -Wextra -Wno-register -Werror=vla).
 */
#define main binaryheap_program_entrypoint
#include "../../data_structures/binaryheap.cpp"
#undef main

#include <climits>
#include <cstdio>

static int g_checks = 0;
static int g_failures = 0;

/** Assert actual == expected for one literal scenario, naming the contract. */
static void expect_eq(const char* label, long long actual, long long expected,
                      const char* contract) {
    ++g_checks;
    bool ok = (actual == expected);
    std::printf("%s | %-38s | actual=%lld expected=%lld | %s\n",
                ok ? "PASS" : "FAIL", label, actual, expected, contract);
    if (!ok) ++g_failures;
}

int main() {
    std::printf("=== R22-T008 MinHeap failure-behavior checks (binaryheap.cpp) ===\n");
    std::printf("(INT_MAX sentinel value = %d)\n", INT_MAX);

    // ---- Failure / absent-result branch: smallest valid input ----
    // Smallest valid MinHeap (capacity 1) with no insertions -> heap_size == 0.
    // extractMin() takes the `heap_size <= 0` branch (line 86) and returns the
    // INT_MAX sentinel (line 87). This is the documented absent-result case.
    {
        MinHeap h(1);                       // capacity 1 = smallest valid cap
        expect_eq("empty extractMin -> sentinel", h.extractMin(), INT_MAX,
                  "binaryheap.cpp:86 heap_size<=0; :87 return INT_MAX");
    }

    // ---- Other side of the boundary: heap_size == 1 ----
    // One element -> extractMin takes the `heap_size == 1` branch (line 88-91)
    // and returns that element; heap_size returns to 0.
    {
        MinHeap h(1);
        h.insertKey(42);                    // line 55 insertKey
        expect_eq("single-element extractMin", h.extractMin(), 42,
                  "binaryheap.cpp:88 heap_size==1; :90 return harr[0]");
    }

    // ---- Caller-owned state stays valid after the failure; success follows ----
    // After the empty extractMin returned INT_MAX, the heap is still empty and
    // usable: insertKey then getMin/extractMin succeed on the same object.
    {
        MinHeap h(1);
        (void)h.extractMin();               // failure: returns INT_MAX (empty)
        h.insertKey(5);                     // line 55 - state still valid
        expect_eq("getMin after failure", h.getMin(), 5,
                  "binaryheap.cpp:43 getMin harr[0]; state valid post-failure");
        expect_eq("successful call after failure", h.extractMin(), 5,
                  "binaryheap.cpp:88 heap_size==1 path after recovery");
        // And extracting again (now empty) returns the sentinel once more.
        expect_eq("empty again -> sentinel", h.extractMin(), INT_MAX,
                  "binaryheap.cpp:86 heap_size<=0; :87 return INT_MAX");
    }

    // ---- Ordinary valid input (one ordinary MinHeap) ----
    // Mirror the driver: insert {3,2,15,5,4,45}; the minimum is 2, next is 3.
    {
        MinHeap h(11);
        h.insertKey(3);                     // line 55
        h.insertKey(2);
        h.insertKey(15);
        h.insertKey(5);
        h.insertKey(4);
        h.insertKey(45);
        expect_eq("ordinary extractMin (min)", h.extractMin(), 2,
                  "binaryheap.cpp:85 extractMin; min of {3,2,15,5,4,45}=2");
        expect_eq("ordinary getMin (next min)", h.getMin(), 3,
                  "binaryheap.cpp:43 getMin; next min = 3");
    }

    std::printf("=== %d checks, %d failure(s) ===\n", g_checks, g_failures);
    return (g_failures == 0) ? 0 : 1;
}