# Tests for jni-c-toxcore.c without Java, with Fil-C

These tests call the JNI functions of `jni-c-toxcore.c` the way the Java
app does, but there is no Java: a small fake JVM written in C
(`fake_jvm.c`) plays the Java side. So the glue code, toxcore, ToxAV and
all codec libraries can be compiled with [Fil-C](https://fil-c.org), a
memory safe C compiler. Any read or write outside of a buffer, or after a
free, in any of them stops the test with a "filc panic" and a stack trace.
(A library compiled with Fil-C can not be loaded into a real JVM.)

This is different from `../unit_test/`: there single functions are tested
with a mocked tox. Here the whole unchanged `jni-c-toxcore.c` runs with a
real toxcore, and a second tox instance in the test is the other end.

## What the fake JVM does

- gives the glue code a `JavaVM` and a `JNIEnv` with the 32 JNI functions
  that it uses (`fake_jni/jni.h` stands in for the `jni.h` of a JDK)
- Java objects (String, byte[], long[], direct ByteBuffer ...) are small C
  structs. Every buffer has exactly its size, and what
  `GetByteArrayElements()` or `GetStringUTFChars()` hand out is a copy that
  is freed on release, so Fil-C sees every access outside of it.
- every call into Java (the callbacks) is recorded with its arguments, and
  a test can run C code there, like the app runs Java code in a callback
- it checks the JNI rules like a strict JVM: null where it is not allowed,
  wrong type of object, release without get, text for `NewStringUTF()` that
  is not UTF-8, use of a deleted reference, calls from a thread that is not
  attached, arrays that were never released. A test fails on any of those.

A watchdog stops a test that hangs for 4 minutes and, with Fil-C, prints
where every thread is.

## Run

    # with docker (image from the c-toxcore fork: .localrun/run_docker_filc.sh build)
    ./run_docker_filc.sh /path/to/c-toxcore

    # without docker, Fil-C in /opt/filc, its libraries in /opt/filc_deps,
    # toxcore compiled with Fil-C in $TOX_PREFIX
    TOX_PREFIX=/path/to/_install ./run_tests.sh

    # coverage of jni-c-toxcore.c, with gcc instead of Fil-C
    TOX_PREFIX=/path/to/gcc/_install ./run_coverage.sh

`run_tests.sh` works with any compiler (`CC=gcc CFLAGS_EXTRA=-fsanitize=address`).

## Files

- `fake_jni/jni.h`, `fake_jvm.h`, `fake_jvm.c`: the fake JVM
- `gen_glue_functions.sh`: makes the prototypes of the JNI functions
- `test_main.c`: the tests
- `frame_444.h`: one H.264 frame in the 4:4:4 format, for the NGC video test
