/* Tests for jni-c-toxcore.c that use it the way the Java app does, without
 * Java: the fake JVM in fake_jvm.c plays the Java side.
 *
 * The glue code has one Tox instance in globals, so this program is "the
 * app". The other end is a plain toxcore instance ("remote") made here,
 * on localhost.
 *
 * Meant to be compiled with Fil-C together with jni-c-toxcore.c, toxcore
 * and all codecs: every memory error in any of them stops the test.
 */
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <tox/tox.h>
#include <tox/toxav.h>

#ifdef __FILC__
#include <stdfil.h>
#endif

#include "fake_jvm.h"
#include "frame_444.h"
#include "glue_functions.h"

/* ---------------------------------------------------------------------- */
/* tiny test framework */

static int checks_ok = 0;
static int checks_failed = 0;
static const char *current_test = "";

#define CHECK(cond) \
    do { \
        if (cond) { \
            ++checks_ok; \
        } else { \
            ++checks_failed; \
            printf("    FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        } \
    } while (0)

/* A watchdog: when one test takes too long (a deadlock), say where all the
 * threads are (only Fil-C can do that from inside) and stop. */
#define WATCHDOG_SECONDS 240
static volatile time_t test_started_at = 0;

static void *watchdog_thread(void *arg)
{
    while (true) {
        sleep(2);

        if (test_started_at != 0 && time(NULL) - test_started_at > WATCHDOG_SECONDS) {
            printf("WATCHDOG: test \"%s\" hangs since %d seconds\n", current_test, WATCHDOG_SECONDS);
            fflush(stdout);
#ifdef __FILC__
            zdump_stacks();
#endif
            _exit(3);
        }
    }

    return NULL;
}

static void test_start(const char *name)
{
    current_test = name;
    test_started_at = time(NULL);
    printf("TEST %s\n", name);
    fflush(stdout);
}

/* every test ends with this: the glue must have followed the JNI rules */
static void test_end(void)
{
    if (fj_violations() != 0) {
        ++checks_failed;
        printf("    FAILED: %d JNI rule violations in %s\n", fj_violations(), current_test);
        fj_clear_violations();
    } else {
        ++checks_ok;
    }

    if (fj_outstanding_pins() != 0) {
        ++checks_failed;
        printf("    FAILED: %d strings or arrays were not released in %s\n", fj_outstanding_pins(), current_test);
    } else {
        ++checks_ok;
    }
}

static uint64_t now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
}

/* ---------------------------------------------------------------------- */
/* the remote peer: plain toxcore */

static Tox *remote = NULL;
static ToxAV *remote_av = NULL;
static uint32_t remote_friend = UINT32_MAX;

static int remote_messages = 0;
static char remote_last_message[TOX_MAX_MESSAGE_LENGTH + 1];
static int remote_lossless = 0;
static uint8_t remote_last_lossless[TOX_MAX_CUSTOM_PACKET_SIZE];
static size_t remote_last_lossless_len = 0;
static uint8_t remote_file[70000];
static uint64_t remote_file_received = 0;
static uint64_t remote_file_size = 0;
static uint32_t remote_file_kind = 0;
static bool remote_file_done = false;
static const uint8_t *remote_send_data = NULL;
static size_t remote_send_size = 0;
static bool remote_send_done = false;
static int remote_calls = 0;
static int remote_video_frames = 0;
static int remote_audio_frames = 0;
static uint32_t remote_call_state = 0;

static void remote_friend_request_cb(Tox *tox, const uint8_t *public_key, const uint8_t *message, size_t length,
                                     void *user_data)
{
    remote_friend = tox_friend_add_norequest(tox, public_key, NULL);
}

static void remote_friend_message_cb(Tox *tox, uint32_t friend_number, Tox_Message_Type type, const uint8_t *message,
                                     size_t length, void *user_data)
{
    ++remote_messages;
    memset(remote_last_message, 0, sizeof(remote_last_message));
    memcpy(remote_last_message, message, length < TOX_MAX_MESSAGE_LENGTH ? length : TOX_MAX_MESSAGE_LENGTH);
}

static void remote_lossless_cb(Tox *tox, uint32_t friend_number, const uint8_t *data, size_t length, void *user_data)
{
    ++remote_lossless;
    remote_last_lossless_len = length < sizeof(remote_last_lossless) ? length : sizeof(remote_last_lossless);
    memcpy(remote_last_lossless, data, remote_last_lossless_len);
}

static void remote_file_recv_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint32_t kind,
                                uint64_t file_size, const uint8_t *filename, size_t filename_length, void *user_data)
{
    remote_file_size = file_size;
    remote_file_kind = kind;
    remote_file_received = 0;
    remote_file_done = false;
    tox_file_control(tox, friend_number, file_number, TOX_FILE_CONTROL_RESUME, NULL);
}

static void remote_file_recv_chunk_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint64_t position,
                                      const uint8_t *data, size_t length, void *user_data)
{
    if (length == 0) {
        remote_file_done = true;
        return;
    }

    if (position + length <= sizeof(remote_file)) {
        memcpy(remote_file + position, data, length);
        remote_file_received += length;
    }
}

static void remote_file_chunk_request_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint64_t position,
        size_t length, void *user_data)
{
    if (length == 0) {
        remote_send_done = true;
        return;
    }

    if (remote_send_data != NULL && position + length <= remote_send_size) {
        tox_file_send_chunk(tox, friend_number, file_number, position, remote_send_data + position, length, NULL);
    }
}

static void remote_call_cb(ToxAV *av, uint32_t friend_number, bool audio_enabled, bool video_enabled, void *user_data)
{
    ++remote_calls;
    toxav_answer(av, friend_number, 48, 500, NULL);
}

static void remote_call_state_cb(ToxAV *av, uint32_t friend_number, uint32_t state, void *user_data)
{
    remote_call_state = state;
}

static void remote_video_cb(ToxAV *av, uint32_t friend_number, uint16_t width, uint16_t height, const uint8_t *y,
                            const uint8_t *u, const uint8_t *v, int32_t ystride, int32_t ustride, int32_t vstride,
                            void *user_data)
{
    volatile uint8_t sum = 0;

    for (uint32_t row = 0; row < height; ++row) {
        for (uint32_t col = 0; col < width; ++col) {
            sum ^= y[row * (uint32_t)(ystride < 0 ? -ystride : ystride) + col];
        }
    }

    ++remote_video_frames;
}

static void remote_audio_cb(ToxAV *av, uint32_t friend_number, const int16_t *pcm, size_t sample_count,
                            uint8_t channels, uint32_t sampling_rate, void *user_data)
{
    volatile int16_t sum = 0;

    for (size_t i = 0; i < sample_count * channels; ++i) {
        sum ^= pcm[i];
    }

    ++remote_audio_frames;
}

static void remote_start(void)
{
    struct Tox_Options *options = tox_options_new(NULL);
    tox_options_set_ipv6_enabled(options, false);
    tox_options_set_local_discovery_enabled(options, false);
    tox_options_set_start_port(options, 36000);
    tox_options_set_end_port(options, 36100);
    remote = tox_new(options, NULL);
    tox_options_free(options);

    if (remote == NULL) {
        printf("FATAL: can not make the remote tox\n");
        exit(2);
    }

    tox_callback_friend_request(remote, remote_friend_request_cb);
    tox_callback_friend_message(remote, remote_friend_message_cb);
    tox_callback_friend_lossless_packet(remote, remote_lossless_cb);
    tox_callback_file_recv(remote, remote_file_recv_cb);
    tox_callback_file_recv_chunk(remote, remote_file_recv_chunk_cb);
    tox_callback_file_chunk_request(remote, remote_file_chunk_request_cb);
    tox_self_set_name(remote, (const uint8_t *)"remote peer", 11, NULL);

    remote_av = toxav_new(remote, NULL);

    if (remote_av == NULL) {
        printf("FATAL: can not make the remote toxav\n");
        exit(2);
    }

    toxav_callback_call(remote_av, remote_call_cb, NULL);
    toxav_callback_call_state(remote_av, remote_call_state_cb, NULL);
    toxav_callback_video_receive_frame(remote_av, remote_video_cb, NULL);
    toxav_callback_audio_receive_frame(remote_av, remote_audio_cb, NULL);
}

static void to_hex(char *out, const uint8_t *in, size_t len)
{
    static const char digits[] = "0123456789ABCDEF";

    for (size_t i = 0; i < len; ++i) {
        out[i * 2] = digits[in[i] >> 4];
        out[i * 2 + 1] = digits[in[i] & 0x0f];
    }

    out[len * 2] = '\0';
}

/* ---------------------------------------------------------------------- */
/* the "Java app" side */

static JNIEnv *env;
static jobject thiz;

/* Runs both ends for some time, like the app's iterate loop does. */
static void pump(unsigned ms)
{
    const uint64_t end = now_ms() + ms;

    do {
        J(tox_1iterate)(env, thiz);
        tox_iterate(remote, NULL);

        if (remote_av != NULL) {
            toxav_iterate(remote_av);
        }

        usleep(4000);
    } while (now_ms() < end);
}

/* Runs both ends until cond() is true. Returns false after timeout_ms. */
static bool pump_until(bool (*cond)(void), unsigned timeout_ms)
{
    const uint64_t end = now_ms() + timeout_ms;

    while (!cond()) {
        if (now_ms() > end) {
            return false;
        }

        pump(20);
    }

    return true;
}

/* Java code in callbacks: what the app does when toxcore reports something */

static void hook_friend_request(JNIEnv *e, const fj_call *call)
{
    /* (String public_key, String message, long length): accept the friend */
    jstring pk = fj_new_string(call->args[0].str);
    J(tox_1friend_1add_1norequest)(e, thiz, pk);
}

static uint8_t app_file[70000];
static uint64_t app_file_received = 0;
static bool app_file_done = false;

static void hook_file_recv(JNIEnv *e, const fj_call *call)
{
    /* (long friend, long file, int kind, long size, String name, long name_length) */
    app_file_received = 0;
    app_file_done = false;
    J(tox_1file_1control)(e, thiz, call->args[0].i, call->args[1].i, TOX_FILE_CONTROL_RESUME);
}

static void hook_file_recv_chunk(JNIEnv *e, const fj_call *call)
{
    /* (long friend, long file, long position, byte[] data, long length) */
    const uint64_t position = (uint64_t)call->args[2].i;
    const size_t length = (size_t)call->args[4].i;

    if (length == 0) {
        app_file_done = true;
        return;
    }

    if (call->args[3].bytes != NULL && call->args[3].len >= length && position + length <= sizeof(app_file)) {
        memcpy(app_file + position, call->args[3].bytes, length);
        app_file_received += length;
    }
}

static const uint8_t *app_send_data = NULL;
static size_t app_send_size = 0;
static bool app_send_done = false;

static void hook_file_chunk_request(JNIEnv *e, const fj_call *call)
{
    /* (long friend, long file, long position, long length) */
    const uint64_t position = (uint64_t)call->args[2].i;
    const size_t length = (size_t)call->args[3].i;

    if (length == 0) {
        app_send_done = true;
        return;
    }

    if (app_send_data == NULL || position + length > app_send_size) {
        return;
    }

    /* the app reads the file into a direct ByteBuffer and hands that over */
    jobject buffer = fj_new_direct_buffer(length);
    memcpy(fj_bytes(buffer), app_send_data + position, length);
    J(tox_1file_1send_1chunk)(e, thiz, call->args[0].i, call->args[1].i, (jlong)position, buffer, (jlong)length);
}

static void fill_pattern(uint8_t *data, size_t len, uint8_t seed)
{
    for (size_t i = 0; i < len; ++i) {
        data[i] = (uint8_t)(seed + i * 7 + (i >> 8));
    }
}

/* ---------------------------------------------------------------------- */
/* conditions for pump_until() */

static bool cond_app_online(void)
{
    return fj_call_count("android_tox_callback_self_connection_status_cb_method") > 0
           && J(tox_1self_1get_1connection_1status)(env, thiz) != TOX_CONNECTION_NONE;
}

static bool cond_friends_connected(void)
{
    return remote_friend != UINT32_MAX
           && tox_friend_get_connection_status(remote, remote_friend, NULL) != TOX_CONNECTION_NONE
           && J(tox_1self_1get_1friend_1list_1size)(env, thiz) == 1
           && J(tox_1friend_1get_1connection_1status)(env, thiz, 0) != TOX_CONNECTION_NONE;
}

