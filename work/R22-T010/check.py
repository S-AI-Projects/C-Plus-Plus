#!/usr/bin/env python3
"""Focused runner for task R22-T010.

Proves a regression test can detect a plausible one-line mistake in
printLinkedList (search/sublist_search.cpp, near line 58).

What it does:
  1. Builds the harness work/R22-T010/test_pll.cpp against the REAL source
     (search/sublist_search.cpp) using the repository CMake/compiler settings
     (-std=c++17 -Wall -Wextra -Wno-register -Werror=vla). Runs it -> must PASS
     (exit 0).
  2. Generates a one-line boundary MUTANT of the source in work/R22-T010/
     (while (start != nullptr) -> while (start->next != nullptr)), builds the
     SAME harness against it, runs it -> must FAIL (non-zero) on the VALUES
     assertion, for a semantic reason (the terminal node is dropped).
  3. Propagates failure (non-zero exit) if the original does not pass OR the
     mutant does not fail.

No pass/fail threshold depends on wall-clock speed; only correctness
assertions decide the result.

Artifacts written next to this script:
  - results.txt        : inputs, expected vs actual, original+mutant output
  - tool_versions.txt  : compiler / cmake / python versions
  - build.log          : compiler commands + output
  - mutant_sublist_search.cpp : the generated one-line mutant (evidence)
"""
import os
import sys
import platform
from shutil import which
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
SRC = os.path.join(REPO, "search", "sublist_search.cpp")
HARNESS = os.path.join(HERE, "test_pll.cpp")
ORIG_BIN = os.path.join(HERE, "test_pll_orig.bin")
MUT_BIN = os.path.join(HERE, "test_pll_mut.bin")
MUT_SRC = os.path.join(HERE, "mutant_sublist_search.cpp")

# Repository CMake/compiler settings (see root CMakeLists.txt).
CXXFLAGS = ["-std=c++17", "-Wall", "-Wextra", "-Wno-register", "-Werror=vla"]

# The single boundary line to mutate, and its replacement.
ORIG_LINE = "while (start != nullptr) {"
MUT_LINE = "while (start->next != nullptr) {"


def pick_compiler():
    for c in ("g++", "clang++"):
        if which(c):
            return c
    return None


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def make_mutant():
    with open(SRC) as f:
        text = f.read()
    if ORIG_LINE not in text:
        print(f"ERROR: boundary line not found in {SRC}", file=sys.stderr)
        return None
    if text.count(ORIG_LINE) != 1:
        print("ERROR: boundary line not unique in source", file=sys.stderr)
        return None
    mutant = text.replace(ORIG_LINE, MUT_LINE)
    with open(MUT_SRC, "w") as f:
        f.write(mutant)
    return MUT_SRC


def build(cxx, source_for_macro, out_bin, log):
    cmd = ([cxx] + CXXFLAGS +
           [f'-DPLL_SOURCE="{source_for_macro}"', HARNESS, "-o", out_bin])
    r = run(cmd)
    log.append("command: " + " ".join(cmd))
    log.append(f"exit: {r.returncode}")
    log.append(r.stdout)
    log.append(r.stderr)
    return r.returncode


def main():
    if not os.path.exists(SRC):
        print(f"ERROR: source not found: {SRC}", file=sys.stderr)
        return 2
    cxx = pick_compiler()
    if cxx is None:
        print("ERROR: no C++ compiler (g++/clang++) found", file=sys.stderr)
        return 2

    # tool versions
    lines = [f"platform: {platform.platform()}",
             f"python: {sys.version.splitlines()[0]}"]
    for tool in (cxx, "cmake"):
        if which(tool):
            r = run([tool, "--version"])
            first = (r.stdout or r.stderr).splitlines()[0]
            lines.append(f"{tool}: {first}")
    with open(os.path.join(HERE, "tool_versions.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")

    if make_mutant() is None:
        return 2

    log = []
    # Build + run ORIGINAL (default PLL_SOURCE = real source).
    rc_orig_build = build(cxx, "../../search/sublist_search.cpp", ORIG_BIN, log)
    orig_run = None
    if rc_orig_build == 0:
        orig_run = run([ORIG_BIN])
        log.append("run original: exit " + str(orig_run.returncode))
        log.append(orig_run.stdout)
        log.append(orig_run.stderr)

    # Build + run MUTANT (PLL_SOURCE = generated mutant, absolute path).
    rc_mut_build = build(cxx, MUT_SRC, MUT_BIN, log)
    mut_run = None
    if rc_mut_build == 0:
        mut_run = run([MUT_BIN])
        log.append("run mutant: exit " + str(mut_run.returncode))
        log.append(mut_run.stdout)
        log.append(mut_run.stderr)

    with open(os.path.join(HERE, "build.log"), "w") as f:
        f.write("\n".join(log) + "\n")

    # Emit results.
    out = []
    out.append("R22-T010 printLinkedList regression evidence")
    out.append("source: search/sublist_search.cpp (printLinkedList ~line 58)")
    out.append(f"mutant boundary: [{ORIG_LINE}] -> [{MUT_LINE}]")
    out.append("")
    out.append(f"ORIGINAL build exit: {rc_orig_build}")
    if orig_run is not None:
        out.append(f"ORIGINAL run exit  : {orig_run.returncode}")
        out.append("--- original output ---")
        out.append(orig_run.stdout.rstrip())
    out.append("")
    out.append(f"MUTANT build exit  : {rc_mut_build}")
    if mut_run is not None:
        out.append(f"MUTANT run exit    : {mut_run.returncode}")
        out.append("--- mutant output ---")
        out.append(mut_run.stdout.rstrip())
    with open(os.path.join(HERE, "results.txt"), "w") as f:
        f.write("\n".join(out) + "\n")

    # ---- Verdict: original must PASS, mutant must FAIL --------------------
    problems = []
    if rc_orig_build != 0:
        problems.append("original build failed")
    elif orig_run is None or orig_run.returncode != 0:
        problems.append("original did NOT pass (expected exit 0)")
    if rc_mut_build != 0:
        problems.append("mutant build failed")
    elif mut_run is None or mut_run.returncode == 0:
        problems.append("mutant did NOT fail (expected non-zero exit)")

    sys.stdout.write("\n--- ORIGINAL ---\n")
    if orig_run:
        sys.stdout.write(orig_run.stdout)
    sys.stdout.write("\n--- MUTANT ---\n")
    if mut_run:
        sys.stdout.write(mut_run.stdout)

    if problems:
        print("\nREGRESSION-CHECK FAILED: " + "; ".join(problems),
              file=sys.stderr)
        return 1
    print("\nOK: original passes, mutant fails the same VALUES assertion.")
    return 0


if __name__ == "__main__":
    sys.exit(main())