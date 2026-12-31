# LStar - Copyright (C) 2026 Douglas Quigg (dstroy0) <dquigg123@gmail.com>
# SPDX-License-Identifier: AGPL-3.0-or-later OR LicenseRef-Commercial OR LicenseRef-Educational
"""harness.py verify: each module built by every toolchain on this host, its behavior and its lowering compared.

A module is one source under src or includes: a .c, or a .cu or .cpp as host C++. Each module goes through these parts,
for each toolchain that this host has:

  behavior   the module's Unity suite, with the module compiled by that toolchain, and run. The cases judge each build
             alike. The library of the suites comes from clang. A module with no suite has no behavior part

  ir         clang only: the source emitted as LLVM IR and lowered from it. The instructions of each function must be
             those of the direct compile. The suite then runs on the build that came from the IR

  gimple     gcc only: the optimized GIMPLE of the source, kept beside the disassembly

  disasm     each object disassembled with llvm-objdump: a listing for each function, and its count of instructions

  ghidra     each object analyzed and decompiled by Ghidra headless, in WSL on Windows: a .c for each function

The rows gcc-ppc64le and gcc-ppc64 build for PowerPC with the cross compilers of GNU, one row for each byte order. Such a
row is there where a Linux host has the compilers and the emulator of QEMU. These rows have no behavior part, as the
library of the suites is for the processor of the host.

A run is one folder, build/verify-<stamp>/<module>/<toolchain>/. The functions.tsv of a module holds the count of
instructions of each function under every toolchain, with the count of Ghidra beside it. A function that one toolchain
lowers in its own way reads off that table.

A source that a toolchain does not compile fails the run. The objects of gcc on Windows are for another C library than
the one of the suites. Thus gcc has no behavior part there."""

import concurrent.futures
import json
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

from utils.tools import findroot  # noqa: E402
from utils.tools import toolchain_where  # noqa: E402

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness_cli  # noqa: E402
import harness_unity  # noqa: E402

ROOT = findroot.root()
WINDOWS = os.name == "nt"
# the groups that --tag names, each the folders of its sources
TAGS = {
    "learn": ("includes/compute", "src/cu/transpiler/lstar/protocol/khw_learn"),
    "query": ("includes/develop", "includes/program", "src/cu/transpiler/lstar/protocol/query"),
    "formats": ("includes/file_defs",),
    "protocol": ("src/cu/transpiler/lstar",),
    "vendor": ("src/cu/transpiler/vendor_bin_layouts",),
    "platform": ("includes/platform",),
}
# the sources that need a kit that a host may not have: the driver kit of Windows and the loader of Linux
OTHER_KITS = ("bar0_driver.c",) + (("tables_intercept.c",) if sys.platform != "linux" else ())
GHIDRA_SCRIPT = os.path.join("deps", "mmgr", "test", "verify", "DecompileAll.java")
GHIDRA_WSL = "/mnt/orior_test/tools/ghidra"
# the copies of Ghidra that run at once, each a Java machine with a heap of its own
GHIDRA_JOBS = 4


def ran(command, env=None, cwd=ROOT, limit=600):
    """a command run whole, with its output as text. A command past its limit has the exit code 124"""
    try:
        return subprocess.run([str(word) for word in command], cwd=cwd, capture_output=True, text=True, errors="replace",
                              env=env, timeout=limit, check=False)
    except subprocess.TimeoutExpired:
        return subprocess.CompletedProcess(command, 124, "", "stopped after %d s" % limit)


