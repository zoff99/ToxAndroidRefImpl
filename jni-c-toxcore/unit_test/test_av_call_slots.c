/*
    av_call_slots: stress tests for the "two simultaneous calls" code in
    jni-c-toxcore.c.

    What is covered (one section per group of commits):

      - call slot table                      set_call_slot(), slot_for_friend()
      - incoming video, one buffer per slot  copy_incoming_video_frame*(),
                                             set_JNI_video_buffer_slot(),
                                             toxav_video_receive_frame_*_cb_()
      - incoming audio, one pipe per slot    videocall_audio_*_slot(), Pipe_*()
      - mixing two calls into one playback   process_incoming_videocall_audio_
                                             on_iterate(), per call gain
      - a new call must not flush a call     toxav_call_cb_()
      - JNI environment / exception safety   jni_getenv(), AttachJava(),
                                             android_toxav_callback_*()
      - recursive audio mutex                set_call_slot() called from inside
                                             a Java callback

    This is a "whitebox" group (see test_groups.txt): the generated
    function_av_call_slots.c is #included below, so the tests can look at the
    static state (call_slot_friend, video_in_slot, audio_in_slot, ...) and call
    the static helpers directly.

    The tests are written against the behaviour the commit messages promise,
    not against what the code happens to do. Where a test is a stress test it
    uses a fixed seed, so a failure is reproducible.

    Run them under AddressSanitizer too:  make asan
    Every buffer that the code under test must not touch is surrounded by
    guard bytes, so an overflow fails the test even without ASAN.
*/

#include "harness.h"

#include <signal.h>
#include <unistd.h>

/* =========================================================
 * Things the extracted code needs that are not extracted
 * ========================================================= */

/* toxav.h is not part of the unit test include path */
typedef struct ToxAV ToxAV;
typedef int TOXAV_CALL_COMM_INFO;

/* forward declarations, the real file has them near its top */
static int videocall_audio_pipe_ready(int slot);
void videocall_audio_alloc_peer_buffer();
void videocall_audio_free_peer_buffer();
void videocall_audio_clear_peer_buffer();
void videocall_audio_clear_peer_buffer_slot(int slot);
uint32_t videocall_audio_get_samples_in_buffer_slot(int slot);
uint32_t videocall_audio_get_samples_in_buffer();
uint32_t videocall_audio_any_have_sample_count_in_buffer_count_slot(uint32_t sample_count, int slot);
uint32_t videocall_audio_any_have_sample_count_in_buffer_count(uint32_t sample_count);
void videocall_audio_add_buffer_slot(const int16_t *pcm, uint32_t num_samples, int slot);
void videocall_audio_add_buffer(const int16_t *pcm, uint32_t num_samples);
size_t videocall_audio_read_buffer_slot(uint32_t num_samples, int16_t *ret_buffer, int slot);
size_t videocall_audio_read_buffer(uint32_t num_samples, int16_t *ret_buffer);
uint32_t group_audio_get_samples_in_buffer(uint32_t peernumber);
int process_incoming_videocall_audio_on_iterate(int delta_new, int want_ms_output, int channles, int sample_rate,
                                                int send_empty_buffer);
void change_audio_volume_pcm_null(int16_t *buf, size_t buf_size_bytes);
void change_audio_volume_pcm(int16_t *buf, size_t num_samples);
void Pipe_updateIndex(size_t *index, size_t bytes);
size_t Pipe_getUsed(size_t *_rptr, size_t *_wptr);
size_t Pipe_write(const char* data, size_t bytes, void *_buf, size_t *_rptr, size_t *_wptr);
size_t Pipe_read(char* data, size_t bytes, void * check_buf, void *_buf, size_t *_rptr, size_t *_wptr);
size_t Pipe_getFree(size_t *_rptr, size_t *_wptr);
void Pipe_reset(size_t *_rptr, size_t *_wptr);
JNIEnv *AttachJava();
void android_toxav_callback_audio_receive_frame_pts_cb(uint32_t friend_number, size_t sample_count, uint8_t channels,
                                                       uint32_t sampling_rate, uint64_t pts);

/*
    Out of memory injection: the extracted code gets a calloc() that can be
    told to fail the n-th call. It is only visible inside the #include below.
*/
static int t_calloc_fail_at = 0;   /* 0 = never fail */
static int t_calloc_count = 0;

static void *test_calloc(size_t n, size_t size)
{
    if ((t_calloc_fail_at != 0) && (++t_calloc_count == t_calloc_fail_at))
    {
        return NULL;
    }

    return calloc(n, size);
}

#define calloc test_calloc
#define FUNCTION_FILE_INCLUDED_BY_TEST 1
#include "function_av_call_slots.c"
#undef calloc

/* sizes derived from the real code */
#define PIPE_SAMPLES   ((size_t)GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES)
#define PIPE_BYTES     (PIPE_SAMPLES * 2)
/* one byte of a Pipe is always kept free, so a pipe holds one sample less */
#define PIPE_CAPACITY_SAMPLES (PIPE_SAMPLES - 1)

#define SLOT_FUNC(name) Java_com_zoffcc_applications_trifa_MainActivity_##name

#define set_call_slot(friend, slot) \
    SLOT_FUNC(set_1call_1slot)(jni_mock_env(), NULL, (jlong)(friend), (jint)(slot))
#define set_call_gain(slot, percent) \
    SLOT_FUNC(set_1call_1audio_1play_1gain)(jni_mock_env(), NULL, (jint)(slot), (jint)(percent))
#define set_video_buf_slot(buf, w, h, slot) \
    SLOT_FUNC(set_1JNI_1video_1buffer_1slot)(jni_mock_env(), NULL, (jobject)(buf), (jint)(w), (jint)(h), (jint)(slot))

/* =========================================================
 * Small helpers
 * ========================================================= */

/* deterministic xorshift32, fixed seeds make every failure reproducible */
static uint32_t rng_state = 1;

static void rng_seed(uint32_t s)
{
    rng_state = s ? s : 1;
}

static uint32_t rnd(void)
{
    uint32_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rng_state = x;
    return x;
}

static uint32_t rnd_range(uint32_t lo, uint32_t hi) /* inclusive */
{
    return lo + (rnd() % (hi - lo + 1));
}

/* a hang (deadlock) must fail the run, not block it forever */
static void watchdog_handler(int sig)
{
    (void)sig;
    static const char msg[] = "\n         FAIL watchdog: test did not finish in time (deadlock?)\n";
    ssize_t r = write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    (void)r;
    _exit(2);
}

static void watchdog_arm(unsigned seconds)
{
    signal(SIGALRM, watchdog_handler);
    alarm(seconds);
}

static void watchdog_disarm(void)
{
    alarm(0);
}

/* memory with guard bytes in front and behind, to catch any overflow */
#define GUARD_BYTES 64
#define GUARD_FILL  0xA5

typedef struct
{
    uint8_t *raw;
    uint8_t *data;
    size_t size;
} guarded_t;

static guarded_t guarded_new(size_t size, uint8_t fill)
{
    guarded_t g;
    g.raw = (uint8_t *)malloc(size + 2 * GUARD_BYTES);
    g.data = g.raw + GUARD_BYTES;
    g.size = size;
    memset(g.raw, GUARD_FILL, size + 2 * GUARD_BYTES);
    memset(g.data, fill, size);
    return g;
}

static int guarded_intact(const guarded_t *g)
{
    size_t i;

    for (i = 0; i < GUARD_BYTES; i++)
    {
        if ((g->raw[i] != GUARD_FILL) || (g->data[g->size + i] != GUARD_FILL))
        {
            return 0;
        }
    }

    return 1;
}

static void guarded_free(guarded_t *g)
{
    free(g->raw);
    g->raw = NULL;
    g->data = NULL;
}

static int all_bytes_equal(const uint8_t *p, size_t n, uint8_t v)
{
    size_t i;

    for (i = 0; i < n; i++)
    {
        if (p[i] != v)
        {
            return 0;
        }
    }

    return 1;
}

/* =========================================================
 * JNI mock for this group
 *
 * Own JNIEnv table, so the Java side can be observed in detail:
 * which callbacks were called with which arguments, global reference
 * accounting, pending exceptions.
 * Everything touched from worker threads is atomic.
 * ========================================================= */

#define A_ADD(var, n) __atomic_fetch_add(&(var), (n), __ATOMIC_SEQ_CST)
#define A_GET(var)    __atomic_load_n(&(var), __ATOMIC_SEQ_CST)
#define A_SET(var, v) __atomic_store_n(&(var), (v), __ATOMIC_SEQ_CST)

/* the method ids that the extracted code calls through */
enum
{
    MID_CALL_CB = 0,
    MID_VIDEO,
    MID_VIDEO_PTS,
    MID_H264,
    MID_CALL_STATE,
    MID_BIT_RATE,
    MID_AUDIO,
    MID_AUDIO_PTS,
    MID_CALL_COMM,
    MID_COUNT
};

/* argument layout of each Java callback: L = jlong, I = jint */
static const char *const mid_args[MID_COUNT] =
{
    "LII",      /* call_cb */
    "LLLLLL",   /* video_receive_frame_cb: friend w h ystride ustride vstride */
    "LLLLLLL",  /* ... _pts_cb: + pts */
    "LL",       /* h264: friend buf_size */
    "LI",       /* call_state */
    "LLL",      /* bit_rate_status */
    "LLIL",     /* audio_receive_frame_cb: friend samples channels rate */
    "LLILL",    /* ... _pts_cb: + pts */
    "LLL"       /* call_comm */
};

static char mid_tokens[MID_COUNT];

static int t_mid_calls[MID_COUNT];
static int64_t t_mid_last_args[MID_COUNT][8];
static int t_java_calls_total;
static int t_order_counter;          /* sequence number of the last Java call */
static int t_exception_pending;      /* what ExceptionCheck() reports */
static int t_exception_check_calls;
static int t_exception_describe_calls;
static int t_exception_clear_calls;
static int t_exception_clear_after_call_order;  /* order number of the call that was last cleared */
static int t_newref_calls;
static int t_delref_calls;
static int t_fail_next_newref;

/* a Java callback can do anything, for example call back into JNI */
typedef void (*java_hook_t)(int mid);
static java_hook_t t_java_hook = NULL;

/* the bookkeeping of the mock is touched from several threads */
static pthread_mutex_t t_mock_mutex = PTHREAD_MUTEX_INITIALIZER;

static void t_CallStaticVoidMethod(JNIEnv *env, jclass clazz, jmethodID m, ...)
{
    (void)env;
    (void)clazz;
    int mid = -1;
    int i;

    for (i = 0; i < MID_COUNT; i++)
    {
        if (m == (jmethodID)&mid_tokens[i])
        {
            mid = i;
            break;
        }
    }

    pthread_mutex_lock(&t_mock_mutex);
    A_ADD(t_java_calls_total, 1);
    t_order_counter++;

    if (mid >= 0)
    {
        va_list ap;
        va_start(ap, m);
        const char *kinds = mid_args[mid];
        int a = 0;

        for (; kinds[a] != '\0'; a++)
        {
            if (kinds[a] == 'L')
            {
                t_mid_last_args[mid][a] = (int64_t)va_arg(ap, jlong);
            }
            else
            {
                t_mid_last_args[mid][a] = (int64_t)va_arg(ap, int);
            }
        }

        va_end(ap);
        A_ADD(t_mid_calls[mid], 1);
    }

    pthread_mutex_unlock(&t_mock_mutex);

    java_hook_t hook = __atomic_load_n(&t_java_hook, __ATOMIC_SEQ_CST);

    if (hook != NULL)
    {
        hook(mid);
    }
}

static jboolean t_ExceptionCheck(JNIEnv *env)
{
    (void)env;
    A_ADD(t_exception_check_calls, 1);
    return A_GET(t_exception_pending) ? JNI_TRUE : JNI_FALSE;
}

static void t_ExceptionDescribe(JNIEnv *env)
{
    (void)env;
    A_ADD(t_exception_describe_calls, 1);
}

static void t_ExceptionClear(JNIEnv *env)
{
    (void)env;
    A_ADD(t_exception_clear_calls, 1);
    pthread_mutex_lock(&t_mock_mutex);
    t_exception_clear_after_call_order = t_order_counter;
    pthread_mutex_unlock(&t_mock_mutex);
    A_SET(t_exception_pending, 0);
}

/*
    A "direct ByteBuffer" as the JNI layer sees it. The first two members are
    laid out like MockDirectBuffer.

    refs models the lifetime of the memory: the Java side holds one reference
    (until tbuf_java_release), every NewGlobalRef adds one, every
    DeleteGlobalRef removes one. When the last reference goes away the memory is
    poisoned (and parked, not freed, so that a late write is detected by the
    poison check even without ASAN) - this is what the garbage collector would
    be allowed to do.
*/
#define POISON 0xDD

typedef struct tbuf_s
{
    void *address;
    jlong capacity;
    uint8_t *mem;
    int refs;
    int released;
    struct tbuf_s *next_all;
} tbuf_t;

static tbuf_t *t_all_bufs = NULL;
static pthread_mutex_t t_bufs_mutex = PTHREAD_MUTEX_INITIALIZER;

static tbuf_t *tbuf_new(size_t capacity)
{
    tbuf_t *b = (tbuf_t *)calloc(1, sizeof(*b));
    b->mem = (uint8_t *)calloc(1, capacity ? capacity : 1);
    memset(b->mem, 0x5A, capacity);
    b->address = b->mem;
    b->capacity = (jlong)capacity;
    b->refs = 1;   /* the Java side */

    pthread_mutex_lock(&t_bufs_mutex);
    b->next_all = t_all_bufs;
    t_all_bufs = b;
    pthread_mutex_unlock(&t_bufs_mutex);
    return b;
}

static void tbuf_unref(tbuf_t *b)
{
    pthread_mutex_lock(&t_bufs_mutex);

    if (--b->refs == 0)
    {
        b->released = 1;
        memset(b->mem, POISON, (size_t)b->capacity);
    }

    pthread_mutex_unlock(&t_bufs_mutex);
}

static void tbuf_java_release(tbuf_t *b)
{
    tbuf_unref(b);
}

/* returns the number of buffers whose poison was overwritten after release */
static int tbufs_free_all(int *out_total, int *out_unreleased)
{
    int bad = 0;
    int total = 0;
    int unreleased = 0;
    tbuf_t *b = t_all_bufs;

    while (b != NULL)
    {
        tbuf_t *next = b->next_all;
        total++;

        if (b->released)
        {
            if (!all_bytes_equal(b->mem, (size_t)b->capacity, POISON))
            {
                bad++;
            }
        }
        else
        {
            unreleased++;
        }

        free(b->mem);
        free(b);
        b = next;
    }

    t_all_bufs = NULL;

    if (out_total)
    {
        *out_total = total;
    }

    if (out_unreleased)
    {
        *out_unreleased = unreleased;
    }

    return bad;
}

static void *t_GetDirectBufferAddress(JNIEnv *env, jobject buf)
{
    (void)env;
    return buf ? ((tbuf_t *)buf)->address : NULL;
}

static jlong t_GetDirectBufferCapacity(JNIEnv *env, jobject buf)
{
    (void)env;
    return buf ? ((tbuf_t *)buf)->capacity : -1;
}

static jobject t_NewGlobalRef(JNIEnv *env, jobject obj)
{
    (void)env;
    A_ADD(t_newref_calls, 1);

    if (A_GET(t_fail_next_newref))
    {
        A_SET(t_fail_next_newref, 0);
        return NULL;
    }

    pthread_mutex_lock(&t_bufs_mutex);
    ((tbuf_t *)obj)->refs++;
    pthread_mutex_unlock(&t_bufs_mutex);
    return obj;
}

static void t_DeleteGlobalRef(JNIEnv *env, jobject ref)
{
    (void)env;
    A_ADD(t_delref_calls, 1);
    tbuf_unref((tbuf_t *)ref);
}

static struct JNINativeInterface_ t_table =
{
    .GetDirectBufferAddress = t_GetDirectBufferAddress,
    .GetDirectBufferCapacity = t_GetDirectBufferCapacity,
    .CallStaticVoidMethod = t_CallStaticVoidMethod,
    .ExceptionCheck = t_ExceptionCheck,
    .ExceptionDescribe = t_ExceptionDescribe,
    .ExceptionClear = t_ExceptionClear,
    .NewGlobalRef = t_NewGlobalRef,
    .DeleteGlobalRef = t_DeleteGlobalRef,
};

static JNIEnv t_env = &t_table;

/* ---- a fake JavaVM for jni_getenv() ---- */

static jint t_vm_getenv_result = JNI_OK;
static JNIEnv *t_vm_getenv_env = NULL;       /* what GetEnv hands out on JNI_OK */
static jint t_vm_attach_result = JNI_OK;
static JNIEnv *t_vm_attach_env = NULL;       /* what AttachCurrentThread hands out */
static int t_vm_getenv_calls;
static int t_vm_attach_calls;
static jint t_vm_last_version;

static jint t_vm_GetEnv(JavaVM *vm, void **penv, jint version)
{
    (void)vm;
    t_vm_getenv_calls++;
    t_vm_last_version = version;

    if (t_vm_getenv_result == JNI_OK)
    {
        *penv = t_vm_getenv_env;
    }

    /* on failure *penv is left alone, exactly like the real JVM */
    return t_vm_getenv_result;
}

static jint t_vm_AttachCurrentThread(JavaVM *vm, jni_attach_env_arg_t penv, void *args)
{
    (void)vm;
    (void)args;
    t_vm_attach_calls++;

    if (t_vm_attach_result == JNI_OK)
    {
        *penv = t_vm_attach_env;
    }

    return t_vm_attach_result;
}

static struct JNIInvokeInterface_ t_vm_table =
{
    .GetEnv = t_vm_GetEnv,
    .AttachCurrentThread = t_vm_AttachCurrentThread,
};

static JavaVM t_vm = &t_vm_table;

/* =========================================================
 * Common reset
 * ========================================================= */

static int g_mutex_inited = 0;

/*
    Initialize the audio mutex exactly like create_tox() does: recursive.
*/
static void av_mutex_init_recursive(void)
{
    pthread_mutexattr_t attr;

    if (g_mutex_inited)
    {
        pthread_mutex_destroy(&group_audio___mutex);
    }

    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&group_audio___mutex, &attr);
    pthread_mutexattr_destroy(&attr);
    g_mutex_inited = 1;
}

static void av_reset(void)
{
    int i;

    jni_mock_reset();
    tox_mock_reset();

    /* the previous test may have left buffers and pipes behind */
    videocall_audio_free_peer_buffer();

    for (i = 0; i < JNI_MAX_CALLS; i++)
    {
        call_slot_friend[i] = -1;
        audio_in_slot[i].last_pts = 0;
        audio_in_slot[i].sample_rate = 48000;
        audio_in_slot[i].channels = 1;
        audio_in_slot[i].friend_number = -1;
        audio_in_slot[i].play_gain_percent = 100;

        video_in_slot[i].buf = NULL;
        video_in_slot[i].size = 0;
        video_in_slot[i].width = 0;
        video_in_slot[i].height = 0;

        /* the references of an earlier test are owned by that test */
        video_in_slot_ref[i] = NULL;
    }

    video_buffer_1 = NULL;
    video_buffer_1_u = NULL;
    video_buffer_1_v = NULL;
    video_buffer_1_size = 0;
    video_buffer_1_width = 0;
    video_buffer_1_height = 0;
    video_buffer_1_y_size = 0;
    video_buffer_1_u_size = 0;
    video_buffer_1_v_size = 0;

    audio_buffer_pcm_2 = NULL;
    audio_buffer_pcm_2_size = 0;
    audio_play_volume_percent_c = 100;      /* do not touch the PCM in the volume stage */
    volumeMultiplier = 1.0f;

    global_group_audio_acitve_num = -1;
    global_videocall_audio_acitve_num = -1;
    global_videocall_audio_sample_rate = 48000;
    global_videocall_audio_channels = 1;
    global_call_audio_last_pts = 0;

    memset(t_mid_calls, 0, sizeof(t_mid_calls));
    memset(t_mid_last_args, 0, sizeof(t_mid_last_args));
    A_SET(t_java_calls_total, 0);
    t_order_counter = 0;
    t_exception_pending = 0;
    t_exception_check_calls = 0;
    t_exception_describe_calls = 0;
    t_exception_clear_calls = 0;
    t_exception_clear_after_call_order = -1;
    A_SET(t_newref_calls, 0);
    A_SET(t_delref_calls, 0);
    A_SET(t_fail_next_newref, 0);
    t_java_hook = NULL;
    t_calloc_fail_at = 0;
    t_calloc_count = 0;

    t_vm_getenv_result = JNI_OK;
    t_vm_getenv_env = &t_env;
    t_vm_attach_result = JNI_OK;
    t_vm_attach_env = &t_env;
    t_vm_getenv_calls = 0;
    t_vm_attach_calls = 0;
    t_vm_last_version = 0;
    cachedJVM = NULL;

    mock_jni_env_ptr = &t_env;
    MainActivity = (jclass)0x1111;

    /* every method id is a distinct address, the mock maps it back to MID_* */
    android_toxav_callback_call_cb_method = (jmethodID)&mid_tokens[MID_CALL_CB];
    android_toxav_callback_video_receive_frame_cb_method = (jmethodID)&mid_tokens[MID_VIDEO];
    android_toxav_callback_video_receive_frame_pts_cb_method = (jmethodID)&mid_tokens[MID_VIDEO_PTS];
    android_toxav_callback_video_receive_frame_h264_cb_method = (jmethodID)&mid_tokens[MID_H264];
    android_toxav_callback_call_state_cb_method = (jmethodID)&mid_tokens[MID_CALL_STATE];
    android_toxav_callback_bit_rate_status_cb_method = (jmethodID)&mid_tokens[MID_BIT_RATE];
    android_toxav_callback_audio_receive_frame_cb_method = (jmethodID)&mid_tokens[MID_AUDIO];
    android_toxav_callback_audio_receive_frame_pts_cb_method = (jmethodID)&mid_tokens[MID_AUDIO_PTS];
    android_toxav_callback_call_comm_cb_method = (jmethodID)&mid_tokens[MID_CALL_COMM];

    av_mutex_init_recursive();
}

