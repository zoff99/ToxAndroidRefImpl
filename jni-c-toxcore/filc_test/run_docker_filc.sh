#! /bin/bash
# Runs the tests in a docker container with the Fil-C compiler.
#
# The docker image is the one from the zoff99 c-toxcore fork: build it once
# there with ".localrun/run_docker_filc.sh build" (it has Fil-C and all
# libraries compiled with Fil-C). Here toxcore and ToxAV are compiled with
# Fil-C from a c-toxcore checkout, then run_tests.sh is started.
#
# usage: run_docker_filc.sh /path/to/c-toxcore [-v]

_HOME_="$(cd "$(dirname "$0")" && pwd)"
ctoxcore_="$1"
shift

if [ ! -e "$ctoxcore_/toxcore/tox.h" ]; then
    echo "usage: $0 /path/to/c-toxcore [-v]"
    exit 2
fi

ctoxcore_="$(cd "$ctoxcore_" && pwd)"

tty_flags_="-i"
if [ -t 0 ]; then
    tty_flags_="-ti"
fi

docker run $tty_flags_ --rm \
    -v "$ctoxcore_":/c-toxcore:ro \
    -v "$_HOME_/..":/jni-c-toxcore \
    -e TEST_ARGS="$*" \
    ctoxcore_001_filc_ub22 \
    /bin/bash -c '
set -e
export CC=/opt/filc/build/bin/clang
export CXX=/opt/filc/build/bin/clang++
export PKG_CONFIG_PATH=/opt/filc_deps/lib/pkgconfig
mkdir -p /workspace/tox_src /workspace/tox_build
cp -a /c-toxcore/. /workspace/tox_src/
echo "compile toxcore with Fil-C ..."
cmake -B/workspace/tox_build -H/workspace/tox_src -GNinja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_INSTALL_PREFIX:PATH=/workspace/_install \
    -DCMAKE_C_FLAGS="-g -O2 -DTOX_CAPABILITIES_ACTIVE -Wno-everything" \
    -DENABLE_SHARED=OFF -DENABLE_STATIC=ON -DMUST_BUILD_TOXAV=ON \
    -DAUTOTEST=OFF -DUNITTEST=OFF -DBOOTSTRAP_DAEMON=OFF -DDHT_BOOTSTRAP=OFF \
    -DBUILD_MISC_TESTS=OFF -DBUILD_FUN_UTILS=OFF > /workspace/cmake.log 2>&1 || { cat /workspace/cmake.log ; exit 2 ; }
ninja -C /workspace/tox_build install > /workspace/build.log 2>&1 || { tail -50 /workspace/build.log ; exit 2 ; }
set +e
export TOX_PREFIX=/workspace/_install
export DEPS_PREFIX=/opt/filc_deps
export BUILD_DIR=/workspace/jni_test_build
/jni-c-toxcore/filc_test/run_tests.sh $TEST_ARGS
'