class Toolchain:
    """one compiler: how it takes a source, and whether its objects link with the library of the suites"""

    def __init__(self, name, c, cxx, style, links, extra=(), runners=()):
        self.name = name
        self.extra = extra
        self.runners = runners
        self.c = c
        self.cxx = cxx
        self.style = style
        self.links = links
        self.env = None

    def present(self):
        if None in (shutil.which(self.c), shutil.which(self.cxx)) or (self.style == "msvc" and self.env is None):
            return False
        return not self.runners or self.runner() is not None

    def runner(self):
        """the emulator that runs the programs of another processor, or None where the host has none of its names"""
        return next((found for found in map(shutil.which, self.runners) if found), None)

    def compile(self, words, source, out, extra=()):
        """`source` compiled into `out` with the words of the compile database, less the words of clang alone"""
        cxx = "-xc++" in words
        standard = next(word for word in words if word.startswith("-std="))[len("-std="):]
        folders = [word[2:] for word in words if word.startswith("-I") and len(word) > 2]
        folders += [words[at + 1] for at, word in enumerate(words) if word in ("-I", "-isystem")]
        settings = [word[2:] for word in words if word.startswith("-D")]
        if self.style == "msvc":
            # The sources of C++17 name the members of a record in its initializer, and cl takes that from C++20 on
            standard = "c++20" if standard == "c++17" and self.name == "msvc" else standard
            command = [self.cxx if cxx else self.c, "/nologo", "/c", "/O2", "/Z7", "/w", "/Zc:preprocessor",
                       "/std:" + standard, "/TP" if cxx else "/Tc" + source]
            command += [] if cxx or self.name == "clang-cl" else ["/experimental:c11atomics"]
            command += ["/Zc:__cplusplus", "/EHsc", source] if cxx else []
            command += ["/I" + path for path in folders] + ["/D" + one for one in settings]
            command += list(extra) + ["/Fo" + out]
        else:
            command = [self.cxx if cxx else self.c, "-c", "-x", "c++" if cxx else "c", "-std=" + standard, "-O2", "-g", "-w", *self.extra]
            command += ["-I" + path for path in folders] + ["-D" + one for one in settings]
            command += list(extra) + ["-o", out, source]
        return ran(command, self.env)


def msvc_env():
    """the environment that vcvars64 sets, read once. cl needs it for its headers. None where the host has no MSVC"""
    cl = toolchain_where.where("msvc", "cl", quiet=True) if WINDOWS else None
    if not cl:
        return None
    # cl is VC/Tools/MSVC/<version>/bin/Hostx64/x64/cl.exe, and the script is VC/Auxiliary/Build/vcvars64.bat
    top = cl
    for _ in range(8):
        top = os.path.dirname(top)
    script = os.path.join(top, "VC", "Auxiliary", "Build", "vcvars64.bat")
    if not os.path.isfile(script):
        return None
    said = subprocess.run('cmd /c ""%s" >nul && set"' % script, capture_output=True, text=True, shell=True, check=False)
    env = dict(line.split("=", 1) for line in said.stdout.splitlines() if "=" in line)
    return env or None


def toolchains():
    """every toolchain that the harness knows, with the ones of MSVC in the environment of vcvars64"""
    chains = [Toolchain("clang", "clang", "clang++", "gnu", True), Toolchain("gcc", "gcc", "g++", "gnu", not WINDOWS)]
    if sys.platform == "linux":
        # The first ABI of ELF names the descriptor of a function and not its code. A section for each function gives the
        # disassembly its name
        chains += [Toolchain("gcc-ppc64le", "powerpc64le-linux-gnu-gcc", "powerpc64le-linux-gnu-g++", "gnu", False,
                             runners=("qemu-ppc64le", "qemu-ppc64le-static")),
                   Toolchain("gcc-ppc64", "powerpc64-linux-gnu-gcc", "powerpc64-linux-gnu-g++", "gnu", False,
                             ("-ffunction-sections",), ("qemu-ppc64", "qemu-ppc64-static"))]
    if WINDOWS:
        chains += [Toolchain("clang-cl", "clang-cl", "clang-cl", "msvc", True), Toolchain("msvc", "cl", "cl", "msvc", True)]
        env = msvc_env()
        for chain in chains:
            chain.env = env if chain.style == "msvc" else None
    return chains


def entries(run_root):
    """the compile database of a scanner, each source by its path from the top of the tree"""
    out = os.path.join(run_root, "compile_commands.json")
    made = ran([sys.executable, "-I", os.path.join("utils", "maint", "engine", "clangd_database.py"), "--host",
                "--under", "src", "--under", "includes", "--out", out])
    if made.returncode != 0:
        raise SystemExit("verify: the compile database did not build\n" + made.stdout + made.stderr)
    with open(out, encoding="utf-8") as listed:
        rows = json.load(listed)
    found = {os.path.relpath(row["file"], ROOT).replace("\\", "/"): row["arguments"] for row in rows}
    return {path: words for path, words in found.items() if not path.endswith(OTHER_KITS)}


