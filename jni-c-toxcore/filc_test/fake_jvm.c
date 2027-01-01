/* A fake JVM in C. See fake_jvm.h */
#include "fake_jvm.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FJ_MAGIC 0x4a4f424au /* "JOBJ" */
#define FJ_MAX_CALLS_KEPT 4096
#define FJ_MAX_HOOKS 64

typedef enum fj_kind {
    FJ_CLASS,
    FJ_PLAIN,           /* an object we know nothing more about (thiz) */
    FJ_STRING,
    FJ_BYTE_ARRAY,
    FJ_LONG_ARRAY,
    FJ_OBJECT_ARRAY,
    FJ_DIRECT_BUFFER,
    FJ_HEAP_BUFFER,
    FJ_BOXED,           /* java.lang.Integer or java.lang.Long */
} fj_kind;

struct fj_object {
    uint32_t magic;
    fj_kind kind;
    bool deleted;       /* DeleteLocalRef() was called and there is no global ref */
    int global_refs;
    jclass clazz;
    char *name;         /* FJ_CLASS: class name */
    char *utf;          /* FJ_STRING: bytes, 0 terminated */
    size_t utf_len;
    uint8_t *data;      /* FJ_BYTE_ARRAY, FJ_DIRECT_BUFFER */
    jlong *longs;       /* FJ_LONG_ARRAY */
    jobject *elems;     /* FJ_OBJECT_ARRAY */
    size_t length;      /* number of elements, or capacity in bytes */
    int64_t boxed;
};

struct fj_method {
    jclass clazz;
    char *name;
    char *sig;
    bool is_static;
    struct fj_method *next;
};

typedef struct fj_pin {
    jobject obj;
    void *copy;
    struct fj_pin *next;
} fj_pin;

typedef struct fj_hook {
    const char *method;
    fj_hook_cb *cb;
} fj_hook;

static pthread_mutex_t fj_mutex = PTHREAD_MUTEX_INITIALIZER;
static struct fj_object *fj_classes[64];
static int fj_class_count = 0;
static struct fj_method *fj_methods = NULL;
static fj_pin *fj_pins = NULL;
static fj_call *fj_calls[FJ_MAX_CALLS_KEPT];
static int fj_calls_kept = 0;
static fj_hook fj_hooks[FJ_MAX_HOOKS];
static int fj_hook_count = 0;
static int fj_violation_count = 0;
static bool fj_verbose = false;
static jobject fj_this_object = NULL;

static __thread bool fj_thread_attached = false;
static __thread bool fj_exception_pending = false;
#define FJ_MAX_HIDDEN_METHODS 8
static const char *fj_hidden_methods[FJ_MAX_HIDDEN_METHODS];
static int fj_hidden_count = 0;

static const struct JNINativeInterface_ fj_functions;
static const struct JNIInvokeInterface_ fj_invoke;
static const struct JNINativeInterface_ *const fj_env_value = &fj_functions;
static const struct JNIInvokeInterface_ *const fj_vm_value = &fj_invoke;

/* ---------------------------------------------------------------------- */

static void fj_violation(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "FAKE JVM: JNI rule violation: ");
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\n");
    va_end(ap);
    pthread_mutex_lock(&fj_mutex);
    ++fj_violation_count;
    pthread_mutex_unlock(&fj_mutex);
}

int fj_violations(void)
{
    pthread_mutex_lock(&fj_mutex);
    const int n = fj_violation_count;
    pthread_mutex_unlock(&fj_mutex);
    return n;
}

void fj_clear_violations(void)
{
    pthread_mutex_lock(&fj_mutex);
    fj_violation_count = 0;
    pthread_mutex_unlock(&fj_mutex);
    fj_exception_pending = false;
}

void fj_set_verbose(bool verbose)
{
    fj_verbose = verbose;
}

void fj_hide_method(const char *method)
{
    if (method == NULL) {
        fj_hidden_count = 0;
    } else if (fj_hidden_count < FJ_MAX_HIDDEN_METHODS) {
        fj_hidden_methods[fj_hidden_count] = method;
        ++fj_hidden_count;
    } else {
        fj_violation("fj_hide_method: too many hidden methods");
    }
}

static bool fj_is_hidden(const char *method)
{
    for (int i = 0; i < fj_hidden_count; ++i) {
        if (strcmp(method, fj_hidden_methods[i]) == 0) {
            return true;
        }
    }

    return false;
}

void fj_throw(void)
{
    fj_exception_pending = true;
}

bool fj_exception_is_pending(void)
{
    return fj_exception_pending;
}

static void *fj_alloc(size_t size)
{
    void *p = calloc(1, size == 0 ? 1 : size);

    if (p == NULL) {
        fprintf(stderr, "FAKE JVM: out of memory\n");
        abort();
    }

    return p;
}

static jobject fj_new_object(fj_kind kind)
{
    struct fj_object *o = (struct fj_object *)fj_alloc(sizeof(struct fj_object));
    o->magic = FJ_MAGIC;
    o->kind = kind;
    return o;
}