/* leave nothing behind that the next group of tests could trip over */
static void av_cleanup(void)
{
    int i;

    for (i = 0; i < JNI_MAX_CALLS; i++)
    {
        video_in_slot[i].buf = NULL;
        video_in_slot[i].size = 0;
        video_in_slot_ref[i] = NULL;
    }

    video_buffer_1 = NULL;
    video_buffer_1_u = NULL;
    video_buffer_1_v = NULL;
    audio_buffer_pcm_2 = NULL;
    audio_buffer_pcm_2_size = 0;
    videocall_audio_free_peer_buffer();
    A_SET(t_fail_next_newref, 0);
    t_java_hook = NULL;
    t_calloc_fail_at = 0;
    cachedJVM = NULL;
    mock_jni_env_ptr = NULL;
    MainActivity = NULL;
}

/* give a slot a buffer through the real JNI entry point and drop the Java reference */
static tbuf_t *attach_video_buffer(int slot, size_t capacity, int w, int h)
{
    tbuf_t *b = tbuf_new(capacity);
    jlong ret = set_video_buf_slot(b, w, h, slot);
    (void)ret;
    tbuf_java_release(b);   /* from now on only the native global reference keeps it alive */
    return b;
}

/* one decoded frame, planes sized exactly like the code will read them */
typedef struct
{
    uint8_t *y;
    uint8_t *u;
    uint8_t *v;
    size_t ylen;
    size_t ulen;
    size_t vlen;
} frame_t;

static int64_t i64_abs(int64_t v)
{
    return v < 0 ? -v : v;
}

static int64_t eff_stride(int32_t stride, int64_t min_value)
{
    int64_t s = i64_abs((int64_t)stride);
    return s < min_value ? min_value : s;
}

/* y=0x10.. u=0x40.. v=0x70.. patterns that never equal POISON or the 0x5A prefill */
static frame_t frame_new(uint16_t w, uint16_t h, int32_t ys, int32_t us, int32_t vs, uint8_t base)
{
    frame_t f;
    size_t i;
    f.ylen = (size_t)(eff_stride(ys, w) * (int64_t)h);
    f.ulen = (size_t)(eff_stride(us, w / 2) * (int64_t)(h / 2));
    f.vlen = (size_t)(eff_stride(vs, w / 2) * (int64_t)(h / 2));
    /* malloc(0) may return NULL, the code must treat NULL planes as "no frame" anyway */
    f.y = (uint8_t *)malloc(f.ylen ? f.ylen : 1);
    f.u = (uint8_t *)malloc(f.ulen ? f.ulen : 1);
    f.v = (uint8_t *)malloc(f.vlen ? f.vlen : 1);

    for (i = 0; i < f.ylen; i++)
    {
        f.y[i] = (uint8_t)(0x10 + ((base + i * 7) % 0x30));
    }

    for (i = 0; i < f.ulen; i++)
    {
        f.u[i] = (uint8_t)(0x40 + ((base + i * 11) % 0x30));
    }

    for (i = 0; i < f.vlen; i++)
    {
        f.v[i] = (uint8_t)(0x70 + ((base + i * 13) % 0x0f));
    }

    return f;
}

/* a frame of one single byte value in all planes, for "which buffer did it land in" checks */
static frame_t frame_solid(uint16_t w, uint16_t h, uint8_t value)
{
    frame_t f = frame_new(w, h, w, w / 2, w / 2, 0);
    memset(f.y, value, f.ylen);
    memset(f.u, value, f.ulen);
    memset(f.v, value, f.vlen);
    return f;
}

static void frame_free(frame_t *f)
{
    free(f->y);
    free(f->u);
    free(f->v);
}

static size_t frame_total(const frame_t *f)
{
    return f->ylen + f->ulen + f->vlen;
}

/* the PCM that the audio tests feed: sample k of stream s */
static int16_t pcm_value(uint32_t stream, uint32_t k)
{
    return (int16_t)(((stream * 7919u) + k * 31u) % 20001u) - 10000;
}

static void pcm_fill(int16_t *dst, uint32_t stream, uint32_t first, uint32_t count)
{
    uint32_t i;

    for (i = 0; i < count; i++)
    {
        dst[i] = pcm_value(stream, first + i);
    }
}

/* feed audio the way toxav does it */
static void feed_audio(uint32_t friend_number, const int16_t *pcm, size_t samples, uint64_t pts)
{
    toxav_audio_receive_frame_pts_cb_(NULL, friend_number, pcm, samples, 1, 48000, NULL, pts);
}

/* give the playback side a buffer (what Java does with set_JNI_audio_buffer2) */
static guarded_t g_play;

static void play_buffer_new(size_t samples)
{
    g_play = guarded_new(samples * 2, 0x77);
    audio_buffer_pcm_2 = g_play.data;
    audio_buffer_pcm_2_size = (long)(samples * 2);
}

static void play_buffer_free(void)
{
    audio_buffer_pcm_2 = NULL;
    audio_buffer_pcm_2_size = 0;
    guarded_free(&g_play);
}

/* pipe positions must always stay inside the ring */
static int pipes_consistent(void)
{
    int slot;

    if (global_group_audio_peerbuffers_buffer == NULL)
    {
        return 1;
    }

    for (slot = 0; slot < JNI_MAX_CALLS; slot++)
    {
        size_t r = global_group_audio_peerbuffers_buffer_start_pos[slot];
        size_t w = global_group_audio_peerbuffers_buffer_end_pos[slot];

        if ((r >= PIPE_BYTES) || (w >= PIPE_BYTES))
        {
            return 0;
        }

        if (Pipe_getUsed(&global_group_audio_peerbuffers_buffer_start_pos[slot],
                         &global_group_audio_peerbuffers_buffer_end_pos[slot]) > (PIPE_BYTES - 1))
        {
            return 0;
        }
    }

    return 1;
}

/* =========================================================
 * 1. call slot table
 *    ba39a69 add friend number to call slot table
 *    f263cf5 keep the call slot table consistent
 * ========================================================= */

static void t_slot_unknown_friend_defaults_to_slot0(void)
{
    TEST_BEGIN("t_slot_unknown_friend_defaults_to_slot0");
    av_reset();

    TEST_EQUAL_LONG(0, slot_for_friend(0));
    TEST_EQUAL_LONG(0, slot_for_friend(1));
    TEST_EQUAL_LONG(0, slot_for_friend(12345));
    TEST_EQUAL_LONG(0, slot_for_friend(0x7ffffffeu));

    NOTE("empty table: every friend is slot 0 (old single call behaviour)");
    TEST_END();
}

static void t_slot_assign_and_lookup(void)
{
    TEST_BEGIN("t_slot_assign_and_lookup");
    av_reset();

    set_call_slot(7, 1);
    set_call_slot(3, 0);

    TEST_EQUAL_LONG(3, call_slot_friend[0]);
    TEST_EQUAL_LONG(7, call_slot_friend[1]);
    TEST_EQUAL_LONG(1, slot_for_friend(7));
    TEST_EQUAL_LONG(0, slot_for_friend(3));
    TEST_EQUAL_LONG(0, slot_for_friend(99));   /* unknown friend */

    TEST_END();
}

static void t_slot_friend_never_owns_two_slots(void)
{
    TEST_BEGIN("t_slot_friend_never_owns_two_slots");
    av_reset();

    set_call_slot(7, 1);
    set_call_slot(7, 0);       /* the same friend moves to the other slot */

    TEST_EQUAL_LONG(7, call_slot_friend[0]);
    TEST_EQUAL_LONG(-1, call_slot_friend[1]);

    set_call_slot(7, 1);
    TEST_EQUAL_LONG(-1, call_slot_friend[0]);
    TEST_EQUAL_LONG(7, call_slot_friend[1]);

    TEST_END();
}

static void t_slot_new_friend_replaces_occupant(void)
{
    TEST_BEGIN("t_slot_new_friend_replaces_occupant");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    set_call_slot(3, 0);
    set_call_slot(4, 1);

    int16_t pcm[100];
    pcm_fill(pcm, 1, 0, 100);
    videocall_audio_add_buffer_slot(pcm, 100, 0);
    videocall_audio_add_buffer_slot(pcm, 100, 1);

    set_call_slot(9, 0);       /* a new call takes over slot 0 */

    TEST_EQUAL_LONG(9, call_slot_friend[0]);
    TEST_EQUAL_LONG(4, call_slot_friend[1]);
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));   /* new call starts with an empty pipe */
    TEST_EQUAL_LONG(100, videocall_audio_get_samples_in_buffer_slot(1)); /* the other call is not touched */

    TEST_END();
}

static void t_slot_reassigning_same_friend_keeps_audio(void)
{
    TEST_BEGIN("t_slot_reassigning_same_friend_keeps_audio");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    set_call_slot(5, 0);

    int16_t pcm[100];
    pcm_fill(pcm, 2, 0, 100);
    videocall_audio_add_buffer_slot(pcm, 100, 0);

    set_call_slot(5, 0);       /* Java tells us the same thing again */
    TEST_EQUAL_LONG(100, videocall_audio_get_samples_in_buffer_slot(0));

    TEST_END();
}

static void t_slot_moving_friend_clears_the_pipe_it_left(void)
{
    TEST_BEGIN("t_slot_moving_friend_clears_the_pipe_it_left");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    set_call_slot(5, 1);

    int16_t pcm[100];
    pcm_fill(pcm, 3, 0, 100);
    videocall_audio_add_buffer_slot(pcm, 100, 1);

    set_call_slot(5, 0);

    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(1));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));

    TEST_END();
}

static void t_slot_remove_frees_slot_and_resets_state(void)
{
    TEST_BEGIN("t_slot_remove_frees_slot_and_resets_state");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    set_call_slot(7, 0);
    set_call_slot(8, 1);
    set_call_gain(0, 20);
    set_call_gain(1, 30);
    audio_in_slot[0].last_pts = 999;
    global_videocall_audio_acitve_num = 7;

    int16_t pcm[100];
    pcm_fill(pcm, 4, 0, 100);
    videocall_audio_add_buffer_slot(pcm, 100, 0);
    videocall_audio_add_buffer_slot(pcm, 100, 1);

    set_call_slot(7, -1);      /* call 7 ended */

    TEST_EQUAL_LONG(-1, call_slot_friend[0]);
    TEST_EQUAL_LONG(8, call_slot_friend[1]);
    TEST_EQUAL_LONG(-1, audio_in_slot[0].friend_number);
    TEST_EQUAL_LONG(0, (long)audio_in_slot[0].last_pts);
    TEST_EQUAL_LONG(100, audio_in_slot[0].play_gain_percent);       /* a muted call must not leave the slot muted */
    TEST_EQUAL_LONG(-1, global_videocall_audio_acitve_num);         /* old single call alias */
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));

    /* the call that is still running is untouched */
    TEST_EQUAL_LONG(30, audio_in_slot[1].play_gain_percent);
    TEST_EQUAL_LONG(8, audio_in_slot[1].friend_number);
    TEST_EQUAL_LONG(100, videocall_audio_get_samples_in_buffer_slot(1));

    TEST_END();
}

static void t_slot_remove_of_slot1_leaves_slot0_alias_alone(void)
{
    TEST_BEGIN("t_slot_remove_of_slot1_leaves_slot0_alias_alone");
    av_reset();

    set_call_slot(7, 0);
    set_call_slot(8, 1);
    global_videocall_audio_acitve_num = 7;

    set_call_slot(8, -1);

    TEST_EQUAL_LONG(7, global_videocall_audio_acitve_num);
    TEST_EQUAL_LONG(7, call_slot_friend[0]);
    TEST_EQUAL_LONG(-1, call_slot_friend[1]);

    TEST_END();
}

static void t_slot_remove_unknown_friend_is_noop(void)
{
    TEST_BEGIN("t_slot_remove_unknown_friend_is_noop");
    av_reset();

    set_call_slot(7, 0);
    set_call_gain(0, 40);
    global_videocall_audio_acitve_num = 7;

    set_call_slot(1234, -1);

    TEST_EQUAL_LONG(7, call_slot_friend[0]);
    TEST_EQUAL_LONG(40, audio_in_slot[0].play_gain_percent);
    TEST_EQUAL_LONG(7, global_videocall_audio_acitve_num);

    TEST_END();
}

static void t_slot_invalid_arguments_are_ignored(void)
{
    TEST_BEGIN("t_slot_invalid_arguments_are_ignored");
    av_reset();

    set_call_slot(3, 0);
    set_call_slot(4, 1);

    /* bad slot numbers */
    set_call_slot(3, 2);
    set_call_slot(3, -2);
    set_call_slot(3, 100);
    set_call_slot(3, INT_MIN);
    set_call_slot(3, INT_MAX);

    /* friend numbers that are not a uint32 */
    set_call_slot(-1, 0);
    set_call_slot(-1, -1);
    set_call_slot(INT64_MIN, 1);
    set_call_slot(0x100000000LL, 0);
    set_call_slot(INT64_MAX, 1);
    set_call_slot(0x100000000LL, -1);

    TEST_EQUAL_LONG(3, call_slot_friend[0]);
    TEST_EQUAL_LONG(4, call_slot_friend[1]);

    TEST_END();
}

static void t_slot_large_friend_numbers_do_not_break_the_table(void)
{
    TEST_BEGIN("t_slot_large_friend_numbers_do_not_break_the_table");
    av_reset();

    set_call_slot(3, 0);
    /* valid uint32 values with the top bit set, stored in an int32 table */
    set_call_slot(0x80000000LL, 1);
    set_call_slot(0xFFFFFFFELL, 1);

    NOTE("no crash, slot 0 untouched, lookups stay inside 0..1");
    TEST_EQUAL_LONG(3, call_slot_friend[0]);
    TEST_ASSERT(slot_for_friend(0x80000000u) >= 0 && slot_for_friend(0x80000000u) < JNI_MAX_CALLS);
    TEST_ASSERT(slot_for_friend(0xFFFFFFFFu) >= 0 && slot_for_friend(0xFFFFFFFFu) < JNI_MAX_CALLS);

    TEST_END();
}

static void t_slot_gain_bounds(void)
{
    TEST_BEGIN("t_slot_gain_bounds");
    av_reset();

    set_call_gain(0, 50);
    TEST_EQUAL_LONG(50, audio_in_slot[0].play_gain_percent);

    set_call_gain(-1, 10);
    set_call_gain(2, 10);
    set_call_gain(INT_MAX, 10);
    set_call_gain(0, -1);
    set_call_gain(0, 101);
    set_call_gain(0, INT_MIN);
    set_call_gain(0, INT_MAX);
    TEST_EQUAL_LONG(50, audio_in_slot[0].play_gain_percent);
    TEST_EQUAL_LONG(100, audio_in_slot[1].play_gain_percent);

    set_call_gain(0, 0);
    set_call_gain(1, 100);
    TEST_EQUAL_LONG(0, audio_in_slot[0].play_gain_percent);
    TEST_EQUAL_LONG(100, audio_in_slot[1].play_gain_percent);

    TEST_END();
}

/*
    Random sequences of assign / move / remove against a tiny reference model.
    The invariants: a friend is in at most one slot, the table always matches
    the model, slot_for_friend() agrees with the model.
*/
static void t_slot_random_operations_match_model(void)
{
    TEST_BEGIN("t_slot_random_operations_match_model");
    av_reset();
    videocall_audio_alloc_peer_buffer();
    rng_seed(0x51075107u);

    int32_t model[JNI_MAX_CALLS] = { -1, -1 };
    int errors = 0;
    int step;
    static const int friends[] = { 0, 1, 2, 3, 10, 11 };

    for (step = 0; step < 200000; step++)
    {
        const int32_t f = friends[rnd() % 6];
        const int slot = (int)(rnd() % 3) - 1;     /* -1, 0, 1 */

        set_call_slot(f, slot);

        if (slot >= 0)
        {
            int i;

            for (i = 0; i < JNI_MAX_CALLS; i++)
            {
                if ((i != slot) && (model[i] == f))
                {
                    model[i] = -1;
                }
            }

            model[slot] = f;
        }
        else
        {
            int i;

            for (i = 0; i < JNI_MAX_CALLS; i++)
            {
                if (model[i] == f)
                {
                    model[i] = -1;
                }
            }
        }

        if ((call_slot_friend[0] != model[0]) || (call_slot_friend[1] != model[1]))
        {
            errors++;
        }

        if ((model[0] >= 0) && (model[0] == model[1]))
        {
            errors++;   /* one friend in two slots */
        }

        const int32_t probe = friends[rnd() % 6];
        int expect = 0;

        if (model[0] == probe)
        {
            expect = 0;
        }
        else if (model[1] == probe)
        {
            expect = 1;
        }

        if (slot_for_friend((uint32_t)probe) != expect)
        {
            errors++;
        }
    }

    TEST_EQUAL_LONG(0, errors);
    TEST_END();
}

/* =========================================================
 * 2. incoming video, one buffer per call slot
 *    e25248a share one incoming video copy helper
 *    67cdee1 incoming video buffer per call slot
 *    8cda576 write incoming video into the caller's slot
 *    3f2b374 harden the incoming video frame size math
 *    bae27c5 make the video slot buffer swap crash safe
 * ========================================================= */

/* the three planes laid out the way the helper must write them */
static int video_planes_at(const uint8_t *dst, const frame_t *f)
{
    return (memcmp(dst, f->y, f->ylen) == 0) &&
           (memcmp(dst + f->ylen, f->u, f->ulen) == 0) &&
           (memcmp(dst + f->ylen + f->ulen, f->v, f->vlen) == 0);
}

static void t_video_copy_exact_fit(void)
{
    TEST_BEGIN("t_video_copy_exact_fit");
    av_reset();

    frame_t f = frame_new(64, 48, 64, 32, 32, 1);
    guarded_t dst = guarded_new(frame_total(&f), 0x5A);

    TEST_EQUAL_SIZE(64 * 48 + 2 * 32 * 24, frame_total(&f));
    copy_incoming_video_frame(dst.data, (long)dst.size, 64, 48, f.y, f.u, f.v, 64, 32, 32);

    TEST_ASSERT(video_planes_at(dst.data, &f));
    TEST_ASSERT(guarded_intact(&dst));

    guarded_free(&dst);
    frame_free(&f);
    TEST_END();
}

static void t_video_copy_one_byte_short_clears_and_does_not_overflow(void)
{
    TEST_BEGIN("t_video_copy_one_byte_short_clears_and_does_not_overflow");
    av_reset();

    frame_t f = frame_new(64, 48, 64, 32, 32, 2);
    guarded_t dst = guarded_new(frame_total(&f) - 1, 0x5A);

    copy_incoming_video_frame(dst.data, (long)dst.size, 64, 48, f.y, f.u, f.v, 64, 32, 32);

    NOTE("a frame that does not fit blanks the buffer, nothing is written past it");
    TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0));
    TEST_ASSERT(guarded_intact(&dst));

    guarded_free(&dst);
    frame_free(&f);
    TEST_END();
}

static void t_video_copy_one_byte_more_than_needed(void)
{
    TEST_BEGIN("t_video_copy_one_byte_more_than_needed");
    av_reset();

    frame_t f = frame_new(64, 48, 64, 32, 32, 3);
    guarded_t dst = guarded_new(frame_total(&f) + 1, 0x5A);

    copy_incoming_video_frame(dst.data, (long)dst.size, 64, 48, f.y, f.u, f.v, 64, 32, 32);

    TEST_ASSERT(video_planes_at(dst.data, &f));
    TEST_EQUAL_LONG(0x5A, dst.data[dst.size - 1]);   /* the spare byte is left alone */
    TEST_ASSERT(guarded_intact(&dst));

    guarded_free(&dst);
    frame_free(&f);
    TEST_END();
}

static void t_video_copy_strides_larger_than_width(void)
{
    TEST_BEGIN("t_video_copy_strides_larger_than_width");
    av_reset();

    /* decoders pad lines: ystride 80 for a 64 pixel wide frame */
    frame_t f = frame_new(64, 48, 80, 40, 40, 4);
    TEST_EQUAL_SIZE(80 * 48 + 2 * 40 * 24, frame_total(&f));

    guarded_t dst = guarded_new(frame_total(&f), 0x5A);
    copy_incoming_video_frame(dst.data, (long)dst.size, 64, 48, f.y, f.u, f.v, 80, 40, 40);
    TEST_ASSERT(video_planes_at(dst.data, &f));
    TEST_ASSERT(guarded_intact(&dst));
    guarded_free(&dst);

    /* the padded frame needs more room than the unpadded one */
    dst = guarded_new(frame_total(&f) - 1, 0x5A);
    copy_incoming_video_frame(dst.data, (long)dst.size, 64, 48, f.y, f.u, f.v, 80, 40, 40);
    TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0));
    TEST_ASSERT(guarded_intact(&dst));
    guarded_free(&dst);

    frame_free(&f);
    TEST_END();
}

static void t_video_copy_negative_strides_use_the_absolute_value(void)
{
    TEST_BEGIN("t_video_copy_negative_strides_use_the_absolute_value");
    av_reset();

    frame_t f = frame_new(64, 48, -80, -40, -40, 5);
    guarded_t dst = guarded_new(frame_total(&f), 0x5A);

    copy_incoming_video_frame(dst.data, (long)dst.size, 64, 48, f.y, f.u, f.v, -80, -40, -40);

    TEST_EQUAL_SIZE(80 * 48 + 2 * 40 * 24, frame_total(&f));
    TEST_ASSERT(video_planes_at(dst.data, &f));
    TEST_ASSERT(guarded_intact(&dst));

    guarded_free(&dst);
    frame_free(&f);
    TEST_END();
}

static void t_video_copy_odd_dimensions(void)
{
    TEST_BEGIN("t_video_copy_odd_dimensions");
    av_reset();

    frame_t f = frame_new(63, 47, 63, 32, 32, 6);
    guarded_t dst = guarded_new(frame_total(&f), 0x5A);

    copy_incoming_video_frame(dst.data, (long)dst.size, 63, 47, f.y, f.u, f.v, 63, 32, 32);

    TEST_ASSERT(video_planes_at(dst.data, &f));
    TEST_ASSERT(guarded_intact(&dst));

    guarded_free(&dst);
    frame_free(&f);
    TEST_END();
}