def modules_chosen(every, names, tags):
    """the paths of the modules that --module and --tag name, and every one where neither does"""
    chosen = set()
    for name in names or []:
        found = [path for path in every if path == name or os.path.splitext(os.path.basename(path))[0] == name]
        if not found:
            raise SystemExit("verify: no module %s" % name)
        chosen.update(found)
    for tag in tags or []:
        if tag not in TAGS:
            raise SystemExit("verify: no tag %s; the tags are %s" % (tag, ", ".join(sorted(TAGS))))
        chosen.update(path for path in every if path.startswith(tuple(folder + "/" for folder in TAGS[tag])))
    return sorted(chosen or every)


def disassembled(objdump, obj):
    """the instructions of each function, with each address and each symbol taken out"""
    functions = {}
    name = None
    for line in ran([objdump, "-d", "--no-show-raw-insn", "--no-leading-addr", obj]).stdout.splitlines():
        head = re.match(r"^\s*(?:[0-9a-f]+\s+)?<([^>]+)>:\s*$", line)
        if head:
            name = head.group(1)
            functions[name] = []
        elif name and line.startswith((" ", "\t")) and line.strip():
            functions[name].append(re.sub(r"\s+", " ", re.sub(r"\b0x[0-9a-f]+\b|<[^>]*>", "#", line.strip())))
    return functions


def ghidra_command():
    """the words that start analyzeHeadless, or None where this host does not have it"""
    if not WINDOWS:
        found = shutil.which("analyzeHeadless")
        return [found] if found else None
    found = ran(["wsl.exe", "-e", "find", GHIDRA_WSL + "/", "-maxdepth", "4", "-name", "analyzeHeadless"]).stdout.split()
    return ["wsl.exe", "-e", found[0]] if found else None


def ghidra_decompiled(command, obj, out):
    """every function of `obj` decompiled into `out`: whether it did, and the count of instructions of each function"""
    def there(path):
        path = os.path.abspath(path).replace("\\", "/")
        return "/mnt/%s%s" % (path[0].lower(), path[2:]) if WINDOWS else path
    os.makedirs(os.path.join(out, "project"), exist_ok=True)
    script = os.path.join(ROOT, GHIDRA_SCRIPT)
    ran([*command, there(os.path.join(out, "project")), "verify", "-import", there(obj), "-scriptPath",
         there(os.path.dirname(script)), "-postScript", os.path.basename(script), there(out), "-deleteProject"], limit=1800)
    table = os.path.join(out, "functions.tsv")
    if not os.path.isfile(table):
        return False, {}
    with open(table, encoding="utf-8") as rows:
        cells = [row.rstrip("\n").split("\t") for row in list(rows)[1:]]
    return True, {row[0]: int(row[3]) for row in cells if len(row) >= 4}


def object_read(command, compiled, obj):
    """ghidra_decompiled for `obj` after the compile that gives it, or no reading where it did not compile"""
    if compiled.result()[0] is None:
        return False, {}
    return ghidra_decompiled(command, obj, os.path.join(os.path.dirname(obj), "ghidra"))


