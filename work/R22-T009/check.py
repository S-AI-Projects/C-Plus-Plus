#!/usr/bin/env python3
"""Focused runner for task R22-T009.

Builds dynamic_programming/longest_common_string.cpp with the repository
CMake/compiler settings (-std=c++17 -Wall -Wextra -Wno-register -Werror=vla)
via the harness work/R22-T009/test_lcs.cpp (which #includes the real source
with `main` renamed), runs the correctness checks + scaling measurement, and
propagates failures (non-zero exit on any correctness assertion failure).

Timing is reported but NEVER used as a pass/fail threshold; only correctness
assertions can fail the run.

Artifacts written next to this script:
  - results.txt        : inputs, expected vs actual, scaling table
  - tool_versions.txt  : compiler / cmake / python versions
  - build.log          : compiler command + output
"""
import os
import sys
import platform
from shutil import which
import subprocess

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
SRC = os.path.join(REPO, "dynamic_programming", "longest_common_string.cpp")
HARNESS = os.path.join(HERE, "test_lcs.cpp")
BIN = os.path.join(HERE, "test_lcs.bin")

# Repository CMake/compiler settings (see root CMakeLists.txt).
CXXFLAGS = ["-std=c++17", "-Wall", "-Wextra", "-Wno-register", "-Werror=vla"]


def pick_compiler():
    for c in ("g++", "clang++"):
        if which(c):
            return c
    return None


def run(cmd):
    return subprocess.run(cmd, capture_output=True, text=True)


def main():
    if not os.path.exists(SRC):
        print(f"ERROR: source not found: {SRC}", file=sys.stderr)
        return 2
    cxx = pick_compiler()
    if cxx is None:
        print("ERROR: no C++ compiler (g++/clang++) found", file=sys.stderr)
        return 2

    lines = [f"platform: {platform.platform()}",
             f"python: {sys.version.splitlines()[0]}"]
    for tool in (cxx, "cmake"):
        if which(tool):
            r = run([tool, "--version"])
            first = (r.stdout or r.stderr).splitlines()[0]
            lines.append(f"{tool}: {first}")
    with open(os.path.join(HERE, "tool_versions.txt"), "w") as f:
        f.write("\n".join(lines) + "\n")

    build_cmd = [cxx] + CXXFLAGS + [HARNESS, "-o", BIN]
    build = run(build_cmd)
    with open(os.path.join(HERE, "build.log"), "w") as f:
        f.write("command: " + " ".join(build_cmd) + "\n")
        f.write(f"exit: {build.returncode}\n")
        f.write(build.stdout)
        f.write(build.stderr)
    if build.returncode != 0:
        print("BUILD FAILED:\n" + build.stdout + build.stderr, file=sys.stderr)
        return build.returncode

    proc = run([BIN])
    sys.stdout.write(proc.stdout)
    if proc.stderr:
        sys.stderr.write(proc.stderr)

    with open(os.path.join(HERE, "results.txt"), "w") as f:
        f.write("command(build): " + " ".join(build_cmd) + "\n")
        f.write("command(run): " + " ".join([BIN]) + "\n")
        f.write(f"build exit: {build.returncode}\n")
        f.write(f"run exit: {proc.returncode}\n\n")
        f.write(proc.stdout)
        if proc.stderr:
            f.write("\n[stderr]\n" + proc.stderr)

    return proc.returncode


if __name__ == "__main__":
    sys.exit(main())