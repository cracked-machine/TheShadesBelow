#!/usr/bin/env python3
"""Safe C++ analysis-only check (https://safe-c-project.github.io/).

Runs `safec++ -fsyntax-only` over project translation units, reusing the flags
CMake recorded in the mingw build's compile_commands.json. Nothing is compiled,
linked or written into the build tree except logs under <builddir>/safe-check/
(replaced on each run), so the normal mingw toolchain is untouched.

Notes on the flag rewrite:
  * Checks run against the host (Linux) target with safec++'s own hardened
    libc++, the configuration Safe C++ supports. A mingw-target check either
    crashes safec++ (with libc++) or fails every TU with "a standard library
    other than libc++ is not allowed" (with mingw libstdc++). As a result, code
    behind `#ifdef _WIN32` is not checked.
  * mingw/GCC-only flags are dropped (-Werror, -Wa,*, -Wno-clobbered, mingw
    include dirs, _GLIBCXX_* macros).
  * CMake's cmake_pch.hxx has a GCC .gch beside it and a
    `#pragma GCC system_header` that Safe C++ rejects, so a copy without the
    pragma is put on an -isystem path instead (system headers are exempt).
  * spdlog logging is compiled out (-DSPDLOG_ACTIVE_LEVEL=6, SPDLOG_LEVEL_OFF):
    its calls are not on the Safe C++ library list, so log macros and their
    arguments are not checked. Files that #define SPDLOG_ACTIVE_LEVEL
    themselves (main.cpp, AssertHandler.cpp) keep their own level.
  * The build adds src/ with -isystem, so project headers are exempt too unless
    --check-headers is given (it turns that one path into -I).

Usage:
  scripts/safe_check.py                 # files matching scripts/safe-check.txt
  scripts/safe_check.py src/Foo.cpp ... # just these files
  scripts/safe_check.py --list          # show the selection, run nothing
"""

import argparse
import concurrent.futures
import fnmatch
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
DEFAULT_BUILD_DIR = REPO / "build-x86_64-w64-mingw32-Debug"
ALLOWLIST = REPO / "scripts" / "safe-check.txt"

DROP_FLAGS = {"-c", "-Werror", "-Wno-clobbered", "-Winvalid-pch", "-mwindows", "-municode"}
DROP_PREFIXES = ("-Wa,", "-D_GLIBCXX_", "-Wl,", "-DSPDLOG_ACTIVE_LEVEL")
# spdlog's logging macros become (void)0 at this level, so their calls (not on the
# Safe C++ library list) are not checked.
SPDLOG_OFF = "-DSPDLOG_ACTIVE_LEVEL=6"  # SPDLOG_LEVEL_OFF
MINGW_PREFIX = "/usr/x86_64-w64-mingw32"
ERROR_RE = re.compile(r": error: ")


def load_patterns() -> list[str]:
    patterns = []
    for line in ALLOWLIST.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            patterns.append(line)
    return patterns


def matches(rel: str, patterns: list[str]) -> bool:
    # fnmatch's '*' already crosses '/', so 'src/*.cpp' matches every .cpp under src/.
    return any(fnmatch.fnmatch(rel, p) or rel == p for p in patterns)


def rewrite(args: list[str], pch_dir: Path, check_headers: bool) -> list[str]:
    out = []
    it = iter(args[1:])  # drop the compiler itself
    for tok in it:
        if tok == "-o":
            next(it, None)
            continue
        if tok in DROP_FLAGS or tok.startswith(DROP_PREFIXES):
            continue
        if tok in ("-isystem", "-I"):
            path = next(it, "")
            if path.startswith(MINGW_PREFIX):
                continue
            if check_headers and tok == "-isystem" and Path(path).resolve() == REPO / "src":
                tok = "-I"  # project headers are exempt from Safe C++ while on a system path
            out += [tok, path]
            continue
        if tok.startswith(("-I" + MINGW_PREFIX, "-isystem" + MINGW_PREFIX)):
            continue
        if tok == "-include":
            header = next(it, "")
            if header.endswith("cmake_pch.hxx"):
                out += ["-isystem", str(pch_dir), "-include", "cmake_pch.hxx"]
            else:
                out += [tok, header]
            continue
        out.append(tok)
    return ["safec++", "-fsyntax-only"] + out + [SPDLOG_OFF]