static int want_count = 0;
static const char *want_method = "";

static bool cond_java_called(void)
{
    return fj_call_count(want_method) >= want_count;
}

static bool wait_java_call(const char *method, int count, unsigned timeout_ms)
{
    want_method = method;
    want_count = count;
    return pump_until(cond_java_called, timeout_ms);
}

static int want_remote_messages = 0;

static bool cond_remote_message(void)
{
    return remote_messages >= want_remote_messages;
}

static int want_remote_lossless = 0;

static bool cond_remote_lossless(void)
{
    return remote_lossless >= want_remote_lossless;
}

static bool cond_app_file_done(void)
{
    return app_file_done;
}

static bool cond_remote_file_done(void)
{
    return remote_file_done && app_send_done;
}

static bool cond_call_running(void)
{
    return remote_calls > 0 && fj_call_count("android_toxav_callback_call_state_cb_method") > 0;
}

static bool cond_remote_got_av(void)
{
    return remote_video_frames >= 3 && remote_audio_frames >= 3;
}

/* ---------------------------------------------------------------------- */
/* the tests */

static char data_dir[256];

static void test_load_and_init(void)
{
    test_start("load the library and init()");

    /* System.loadLibrary() */
    CHECK(JNI_OnLoad(fj_vm(), NULL) == JNI_VERSION_1_6);

    /* calls before init() must be harmless */
    CHECK(J(tox_1iteration_1interval)(env, thiz) > 0);
    J(tox_1iterate)(env, thiz);
    CHECK(J(tox_1self_1get_1friend_1list_1size)(env, thiz) <= 0);

    snprintf(data_dir, sizeof(data_dir), "/tmp/jni_filc_test_%d", (int)getpid());
    mkdir(data_dir, 0700);

    /* init(datadir, udp, local_discovery, orbot, proxy_host, proxy_port, passphrase, ipv6, force_udp,
     *      ngc_video_bitrate, max_quantizer, ngc_audio_bitrate, ngc_audio_sampling_rate, ngc_audio_channels) */
    J(init)(env, thiz, fj_new_string(data_dir), 1, 0, 0, fj_new_string("127.0.0.1"), 9050,
            fj_new_string("test passphrase"), 0, 0, 500, 40, 8000, 48000, 1);
    /* the app's service does this next, to get the callbacks */
    J(init_1tox_1callbacks)(env, thiz);

    jstring toxid = J(get_1my_1toxid)(env, thiz);
    CHECK(toxid != NULL);
    CHECK(fj_string_utf(toxid) != NULL && strlen(fj_string_utf(toxid)) == TOX_ADDRESS_SIZE * 2);
    CHECK(J(tox_1version_1major)(env, thiz) == TOX_VERSION_MAJOR);
    CHECK(J(tox_1iteration_1interval)(env, thiz) > 0);
    CHECK(J(tox_1self_1get_1friend_1list_1size)(env, thiz) == 0);
    /* init() logs one test line through Java */
    CHECK(fj_call_count("android_tox_log_cb_method") >= 1);
    test_end();
}

static void test_name_and_status(void)
{
    test_start("own name and status message");
    char long_name[TOX_MAX_NAME_LENGTH + 50];

    CHECK(J(tox_1self_1set_1name)(env, thiz, fj_new_string("Fil-C test \xc3\xa4\xc3\xb6\xc3\xbc \xe2\x82\xac")) == 1);
    jstring name = J(tox_1self_1get_1name)(env, thiz);
    CHECK(name != NULL && strcmp(fj_string_utf(name), "Fil-C test \xc3\xa4\xc3\xb6\xc3\xbc \xe2\x82\xac") == 0);
    CHECK(J(tox_1self_1get_1name_1size)(env, thiz) == (jlong)strlen("Fil-C test \xc3\xa4\xc3\xb6\xc3\xbc \xe2\x82\xac"));

    /* exactly the longest name, and one byte more */
    memset(long_name, 'n', sizeof(long_name));
    long_name[TOX_MAX_NAME_LENGTH] = '\0';
    CHECK(J(tox_1self_1set_1name)(env, thiz, fj_new_string(long_name)) == 1);
    name = J(tox_1self_1get_1name)(env, thiz);
    CHECK(name != NULL && strlen(fj_string_utf(name)) == TOX_MAX_NAME_LENGTH);
    long_name[TOX_MAX_NAME_LENGTH] = 'n';
    long_name[TOX_MAX_NAME_LENGTH + 1] = '\0';
    CHECK(J(tox_1self_1set_1name)(env, thiz, fj_new_string(long_name)) != 1);
    /* empty and null */
    CHECK(J(tox_1self_1set_1name)(env, thiz, fj_new_string("")) >= -9);
    CHECK(J(tox_1self_1set_1name)(env, thiz, NULL) != 1);

    CHECK(J(tox_1self_1set_1name)(env, thiz, fj_new_string("app")) == 1);
    CHECK(J(tox_1self_1set_1status_1message)(env, thiz, fj_new_string("testing with Fil-C")) == 1);
    CHECK(J(tox_1self_1set_1status_1message)(env, thiz, NULL) != 1);
    test_end();
}

static void test_go_online_and_add_friend(void)
{
    test_start("bootstrap, friend request, friend connection");
    uint8_t dht_id[TOX_PUBLIC_KEY_SIZE];
    char dht_hex[TOX_PUBLIC_KEY_SIZE * 2 + 1];
    tox_self_get_dht_id(remote, dht_id);
    to_hex(dht_hex, dht_id, sizeof(dht_id));

    /* bad arguments first */
    J(bootstrap_1single)(env, thiz, NULL, NULL, 33445);
    J(bootstrap_1single)(env, thiz, fj_new_string("127.0.0.1"), fj_new_string("not hex"), 33445);
    J(bootstrap_1single)(env, thiz, fj_new_string("127.0.0.1"), fj_new_string(dht_hex), -5);

    J(bootstrap_1single)(env, thiz, fj_new_string("127.0.0.1"), fj_new_string(dht_hex),
                         (long)tox_self_get_udp_port(remote, NULL));
    CHECK(pump_until(cond_app_online, 60000));

    /* the remote sends a friend request, the app accepts it in the Java callback */
    fj_set_hook("android_tox_callback_friend_request_cb_method", hook_friend_request);
    jstring toxid = J(get_1my_1toxid)(env, thiz);
    uint8_t address[TOX_ADDRESS_SIZE];

    for (size_t i = 0; i < TOX_ADDRESS_SIZE; ++i) {
        unsigned v = 0;
        sscanf(fj_string_utf(toxid) + i * 2, "%2x", &v);
        address[i] = (uint8_t)v;
    }

    Tox_Err_Friend_Add add_error;
    remote_friend = tox_friend_add(remote, address, (const uint8_t *)"hello from remote", 17, &add_error);
    CHECK(add_error == TOX_ERR_FRIEND_ADD_OK);
    CHECK(pump_until(cond_friends_connected, 120000));
    CHECK(fj_call_count("android_tox_callback_friend_request_cb_method") == 1);
    const fj_call *request = fj_last_call("android_tox_callback_friend_request_cb_method");
    CHECK(request != NULL && request->args[1].str != NULL && strcmp(request->args[1].str, "hello from remote") == 0);
    CHECK(fj_call_count("android_tox_callback_friend_connection_status_cb_method") >= 1);

    /* the remote's name arrives through the name callback */
    CHECK(wait_java_call("android_tox_callback_friend_name_cb_method", 1, 30000));
    jstring friend_name = J(tox_1friend_1get_1name)(env, thiz, 0);
    CHECK(friend_name != NULL && strcmp(fj_string_utf(friend_name), "remote peer") == 0);
    /* a friend that does not exist */
    CHECK(J(tox_1friend_1get_1connection_1status)(env, thiz, 12345) <= 0);
    J(tox_1friend_1get_1name)(env, thiz, 12345);
    J(tox_1friend_1get_1name)(env, thiz, -1);
    test_end();
}

static void test_messages(void)
{
    test_start("text messages in both directions");
    char big[TOX_MAX_MESSAGE_LENGTH + 20];

    /* app -> remote */
    want_remote_messages = remote_messages + 1;
    CHECK(J(tox_1friend_1send_1message)(env, thiz, 0, 0, fj_new_string("hello from the app \xf0\x9f\x98\x80")) >= 0);
    CHECK(pump_until(cond_remote_message, 30000));
    CHECK(strcmp(remote_last_message, "hello from the app \xf0\x9f\x98\x80") == 0);

    /* too long, null, unknown friend */
    memset(big, 'm', sizeof(big));
    big[sizeof(big) - 1] = '\0';
    CHECK(J(tox_1friend_1send_1message)(env, thiz, 0, 0, fj_new_string(big)) < 0);
    CHECK(J(tox_1friend_1send_1message)(env, thiz, 0, 0, NULL) < 0);
    CHECK(J(tox_1friend_1send_1message)(env, thiz, 777, 0, fj_new_string("nobody")) < 0);

    /* remote -> app */
    int have = fj_call_count("android_tox_callback_friend_message_cb_method");
    tox_friend_send_message(remote, remote_friend, TOX_MESSAGE_TYPE_NORMAL, (const uint8_t *)"hello from remote", 17, NULL);
    CHECK(wait_java_call("android_tox_callback_friend_message_cb_method", have + 1, 30000));
    const fj_call *message = fj_last_call("android_tox_callback_friend_message_cb_method");
    CHECK(message != NULL && message->args[2].str != NULL && strcmp(message->args[2].str, "hello from remote") == 0);

    /* remote -> app: the longest message */
    memset(big, 'L', TOX_MAX_MESSAGE_LENGTH);
    have = fj_call_count("android_tox_callback_friend_message_cb_method");
    tox_friend_send_message(remote, remote_friend, TOX_MESSAGE_TYPE_NORMAL, (const uint8_t *)big, TOX_MAX_MESSAGE_LENGTH, NULL);
    CHECK(wait_java_call("android_tox_callback_friend_message_cb_method", have + 1, 30000));

    /* remote -> app: bytes that are not UTF-8, and a 0 in the middle. The glue
     * must not hand them to NewStringUTF() as they are (Android aborts then). */
    static const uint8_t hostile[] = {'b', 'a', 'd', 0xff, 0xfe, 0xc0, 0x80, 0xed, 0xa0, 0x80, 'x', 0, 'y', 0xf8};
    have = fj_call_count("android_tox_callback_friend_message_cb_method");
    tox_friend_send_message(remote, remote_friend, TOX_MESSAGE_TYPE_NORMAL, hostile, sizeof(hostile), NULL);
    CHECK(wait_java_call("android_tox_callback_friend_message_cb_method", have + 1, 30000));
    test_end();
}

static void test_lossless_packets(void)
{
    test_start("lossless packets in both directions");
    uint8_t packet[TOX_MAX_CUSTOM_PACKET_SIZE];
    fill_pattern(packet, sizeof(packet), 3);
    packet[0] = 170;

    /* app -> remote: full size */
    want_remote_lossless = remote_lossless + 1;
    CHECK(J(tox_1friend_1send_1lossless_1packet)(env, thiz, 0, fj_new_byte_array(packet, sizeof(packet)),
            (jint)sizeof(packet)) >= 0);
    CHECK(pump_until(cond_remote_lossless, 30000));
    CHECK(remote_last_lossless_len == sizeof(packet) && memcmp(remote_last_lossless, packet, sizeof(packet)) == 0);

    /* Java says the data is longer than the array is: must be refused, not read */
    CHECK(J(tox_1friend_1send_1lossless_1packet)(env, thiz, 0, fj_new_byte_array(packet, 10), 500) < 0);
    CHECK(J(tox_1friend_1send_1lossless_1packet)(env, thiz, 0, fj_new_byte_array(packet, 10), -1) < 0);
    CHECK(J(tox_1friend_1send_1lossless_1packet)(env, thiz, 0, NULL, 10) < 0);

    /* remote -> app */
    const int have = fj_call_count("android_tox_callback_friend_lossless_packet_cb_method");
    tox_friend_send_lossless_packet(remote, remote_friend, packet, 300, NULL);
    CHECK(wait_java_call("android_tox_callback_friend_lossless_packet_cb_method", have + 1, 30000));
    const fj_call *got = fj_last_call("android_tox_callback_friend_lossless_packet_cb_method");
    CHECK(got != NULL && got->args[1].bytes != NULL && got->args[1].len == 300
          && memcmp(got->args[1].bytes, packet, 300) == 0);
    test_end();
}