/* Checks that env belongs to an attached thread and that obj is a live object
 * of the wanted kind. kind -1: any kind. Returns false (after counting a
 * violation) if not. */
static bool fj_check(JNIEnv *env, const char *func, jobject obj, int kind)
{
    if (env == NULL || *env != &fj_functions) {
        fj_violation("%s: bad JNIEnv", func);
        return false;
    }

    if (!fj_thread_attached) {
        fj_violation("%s: called on a thread that is not attached to the JVM", func);
        return false;
    }

    if (obj == NULL) {
        fj_violation("%s: object is null", func);
        return false;
    }

    if (obj->magic != FJ_MAGIC) {
        fj_violation("%s: not a Java object", func);
        return false;
    }

    if (obj->deleted) {
        fj_violation("%s: use of a deleted local reference", func);
        return false;
    }

    if (kind != -1 && (int)obj->kind != kind) {
        fj_violation("%s: wrong type of object (have %d, want %d)", func, (int)obj->kind, kind);
        return false;
    }

    return true;
}

static bool fj_check_env(JNIEnv *env, const char *func)
{
    if (env == NULL || *env != &fj_functions) {
        fj_violation("%s: bad JNIEnv", func);
        return false;
    }

    if (!fj_thread_attached) {
        fj_violation("%s: called on a thread that is not attached to the JVM", func);
        return false;
    }

    return true;
}

/* Standard UTF-8, as new versions of Android accept it in NewStringUTF(). */
static bool fj_valid_utf8(const uint8_t *s, size_t len)
{
    size_t i = 0;

    while (i < len) {
        const uint8_t c = s[i];
        size_t more;

        if (c < 0x80) {
            more = 0;
        } else if (c >= 0xc2 && c <= 0xdf) {
            more = 1;
        } else if (c >= 0xe0 && c <= 0xef) {
            more = 2;
        } else if (c >= 0xf0 && c <= 0xf4) {
            more = 3;
        } else {
            return false;
        }

        for (size_t k = 1; k <= more; ++k) {
            if (i + k >= len || (s[i + k] & 0xc0) != 0x80) {
                return false;
            }
        }

        i += more + 1;
    }

    return true;
}

/* ---------------------------------------------------------------------- */
/* classes and methods */

static jclass fj_class_by_name(const char *name)
{
    pthread_mutex_lock(&fj_mutex);

    for (int i = 0; i < fj_class_count; ++i) {
        if (strcmp(fj_classes[i]->name, name) == 0) {
            jclass c = fj_classes[i];
            pthread_mutex_unlock(&fj_mutex);
            return c;
        }
    }

    jclass c = NULL;

    if (fj_class_count < (int)(sizeof(fj_classes) / sizeof(fj_classes[0]))) {
        c = fj_new_object(FJ_CLASS);
        c->name = strdup(name);
        c->global_refs = 1; /* classes stay */
        fj_classes[fj_class_count++] = c;
    }

    pthread_mutex_unlock(&fj_mutex);
    return c;
}

static jclass fj_FindClass(JNIEnv *env, const char *name)
{
    if (!fj_check_env(env, "FindClass")) {
        return NULL;
    }

    if (name == NULL) {
        fj_violation("FindClass: name is null");
        return NULL;
    }

    return fj_class_by_name(name);
}

static jclass fj_GetObjectClass(JNIEnv *env, jobject obj)
{
    if (!fj_check(env, "GetObjectClass", obj, -1)) {
        return NULL;
    }

    switch (obj->kind) {
        case FJ_STRING:
            return fj_class_by_name("java/lang/String");

        case FJ_CLASS:
            return fj_class_by_name("java/lang/Class");

        case FJ_BYTE_ARRAY:
            return fj_class_by_name("[B");

        default:
            return obj->clazz != NULL ? obj->clazz : fj_class_by_name("java/lang/Object");
    }
}

static jmethodID fj_get_method(JNIEnv *env, const char *func, jclass clazz, const char *name, const char *sig,
                               bool is_static)
{
    if (!fj_check(env, func, clazz, FJ_CLASS)) {
        return NULL;
    }

    if (name == NULL || sig == NULL || sig[0] != '(' || strchr(sig, ')') == NULL) {
        fj_violation("%s: bad method name or signature", func);
        return NULL;
    }

    if (fj_exception_pending) {
        fj_violation("%s: called with a pending exception", func);
    }

    if (fj_is_hidden(name)) {
        /* a real JVM throws NoSuchMethodError */
        fj_exception_pending = true;
        return NULL;
    }

    pthread_mutex_lock(&fj_mutex);

    for (struct fj_method *m = fj_methods; m != NULL; m = m->next) {
        if (m->clazz == clazz && m->is_static == is_static && strcmp(m->name, name) == 0 && strcmp(m->sig, sig) == 0) {
            pthread_mutex_unlock(&fj_mutex);
            return m;
        }
    }

    struct fj_method *m = (struct fj_method *)fj_alloc(sizeof(struct fj_method));
    m->clazz = clazz;
    m->name = strdup(name);
    m->sig = strdup(sig);
    m->is_static = is_static;
    m->next = fj_methods;
    fj_methods = m;
    pthread_mutex_unlock(&fj_mutex);
    return m;
}