def prepare_pch(entries: list[dict], out_dir: Path) -> Path:
    """Copy cmake_pch.hxx (minus its system_header pragma) into out_dir/pch."""
    pch_dir = out_dir / "pch"
    pch_dir.mkdir(parents=True, exist_ok=True)
    for e in entries:
        args = shlex.split(e["command"]) if "command" in e else e["arguments"]
        for i, tok in enumerate(args[:-1]):
            if tok == "-include" and args[i + 1].endswith("cmake_pch.hxx"):
                src = Path(args[i + 1])
                text = "".join(l for l in src.read_text().splitlines(True) if "system_header" not in l)
                (pch_dir / "cmake_pch.hxx").write_text(text)
                return pch_dir
    return pch_dir


def check(entry: dict, pch_dir: Path, out_dir: Path, check_headers: bool) -> tuple[str, int, int]:
    rel = os.path.relpath(entry["file"], REPO)
    args = shlex.split(entry["command"]) if "command" in entry else entry["arguments"]
    cmd = rewrite(args, pch_dir, check_headers)
    proc = subprocess.run(cmd, cwd=entry["directory"], capture_output=True, text=True)
    log = out_dir / (rel + ".log")
    log.parent.mkdir(parents=True, exist_ok=True)
    log.write_text(shlex.join(cmd) + "\n\n" + proc.stderr + proc.stdout)
    return rel, proc.returncode, len(ERROR_RE.findall(proc.stderr))


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("files", nargs="*", help="source files to check (default: scripts/safe-check.txt)")
    ap.add_argument("-p", "--build-dir", type=Path, default=DEFAULT_BUILD_DIR,
                    help="build dir containing compile_commands.json")
    ap.add_argument("-j", "--jobs", type=int, default=os.cpu_count())
    ap.add_argument("--check-headers", action="store_true",
                    help="also check project headers (src/ is -isystem in the real build, which Safe C++ exempts)")
    ap.add_argument("--list", action="store_true", help="print the selected files and exit")
    opts = ap.parse_args()

    if not opts.list and shutil.which("safec++") is None:
        print("safec++ not found on PATH (see .devcontainer/debian-trixie/Dockerfile)", file=sys.stderr)
        return 2

    db = opts.build_dir / "compile_commands.json"
    if not db.is_file():
        print(f"{db} not found; configure the build first", file=sys.stderr)
        return 2
    entries = [e for e in json.loads(db.read_text())
               if Path(e["file"]).resolve().is_relative_to(REPO / "src")]

    if opts.files:
        wanted = {str(Path(f).resolve()) for f in opts.files}
        selected = [e for e in entries if str(Path(e["file"]).resolve()) in wanted]
        missing = wanted - {str(Path(e["file"]).resolve()) for e in selected}
        for m in sorted(missing):
            print(f"warning: {os.path.relpath(m, REPO)} is not in {db}", file=sys.stderr)
    else:
        patterns = load_patterns()
        selected = [e for e in entries if matches(os.path.relpath(e["file"], REPO), patterns)]
    selected.sort(key=lambda e: e["file"])

    if opts.list:
        for e in selected:
            print(os.path.relpath(e["file"], REPO))
        return 0
    if not selected:
        print("no files selected", file=sys.stderr)
        return 2

    out_dir = opts.build_dir / "safe-check"
    shutil.rmtree(out_dir / "src", ignore_errors=True)  # drop logs from previous runs
    pch_dir = prepare_pch(entries, out_dir)

    failed = []
    total_errors = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=opts.jobs) as pool:
        futures = [pool.submit(check, e, pch_dir, out_dir, opts.check_headers) for e in selected]
        for n, fut in enumerate(concurrent.futures.as_completed(futures), 1):
            rel, rc, errors = fut.result()
            total_errors += errors
            status = "ok" if rc == 0 else f"{errors} error(s)"
            print(f"[{n}/{len(selected)}] {rel}: {status}", flush=True)
            if rc != 0:
                failed.append((rel, errors))

    print(f"\n{len(selected)} file(s) checked, {len(failed)} with errors, {total_errors} error(s) total")
    if failed:
        print(f"logs: {os.path.relpath(out_dir, REPO)}/<file>.log")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