/*
    The strides come from the network. None of these may make the helper
    copy (or even allocate) gigabytes: it must refuse the frame and leave the
    destination exactly as it was.
*/
static void t_video_copy_extreme_strides_are_rejected(void)
{
    TEST_BEGIN("t_video_copy_extreme_strides_are_rejected");
    av_reset();

    static const int32_t bad[] = { INT32_MIN, INT32_MIN + 1, INT32_MAX, 65537, -65537, 1000000, -1000000 };
    const size_t n_bad = sizeof(bad) / sizeof(bad[0]);
    size_t k;
    int plane;
    int moved = 0;

    /* one byte planes: any read of a real frame would run into the heap guard */
    uint8_t *y = (uint8_t *)malloc(1);
    uint8_t *u = (uint8_t *)malloc(1);
    uint8_t *v = (uint8_t *)malloc(1);
    y[0] = u[0] = v[0] = 1;

    for (k = 0; k < n_bad; k++)
    {
        for (plane = 0; plane < 3; plane++)
        {
            int32_t s[3] = { 16, 8, 8 };
            s[plane] = bad[k];

            guarded_t dst = guarded_new(4096, 0x5A);
            copy_incoming_video_frame(dst.data, (long)dst.size, 16, 16, y, u, v, s[0], s[1], s[2]);

            if (!all_bytes_equal(dst.data, dst.size, 0x5A) || !guarded_intact(&dst))
            {
                moved++;
            }

            guarded_free(&dst);
        }
    }

    TEST_EQUAL_LONG(0, moved);

    free(y);
    free(u);
    free(v);
    TEST_END();
}

static void t_video_copy_stride_65536_is_the_last_accepted_value(void)
{
    TEST_BEGIN("t_video_copy_stride_65536_is_the_last_accepted_value");
    av_reset();

    uint8_t one[1] = { 1 };

    /* accepted, but the frame is far bigger than the buffer: blanked, not copied */
    guarded_t dst = guarded_new(4096, 0x5A);
    copy_incoming_video_frame(dst.data, (long)dst.size, 16, 16, one, one, one, 65536, 8, 8);
    TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0));
    TEST_ASSERT(guarded_intact(&dst));
    guarded_free(&dst);

    /* one more is refused: buffer untouched */
    dst = guarded_new(4096, 0x5A);
    copy_incoming_video_frame(dst.data, (long)dst.size, 16, 16, one, one, one, 65537, 8, 8);
    TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0x5A));
    guarded_free(&dst);

    TEST_END();
}

static void t_video_copy_dimension_limits(void)
{
    TEST_BEGIN("t_video_copy_dimension_limits");
    av_reset();

    uint8_t one[1] = { 1 };
    guarded_t dst;

    /* 8192 x 8192 is the biggest accepted frame; with a small buffer it is blanked */
    dst = guarded_new(4096, 0x5A);
    copy_incoming_video_frame(dst.data, (long)dst.size, 8192, 8192, one, one, one, 8192, 4096, 4096);
    TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0));
    TEST_ASSERT(guarded_intact(&dst));
    guarded_free(&dst);

    /* anything bigger is refused and the buffer is not even blanked */
    static const uint16_t big[] = { 8193, 9000, 32768, 65535 };
    size_t i;

    for (i = 0; i < sizeof(big) / sizeof(big[0]); i++)
    {
        dst = guarded_new(4096, 0x5A);
        copy_incoming_video_frame(dst.data, (long)dst.size, big[i], 16, one, one, one, 16, 8, 8);
        TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0x5A));
        copy_incoming_video_frame(dst.data, (long)dst.size, 16, big[i], one, one, one, 16, 8, 8);
        TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0x5A));
        TEST_ASSERT(guarded_intact(&dst));
        guarded_free(&dst);
    }

    /* an empty frame does nothing */
    dst = guarded_new(4096, 0x5A);
    copy_incoming_video_frame(dst.data, (long)dst.size, 0, 16, one, one, one, 16, 8, 8);
    copy_incoming_video_frame(dst.data, (long)dst.size, 16, 0, one, one, one, 16, 8, 8);
    TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0x5A));
    guarded_free(&dst);

    TEST_END();
}

static void t_video_copy_null_arguments(void)
{
    TEST_BEGIN("t_video_copy_null_arguments");
    av_reset();

    frame_t f = frame_new(16, 16, 16, 8, 8, 7);
    guarded_t dst = guarded_new(512, 0x5A);

    copy_incoming_video_frame(NULL, 512, 16, 16, f.y, f.u, f.v, 16, 8, 8);
    copy_incoming_video_frame(dst.data, 512, 16, 16, NULL, f.u, f.v, 16, 8, 8);
    copy_incoming_video_frame(dst.data, 512, 16, 16, f.y, NULL, f.v, 16, 8, 8);
    copy_incoming_video_frame(dst.data, 512, 16, 16, f.y, f.u, NULL, 16, 8, 8);
    copy_incoming_video_frame(dst.data, 0, 16, 16, f.y, f.u, f.v, 16, 8, 8);
    copy_incoming_video_frame(dst.data, -1, 16, 16, f.y, f.u, f.v, 16, 8, 8);
    copy_incoming_video_frame(dst.data, LONG_MIN, 16, 16, f.y, f.u, f.v, 16, 8, 8);

    TEST_ASSERT(all_bytes_equal(dst.data, dst.size, 0x5A));
    TEST_ASSERT(guarded_intact(&dst));

    guarded_free(&dst);
    frame_free(&f);
    TEST_END();
}

/*
    Property test: for random sizes, strides and buffer sizes around the exact
    fit, the helper does one of exactly three things - refuse (buffer
    untouched), blank the buffer, or copy the planes - and never writes outside
    the buffer. Source planes are allocated with the exact size the code is
    allowed to read, so an over-read is a heap error under ASAN.
*/
static void t_video_copy_fuzz_against_model(void)
{
    TEST_BEGIN("t_video_copy_fuzz_against_model");
    av_reset();
    rng_seed(0xC0FFEE11u);

    int errors = 0;
    int first_bad = -1;
    int n_refused = 0, n_blanked = 0, n_copied = 0;
    int it;

    for (it = 0; it < 12000; it++)
    {
        uint16_t w = (uint16_t)rnd_range(0, 200);
        uint16_t h = (uint16_t)rnd_range(0, 200);

        if ((rnd() % 40) == 0)
        {
            static const uint16_t special[] = { 8192, 8193, 65535, 1, 2, 3 };
            w = special[rnd() % 6];
        }

        if ((rnd() % 40) == 0)
        {
            static const uint16_t special[] = { 8192, 8193, 65535, 1, 2, 3 };
            h = special[rnd() % 6];
        }

        /* huge dimensions are only interesting for the limit check, keep the
         * other side small so the test does not allocate hundreds of MB */
        if ((w > 200) && (h > 16))
        {
            h = (uint16_t)rnd_range(0, 16);
        }

        if ((h > 200) && (w > 16))
        {
            w = (uint16_t)rnd_range(0, 16);
        }

        int32_t st[3];
        int p;

        for (p = 0; p < 3; p++)
        {
            const int32_t base = (p == 0) ? (int32_t)w : (int32_t)(w / 2);

            switch (rnd() % 7)
            {
                case 0:  st[p] = base; break;
                case 1:  st[p] = base + (int32_t)rnd_range(0, 64); break;
                case 2:  st[p] = -(base + (int32_t)rnd_range(0, 64)); break;
                case 3:  st[p] = (int32_t)rnd_range(0, 400); break;
                case 4:  st[p] = -(int32_t)rnd_range(0, 400); break;
                case 5:
                {
                    static const int32_t sp[] = { INT32_MIN, INT32_MAX, 65536, -65536, 65537, -65537, 0 };
                    st[p] = sp[rnd() % 7];
                    break;
                }
                default: st[p] = base; break;
            }
        }

        /* the model: what SHOULD happen, derived from the documented limits */
        const int64_t ys = eff_stride(st[0], w);
        const int64_t us = eff_stride(st[1], w / 2);
        const int64_t vs = eff_stride(st[2], w / 2);
        const int plausible = (w != 0) && (h != 0) && (w <= 8192) && (h <= 8192) &&
                              (ys <= 65536) && (us <= 65536) && (vs <= 65536);
        const int64_t total = plausible ? (ys * h + us * (h / 2) + vs * (h / 2)) : 0;

        size_t dst_size;

        if (plausible)
        {
            static const int delta[] = { -2, -1, 0, 0, 0, 1, 2 };
            const int64_t d = (rnd() % 4 == 0) ? (int64_t)rnd_range(0, 100) : delta[rnd() % 7];
            int64_t s = total + d;
            dst_size = (size_t)(s < 1 ? 1 : s);

            /* very large frames only exercise the "does not fit" path, building
             * megabytes of source pixels for every iteration is just slow */
            if (total > 300000)
            {
                dst_size = rnd_range(1, 300000);
            }
        }
        else
        {
            dst_size = rnd_range(1, 3000);
        }

        const int will_copy = plausible && (total <= (int64_t)dst_size);
        frame_t f;

        if (will_copy)
        {
            f = frame_new(w, h, st[0], st[1], st[2], (uint8_t)it);
        }
        else
        {
            /* must not be read: one byte planes */
            f.ylen = f.ulen = f.vlen = 1;
            f.y = (uint8_t *)malloc(1);
            f.u = (uint8_t *)malloc(1);
            f.v = (uint8_t *)malloc(1);
            f.y[0] = f.u[0] = f.v[0] = 9;
        }

        guarded_t dst = guarded_new(dst_size, 0x5A);
        copy_incoming_video_frame(dst.data, (long)dst.size, w, h, f.y, f.u, f.v, st[0], st[1], st[2]);

        int ok = guarded_intact(&dst);

        if (!plausible)
        {
            ok = ok && all_bytes_equal(dst.data, dst.size, 0x5A);
            n_refused++;
        }
        else if (!will_copy)
        {
            ok = ok && all_bytes_equal(dst.data, dst.size, 0);
            n_blanked++;
        }
        else
        {
            ok = ok && video_planes_at(dst.data, &f) &&
                 all_bytes_equal(dst.data + total, dst.size - (size_t)total, 0x5A);
            n_copied++;
        }

        if (!ok)
        {
            errors++;

            if (first_bad < 0)
            {
                first_bad = it;
                printf("         first mismatch: it=%d w=%u h=%u strides=%d,%d,%d dst=%zu plausible=%d total=%lld\n",
                       it, (unsigned)w, (unsigned)h, st[0], st[1], st[2], dst_size, plausible, (long long)total);
            }
        }

        guarded_free(&dst);
        frame_free(&f);
    }

    printf("         %d refused, %d blanked, %d copied\n", n_refused, n_blanked, n_copied);
    TEST_EQUAL_LONG(0, errors);
    TEST_ASSERT(n_copied > 500 && n_blanked > 500 && n_refused > 500);   /* the fuzzer reaches all three paths */
    TEST_END();
}

static void t_video_slot_helper_ignores_bad_slot_numbers(void)
{
    TEST_BEGIN("t_video_slot_helper_ignores_bad_slot_numbers");
    av_reset();

    tbuf_t *b0 = attach_video_buffer(0, 384, 16, 16);
    tbuf_t *b1 = attach_video_buffer(1, 384, 16, 16);
    frame_t f = frame_solid(16, 16, 0x33);
    static const int bad[] = { -1, 2, 3, 100, INT_MAX, INT_MIN };
    size_t i;

    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        copy_incoming_video_frame_slot(bad[i], 16, 16, f.y, f.u, f.v, 16, 8, 8);
        copy_incoming_h264_frame_slot(bad[i], f.y, 100);
    }

    TEST_ASSERT(all_bytes_equal(b0->mem, 384, 0x5A));
    TEST_ASSERT(all_bytes_equal(b1->mem, 384, 0x5A));

    frame_free(&f);
    set_video_buf_slot(NULL, 0, 0, 0);
    set_video_buf_slot(NULL, 0, 0, 1);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_video_slot_without_buffer_is_a_noop(void)
{
    TEST_BEGIN("t_video_slot_without_buffer_is_a_noop");
    av_reset();

    frame_t f = frame_solid(16, 16, 0x33);
    copy_incoming_video_frame_slot(0, 16, 16, f.y, f.u, f.v, 16, 8, 8);
    copy_incoming_video_frame_slot(1, 16, 16, f.y, f.u, f.v, 16, 8, 8);
    copy_incoming_h264_frame_slot(0, f.y, 100);
    copy_incoming_h264_frame_slot(1, f.y, 100);

    NOTE("no buffer set: nothing to write into, nothing crashes");
    TEST_ASSERT(video_in_slot[0].buf == NULL && video_in_slot[1].buf == NULL);

    frame_free(&f);
    TEST_END();
}