static void test_file_transfers(void)
{
    test_start("file transfers in both directions");
    static uint8_t file_in[65000];
    static uint8_t file_out[40000];
    fill_pattern(file_in, sizeof(file_in), 11);
    fill_pattern(file_out, sizeof(file_out), 99);

    /* remote -> app */
    fj_set_hook("android_tox_callback_file_recv_cb_method", hook_file_recv);
    fj_set_hook("android_tox_callback_file_recv_chunk_cb_method", hook_file_recv_chunk);
    remote_send_data = file_in;
    remote_send_size = sizeof(file_in);
    remote_send_done = false;
    tox_file_send(remote, remote_friend, TOX_FILE_KIND_DATA, sizeof(file_in), NULL, (const uint8_t *)"in.bin", 6, NULL);
    CHECK(pump_until(cond_app_file_done, 120000));
    CHECK(app_file_received == sizeof(file_in));
    CHECK(memcmp(app_file, file_in, sizeof(file_in)) == 0);
    const fj_call *recv = fj_last_call("android_tox_callback_file_recv_cb_method");
    CHECK(recv != NULL && recv->args[4].str != NULL && strcmp(recv->args[4].str, "in.bin") == 0
          && recv->args[3].i == (int64_t)sizeof(file_in));

    /* app -> remote: chunks come from direct buffers, in the Java callback */
    fj_set_hook("android_tox_callback_file_chunk_request_cb_method", hook_file_chunk_request);
    app_send_data = file_out;
    app_send_size = sizeof(file_out);
    app_send_done = false;
    remote_file_done = false;
    jobject file_id = fj_new_direct_buffer(TOX_FILE_ID_LENGTH);
    fill_pattern(fj_bytes(file_id), TOX_FILE_ID_LENGTH, 42);
    const jlong file_number = J(tox_1file_1send)(env, thiz, 0, TOX_FILE_KIND_DATA, (jlong)sizeof(file_out), file_id,
                              fj_new_string("out.bin"), 7);
    CHECK(file_number >= 0);
    CHECK(pump_until(cond_remote_file_done, 120000));
    CHECK(remote_file_size == sizeof(file_out) && remote_file_received == sizeof(file_out));
    CHECK(memcmp(remote_file, file_out, sizeof(file_out)) == 0);

    /* wrong sizes from Java: a chunk that is said to be longer than its buffer,
     * a file id buffer that is too small, a buffer that is not direct */
    jobject small = fj_new_direct_buffer(100);
    CHECK(J(tox_1file_1send_1chunk)(env, thiz, 0, file_number, 0, small, 1000) != 0);
    CHECK(J(tox_1file_1send_1chunk)(env, thiz, 0, file_number, 0, small, -1) != 0);
    CHECK(J(tox_1file_1send_1chunk)(env, thiz, 0, file_number, 0, fj_new_heap_buffer(100), 100) != 0);
    CHECK(J(tox_1file_1send_1chunk)(env, thiz, 0, file_number, 0, NULL, 100) != 0);
    CHECK(J(tox_1file_1send)(env, thiz, 0, TOX_FILE_KIND_DATA, 10, fj_new_direct_buffer(4), fj_new_string("x"), 1) < 0);
    CHECK(J(tox_1file_1send)(env, thiz, 0, TOX_FILE_KIND_DATA, 10, file_id, fj_new_string("x"), 5000) < 0);
    CHECK(J(tox_1file_1control)(env, thiz, 0, 9999, TOX_FILE_CONTROL_CANCEL) != 0);
    test_end();
}

static void test_hash_and_buffers(void)
{
    test_start("tox_hash() and direct buffer sizes");
    jobject hash = fj_new_direct_buffer(TOX_HASH_LENGTH);
    jobject data = fj_new_direct_buffer(1000);
    uint8_t expect[TOX_HASH_LENGTH];
    fill_pattern(fj_bytes(data), 1000, 5);
    tox_hash(expect, fj_bytes(data), 1000);

    CHECK(J(tox_1hash)(env, thiz, hash, data, 1000) == 0);
    CHECK(memcmp(fj_bytes(hash), expect, TOX_HASH_LENGTH) == 0);
    /* every one of these must be refused without touching memory */
    CHECK(J(tox_1hash)(env, thiz, fj_new_direct_buffer(TOX_HASH_LENGTH - 1), data, 1000) != 0);
    CHECK(J(tox_1hash)(env, thiz, hash, data, 1001) != 0);
    CHECK(J(tox_1hash)(env, thiz, hash, data, -1) != 0);
    CHECK(J(tox_1hash)(env, thiz, fj_new_heap_buffer(TOX_HASH_LENGTH), data, 1000) != 0);
    CHECK(J(tox_1hash)(env, thiz, NULL, data, 1000) != 0);
    test_end();
}

static void test_av_call(void)
{
    test_start("audio and video call");
    const int w = 320;
    const int h = 240;
    const size_t frame_size = (size_t)w * h * 3 / 2;

    /* the buffers the app gives to the glue before a call */
    jobject video_in = fj_new_direct_buffer(frame_size);     /* received video is written here */
    jobject video_out = fj_new_direct_buffer(frame_size);    /* video to send is read from here */
    jobject audio_out = fj_new_direct_buffer(960 * 2);       /* recorded audio to send is read from here */
    jobject audio_in = fj_new_direct_buffer(960 * 2);        /* received audio is written here */
    J(set_1JNI_1video_1buffer)(env, thiz, video_in, w, h);
    J(set_1JNI_1video_1buffer2)(env, thiz, video_out, w, h);
    J(set_1JNI_1audio_1buffer)(env, thiz, audio_out);
    J(set_1JNI_1audio_1buffer2)(env, thiz, audio_in);
    J(set_1call_1slot)(env, thiz, 0, 0);

    CHECK(J(toxav_1call)(env, thiz, 0, 48, 500) == 1);
    CHECK(pump_until(cond_call_running, 30000));
    J(set_1av_1call_1status)(env, thiz, 1);

    static uint8_t y[640 * 480];
    static uint8_t u[320 * 240];
    static uint8_t v[320 * 240];
    static int16_t pcm[960];
    const uint64_t end = now_ms() + 20000;
    int round = 0;

    while (!cond_remote_got_av() && now_ms() < end) {
        /* app -> remote */
        fill_pattern(fj_bytes(video_out), frame_size, (uint8_t)round);
        J(toxav_1video_1send_1frame)(env, thiz, 0, w, h);
        fill_pattern(fj_bytes(audio_out), 960 * 2, (uint8_t)(round * 3));
        J(toxav_1audio_1send_1frame)(env, thiz, 0, 960, 1, 48000);

        /* remote -> app: first frames that fit the app's buffer, then frames
         * that are 4 times as big. The glue must not write over the end. */
        const int rw = round < 15 ? w : 640;
        const int rh = round < 15 ? h : 480;
        fill_pattern(y, (size_t)rw * rh, (uint8_t)(round + 1));
        memset(u, 100 + round, (size_t)(rw / 2) * (rh / 2));
        memset(v, 200 - round, (size_t)(rw / 2) * (rh / 2));
        toxav_video_send_frame(remote_av, remote_friend, (uint16_t)rw, (uint16_t)rh, y, u, v, NULL);
        fill_pattern((uint8_t *)pcm, sizeof(pcm), (uint8_t)(round * 5));
        toxav_audio_send_frame(remote_av, remote_friend, pcm, 960, 1, 48000, NULL);

        pump(40);
        ++round;
    }

    CHECK(remote_video_frames >= 3);
    CHECK(remote_audio_frames >= 3);
    /* a few more rounds with the big frames from the remote */
    for (int i = 0; i < 25; ++i) {
        fill_pattern(y, 640 * 480, (uint8_t)i);
        toxav_video_send_frame(remote_av, remote_friend, 640, 480, y, u, v, NULL);
        toxav_audio_send_frame(remote_av, remote_friend, pcm, 960, 1, 48000, NULL);
        pump(40);
    }

    printf("    app received: %d video frames, %d audio frames; remote received: %d video, %d audio\n",
           fj_call_count("android_toxav_callback_video_receive_frame_cb_method")
           + fj_call_count("android_toxav_callback_video_receive_frame_pts_cb_method"),
           fj_call_count("android_toxav_callback_audio_receive_frame_cb_method")
           + fj_call_count("android_toxav_callback_audio_receive_frame_pts_cb_method"),
           remote_video_frames, remote_audio_frames);
    CHECK(fj_call_count("android_toxav_callback_audio_receive_frame_cb_method")
          + fj_call_count("android_toxav_callback_audio_receive_frame_pts_cb_method") >= 1);
    CHECK(fj_call_count("android_toxav_callback_video_receive_frame_cb_method")
          + fj_call_count("android_toxav_callback_video_receive_frame_pts_cb_method") >= 1);

    /* the other ways to send a video frame */
    J(toxav_1video_1send_1frame_1uv_1reversed)(env, thiz, 0, w, h);
    /* The pause is needed with Fil-C: two frames sent without one made the
     * second call hang inside x264_encoder_encode() in about 1 of 4 runs
     * (not found out why yet, never seen with gcc). */
    pump(40);
    J(toxav_1video_1send_1frame_1age)(env, thiz, 0, w, h, 10);
    J(toxav_1bit_1rate_1set)(env, thiz, 0, 32, 300);
    J(toxav_1option_1set)(env, thiz, 0, 9999, 1);
    pump(200);

    /* sizes from Java that do not fit the buffers that were set */
    J(toxav_1video_1send_1frame_1uv_1reversed)(env, thiz, 0, 1920, 1080);
    J(toxav_1video_1send_1frame_1age)(env, thiz, 0, 1920, 1080, 10);
    J(toxav_1video_1send_1frame_1h264)(env, thiz, 0, w, h, 5000000);
    J(toxav_1video_1send_1frame_1h264)(env, thiz, 0, w, h, -1);
    J(toxav_1video_1send_1frame_1h264_1age)(env, thiz, 0, w, h, 5000000, 10);
    J(toxav_1video_1send_1frame)(env, thiz, 0, 1920, 1080);
    J(toxav_1video_1send_1frame)(env, thiz, 0, -1, 240);
    J(toxav_1video_1send_1frame)(env, thiz, 0, 0, 0);
    J(toxav_1audio_1send_1frame)(env, thiz, 0, 100000, 2, 48000);
    J(toxav_1audio_1send_1frame)(env, thiz, 0, -1, 1, 48000);
    J(toxav_1audio_1send_1frame)(env, thiz, 0, 960, 99, 48000);
    J(toxav_1video_1send_1frame)(env, thiz, 555, w, h);
    /* buffers that are too small for the size given with them, or not direct */
    J(set_1JNI_1video_1buffer2)(env, thiz, fj_new_direct_buffer(100), 640, 480);
    J(toxav_1video_1send_1frame)(env, thiz, 0, 640, 480);
    J(set_1JNI_1video_1buffer2)(env, thiz, fj_new_heap_buffer(frame_size), w, h);
    J(toxav_1video_1send_1frame)(env, thiz, 0, w, h);
    J(set_1JNI_1video_1buffer)(env, thiz, fj_new_direct_buffer(64), w, h);
    toxav_video_send_frame(remote_av, remote_friend, 320, 240, y, u, v, NULL);
    pump(300);
    J(set_1JNI_1audio_1buffer2)(env, thiz, fj_new_direct_buffer(16));
    toxav_audio_send_frame(remote_av, remote_friend, pcm, 960, 1, 48000, NULL);
    pump(300);
    J(set_1JNI_1audio_1buffer)(env, thiz, fj_new_direct_buffer(16));
    J(toxav_1audio_1send_1frame)(env, thiz, 0, 960, 1, 48000);
    J(set_1JNI_1video_1buffer)(env, thiz, NULL, w, h);
    J(set_1JNI_1video_1buffer2)(env, thiz, NULL, w, h);
    J(set_1JNI_1audio_1buffer)(env, thiz, NULL);
    J(set_1JNI_1audio_1buffer2)(env, thiz, NULL);
    toxav_video_send_frame(remote_av, remote_friend, 320, 240, y, u, v, NULL);
    toxav_audio_send_frame(remote_av, remote_friend, pcm, 960, 1, 48000, NULL);
    pump(300);

    /* hang up */
    J(set_1av_1call_1status)(env, thiz, 0);
    J(toxav_1call_1control)(env, thiz, 0, TOXAV_CALL_CONTROL_CANCEL);
    pump(500);
    CHECK(J(toxav_1call_1control)(env, thiz, 0, TOXAV_CALL_CONTROL_CANCEL) != 1);
    test_end();
}