static jmethodID fj_GetMethodID(JNIEnv *env, jclass clazz, const char *name, const char *sig)
{
    return fj_get_method(env, "GetMethodID", clazz, name, sig, false);
}

static jmethodID fj_GetStaticMethodID(JNIEnv *env, jclass clazz, const char *name, const char *sig)
{
    return fj_get_method(env, "GetStaticMethodID", clazz, name, sig, true);
}

/* ---------------------------------------------------------------------- */
/* references */

static jobject fj_NewGlobalRef(JNIEnv *env, jobject obj)
{
    if (obj == NULL) {
        return NULL;
    }

    if (!fj_check(env, "NewGlobalRef", obj, -1)) {
        return NULL;
    }

    pthread_mutex_lock(&fj_mutex);
    ++obj->global_refs;
    pthread_mutex_unlock(&fj_mutex);
    return obj;
}

static void fj_DeleteGlobalRef(JNIEnv *env, jobject gref)
{
    if (gref == NULL) {
        return;
    }

    if (!fj_check(env, "DeleteGlobalRef", gref, -1)) {
        return;
    }

    pthread_mutex_lock(&fj_mutex);
    const bool had = gref->global_refs > 0;

    if (had) {
        --gref->global_refs;
    }

    pthread_mutex_unlock(&fj_mutex);

    if (!had) {
        fj_violation("DeleteGlobalRef: not a global reference");
    }
}

static void fj_DeleteLocalRef(JNIEnv *env, jobject obj)
{
    if (obj == NULL) {
        return;
    }

    if (!fj_check(env, "DeleteLocalRef", obj, -1)) {
        return;
    }

    pthread_mutex_lock(&fj_mutex);

    /* an object that is also held by a global reference stays usable */
    if (obj->global_refs == 0) {
        obj->deleted = true;
    }

    pthread_mutex_unlock(&fj_mutex);
}

/* ---------------------------------------------------------------------- */
/* strings */

jstring fj_new_string_raw(const void *bytes, size_t len)
{
    jstring s = fj_new_object(FJ_STRING);
    s->utf = (char *)fj_alloc(len + 1);

    if (len > 0) {
        memcpy(s->utf, bytes, len);
    }

    s->utf_len = len;
    return s;
}

jstring fj_new_string(const char *utf)
{
    return utf == NULL ? NULL : fj_new_string_raw(utf, strlen(utf));
}

const char *fj_string_utf(jstring str)
{
    if (str == NULL || str->magic != FJ_MAGIC || str->kind != FJ_STRING) {
        return NULL;
    }

    return str->utf;
}

static jstring fj_NewStringUTF(JNIEnv *env, const char *utf)
{
    if (!fj_check_env(env, "NewStringUTF")) {
        return NULL;
    }

    if (utf == NULL) {
        return NULL;
    }

    const size_t len = strlen(utf);

    if (!fj_valid_utf8((const uint8_t *)utf, len)) {
        /* Android aborts the whole app here */
        fj_violation("NewStringUTF: input is not valid UTF-8 (%zu bytes)", len);
        return NULL;
    }

    return fj_new_string_raw(utf, len);
}

static void fj_add_pin(jobject obj, void *copy)
{
    fj_pin *p = (fj_pin *)fj_alloc(sizeof(fj_pin));
    p->obj = obj;
    p->copy = copy;
    pthread_mutex_lock(&fj_mutex);
    p->next = fj_pins;
    fj_pins = p;
    pthread_mutex_unlock(&fj_mutex);
}

/* Removes the pin. Returns false if there is none for this object and pointer. */
static bool fj_remove_pin(jobject obj, const void *copy)
{
    bool found = false;
    pthread_mutex_lock(&fj_mutex);

    for (fj_pin **pp = &fj_pins; *pp != NULL; pp = &(*pp)->next) {
        if ((*pp)->obj == obj && (*pp)->copy == copy) {
            fj_pin *dead = *pp;
            *pp = dead->next;
            free(dead);
            found = true;
            break;
        }
    }

    pthread_mutex_unlock(&fj_mutex);
    return found;
}

int fj_outstanding_pins(void)
{
    int n = 0;
    pthread_mutex_lock(&fj_mutex);

    for (const fj_pin *p = fj_pins; p != NULL; p = p->next) {
        ++n;
    }

    pthread_mutex_unlock(&fj_mutex);
    return n;
}

static const char *fj_GetStringUTFChars(JNIEnv *env, jstring str, jboolean *isCopy)
{
    if (!fj_check(env, "GetStringUTFChars", str, FJ_STRING)) {
        return NULL;
    }

    /* always a copy of exactly the right size, freed on release */
    char *copy = (char *)fj_alloc(str->utf_len + 1);
    memcpy(copy, str->utf, str->utf_len);

    if (isCopy != NULL) {
        *isCopy = JNI_TRUE;
    }

    fj_add_pin(str, copy);
    return copy;
}