static void t_video_frames_land_in_the_callers_slot(void)
{
    TEST_BEGIN("t_video_frames_land_in_the_callers_slot");
    av_reset();

    tbuf_t *b0 = attach_video_buffer(0, 384, 16, 16);
    tbuf_t *b1 = attach_video_buffer(1, 384, 16, 16);
    set_call_slot(10, 0);
    set_call_slot(20, 1);

    frame_t fa = frame_solid(16, 16, 0x11);
    frame_t fb = frame_solid(16, 16, 0x22);

    toxav_video_receive_frame_cb_(NULL, 10, 16, 16, fa.y, fa.u, fa.v, 16, 8, 8, NULL);
    TEST_ASSERT(all_bytes_equal(b0->mem, 384, 0x11));
    TEST_ASSERT(all_bytes_equal(b1->mem, 384, 0x5A));      /* the other call did not see it */

    toxav_video_receive_frame_cb_(NULL, 20, 16, 16, fb.y, fb.u, fb.v, 16, 8, 8, NULL);
    TEST_ASSERT(all_bytes_equal(b0->mem, 384, 0x11));
    TEST_ASSERT(all_bytes_equal(b1->mem, 384, 0x22));

    TEST_EQUAL_LONG(2, t_mid_calls[MID_VIDEO]);
    TEST_EQUAL_LONG(20, t_mid_last_args[MID_VIDEO][0]);      /* friend */
    TEST_EQUAL_LONG(16, t_mid_last_args[MID_VIDEO][1]);      /* width */
    TEST_EQUAL_LONG(16, t_mid_last_args[MID_VIDEO][2]);      /* height */
    TEST_EQUAL_LONG(16, t_mid_last_args[MID_VIDEO][3]);      /* ystride */
    TEST_EQUAL_LONG(8, t_mid_last_args[MID_VIDEO][4]);
    TEST_EQUAL_LONG(8, t_mid_last_args[MID_VIDEO][5]);

    /* an unknown friend keeps using slot 0, as before the slot table existed */
    frame_t fc = frame_solid(16, 16, 0x33);
    toxav_video_receive_frame_cb_(NULL, 77, 16, 16, fc.y, fc.u, fc.v, 16, 8, 8, NULL);
    TEST_ASSERT(all_bytes_equal(b0->mem, 384, 0x33));
    TEST_ASSERT(all_bytes_equal(b1->mem, 384, 0x22));

    frame_free(&fa);
    frame_free(&fb);
    frame_free(&fc);
    set_video_buf_slot(NULL, 0, 0, 0);
    set_video_buf_slot(NULL, 0, 0, 1);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_video_pts_frames_land_in_the_callers_slot(void)
{
    TEST_BEGIN("t_video_pts_frames_land_in_the_callers_slot");
    av_reset();

    tbuf_t *b0 = attach_video_buffer(0, 384, 16, 16);
    tbuf_t *b1 = attach_video_buffer(1, 384, 16, 16);
    set_call_slot(10, 0);
    set_call_slot(20, 1);

    frame_t fb = frame_solid(16, 16, 0x44);
    toxav_video_receive_frame_pts_cb_(NULL, 20, 16, 16, fb.y, fb.u, fb.v, 16, 8, 8, NULL, 123456789012ULL);

    TEST_ASSERT(all_bytes_equal(b0->mem, 384, 0x5A));
    TEST_ASSERT(all_bytes_equal(b1->mem, 384, 0x44));
    TEST_EQUAL_LONG(1, t_mid_calls[MID_VIDEO_PTS]);
    TEST_EQUAL_LONG(20, t_mid_last_args[MID_VIDEO_PTS][0]);
    TEST_ASSERT(t_mid_last_args[MID_VIDEO_PTS][6] == 123456789012LL);

    frame_free(&fb);
    set_video_buf_slot(NULL, 0, 0, 0);
    set_video_buf_slot(NULL, 0, 0, 1);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_video_h264_frames_land_in_the_callers_slot(void)
{
    TEST_BEGIN("t_video_h264_frames_land_in_the_callers_slot");
    av_reset();

    tbuf_t *b0 = attach_video_buffer(0, 100, 16, 16);
    tbuf_t *b1 = attach_video_buffer(1, 100, 16, 16);
    set_call_slot(10, 0);
    set_call_slot(20, 1);

    uint8_t nal[60];
    memset(nal, 0x66, sizeof(nal));

    toxav_video_receive_frame_h264_cb_(NULL, 20, nal, 60, NULL);
    TEST_ASSERT(all_bytes_equal(b1->mem, 60, 0x66));
    TEST_ASSERT(all_bytes_equal(b1->mem + 60, 40, 0x5A));     /* only 60 bytes written */
    TEST_ASSERT(all_bytes_equal(b0->mem, 100, 0x5A));
    TEST_EQUAL_LONG(1, t_mid_calls[MID_H264]);
    TEST_EQUAL_LONG(20, t_mid_last_args[MID_H264][0]);
    TEST_EQUAL_LONG(60, t_mid_last_args[MID_H264][1]);

    /* exactly as big as the buffer: fits */
    uint8_t nal100[100];
    memset(nal100, 0x67, sizeof(nal100));
    toxav_video_receive_frame_h264_cb_(NULL, 10, nal100, 100, NULL);
    TEST_ASSERT(all_bytes_equal(b0->mem, 100, 0x67));

    /* bigger than the buffer: dropped, the old content stays */
    uint8_t nal101[101];
    memset(nal101, 0x68, sizeof(nal101));
    toxav_video_receive_frame_h264_cb_(NULL, 10, nal101, 101, NULL);
    TEST_ASSERT(all_bytes_equal(b0->mem, 100, 0x67));

    /* 0 bytes and NULL are ignored */
    toxav_video_receive_frame_h264_cb_(NULL, 10, nal, 0, NULL);
    toxav_video_receive_frame_h264_cb_(NULL, 10, NULL, 50, NULL);
    TEST_ASSERT(all_bytes_equal(b0->mem, 100, 0x67));

    /* the Java callback is still told about every frame */
    TEST_EQUAL_LONG(5, t_mid_calls[MID_H264]);

    set_video_buf_slot(NULL, 0, 0, 0);
    set_video_buf_slot(NULL, 0, 0, 1);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_video_java_callback_still_runs_without_buffer(void)
{
    TEST_BEGIN("t_video_java_callback_still_runs_without_buffer");
    av_reset();

    frame_t f = frame_solid(16, 16, 0x33);
    toxav_video_receive_frame_cb_(NULL, 1, 16, 16, f.y, f.u, f.v, 16, 8, 8, NULL);
    toxav_video_receive_frame_pts_cb_(NULL, 1, 16, 16, f.y, f.u, f.v, 16, 8, 8, NULL, 5);
    toxav_video_receive_frame_h264_cb_(NULL, 1, f.y, 10, NULL);

    TEST_EQUAL_LONG(1, t_mid_calls[MID_VIDEO]);
    TEST_EQUAL_LONG(1, t_mid_calls[MID_VIDEO_PTS]);
    TEST_EQUAL_LONG(1, t_mid_calls[MID_H264]);

    frame_free(&f);
    TEST_END();
}

/*
    "The Java callbacks are always called OUTSIDE this mutex."
    If one was called inside, a callback that replaces the buffer (a very
    natural thing for Java to do on a resolution change) would deadlock on the
    non recursive video_slot_mutex.
*/
static tbuf_t *g_hook_new_buf = NULL;

static void hook_replace_video_buffer(int mid)
{
    if ((mid == MID_VIDEO) && (g_hook_new_buf != NULL))
    {
        tbuf_t *b = g_hook_new_buf;
        g_hook_new_buf = NULL;
        set_video_buf_slot(b, 16, 16, 0);
        tbuf_java_release(b);
    }
}

static void t_video_java_callback_runs_outside_the_video_mutex(void)
{
    TEST_BEGIN("t_video_java_callback_runs_outside_the_video_mutex");
    av_reset();
    watchdog_arm(10);

    tbuf_t *b0 = attach_video_buffer(0, 384, 16, 16);
    g_hook_new_buf = tbuf_new(384);
    tbuf_t *replacement = g_hook_new_buf;
    t_java_hook = hook_replace_video_buffer;

    frame_t f = frame_solid(16, 16, 0x31);
    toxav_video_receive_frame_cb_(NULL, 1, 16, 16, f.y, f.u, f.v, 16, 8, 8, NULL);

    watchdog_disarm();
    TEST_ASSERT(video_in_slot[0].buf == replacement->mem);
    TEST_ASSERT(b0->released);                               /* the old buffer was given back */
    TEST_ASSERT(all_bytes_equal(b0->mem, 384, POISON));

    frame_free(&f);
    set_video_buf_slot(NULL, 0, 0, 0);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

/* ---- set_JNI_video_buffer_slot ---- */

static void t_vbuf_bad_slot_returns_0_and_changes_nothing(void)
{
    TEST_BEGIN("t_vbuf_bad_slot_returns_0_and_changes_nothing");
    av_reset();

    tbuf_t *b = tbuf_new(1000);
    static const int bad[] = { -1, 2, 3, INT_MAX, INT_MIN };
    size_t i;

    for (i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        TEST_EQUAL_LONG(0, set_video_buf_slot(b, 10, 10, bad[i]));
    }

    TEST_EQUAL_LONG(0, A_GET(t_newref_calls));
    TEST_EQUAL_LONG(1, b->refs);
    TEST_ASSERT(video_in_slot[0].buf == NULL && video_in_slot[1].buf == NULL);
    TEST_ASSERT(video_buffer_1 == NULL);

    tbuf_java_release(b);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_no_jni_environment_returns_0(void)
{
    TEST_BEGIN("t_vbuf_no_jni_environment_returns_0");
    av_reset();

    tbuf_t *b = tbuf_new(1000);
    mock_jni_env_ptr = NULL;     /* jni_getenv() fails on this thread */

    TEST_EQUAL_LONG(0, set_video_buf_slot(b, 10, 10, 0));
    TEST_ASSERT(video_in_slot[0].buf == NULL);
    TEST_ASSERT(video_buffer_1 == NULL);
    TEST_EQUAL_LONG(1, b->refs);

    tbuf_java_release(b);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_stores_buffer_and_returns_capacity(void)
{
    TEST_BEGIN("t_vbuf_stores_buffer_and_returns_capacity");
    av_reset();

    tbuf_t *b = tbuf_new(1024);
    TEST_EQUAL_LONG(1024, set_video_buf_slot(b, 32, 24, 1));

    TEST_ASSERT(video_in_slot[1].buf == b->mem);
    TEST_EQUAL_LONG(1024, video_in_slot[1].size);
    TEST_EQUAL_LONG(32, video_in_slot[1].width);
    TEST_EQUAL_LONG(24, video_in_slot[1].height);
    TEST_ASSERT(video_in_slot_ref[1] == (jobject)b);
    TEST_EQUAL_LONG(2, b->refs);                    /* Java + our global reference */

    /* slot 1 is not the legacy single call buffer */
    TEST_ASSERT(video_buffer_1 == NULL);
    TEST_EQUAL_LONG(0, video_buffer_1_size);
    TEST_ASSERT(video_in_slot[0].buf == NULL);

    tbuf_java_release(b);
    set_video_buf_slot(NULL, 0, 0, 1);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_slot0_keeps_the_old_globals_in_sync(void)
{
    TEST_BEGIN("t_vbuf_slot0_keeps_the_old_globals_in_sync");
    av_reset();

    tbuf_t *b = tbuf_new(5000);
    TEST_EQUAL_LONG(5000, set_video_buf_slot(b, 64, 48, 0));

    TEST_ASSERT(video_buffer_1 == b->mem);
    TEST_EQUAL_LONG(5000, video_buffer_1_size);
    TEST_EQUAL_LONG(64, video_buffer_1_width);
    TEST_EQUAL_LONG(48, video_buffer_1_height);
    TEST_EQUAL_LONG(64 * 48, video_buffer_1_y_size);
    TEST_EQUAL_LONG(64 * 48 / 4, video_buffer_1_u_size);
    TEST_EQUAL_LONG(64 * 48 / 4, video_buffer_1_v_size);
    TEST_ASSERT(video_buffer_1_u == b->mem + 64 * 48);
    TEST_ASSERT(video_buffer_1_v == b->mem + 64 * 48 + 64 * 48 / 4);

    /* taking the buffer away clears all of them */
    TEST_EQUAL_LONG(0, set_video_buf_slot(NULL, 0, 0, 0));
    TEST_ASSERT(video_buffer_1 == NULL);
    TEST_ASSERT(video_buffer_1_u == NULL);
    TEST_ASSERT(video_buffer_1_v == NULL);
    TEST_EQUAL_LONG(0, video_buffer_1_size);

    tbuf_java_release(b);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_old_entry_point_is_slot0(void)
{
    TEST_BEGIN("t_vbuf_old_entry_point_is_slot0");
    av_reset();

    tbuf_t *b = tbuf_new(800);
    jlong ret = SLOT_FUNC(set_1JNI_1video_1buffer)(jni_mock_env(), NULL, (jobject)b, 20, 10);

    TEST_EQUAL_LONG(800, ret);
    TEST_ASSERT(video_in_slot[0].buf == b->mem);
    TEST_ASSERT(video_buffer_1 == b->mem);
    TEST_EQUAL_LONG(20, video_in_slot[0].width);
    TEST_EQUAL_LONG(10, video_in_slot[0].height);

    tbuf_java_release(b);
    set_video_buf_slot(NULL, 0, 0, 0);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_replacing_gives_the_old_buffer_back_exactly_once(void)
{
    TEST_BEGIN("t_vbuf_replacing_gives_the_old_buffer_back_exactly_once");
    av_reset();

    tbuf_t *a = attach_video_buffer(0, 600, 10, 10);
    TEST_EQUAL_LONG(1, a->refs);              /* only our global reference is left */
    TEST_ASSERT(!a->released);

    tbuf_t *b = attach_video_buffer(0, 700, 10, 10);
    TEST_ASSERT(a->released);                 /* gone after the swap ... */
    TEST_EQUAL_LONG(0, a->refs);              /* ... and given back exactly once */
    TEST_ASSERT(!b->released);
    TEST_ASSERT(video_in_slot[0].buf == b->mem);
    TEST_EQUAL_LONG(2, A_GET(t_newref_calls));
    TEST_EQUAL_LONG(1, A_GET(t_delref_calls));

    set_video_buf_slot(NULL, 0, 0, 0);
    TEST_ASSERT(b->released);
    TEST_EQUAL_LONG(2, A_GET(t_delref_calls));

    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_set_same_buffer_twice_does_not_free_it(void)
{
    TEST_BEGIN("t_vbuf_set_same_buffer_twice_does_not_free_it");
    av_reset();

    tbuf_t *b = tbuf_new(600);
    set_video_buf_slot(b, 10, 10, 0);
    set_video_buf_slot(b, 10, 10, 0);        /* new global ref is taken BEFORE the old one is dropped */

    TEST_ASSERT(!b->released);
    TEST_EQUAL_LONG(2, b->refs);              /* Java + one global */
    TEST_ASSERT(video_in_slot[0].buf == b->mem);

    tbuf_java_release(b);
    set_video_buf_slot(NULL, 0, 0, 0);
    TEST_ASSERT(b->released);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_not_a_usable_direct_buffer_means_no_buffer(void)
{
    TEST_BEGIN("t_vbuf_not_a_usable_direct_buffer_means_no_buffer");
    av_reset();

    tbuf_t *a = attach_video_buffer(0, 600, 10, 10);

    /* a heap ByteBuffer: GetDirectBufferAddress() returns NULL */
    tbuf_t *heap = tbuf_new(600);
    heap->address = NULL;
    TEST_EQUAL_LONG(0, set_video_buf_slot(heap, 10, 10, 0));
    TEST_ASSERT(video_in_slot[0].buf == NULL);
    TEST_EQUAL_LONG(0, video_in_slot[0].size);
    TEST_ASSERT(video_buffer_1 == NULL);
    TEST_ASSERT(video_buffer_1_u == NULL && video_buffer_1_v == NULL);
    TEST_ASSERT(a->released);                 /* the previous buffer is not kept around */
    TEST_EQUAL_LONG(1, heap->refs);           /* and no global reference was taken for the useless one */

    /* an empty direct buffer */
    tbuf_t *empty = tbuf_new(0);
    TEST_EQUAL_LONG(0, set_video_buf_slot(empty, 10, 10, 1));
    TEST_ASSERT(video_in_slot[1].buf == NULL);
    TEST_EQUAL_LONG(1, empty->refs);

    /* a frame arriving now is simply dropped */
    frame_t f = frame_solid(16, 16, 0x31);
    copy_incoming_video_frame_slot(0, 16, 16, f.y, f.u, f.v, 16, 8, 8);
    copy_incoming_video_frame_slot(1, 16, 16, f.y, f.u, f.v, 16, 8, 8);
    frame_free(&f);

    tbuf_java_release(heap);
    tbuf_java_release(empty);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_global_ref_failure_keeps_the_working_buffer(void)
{
    TEST_BEGIN("t_vbuf_global_ref_failure_keeps_the_working_buffer");
    av_reset();

    tbuf_t *a = attach_video_buffer(0, 600, 10, 10);
    tbuf_t *b = tbuf_new(700);

    A_SET(t_fail_next_newref, 1);
    TEST_EQUAL_LONG(0, set_video_buf_slot(b, 10, 10, 0));

    TEST_ASSERT(video_in_slot[0].buf == a->mem);       /* still the old one */
    TEST_ASSERT(!a->released);
    TEST_EQUAL_LONG(0, A_GET(t_delref_calls));
    TEST_EQUAL_LONG(1, b->refs);                       /* never referenced */

    tbuf_java_release(b);
    set_video_buf_slot(NULL, 0, 0, 0);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_vbuf_random_swaps_balance_the_references(void)
{
    TEST_BEGIN("t_vbuf_random_swaps_balance_the_references");
    av_reset();
    rng_seed(0xB0FFE125u);

    int i;
    int bad_state = 0;
    tbuf_t *cur[JNI_MAX_CALLS] = { NULL, NULL };

    for (i = 0; i < 20000; i++)
    {
        const int slot = (int)(rnd() % 2);

        switch (rnd() % 5)
        {
            case 0:     /* take the buffer away */
                set_video_buf_slot(NULL, 0, 0, slot);
                cur[slot] = NULL;
                break;

            case 1:     /* something Java may do: pass a heap buffer */
            {
                tbuf_t *heap = tbuf_new(64);
                heap->address = NULL;
                set_video_buf_slot(heap, 8, 8, slot);
                tbuf_java_release(heap);
                cur[slot] = NULL;
                break;
            }

            default:
                cur[slot] = attach_video_buffer(slot, rnd_range(64, 2048), 16, 16);
                break;
        }

        if (((cur[slot] == NULL) != (video_in_slot[slot].buf == NULL)) ||
            ((cur[slot] != NULL) && (video_in_slot[slot].buf != cur[slot]->mem)))
        {
            bad_state++;
        }
    }

    set_video_buf_slot(NULL, 0, 0, 0);
    set_video_buf_slot(NULL, 0, 0, 1);

    int total = 0, unreleased = 0;
    const int overwritten = tbufs_free_all(&total, &unreleased);

    printf("         %d buffers created, %d global refs taken and given back\n", total, A_GET(t_newref_calls));
    TEST_EQUAL_LONG(0, bad_state);
    TEST_EQUAL_LONG(A_GET(t_newref_calls), A_GET(t_delref_calls));   /* every reference is given back */
    TEST_EQUAL_LONG(0, unreleased);                                  /* nothing leaks */
    TEST_EQUAL_LONG(0, overwritten);
    TEST_END();
}

/* =========================================================
 * 3. incoming audio, one pipe per call slot
 *    650c5bf one incoming audio pipe per call slot
 *    6659ea0 incoming audio goes into the caller's pipe
 *    7d15888 check the call audio pipes before using them
 *    aca8b42 fix two-call audio playback and pipe accounting
 * ========================================================= */

static void t_pipe_alloc_creates_one_pipe_per_slot(void)
{
    TEST_BEGIN("t_pipe_alloc_creates_one_pipe_per_slot");
    av_reset();

    videocall_audio_alloc_peer_buffer();

    TEST_EQUAL_LONG(JNI_MAX_CALLS, global_group_audio_peerbuffers);
    TEST_ASSERT(global_group_audio_peerbuffers_buffer != NULL);
    TEST_ASSERT(global_group_audio_peerbuffers_buffer_start_pos != NULL);
    TEST_ASSERT(global_group_audio_peerbuffers_buffer_end_pos != NULL);
    TEST_ASSERT(global___audio_group_ret_buf != NULL);
    TEST_ASSERT(global___audio_group_temp_buf != NULL);
    TEST_ASSERT(videocall_mix_buf != NULL);
    TEST_ASSERT(videocall_audio_pipe_ready(0));
    TEST_ASSERT(videocall_audio_pipe_ready(1));
    TEST_ASSERT_FALSE(videocall_audio_pipe_ready(2));
    TEST_ASSERT_FALSE(videocall_audio_pipe_ready(-1));
    TEST_ASSERT_FALSE(videocall_audio_pipe_ready(INT_MAX));
    TEST_ASSERT_FALSE(videocall_audio_pipe_ready(INT_MIN));

    /* the two pipes are really separate memory */
    int16_t *base = global_group_audio_peerbuffers_buffer;
    memset(base, 0x11, PIPE_BYTES);
    memset(base + PIPE_SAMPLES, 0x22, PIPE_BYTES);
    TEST_EQUAL_LONG(0x11, ((uint8_t *)base)[PIPE_BYTES - 1]);
    TEST_EQUAL_LONG(0x22, ((uint8_t *)base)[PIPE_BYTES]);

    TEST_END();
}

static void t_pipe_alloc_twice_does_not_leak_or_keep_old_data(void)
{
    TEST_BEGIN("t_pipe_alloc_twice_does_not_leak_or_keep_old_data");
    av_reset();

    videocall_audio_alloc_peer_buffer();

    int16_t pcm[100];
    pcm_fill(pcm, 1, 0, 100);
    videocall_audio_add_buffer_slot(pcm, 100, 0);
    TEST_EQUAL_LONG(100, videocall_audio_get_samples_in_buffer_slot(0));

    /* the old allocation is dropped first (ASAN reports a leak otherwise) */
    videocall_audio_alloc_peer_buffer();
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));
    TEST_EQUAL_LONG(JNI_MAX_CALLS, global_group_audio_peerbuffers);

    int i;

    for (i = 0; i < 200; i++)
    {
        videocall_audio_alloc_peer_buffer();
    }

    TEST_ASSERT(videocall_audio_pipe_ready(1));
    TEST_END();
}

static void t_pipe_alloc_replaces_a_smaller_group_audio_allocation(void)
{
    TEST_BEGIN("t_pipe_alloc_replaces_a_smaller_group_audio_allocation");
    av_reset();

    /* group audio allocated pipes for ONE peer, and is not freed */
    global_group_audio_peerbuffers = 1;
    global_group_audio_peerbuffers_buffer = (int16_t *)calloc(1, PIPE_BYTES);
    global_group_audio_peerbuffers_buffer_start_pos = (size_t *)calloc(1, sizeof(size_t));
    global_group_audio_peerbuffers_buffer_end_pos = (size_t *)calloc(1, sizeof(size_t));

    TEST_ASSERT(videocall_audio_pipe_ready(0));
    TEST_ASSERT_FALSE(videocall_audio_pipe_ready(1));       /* pipe 1 would be past the allocation */

    int16_t pcm[10] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10 };
    videocall_audio_add_buffer_slot(pcm, 10, 1);             /* must be refused, not written past the end */
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(1));

    /* a call starts: the call allocation replaces it by a 2 pipe one */
    videocall_audio_alloc_peer_buffer();
    TEST_ASSERT(videocall_audio_pipe_ready(1));
    videocall_audio_add_buffer_slot(pcm, 10, 1);
    TEST_EQUAL_LONG(10, videocall_audio_get_samples_in_buffer_slot(1));

    TEST_END();
}

static void t_pipe_free_resets_everything(void)
{
    TEST_BEGIN("t_pipe_free_resets_everything");
    av_reset();

    videocall_audio_alloc_peer_buffer();
    videocall_audio_free_peer_buffer();

    TEST_ASSERT(global_group_audio_peerbuffers_buffer == NULL);
    TEST_ASSERT(global_group_audio_peerbuffers_buffer_start_pos == NULL);
    TEST_ASSERT(global_group_audio_peerbuffers_buffer_end_pos == NULL);
    TEST_ASSERT(global___audio_group_ret_buf == NULL);
    TEST_ASSERT(global___audio_group_temp_buf == NULL);
    TEST_ASSERT(videocall_mix_buf == NULL);
    TEST_EQUAL_LONG(0, global_group_audio_peerbuffers);

    /* freeing twice is fine */
    videocall_audio_free_peer_buffer();
    videocall_audio_free_peer_buffer();

    TEST_END();
}

static void t_pipe_everything_is_safe_without_pipes(void)
{
    TEST_BEGIN("t_pipe_everything_is_safe_without_pipes");
    av_reset();
    /* nothing allocated */

    int16_t pcm[10] = { 1 };
    int16_t out[10] = { 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 };
    int slot;

    for (slot = -2; slot <= 3; slot++)
    {
        videocall_audio_add_buffer_slot(pcm, 10, slot);
        TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(slot));
        TEST_EQUAL_LONG(0, videocall_audio_any_have_sample_count_in_buffer_count_slot(1, slot));
        TEST_EQUAL_SIZE(0, videocall_audio_read_buffer_slot(10, out, slot));
        videocall_audio_clear_peer_buffer_slot(slot);
    }

    videocall_audio_clear_peer_buffer();
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer());
    TEST_EQUAL_LONG(7, out[0]);                       /* nothing was written to the output */

    TEST_END();
}

static void t_pipe_partially_missing_pointers_count_as_not_ready(void)
{
    TEST_BEGIN("t_pipe_partially_missing_pointers_count_as_not_ready");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    size_t *saved_start = global_group_audio_peerbuffers_buffer_start_pos;
    global_group_audio_peerbuffers_buffer_start_pos = NULL;
    TEST_ASSERT_FALSE(videocall_audio_pipe_ready(0));
    global_group_audio_peerbuffers_buffer_start_pos = saved_start;

    size_t *saved_end = global_group_audio_peerbuffers_buffer_end_pos;
    global_group_audio_peerbuffers_buffer_end_pos = NULL;
    TEST_ASSERT_FALSE(videocall_audio_pipe_ready(1));
    global_group_audio_peerbuffers_buffer_end_pos = saved_end;

    int16_t *saved_buf = global_group_audio_peerbuffers_buffer;
    global_group_audio_peerbuffers_buffer = NULL;
    TEST_ASSERT_FALSE(videocall_audio_pipe_ready(0));
    global_group_audio_peerbuffers_buffer = saved_buf;

    TEST_ASSERT(videocall_audio_pipe_ready(0));
    TEST_END();
}

/*
    Out of memory while allocating: for every possible failing calloc, no half
    allocated pipes may be left behind and every reader must say "not ready".
*/
static void t_pipe_alloc_out_of_memory_leaves_nothing_half_done(void)
{
    TEST_BEGIN("t_pipe_alloc_out_of_memory_leaves_nothing_half_done");
    av_reset();

    int fail_at;
    int bad = 0;

    for (fail_at = 1; fail_at <= 6; fail_at++)
    {
        videocall_audio_free_peer_buffer();
        t_calloc_count = 0;
        t_calloc_fail_at = fail_at;
        videocall_audio_alloc_peer_buffer();
        t_calloc_fail_at = 0;

        const int was_a_pipe_allocation = (t_calloc_count >= fail_at);   /* the n-th calloc was reached */

        if (!was_a_pipe_allocation)
        {
            continue;
        }

        /* the 6th calloc is the optional mix buffer, the others are the pipes */
        const int should_be_ready = (fail_at == 6);

        if (should_be_ready != (videocall_audio_pipe_ready(0) && videocall_audio_pipe_ready(1)))
        {
            /* the mix buffer failing leaves the pipes usable but the mixer must notice */
            if (fail_at != 6)
            {
                bad++;
            }
        }

        if (fail_at != 6)
        {
            if (global_group_audio_peerbuffers_buffer || global_group_audio_peerbuffers_buffer_start_pos ||
                global_group_audio_peerbuffers_buffer_end_pos || global___audio_group_ret_buf ||
                global___audio_group_temp_buf || (global_group_audio_peerbuffers != 0))
            {
                bad++;
            }
        }

        /* nothing may crash, whatever state we are in */
        int16_t pcm[10] = { 1 };
        int16_t out[10];
        videocall_audio_add_buffer_slot(pcm, 10, 0);
        videocall_audio_add_buffer_slot(pcm, 10, 1);
        videocall_audio_read_buffer_slot(10, out, 0);
        videocall_audio_clear_peer_buffer();
    }

    TEST_EQUAL_LONG(0, bad);
    videocall_audio_free_peer_buffer();
    TEST_END();
}

static void t_pipe_samples_are_counted_in_samples_not_bytes(void)
{
    TEST_BEGIN("t_pipe_samples_are_counted_in_samples_not_bytes");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    int16_t pcm[480];
    pcm_fill(pcm, 1, 0, 480);

    videocall_audio_add_buffer_slot(pcm, 480, 0);
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(0));    /* was 4x too much (bytes * 2) */
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer());
    TEST_EQUAL_LONG(480, group_audio_get_samples_in_buffer(0) * (global_group_audio_acitve_num == -1 ? 0 : 1) + 480);

    TEST_EQUAL_LONG(1, videocall_audio_any_have_sample_count_in_buffer_count_slot(480, 0));
    TEST_EQUAL_LONG(0, videocall_audio_any_have_sample_count_in_buffer_count_slot(481, 0));
    TEST_EQUAL_LONG(1, videocall_audio_any_have_sample_count_in_buffer_count(480));
    TEST_EQUAL_LONG(0, videocall_audio_any_have_sample_count_in_buffer_count(481));
    TEST_EQUAL_LONG(0, videocall_audio_any_have_sample_count_in_buffer_count_slot(1, 1));

    TEST_END();
}

static void t_pipe_group_audio_sample_count_uses_the_same_units(void)
{
    TEST_BEGIN("t_pipe_group_audio_sample_count_uses_the_same_units");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    int16_t pcm[300];
    pcm_fill(pcm, 1, 0, 300);
    videocall_audio_add_buffer_slot(pcm, 300, 1);

    global_group_audio_acitve_num = 5;       /* a group audio session is "active" */
    TEST_EQUAL_LONG(300, group_audio_get_samples_in_buffer(1));
    global_group_audio_acitve_num = -1;
    TEST_EQUAL_LONG(0, group_audio_get_samples_in_buffer(1));

    TEST_END();
}

static void t_pipe_roundtrip_per_slot_is_isolated(void)
{
    TEST_BEGIN("t_pipe_roundtrip_per_slot_is_isolated");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    int16_t a[480], b[480], out[480];
    pcm_fill(a, 1, 0, 480);
    pcm_fill(b, 2, 0, 480);

    videocall_audio_add_buffer_slot(a, 480, 0);
    videocall_audio_add_buffer_slot(b, 480, 1);

    TEST_EQUAL_SIZE(480 * 2, videocall_audio_read_buffer_slot(480, out, 1));
    TEST_ASSERT(memcmp(out, b, sizeof(b)) == 0);
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(0));       /* slot 0 still full */
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(1));

    TEST_EQUAL_SIZE(480 * 2, videocall_audio_read_buffer_slot(480, out, 0));
    TEST_ASSERT(memcmp(out, a, sizeof(a)) == 0);

    TEST_END();
}

static void t_pipe_short_read_is_padded_with_silence(void)
{
    TEST_BEGIN("t_pipe_short_read_is_padded_with_silence");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    int16_t in[100], out[300];
    pcm_fill(in, 1, 0, 100);
    memset(out, 0x7F, sizeof(out));             /* stale scratch data */

    videocall_audio_add_buffer_slot(in, 100, 0);
    const size_t got = videocall_audio_read_buffer_slot(300, out, 0);

    TEST_EQUAL_SIZE(200, got);                          /* bytes really read */
    TEST_ASSERT(memcmp(out, in, 200) == 0);
    TEST_ASSERT(all_bytes_equal((uint8_t *)out + 200, 400, 0));     /* the tail is silence, not stale data */

    /* empty pipe: all silence */
    memset(out, 0x7F, sizeof(out));
    TEST_EQUAL_SIZE(0, videocall_audio_read_buffer_slot(300, out, 0));
    TEST_ASSERT(all_bytes_equal((uint8_t *)out, 600, 0));

    TEST_END();
}

static void t_pipe_read_edge_arguments(void)
{
    TEST_BEGIN("t_pipe_read_edge_arguments");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    int16_t in[100], out[100];
    pcm_fill(in, 1, 0, 100);
    videocall_audio_add_buffer_slot(in, 100, 0);

    TEST_EQUAL_SIZE(0, videocall_audio_read_buffer_slot(0, out, 0));
    TEST_EQUAL_SIZE(0, videocall_audio_read_buffer_slot(10, NULL, 0));
    TEST_EQUAL_SIZE(0, videocall_audio_read_buffer_slot(10, out, 2));
    TEST_EQUAL_SIZE(0, videocall_audio_read_buffer_slot(10, out, -1));
    TEST_EQUAL_SIZE(0, videocall_audio_read_buffer_slot((uint32_t)PIPE_SAMPLES + 1, out, 0));
    TEST_EQUAL_SIZE(0, videocall_audio_read_buffer_slot(UINT32_MAX, out, 0));
    TEST_EQUAL_LONG(100, videocall_audio_get_samples_in_buffer_slot(0));      /* none of those consumed anything */

    TEST_END();
}

static void t_pipe_write_edge_arguments(void)
{
    TEST_BEGIN("t_pipe_write_edge_arguments");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    int16_t in[10];
    pcm_fill(in, 1, 0, 10);

    videocall_audio_add_buffer_slot(NULL, 10, 0);
    videocall_audio_add_buffer_slot(in, 0, 0);
    videocall_audio_add_buffer_slot(in, 10, 2);
    videocall_audio_add_buffer_slot(in, 10, -1);
    videocall_audio_add_buffer_slot(in, (uint32_t)PIPE_SAMPLES, 0);          /* too big for a pipe, dropped */
    videocall_audio_add_buffer_slot(in, (uint32_t)PIPE_SAMPLES + 1, 0);
    videocall_audio_add_buffer_slot(in, UINT32_MAX, 0);
    videocall_audio_add_buffer_slot(in, UINT32_MAX / 2 + 1, 0);              /* num * 2 wraps in 32 bit */

    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(1));
    TEST_ASSERT(pipes_consistent());

    TEST_END();
}

/*
    Pipe wrap around, exactly at the end of the ring, for every offset in a
    window around the end, against a plain reference FIFO.
*/
static void t_pipe_wraparound_at_every_offset(void)
{
    TEST_BEGIN("t_pipe_wraparound_at_every_offset");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    int errors = 0;
    size_t offset;

    for (offset = PIPE_SAMPLES - 40; offset <= PIPE_SAMPLES + 40; offset++)
    {
        videocall_audio_clear_peer_buffer_slot(0);

        /* move the pointers to a known place by writing and reading filler */
        size_t moved = 0;

        while (moved < offset)
        {
            const uint32_t chunk = (uint32_t)((offset - moved) > 1000 ? 1000 : (offset - moved));
            int16_t filler[1000] = { 0 };
            int16_t sink[1000];
            videocall_audio_add_buffer_slot(filler, chunk, 0);
            videocall_audio_read_buffer_slot(chunk, sink, 0);
            moved += chunk;
        }

        int16_t in[37], out[37];
        pcm_fill(in, (uint32_t)offset, 0, 37);
        videocall_audio_add_buffer_slot(in, 37, 0);

        if (videocall_audio_get_samples_in_buffer_slot(0) != 37)
        {
            errors++;
        }

        if ((videocall_audio_read_buffer_slot(37, out, 0) != 74) || (memcmp(in, out, sizeof(in)) != 0))
        {
            errors++;
        }

        if (!pipes_consistent())
        {
            errors++;
        }
    }

    TEST_EQUAL_LONG(0, errors);
    TEST_END();
}

static void t_pipe_full_pipe_drops_the_oldest_samples(void)
{
    TEST_BEGIN("t_pipe_full_pipe_drops_the_oldest_samples");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    /* fill up to the brim in 1000 sample blocks, then keep writing */
    uint32_t total = 0;
    int16_t in[1000], out[1000];

    while (total < (uint32_t)PIPE_CAPACITY_SAMPLES + 5000)
    {
        pcm_fill(in, 1, total, 1000);
        videocall_audio_add_buffer_slot(in, 1000, 0);
        total += 1000;
        TEST_ASSERT(pipes_consistent());
    }

    const uint32_t have = videocall_audio_get_samples_in_buffer_slot(0);
    TEST_ASSERT(have <= PIPE_CAPACITY_SAMPLES);
    TEST_ASSERT(have > PIPE_CAPACITY_SAMPLES - 1000);          /* nearly everything is kept */

    /* what is left is the NEWEST audio, contiguous, ending at the last sample written */
    const uint32_t first_kept = total - have;
    int errors = 0;
    uint32_t pos = first_kept;

    while (videocall_audio_get_samples_in_buffer_slot(0) > 0)
    {
        const uint32_t n = (videocall_audio_get_samples_in_buffer_slot(0) > 1000) ? 1000 :
                           videocall_audio_get_samples_in_buffer_slot(0);
        videocall_audio_read_buffer_slot(n, out, 0);

        uint32_t i;

        for (i = 0; i < n; i++)
        {
            if (out[i] != pcm_value(1, pos + i))
            {
                errors++;
            }
        }

        pos += n;
    }

    TEST_EQUAL_LONG(0, errors);
    TEST_EQUAL_LONG(total, pos);
    TEST_END();
}

static void t_pipe_overflow_in_one_slot_never_touches_the_other(void)
{
    TEST_BEGIN("t_pipe_overflow_in_one_slot_never_touches_the_other");
    av_reset();
    videocall_audio_alloc_peer_buffer();

    int16_t keep[480];
    pcm_fill(keep, 9, 0, 480);
    videocall_audio_add_buffer_slot(keep, 480, 1);

    int16_t flood[1000];
    int i;

    for (i = 0; i < 400; i++)
    {
        pcm_fill(flood, 1, (uint32_t)i * 1000, 1000);
        videocall_audio_add_buffer_slot(flood, 1000, 0);
    }

    int16_t out[480];
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(1));
    videocall_audio_read_buffer_slot(480, out, 1);
    TEST_ASSERT(memcmp(out, keep, sizeof(keep)) == 0);

    TEST_END();
}

/*
    The big one for the pipes: a random sequence of writes, reads and clears on
    BOTH slots, checked against two reference FIFOs.
*/
typedef struct
{
    int16_t *data;
    size_t head;
    size_t len;
    size_t cap;
} ref_fifo_t;

static void ref_push(ref_fifo_t *f, const int16_t *p, size_t n, size_t pipe_capacity)
{
    /* same policy as the code: keep the newest, drop the oldest */
    size_t i;

    for (i = 0; i < n; i++)
    {
        if (f->len == pipe_capacity)
        {
            f->head = (f->head + 1) % f->cap;
            f->len--;
        }

        f->data[(f->head + f->len) % f->cap] = p[i];
        f->len++;
    }
}

static void t_pipe_random_stress_against_reference_fifo(void)
{
    TEST_BEGIN("t_pipe_random_stress_against_reference_fifo");
    av_reset();
    videocall_audio_alloc_peer_buffer();
    rng_seed(0xA0D10A0Du);

    ref_fifo_t ref[JNI_MAX_CALLS];
    int s;

    for (s = 0; s < JNI_MAX_CALLS; s++)
    {
        ref[s].cap = PIPE_SAMPLES + 4000;
        ref[s].data = (int16_t *)calloc(ref[s].cap, sizeof(int16_t));
        ref[s].head = 0;
        ref[s].len = 0;
    }

    int errors = 0;
    int first_bad = -1;
    uint32_t counter[JNI_MAX_CALLS] = { 0, 0 };
    int16_t buf[5000], out[5000];
    int it;
    int n_overflows = 0;

    for (it = 0; it < 60000; it++)
    {
        const int slot = (int)(rnd() % 2);
        /* phases of 3000 operations: write heavy (pipes overflow), then read heavy (pipes run dry) */
        const int write_heavy = ((it / 3000) % 2) == 0;
        uint32_t op = rnd() % 100;

        if (write_heavy)
        {
            op = (op < 90) ? (op % 50) : op;           /* 90 % writes */
        }

        if (op < 52)
        {
            /* write: mostly 10..20 ms of audio, sometimes huge */
            uint32_t n = (rnd() % 10 == 0) ? rnd_range(1, 4900) : rnd_range(1, 1920);
            pcm_fill(buf, (uint32_t)slot + 1, counter[slot], n);
            counter[slot] += n;

            if (ref[slot].len + n > PIPE_CAPACITY_SAMPLES)
            {
                n_overflows++;
            }

            videocall_audio_add_buffer_slot(buf, n, slot);
            ref_push(&ref[slot], buf, n, PIPE_CAPACITY_SAMPLES);
        }
        else if (op < 95)
        {
            const uint32_t n = rnd_range(1, 4900);
            memset(out, 0x7F, sizeof(out));
            const size_t got = videocall_audio_read_buffer_slot(n, out, slot);
            const size_t expect = (ref[slot].len < n ? ref[slot].len : n);
            size_t i;

            if (got != expect * 2)
            {
                errors++;
            }

            for (i = 0; i < n; i++)
            {
                const int16_t want = (i < expect) ? ref[slot].data[(ref[slot].head + i) % ref[slot].cap] : 0;

                if (out[i] != want)
                {
                    errors++;
                    break;
                }
            }

            ref[slot].head = (ref[slot].head + expect) % ref[slot].cap;
            ref[slot].len -= expect;
        }
        else
        {
            videocall_audio_clear_peer_buffer_slot(slot);
            ref[slot].head = 0;
            ref[slot].len = 0;
        }

        if ((videocall_audio_get_samples_in_buffer_slot(0) != ref[0].len) ||
            (videocall_audio_get_samples_in_buffer_slot(1) != ref[1].len) || !pipes_consistent())
        {
            errors++;
        }

        if ((errors != 0) && (first_bad < 0))
        {
            first_bad = it;
            printf("         first mismatch at iteration %d (slot %d)\n", it, slot);
        }
    }

    printf("         %d writes overflowed a pipe\n", n_overflows);
    TEST_EQUAL_LONG(0, errors);
    TEST_ASSERT(n_overflows > 20);          /* the overflow path is really exercised */

    for (s = 0; s < JNI_MAX_CALLS; s++)
    {
        free(ref[s].data);
    }

    TEST_END();
}

/* ---- the receive callbacks: audio goes into the caller's pipe ---- */

static void t_audio_cb_routes_by_friend(void)
{
    TEST_BEGIN("t_audio_cb_routes_by_friend");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);

    int16_t a[480], b[480];
    pcm_fill(a, 1, 0, 480);
    pcm_fill(b, 2, 0, 480);

    feed_audio(10, a, 480, 111);
    TEST_ASSERT(global_group_audio_peerbuffers_buffer != NULL);      /* allocated on the first frame */
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(0));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(1));

    feed_audio(20, b, 480, 222);
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(0));
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(1));

    int16_t out[480];
    videocall_audio_read_buffer_slot(480, out, 0);
    TEST_ASSERT(memcmp(out, a, sizeof(a)) == 0);
    videocall_audio_read_buffer_slot(480, out, 1);
    TEST_ASSERT(memcmp(out, b, sizeof(b)) == 0);

    TEST_EQUAL_LONG(10, audio_in_slot[0].friend_number);
    TEST_EQUAL_LONG(20, audio_in_slot[1].friend_number);
    TEST_ASSERT(audio_in_slot[0].last_pts == 111);
    TEST_ASSERT(audio_in_slot[1].last_pts == 222);

    TEST_END();
}

