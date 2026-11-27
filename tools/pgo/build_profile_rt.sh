#!/usr/bin/env bash
# Builds the i386 clang profile runtime (clang_rt.profile.lib) for SK8_PGO=GEN (cmake/sk8_optimize.cmake).
# LLVM's Windows installer ships it for x86_64 only, and the runtime must match the compiler (raw profile
# format: LLVM 23 writes version 11, VS 2022's clang 19 runtime version 10), so it is built from the
# compiler-rt sources of the installed clang's own commit (`clang --version` names it).
#
#   tools/pgo/build_profile_rt.sh [out dir]      (default: pgo/clang_rt_profile_i386 in the tree)
#
# Needs git (sparse fetch of compiler-rt/lib/profile, ~1 MB) and the LLVM install in "C:/Program Files/LLVM".
set -euo pipefail
LLVM="${LLVM:-C:/Program Files/LLVM}"
HERE="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${1:-$HERE/../../pgo/clang_rt_profile_i386}"
COMMIT="$("$LLVM/bin/clang.exe" --version | sed -n 's/.*llvm-project \([0-9a-f]\{40\}\)).*/\1/p')"
[ -n "$COMMIT" ] || { echo "cannot read the clang commit from clang --version" >&2; exit 1; }
SRC="$OUT/src"
mkdir -p "$OUT/obj"
if [ ! -d "$SRC/compiler-rt/lib/profile" ]; then
  rm -rf "$SRC"; mkdir -p "$SRC"; cd "$SRC"
  git init -q
  git remote add origin https://github.com/llvm/llvm-project.git
  git sparse-checkout set --no-cone compiler-rt/lib/profile compiler-rt/include/profile
  git fetch -q --depth 1 --filter=blob:none origin "$COMMIT"
  git checkout -q FETCH_HEAD
fi
cd "$SRC/compiler-rt/lib/profile"
# The Windows subset of compiler-rt/lib/profile/CMakeLists.txt (no uname / flock / fcntl on Windows).
for f in InstrProfiling.c InstrProfilingInternal.c InstrProfilingBuffer.c InstrProfilingMerge.c InstrProfilingMergeFile.c \
         InstrProfilingNameVar.c InstrProfilingVersionVar.c InstrProfilingWriter.c InstrProfilingPlatformWindows.c \
         GCDAProfiling.c InstrProfilingFile.c InstrProfilingRuntime.cpp InstrProfilingUtil.c InstrProfilingValue.c WindowsMMap.c; do
  "$LLVM/bin/clang.exe" --target=i686-pc-windows-msvc -O2 -c -I.. -I../../include -DCOMPILER_RT_HAS_ATOMICS=1 \
    -D_CRT_SECURE_NO_WARNINGS -fms-extensions -w "$f" -o "$OUT/obj/${f%.*}.obj"
done
"$LLVM/bin/llvm-lib.exe" "-out:$OUT/clang_rt.profile.lib" "$OUT"/obj/*.obj
echo "built $OUT/clang_rt.profile.lib (compiler-rt $COMMIT)"