static void fj_ReleaseStringUTFChars(JNIEnv *env, jstring str, const char *chars)
{
    if (!fj_check(env, "ReleaseStringUTFChars", str, FJ_STRING)) {
        return;
    }

    if (chars == NULL || !fj_remove_pin(str, chars)) {
        fj_violation("ReleaseStringUTFChars: these chars were not given out for this String (or released twice)");
        return;
    }

    free((void *)chars);
}

/* ---------------------------------------------------------------------- */
/* arrays and buffers */

jbyteArray fj_new_byte_array(const void *bytes, size_t len)
{
    jbyteArray a = fj_new_object(FJ_BYTE_ARRAY);
    a->data = (uint8_t *)fj_alloc(len);
    a->length = len;

    if (bytes != NULL && len > 0) {
        memcpy(a->data, bytes, len);
    }

    return a;
}

jobject fj_new_direct_buffer(size_t capacity)
{
    jobject b = fj_new_object(FJ_DIRECT_BUFFER);
    b->data = (uint8_t *)fj_alloc(capacity);
    b->length = capacity;
    return b;
}

jobject fj_new_heap_buffer(size_t capacity)
{
    jobject b = fj_new_object(FJ_HEAP_BUFFER);
    b->length = capacity;
    return b;
}

uint8_t *fj_bytes(jobject o)
{
    if (o == NULL || o->magic != FJ_MAGIC || (o->kind != FJ_BYTE_ARRAY && o->kind != FJ_DIRECT_BUFFER)) {
        return NULL;
    }

    return o->data;
}

size_t fj_length(jobject o)
{
    return (o == NULL || o->magic != FJ_MAGIC) ? 0 : o->length;
}

const jlong *fj_longs(jlongArray array)
{
    return (array == NULL || array->kind != FJ_LONG_ARRAY) ? NULL : array->longs;
}

jobject fj_array_element(jobjectArray array, size_t index)
{
    if (array == NULL || array->kind != FJ_OBJECT_ARRAY || index >= array->length) {
        return NULL;
    }

    return array->elems[index];
}

int64_t fj_boxed_value(jobject o)
{
    return (o == NULL || o->kind != FJ_BOXED) ? 0 : o->boxed;
}

static bool fj_is_array(jobject o)
{
    return o->kind == FJ_BYTE_ARRAY || o->kind == FJ_LONG_ARRAY || o->kind == FJ_OBJECT_ARRAY;
}

static jsize fj_GetArrayLength(JNIEnv *env, jarray array)
{
    if (!fj_check(env, "GetArrayLength", array, -1)) {
        return 0;
    }

    if (!fj_is_array(array)) {
        fj_violation("GetArrayLength: not an array");
        return 0;
    }

    return (jsize)array->length;
}

static jbyteArray fj_NewByteArray(JNIEnv *env, jsize len)
{
    if (!fj_check_env(env, "NewByteArray")) {
        return NULL;
    }

    if (len < 0) {
        fj_violation("NewByteArray: negative length %d", (int)len);
        return NULL;
    }

    return fj_new_byte_array(NULL, (size_t)len);
}

static jbyte *fj_GetByteArrayElements(JNIEnv *env, jbyteArray array, jboolean *isCopy)
{
    if (!fj_check(env, "GetByteArrayElements", array, FJ_BYTE_ARRAY)) {
        return NULL;
    }

    /* always a copy of exactly the right size, like HotSpot does */
    jbyte *copy = (jbyte *)fj_alloc(array->length);

    if (array->length > 0) {
        memcpy(copy, array->data, array->length);
    }

    if (isCopy != NULL) {
        *isCopy = JNI_TRUE;
    }

    fj_add_pin(array, copy);
    return copy;
}

static void fj_ReleaseByteArrayElements(JNIEnv *env, jbyteArray array, jbyte *elems, jint mode)
{
    if (!fj_check(env, "ReleaseByteArrayElements", array, FJ_BYTE_ARRAY)) {
        return;
    }

    if (mode != 0 && mode != JNI_COMMIT && mode != JNI_ABORT) {
        fj_violation("ReleaseByteArrayElements: bad mode %d", (int)mode);
        return;
    }

    if (mode == JNI_COMMIT) {
        /* copy back, keep the elements */
        bool known = false;
        pthread_mutex_lock(&fj_mutex);

        for (const fj_pin *p = fj_pins; p != NULL; p = p->next) {
            known = known || (p->obj == array && p->copy == elems);
        }

        pthread_mutex_unlock(&fj_mutex);

        if (!known) {
            fj_violation("ReleaseByteArrayElements: these elements were not given out for this array");
            return;
        }

        memcpy(array->data, elems, array->length);
        return;
    }

    if (elems == NULL || !fj_remove_pin(array, elems)) {
        fj_violation("ReleaseByteArrayElements: these elements were not given out for this array (or released twice)");
        return;
    }

    if (mode == 0 && array->length > 0) {
        memcpy(array->data, elems, array->length);
    }

    free(elems);
}