static void t_audio_cb_slot0_keeps_the_old_globals(void)
{
    TEST_BEGIN("t_audio_cb_slot0_keeps_the_old_globals");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);

    int16_t a[480];
    pcm_fill(a, 1, 0, 480);

    toxav_audio_receive_frame_pts_cb_(NULL, 10, a, 240, 2, 24000, NULL, 4711);
    TEST_EQUAL_LONG(10, global_videocall_audio_acitve_num);
    TEST_EQUAL_LONG(24000, global_videocall_audio_sample_rate);
    TEST_EQUAL_LONG(2, global_videocall_audio_channels);
    TEST_ASSERT(global_call_audio_last_pts == 4711);

    /* slot 1 does not overwrite the slot 0 aliases */
    toxav_audio_receive_frame_pts_cb_(NULL, 20, a, 480, 1, 16000, NULL, 9999);
    TEST_EQUAL_LONG(10, global_videocall_audio_acitve_num);
    TEST_EQUAL_LONG(24000, global_videocall_audio_sample_rate);
    TEST_EQUAL_LONG(2, global_videocall_audio_channels);
    TEST_ASSERT(global_call_audio_last_pts == 4711);
    TEST_EQUAL_LONG(16000, audio_in_slot[1].sample_rate);
    TEST_EQUAL_LONG(1, audio_in_slot[1].channels);
    TEST_ASSERT(audio_in_slot[1].last_pts == 9999);

    /* the version without pts resets the pts */
    toxav_audio_receive_frame_cb_(NULL, 10, a, 240, 2, 24000, NULL);
    TEST_ASSERT(global_call_audio_last_pts == 0);
    TEST_ASSERT(audio_in_slot[0].last_pts == 0);
    TEST_ASSERT(audio_in_slot[1].last_pts == 9999);

    TEST_END();
}

static void t_audio_cb_zero_rate_and_channels_fall_back_to_sane_values(void)
{
    TEST_BEGIN("t_audio_cb_zero_rate_and_channels_fall_back_to_sane_values");
    av_reset();
    set_call_slot(10, 0);

    int16_t a[100] = { 0 };
    toxav_audio_receive_frame_pts_cb_(NULL, 10, a, 100, 0, 0, NULL, 1);

    NOTE("0 is a divisor further down, it must never be stored");
    TEST_EQUAL_LONG(48000, global_videocall_audio_sample_rate);
    TEST_EQUAL_LONG(1, global_videocall_audio_channels);
    TEST_EQUAL_LONG(48000, audio_in_slot[0].sample_rate);
    TEST_EQUAL_LONG(1, audio_in_slot[0].channels);

    toxav_audio_receive_frame_cb_(NULL, 10, a, 100, 0, 0, NULL);
    TEST_EQUAL_LONG(48000, global_videocall_audio_sample_rate);
    TEST_EQUAL_LONG(1, global_videocall_audio_channels);

    TEST_END();
}

static void t_audio_cb_oversized_frame_is_dropped(void)
{
    TEST_BEGIN("t_audio_cb_oversized_frame_is_dropped");
    av_reset();
    set_call_slot(10, 0);

    int16_t small[480];
    pcm_fill(small, 1, 0, 480);
    feed_audio(10, small, 480, 1);

    /* 2 channels * 3000 samples = 6000 > the pipe */
    int16_t *huge = (int16_t *)calloc(PIPE_SAMPLES * 2, sizeof(int16_t));
    toxav_audio_receive_frame_pts_cb_(NULL, 10, huge, PIPE_SAMPLES, 2, 48000, NULL, 2);
    free(huge);

    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(0));       /* the old audio is intact */
    TEST_ASSERT(pipes_consistent());

    TEST_END();
}

static void t_audio_cb_huge_sample_count_does_not_overread(void)
{
    TEST_BEGIN("t_audio_cb_huge_sample_count_does_not_overread");
    av_reset();
    set_call_slot(10, 0);

    /*
        toxav never hands out frames like this, but the count comes from a
        size_t. The pcm array is EXACTLY 50 samples with guard bytes around it:
        whatever the code does with a 2^32 + 50 sample count, it must not read
        more than the array holds (ASAN / valgrind catch an over-read).
        NOTE: the count is truncated to uint32 when it goes into the pipe, so
        such a frame is played as a 50 sample frame - harmless, and documented
        here on purpose.
    */
    guarded_t pcm = guarded_new(50 * 2, 0x11);
    toxav_audio_receive_frame_pts_cb_(NULL, 10, (const int16_t *)pcm.data, ((size_t)1 << 32) + 50, 1, 48000, NULL, 1);
    toxav_audio_receive_frame_pts_cb_(NULL, 10, (const int16_t *)pcm.data, (size_t)1 << 32, 1, 48000, NULL, 1);
    toxav_audio_receive_frame_pts_cb_(NULL, 10, (const int16_t *)pcm.data, SIZE_MAX, 255, 48000, NULL, 1);

    TEST_ASSERT(guarded_intact(&pcm));
    TEST_ASSERT(videocall_audio_get_samples_in_buffer_slot(0) <= 50);
    TEST_ASSERT(pipes_consistent());

    guarded_free(&pcm);
    TEST_END();
}

static void t_audio_cb_unknown_friend_goes_to_slot0(void)
{
    TEST_BEGIN("t_audio_cb_unknown_friend_goes_to_slot0");
    av_reset();

    int16_t a[100];
    pcm_fill(a, 1, 0, 100);
    feed_audio(55, a, 100, 1);                 /* empty table */

    TEST_EQUAL_LONG(100, videocall_audio_get_samples_in_buffer_slot(0));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(1));
    TEST_EQUAL_LONG(55, global_videocall_audio_acitve_num);

    TEST_END();
}

static void t_audio_ended_call_audio_does_not_leak_into_the_other_call(void)
{
    TEST_BEGIN("t_audio_ended_call_audio_does_not_leak_into_the_other_call");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);

    int16_t a[480], b[480];
    pcm_fill(a, 1, 0, 480);
    pcm_fill(b, 2, 0, 480);
    feed_audio(10, a, 480, 1);
    feed_audio(20, b, 480, 1);

    set_call_slot(10, -1);                       /* call 10 hangs up */
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));

    /* a late frame of the ended call falls back to slot 0 ... */
    feed_audio(10, a, 480, 2);
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(0));
    /* ... but never reaches the call that is still running */
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(1));
    int16_t out[480];
    videocall_audio_read_buffer_slot(480, out, 1);
    TEST_ASSERT(memcmp(out, b, sizeof(b)) == 0);

    TEST_END();
}

/* =========================================================
 * 4. mixing two calls into one playback buffer
 *    b784f45 mix the two calls into one playback buffer
 *    557f4d9 no division by zero and no playback overflow
 *    aca8b42 fix two-call audio playback and pipe accounting
 * ========================================================= */

/* 40 ms at 48 kHz mono */
#define WANT_MS 40
#define WANT_SAMPLES (48 * WANT_MS)

static void mix_expect(const int16_t *a, const int16_t *b, int gain_a, int gain_b, int16_t *out, size_t n)
{
    size_t i;

    for (i = 0; i < n; i++)
    {
        int32_t va = a ? (int32_t)a[i] : 0;
        int32_t vb = b ? (int32_t)b[i] : 0;

        if ((a != NULL) && (gain_a < 100))
        {
            va = (gain_a <= 0) ? 0 : (va * gain_a) / 100;
        }

        if ((b != NULL) && (gain_b < 100))
        {
            vb = (gain_b <= 0) ? 0 : (vb * gain_b) / 100;
        }

        int32_t v = va + vb;
        v = v > 32767 ? 32767 : (v < -32768 ? -32768 : v);
        out[i] = (int16_t)v;
    }
}

static void t_mix_single_call_plays_unchanged(void)
{
    TEST_BEGIN("t_mix_single_call_plays_unchanged");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 5);
    t_mid_calls[MID_AUDIO_PTS] = 0;

    TEST_EQUAL_LONG(0, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0));
    TEST_ASSERT(memcmp(g_play.data, a, sizeof(a)) == 0);
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_EQUAL_LONG(1, t_mid_calls[MID_AUDIO_PTS]);
    TEST_EQUAL_LONG(10, t_mid_last_args[MID_AUDIO_PTS][0]);
    TEST_EQUAL_LONG(WANT_SAMPLES, t_mid_last_args[MID_AUDIO_PTS][1]);
    TEST_EQUAL_LONG(1, t_mid_last_args[MID_AUDIO_PTS][2]);
    TEST_EQUAL_LONG(48000, t_mid_last_args[MID_AUDIO_PTS][3]);
    TEST_EQUAL_LONG(5, t_mid_last_args[MID_AUDIO_PTS][4]);
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));       /* consumed */

    play_buffer_free();
    TEST_END();
}

static void t_mix_two_calls_are_added(void)
{
    TEST_BEGIN("t_mix_two_calls_are_added");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES], b[WANT_SAMPLES], expect[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    pcm_fill(b, 2, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);
    feed_audio(20, b, WANT_SAMPLES, 1);
    mix_expect(a, b, 100, 100, expect, WANT_SAMPLES);

    TEST_EQUAL_LONG(0, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0));
    TEST_ASSERT(memcmp(g_play.data, expect, sizeof(expect)) == 0);
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(1));

    play_buffer_free();
    TEST_END();
}

static void t_mix_only_slot1_has_audio(void)
{
    TEST_BEGIN("t_mix_only_slot1_has_audio");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);

    int16_t b[WANT_SAMPLES];
    pcm_fill(b, 2, 0, WANT_SAMPLES);
    feed_audio(20, b, WANT_SAMPLES, 1);

    NOTE("a quiet primary call must not mute the whole playback");
    TEST_EQUAL_LONG(0, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0));
    TEST_ASSERT(memcmp(g_play.data, b, sizeof(b)) == 0);

    play_buffer_free();
    TEST_END();
}

static void t_mix_a_slot_that_is_slightly_behind_still_contributes(void)
{
    TEST_BEGIN("t_mix_a_slot_that_is_slightly_behind_still_contributes");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES], b[WANT_SAMPLES], expect[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    pcm_fill(b, 2, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);
    feed_audio(20, b, 700, 1);                   /* only 700 of the 1920 wanted */

    int16_t partial[WANT_SAMPLES] = { 0 };
    memcpy(partial, b, 700 * 2);                 /* zero padded */
    mix_expect(a, partial, 100, 100, expect, WANT_SAMPLES);

    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    TEST_ASSERT(memcmp(g_play.data, expect, sizeof(expect)) == 0);

    play_buffer_free();
    TEST_END();
}

