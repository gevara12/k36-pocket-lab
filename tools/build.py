"""Build and exercise the native ARM64 games. Run from Linux, or use Dockerfile."""
import argparse
import concurrent.futures
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
GAMES = [tuple(line.split("\t")) for line in (ROOT / "catalog.tsv").read_text().splitlines() if line]
assert len(GAMES) == len(set(g[0] for g in GAMES)) == len(set(g[3] for g in GAMES)) == 25


def run(*args, cwd=ROOT, env=None, log=None):
    subprocess.run(args, cwd=cwd, env=env, check=True, stdout=log, stderr=subprocess.STDOUT)


def prepare(out, games, reuse):
    # Text and supported glyphs depend on both the source and the translation file.
    # Refresh them even on a quick rebuild so new labels cannot use a stale table.
    run(sys.executable, "-B", "tools/prepare.py", out)
    for family in sorted(set(row[1] for row in games)):
        src = ROOT / ("pocket-" + family)
        if family == "six":
            for script in ("warehouse", "mirror"):
                run(sys.executable, "-B", "tests/" + script + ".py", cwd=src)
            run(sys.executable, "-B", "tests/inputs.py", out / "inputs.hpp", cwd=src)
        if reuse:
            continue
        run("g++", "-std=c++17", "-O2", "tools/bake.cpp", "-o", out / ("bake-" + family), cwd=src)
        run("gcc", "-O2", "-mcpu=cortex-a35", "-c", "image.c", "-o", out / ("image-" + family + ".o"), cwd=src)


def build(row, out, opts):
    game, family, code, name = row
    src = ROOT / ("pocket-" + family)
    work = out / game
    work.mkdir(exist_ok=True)
    build_log = work / "build.log"
    env = dict(os.environ, SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="dummy")
    failures = []
    try:
        with build_log.open("w") as log:
            art = out / (game + "-k36.art")
            if not opts.reuse:
                target = [art] if family == "puzzles" else [out, code]
                run(out / ("bake-" + family), game, "k36", *target, cwd=src, log=log)
            pack = work / "data.pack"
            with pack.open("wb") as dest:
                for path in (art, out / "fonts.bin"):
                    with path.open("rb") as source:
                        shutil.copyfileobj(source, dest)
            run("gcc", "-c", '-DPOCKET_ASSET="' + str(pack) + '"', "packed.S", "-o", work / "data.o", cwd=src, log=log)
            pack.unlink()
            define = code if family == "puzzles" else "GAME_ID=" + code
            flags = ["-std=c++17", "-mcpu=cortex-a35", "-Wall", "-Wextra", "-Wpedantic", "-Werror",
                     "-fno-math-errno", "-I.", "-I" + str(out), "-D" + define]
            flags += subprocess.check_output(["pkg-config", "--cflags", "sdl2"], text=True).split()
            libs = ["main.cpp", out / ("image-" + family + ".o"), work / "data.o"]
            libs += subprocess.check_output(["pkg-config", "--libs", "sdl2"], text=True).split() + ["-lm", "-lpthread"]
            if not opts.qa_only:
                run("g++", "-O2", "-DNDEBUG", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                    *flags, *libs, "-o", work / game, cwd=src, log=log)
                run("strip", work / game, log=log)
                run(work / game, "--smoke", cwd=work, env=env, log=log)
            if not opts.skip_qa:
                if (src / "tests/rules.cpp").exists():
                    run("g++", "-O2", *flags, "tests/rules.cpp", "-o", work / "check", cwd=src, log=log)
                    with tempfile.TemporaryDirectory(dir=work) as tmp:
                        run(work / "check", Path(tmp) / "saves", cwd=work, env=env, log=log)
                run("g++", "-O0" if opts.quick else "-O1", "-DPOCKET_QA", *flags, *libs,
                    "-o", work / "qa", cwd=src, log=log)
                for locale in opts.languages.split(","):
                    parent = opts.screens / locale
                    parent.mkdir(exist_ok=True, parents=True)
                    shots = Path(tempfile.mkdtemp(dir=parent, prefix=game + "-"))
                    check_log = work / (locale + ".log")
                    with check_log.open("w") as report:
                        try:
                            run(work / "qa", "--test", shots, cwd=shots,
                                env=dict(env, POCKET_TEST_LANGUAGE=locale), log=report)
                        except subprocess.CalledProcessError:
                            failures.append(check_log)
                    if "Check locale:" in check_log.read_text(errors="replace") and check_log not in failures:
                        failures.append(check_log)
    except subprocess.CalledProcessError:
        failures.append(build_log)
    print(" ".join(["FAIL" if failures else "PASS", name, *map(str, failures)]), flush=True)
    for path in failures:
        print(path.read_text(errors="replace")[:520], flush=True)
    return not failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--jobs", type=int, default=3)
    parser.add_argument("--languages", default="en,ru,zh")
    parser.add_argument("--screens", type=Path)
    parser.add_argument("--only", nargs="+", choices=[row[0] for row in GAMES])
    parser.add_argument("--reuse", action="store_true", help="Reuse baked artwork and native image helpers")
    parser.add_argument("--quick", action="store_true", help="Skip compiler optimization in UI tests")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--qa-only", action="store_true")
    mode.add_argument("--skip-qa", action="store_true")
    opts = parser.parse_args()
    out = opts.out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    opts.screens = (opts.screens or out / "screens").resolve()
    games = [row for row in GAMES if not opts.only or row[0] in opts.only]
    prepare(out, games, opts.reuse)
    with concurrent.futures.ThreadPoolExecutor(opts.jobs) as pool:
        results = list(pool.map(lambda row: build(row, out, opts), games))
    if not all(results):
        raise SystemExit(1)
    print(len(games), "games built and checked.")


if __name__ == "__main__":
    main()