static void fj_array_bounds_exception(const char *func, jsize start, jsize len, size_t have)
{
    /* Java throws ArrayIndexOutOfBoundsException, which stays pending */
    fj_violation("%s: region %d..%d is outside of the array (length %zu)", func, (int)start, (int)start + (int)len, have);
    fj_exception_pending = true;
}

static void fj_SetByteArrayRegion(JNIEnv *env, jbyteArray array, jsize start, jsize len, const jbyte *buf)
{
    if (!fj_check(env, "SetByteArrayRegion", array, FJ_BYTE_ARRAY)) {
        return;
    }

    if (start < 0 || len < 0 || (size_t)start + (size_t)len > array->length) {
        fj_array_bounds_exception("SetByteArrayRegion", start, len, array->length);
        return;
    }

    if (len > 0) {
        if (buf == NULL) {
            fj_violation("SetByteArrayRegion: buffer is null");
            return;
        }

        memcpy(array->data + start, buf, (size_t)len);
    }
}

static jlongArray fj_NewLongArray(JNIEnv *env, jsize len)
{
    if (!fj_check_env(env, "NewLongArray")) {
        return NULL;
    }

    if (len < 0) {
        fj_violation("NewLongArray: negative length %d", (int)len);
        return NULL;
    }

    jlongArray a = fj_new_object(FJ_LONG_ARRAY);
    a->longs = (jlong *)fj_alloc((size_t)len * sizeof(jlong));
    a->length = (size_t)len;
    return a;
}

static void fj_SetLongArrayRegion(JNIEnv *env, jlongArray array, jsize start, jsize len, const jlong *buf)
{
    if (!fj_check(env, "SetLongArrayRegion", array, FJ_LONG_ARRAY)) {
        return;
    }

    if (start < 0 || len < 0 || (size_t)start + (size_t)len > array->length) {
        fj_array_bounds_exception("SetLongArrayRegion", start, len, array->length);
        return;
    }

    if (len > 0) {
        if (buf == NULL) {
            fj_violation("SetLongArrayRegion: buffer is null");
            return;
        }

        memcpy(array->longs + start, buf, (size_t)len * sizeof(jlong));
    }
}

static jobjectArray fj_NewObjectArray(JNIEnv *env, jsize len, jclass clazz, jobject init)
{
    if (!fj_check(env, "NewObjectArray", clazz, FJ_CLASS)) {
        return NULL;
    }

    if (len < 0) {
        fj_violation("NewObjectArray: negative length %d", (int)len);
        return NULL;
    }

    jobjectArray a = fj_new_object(FJ_OBJECT_ARRAY);
    a->elems = (jobject *)fj_alloc((size_t)len * sizeof(jobject));
    a->length = (size_t)len;
    a->clazz = clazz;

    for (jsize i = 0; i < len; ++i) {
        a->elems[i] = init;
    }

    return a;
}

static void fj_SetObjectArrayElement(JNIEnv *env, jobjectArray array, jsize index, jobject val)
{
    if (!fj_check(env, "SetObjectArrayElement", array, FJ_OBJECT_ARRAY)) {
        return;
    }

    if (index < 0 || (size_t)index >= array->length) {
        fj_array_bounds_exception("SetObjectArrayElement", index, 1, array->length);
        return;
    }

    if (val != NULL && !fj_check(env, "SetObjectArrayElement (value)", val, -1)) {
        return;
    }

    array->elems[index] = val;
}

static void *fj_GetDirectBufferAddress(JNIEnv *env, jobject buf)
{
    if (!fj_check(env, "GetDirectBufferAddress", buf, -1)) {
        return NULL;
    }

    /* for anything that is not a direct buffer Java gives NULL, no error */
    return buf->kind == FJ_DIRECT_BUFFER ? buf->data : NULL;
}

static jlong fj_GetDirectBufferCapacity(JNIEnv *env, jobject buf)
{
    if (!fj_check(env, "GetDirectBufferCapacity", buf, -1)) {
        return -1;
    }

    return buf->kind == FJ_DIRECT_BUFFER ? (jlong)buf->length : -1;
}

/* ---------------------------------------------------------------------- */
/* exceptions */

static jboolean fj_ExceptionCheck(JNIEnv *env)
{
    return fj_check_env(env, "ExceptionCheck") && fj_exception_pending ? JNI_TRUE : JNI_FALSE;
}

static void fj_ExceptionClear(JNIEnv *env)
{
    if (fj_check_env(env, "ExceptionClear")) {
        fj_exception_pending = false;
    }
}

static void fj_ExceptionDescribe(JNIEnv *env)
{
    if (fj_check_env(env, "ExceptionDescribe") && fj_exception_pending) {
        fprintf(stderr, "FAKE JVM: a Java exception is pending\n");
    }
}

