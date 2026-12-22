#!/bin/bash
# stage4_worktree.sh <worktree> <branch>: prepare an existing, clean worktree for
# parallel stage 4 batches (docs/tools/stage4_batches.md, "Parallel batches"):
# a new branch from main, its own copies of the build/ helper scripts, the three
# builds and the code_diff reference. Deletes nothing. S3RE_MP: compiler
# processes per build (default 4), so that several worktrees can build at once.
set -u
MAIN="$(cd "$(dirname "$0")/.." && pwd)"
W="$(cd "$1" && pwd)" || exit 1
[ -f "$W/Settlers3Ultimate/S3.EXE" ] || { echo "$W: no Settlers3Ultimate junction"; exit 1; }
[ -z "$(git -C "$W" status --porcelain)" ] || { echo "$W is not clean"; exit 1; }
git -C "$W" merge-base --is-ancestor HEAD main || { echo "$W has commits that are not in main"; exit 1; }
git -C "$W" checkout -q -b "$2" main || exit 1
mkdir -p "$W/build"
cp "$MAIN"/build/*.py "$MAIN/build/r.sh" "$MAIN/build/steps.sh" "$MAIN/build/ctp.sh" "$W/build/"
for f in s3.asm emutest_times.json idiomatic-cache.json; do cp "$MAIN/build/$f" "$W/build/"; done
cat > "$W/build/b.sh" <<'B'
#!/bin/bash
# usage: b.sh <preset> (this checkout; S3RE_MP caps the compiler processes)
CM="/c/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
cd "$(dirname "$0")/.."
S=$SECONDS
"$CM" --build --preset $1 -- -p:CL_MPCount=${S3RE_MP:-4} > build/log-$1.txt 2>&1; rc=$?
grep -E "(error C|error LNK|fatal|error MSB)" build/log-$1.txt | sort -u | head -${2:-40}
echo "rc=$rc in $((SECONDS-S))s"; exit $rc
B
cat > "$W/build/emuwt.sh" <<'B'
#!/bin/bash
# emuwt.sh [run.py args]: build this worktree's Release DLL, run the changed specs on it
cd "$(dirname "$0")/.."
bash build/b.sh release > build/log-emuwt.txt 2>&1 || { echo "BUILD FAILED"; head -20 build/log-emuwt.txt | cut -c1-240; exit 1; }
python tools/emutest/run.py --changed "$@"
B
CM="/c/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
cd "$W" || exit 1
for p in x86 x86-direct; do "$CM" --preset $p > build/log-configure-$p.txt 2>&1 || { echo "$W: configure $p failed"; exit 1; }; done
for p in direct-release debug release; do echo "$(basename "$W") $p: $(bash build/b.sh $p 5 | tail -5 | tr '\n' ' ')"; done
python tools/code_diff.py save | tail -1