/* Direct buffers as hostile Java code could pass them: one of the right size,
 * one that is far too small, one that is not direct, and none at all. */
#define BUFFER_KINDS 4

static jobject buffer_kind(int kind, size_t right_size)
{
    switch (kind) {
        case 0:
            return fj_new_direct_buffer(right_size);

        case 1:
            return fj_new_direct_buffer(1);

        case 2:
            return fj_new_heap_buffer(right_size);

        default:
            return NULL;
    }
}

static void test_getters(void)
{
    test_start("simple getters and setters");
    CHECK(J(tox_1version_1minor)(env, thiz) == TOX_VERSION_MINOR);
    CHECK(J(tox_1version_1patch)(env, thiz) == TOX_VERSION_PATCH);
    CHECK(J(tox_1max_1message_1length)(env, thiz) == TOX_MAX_MESSAGE_LENGTH);
    CHECK(J(tox_1file_1id_1length)(env, thiz) == TOX_FILE_ID_LENGTH);
    CHECK(J(tox_1max_1filename_1length)(env, thiz) == TOX_MAX_FILENAME_LENGTH);
    CHECK(fj_string_utf(J(jnictoxcore_1version)(env, thiz)) != NULL);
    CHECK(fj_string_utf(J(libavutil_1version)(env, thiz)) != NULL);
    CHECK(fj_string_utf(J(libopus_1version)(env, thiz)) != NULL);
    CHECK(fj_string_utf(J(libsodium_1version)(env, thiz)) != NULL);
    CHECK(fj_string_utf(J(libvpx_1version)(env, thiz)) != NULL);
    J(tox_1get_1all_1tcp_1relays)(env, thiz);
    J(tox_1get_1all_1udp_1connections)(env, thiz);
    J(tox_1self_1get_1network_1health)(env, thiz);
    J(tox_1self_1get_1capabilities)(env, thiz);
    J(tox_1get_1estimated_1cpu_1cycles)(env, thiz);

    jstring status = J(tox_1self_1get_1status_1message)(env, thiz);
    CHECK(status != NULL && strcmp(fj_string_utf(status), "testing with Fil-C") == 0);
    CHECK(J(tox_1self_1get_1status_1message_1size)(env, thiz) == (jlong)strlen("testing with Fil-C"));
    J(tox_1self_1set_1status)(env, thiz, TOX_USER_STATUS_AWAY);
    J(tox_1self_1set_1status)(env, thiz, 9999);
    J(tox_1self_1set_1typing)(env, thiz, 0, 1);
    J(tox_1self_1set_1typing)(env, thiz, 4444, 1);

    const jlong nospam = J(tox_1self_1get_1nospam)(env, thiz);
    J(tox_1self_1set_1nospam)(env, thiz, 0x12345678);
    CHECK(J(tox_1self_1get_1nospam)(env, thiz) == 0x12345678);
    J(tox_1self_1set_1nospam)(env, thiz, nospam);

    /* friends */
    jlongArray friends = J(tox_1self_1get_1friend_1list)(env, thiz);
    CHECK(friends != NULL && fj_length(friends) == 1 && fj_longs(friends)[0] == 0);
    jstring friend_pk = J(tox_1friend_1get_1public_1key)(env, thiz, 0);
    CHECK(friend_pk != NULL && strlen(fj_string_utf(friend_pk)) == TOX_PUBLIC_KEY_SIZE * 2);
    CHECK(J(tox_1friend_1by_1public_1key)(env, thiz, friend_pk) == 0);
    CHECK(J(tox_1friend_1by_1public_1key)(env, thiz, fj_new_string("AB")) != 0);
    CHECK(J(tox_1friend_1by_1public_1key)(env, thiz, fj_new_string("this is not a public key, but long enough to be one ........")) != 0);
    J(tox_1friend_1get_1public_1key)(env, thiz, 999);
    J(tox_1friend_1get_1capabilities)(env, thiz, 0);
    J(tox_1friend_1get_1capabilities)(env, thiz, 999);
    J(tox_1friend_1get_1connection_1ip)(env, thiz, 0);
    J(tox_1friend_1get_1connection_1ip)(env, thiz, 999);

    /* friend add with bad tox ids */
    CHECK(J(tox_1friend_1add)(env, thiz, fj_new_string("1234"), fj_new_string("hi")) < 0);
    CHECK(J(tox_1friend_1add)(env, thiz, friend_pk, fj_new_string("hi")) < 0);
    CHECK(J(tox_1friend_1add_1norequest)(env, thiz, fj_new_string("zz")) < 0);
    CHECK(J(tox_1self_1get_1friend_1list_1size)(env, thiz) == 1);

    J(tox_1set_1do_1not_1sync_1av)(env, thiz, 0);
    J(tox_1set_1onion_1active)(env, thiz, 1);
    J(set_1call_1audio_1play_1gain)(env, thiz, 0, 100);
    J(set_1call_1audio_1play_1gain)(env, thiz, 77, -5);
    J(add_1tcp_1relay_1single)(env, thiz, fj_new_string("127.0.0.1"), fj_new_string("nothex"), 33445);
    test_end();
}

/* The size of the buffer that the Java code of the apps allocates for a raw
 * MessageV2 (TOX_MAX_FILETRANSFER_SIZE_MSGV2 in ToxVars.java).
 * HINT: do not use the value from tox.h here, that one is larger. A test with
 *       the larger value does not see it when the glue code refuses the
 *       buffer of the apps. */
#define JAVA_RAW_MESSAGE_V2_SIZE (4096 + 32 + 4 + 2 + 1)
/* id, seconds and milliseconds: they are in front of the text */
#define RAW_MESSAGE_V2_HEADER_SIZE (32 + 4 + 2)
/* tox_util_friend_send_message_v2() returns this when the message was sent */
#define MESSAGE_V2_SENT_OK (-9999)

static const uint8_t *want_raw_message = NULL;
static size_t want_raw_message_len = 0;

static bool cond_remote_raw_message(void)
{
    return remote_file_done
           && remote_file_received == want_raw_message_len
           && memcmp(remote_file, want_raw_message, want_raw_message_len) == 0;
}

/* Sends a text of this length as MessageV2, with the same buffers as the
 * apps, and checks that the other end gets it. */
static void send_message_v2_like_the_app(size_t text_len)
{
    char text[TOX_MESSAGEV2_MAX_TEXT_LENGTH + 1];
    memset(text, 'x', text_len);
    text[text_len] = '\0';

    jobject raw = fj_new_direct_buffer(JAVA_RAW_MESSAGE_V2_SIZE);
    jobject raw_len = fj_new_direct_buffer(2);
    jobject msgid = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);
    remote_file_done = false;

    const jlong result = J(tox_1util_1friend_1send_1message_1v2)(env, thiz, 0, 0, 1700000000, fj_new_string(text),
                         (jlong)text_len, raw, raw_len, msgid);
    CHECK(result == MESSAGE_V2_SENT_OK);

    if (result != MESSAGE_V2_SENT_OK)
    {
        return;
    }

    /* the length comes back as 2 bytes, the low byte first */
    const uint8_t *len_bytes = (const uint8_t *)fj_bytes(raw_len);
    want_raw_message = (const uint8_t *)fj_bytes(raw);
    want_raw_message_len = (size_t)len_bytes[0] + ((size_t)len_bytes[1] * 256);
    CHECK(want_raw_message_len == RAW_MESSAGE_V2_HEADER_SIZE + text_len);
    CHECK(memcmp(want_raw_message, fj_bytes(msgid), TOX_PUBLIC_KEY_SIZE) == 0);

    /* a MessageV2 is sent as a file of a special kind */
    CHECK(pump_until(cond_remote_raw_message, 30000));
    CHECK(remote_file_kind == TOX_FILE_KIND_MESSAGEV2_SEND);
    CHECK(memcmp(remote_file + RAW_MESSAGE_V2_HEADER_SIZE, text, text_len) == 0);
}

static void test_message_v2_send(void)
{
    test_start("send a MessageV2 with the buffers of the apps");
    send_message_v2_like_the_app(1);
    send_message_v2_like_the_app(100);
    send_message_v2_like_the_app(TOX_MESSAGEV2_MAX_TEXT_LENGTH);
    test_end();
}

/* ---- corrections: a new text for an older MessageV2 ---- */

#define CORRECTION_CALLBACK "android_tox_callback_friend_correct_message_v2_cb_method"
/* id, seconds, milliseconds, type, id of the older message: they are in front of the text */
#define RAW_CORRECTION_HEADER_SIZE (32 + 4 + 2 + 1 + 32)

/* a text with letters of 1, 2, 3 and 4 bytes that has exactly this many bytes */
static void fill_text(uint8_t *text, size_t len)
{
    static const char letters[] = "a\xc3\xa4\xe4\xb8\xad\xf0\x9f\x98\x80"; /* 10 bytes */
    size_t i = 0;

    while (i + 10 <= len) {
        memcpy(text + i, letters, 10);
        i += 10;
    }

    memset(text + i, 'x', len - i);
}

static int want_correction_calls = 0;
static int want_receipts_v2 = 0;

static bool cond_correction_calls(void)
{
    return fj_call_count(CORRECTION_CALLBACK) == want_correction_calls;
}

static bool cond_receipts_v2(void)
{
    return fj_call_count("android_tox_callback_friend_read_receipt_message_v2_cb_method") == want_receipts_v2;
}

static bool cond_remote_send_done(void)
{
    return remote_send_done;
}

static jobject new_buffer_with(const void *bytes, size_t len)
{
    jobject buffer = fj_new_direct_buffer(len);
    memcpy(fj_bytes(buffer), bytes, len);
    return buffer;
}

/* the friend sends these bytes as a correction */
static void remote_send_correction(const uint8_t *raw, size_t raw_len)
{
    remote_send_data = raw;
    remote_send_size = raw_len;
    remote_send_done = false;
    tox_file_send(remote, remote_friend, TOX_FILE_KIND_MESSAGEV2_ALTER, raw_len, raw, (const uint8_t *)"messagev2.txt", 13,
                  NULL);
    CHECK(pump_until(cond_remote_send_done, 30000));
}

/* Makes a correction like the app, sends it to the friend, gets the receipt
 * for it, and then gets the same correction from the friend. */