/* ---------------------------------------------------------------------- */
/* calls into Java */

/* Reads the arguments of a call by the method's signature and keeps a copy. */
static fj_call *fj_read_call(JNIEnv *env, const char *func, jmethodID method, va_list ap)
{
    fj_call *call = (fj_call *)fj_alloc(sizeof(fj_call));
    call->method = method->name;
    const char *p = method->sig + 1;

    while (*p != ')' && *p != '\0') {
        fj_arg arg;
        memset(&arg, 0, sizeof(arg));
        arg.type = *p;

        switch (*p) {
            case 'Z':
            case 'B':
            case 'C':
            case 'S':
            case 'I':
                arg.i = va_arg(ap, jint);
                ++p;
                break;

            case 'J':
                arg.i = va_arg(ap, jlong);
                ++p;
                break;

            case 'F':
            case 'D':
                arg.d = va_arg(ap, jdouble);
                ++p;
                break;

            case 'L':
            case '[': {
                jobject o = va_arg(ap, jobject);

                while (*p == '[') {
                    ++p;
                }

                if (*p == 'L') {
                    while (*p != ';' && *p != '\0') {
                        ++p;
                    }
                }

                if (*p != '\0') {
                    ++p;
                }

                if (o == NULL) {
                    arg.is_null = true;
                } else if (fj_check(env, func, o, -1)) {
                    if (o->kind == FJ_STRING) {
                        arg.str = (char *)fj_alloc(o->utf_len + 1);
                        memcpy(arg.str, o->utf, o->utf_len);
                        arg.len = o->utf_len;
                    } else if (o->kind == FJ_BYTE_ARRAY) {
                        arg.bytes = (uint8_t *)fj_alloc(o->length);
                        memcpy(arg.bytes, o->data, o->length);
                        arg.len = o->length;
                    }
                }

                break;
            }

            default:
                fj_violation("%s: bad signature %s", func, method->sig);
                return call;
        }

        if (call->nargs < FJ_MAX_ARGS) {
            call->args[call->nargs++] = arg;
        }
    }

    return call;
}

static void fj_record_and_hook(JNIEnv *env, fj_call *call)
{
    fj_hook_cb *hook = NULL;
    pthread_mutex_lock(&fj_mutex);

    if (fj_calls_kept < FJ_MAX_CALLS_KEPT) {
        fj_calls[fj_calls_kept++] = call;
    } else {
        /* full: drop the oldest half */
        memmove(fj_calls, fj_calls + FJ_MAX_CALLS_KEPT / 2, (FJ_MAX_CALLS_KEPT / 2) * sizeof(fj_calls[0]));
        fj_calls_kept = FJ_MAX_CALLS_KEPT / 2;
        fj_calls[fj_calls_kept++] = call;
    }

    for (int i = 0; i < fj_hook_count; ++i) {
        if (strcmp(fj_hooks[i].method, call->method) == 0) {
            hook = fj_hooks[i].cb;
        }
    }

    pthread_mutex_unlock(&fj_mutex);

    if (hook != NULL) {
        hook(env, call);
    }
}

int fj_call_count(const char *method)
{
    int n = 0;
    pthread_mutex_lock(&fj_mutex);

    for (int i = 0; i < fj_calls_kept; ++i) {
        n += strcmp(fj_calls[i]->method, method) == 0;
    }

    pthread_mutex_unlock(&fj_mutex);
    return n;
}

const fj_call *fj_nth_call(const char *method, int n)
{
    const fj_call *result = NULL;
    pthread_mutex_lock(&fj_mutex);

    for (int i = 0; i < fj_calls_kept && result == NULL; ++i) {
        if (strcmp(fj_calls[i]->method, method) == 0 && n-- == 0) {
            result = fj_calls[i];
        }
    }

    pthread_mutex_unlock(&fj_mutex);
    return result;
}

const fj_call *fj_last_call(const char *method)
{
    const fj_call *result = NULL;
    pthread_mutex_lock(&fj_mutex);

    for (int i = fj_calls_kept - 1; i >= 0 && result == NULL; --i) {
        if (strcmp(fj_calls[i]->method, method) == 0) {
            result = fj_calls[i];
        }
    }

    pthread_mutex_unlock(&fj_mutex);
    return result;
}

void fj_clear_calls(void)
{
    pthread_mutex_lock(&fj_mutex);
    fj_calls_kept = 0;
    pthread_mutex_unlock(&fj_mutex);
}

void fj_set_hook(const char *method, fj_hook_cb *hook)
{
    pthread_mutex_lock(&fj_mutex);

    for (int i = 0; i < fj_hook_count; ++i) {
        if (strcmp(fj_hooks[i].method, method) == 0) {
            fj_hooks[i].cb = hook;
            pthread_mutex_unlock(&fj_mutex);
            return;
        }
    }

    if (fj_hook_count < FJ_MAX_HOOKS) {
        fj_hooks[fj_hook_count].method = strdup(method);
        fj_hooks[fj_hook_count].cb = hook;
        ++fj_hook_count;
    }

    pthread_mutex_unlock(&fj_mutex);
}

