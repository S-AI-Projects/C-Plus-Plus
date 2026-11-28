#!/usr/bin/env python3
"""Focused runner for task R22-T012.

Builds search/hash_search.cpp with the repository CMake/compiler settings
(-std=c++17 -Wall -Wextra -Wno-register -Werror=vla) via the test harness
work/R22-T012/test_h.cpp (which #includes the real source with `main`
renamed), executes the h() boundary assertions, and propagates failures.

Exit code is non-zero when any assertion fails (or the build/run fails).

Artifacts written next to this script:
  - results.txt        : inputs, expected vs actual, contract line per check
  - tool_versions.txt  : compiler / cmake / python versions
  - build.log          : compiler stderr/stdout
"""
import os
import subprocess
import sys
import platform

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
SRC = os.path.join(REPO, "search", "hash_search.cpp")
HARNESS = os.path.join(HERE, "test_h.cpp")
BIN = os.path.join(HERE, "test_h.bin")

# Repository CMake/compiler settings (see root CMakeLists.txt).
CXXFLAGS = ["-std=c++17", "-Wall", "-Wextra", "-Wno-register", "-Werror=vla"]


def pick_compiler():
    for c in ("g++", "clang++"):
        from shutil import which
        if which(c):
            return c
    return None


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, **kw)


def main():
    if not os.path.exists(SRC):
        print(f"ERROR: source not found: {SRC}", file=sys.stderr)
        return 2
    cxx = pick_compiler()
    if cxx is None:
        print("ERROR: no C++ compiler (g++/clang++) found", file=sys.stderr)
        return 2

    # --- record tool versions ---
    ver_lines = []
    ver_lines.append(f"platform: {platform.platform()}")
    ver_lines.append(f"python: {sys.version.splitlines()[0]}")
    for tool in (cxx, "cmake"):
        from shutil import which
        if which(tool):
            r = run([tool, "--version"])
            ver_lines.append(f"{tool}: {r.stdout.splitlines()[0] if r.stdout else r.stderr.splitlines()[0]}")
    with open(os.path.join(HERE, "tool_versions.txt"), "w") as f:
        f.write("\n".join(ver_lines) + "\n")

    # --- build (repository settings) ---
    build_cmd = [cxx] + CXXFLAGS + [HARNESS, "-o", BIN]
    build = run(build_cmd)
    with open(os.path.join(HERE, "build.log"), "w") as f:
        f.write("command: " + " ".join(build_cmd) + "\n")
        f.write("exit: %d\n" % build.returncode)
        f.write(build.stdout)
        f.write(build.stderr)
    if build.returncode != 0:
        print("BUILD FAILED:\n" + build.stdout + build.stderr, file=sys.stderr)
        return build.returncode

    # --- run assertions ---
    run_proc = run([BIN])
    out = run_proc.stdout
    sys.stdout.write(out)
    if run_proc.stderr:
        sys.stderr.write(run_proc.stderr)

    # --- persist results (inputs, expected vs actual, contract, exit) ---
    with open(os.path.join(HERE, "results.txt"), "w") as f:
        f.write("command(build): " + " ".join(build_cmd) + "\n")
        f.write("command(run): " + " ".join([BIN]) + "\n")
        f.write("build exit: %d\n" % build.returncode)
        f.write("run exit: %d\n\n" % run_proc.returncode)
        f.write(out)
        if run_proc.stderr:
            f.write("\n[stderr]\n" + run_proc.stderr)

    return run_proc.returncode


if __name__ == "__main__":
    sys.exit(main())