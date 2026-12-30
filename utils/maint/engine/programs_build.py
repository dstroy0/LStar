# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
"""The programs of LStar, each row of bin_names.tsv, built into build/programs.

    programs_build.py              every program that this system builds

    programs_build.py NAME...      those programs alone

    programs_build.py --list       the names, and nothing built

    programs_build.py --started    each built program started with no word

The build of a program is that of includes/develop/tools/tools.c. The protocol uses the same build. This script links
programs_build.c with the library of the suites and starts it with the names. The compilers come from the PATH.

A program of the device needs nvcc. macOS has no nvcc, and the script leaves those programs out there. Exit 0 where
each program built."""

import os
import subprocess
import sys

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
sys.path[:0] = [TOP, os.path.join(TOP, "utils", "test")]

import harness_cli  # noqa: E402
import harness_unity  # noqa: E402

OUT = os.path.join(TOP, "build", "programs")
# the programs whose build has a pass of nvcc
DEVICE = ("orior_cubin_run",)


def names():
    """the programs of bin_names.tsv that this system builds, in the order of the table"""
    with open(os.path.join(TOP, "bin_names.tsv"), encoding="utf-8") as table:
        rows = [line.rstrip("\r\n").split("\t") for line in table if line.strip()]
    programs = [row[1] for row in rows[1:] if row[2] == "program"]
    return [name for name in programs if not (sys.platform == "darwin" and name in DEVICE)]


def builder():
    """the path of programs_build, linked with the library of the suites, or None with the report of the compiler"""
    target, suffix, libraries = harness_unity.host_target()
    library = harness_cli.suite_library_built(target, dict(os.environ))
    if library is None:
        return None
    program = os.path.join(OUT, "builder", "programs_build" + suffix)
    os.makedirs(os.path.dirname(program), exist_ok=True)
    source = os.path.join(TOP, "utils", "maint", "engine", "programs_build.c")
    command = [os.environ.get("CC", "clang"), "--target=" + target, "-std=c11", *harness_unity.plain_words(TOP),
               *harness_unity.compile_words(TOP), source, library, *libraries, "-o", program]
    linked = subprocess.run(command, capture_output=True, text=True, check=False)
    if linked.returncode != 0:
        print(linked.stdout + linked.stderr)
        return None
    return program


def started():
    """each program started with no word: the count of those that are not there, do not end, print nothing or crash"""
    failed = 0
    suffix = ".exe" if sys.platform == "win32" else ""
    for name in names():
        try:
            ran = subprocess.run([os.path.join(OUT, name + suffix)], cwd=OUT, stdin=subprocess.DEVNULL, capture_output=True,
                                 text=True, errors="replace", timeout=30, check=False)
            said = (ran.stdout + ran.stderr).strip()
            # a program of its own exit gives a small code. A crash gives a signal, or a status of Windows past 255
            fine = bool(said) and 0 <= ran.returncode < 256
            print("  %s  %s: exit %d, %s" % ("ok    " if fine else "FAILED", name, ran.returncode, said.split("\n")[0][:90]))
        except (OSError, subprocess.TimeoutExpired) as error:
            fine = False
            print("  FAILED  %s: %s" % (name, error))
        failed += 0 if fine else 1
    print("%d programs, %d did not start" % (len(names()), failed))
    return failed


def main():
    words = sys.argv[1:]
    if words == ["--list"]:
        print("\n".join(names()))
        return 0
    if words == ["--started"]:
        return 1 if started() else 0
    program = builder()
    if program is None:
        return 1
    root = TOP.replace("\\", "/")
    return subprocess.run([program, root, OUT.replace("\\", "/"), *(words or names())], cwd=TOP, check=False).returncode


if __name__ == "__main__":
    sys.exit(main())
