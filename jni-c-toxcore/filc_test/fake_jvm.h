/* A fake JVM in C, to test jni-c-toxcore.c without Java.
 *
 * It gives the glue code a JavaVM and a JNIEnv (see fake_jni/jni.h) and plays
 * the Java side:
 *   - Java objects (String, byte[], long[], Object[], direct ByteBuffer, boxed
 *     Integer/Long, classes) are small C structs made here
 *   - String.getBytes() and TrifaToxService.safe_string() work like in Java
 *   - every call into "Java" (CallStaticVoidMethod ...) is recorded, with a
 *     copy of its arguments, and a test can hook a C function to it
 *   - JNI rules are checked like a strict JVM would (CheckJNI): wrong object
 *     type, use of a deleted reference, release without get, bad UTF-8 for
 *     NewStringUTF, array index out of range, calls from a thread that is not
 *     attached. Each one is counted as a "violation".
 *
 * Buffers are allocated with their exact size, and what Get...Elements() and
 * GetStringUTFChars() hand out is a copy that is freed on release. Compiled
 * with Fil-C, any access outside of them or after the release is a panic.
 */
#ifndef FAKE_JVM_H
#define FAKE_JVM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <jni.h>

#define FJ_MAX_ARGS 12

typedef struct fj_arg {
    char type;          /* JNI signature letter: I J Z B S C F D, L (object) or [ (array) */
    int64_t i;          /* value of an integer argument */
    double d;           /* value of a float/double argument */
    bool is_null;       /* object or array argument was null */
    char *str;          /* copy of a String argument (0 terminated) */
    uint8_t *bytes;     /* copy of a byte[] argument */
    size_t len;         /* length of str or bytes */
} fj_arg;

typedef struct fj_call {
    const char *method; /* name of the Java method */
    int nargs;
    fj_arg args[FJ_MAX_ARGS];
} fj_call;

typedef void fj_hook_cb(JNIEnv *env, const fj_call *call);

/* ---- the JVM ---- */

JavaVM *fj_vm(void);
/* JNIEnv of this thread. Attaches the thread, like a thread started by Java. */
JNIEnv *fj_env(void);
/* The object that Java passes as "thiz" (an instance of MainActivity). */
jobject fj_this(void);

/* ---- making Java objects in a test ---- */

jstring fj_new_string(const char *utf);
/* a String with these exact bytes inside (may be invalid UTF-8, to test the glue) */
jstring fj_new_string_raw(const void *bytes, size_t len);
jbyteArray fj_new_byte_array(const void *bytes, size_t len);
/* a direct ByteBuffer of exactly this capacity, filled with zeros */
jobject fj_new_direct_buffer(size_t capacity);
/* a ByteBuffer that is not direct: GetDirectBufferAddress() gives NULL */
jobject fj_new_heap_buffer(size_t capacity);

/* ---- looking into Java objects in a test ---- */

/* the text of a String (valid until the object is deleted), NULL for null */
const char *fj_string_utf(jstring str);
/* the memory of a byte[] or a direct buffer, and its length */
uint8_t *fj_bytes(jobject array_or_buffer);
size_t fj_length(jobject array_or_buffer);
const jlong *fj_longs(jlongArray array);
jobject fj_array_element(jobjectArray array, size_t index);
int64_t fj_boxed_value(jobject integer_or_long);

/* ---- calls from C into Java ---- */

/* how often the Java method was called so far */
int fj_call_count(const char *method);
/* the last call of the Java method, NULL if it was never called.
 * The result stays valid until fj_clear_calls(). */
const fj_call *fj_last_call(const char *method);
/* the n-th call (0 = first) of the Java method, NULL if there is none */
const fj_call *fj_nth_call(const char *method, int n);
void fj_clear_calls(void);
/* run a C function whenever the Java method is called (on the calling thread,
 * after the call is recorded). Java code often calls back into JNI there. */
void fj_set_hook(const char *method, fj_hook_cb *hook);
/* act like an older app: this method does not exist. The glue code gets NULL
 * and a pending exception when it looks for it. NULL: hide nothing */
void fj_hide_method(const char *method);
/* a Java exception is thrown, use this in a hook */
void fj_throw(void);
/* true if an exception is still pending on this thread */
bool fj_exception_is_pending(void);
/* print the text of TrifaToxService.logger() calls */
void fj_set_verbose(bool verbose);

/* ---- JNI rule checks ---- */

/* number of JNI rule violations so far */
int fj_violations(void);
/* forget them (after a test that makes violations on purpose) */
void fj_clear_violations(void);
/* number of GetStringUTFChars()/Get...ArrayElements() not released yet */
int fj_outstanding_pins(void);

#endif
