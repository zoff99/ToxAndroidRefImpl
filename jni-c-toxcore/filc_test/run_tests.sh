#! /bin/bash
# Builds jni-c-toxcore.c, the fake JVM and the tests with one compiler and
# runs the tests.
#
#   CC          the compiler (default: the Fil-C clang in /opt/filc)
#   TOX_PREFIX  where toxcore (zoff99 fork, with ToxAV) is installed,
#               built with the same compiler
#   DEPS_PREFIX where libsodium, opus, vpx, x264 and ffmpeg are installed
#   BUILD_DIR   where to build (default: ./_build)
#   CFLAGS_EXTRA  more compiler flags (for example --coverage)
#
# usage: run_tests.sh [-v]

_HOME_="$(cd "$(dirname "$0")" && pwd)"
CC="${CC:-/opt/filc/build/bin/clang}"
TOX_PREFIX="${TOX_PREFIX:-/workspace/_install}"
DEPS_PREFIX="${DEPS_PREFIX:-/opt/filc_deps}"
BUILD_DIR="${BUILD_DIR:-$_HOME_/_build}"
TEST_TIMEOUT="${TEST_TIMEOUT:-900}"
export PKG_CONFIG_PATH="$TOX_PREFIX/lib/pkgconfig:$DEPS_PREFIX/lib/pkgconfig:$PKG_CONFIG_PATH"
pkgs="toxcore libavcodec libavutil x264 opus vpx libsodium"

mkdir -p "$BUILD_DIR" || exit 2
cd "$BUILD_DIR" || exit 2

"$_HOME_"/gen_glue_functions.sh "$_HOME_"/../jni-c-toxcore.c > glue_functions.h || exit 2
inc="-I$_HOME_/fake_jni -I$_HOME_ -I. $(pkg-config --cflags $pkgs)"

# the glue code is compiled as it is, as for the desktop app (JAVA_LINUX)
$CC -g -O1 $CFLAGS_EXTRA -Wno-everything -DJAVA_LINUX $inc -c "$_HOME_"/../jni-c-toxcore.c -o glue.o || exit 2
$CC -g -O1 $CFLAGS_EXTRA -Wall $inc -c "$_HOME_"/fake_jvm.c -o fake_jvm.o || exit 2
$CC -g -O1 $CFLAGS_EXTRA -Wall -Wno-unused-parameter $inc -c "$_HOME_"/test_main.c -o test_main.o || exit 2
$CC -g $CFLAGS_EXTRA glue.o fake_jvm.o test_main.o -o jni_test \
    $(pkg-config --libs $pkgs) -lpthread -lm || exit 2

timeout -k 10 "$TEST_TIMEOUT" ./jni_test "$@"
rc=$?

case $rc in
    0)   echo "RESULT: OK" ;;
    1)   echo "RESULT: checks failed" ;;
    3)   echo "RESULT: a test did hang (see WATCHDOG above)" ;;
    124) echo "RESULT: timeout" ;;
    133) echo "RESULT: stopped by Fil-C (memory safety error, see above)" ;;
    *)   echo "RESULT: stopped with exit code $rc" ;;
esac

exit $rc