class Suites:
    """the library of the suites and the words of a suite, which each behavior part takes"""

    def __init__(self):
        self.target, self.suffix, self.libraries = harness_unity.host_target()
        self.library = harness_cli.suite_library_built(self.target, dict(os.environ))
        self.unity = harness_unity.unity_folder(ROOT)
        self.folders = {}
        for folder in harness_unity.suite_dirs(ROOT, [], (harness_unity.SUITES_FOUND,)):
            with open(os.path.join(folder, os.path.basename(folder) + ".c"), encoding="utf-8") as suite:
                for path in re.findall(r'^#include "([^"]+\.c)"', suite.read(), re.M):
                    self.folders.setdefault("includes/" + path, folder)

    def words(self):
        """the words that compile a suite, as harness_unity.py gives them to clang"""
        words = ["-xc", "-std=c11", *harness_unity.compile_words(ROOT), "-I", os.path.join(self.unity, "src"),
                 "-DUNITY_INCLUDE_DOUBLE", "-DUNITY_NORETURN=_Noreturn", "-DMMGR_CALL_CHECKS=0",
                 "-DUNITY_OUTPUT_CHAR(a)=cli_unity_output_char(a)",
                 "-DUNITY_OUTPUT_CHAR_HEADER_DECLARATION=cli_unity_output_char(int)"]
        if self.target.endswith("-linux-gnu") or self.target.endswith("-linux-musl"):
            words += ["-DUNITY_EXCLUDE_SETJMP_H", "-DUNITY_EXCLUDE_MATH_H",
                      "-DUNITY_TEST_PROTECT()=(cli_unity_setjmp(cli_unity_jump_frame()) == 0)",
                      "-DUNITY_TEST_ABORT()=cli_unity_longjmp(cli_unity_jump_frame(), 1)"]
        return words

    def extra(self):
        """the words of a suite that no other source takes: on Linux, those of a program with no C library"""
        if WINDOWS or sys.platform == "darwin":
            return []
        jump = os.path.join(ROOT, harness_unity.support_folder(ROOT), "suite_jump.h")
        return ["-fno-math-errno", "-fno-stack-protector", "-include", jump]

    def linked(self, path, obj, folder, name):
        """the suite in `obj` linked by clang with its runner, Unity and the library: the program, or None and why"""
        program = os.path.join(folder, name + self.suffix)
        suite = self.folders[path]
        command = [os.environ.get("CC", "clang"), "--target=" + self.target, "-std=c11", "-w", *harness_unity.plain_words(ROOT),
                   *[word for word in self.words() if word != "-xc"], *self.extra(), obj,
                   os.path.join(suite, harness_unity.GENERATED_RUNNER), os.path.join(self.unity, "src", "unity.c"),
                   *(os.path.join(ROOT, path) for path in harness_unity.support_sources(ROOT)), self.library,
                   *self.libraries, "-o", program]
        built = ran(command)
        return (program, "") if built.returncode == 0 else (None, first_lines(built))

    def judged(self, program, folder):
        """the program run: whether each case passed, and its last count"""
        played = ran([program], harness_unity.suite_env(), folder, harness_unity.SUITE_LIMIT_S)
        count = harness_unity.RESULT.search(played.stdout)
        said = "%s tests, %s failures, %s ignored" % count.groups() if count else "no count, exit %d" % played.returncode
        return played.returncode == 0 and count is not None, said


def first_lines(tool, count=4):
    lines = [line for line in (tool.stdout + tool.stderr).splitlines() if re.search(r"error|undefined|fatal", line)]
    return "\n".join("      " + line[:220] for line in lines[:count])


def object_of(run_root, chain, path):
    """the object that module_compiled gives for the module at `path`"""
    return os.path.join(run_root, stem_of(path), chain.name, "module.obj" if chain.style == "msvc" else "module.o")


def stem_of(path):
    return re.sub(r"[^A-Za-z0-9_.]", "_", path)


def module_compiled(run_root, chain, path, words, objdump):
    """one source through one toolchain: its object and its listing. None and why where it does not compile"""
    folder = os.path.join(run_root, stem_of(path), chain.name)
    os.makedirs(folder, exist_ok=True)
    obj = object_of(run_root, chain, path)
    source = os.path.join(ROOT, path)
    extra = []
    if chain.name.startswith("gcc"):
        os.makedirs(os.path.join(folder, "gimple"), exist_ok=True)
        extra = ["-fdump-tree-optimized", "-dumpdir", os.path.join(folder, "gimple") + os.sep]
    built = chain.compile(words, source, obj, extra)
    if built.returncode != 0:
        return None, first_lines(built) or "      exit %d" % built.returncode
    listing = disassembled(objdump, obj)
    with open(os.path.join(folder, "module.dis"), "w", encoding="utf-8", newline="\n") as out:
        for function, lines in sorted(listing.items()):
            out.write("%s:\n%s\n\n" % (function, "\n".join("    " + line for line in lines)))
    return listing, ""