static bool fj_check_method(JNIEnv *env, const char *func, jmethodID method, bool want_static)
{
    if (!fj_check_env(env, func)) {
        return false;
    }

    if (method == NULL) {
        fj_violation("%s: method id is null", func);
        return false;
    }

    if (method->is_static != want_static) {
        fj_violation("%s: %s is %sa static method", func, method->name, method->is_static ? "" : "not ");
        return false;
    }

    if (fj_exception_pending) {
        fj_violation("%s: called with a pending exception", func);
        return false;
    }

    return true;
}

static void fj_CallStaticVoidMethod(JNIEnv *env, jclass clazz, jmethodID method, ...)
{
    if (!fj_check_method(env, "CallStaticVoidMethod", method, true) || !fj_check(env, "CallStaticVoidMethod", clazz, FJ_CLASS)) {
        return;
    }

    va_list ap;
    va_start(ap, method);
    fj_call *call = fj_read_call(env, "CallStaticVoidMethod", method, ap);
    va_end(ap);

    if (strcmp(method->name, "logger") == 0) {
        /* TrifaToxService.logger(int level, String text) */
        if (fj_verbose && call->nargs == 2 && call->args[1].str != NULL) {
            fprintf(stderr, "JAVA LOG %d: %s\n", (int)call->args[0].i, call->args[1].str);
        }

        return;
    }

    fj_record_and_hook(env, call);
}

static void fj_CallVoidMethod(JNIEnv *env, jobject obj, jmethodID method, ...)
{
    if (!fj_check_method(env, "CallVoidMethod", method, false) || !fj_check(env, "CallVoidMethod", obj, -1)) {
        return;
    }

    va_list ap;
    va_start(ap, method);
    fj_call *call = fj_read_call(env, "CallVoidMethod", method, ap);
    va_end(ap);
    fj_record_and_hook(env, call);
}

static jobject fj_CallObjectMethod(JNIEnv *env, jobject obj, jmethodID method, ...)
{
    if (!fj_check_method(env, "CallObjectMethod", method, false)) {
        return NULL;
    }

    if (obj == NULL) {
        /* Java: NullPointerException. With CheckJNI the app is aborted. */
        fj_violation("CallObjectMethod: object is null (method %s)", method->name);
        return NULL;
    }

    if (!fj_check(env, "CallObjectMethod", obj, -1)) {
        return NULL;
    }

    /* String.getBytes(String charsetName) */
    if (obj->kind == FJ_STRING && strcmp(method->name, "getBytes") == 0) {
        va_list ap;
        va_start(ap, method);
        jobject charset = va_arg(ap, jobject);
        va_end(ap);

        if (charset == NULL || !fj_check(env, "String.getBytes (charset)", charset, FJ_STRING)) {
            return NULL;
        }

        return fj_new_byte_array(obj->utf, obj->utf_len);
    }

    fj_violation("CallObjectMethod: the fake JVM does not know method %s", method->name);
    return NULL;
}

static jobject fj_CallStaticObjectMethod(JNIEnv *env, jclass clazz, jmethodID method, ...)
{
    if (!fj_check_method(env, "CallStaticObjectMethod", method, true) || !fj_check(env, "CallStaticObjectMethod", clazz, FJ_CLASS)) {
        return NULL;
    }

    /* TrifaToxService.safe_string(byte[]): a String from bytes that may not
     * be valid UTF-8. Bad bytes become '?', like new String(bytes, "UTF-8")
     * replaces them. */
    if (strcmp(method->name, "safe_string") == 0) {
        va_list ap;
        va_start(ap, method);
        jobject bytes = va_arg(ap, jobject);
        va_end(ap);

        if (bytes == NULL) {
            return NULL;
        }

        if (!fj_check(env, "safe_string (bytes)", bytes, FJ_BYTE_ARRAY)) {
            return NULL;
        }

        jstring s = fj_new_string_raw(bytes->data, bytes->length);

        if (!fj_valid_utf8((const uint8_t *)s->utf, s->utf_len)) {
            for (size_t i = 0; i < s->utf_len; ++i) {
                if (((uint8_t)s->utf[i]) >= 0x80) {
                    s->utf[i] = '?';
                }
            }
        }

        /* a Java String can hold a 0, the glue only sees up to it */
        return s;
    }

    fj_violation("CallStaticObjectMethod: the fake JVM does not know method %s", method->name);
    return NULL;
}