static void correction_there_and_back(size_t text_len)
{
    uint8_t text[TOX_MESSAGEV2_MAX_TEXT_LENGTH];
    uint8_t alter_id[TOX_PUBLIC_KEY_SIZE];
    fill_text(text, text_len);
    fill_pattern(alter_id, sizeof(alter_id), 3);

    /* HINT: all buffers have exactly the needed size, so that every byte too much is found */
    const jlong raw_len = J(tox_1messagev2_1size)(env, thiz, (jlong)text_len, TOX_FILE_KIND_MESSAGEV2_ALTER,
                          TOX_MESSAGEV2_ALTER_TYPE_CORRECT);
    CHECK(raw_len == (jlong)(RAW_CORRECTION_HEADER_SIZE + text_len));
    jobject raw = fj_new_direct_buffer((size_t)raw_len);
    jobject msgid = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);
    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, new_buffer_with(text, text_len), (jlong)text_len,
                                           new_buffer_with(alter_id, sizeof(alter_id)), 1700000001, 789, raw,
                                           msgid) == raw_len);

    /* read it again */
    jobject id_back = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);
    jobject text_back = fj_new_direct_buffer((size_t)raw_len);
    CHECK(J(tox_1messagev2_1get_1message_1alter_1id)(env, thiz, raw, raw_len, id_back) == 0);
    CHECK(memcmp(fj_bytes(id_back), alter_id, sizeof(alter_id)) == 0);
    CHECK(J(tox_1messagev2_1get_1ts_1sec)(env, thiz, raw) == 1700000001);
    CHECK(J(tox_1messagev2_1get_1ts_1ms)(env, thiz, raw) == 789);
    CHECK(J(tox_1messagev2_1get_1message_1text)(env, thiz, raw, raw_len, 1, TOX_MESSAGEV2_ALTER_TYPE_CORRECT,
            text_back) == (jlong)text_len);
    CHECK(memcmp(fj_bytes(text_back), text, text_len) == 0);

    /* app -> friend */
    remote_file_done = false;
    want_raw_message = fj_bytes(raw);
    want_raw_message_len = (size_t)raw_len;
    CHECK(J(tox_1util_1friend_1send_1correct_1message_1v2)(env, thiz, 0, raw, raw_len) == 0);
    CHECK(pump_until(cond_remote_raw_message, 30000));
    CHECK(remote_file_kind == TOX_FILE_KIND_MESSAGEV2_ALTER);

    /* the receipt for the correction: its id, and the time */
    uint8_t receipt[32 + 4 + 2] = {0};
    memcpy(receipt, fj_bytes(msgid), TOX_PUBLIC_KEY_SIZE);
    want_receipts_v2 = fj_call_count("android_tox_callback_friend_read_receipt_message_v2_cb_method") + 1;
    remote_send_data = receipt;
    remote_send_size = sizeof(receipt);
    remote_send_done = false;
    tox_file_send(remote, remote_friend, TOX_FILE_KIND_MESSAGEV2_ANSWER, sizeof(receipt), receipt,
                  (const uint8_t *)"messagev2ack.txt", 16, NULL);
    CHECK(pump_until(cond_receipts_v2, 30000));

    /* friend -> app */
    want_correction_calls = fj_call_count(CORRECTION_CALLBACK) + 1;
    remote_send_correction(fj_bytes(raw), (size_t)raw_len);
    CHECK(pump_until(cond_correction_calls, 30000));
    const fj_call *call = fj_last_call(CORRECTION_CALLBACK);
    CHECK(call != NULL);

    if (call != NULL) {
        CHECK(call->args[0].i == 0);
        CHECK(call->args[1].len == text_len && memcmp(call->args[1].str, text, text_len) == 0);
        CHECK(call->args[2].i == (int64_t)text_len);
        CHECK(call->args[3].i == 1700000001);
        CHECK(call->args[4].i == 789);
        CHECK(call->args[5].len == (size_t)raw_len && memcmp(call->args[5].bytes, fj_bytes(raw), (size_t)raw_len) == 0);
        CHECK(call->args[6].i == raw_len);
    }
}

static void test_correction_wrong_arguments(void)
{
    const jlong raw_len = RAW_CORRECTION_HEADER_SIZE + 10;
    jobject raw = fj_new_direct_buffer((size_t)raw_len);
    jobject text = fj_new_direct_buffer(10);
    jobject id = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);

    /* each buffer once too small, not direct, and null */
    for (int kind = 1; kind < BUFFER_KINDS; ++kind) {
        CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, buffer_kind(kind, 10), 10, id, 1, 1, raw, id) < 0);
        CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, buffer_kind(kind, TOX_PUBLIC_KEY_SIZE), 1, 1, raw, id) < 0);
        CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, 1, 1, buffer_kind(kind, (size_t)raw_len), id) < 0);
        CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, 1, 1, raw, buffer_kind(kind, TOX_PUBLIC_KEY_SIZE)) < 0);
        CHECK(J(tox_1messagev2_1get_1message_1alter_1id)(env, thiz, buffer_kind(kind, (size_t)raw_len), raw_len, id) < 0);
        CHECK(J(tox_1messagev2_1get_1message_1alter_1id)(env, thiz, raw, raw_len, buffer_kind(kind, TOX_PUBLIC_KEY_SIZE)) < 0);
        CHECK(J(tox_1util_1friend_1send_1correct_1message_1v2)(env, thiz, 0, buffer_kind(kind, (size_t)raw_len), raw_len) < 0);
    }

    /* only 1 byte is missing */
    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, 1, 1, fj_new_direct_buffer((size_t)raw_len - 1), id) < 0);
    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, fj_new_direct_buffer(9), 10, id, 1, 1, raw, id) < 0);
    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, 1, 1, raw, fj_new_direct_buffer(31)) < 0);

    /* lengths and times that can not be */
    jobject large = fj_new_direct_buffer(10000);
    const jlong bad_lengths[] = {0, -1, TOX_MESSAGEV2_MAX_TEXT_LENGTH + 1, INT32_MAX, INT64_MAX, INT64_MIN, 0x100000001LL};

    for (size_t i = 0; i < sizeof(bad_lengths) / sizeof(bad_lengths[0]); ++i) {
        CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, large, bad_lengths[i], id, 1, 1, large, id) < 0);
        CHECK(J(tox_1messagev2_1get_1message_1alter_1id)(env, thiz, large, bad_lengths[i], id) < 0
              || bad_lengths[i] == TOX_MESSAGEV2_MAX_TEXT_LENGTH + 1);
        CHECK(J(tox_1util_1friend_1send_1correct_1message_1v2)(env, thiz, 0, large, bad_lengths[i]) < 0
              || bad_lengths[i] == TOX_MESSAGEV2_MAX_TEXT_LENGTH + 1);
    }

    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, -1, 1, raw, id) < 0);
    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, 0x100000000LL, 1, raw, id) < 0);
    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, 1, -1, raw, id) < 0);
    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, 1, 65536, raw, id) < 0);

    /* friends that do not exist. 0x100000000 must not be friend 0 */
    CHECK(J(tox_1messagev2_1correct_1wrap)(env, thiz, text, 10, id, 1, 1, raw, id) == raw_len);
    const jlong bad_friends[] = {-1, 4242, UINT32_MAX, 0x100000000LL, INT64_MIN, INT64_MAX};

    for (size_t i = 0; i < sizeof(bad_friends) / sizeof(bad_friends[0]); ++i) {
        CHECK(J(tox_1util_1friend_1can_1correct_1message_1v2)(env, thiz, bad_friends[i]) == 0);
        CHECK(J(tox_1util_1friend_1send_1correct_1message_1v2)(env, thiz, bad_friends[i], raw, raw_len) < 0);
    }
}

static void hook_throw(JNIEnv *e, const fj_call *call)
{
    fj_throw();
}

/* the friend sends broken corrections, and the Java code of the app throws an exception */
static void test_correction_from_a_bad_friend(void)
{
    static uint8_t raw[TOX_MAX_FILETRANSFER_SIZE_MSGV2];
    const int calls_before = fj_call_count(CORRECTION_CALLBACK);

    /* too short, without text, too long, and of the type "delete" */
    memset(raw, TOX_MESSAGEV2_ALTER_TYPE_CORRECT, sizeof(raw));
    remote_send_correction(raw, 1);
    remote_send_correction(raw, RAW_CORRECTION_HEADER_SIZE);
    remote_send_correction(raw, sizeof(raw));
    memset(raw, 0, sizeof(raw));
    remote_send_correction(raw, 100);
    pump(500);
    CHECK(fj_call_count(CORRECTION_CALLBACK) == calls_before);

    /* bytes that are not good UTF-8, and a 0 in the text */
    memset(raw, 0xff, sizeof(raw));
    raw[32 + 4 + 2] = TOX_MESSAGEV2_ALTER_TYPE_CORRECT;
    raw[RAW_CORRECTION_HEADER_SIZE + 3] = 0;
    want_correction_calls = calls_before + 1;
    remote_send_correction(raw, 100);
    CHECK(pump_until(cond_correction_calls, 30000));

    fj_set_hook(CORRECTION_CALLBACK, hook_throw);
    want_correction_calls = calls_before + 2;
    remote_send_correction(raw, 100);
    CHECK(pump_until(cond_correction_calls, 30000));
    CHECK(!fj_exception_is_pending());
    fj_set_hook(CORRECTION_CALLBACK, NULL);
}

static void test_message_v2_corrections(void)
{
    test_start("MessageV2 corrections");
    CHECK(J(tox_1util_1friend_1can_1correct_1message_1v2)(env, thiz, 0) == 1);
    correction_there_and_back(1);
    correction_there_and_back(100);
    correction_there_and_back(TOX_MESSAGEV2_MAX_TEXT_LENGTH);
    test_correction_wrong_arguments();
    test_correction_from_a_bad_friend();
    test_end();
}

/* tox does not run: the functions must do nothing */
static void test_corrections_without_tox(void)
{
    test_start("MessageV2 corrections without tox");
    jobject raw = fj_new_direct_buffer(100);
    CHECK(J(tox_1util_1friend_1can_1correct_1message_1v2)(env, thiz, 0) == 0);
    CHECK(J(tox_1util_1friend_1send_1correct_1message_1v2)(env, thiz, 0, raw, 100) < 0);
    test_end();
}

/* ---- reactions: an emoji for a MessageV2 ---- */

#define REACTION_CALLBACK "android_tox_callback_friend_reaction_v2_cb_method"
/* id, seconds, milliseconds, type, id of the message, action: they are in front of the emoji */
#define RAW_REACTION_HEADER_SIZE (32 + 4 + 2 + 1 + 32 + 1)
#define ALTER_TYPE_POSITION (32 + 4 + 2)
#define ACTION_POSITION (RAW_REACTION_HEADER_SIZE - 1)
#define THUMBS_UP "\xf0\x9f\x91\x8d"

static int want_reaction_calls = 0;

static bool cond_reaction_calls(void)
{
    return fj_call_count(REACTION_CALLBACK) == want_reaction_calls;
}

/* Makes a reaction like the app, sends it to the friend (also like to a relay),
 * and then gets the same reaction from the friend. */
static void reaction_there_and_back(int action, const char *emoji, size_t emoji_len)
{
    uint8_t alter_id[TOX_PUBLIC_KEY_SIZE];
    fill_pattern(alter_id, sizeof(alter_id), 5);

    /* HINT: all buffers have exactly the needed size, so that every byte too much is found */
    const jlong raw_len = J(tox_1messagev2_1size)(env, thiz, (jlong)(1 + emoji_len), TOX_FILE_KIND_MESSAGEV2_ALTER,
                          TOX_MESSAGEV2_ALTER_TYPE_REACTION);
    CHECK(raw_len == (jlong)(RAW_REACTION_HEADER_SIZE + emoji_len));
    jobject raw = fj_new_direct_buffer((size_t)raw_len);
    jobject msgid = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);
    jobject emoji_buffer = (emoji_len == 0) ? NULL : new_buffer_with(emoji, emoji_len);
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, action, emoji_buffer, (jlong)emoji_len,
                                            new_buffer_with(alter_id, sizeof(alter_id)), 1700000001, 789, raw,
                                            msgid) == raw_len);
    CHECK(memcmp(fj_bytes(raw), fj_bytes(msgid), TOX_PUBLIC_KEY_SIZE) == 0);

    /* read it again */
    jobject id_back = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);
    jobject emoji_back = fj_new_direct_buffer(TOX_MESSAGEV2_MAX_REACTION_LENGTH);
    CHECK(J(tox_1messagev2_1get_1reaction)(env, thiz, raw, raw_len, id_back, emoji_back) == (jint)emoji_len);
    CHECK(memcmp(fj_bytes(id_back), alter_id, sizeof(alter_id)) == 0);
    CHECK(emoji_len == 0 || memcmp(fj_bytes(emoji_back), emoji, emoji_len) == 0);
    CHECK(J(tox_1messagev2_1get_1ts_1sec)(env, thiz, raw) == 1700000001);
    CHECK(J(tox_1messagev2_1get_1ts_1ms)(env, thiz, raw) == 789);

    /* a reaction is not a correction */
    CHECK(J(tox_1messagev2_1get_1message_1alter_1id)(env, thiz, raw, raw_len, id_back) < 0);

    /* app -> friend */
    for (int is_relay = 0; is_relay < 2; ++is_relay) {
        remote_file_done = false;
        want_raw_message = fj_bytes(raw);
        want_raw_message_len = (size_t)raw_len;
        CHECK(J(tox_1util_1friend_1send_1reaction_1v2)(env, thiz, 0, is_relay, raw, raw_len) == 0);
        CHECK(pump_until(cond_remote_raw_message, 30000));
        CHECK(remote_file_kind == TOX_FILE_KIND_MESSAGEV2_ALTER);
    }

    /* friend -> app */
    want_reaction_calls = fj_call_count(REACTION_CALLBACK) + 1;
    remote_send_correction(fj_bytes(raw), (size_t)raw_len);
    CHECK(pump_until(cond_reaction_calls, 30000));
    const fj_call *call = fj_last_call(REACTION_CALLBACK);
    CHECK(call != NULL);

    if (call != NULL) {
        CHECK(call->args[0].i == 0);
        CHECK(call->args[1].len == (size_t)raw_len && memcmp(call->args[1].bytes, fj_bytes(raw), (size_t)raw_len) == 0);
        CHECK(call->args[2].i == raw_len);
    }
}

