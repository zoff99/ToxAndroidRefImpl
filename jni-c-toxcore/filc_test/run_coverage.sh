#! /bin/bash
# Runs the same tests with gcc (no Fil-C) and shows how much of
# jni-c-toxcore.c they run through.
#
# needs: gcc, gcovr, and toxcore (zoff99 fork, with ToxAV) plus its
# libraries built for gcc.
#
#   TOX_PREFIX  where that toxcore is installed
#   DEPS_PREFIX where libsodium, opus, vpx, x264 and ffmpeg are installed
#               (not needed if pkg-config finds them by itself)
#
# usage: run_coverage.sh

_HOME_="$(cd "$(dirname "$0")" && pwd)"
export CC="${CC:-gcc}"
export BUILD_DIR="${BUILD_DIR:-$_HOME_/_build_coverage}"
export DEPS_PREFIX="${DEPS_PREFIX:-/usr}"
export CFLAGS_EXTRA="--coverage -fprofile-update=atomic"

rm -Rf "$BUILD_DIR"
"$_HOME_"/run_tests.sh "$@"
rc=$?

cd "$BUILD_DIR" || exit 2
echo ""
echo "coverage of jni-c-toxcore.c:"
# "all": gcovr 7.0 can not read some gcov lines of a file with more than
# 9999 lines. Those lines are not needed for the result.
gcovr -r "$_HOME_"/.. --filter '.*/jni-c-toxcore\.c$' --exclude '.*/filc_test/.*' \
    --gcov-ignore-parse-errors=all -s --txt /dev/null . 2>&1 | grep -E '^(lines|functions|branches):'

exit $rc
