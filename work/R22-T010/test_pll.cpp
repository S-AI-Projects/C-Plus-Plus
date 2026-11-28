/**
 * \file
 * \brief Regression + contract checks for printLinkedList
 *        (task R22-T010, search/sublist_search.cpp).
 *
 * Source contract (search/sublist_search.cpp, printLinkedList near line 58):
 *   void printLinkedList(Node *start)
 *     - public input : Node* start (head of a list), passed BY VALUE
 *     - result       : void; writes "->" << data for every node, then endl
 *     - mutation     : only the LOCAL pointer is advanced; the nodes and the
 *                      caller's head pointer are NOT modified (ownership
 *                      preserved)
 *     - deps         : <iostream> (std::cout); Node{uint32_t data; Node* next}
 *
 * Fixture (per task):
 *   - three DISTINCT nodes A->B->C (distinct data AND distinct addresses)
 *   - the smallest supported list (a single node)
 *   - values and node links are checked SEPARATELY, so a value-only
 *     comparison cannot hide a broken link.
 *
 * The SAME named assertions are run against the original source and against a
 * one-line boundary mutant (while (start != nullptr) -> while (start->next ...)).
 * Original must PASS (exit 0); mutant must FAIL the "values" assertion for a
 * semantic reason (it drops the final node / mishandles the terminal link).
 *
 * The source under test is selected at compile time via PLL_SOURCE so check.py
 * can build this harness against both the real file and the generated mutant.
 */
#ifndef PLL_SOURCE
#define PLL_SOURCE "../../search/sublist_search.cpp"
#endif
#define main sublist_search_program_entrypoint
#include PLL_SOURCE
#undef main

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

static int g_checks = 0;
static int g_failures = 0;

static void check(bool ok, const char* label, const std::string& detail) {
    ++g_checks;
    std::printf("%s | %-46s | %s\n", ok ? "PASS" : "FAIL", label,
                detail.c_str());
    std::fflush(stdout);  // keep output visible even if a later run aborts
    if (!ok) ++g_failures;
}

// Capture what printLinkedList writes to std::cout.
static std::string capture_print(search::sublist_search::Node* head) {
    std::ostringstream oss;
    std::streambuf* old = std::cout.rdbuf(oss.rdbuf());
    search::sublist_search::printLinkedList(head);
    std::cout.rdbuf(old);
    return oss.str();
}

int main() {
    using namespace search::sublist_search;
    std::printf("=== R22-T010 printLinkedList checks ===\n");

    // ---- Fixture: three DISTINCT nodes A -> B -> C ------------------------
    Node* A = new Node{10, nullptr};
    Node* B = new Node{20, nullptr};
    Node* C = new Node{30, nullptr};
    A->next = B;
    B->next = C;
    C->next = nullptr;

    // Distinctness preconditions (distinct data AND distinct addresses).
    check(A != B && B != C && A != C, "nodes A,B,C have distinct addresses",
          "A!=B && B!=C && A!=C");
    check(A->data != B->data && B->data != C->data && A->data != C->data,
          "nodes A,B,C have distinct data", "10,20,30 distinct");

    Node* head = A;  // caller's head pointer (must be unchanged after the call)

    // ---- Run printLinkedList, capture output ------------------------------
    std::string out = capture_print(head);

    // ---- (1) VALUES: exact sequence, each node's value once, in order -----
    // Expected rendering: "->10->20->30\n" (one "->data" per node + endl).
    const std::string expected_values = "->10->20->30\n";
    check(out == expected_values, "VALUES: printed sequence == ->10->20->30",
          "actual=[" + out + "] expected=[" + expected_values + "]");

    // Each expected value appears exactly once (no dropped/duplicated node).
    auto count = [&](const std::string& needle) {
        std::size_t c = 0, p = 0;
        while ((p = out.find(needle, p)) != std::string::npos) {
            ++c;
            p += needle.size();
        }
        return c;
    };
    check(count("->10") == 1 && count("->20") == 1 && count("->30") == 1,
          "VALUES: each of 10,20,30 appears exactly once",
          "counts 10=" + std::to_string(count("->10")) +
              " 20=" + std::to_string(count("->20")) +
              " 30=" + std::to_string(count("->30")));

    // ---- (2) LINKS: node links preserved (checked SEPARATELY from values) --
    // A value-only comparison could pass while links are broken; assert the
    // physical links and the caller's head are untouched by printLinkedList.
    check(head == A, "LINKS: caller head pointer still points to A",
          "head==A");
    check(A->next == B, "LINKS: A->next == B", "A->next==B");
    check(B->next == C, "LINKS: B->next == C", "B->next==C");
    check(C->next == nullptr, "LINKS: C->next == nullptr (terminator intact)",
          "C->next==nullptr");
    // Ownership/mutation contract: traversal terminated (no infinite loop) and
    // the three nodes are still the same distinct objects.
    check(A != B && B != C && A != C, "LINKS: nodes remain distinct after call",
          "A!=B && B!=C && A!=C");

    // ---- Smallest supported list: a single node --------------------------
    Node* S = new Node{7, nullptr};
    std::string out1 = capture_print(S);
    const std::string expected_single = "->7\n";
    check(out1 == expected_single, "SINGLE: one-node list prints ->7",
          "actual=[" + out1 + "] expected=[" + expected_single + "]");
    check(S->next == nullptr && S->data == 7,
          "SINGLE: one-node list unchanged after call",
          "S->next==nullptr && S->data==7");

    delete A;
    delete B;
    delete C;
    delete S;

    std::printf("\n=== %d checks, %d failure(s) ===\n", g_checks, g_failures);
    return (g_failures == 0) ? 0 : 1;
}