static void test_reaction_wrong_arguments(void)
{
    const jlong raw_len = RAW_REACTION_HEADER_SIZE + 4;
    const jlong emoji_max = TOX_MESSAGEV2_MAX_REACTION_LENGTH;
    jobject raw = fj_new_direct_buffer((size_t)raw_len);
    jobject emoji = new_buffer_with(THUMBS_UP, 4);
    jobject id = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);
    jobject msgid = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);
    jobject emoji_back = fj_new_direct_buffer((size_t)emoji_max);
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, 1, 1, raw, msgid) == raw_len);

    /* each buffer once too small, not direct, and null */
    for (int kind = 1; kind < BUFFER_KINDS; ++kind) {
        CHECK(J(tox_1messagev2_1get_1reaction)(env, thiz, buffer_kind(kind, (size_t)raw_len), raw_len, id, emoji_back) < 0);
        CHECK(J(tox_1messagev2_1get_1reaction)(env, thiz, raw, raw_len, buffer_kind(kind, TOX_PUBLIC_KEY_SIZE),
                                               emoji_back) < 0);
        CHECK(J(tox_1messagev2_1get_1reaction)(env, thiz, raw, raw_len, id, buffer_kind(kind, (size_t)emoji_max)) < 0);
        CHECK(J(tox_1util_1friend_1send_1reaction_1v2)(env, thiz, 0, 0, buffer_kind(kind, (size_t)raw_len), raw_len) < 0);
        CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, buffer_kind(kind, 4), 4, id, 1, 1, raw, msgid) < 0);
        CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, buffer_kind(kind, TOX_PUBLIC_KEY_SIZE), 1, 1, raw,
                                                msgid) < 0);
        CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, 1, 1, buffer_kind(kind, (size_t)raw_len),
                                                msgid) < 0);
        CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, 1, 1, raw,
                                                buffer_kind(kind, TOX_PUBLIC_KEY_SIZE)) < 0);
    }

    /* only 1 byte is missing */
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, fj_new_direct_buffer(3), 4, id, 1, 1, raw, msgid) < 0);
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, 1, 1, fj_new_direct_buffer((size_t)raw_len - 1),
                                            msgid) < 0);
    CHECK(J(tox_1messagev2_1get_1reaction)(env, thiz, raw, raw_len, id, fj_new_direct_buffer((size_t)emoji_max - 1)) < 0);

    /* actions that can not be, and an emoji where it must not be */
    const jint bad_actions[] = {0, 2, 3, -1, 257, INT32_MAX, INT32_MIN};

    for (size_t i = 0; i < sizeof(bad_actions) / sizeof(bad_actions[0]); ++i) {
        CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, bad_actions[i], emoji, 4, id, 1, 1, raw, msgid) < 0);
    }

    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 0, id, 1, 1, raw, msgid) < 0);
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, NULL, 0, id, 1, 1, raw, msgid) < 0);

    /* lengths and times that can not be */
    jobject large = fj_new_direct_buffer(10000);
    const jlong bad_lengths[] = {-1, 65, INT32_MAX, INT64_MAX, INT64_MIN, 0x100000001LL};

    for (size_t i = 0; i < sizeof(bad_lengths) / sizeof(bad_lengths[0]); ++i) {
        CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, large, bad_lengths[i], id, 1, 1, large, msgid) < 0);
        CHECK(J(tox_1messagev2_1get_1reaction)(env, thiz, large, bad_lengths[i], id, emoji_back) < 0);
        CHECK(J(tox_1util_1friend_1send_1reaction_1v2)(env, thiz, 0, 0, large, bad_lengths[i]) < 0);
    }

    CHECK(J(tox_1messagev2_1get_1reaction)(env, thiz, large, RAW_REACTION_HEADER_SIZE + emoji_max + 1, id, emoji_back) < 0);
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, -1, 1, raw, msgid) < 0);
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, 0x100000000LL, 1, raw, msgid) < 0);
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, 1, -1, raw, msgid) < 0);
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, 1, 65536, raw, msgid) < 0);

    /* friends that do not exist. 0x100000000 must not be friend 0 */
    CHECK(J(tox_1messagev2_1reaction_1wrap)(env, thiz, 1, emoji, 4, id, 1, 1, raw, msgid) == raw_len);
    const jlong bad_friends[] = {-1, 4242, UINT32_MAX, 0x100000000LL, INT64_MIN, INT64_MAX};

    for (size_t i = 0; i < sizeof(bad_friends) / sizeof(bad_friends[0]); ++i) {
        CHECK(J(tox_1util_1friend_1can_1reaction_1v2)(env, thiz, bad_friends[i]) == 0);
        CHECK(J(tox_1util_1friend_1send_1reaction_1v2)(env, thiz, bad_friends[i], 0, raw, raw_len) < 0);
        CHECK(J(tox_1util_1friend_1send_1reaction_1v2)(env, thiz, bad_friends[i], 1, raw, raw_len) < 0);
    }
}

/* an emoji is only bytes for the glue code: all bytes must arrive without a change, also
 * broken text, and a 0 at the start, in the middle and at the end */
static void test_reaction_bytes_are_not_changed(void)
{
    char all_bytes[256];

    for (int i = 0; i < 256; ++i) {
        all_bytes[i] = (char)i;
    }

    /* all 256 possible values, in 4 reactions */
    for (int i = 0; i < 256; i += TOX_MESSAGEV2_MAX_REACTION_LENGTH) {
        reaction_there_and_back(TOX_MESSAGEV2_REACTION_ACTION_SET, all_bytes + i, TOX_MESSAGEV2_MAX_REACTION_LENGTH);
    }

    reaction_there_and_back(TOX_MESSAGEV2_REACTION_ACTION_SET, "\0", 1);
    reaction_there_and_back(TOX_MESSAGEV2_REACTION_ACTION_SET, "\xf0\x9f\0\x91\0", 5);
    reaction_there_and_back(TOX_MESSAGEV2_REACTION_ACTION_SET, "\xff\xfe", 2);
    reaction_there_and_back(TOX_MESSAGEV2_REACTION_ACTION_SET, " ", 1);
}

/* the friend sends broken reactions, and the Java code of the app throws an exception */
static void test_reaction_from_a_bad_friend(void)
{
    static uint8_t raw[200];
    const int calls_before = fj_call_count(REACTION_CALLBACK);
    const int correction_calls_before = fj_call_count(CORRECTION_CALLBACK);

    /* without action, unknown action, set without emoji, remove with emoji, too long, unknown alter type */
    memset(raw, 1, sizeof(raw));
    raw[ALTER_TYPE_POSITION] = TOX_MESSAGEV2_ALTER_TYPE_REACTION;
    remote_send_correction(raw, RAW_REACTION_HEADER_SIZE - 1);
    remote_send_correction(raw, RAW_REACTION_HEADER_SIZE);
    remote_send_correction(raw, sizeof(raw));
    raw[ACTION_POSITION] = 2;
    remote_send_correction(raw, RAW_REACTION_HEADER_SIZE + 4);
    raw[ACTION_POSITION] = 7;
    remote_send_correction(raw, RAW_REACTION_HEADER_SIZE + 4);
    raw[ALTER_TYPE_POSITION] = 3;
    remote_send_correction(raw, RAW_REACTION_HEADER_SIZE + 4);
    pump(500);
    CHECK(fj_call_count(REACTION_CALLBACK) == calls_before);
    CHECK(fj_call_count(CORRECTION_CALLBACK) == correction_calls_before);

    /* this is a good reaction for the glue code. Java must look at the bytes of the emoji */
    memset(raw, 0xff, sizeof(raw));
    raw[ALTER_TYPE_POSITION] = TOX_MESSAGEV2_ALTER_TYPE_REACTION;
    raw[ACTION_POSITION] = 1;
    want_reaction_calls = calls_before + 1;
    remote_send_correction(raw, RAW_REACTION_HEADER_SIZE + 4);
    CHECK(pump_until(cond_reaction_calls, 30000));

    fj_set_hook(REACTION_CALLBACK, hook_throw);
    want_reaction_calls = calls_before + 2;
    remote_send_correction(raw, RAW_REACTION_HEADER_SIZE + 4);
    CHECK(pump_until(cond_reaction_calls, 30000));
    CHECK(!fj_exception_is_pending());
    fj_set_hook(REACTION_CALLBACK, NULL);
}

static void test_message_v2_reactions(void)
{
    test_start("MessageV2 reactions");
    char longest[TOX_MESSAGEV2_MAX_REACTION_LENGTH];
    memset(longest, 'x', sizeof(longest));
    CHECK(J(tox_1util_1friend_1can_1reaction_1v2)(env, thiz, 0) == 1);
    reaction_there_and_back(TOX_MESSAGEV2_REACTION_ACTION_SET, THUMBS_UP, 4);
    reaction_there_and_back(TOX_MESSAGEV2_REACTION_ACTION_SET, longest, sizeof(longest));
    reaction_there_and_back(TOX_MESSAGEV2_REACTION_ACTION_REMOVE, NULL, 0);
    test_reaction_bytes_are_not_changed();
    test_reaction_wrong_arguments();
    test_reaction_from_a_bad_friend();
    test_end();
}

/* tox does not run: the functions must do nothing */
static void test_reactions_without_tox(void)
{
    test_start("MessageV2 reactions without tox");
    jobject raw = fj_new_direct_buffer(100);
    CHECK(J(tox_1util_1friend_1can_1reaction_1v2)(env, thiz, 0) == 0);
    CHECK(J(tox_1util_1friend_1send_1reaction_1v2)(env, thiz, 0, 0, raw, 100) < 0);
    test_end();
}

static int want_remote_v3 = 0;