def lowered(chain, words, source, folder, name, extra=()):
    """`source` emitted as LLVM IR and lowered with no pass run again: the object, or None and why"""
    code = os.path.join(folder, name + ".bc")
    obj = os.path.join(folder, name + "_ir.o")
    # The bitcode keeps the lists of uses, since the code generator breaks ties by them. Clang 18 does not read each such
    # list back from the text of the IR. The IR is what the optimizer gave. A second run of the passes would make another
    # program than the direct compile
    emitted = chain.compile(words, source, code, [*extra, "-emit-llvm", "-Xclang", "-emit-llvm-uselists"])
    if emitted.returncode != 0:
        return None, first_lines(emitted)
    made = ran([chain.c, "-c", "-O2", "-g", "-w", "-Xclang", "-disable-llvm-passes", code, "-o", obj])
    # the text of the same IR, for a reader
    ran([chain.c, "-S", "-emit-llvm", "-w", "-Xclang", "-disable-llvm-passes", code, "-o", os.path.join(folder, name + ".ll")])
    return (obj, "") if made.returncode == 0 else (None, first_lines(made))


def behavior(run_root, chains, suites, path):
    """the suite of the module at `path`, run on the module that each toolchain compiles and on the lowering of clang.
    It gives the lines that tell it, and the failures"""
    lines = []
    failures = []
    suite = suites.folders[path]
    source = harness_unity.generate_runner(ROOT, suite, suites.unity)
    for chain in chains:
        if not chain.links:
            continue
        folder = os.path.join(run_root, stem_of(path), chain.name)
        os.makedirs(folder, exist_ok=True)
        builds = [("behavior", *direct(chain, suites, source, folder))]
        if chain.name == "clang":
            builds.append(("ir run", *lowered(chain, suites.words(), source, folder, "suite", suites.extra())))
        for part, obj, why in builds:
            program = None
            if obj is not None:
                program, why = suites.linked(path, obj, folder, "suite_" + part.replace(" ", "_"))
            passed, said = suites.judged(program, folder) if program else (False, "it does not build\n" + why)
            lines.append("  %-9s %-9s %s  %s" % (chain.name, part, "ok" if passed else "FAILED", said))
            if not passed:
                failures.append("%s %s: %s, %s" % (path, chain.name, part, said.split("\n")[0]))
    return lines, failures


def direct(chain, suites, source, folder):
    """the suite, with the module in it, compiled by `chain`: the object, or None and why"""
    obj = os.path.join(folder, "suite.o")
    extra = suites.extra()
    if chain.name == "msvc":
        # The header of the support of the suites names the attributes of gcc, for calls that no program of Windows makes.
        # The compiler cl has no such word, and its command line takes no define with a parameter
        header = os.path.join(folder, "suite_words.h")
        with open(header, "w", encoding="utf-8", newline="\n") as out:
            out.write("#define __attribute__(words_)\n")
        extra = [*extra, "/FI" + header]
    built = chain.compile(suites.words(), source, obj, extra)
    return (obj, "") if built.returncode == 0 else (None, first_lines(built))