static void t_mix_slot_without_assigned_friend_is_not_played(void)
{
    TEST_BEGIN("t_mix_slot_without_assigned_friend_is_not_played");
    av_reset();
    videocall_audio_alloc_peer_buffer();
    play_buffer_new(WANT_SAMPLES);

    int16_t b[WANT_SAMPLES];
    pcm_fill(b, 2, 0, WANT_SAMPLES);
    videocall_audio_add_buffer_slot(b, WANT_SAMPLES, 1);          /* slot 1 has audio but no friend */

    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0));
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0x77));   /* playback buffer untouched */

    play_buffer_free();
    TEST_END();
}

static void t_mix_saturates_instead_of_wrapping(void)
{
    TEST_BEGIN("t_mix_saturates_instead_of_wrapping");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);

    int16_t loud[WANT_SAMPLES], quiet_neg[WANT_SAMPLES];
    int i;

    for (i = 0; i < WANT_SAMPLES; i++)
    {
        loud[i] = (i % 2) ? 32767 : -32768;
        quiet_neg[i] = (i % 2) ? 32767 : -32768;
    }

    feed_audio(10, loud, WANT_SAMPLES, 1);
    feed_audio(20, quiet_neg, WANT_SAMPLES, 1);
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);

    const int16_t *out = (const int16_t *)g_play.data;
    int bad = 0;

    for (i = 0; i < WANT_SAMPLES; i++)
    {
        if (out[i] != ((i % 2) ? 32767 : -32768))
        {
            bad++;
        }
    }

    TEST_EQUAL_LONG(0, bad);

    play_buffer_free();
    TEST_END();
}

static void t_mix_per_call_gain(void)
{
    TEST_BEGIN("t_mix_per_call_gain");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES], b[WANT_SAMPLES], expect[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    pcm_fill(b, 2, 0, WANT_SAMPLES);

    static const int gains[][2] = { { 100, 100 }, { 0, 100 }, { 100, 0 }, { 50, 100 }, { 1, 99 }, { 33, 67 }, { 0, 0 } };
    size_t g;
    int bad = 0;

    for (g = 0; g < sizeof(gains) / sizeof(gains[0]); g++)
    {
        set_call_gain(0, gains[g][0]);
        set_call_gain(1, gains[g][1]);
        feed_audio(10, a, WANT_SAMPLES, 1);
        feed_audio(20, b, WANT_SAMPLES, 1);
        mix_expect(a, b, gains[g][0], gains[g][1], expect, WANT_SAMPLES);
        process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);

        if (memcmp(g_play.data, expect, sizeof(expect)) != 0)
        {
            bad++;
            printf("         gain %d/%d mismatch\n", gains[g][0], gains[g][1]);
        }
    }

    TEST_EQUAL_LONG(0, bad);

    play_buffer_free();
    TEST_END();
}

static void t_mix_gain_helper_edges(void)
{
    TEST_BEGIN("t_mix_gain_helper_edges");
    av_reset();

    int16_t v[4] = { 32767, -32768, 1, -1 };
    int16_t w[4];

    memcpy(w, v, sizeof(v));
    videocall_pcm_gain_percent(w, 4, 100);
    TEST_ASSERT(memcmp(v, w, sizeof(v)) == 0);

    memcpy(w, v, sizeof(v));
    videocall_pcm_gain_percent(w, 4, 250);            /* >100 is not amplified */
    TEST_ASSERT(memcmp(v, w, sizeof(v)) == 0);

    memcpy(w, v, sizeof(v));
    videocall_pcm_gain_percent(w, 4, 0);
    TEST_ASSERT(all_bytes_equal((uint8_t *)w, sizeof(w), 0));

    memcpy(w, v, sizeof(v));
    videocall_pcm_gain_percent(w, 4, INT_MIN);
    TEST_ASSERT(all_bytes_equal((uint8_t *)w, sizeof(w), 0));

    memcpy(w, v, sizeof(v));
    videocall_pcm_gain_percent(w, 4, 50);
    TEST_EQUAL_LONG(16383, w[0]);
    TEST_EQUAL_LONG(-16384, w[1]);
    TEST_EQUAL_LONG(0, w[2]);
    TEST_EQUAL_LONG(0, w[3]);

    videocall_pcm_gain_percent(NULL, 4, 50);
    videocall_pcm_gain_percent(w, 0, 50);

    /* mix: NULL arguments and zero length are ignored */
    int16_t d[2] = { 5, 5 };
    videocall_pcm_mix_add(NULL, d, 2);
    videocall_pcm_mix_add(d, NULL, 2);
    videocall_pcm_mix_add(d, d, 0);
    TEST_EQUAL_LONG(5, d[0]);

    int16_t x[2] = { 32767, -32768 };
    int16_t y[2] = { 1, -1 };
    videocall_pcm_mix_add(x, y, 2);
    TEST_EQUAL_LONG(32767, x[0]);
    TEST_EQUAL_LONG(-32768, x[1]);

    TEST_END();
}

static void t_mix_random_blocks_against_reference(void)
{
    TEST_BEGIN("t_mix_random_blocks_against_reference");
    av_reset();
    rng_seed(0x31337777u);
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);
    videocall_audio_alloc_peer_buffer();

    int errors = 0;
    int first_bad = -1;
    int it;
    uint32_t pos[2] = { 0, 0 };

    for (it = 0; it < 4000; it++)
    {
        /* random amounts of audio arrive for each call, random gains */
        const int gain0 = (rnd() % 3 == 0) ? (int)rnd_range(0, 100) : 100;
        const int gain1 = (rnd() % 3 == 0) ? (int)rnd_range(0, 100) : 100;
        set_call_gain(0, gain0);
        set_call_gain(1, gain1);

        const uint32_t add0 = (rnd() % 4 == 0) ? 0 : rnd_range(1, WANT_SAMPLES + 300);
        const uint32_t add1 = (rnd() % 4 == 0) ? 0 : rnd_range(1, WANT_SAMPLES + 300);
        int16_t a[WANT_SAMPLES + 300], b[WANT_SAMPLES + 300];
        int16_t ea[WANT_SAMPLES], eb[WANT_SAMPLES], expect[WANT_SAMPLES];

        /* what is in each pipe BEFORE this iteration (they may be left over from earlier ones) */
        const uint32_t have0_before = videocall_audio_get_samples_in_buffer_slot(0);
        const uint32_t have1_before = videocall_audio_get_samples_in_buffer_slot(1);

        if (add0)
        {
            pcm_fill(a, 1, pos[0], add0);
            videocall_audio_add_buffer_slot(a, add0, 0);
        }

        if (add1)
        {
            pcm_fill(b, 2, pos[1], add1);
            videocall_audio_add_buffer_slot(b, add1, 1);
        }

        /* reference: read the same amount out of the pipes with the plain read function */
        int16_t snap[JNI_MAX_CALLS][WANT_SAMPLES];
        const uint32_t have0 = videocall_audio_get_samples_in_buffer_slot(0);
        const uint32_t have1 = videocall_audio_get_samples_in_buffer_slot(1);
        const uint32_t take0 = have0 < WANT_SAMPLES ? have0 : WANT_SAMPLES;
        const uint32_t take1 = have1 < WANT_SAMPLES ? have1 : WANT_SAMPLES;

        /* peek by saving pointers, reading, and restoring them */
        size_t save_r0 = global_group_audio_peerbuffers_buffer_start_pos[0];
        size_t save_r1 = global_group_audio_peerbuffers_buffer_start_pos[1];
        memset(snap, 0, sizeof(snap));
        videocall_audio_read_buffer_slot(WANT_SAMPLES, snap[0], 0);
        videocall_audio_read_buffer_slot(WANT_SAMPLES, snap[1], 1);
        global_group_audio_peerbuffers_buffer_start_pos[0] = save_r0;
        global_group_audio_peerbuffers_buffer_start_pos[1] = save_r1;
        (void)have0_before;
        (void)have1_before;

        memcpy(ea, snap[0], sizeof(ea));
        memcpy(eb, snap[1], sizeof(eb));
        mix_expect(have0 ? ea : NULL, have1 ? eb : NULL, gain0, gain1, expect, WANT_SAMPLES);

        memset(g_play.data, 0x77, g_play.size);
        const int ret = process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
        const int any = (have0 > 0) || (have1 > 0);

        if (any)
        {
            if ((ret != 0) || (memcmp(g_play.data, expect, sizeof(expect)) != 0) || !guarded_intact(&g_play))
            {
                errors++;
            }

            /* a slot that had samples is drained by exactly what was played */
            const uint32_t left0 = videocall_audio_get_samples_in_buffer_slot(0);
            const uint32_t left1 = videocall_audio_get_samples_in_buffer_slot(1);

            if ((left0 != have0 - take0) || (left1 != have1 - take1))
            {
                errors++;
            }
        }
        else if ((ret != -1) || !all_bytes_equal(g_play.data, g_play.size, 0x77))
        {
            errors++;
        }

        /* keep the stream positions in step with the dropped/consumed data (only used for fill values) */
        pos[0] += add0 + 1;
        pos[1] += add1 + 1;

        if (!pipes_consistent())
        {
            errors++;
        }

        if ((errors != 0) && (first_bad < 0))
        {
            first_bad = it;
            printf("         first mismatch at iteration %d (add0=%u add1=%u gains %d/%d have %u/%u)\n",
                   it, add0, add1, gain0, gain1, have0, have1);
        }

        if (errors > 20)
        {
            break;
        }
    }

    TEST_EQUAL_LONG(0, errors);
    play_buffer_free();
    TEST_END();
}

/* ---- guards in process_incoming_videocall_audio_on_iterate ---- */

static void t_mix_bad_arguments_return_minus1(void)
{
    TEST_BEGIN("t_mix_bad_arguments_return_minus1");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);

    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 0, 48000, 0));       /* channels 0 */
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, WANT_MS, -1, 48000, 0));
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 0, 0));           /* rate 0 */
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, -48000, 0));
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, 0, 1, 48000, 0));              /* 0 ms */
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, -40, 1, 48000, 0));
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, INT_MIN, INT_MIN, INT_MIN, 0));

    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0x77));
    TEST_EQUAL_LONG(WANT_SAMPLES, videocall_audio_get_samples_in_buffer_slot(0));      /* nothing consumed */

    play_buffer_free();
    TEST_END();
}

static void t_mix_zero_globals_do_not_divide_by_zero(void)
{
    TEST_BEGIN("t_mix_zero_globals_do_not_divide_by_zero");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);

    global_videocall_audio_channels = 0;           /* would be "want_sample_count / 0" */
    global_videocall_audio_sample_rate = 0;

    watchdog_arm(10);
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    watchdog_disarm();

    TEST_EQUAL_LONG(1, global_videocall_audio_channels);
    TEST_EQUAL_LONG(48000, global_videocall_audio_sample_rate);
    TEST_EQUAL_LONG(WANT_SAMPLES, t_mid_last_args[MID_AUDIO_PTS][1]);
    TEST_EQUAL_LONG(1, t_mid_last_args[MID_AUDIO_PTS][2]);
    TEST_EQUAL_LONG(48000, t_mid_last_args[MID_AUDIO_PTS][3]);

    global_videocall_audio_channels = -3;
    global_videocall_audio_sample_rate = -5;
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 1);
    TEST_EQUAL_LONG(1, global_videocall_audio_channels);
    TEST_EQUAL_LONG(48000, global_videocall_audio_sample_rate);

    play_buffer_free();
    TEST_END();
}

static void t_mix_request_bigger_than_the_pipe_is_refused(void)
{
    TEST_BEGIN("t_mix_request_bigger_than_the_pipe_is_refused");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(PIPE_SAMPLES + 5000);        /* a playback buffer big enough, only the pipe limit counts */

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);

    /* PIPE_SAMPLES = 38400: 801 ms at 48k mono is too much, 800 ms is exactly the limit */
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, 801, 1, 48000, 0));
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, 401, 2, 48000, 0));
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0x77));
    TEST_EQUAL_LONG(WANT_SAMPLES, videocall_audio_get_samples_in_buffer_slot(0));

    /* int overflow in sample_rate * want_ms */
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, INT_MAX, 1, INT_MAX, 0));
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, 100000, 8, 192000, 0));
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, INT_MAX, INT_MAX, 48000, 0));
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0x77));

    /* exactly the limit (800 ms mono, 400 ms stereo) is accepted and fits the playback buffer */
    TEST_EQUAL_LONG(0, process_incoming_videocall_audio_on_iterate(1, 800, 1, 48000, 0));
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));

    play_buffer_free();
    TEST_END();
}

static void t_mix_playback_buffer_too_small_is_never_overrun(void)
{
    TEST_BEGIN("t_mix_playback_buffer_too_small_is_never_overrun");
    av_reset();
    set_call_slot(10, 0);

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);

    /* the buffer needs WANT_SAMPLES * 2 bytes. Try every size around it. */
    static const long sizes[] = { 1, 2, 3, WANT_SAMPLES * 2 - 2, WANT_SAMPLES * 2 - 1 };
    size_t i;
    int bad = 0;

    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
    {
        g_play = guarded_new((size_t)sizes[i], 0x77);
        audio_buffer_pcm_2 = g_play.data;
        audio_buffer_pcm_2_size = sizes[i];

        feed_audio(10, a, WANT_SAMPLES, 1);
        const int ret = process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 1);

        if ((ret != -1) || !guarded_intact(&g_play) || !all_bytes_equal(g_play.data, g_play.size, 0x77))
        {
            bad++;
        }

        videocall_audio_clear_peer_buffer();
        play_buffer_free();
    }

    TEST_EQUAL_LONG(0, bad);

    /* also with "send an empty buffer" and an empty pipe */
    g_play = guarded_new(100, 0x77);
    audio_buffer_pcm_2 = g_play.data;
    audio_buffer_pcm_2_size = 100;
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 1);
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0x77));
    play_buffer_free();

    TEST_END();
}

static void t_mix_exact_fit_playback_buffer_works(void)
{
    TEST_BEGIN("t_mix_exact_fit_playback_buffer_works");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(WANT_SAMPLES);       /* exactly WANT_SAMPLES * 2 bytes */

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);

    TEST_EQUAL_LONG(0, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0));
    TEST_ASSERT(memcmp(g_play.data, a, sizeof(a)) == 0);
    TEST_ASSERT(guarded_intact(&g_play));

    play_buffer_free();
    TEST_END();
}

static void t_mix_stereo_and_other_rates(void)
{
    TEST_BEGIN("t_mix_stereo_and_other_rates");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(WANT_SAMPLES * 2);

    /* 20 ms stereo at 48k = 1920 samples; 20 ms mono at 16k would be 320 */
    int16_t a[1920];
    pcm_fill(a, 1, 0, 1920);
    toxav_audio_receive_frame_pts_cb_(NULL, 10, a, 960, 2, 48000, NULL, 1);
    TEST_EQUAL_LONG(0, process_incoming_videocall_audio_on_iterate(1, 20, 2, 48000, 0));
    TEST_ASSERT(memcmp(g_play.data, a, sizeof(a)) == 0);
    TEST_EQUAL_LONG(960, t_mid_last_args[MID_AUDIO_PTS][1]);        /* samples per channel */
    TEST_EQUAL_LONG(2, t_mid_last_args[MID_AUDIO_PTS][2]);

    int16_t b[320];
    pcm_fill(b, 2, 0, 320);
    toxav_audio_receive_frame_pts_cb_(NULL, 10, b, 320, 1, 16000, NULL, 2);
    TEST_EQUAL_LONG(0, process_incoming_videocall_audio_on_iterate(1, 20, 1, 16000, 0));
    TEST_ASSERT(memcmp(g_play.data, b, sizeof(b)) == 0);
    TEST_EQUAL_LONG(16000, t_mid_last_args[MID_AUDIO_PTS][3]);

    play_buffer_free();
    TEST_END();
}

static void t_mix_empty_pipes_send_empty_buffer_only_when_asked(void)
{
    TEST_BEGIN("t_mix_empty_pipes_send_empty_buffer_only_when_asked");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(WANT_SAMPLES);
    videocall_audio_alloc_peer_buffer();

    /* asked to send silence */
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 1));
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0));
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_EQUAL_LONG(1, t_mid_calls[MID_AUDIO_PTS]);
    TEST_EQUAL_LONG(WANT_SAMPLES, t_mid_last_args[MID_AUDIO_PTS][1]);

    /* not asked */
    memset(g_play.data, 0x77, g_play.size);
    TEST_EQUAL_LONG(-1, process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0));
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0x77));
    TEST_EQUAL_LONG(1, t_mid_calls[MID_AUDIO_PTS]);

    play_buffer_free();
    TEST_END();
}

static void t_mix_without_playback_buffer_reports_zero_samples(void)
{
    TEST_BEGIN("t_mix_without_playback_buffer_reports_zero_samples");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    audio_buffer_pcm_2 = NULL;

    int16_t a[480];
    pcm_fill(a, 1, 0, 480);
    feed_audio(10, a, 480, 77);
    t_mid_calls[MID_AUDIO_PTS] = 0;

    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    TEST_EQUAL_LONG(1, t_mid_calls[MID_AUDIO_PTS]);
    TEST_EQUAL_LONG(10, t_mid_last_args[MID_AUDIO_PTS][0]);
    TEST_EQUAL_LONG(0, t_mid_last_args[MID_AUDIO_PTS][1]);          /* sample_count 0 */
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(0));   /* nothing consumed */

    TEST_END();
}

static void t_mix_reports_the_first_active_slot(void)
{
    TEST_BEGIN("t_mix_reports_the_first_active_slot");
    av_reset();
    play_buffer_new(WANT_SAMPLES);

    /* only slot 1 has a call: Java must be told about THAT friend */
    set_call_slot(20, 1);
    int16_t b[WANT_SAMPLES];
    pcm_fill(b, 2, 0, WANT_SAMPLES);
    feed_audio(20, b, WANT_SAMPLES, 4242);
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    TEST_EQUAL_LONG(20, t_mid_last_args[MID_AUDIO_PTS][0]);
    TEST_EQUAL_LONG(4242, t_mid_last_args[MID_AUDIO_PTS][4]);

    /* both active: slot 0 is the primary one */
    set_call_slot(10, 0);
    pcm_fill(b, 3, 0, WANT_SAMPLES);
    feed_audio(10, b, WANT_SAMPLES, 11);
    feed_audio(20, b, WANT_SAMPLES, 22);
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    TEST_EQUAL_LONG(10, t_mid_last_args[MID_AUDIO_PTS][0]);
    TEST_EQUAL_LONG(11, t_mid_last_args[MID_AUDIO_PTS][4]);

    play_buffer_free();
    TEST_END();
}

static void t_mix_missing_scratch_buffers_do_not_crash(void)
{
    TEST_BEGIN("t_mix_missing_scratch_buffers_do_not_crash");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);

    int16_t *saved_mix = videocall_mix_buf;
    videocall_mix_buf = NULL;
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    videocall_mix_buf = saved_mix;

    int16_t *saved_temp = global___audio_group_temp_buf;
    global___audio_group_temp_buf = NULL;
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    global___audio_group_temp_buf = saved_temp;

    TEST_ASSERT(guarded_intact(&g_play));
    play_buffer_free();
    TEST_END();
}

static void t_mix_pipes_freed_while_a_call_is_active(void)
{
    TEST_BEGIN("t_mix_pipes_freed_while_a_call_is_active");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);

    /* group audio (or call teardown) frees the shared pipes under us */
    videocall_audio_free_peer_buffer();

    watchdog_arm(10);
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 1);
    watchdog_disarm();
    NOTE("no pipes: nothing is played, the playback buffer is not touched");
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0x77));
    TEST_ASSERT(guarded_intact(&g_play));
    set_call_slot(10, 0);
    set_call_slot(30, 0);
    set_call_slot(10, -1);
    videocall_audio_clear_peer_buffer();

    play_buffer_free();
    TEST_END();
}

static void t_mix_audio_volume_stage_runs_after_the_mix(void)
{
    TEST_BEGIN("t_mix_audio_volume_stage_runs_after_the_mix");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES], b[WANT_SAMPLES], mixed[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    pcm_fill(b, 2, 0, WANT_SAMPLES);
    mix_expect(a, b, 100, 100, mixed, WANT_SAMPLES);

    /* global volume 0 -> silence */
    audio_play_volume_percent_c = 0;
    feed_audio(10, a, WANT_SAMPLES, 1);
    feed_audio(20, b, WANT_SAMPLES, 1);
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0));

    /* global volume 50 with multiplier 0.5 is applied once, to the mix */
    audio_play_volume_percent_c = 50;
    volumeMultiplier = 0.5f;
    feed_audio(10, a, WANT_SAMPLES, 1);
    feed_audio(20, b, WANT_SAMPLES, 1);
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);

    int i, bad = 0;
    const int16_t *out = (const int16_t *)g_play.data;

    for (i = 0; i < WANT_SAMPLES; i++)
    {
        if (out[i] != (int16_t)(mixed[i] * 0.5f))
        {
            bad++;
        }
    }

    TEST_EQUAL_LONG(0, bad);
    TEST_ASSERT(guarded_intact(&g_play));

    play_buffer_free();
    TEST_END();
}