static void test_message_v2_v3(void)
{
    test_start("message V2 and V3 functions, buffer sizes");
    const char *text = "message with an id";
    const size_t text_len = strlen(text);

    /* MessageV3: the message id comes from a direct buffer */
    for (int kind = 0; kind < BUFFER_KINDS; ++kind) {
        jobject id = buffer_kind(kind, 32);
        const jint got = J(tox_1messagev3_1get_1new_1message_1id)(env, thiz, id);
        CHECK((kind == 0) == (got == 0));
        const jlong sent = J(tox_1messagev3_1friend_1send_1message)(env, thiz, 0, 0, fj_new_string(text), id, 1700000000);
        CHECK((kind == 0) == (sent >= 0));
    }

    want_remote_messages = remote_messages + 1;
    CHECK(pump_until(cond_remote_message, 30000));
    (void)want_remote_v3;

    /* MessageV2: wrap a text into a raw message, then read it back */
    const jlong raw_size = J(tox_1messagev2_1size)(env, thiz, (jlong)text_len, TOX_FILE_KIND_MESSAGEV2_SEND, 0);
    CHECK(raw_size > (jlong)text_len);

    for (int kind = 0; kind < BUFFER_KINDS; ++kind) {
        jobject text_buffer = fj_new_direct_buffer(text_len);
        memcpy(fj_bytes(text_buffer), text, text_len);
        jobject raw = buffer_kind(kind, (size_t)raw_size);
        jobject msgid = fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE);
        const jint wrapped = J(tox_1messagev2_1wrap)(env, thiz, (jlong)text_len, TOX_FILE_KIND_MESSAGEV2_SEND, 0,
                             text_buffer, 1700000000, 123, raw, msgid);
        CHECK((kind == 0) == (wrapped == 0));

        /* the readers get the same raw buffer (good, too small, not direct, null) */
        jobject back = fj_new_direct_buffer((size_t)raw_size);
        const jlong back_len = J(tox_1messagev2_1get_1message_1text)(env, thiz, raw, raw_size, 0, 0, back);

        if (kind == 0) {
            CHECK(back_len == (jlong)text_len && memcmp(fj_bytes(back), text, text_len) == 0);
            CHECK(J(tox_1messagev2_1get_1ts_1sec)(env, thiz, raw) == 1700000000);
            CHECK(J(tox_1messagev2_1get_1ts_1ms)(env, thiz, raw) == 123);
            CHECK(J(tox_1messagev2_1get_1message_1id)(env, thiz, raw, fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE)) == 0);
        } else {
            J(tox_1messagev2_1get_1ts_1sec)(env, thiz, raw);
            J(tox_1messagev2_1get_1ts_1ms)(env, thiz, raw);
            J(tox_1messagev2_1get_1message_1id)(env, thiz, raw, fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE));
        }

        J(tox_1messagev2_1get_1sync_1message_1type)(env, thiz, raw);
        J(tox_1messagev2_1get_1sync_1message_1pubkey)(env, thiz, raw);
        /* a good raw message, but the buffers for the results are wrong */
        J(tox_1messagev2_1get_1message_1id)(env, thiz, raw, buffer_kind(kind, TOX_PUBLIC_KEY_SIZE));
        J(tox_1messagev2_1get_1message_1text)(env, thiz, raw, raw_size, 0, 0, buffer_kind(kind, (size_t)raw_size));
        J(tox_1util_1friend_1resend_1message_1v2)(env, thiz, 0, raw, raw_size);
        J(tox_1util_1friend_1send_1msg_1receipt_1v2)(env, thiz, 0, 1700000000, buffer_kind(kind, TOX_PUBLIC_KEY_SIZE));
    }

    /* lengths that do not fit the buffers */
    jobject small_text = fj_new_direct_buffer(4);
    jobject raw = fj_new_direct_buffer((size_t)raw_size);
    CHECK(J(tox_1messagev2_1wrap)(env, thiz, 5000, TOX_FILE_KIND_MESSAGEV2_SEND, 0, small_text, 1, 1, raw,
                                  fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE)) != 0);
    CHECK(J(tox_1messagev2_1wrap)(env, thiz, -1, TOX_FILE_KIND_MESSAGEV2_SEND, 0, small_text, 1, 1, raw,
                                  fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE)) != 0);
    J(tox_1messagev2_1get_1message_1text)(env, thiz, raw, 100000, 0, 0, fj_new_direct_buffer(8));
    J(tox_1messagev2_1get_1message_1text)(env, thiz, raw, -1, 0, 0, fj_new_direct_buffer(8));
    J(tox_1util_1friend_1resend_1message_1v2)(env, thiz, 0, raw, 100000);
    J(tox_1util_1friend_1resend_1message_1v2)(env, thiz, 0, raw, -1);

    /* send a V2 message with all its result buffers */
    for (int kind = 0; kind < BUFFER_KINDS; ++kind) {
        J(tox_1util_1friend_1send_1message_1v2)(env, thiz, 0, 0, 1700000000, fj_new_string(text), (jlong)text_len,
                                                buffer_kind(kind, TOX_MAX_FILETRANSFER_SIZE_MSGV2), buffer_kind(kind, 8),
                                                buffer_kind(kind, TOX_PUBLIC_KEY_SIZE));
    }

    J(tox_1util_1friend_1send_1message_1v2)(env, thiz, 0, 0, 1700000000, fj_new_string(text), 100000,
                                            fj_new_direct_buffer(64), fj_new_direct_buffer(8),
                                            fj_new_direct_buffer(TOX_PUBLIC_KEY_SIZE));
    pump(500);
    test_end();
}

static void test_conference(void)
{
    test_start("conference (old group chat) functions");
    const jint conf = J(tox_1conference_1new)(env, thiz);
    CHECK(conf >= 0);
    CHECK(J(tox_1conference_1get_1chatlist_1size)(env, thiz) == 1);
    jlongArray list = J(tox_1conference_1get_1chatlist)(env, thiz);
    CHECK(list != NULL && fj_length(list) == 1 && fj_longs(list)[0] == conf);
    CHECK(J(tox_1conference_1set_1title)(env, thiz, conf, fj_new_string("the title")) >= 0);
    jstring title = J(tox_1conference_1get_1title)(env, thiz, conf);
    CHECK(title != NULL && strcmp(fj_string_utf(title), "the title") == 0);
    CHECK(J(tox_1conference_1get_1title_1size)(env, thiz, conf) == 9);
    CHECK(J(tox_1conference_1peer_1count)(env, thiz, conf) == 1);
    J(tox_1conference_1get_1type)(env, thiz, conf);
    J(tox_1conference_1send_1message)(env, thiz, conf, 0, fj_new_string("hello conference"));

    for (int kind = 0; kind < BUFFER_KINDS; ++kind) {
        const jint got = J(tox_1conference_1get_1id)(env, thiz, conf, buffer_kind(kind, TOX_CONFERENCE_ID_SIZE));
        CHECK((kind == 0) == (got == 0));
    }

    /* join with a cookie that is shorter than Java says */
    CHECK(J(tox_1conference_1join)(env, thiz, 0, fj_new_direct_buffer(8), 500) < 0);
    CHECK(J(tox_1conference_1join)(env, thiz, 0, fj_new_direct_buffer(8), -1) < 0);
    CHECK(J(tox_1conference_1join)(env, thiz, 0, fj_new_heap_buffer(8), 8) < 0);
    CHECK(J(toxav_1join_1av_1groupchat)(env, thiz, 0, fj_new_direct_buffer(8), 500) < 0);
    CHECK(J(toxav_1join_1av_1groupchat)(env, thiz, 0, fj_new_direct_buffer(8), -1) < 0);

    /* a conference that does not exist */
    J(tox_1conference_1get_1title)(env, thiz, 555);
    J(tox_1conference_1get_1title_1size)(env, thiz, 555);
    J(tox_1conference_1peer_1count)(env, thiz, 555);
    J(tox_1conference_1set_1title)(env, thiz, 555, fj_new_string("x"));
    J(tox_1conference_1send_1message)(env, thiz, 555, 0, fj_new_string("x"));
    J(tox_1conference_1get_1id)(env, thiz, 555, fj_new_direct_buffer(TOX_CONFERENCE_ID_SIZE));
    CHECK(J(tox_1conference_1delete)(env, thiz, conf) >= 0);
    CHECK(J(tox_1conference_1get_1chatlist_1size)(env, thiz) == 0);
    test_end();
}

static void test_group(void)
{
    test_start("NGC group functions");
    uint8_t packet[600];
    fill_pattern(packet, sizeof(packet), 9);

    const jlong group = J(tox_1group_1new)(env, thiz, TOX_GROUP_PRIVACY_STATE_PRIVATE, fj_new_string("test group"),
                                           fj_new_string("me"));
    CHECK(group >= 0);
    CHECK(J(tox_1group_1get_1number_1groups)(env, thiz) == 1);
    jlongArray groups = J(tox_1group_1get_1grouplist)(env, thiz);
    CHECK(groups != NULL && fj_length(groups) == 1 && fj_longs(groups)[0] == group);
    jstring name = J(tox_1group_1get_1name)(env, thiz, group);
    CHECK(name != NULL && strcmp(fj_string_utf(name), "test group") == 0);
    J(tox_1group_1get_1topic)(env, thiz, group);
    jstring own_key = J(tox_1group_1self_1get_1public_1key)(env, thiz, group);
    CHECK(own_key != NULL && strlen(fj_string_utf(own_key)) == TOX_GROUP_PEER_PUBLIC_KEY_SIZE * 2);
    J(tox_1group_1self_1get_1peer_1id)(env, thiz, group);
    J(tox_1group_1self_1get_1role)(env, thiz, group);
    J(tox_1group_1get_1peer_1limit)(env, thiz, group);
    J(tox_1group_1get_1privacy_1state)(env, thiz, group);
    J(tox_1group_1is_1connected)(env, thiz, group);
    J(tox_1group_1peer_1count)(env, thiz, group);
    J(tox_1group_1offline_1peer_1count)(env, thiz, group);
    J(tox_1group_1get_1peerlist)(env, thiz, group);
    CHECK(J(tox_1group_1self_1set_1name)(env, thiz, group, fj_new_string("new name")) >= 0);
    J(tox_1group_1send_1message)(env, thiz, group, 0, fj_new_string("hello group"));

    for (int kind = 0; kind < BUFFER_KINDS; ++kind) {
        jobject chat_id = buffer_kind(kind, TOX_GROUP_CHAT_ID_SIZE);
        const jint got = J(tox_1group_1get_1chat_1id)(env, thiz, group, chat_id);
        CHECK((kind == 0) == (got == 0));
        const jlong found = J(tox_1group_1by_1chat_1id)(env, thiz, chat_id);
        CHECK((kind == 0) == (found == group));
    }

    /* custom packets: the length must fit the array */
    J(tox_1group_1send_1custom_1packet)(env, thiz, group, 1, fj_new_byte_array(packet, 100), 100);
    CHECK(J(tox_1group_1send_1custom_1packet)(env, thiz, group, 1, fj_new_byte_array(packet, 10), 600) != 0);
    CHECK(J(tox_1group_1send_1custom_1packet)(env, thiz, group, 1, fj_new_byte_array(packet, 10), -1) != 0);
    CHECK(J(tox_1group_1send_1custom_1private_1packet)(env, thiz, group, 0, 1, fj_new_byte_array(packet, 10), 600) != 0);
    CHECK(J(tox_1group_1send_1custom_1private_1packet)(env, thiz, group, 0, 1, fj_new_byte_array(packet, 10), -1) != 0);
    J(tox_1group_1invite_1friend)(env, thiz, group, 0);
    J(tox_1group_1invite_1friend)(env, thiz, group, 999);
    pump(300);

    /* a group that does not exist */
    J(tox_1group_1get_1name)(env, thiz, 777);
    J(tox_1group_1get_1topic)(env, thiz, 777);
    J(tox_1group_1self_1get_1public_1key)(env, thiz, 777);
    J(tox_1group_1get_1peerlist)(env, thiz, 777);
    J(tox_1group_1peer_1count)(env, thiz, 777);
    J(tox_1group_1send_1message)(env, thiz, 777, 0, fj_new_string("x"));
    J(tox_1group_1self_1set_1name)(env, thiz, 777, fj_new_string("x"));
    J(tox_1group_1get_1chat_1id)(env, thiz, 777, fj_new_direct_buffer(TOX_GROUP_CHAT_ID_SIZE));
    J(tox_1group_1send_1custom_1packet)(env, thiz, 777, 1, fj_new_byte_array(packet, 100), 100);

    CHECK(J(tox_1group_1leave)(env, thiz, group, fj_new_string("bye")) >= 0);
    test_end();
}