static jobject fj_NewObject(JNIEnv *env, jclass clazz, jmethodID method, ...)
{
    if (!fj_check_method(env, "NewObject", method, false) || !fj_check(env, "NewObject", clazz, FJ_CLASS)) {
        return NULL;
    }

    va_list ap;
    va_start(ap, method);
    jobject o = NULL;

    /* new Integer(int), new Long(long) */
    if (strcmp(method->name, "<init>") == 0 && strcmp(method->sig, "(I)V") == 0) {
        o = fj_new_object(FJ_BOXED);
        o->boxed = va_arg(ap, jint);
    } else if (strcmp(method->name, "<init>") == 0 && strcmp(method->sig, "(J)V") == 0) {
        o = fj_new_object(FJ_BOXED);
        o->boxed = va_arg(ap, jlong);
    } else {
        fj_violation("NewObject: the fake JVM does not know constructor %s%s of %s", method->name, method->sig, clazz->name);
    }

    va_end(ap);

    if (o != NULL) {
        o->clazz = clazz;
    }

    return o;
}

/* ---------------------------------------------------------------------- */
/* the JavaVM */

static jint fj_GetEnv(JavaVM *vm, void **penv, jint version)
{
    if (vm == NULL || *vm != &fj_invoke || penv == NULL) {
        fj_violation("GetEnv: bad arguments");
        return JNI_ERR;
    }

    if (version != JNI_VERSION_1_6) {
        *penv = NULL;
        return JNI_EVERSION;
    }

    if (!fj_thread_attached) {
        *penv = NULL;
        return JNI_EDETACHED;
    }

    *penv = (void *)&fj_env_value;
    return JNI_OK;
}

static jint fj_AttachCurrentThread(JavaVM *vm, void **penv, void *args)
{
    if (vm == NULL || *vm != &fj_invoke || penv == NULL) {
        fj_violation("AttachCurrentThread: bad arguments");
        return JNI_ERR;
    }

    fj_thread_attached = true;
    *penv = (void *)&fj_env_value;
    return JNI_OK;
}

static jint fj_DetachCurrentThread(JavaVM *vm)
{
    if (vm == NULL || *vm != &fj_invoke) {
        fj_violation("DetachCurrentThread: bad arguments");
        return JNI_ERR;
    }

    if (!fj_thread_attached) {
        fj_violation("DetachCurrentThread: thread is not attached");
        return JNI_EDETACHED;
    }

    fj_thread_attached = false;
    return JNI_OK;
}

JavaVM *fj_vm(void)
{
    return (JavaVM *)&fj_vm_value;
}

JNIEnv *fj_env(void)
{
    fj_thread_attached = true;
    return (JNIEnv *)&fj_env_value;
}

jobject fj_this(void)
{
    pthread_mutex_lock(&fj_mutex);
    jobject o = fj_this_object;
    pthread_mutex_unlock(&fj_mutex);

    if (o == NULL) {
        jclass c = fj_class_by_name("com/zoffcc/applications/trifa/MainActivity");
        pthread_mutex_lock(&fj_mutex);

        if (fj_this_object == NULL) {
            fj_this_object = fj_new_object(FJ_PLAIN);
            fj_this_object->clazz = c;
            fj_this_object->global_refs = 1;
        }

        o = fj_this_object;
        pthread_mutex_unlock(&fj_mutex);
    }

    return o;
}

static const struct JNINativeInterface_ fj_functions = {
    .FindClass = fj_FindClass,
    .GetObjectClass = fj_GetObjectClass,
    .GetMethodID = fj_GetMethodID,
    .GetStaticMethodID = fj_GetStaticMethodID,
    .NewGlobalRef = fj_NewGlobalRef,
    .DeleteGlobalRef = fj_DeleteGlobalRef,
    .DeleteLocalRef = fj_DeleteLocalRef,
    .NewObject = fj_NewObject,
    .CallObjectMethod = fj_CallObjectMethod,
    .CallVoidMethod = fj_CallVoidMethod,
    .CallStaticObjectMethod = fj_CallStaticObjectMethod,
    .CallStaticVoidMethod = fj_CallStaticVoidMethod,
    .NewStringUTF = fj_NewStringUTF,
    .GetStringUTFChars = fj_GetStringUTFChars,
    .ReleaseStringUTFChars = fj_ReleaseStringUTFChars,
    .GetArrayLength = fj_GetArrayLength,
    .NewByteArray = fj_NewByteArray,
    .GetByteArrayElements = fj_GetByteArrayElements,
    .ReleaseByteArrayElements = fj_ReleaseByteArrayElements,
    .SetByteArrayRegion = fj_SetByteArrayRegion,
    .NewLongArray = fj_NewLongArray,
    .SetLongArrayRegion = fj_SetLongArrayRegion,
    .NewObjectArray = fj_NewObjectArray,
    .SetObjectArrayElement = fj_SetObjectArrayElement,
    .GetDirectBufferAddress = fj_GetDirectBufferAddress,
    .GetDirectBufferCapacity = fj_GetDirectBufferCapacity,
    .ExceptionCheck = fj_ExceptionCheck,
    .ExceptionClear = fj_ExceptionClear,
    .ExceptionDescribe = fj_ExceptionDescribe,
};

static const struct JNIInvokeInterface_ fj_invoke = {
    .GetEnv = fj_GetEnv,
    .AttachCurrentThread = fj_AttachCurrentThread,
    .DetachCurrentThread = fj_DetachCurrentThread,
};