static void t_audio_buffer2_setter_handles_null_and_empty(void)
{
    TEST_BEGIN("t_audio_buffer2_setter_handles_null_and_empty");
    av_reset();

    tbuf_t *b = tbuf_new(4096);
    SLOT_FUNC(set_1JNI_1audio_1buffer2)(jni_mock_env(), NULL, (jobject)b);
    TEST_ASSERT(audio_buffer_pcm_2 == b->mem);
    TEST_EQUAL_LONG(4096, audio_buffer_pcm_2_size);

    SLOT_FUNC(set_1JNI_1audio_1buffer2)(jni_mock_env(), NULL, NULL);
    TEST_ASSERT(audio_buffer_pcm_2 == NULL);
    TEST_EQUAL_LONG(0, audio_buffer_pcm_2_size);

    SLOT_FUNC(set_1JNI_1audio_1buffer2)(jni_mock_env(), NULL, (jobject)b);
    tbuf_t *heap = tbuf_new(100);
    heap->address = NULL;                 /* not a direct buffer */
    SLOT_FUNC(set_1JNI_1audio_1buffer2)(jni_mock_env(), NULL, (jobject)heap);
    TEST_ASSERT(audio_buffer_pcm_2 == NULL);
    TEST_EQUAL_LONG(0, audio_buffer_pcm_2_size);

    SLOT_FUNC(set_1JNI_1audio_1buffer2)(jni_mock_env(), NULL, (jobject)b);
    tbuf_t *empty = tbuf_new(0);
    SLOT_FUNC(set_1JNI_1audio_1buffer2)(jni_mock_env(), NULL, (jobject)empty);
    TEST_ASSERT(audio_buffer_pcm_2 == NULL);
    TEST_EQUAL_LONG(0, audio_buffer_pcm_2_size);

    tbuf_java_release(b);
    tbuf_java_release(heap);
    tbuf_java_release(empty);
    audio_buffer_pcm_2 = NULL;
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

/* =========================================================
 * 5. a new call must not flush a running call
 *    a011782 a new call must not flush a running call
 * ========================================================= */

static void t_call_cb_first_call_clears_playback_buffer_and_its_pipe(void)
{
    TEST_BEGIN("t_call_cb_first_call_clears_playback_buffer_and_its_pipe");
    av_reset();
    videocall_audio_alloc_peer_buffer();
    play_buffer_new(2000);

    int16_t a[100];
    pcm_fill(a, 1, 0, 100);
    videocall_audio_add_buffer_slot(a, 100, 0);

    toxav_call_cb_(NULL, 10, true, true, NULL);

    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0));          /* stale audio is wiped */
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(0));
    TEST_EQUAL_LONG(1, t_mid_calls[MID_CALL_CB]);
    TEST_EQUAL_LONG(10, t_mid_last_args[MID_CALL_CB][0]);
    TEST_EQUAL_LONG(1, t_mid_last_args[MID_CALL_CB][1]);
    TEST_EQUAL_LONG(1, t_mid_last_args[MID_CALL_CB][2]);

    play_buffer_free();
    TEST_END();
}

static void t_call_cb_second_call_leaves_the_running_call_alone(void)
{
    TEST_BEGIN("t_call_cb_second_call_leaves_the_running_call_alone");
    av_reset();
    set_call_slot(10, 0);                    /* call 10 is running */
    set_call_slot(20, 1);                    /* call 20 is being set up in slot 1 */
    play_buffer_new(2000);

    int16_t a[480], b[480];
    pcm_fill(a, 1, 0, 480);
    pcm_fill(b, 2, 0, 480);
    feed_audio(10, a, 480, 1);
    feed_audio(20, b, 480, 1);
    memset(g_play.data, 0x42, g_play.size);   /* audio that is being played right now */

    toxav_call_cb_(NULL, 20, true, false, NULL);     /* friend 20 is (re)calling */

    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0x42));       /* the running call's playback is not wiped */
    TEST_EQUAL_LONG(480, videocall_audio_get_samples_in_buffer_slot(0));
    TEST_EQUAL_LONG(0, videocall_audio_get_samples_in_buffer_slot(1));  /* the caller's own pipe is cleared */

    int16_t out[480];
    videocall_audio_read_buffer_slot(480, out, 0);
    TEST_ASSERT(memcmp(out, a, sizeof(a)) == 0);

    play_buffer_free();
    TEST_END();
}

static void t_call_cb_same_friend_calling_again_is_not_another_call(void)
{
    TEST_BEGIN("t_call_cb_same_friend_calling_again_is_not_another_call");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(2000);
    memset(g_play.data, 0x42, g_play.size);

    toxav_call_cb_(NULL, 10, true, true, NULL);       /* the only registered call is this friend itself */

    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0));
    play_buffer_free();
    TEST_END();
}

static void t_call_cb_without_playback_buffer_or_pipes(void)
{
    TEST_BEGIN("t_call_cb_without_playback_buffer_or_pipes");
    av_reset();
    audio_buffer_pcm_2 = NULL;

    toxav_call_cb_(NULL, 10, true, true, NULL);
    toxav_call_cb_(NULL, 11, false, true, NULL);
    TEST_EQUAL_LONG(2, t_mid_calls[MID_CALL_CB]);

    TEST_END();
}

/* =========================================================
 * 6. JNI environment and pending exceptions
 *    59818815 never call Java through a null environment
 *    2855cebd clear pending Java exceptions in AV callbacks
 * ========================================================= */

static void t_getenv_without_jvm(void)
{
    TEST_BEGIN("t_getenv_without_jvm");
    av_reset();

    cachedJVM = NULL;
    TEST_ASSERT(real_jni_getenv() == NULL);
    TEST_ASSERT(AttachJava() == NULL);
    TEST_EQUAL_LONG(0, t_vm_getenv_calls);

    TEST_END();
}

static void t_getenv_attached_thread(void)
{
    TEST_BEGIN("t_getenv_attached_thread");
    av_reset();
    cachedJVM = &t_vm;

    t_vm_getenv_result = JNI_OK;
    TEST_ASSERT(real_jni_getenv() == &t_env);
    TEST_EQUAL_LONG(JNI_VERSION_1_6, t_vm_last_version);
    TEST_EQUAL_LONG(0, t_vm_attach_calls);

    TEST_END();
}

static void t_getenv_attaches_a_detached_thread(void)
{
    TEST_BEGIN("t_getenv_attaches_a_detached_thread");
    av_reset();
    cachedJVM = &t_vm;

    t_vm_getenv_result = JNI_EDETACHED;
    TEST_ASSERT(real_jni_getenv() == &t_env);
    TEST_EQUAL_LONG(1, t_vm_attach_calls);

    /* attaching fails: NULL, not garbage */
    t_vm_attach_result = JNI_ERR;
    t_vm_attach_env = (JNIEnv *)0xBAD;       /* a failed attach must not leak this value */
    TEST_ASSERT(real_jni_getenv() == NULL);

    TEST_END();
}

static void t_getenv_wrong_version_or_error_returns_null(void)
{
    TEST_BEGIN("t_getenv_wrong_version_or_error_returns_null");
    av_reset();
    cachedJVM = &t_vm;

    /* GetEnv leaves *penv alone on failure: the old code returned the uninitialized stack value */
    static const jint errs[] = { JNI_EVERSION, JNI_ERR, -4, 1, 12345 };
    size_t i;

    for (i = 0; i < sizeof(errs) / sizeof(errs[0]); i++)
    {
        t_vm_getenv_result = errs[i];
        t_vm_getenv_env = (JNIEnv *)0xDEAD;
        TEST_ASSERT(real_jni_getenv() == NULL);
    }

    TEST_EQUAL_LONG(0, t_vm_attach_calls);
    TEST_END();
}

static void t_exception_helper(void)
{
    TEST_BEGIN("t_exception_helper");
    av_reset();

    jni_clear_pending_exception(NULL);                 /* no crash */
    TEST_EQUAL_LONG(0, t_exception_check_calls);

    t_exception_pending = 0;
    jni_clear_pending_exception(&t_env);
    TEST_EQUAL_LONG(1, t_exception_check_calls);
    TEST_EQUAL_LONG(0, t_exception_clear_calls);
    TEST_EQUAL_LONG(0, t_exception_describe_calls);

    t_exception_pending = 1;
    jni_clear_pending_exception(&t_env);
    TEST_EQUAL_LONG(1, t_exception_describe_calls);    /* logged ... */
    TEST_EQUAL_LONG(1, t_exception_clear_calls);       /* ... and cleared */
    TEST_EQUAL_LONG(0, t_exception_pending);

    TEST_END();
}

/* every Java callback entry point, called with a given environment state */
typedef void (*cb_runner_t)(void);

static void run_call_state(void) { android_toxav_callback_call_state_cb(5, 7); }
static void run_bit_rate(void) { android_toxav_callback_bit_rate_status_cb(5, 48000, 2000000); }
static void run_call_comm(void) { android_toxav_callback_call_comm_cb(5, 3, 4); }
static void run_audio(void) { android_toxav_callback_audio_receive_frame_cb(5, 480, 1, 48000); }
static void run_audio_pts(void) { android_toxav_callback_audio_receive_frame_pts_cb(5, 480, 1, 48000, 99); }
static void run_video(void) { android_toxav_callback_video_receive_frame_cb(5, 640, 480, 640, 320, 320); }
static void run_video_pts(void) { android_toxav_callback_video_receive_frame_pts_cb(5, 640, 480, 640, 320, 320, 99); }
static void run_h264(void) { android_toxav_callback_video_receive_frame_h264_cb(5, 1234); }
static void run_call_cb(void) { android_toxav_callback_call_cb(5, true, false); }

static const struct
{
    const char *name;
    cb_runner_t run;
    int mid;
} all_cbs[] =
{
    { "call_state", run_call_state, MID_CALL_STATE },
    { "bit_rate_status", run_bit_rate, MID_BIT_RATE },
    { "call_comm", run_call_comm, MID_CALL_COMM },
    { "audio_receive_frame", run_audio, MID_AUDIO },
    { "audio_receive_frame_pts", run_audio_pts, MID_AUDIO_PTS },
    { "video_receive_frame", run_video, MID_VIDEO },
    { "video_receive_frame_pts", run_video_pts, MID_VIDEO_PTS },
    { "video_receive_frame_h264", run_h264, MID_H264 },
    { "call", run_call_cb, MID_CALL_CB },
};

#define N_CBS ((int)(sizeof(all_cbs) / sizeof(all_cbs[0])))

static void t_callbacks_without_jni_env_are_dropped(void)
{
    TEST_BEGIN("t_callbacks_without_jni_env_are_dropped");
    av_reset();
    mock_jni_env_ptr = NULL;                 /* jni_getenv() returns NULL on this thread */

    int i;

    for (i = 0; i < N_CBS; i++)
    {
        all_cbs[i].run();
    }

    TEST_EQUAL_LONG(0, A_GET(t_java_calls_total));
    TEST_END();
}

static void t_callbacks_without_main_activity_class_are_dropped(void)
{
    TEST_BEGIN("t_callbacks_without_main_activity_class_are_dropped");
    av_reset();
    MainActivity = NULL;                     /* e.g. before JNI_OnLoad finished, or after unload */

    int i;

    for (i = 0; i < N_CBS; i++)
    {
        all_cbs[i].run();
    }

    TEST_EQUAL_LONG(0, A_GET(t_java_calls_total));
    TEST_EQUAL_LONG(0, t_exception_check_calls);
    TEST_END();
}

static void t_callbacks_call_java_with_the_right_arguments(void)
{
    TEST_BEGIN("t_callbacks_call_java_with_the_right_arguments");
    av_reset();

    int i;

    for (i = 0; i < N_CBS; i++)
    {
        all_cbs[i].run();
        TEST_EQUAL_LONG(1, t_mid_calls[all_cbs[i].mid]);
    }

    TEST_EQUAL_LONG(N_CBS, A_GET(t_java_calls_total));

    TEST_EQUAL_LONG(5, t_mid_last_args[MID_CALL_STATE][0]);
    TEST_EQUAL_LONG(7, t_mid_last_args[MID_CALL_STATE][1]);
    TEST_EQUAL_LONG(48000, t_mid_last_args[MID_BIT_RATE][1]);
    TEST_EQUAL_LONG(2000000, t_mid_last_args[MID_BIT_RATE][2]);
    TEST_EQUAL_LONG(3, t_mid_last_args[MID_CALL_COMM][1]);
    TEST_EQUAL_LONG(4, t_mid_last_args[MID_CALL_COMM][2]);
    TEST_EQUAL_LONG(99, t_mid_last_args[MID_AUDIO_PTS][4]);
    TEST_EQUAL_LONG(640, t_mid_last_args[MID_VIDEO][1]);
    TEST_EQUAL_LONG(99, t_mid_last_args[MID_VIDEO_PTS][6]);
    TEST_EQUAL_LONG(1234, t_mid_last_args[MID_H264][1]);
    TEST_EQUAL_LONG(1, t_mid_last_args[MID_CALL_CB][1]);
    TEST_EQUAL_LONG(0, t_mid_last_args[MID_CALL_CB][2]);

    TEST_END();
}

/* every callback checks for a pending exception AFTER the Java call */
static void t_callbacks_clear_a_pending_exception(void)
{
    TEST_BEGIN("t_callbacks_clear_a_pending_exception");
    av_reset();

    int i;
    int bad = 0;

    for (i = 0; i < N_CBS; i++)
    {
        t_exception_pending = 1;
        t_exception_clear_calls = 0;
        t_exception_clear_after_call_order = -1;
        const int order_before = t_order_counter;

        all_cbs[i].run();

        if (t_exception_clear_calls != 1)
        {
            bad++;
            printf("         %s: exception not cleared\n", all_cbs[i].name);
        }
        else if (t_exception_clear_after_call_order != order_before + 1)
        {
            bad++;
            printf("         %s: exception cleared before the Java call returned\n", all_cbs[i].name);
        }

        if (t_exception_pending)
        {
            bad++;
        }
    }

    TEST_EQUAL_LONG(0, bad);
    TEST_END();
}

static void t_callbacks_do_not_touch_a_healthy_environment(void)
{
    TEST_BEGIN("t_callbacks_do_not_touch_a_healthy_environment");
    av_reset();

    int i;

    for (i = 0; i < N_CBS; i++)
    {
        t_exception_pending = 0;
        all_cbs[i].run();
    }

    TEST_EQUAL_LONG(N_CBS, t_exception_check_calls);
    TEST_EQUAL_LONG(0, t_exception_clear_calls);
    TEST_EQUAL_LONG(0, t_exception_describe_calls);
    TEST_END();
}

/* a throwing Java callback must not stop the next frame of the other call */
static void hook_throw(int mid)
{
    (void)mid;
    A_SET(t_exception_pending, 1);
}

static void t_throwing_video_callback_does_not_break_the_next_frame(void)
{
    TEST_BEGIN("t_throwing_video_callback_does_not_break_the_next_frame");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);

    tbuf_t *b0 = attach_video_buffer(0, 384, 16, 16);
    tbuf_t *b1 = attach_video_buffer(1, 384, 16, 16);
    frame_t fa = frame_solid(16, 16, 0x11);
    frame_t fb = frame_solid(16, 16, 0x22);

    t_java_hook = hook_throw;      /* every Java call "throws" */
    int i;

    for (i = 0; i < 50; i++)
    {
        toxav_video_receive_frame_cb_(NULL, 10, 16, 16, fa.y, fa.u, fa.v, 16, 8, 8, NULL);
        toxav_video_receive_frame_pts_cb_(NULL, 20, 16, 16, fb.y, fb.u, fb.v, 16, 8, 8, NULL, (uint64_t)i);
        TEST_ASSERT_FALSE(t_exception_pending);        /* never left pending for the next JNI call */
    }

    TEST_ASSERT(all_bytes_equal(b0->mem, 384, 0x11));
    TEST_ASSERT(all_bytes_equal(b1->mem, 384, 0x22));
    TEST_EQUAL_LONG(100, A_GET(t_java_calls_total));
    TEST_EQUAL_LONG(100, t_exception_clear_calls);

    frame_free(&fa);
    frame_free(&fb);
    set_video_buf_slot(NULL, 0, 0, 0);
    set_video_buf_slot(NULL, 0, 0, 1);
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

static void t_throwing_audio_callback_does_not_lose_the_audio(void)
{
    TEST_BEGIN("t_throwing_audio_callback_does_not_lose_the_audio");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(WANT_SAMPLES);
    t_java_hook = hook_throw;

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);

    int i;
    int bad = 0;

    for (i = 0; i < 20; i++)
    {
        feed_audio(10, a, WANT_SAMPLES, (uint64_t)i);
        process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);

        if ((memcmp(g_play.data, a, sizeof(a)) != 0) || t_exception_pending)
        {
            bad++;
        }
    }

    TEST_EQUAL_LONG(0, bad);
    play_buffer_free();
    TEST_END();
}

/* =========================================================
 * 7. recursive call audio mutex
 *    7fcc25f make the call audio mutex recursive
 * ========================================================= */

static int g_hook_depth = 0;

static void hook_reenter_from_java(int mid)
{
    /* Java reacts to a callback by calling straight back into JNI */
    if ((mid == MID_AUDIO_PTS) && (g_hook_depth == 0))
    {
        g_hook_depth++;
        set_call_slot(10, 0);
        set_call_slot(20, 1);
        set_call_gain(0, 100);
        videocall_audio_clear_peer_buffer_slot(1);
        g_hook_depth--;
    }
}

static void t_mutex_is_recursive_when_created_like_create_tox(void)
{
    TEST_BEGIN("t_mutex_is_recursive_when_created_like_create_tox");
    av_reset();
    watchdog_arm(10);

    /* the same thread takes it twice */
    TEST_EQUAL_LONG(0, pthread_mutex_lock(&group_audio___mutex));
    TEST_EQUAL_LONG(0, pthread_mutex_lock(&group_audio___mutex));
    TEST_EQUAL_LONG(0, pthread_mutex_unlock(&group_audio___mutex));
    TEST_EQUAL_LONG(0, pthread_mutex_unlock(&group_audio___mutex));

    /* and the JNI entry points work while the caller already holds it */
    pthread_mutex_lock(&group_audio___mutex);
    set_call_slot(10, 0);
    videocall_audio_alloc_peer_buffer();
    videocall_audio_clear_peer_buffer();
    videocall_audio_free_peer_buffer();
    pthread_mutex_unlock(&group_audio___mutex);

    watchdog_disarm();
    TEST_END();
}

static void t_mutex_java_callback_may_call_back_into_jni(void)
{
    TEST_BEGIN("t_mutex_java_callback_may_call_back_into_jni");
    av_reset();
    watchdog_arm(10);
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);

    int16_t a[WANT_SAMPLES];
    pcm_fill(a, 1, 0, WANT_SAMPLES);
    feed_audio(10, a, WANT_SAMPLES, 1);

    t_java_hook = hook_reenter_from_java;
    process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, 0);
    t_java_hook = NULL;
    watchdog_disarm();

    TEST_EQUAL_LONG(1, t_mid_calls[MID_AUDIO_PTS]);
    TEST_EQUAL_LONG(10, call_slot_friend[0]);
    TEST_EQUAL_LONG(20, call_slot_friend[1]);

    play_buffer_free();
    TEST_END();
}

/* =========================================================
 * 8. threads
 *
 * toxcore runs the AV iterate thread and the Java threads at the same
 * time. These tests hammer the shared state from several threads at once
 * and then check the invariants. A deadlock fails via the watchdog; data
 * races show up under ThreadSanitizer (make tsan) and as inconsistent
 * state here.
 * ========================================================= */

typedef struct
{
    int id;
    int iterations;
    volatile int *stop;
    uint32_t seed;
    int errors;
    long counter;
} worker_t;

static volatile int g_stop;

typedef void *(*worker_fn_t)(void *);

static void run_workers(worker_fn_t *fns, worker_t *w, int n, unsigned timeout_s)
{
    pthread_t th[16];
    int i;

    watchdog_arm(timeout_s);

    for (i = 0; i < n; i++)
    {
        pthread_create(&th[i], NULL, fns[i], &w[i]);
    }

    for (i = 0; i < n; i++)
    {
        pthread_join(th[i], NULL);
    }

    watchdog_disarm();
}

/* each thread has its own random generator: rnd() above is not thread safe */
static uint32_t thr_rnd(uint32_t *s)
{
    uint32_t x = *s ? *s : 1;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static void *th_audio_feeder(void *arg)
{
    worker_t *w = (worker_t *)arg;
    const int slot = w->id & 1;
    int16_t buf[1920];
    long k;

    for (k = 0; k < w->iterations; k++)
    {
        const uint32_t n = 1 + (thr_rnd(&w->seed) % 1920);
        pcm_fill(buf, (uint32_t)slot + 1, 0, n);
        toxav_audio_receive_frame_pts_cb_(NULL, (uint32_t)(10 + slot * 10), buf, n, 1, 48000, NULL, (uint64_t)k);
        w->counter += n;
    }

    return NULL;
}

static void *th_iterate(void *arg)
{
    worker_t *w = (worker_t *)arg;
    long k;

    for (k = 0; k < w->iterations; k++)
    {
        process_incoming_videocall_audio_on_iterate(1, WANT_MS, 1, 48000, (int)(k & 1));
    }

    return NULL;
}

static void *th_slot_toggler(void *arg)
{
    worker_t *w = (worker_t *)arg;
    long k;

    for (k = 0; k < w->iterations; k++)
    {
        const int f = (int)(thr_rnd(&w->seed) % 4);
        const int slot = (int)(thr_rnd(&w->seed) % 3) - 1;
        set_call_slot(10 + 10 * (f & 1) + (f >> 1), slot < 0 ? -1 : (slot & 1));
        set_call_gain((int)(thr_rnd(&w->seed) & 1), (int)(thr_rnd(&w->seed) % 101));
    }

    return NULL;
}

static void *th_call_cb(void *arg)
{
    worker_t *w = (worker_t *)arg;
    long k;

    for (k = 0; k < w->iterations; k++)
    {
        toxav_call_cb_(NULL, (uint32_t)(10 + 10 * (thr_rnd(&w->seed) & 1)), true, true, NULL);
    }

    return NULL;
}

static void *th_video_feeder(void *arg)
{
    worker_t *w = (worker_t *)arg;
    frame_t f = frame_solid(16, 16, (uint8_t)(0x20 + w->id));
    long k;

    for (k = 0; k < w->iterations; k++)
    {
        const uint32_t friend_number = (uint32_t)(10 + 10 * (thr_rnd(&w->seed) & 1));

        switch (thr_rnd(&w->seed) % 3)
        {
            case 0:
                toxav_video_receive_frame_cb_(NULL, friend_number, 16, 16, f.y, f.u, f.v, 16, 8, 8, NULL);
                break;

            case 1:
                toxav_video_receive_frame_pts_cb_(NULL, friend_number, 16, 16, f.y, f.u, f.v, 16, 8, 8, NULL, (uint64_t)k);
                break;

            default:
                toxav_video_receive_frame_h264_cb_(NULL, friend_number, f.y, 100, NULL);
                break;
        }
    }

    frame_free(&f);
    return NULL;
}

/* swaps the video buffers like Java does on a resolution change */
static void *th_video_buffer_swapper(void *arg)
{
    worker_t *w = (worker_t *)arg;
    long k;

    for (k = 0; k < w->iterations; k++)
    {
        const int slot = (int)(thr_rnd(&w->seed) & 1);

        if ((thr_rnd(&w->seed) % 8) == 0)
        {
            set_video_buf_slot(NULL, 0, 0, slot);
        }
        else
        {
            attach_video_buffer(slot, 384 + (thr_rnd(&w->seed) % 512), 16, 16);
        }
    }

    return NULL;
}

/* a PCM stream must come out of the pipe as an unbroken, in order stream */
static void t_threads_audio_two_producers_one_consumer(void)
{
    TEST_BEGIN("t_threads_audio_two_producers_one_consumer");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);
    videocall_audio_alloc_peer_buffer();

    worker_t w[3] = { { 0, 30000, &g_stop, 0x1111, 0, 0 },
                      { 1, 30000, &g_stop, 0x2222, 0, 0 },
                      { 2, 30000, &g_stop, 0x3333, 0, 0 } };
    worker_fn_t fns[3] = { th_audio_feeder, th_audio_feeder, th_iterate };

    run_workers(fns, w, 3, 60);

    TEST_ASSERT(pipes_consistent());
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_ASSERT(videocall_audio_get_samples_in_buffer_slot(0) <= PIPE_CAPACITY_SAMPLES);
    TEST_ASSERT(videocall_audio_get_samples_in_buffer_slot(1) <= PIPE_CAPACITY_SAMPLES);
    TEST_ASSERT(t_mid_calls[MID_AUDIO_PTS] > 0);

    play_buffer_free();
    TEST_END();
}