def verify(names, tags, use_ghidra, jobs):
    began = time.monotonic()
    objdump = toolchain_where.where("llvm", "llvm-objdump", quiet=True) or shutil.which("llvm-objdump")
    if objdump is None:
        print("verify: llvm-objdump is not found, and each part reads its listings")
        return 1
    chains = [chain for chain in toolchains() if chain.present()]
    absent = [chain.name for chain in toolchains() if not chain.present()]
    run_root = os.path.join(ROOT, "build", "verify-" + time.strftime("%Y%m%d-%H%M%S"))
    os.makedirs(run_root, exist_ok=True)
    every = entries(run_root)
    modules = modules_chosen(every, names, tags)
    ghidra = ghidra_command() if use_ghidra else None
    print("verify: %d modules, toolchains %s%s%s" % (len(modules), ", ".join(chain.name for chain in chains),
                                                    (", absent " + ", ".join(absent)) if absent else "",
                                                    ", no Ghidra on this host" if use_ghidra and ghidra is None else ""))
    failures = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool, \
            concurrent.futures.ThreadPoolExecutor(max_workers=GHIDRA_JOBS) as readers:
        built = {(path, chain.name): pool.submit(module_compiled, run_root, chain, path, every[path], objdump)
                 for path in modules for chain in chains}
        clang = next((chain for chain in chains if chain.name == "clang"), None)
        from_ir = {path: pool.submit(lowered, clang, every[path], os.path.join(ROOT, path),
                                     os.path.join(run_root, stem_of(path)), "module") for path in modules if clang}
        read = {(path, chain.name): readers.submit(object_read, ghidra, built[(path, chain.name)],
                                                   object_of(run_root, chain, path))
                for path in modules for chain in chains if ghidra}
        suites = Suites() if any(path.endswith(".c") for path in modules) else None
        if suites is not None and suites.library is None:
            print("verify: the library of the suites did not build, and no behavior runs")
            failures.append("the library of the suites did not build")
            suites = None
        played = {path: pool.submit(behavior, run_root, chains, suites, path) for path in modules
                  if suites is not None and path in suites.folders}
        for path in modules:
            print("== %s" % path)
            counts = {}
            for chain in chains:
                listing, why = built[(path, chain.name)].result()
                if listing is None:
                    print("  %-9s compile   FAILED\n%s" % (chain.name, why))
                    failures.append("%s %s: it does not compile" % (path, chain.name))
                    continue
                for function, lines in listing.items():
                    counts.setdefault(function, {})[chain.name] = len(lines)
                if ghidra:
                    done, summary = read[(path, chain.name)].result()
                    if not done:
                        failures.append("%s %s: Ghidra did not decompile it" % (path, chain.name))
                    for function, count in summary.items():
                        counts.setdefault(function, {})[chain.name + ":ghidra"] = count
            if clang is not None and built[(path, "clang")].result()[0] is not None:
                obj, why = from_ir[path].result()
                if obj is None:
                    print("  clang     ir        FAILED, the IR does not lower\n%s" % why)
                    failures.append("%s: the IR does not lower" % path)
                listing = built[(path, "clang")].result()[0]
                other = disassembled(objdump, obj) if obj else listing
                apart = sorted(name for name in set(listing) | set(other) if listing.get(name) != other.get(name))
                if obj is not None:
                    print("  clang     ir        %s" % ("ok, each function lowers from the IR as the direct compile does" if not apart
                                                    else "APART in %d functions: %s" % (len(apart), ", ".join(apart[:6]))))
                if apart:
                    failures.append("%s: the IR lowers apart from the direct compile in %s" % (path, ", ".join(apart[:6])))
            if path in played:
                lines, failed = played[path].result()
                print("\n".join(lines))
                failures += failed
            columns = sorted({column for row in counts.values() for column in row})
            with open(os.path.join(run_root, stem_of(path), "functions.tsv"), "w", encoding="utf-8", newline="\n") as table:
                table.write("function\t%s\n" % "\t".join(columns))
                for function in sorted(counts):
                    table.write("%s\t%s\n" % (function, "\t".join(str(counts[function].get(one, "")) for one in columns)))
            apart = [row for row in counts.values() if len({row.get(chain.name) for chain in chains}) > 1]
            print("  functions %d, with counts of instructions apart across the toolchains in %d" % (len(counts), len(apart)),
                  flush=True)
    print("verify: %d modules in %d s, the run in %s" % (len(modules), time.monotonic() - began, os.path.relpath(run_root, ROOT)))
    if failures:
        print("%d failures:" % len(failures))
        for failure in failures:
            print("  " + failure)
    return 1 if failures else 0


def cmd_verify(a):
    return verify(a.module, a.tag, not a.no_ghidra, a.jobs)


def register(sub):
    """The verify command added to harness.py's subparsers"""
    p = sub.add_parser("verify", help="each module built by every toolchain here: behavior, IR, lowering, disassembly")
    p.add_argument("--module", action="append", help="a module to verify, its path or its name, any number of times")
    p.add_argument("--tag", action="append", help="a tag of modules to verify: %s" % ", ".join(sorted(TAGS)))
    p.add_argument("--no-ghidra", action="store_true", help="leave out Ghidra's decompile")
    p.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) // 2), help="the compiles that run at once")
    p.set_defaults(fn=cmd_verify)