static void test_ngc_codecs(void)
{
    test_start("NGC audio and video codec functions, array sizes");
    const int w = 480;
    const int h = 640;
    static uint8_t pcm[960 * 2];
    fill_pattern(pcm, sizeof(pcm), 17);

    /* audio: 960 samples in, opus bytes out */
    jbyteArray encoded = fj_new_byte_array(NULL, 4000);
    const jint encoded_len = J(toxav_1ngc_1audio_1encode)(env, thiz, fj_new_byte_array(pcm, sizeof(pcm)), 960, encoded);
    CHECK(encoded_len > 0 && encoded_len < 4000);
    CHECK(J(toxav_1ngc_1audio_1decode)(env, thiz, encoded, encoded_len, fj_new_byte_array(NULL, 960 * 2 * 6)) > 0);
    /* wrong sizes */
    J(toxav_1ngc_1audio_1encode)(env, thiz, fj_new_byte_array(pcm, 100), 960, encoded);
    J(toxav_1ngc_1audio_1encode)(env, thiz, fj_new_byte_array(pcm, sizeof(pcm)), 960, fj_new_byte_array(NULL, 2));
    J(toxav_1ngc_1audio_1encode)(env, thiz, fj_new_byte_array(pcm, sizeof(pcm)), -1, encoded);
    J(toxav_1ngc_1audio_1decode)(env, thiz, encoded, 100000, fj_new_byte_array(NULL, 960 * 2 * 6));
    J(toxav_1ngc_1audio_1decode)(env, thiz, encoded, -1, fj_new_byte_array(NULL, 960 * 2 * 6));
    J(toxav_1ngc_1audio_1decode)(env, thiz, encoded, encoded_len, fj_new_byte_array(NULL, 10));

    /* video: frames in, H.264 bytes out, and back. A smooth picture, so
     * that the first frame is not over the size limit of an NGC packet. */
    jbyteArray y = fj_new_byte_array(NULL, (size_t)w * h);
    jbyteArray u = fj_new_byte_array(NULL, (size_t)(w / 2) * (h / 2));
    jbyteArray v = fj_new_byte_array(NULL, (size_t)(w / 2) * (h / 2));

    for (size_t i = 0; i < fj_length(y); ++i) {
        fj_bytes(y)[i] = (uint8_t)(((i % (size_t)w) / 4) + ((i / (size_t)w) / 8));
    }

    memset(fj_bytes(u), 128, fj_length(u));
    memset(fj_bytes(v), 128, fj_length(v));
    jbyteArray frame = fj_new_byte_array(NULL, 40000);
    jint frame_len = 0;
    /* the app gives the line length of the decoder as width, that is a
     * bit more than the 480 pixels */
    const int w2 = 480 + 32;
    jbyteArray y2 = fj_new_byte_array(NULL, (size_t)w2 * h);
    jbyteArray u2 = fj_new_byte_array(NULL, (size_t)(w2 / 2) * (h / 2));
    jbyteArray v2 = fj_new_byte_array(NULL, (size_t)(w2 / 2) * (h / 2));
    int encoded_frames = 0;
    int decoded_frames = 0;

    /* encoder and decoder give their first result only after some input */
    for (int i = 0; i < 12; ++i) {
        const jint len = J(toxav_1ngc_1video_1encode)(env, thiz, 500, 40, w, h, y, (jint)fj_length(y), u,
                         (jint)fj_length(u), v, (jint)fj_length(v), frame);

        if (len > 0) {
            ++encoded_frames;
            frame_len = len;
            decoded_frames += J(toxav_1ngc_1video_1decode)(env, thiz, frame, len, w2, h, y2, u2, v2, 0) > 0;
        }
    }

    CHECK(encoded_frames > 0 && frame_len <= 40000);
    CHECK(decoded_frames > 0);

    if (frame_len > 0) {
        J(toxav_1ngc_1video_1decode)(env, thiz, frame, frame_len, w, h, y2, u2, v2, 1);
        /* result arrays that are too small for the frame */
        J(toxav_1ngc_1video_1decode)(env, thiz, frame, frame_len, w, h, fj_new_byte_array(NULL, 100),
                                     fj_new_byte_array(NULL, 10), fj_new_byte_array(NULL, 10), 1);
        J(toxav_1ngc_1video_1decode)(env, thiz, frame, 1000000, w, h, y2, u2, v2, 1);
        J(toxav_1ngc_1video_1decode)(env, thiz, frame, -1, w, h, y2, u2, v2, 1);
    }

    /* a frame from a group peer in the 4:4:4 format: its colour planes are
     * 4 times as big as the u and v arrays that the app has for them */
    {
        const int w4 = 480 + 32;
        jbyteArray y4 = fj_new_byte_array(NULL, (size_t)w4 * h);
        jbyteArray u4 = fj_new_byte_array(NULL, (size_t)(w4 / 2) * (h / 2));
        jbyteArray v4 = fj_new_byte_array(NULL, (size_t)(w4 / 2) * (h / 2));
        jbyteArray in4 = fj_new_byte_array(frame_444, sizeof(frame_444));
        /* the decoder gives a frame back only after some more input */
        for (int i = 0; i < 12; ++i) {
            /* no check of the result: frames from the test above can still
             * come out of the decoder. What counts is that nothing is
             * written over the end of u4 and v4. */
            J(toxav_1ngc_1video_1decode)(env, thiz, in4, (jint)sizeof(frame_444), w4, h, y4, u4, v4, 0);
        }
    }

    /* a frame to encode that is bigger than the 480x640 of the NGC encoder,
     * in arrays of the right size for it */
    {
        const int bw = 960;
        const int bh = 1280;
        J(toxav_1ngc_1video_1encode)(env, thiz, 500, 40, bw, bh, fj_new_byte_array(NULL, (size_t)bw * bh), bw * bh,
                                     fj_new_byte_array(NULL, (size_t)bw * bh / 4), bw * bh / 4,
                                     fj_new_byte_array(NULL, (size_t)bw * bh / 4), bw * bh / 4, frame);
    }

    /* sizes that do not fit the arrays */
    J(toxav_1ngc_1video_1encode)(env, thiz, 500, 40, w, h, fj_new_byte_array(NULL, 100), w * h, u, (jint)fj_length(u), v,
                                 (jint)fj_length(v), frame);
    J(toxav_1ngc_1video_1encode)(env, thiz, 500, 40, w, h, y, (jint)fj_length(y), u, (jint)fj_length(u), v,
                                 (jint)fj_length(v), fj_new_byte_array(NULL, 8));
    J(toxav_1ngc_1video_1encode)(env, thiz, 500, 40, 4000, 4000, y, (jint)fj_length(y), u, (jint)fj_length(u), v,
                                 (jint)fj_length(v), frame);
    J(toxav_1ngc_1video_1encode)(env, thiz, 500, 40, w, h, y, -1, u, -1, v, -1, frame);

    /* RGBA to YUV, with buffers that fit and that do not */
    jobject rgba = fj_new_direct_buffer(64 * 48 * 4);
    jobject yuv = fj_new_direct_buffer(64 * 48 * 3 / 2);
    fill_pattern(fj_bytes(rgba), fj_length(rgba), 77);
    J(crgb2yuv)(env, thiz, rgba, yuv, 64, 48, 64, 48);
    J(crgb2yuv)(env, thiz, rgba, yuv, 640, 480, 640, 480);
    J(crgb2yuv)(env, thiz, rgba, fj_new_direct_buffer(16), 64, 48, 64, 48);
    J(crgb2yuv)(env, thiz, fj_new_direct_buffer(16), yuv, 64, 48, 64, 48);
    J(crgb2yuv)(env, thiz, rgba, yuv, -64, 48, 64, -48);
    J(crgb2yuv)(env, thiz, fj_new_heap_buffer(64 * 48 * 4), yuv, 64, 48, 64, 48);
    test_end();
}

static void test_save_and_kill(void)
{
    test_start("save the profile, tox_kill()");
    char path[400];
    struct stat st;

    J(update_1savedata_1file)(env, thiz, fj_new_string("test passphrase"));
    snprintf(path, sizeof(path), "%s/savedata.tox", data_dir);
    CHECK(stat(path, &st) == 0 && st.st_size > 0);
    J(update_1savedata_1file)(env, thiz, NULL);

    J(tox_1kill)(env, thiz);
    /* after tox_kill() everything must be harmless */
    J(tox_1iterate)(env, thiz);
    CHECK(J(tox_1self_1get_1friend_1list_1size)(env, thiz) <= 0);
    CHECK(J(tox_1friend_1send_1message)(env, thiz, 0, 0, fj_new_string("too late")) < 0);
    J(get_1my_1toxid)(env, thiz);
    J(toxav_1video_1send_1frame)(env, thiz, 0, 320, 240);
    J(tox_1kill)(env, thiz);
    test_end();
}

static void test_passphrase_and_restart(void)
{
    test_start("change the passphrase, start again from the saved profile");
    jstring dir = fj_new_string(data_dir);

    /* 0 is "the passphrase is right" */
    CHECK(J(tox_1savedata_1check_1passphrase)(env, thiz, dir, fj_new_string("test passphrase")) == 0);
    CHECK(J(tox_1savedata_1check_1passphrase)(env, thiz, dir, fj_new_string("wrong")) != 0);
    CHECK(J(tox_1savedata_1check_1passphrase)(env, thiz, fj_new_string("/nonexistent/dir"), fj_new_string("x")) != 0);
    CHECK(J(tox_1savedata_1check_1passphrase)(env, thiz, NULL, NULL) != 0);
    CHECK(J(tox_1savedata_1change_1passphrase)(env, thiz, dir, fj_new_string("wrong"), fj_new_string("new")) != 0);
    CHECK(J(tox_1savedata_1change_1passphrase)(env, thiz, dir, NULL, NULL) != 0);
    CHECK(J(tox_1savedata_1change_1passphrase)(env, thiz, dir, fj_new_string("test passphrase"),
            fj_new_string("the new passphrase")) == 0);
    CHECK(J(tox_1savedata_1check_1passphrase)(env, thiz, dir, fj_new_string("test passphrase")) != 0);
    CHECK(J(tox_1savedata_1check_1passphrase)(env, thiz, dir, fj_new_string("the new passphrase")) == 0);

    /* the app starts tox again: the profile with our friend is loaded.
     * this time it is an older app, that knows nothing about corrections and reactions */
    fj_hide_method(CORRECTION_CALLBACK);
    fj_hide_method(REACTION_CALLBACK);
    J(init)(env, thiz, dir, 1, 0, 0, fj_new_string("127.0.0.1"), 9050, fj_new_string("the new passphrase"), 0, 0, 500, 40,
            8000, 48000, 1);
    J(init_1tox_1callbacks)(env, thiz);
    CHECK(J(tox_1self_1get_1friend_1list_1size)(env, thiz) == 1);
    jstring name = J(tox_1self_1get_1name)(env, thiz);
    CHECK(name != NULL && strcmp(fj_string_utf(name), "app") == 0);
    jstring friend_name = J(tox_1friend_1get_1name)(env, thiz, 0);
    CHECK(friend_name != NULL && strcmp(fj_string_utf(friend_name), "remote peer") == 0);
    pump(1000);
    uint8_t dht_id[TOX_PUBLIC_KEY_SIZE];
    char dht_hex[TOX_PUBLIC_KEY_SIZE * 2 + 1];
    tox_self_get_dht_id(remote, dht_id);
    to_hex(dht_hex, dht_id, sizeof(dht_id));
    J(bootstrap_1single)(env, thiz, fj_new_string("127.0.0.1"), fj_new_string(dht_hex),
                         (long)tox_self_get_udp_port(remote, NULL));
    CHECK(pump_until(cond_friends_connected, 120000));
    static uint8_t correction[100];
    memset(correction, TOX_MESSAGEV2_ALTER_TYPE_CORRECT, sizeof(correction));
    const int correction_calls = fj_call_count(CORRECTION_CALLBACK);
    remote_send_correction(correction, sizeof(correction));
    static uint8_t reaction[RAW_REACTION_HEADER_SIZE + 4];
    memset(reaction, 1, sizeof(reaction));
    reaction[ALTER_TYPE_POSITION] = TOX_MESSAGEV2_ALTER_TYPE_REACTION;
    const int reaction_calls = fj_call_count(REACTION_CALLBACK);
    remote_send_correction(reaction, sizeof(reaction));
    pump(500);
    CHECK(fj_call_count(CORRECTION_CALLBACK) == correction_calls);
    CHECK(fj_call_count(REACTION_CALLBACK) == reaction_calls);
    fj_hide_method(NULL);
    CHECK(J(tox_1friend_1delete)(env, thiz, 0) >= 0);
    J(tox_1friend_1delete)(env, thiz, 0);
    J(tox_1friend_1delete)(env, thiz, 4242);
    CHECK(J(tox_1self_1get_1friend_1list_1size)(env, thiz) == 0);
    J(tox_1kill)(env, thiz);
    test_end();
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOLBF, 0);

    if (argc > 1 && strcmp(argv[1], "-v") == 0) {
        fj_set_verbose(true);
    }

    pthread_t watchdog;
    pthread_create(&watchdog, NULL, watchdog_thread, NULL);
    pthread_detach(watchdog);

    env = fj_env();
    thiz = fj_this();
    remote_start();

    test_corrections_without_tox();
    test_reactions_without_tox();
    test_load_and_init();
    test_name_and_status();
    test_go_online_and_add_friend();
    test_messages();
    test_lossless_packets();
    test_file_transfers();
    test_hash_and_buffers();
    test_getters();
    test_message_v2_send();
    test_message_v2_corrections();
    test_message_v2_reactions();
    test_message_v2_v3();
    test_conference();
    test_group();
    test_ngc_codecs();
    test_av_call();
    test_save_and_kill();
    test_corrections_without_tox();
    test_reactions_without_tox();
    test_passphrase_and_restart();

    toxav_kill(remote_av);
    tox_kill(remote);

    printf("\n%d checks passed, %d checks failed\n", checks_ok, checks_failed);
    return checks_failed == 0 ? 0 : 1;
}