static void t_threads_slot_table_churn_during_audio(void)
{
    TEST_BEGIN("t_threads_slot_table_churn_during_audio");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);
    videocall_audio_alloc_peer_buffer();

    worker_t w[5] = { { 0, 25000, &g_stop, 0xA1, 0, 0 },
                      { 1, 25000, &g_stop, 0xA2, 0, 0 },
                      { 2, 25000, &g_stop, 0xA3, 0, 0 },
                      { 3, 25000, &g_stop, 0xA4, 0, 0 },
                      { 4, 15000, &g_stop, 0xA5, 0, 0 } };
    worker_fn_t fns[5] = { th_audio_feeder, th_audio_feeder, th_iterate, th_slot_toggler, th_call_cb };

    run_workers(fns, w, 5, 90);

    NOTE("a friend never ends up in both slots, pipe positions stay in the ring");
    TEST_ASSERT(call_slot_friend[0] == -1 || call_slot_friend[0] != call_slot_friend[1]);
    TEST_ASSERT(pipes_consistent());
    TEST_ASSERT(guarded_intact(&g_play));

    play_buffer_free();
    TEST_END();
}

static void t_threads_video_buffer_swap_while_frames_arrive(void)
{
    TEST_BEGIN("t_threads_video_buffer_swap_while_frames_arrive");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    attach_video_buffer(0, 512, 16, 16);
    attach_video_buffer(1, 512, 16, 16);

    worker_t w[4] = { { 0, 100000, &g_stop, 0xB1, 0, 0 },
                      { 1, 100000, &g_stop, 0xB2, 0, 0 },
                      { 2, 40000, &g_stop, 0xB3, 0, 0 },
                      { 3, 40000, &g_stop, 0xB4, 0, 0 } };
    worker_fn_t fns[4] = { th_video_feeder, th_video_feeder, th_video_buffer_swapper, th_video_buffer_swapper };

    run_workers(fns, w, 4, 90);

    set_video_buf_slot(NULL, 0, 0, 0);
    set_video_buf_slot(NULL, 0, 0, 1);

    int total = 0, unreleased = 0;
    const int overwritten = tbufs_free_all(&total, &unreleased);
    printf("         %d buffers swapped through, %d global refs\n", total, A_GET(t_newref_calls));

    NOTE("every buffer was given back, none written to after it was released");
    TEST_EQUAL_LONG(0, overwritten);                                    /* no write into a released buffer */
    TEST_EQUAL_LONG(0, unreleased);                                     /* no leak */
    TEST_EQUAL_LONG(A_GET(t_newref_calls), A_GET(t_delref_calls));
    TEST_END();
}

static void t_threads_everything_at_once(void)
{
    TEST_BEGIN("t_threads_everything_at_once");
    av_reset();
    set_call_slot(10, 0);
    set_call_slot(20, 1);
    play_buffer_new(WANT_SAMPLES);
    videocall_audio_alloc_peer_buffer();
    attach_video_buffer(0, 512, 16, 16);
    attach_video_buffer(1, 512, 16, 16);

    worker_t w[8] = { { 0, 20000, &g_stop, 0xC1, 0, 0 },
                      { 1, 20000, &g_stop, 0xC2, 0, 0 },
                      { 2, 20000, &g_stop, 0xC3, 0, 0 },
                      { 3, 20000, &g_stop, 0xC4, 0, 0 },
                      { 4, 10000, &g_stop, 0xC5, 0, 0 },
                      { 5, 50000, &g_stop, 0xC6, 0, 0 },
                      { 6, 15000, &g_stop, 0xC7, 0, 0 },
                      { 7, 20000, &g_stop, 0xC8, 0, 0 } };
    worker_fn_t fns[8] = { th_audio_feeder, th_audio_feeder, th_iterate, th_slot_toggler,
                           th_call_cb, th_video_feeder, th_video_buffer_swapper, th_iterate };

    run_workers(fns, w, 8, 120);

    TEST_ASSERT(pipes_consistent());
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_ASSERT(call_slot_friend[0] == -1 || call_slot_friend[0] != call_slot_friend[1]);

    set_video_buf_slot(NULL, 0, 0, 0);
    set_video_buf_slot(NULL, 0, 0, 1);
    int unreleased = 0;
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, &unreleased));
    TEST_EQUAL_LONG(0, unreleased);

    play_buffer_free();
    TEST_END();
}


/* Java callback that checks "can another thread take the mutex right now?" */
static int g_hook_lock_ok = 0;

static void *th_try_lock_once(void *arg)
{
    (void)arg;

    if (pthread_mutex_trylock(&group_audio___mutex) == 0)
    {
        g_hook_lock_ok = 1;
        pthread_mutex_unlock(&group_audio___mutex);
    }

    return NULL;
}

static void hook_try_lock_from_other_thread(int mid)
{
    pthread_t thread;

    if (mid == MID_CALL_CB)
    {
        pthread_create(&thread, NULL, th_try_lock_once, NULL);
        pthread_join(thread, NULL);
    }
}

/* =========================================================
 * 9. the call audio mutex is really taken
 *
 * Idea of every test here: THIS thread owns the mutex, then another thread
 * calls the function under test. If the function takes the mutex like it
 * should, it has to WAIT until we unlock. If it does not take the mutex, it
 * finishes right away - and the test fails.
 * ========================================================= */

typedef void (*blocked_call_fn_t)(void);

static blocked_call_fn_t g_blocked_fn = NULL;
static int g_blocked_done = 0;

static void *th_blocked_caller(void *arg)
{
    (void)arg;
    g_blocked_fn();
    A_SET(g_blocked_done, 1);
    return NULL;
}

/* optional extra check that runs WHILE this thread owns the mutex and the
 * other thread is waiting. Returns 1 when everything is fine. */
typedef int (*while_held_check_fn_t)(void);

/* returns 1 when fn waited for the mutex (and the extra check, if any, was
 * fine), 0 when it ran without it */
static int call_waits_for_the_mutex_and_check(blocked_call_fn_t fn, while_held_check_fn_t check)
{
    pthread_t thread;
    int waited = 0;
    int check_ok = 1;

    A_SET(g_blocked_done, 0);
    g_blocked_fn = fn;

    watchdog_arm(10);
    pthread_mutex_lock(&group_audio___mutex);
    pthread_create(&thread, NULL, th_blocked_caller, NULL);

    /* give the other thread plenty of time to (wrongly) get through */
    usleep(100 * 1000);
    waited = (A_GET(g_blocked_done) == 0);

    if (check != NULL)
    {
        check_ok = check();
    }

    pthread_mutex_unlock(&group_audio___mutex);
    pthread_join(thread, NULL);
    watchdog_disarm();

    /* once we unlock, the call must finish */
    return waited && check_ok && (A_GET(g_blocked_done) == 1);
}

static int call_waits_for_the_mutex(blocked_call_fn_t fn)
{
    return call_waits_for_the_mutex_and_check(fn, NULL);
}

static void blocked_fn_slot_for_friend(void)
{
    (void)slot_for_friend(10);
}

static void blocked_fn_call_cb(void)
{
    toxav_call_cb_(NULL, 10, true, true, NULL);
}

static void blocked_fn_video_cb(void)
{
    frame_t f = frame_solid(16, 16, 0x31);
    toxav_video_receive_frame_cb_(NULL, 10, 16, 16, f.y, f.u, f.v, 16, 8, 8, NULL);
    frame_free(&f);
}

static void blocked_fn_video_h264_cb(void)
{
    uint8_t nal[10] = { 0 };
    toxav_video_receive_frame_h264_cb_(NULL, 10, nal, 10, NULL);
}

static void blocked_fn_audio_buffer2(void)
{
    SLOT_FUNC(set_1JNI_1audio_1buffer2)(jni_mock_env(), NULL, NULL);
}

/* the playback buffer is filled with 0x42 by the test, a clear would make it 0 */
static int check_playback_buffer_untouched(void)
{
    return all_bytes_equal(g_play.data, g_play.size, 0x42);
}

static void blocked_fn_gain_setter(void)
{
    set_call_gain(0, 30);
}

/* the gain of slot 0 is 100 when the test starts, the setter would make it 30 */
static int check_gain_not_changed_yet(void)
{
    return audio_in_slot[0].play_gain_percent == 100;
}

static void t_mutex_gain_setter_waits_for_the_mutex(void)
{
    TEST_BEGIN("t_mutex_gain_setter_waits_for_the_mutex");
    av_reset();

    NOTE("while we own the mutex, the gain must not change yet");
    TEST_ASSERT(call_waits_for_the_mutex_and_check(blocked_fn_gain_setter, check_gain_not_changed_yet));

    NOTE("and the new gain is stored once the mutex is free");
    TEST_EQUAL_LONG(30, audio_in_slot[0].play_gain_percent);
    TEST_EQUAL_LONG(100, audio_in_slot[1].play_gain_percent);
    TEST_END();
}

static void t_mutex_slot_for_friend_waits_for_the_mutex(void)
{
    TEST_BEGIN("t_mutex_slot_for_friend_waits_for_the_mutex");
    av_reset();
    set_call_slot(10, 1);

    TEST_ASSERT(call_waits_for_the_mutex(blocked_fn_slot_for_friend));
    TEST_END();
}

static void t_mutex_video_callbacks_wait_for_the_mutex(void)
{
    TEST_BEGIN("t_mutex_video_callbacks_wait_for_the_mutex");
    av_reset();
    set_call_slot(10, 0);

    NOTE("the video callbacks look up the slot table too");
    TEST_ASSERT(call_waits_for_the_mutex(blocked_fn_video_cb));
    TEST_ASSERT(call_waits_for_the_mutex(blocked_fn_video_h264_cb));
    TEST_END();
}

static void t_mutex_call_cb_waits_for_the_mutex(void)
{
    TEST_BEGIN("t_mutex_call_cb_waits_for_the_mutex");
    av_reset();
    set_call_slot(10, 0);
    play_buffer_new(2000);
    memset(g_play.data, 0x42, g_play.size);

    NOTE("while we own the mutex, toxav_call_cb_() must not touch the playback buffer yet");
    TEST_ASSERT(call_waits_for_the_mutex_and_check(blocked_fn_call_cb, check_playback_buffer_untouched));

    NOTE("and it still does its job: the playback buffer is cleared, Java is told");
    TEST_ASSERT(all_bytes_equal(g_play.data, g_play.size, 0));
    TEST_ASSERT(guarded_intact(&g_play));
    TEST_ASSERT(t_mid_calls[MID_CALL_CB] >= 1);

    play_buffer_free();
    TEST_END();
}

static void t_mutex_call_cb_calls_java_outside_the_mutex(void)
{
    TEST_BEGIN("t_mutex_call_cb_calls_java_outside_the_mutex");
    av_reset();
    watchdog_arm(10);
    set_call_slot(10, 0);

    /* The mutex is recursive, so a callback that locks it again would not
     * hang. To see whether Java is called OUTSIDE the mutex, another thread
     * has to be able to take it while the Java callback runs. */
    t_java_hook = hook_try_lock_from_other_thread;
    g_hook_lock_ok = 0;
    toxav_call_cb_(NULL, 10, true, true, NULL);
    t_java_hook = NULL;
    watchdog_disarm();

    TEST_EQUAL_LONG(1, g_hook_lock_ok);
    TEST_END();
}

static void t_mutex_audio_buffer2_setter_waits_for_the_mutex(void)
{
    TEST_BEGIN("t_mutex_audio_buffer2_setter_waits_for_the_mutex");
    av_reset();

    TEST_ASSERT(call_waits_for_the_mutex(blocked_fn_audio_buffer2));
    TEST_END();
}

/* pointer and size of the playback buffer must always match */
static void *th_buffer2_swapper(void *arg)
{
    worker_t *w = (worker_t *)arg;
    long k;

    for (k = 0; k < w->iterations; k++)
    {
        tbuf_t *b = tbuf_new((thr_rnd(&w->seed) & 1) ? 4096 : 64);
        SLOT_FUNC(set_1JNI_1audio_1buffer2)(jni_mock_env(), NULL, (jobject)b);
        tbuf_java_release(b);
    }

    return NULL;
}

static void *th_buffer2_reader(void *arg)
{
    worker_t *w = (worker_t *)arg;
    long k;

    for (k = 0; k < w->iterations; k++)
    {
        pthread_mutex_lock(&group_audio___mutex);

        /* a pointer is only allowed together with a size, and the other way round */
        if ((audio_buffer_pcm_2 == NULL) != (audio_buffer_pcm_2_size == 0))
        {
            w->errors++;
        }

        pthread_mutex_unlock(&group_audio___mutex);
    }

    return NULL;
}

static void t_threads_playback_buffer_pointer_and_size_stay_together(void)
{
    TEST_BEGIN("t_threads_playback_buffer_pointer_and_size_stay_together");
    av_reset();

    worker_t w[3] = { { 0, 20000, &g_stop, 0xD1, 0, 0 },
                      { 1, 20000, &g_stop, 0xD2, 0, 0 },
                      { 2, 60000, &g_stop, 0xD3, 0, 0 } };
    worker_fn_t fns[3] = { th_buffer2_swapper, th_buffer2_swapper, th_buffer2_reader };

    run_workers(fns, w, 3, 60);

    TEST_EQUAL_LONG(0, w[2].errors);

    audio_buffer_pcm_2 = NULL;
    audio_buffer_pcm_2_size = 0;
    TEST_EQUAL_LONG(0, tbufs_free_all(NULL, NULL));
    TEST_END();
}

/* =========================================================
 * Suite
 * ========================================================= */

void run_av_call_slots_tests(void)
{
    harness_suite_begin("av_call_slots: call slot table");
    t_slot_unknown_friend_defaults_to_slot0();
    t_slot_assign_and_lookup();
    t_slot_friend_never_owns_two_slots();
    t_slot_new_friend_replaces_occupant();
    t_slot_reassigning_same_friend_keeps_audio();
    t_slot_moving_friend_clears_the_pipe_it_left();
    t_slot_remove_frees_slot_and_resets_state();
    t_slot_remove_of_slot1_leaves_slot0_alias_alone();
    t_slot_remove_unknown_friend_is_noop();
    t_slot_invalid_arguments_are_ignored();
    t_slot_large_friend_numbers_do_not_break_the_table();
    t_slot_gain_bounds();
    t_slot_random_operations_match_model();
    harness_suite_end();

    harness_suite_begin("av_call_slots: incoming video");
    t_video_copy_exact_fit();
    t_video_copy_one_byte_short_clears_and_does_not_overflow();
    t_video_copy_one_byte_more_than_needed();
    t_video_copy_strides_larger_than_width();
    t_video_copy_negative_strides_use_the_absolute_value();
    t_video_copy_odd_dimensions();
    t_video_copy_extreme_strides_are_rejected();
    t_video_copy_stride_65536_is_the_last_accepted_value();
    t_video_copy_dimension_limits();
    t_video_copy_null_arguments();
    t_video_copy_fuzz_against_model();
    t_video_slot_helper_ignores_bad_slot_numbers();
    t_video_slot_without_buffer_is_a_noop();
    t_video_frames_land_in_the_callers_slot();
    t_video_pts_frames_land_in_the_callers_slot();
    t_video_h264_frames_land_in_the_callers_slot();
    t_video_java_callback_still_runs_without_buffer();
    t_video_java_callback_runs_outside_the_video_mutex();
    harness_suite_end();

    harness_suite_begin("av_call_slots: video slot buffers");
    t_vbuf_bad_slot_returns_0_and_changes_nothing();
    t_vbuf_no_jni_environment_returns_0();
    t_vbuf_stores_buffer_and_returns_capacity();
    t_vbuf_slot0_keeps_the_old_globals_in_sync();
    t_vbuf_old_entry_point_is_slot0();
    t_vbuf_replacing_gives_the_old_buffer_back_exactly_once();
    t_vbuf_set_same_buffer_twice_does_not_free_it();
    t_vbuf_not_a_usable_direct_buffer_means_no_buffer();
    t_vbuf_global_ref_failure_keeps_the_working_buffer();
    t_vbuf_random_swaps_balance_the_references();
    harness_suite_end();

    harness_suite_begin("av_call_slots: audio pipes");
    t_pipe_alloc_creates_one_pipe_per_slot();
    t_pipe_alloc_twice_does_not_leak_or_keep_old_data();
    t_pipe_alloc_replaces_a_smaller_group_audio_allocation();
    t_pipe_free_resets_everything();
    t_pipe_everything_is_safe_without_pipes();
    t_pipe_partially_missing_pointers_count_as_not_ready();
    t_pipe_alloc_out_of_memory_leaves_nothing_half_done();
    t_pipe_samples_are_counted_in_samples_not_bytes();
    t_pipe_group_audio_sample_count_uses_the_same_units();
    t_pipe_roundtrip_per_slot_is_isolated();
    t_pipe_short_read_is_padded_with_silence();
    t_pipe_read_edge_arguments();
    t_pipe_write_edge_arguments();
    t_pipe_wraparound_at_every_offset();
    t_pipe_full_pipe_drops_the_oldest_samples();
    t_pipe_overflow_in_one_slot_never_touches_the_other();
    t_pipe_random_stress_against_reference_fifo();
    harness_suite_end();

    harness_suite_begin("av_call_slots: incoming audio callbacks");
    t_audio_cb_routes_by_friend();
    t_audio_cb_slot0_keeps_the_old_globals();
    t_audio_cb_zero_rate_and_channels_fall_back_to_sane_values();
    t_audio_cb_oversized_frame_is_dropped();
    t_audio_cb_huge_sample_count_does_not_overread();
    t_audio_cb_unknown_friend_goes_to_slot0();
    t_audio_ended_call_audio_does_not_leak_into_the_other_call();
    harness_suite_end();

    harness_suite_begin("av_call_slots: two call audio mixing");
    t_mix_single_call_plays_unchanged();
    t_mix_two_calls_are_added();
    t_mix_only_slot1_has_audio();
    t_mix_a_slot_that_is_slightly_behind_still_contributes();
    t_mix_slot_without_assigned_friend_is_not_played();
    t_mix_saturates_instead_of_wrapping();
    t_mix_per_call_gain();
    t_mix_gain_helper_edges();
    t_mix_random_blocks_against_reference();
    t_mix_bad_arguments_return_minus1();
    t_mix_zero_globals_do_not_divide_by_zero();
    t_mix_request_bigger_than_the_pipe_is_refused();
    t_mix_playback_buffer_too_small_is_never_overrun();
    t_mix_exact_fit_playback_buffer_works();
    t_mix_stereo_and_other_rates();
    t_mix_empty_pipes_send_empty_buffer_only_when_asked();
    t_mix_without_playback_buffer_reports_zero_samples();
    t_mix_reports_the_first_active_slot();
    t_mix_missing_scratch_buffers_do_not_crash();
    t_mix_pipes_freed_while_a_call_is_active();
    t_mix_audio_volume_stage_runs_after_the_mix();
    t_audio_buffer2_setter_handles_null_and_empty();
    harness_suite_end();

    harness_suite_begin("av_call_slots: new call must not flush a call");
    t_call_cb_first_call_clears_playback_buffer_and_its_pipe();
    t_call_cb_second_call_leaves_the_running_call_alone();
    t_call_cb_same_friend_calling_again_is_not_another_call();
    t_call_cb_without_playback_buffer_or_pipes();
    harness_suite_end();

    harness_suite_begin("av_call_slots: JNI environment and exceptions");
    t_getenv_without_jvm();
    t_getenv_attached_thread();
    t_getenv_attaches_a_detached_thread();
    t_getenv_wrong_version_or_error_returns_null();
    t_exception_helper();
    t_callbacks_without_jni_env_are_dropped();
    t_callbacks_without_main_activity_class_are_dropped();
    t_callbacks_call_java_with_the_right_arguments();
    t_callbacks_clear_a_pending_exception();
    t_callbacks_do_not_touch_a_healthy_environment();
    t_throwing_video_callback_does_not_break_the_next_frame();
    t_throwing_audio_callback_does_not_lose_the_audio();
    harness_suite_end();

    harness_suite_begin("av_call_slots: recursive mutex");
    t_mutex_is_recursive_when_created_like_create_tox();
    t_mutex_java_callback_may_call_back_into_jni();
    harness_suite_end();

    harness_suite_begin("av_call_slots: call audio mutex is taken");
    t_mutex_slot_for_friend_waits_for_the_mutex();
    t_mutex_video_callbacks_wait_for_the_mutex();
    t_mutex_call_cb_waits_for_the_mutex();
    t_mutex_call_cb_calls_java_outside_the_mutex();
    t_mutex_audio_buffer2_setter_waits_for_the_mutex();
    t_mutex_gain_setter_waits_for_the_mutex();
    t_threads_playback_buffer_pointer_and_size_stay_together();
    harness_suite_end();

    harness_suite_begin("av_call_slots: multithreaded stress");
    t_threads_audio_two_producers_one_consumer();
    t_threads_slot_table_churn_during_audio();
    t_threads_video_buffer_swap_while_frames_arrive();
    t_threads_everything_at_once();
    harness_suite_end();

    av_cleanup();
}
