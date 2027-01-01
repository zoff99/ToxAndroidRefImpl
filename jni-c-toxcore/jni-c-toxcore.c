/**
 * [TRIfA], JNI part of Tox Reference Implementation for Android
 * Copyright (C) 2017 - 2020 Zoff <zoff@zoff.cc>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA  02110-1301, USA.
 */

#define _GNU_SOURCE

#include <ctype.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <dirent.h>
#include <math.h>

#include <sys/types.h>
#include <sys/stat.h>

#include <unistd.h>

#include <fcntl.h>
#include <errno.h>

#ifdef _WIN32
#include <io.h> /* _commit() and _fileno(), see jni_sync_file() */
#endif

#include <tox/tox.h>

#ifdef TOX_HAVE_TOXUTIL
#include <tox/toxutil.h>
#endif

#include <tox/toxav.h>
#include <tox/toxencryptsave.h>

/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
#include <tox/mid_roster.h>
static bool tox_jni_activated_ngcmid = false;
#endif
// #define NGCMID_DEBUG
/* MID_PEERLIST */

#include <sodium/utils.h>

#include <pthread.h>

#include <vpx/vpx_image.h>
#include <vpx/vpx_codec.h>

#define AV_MEDIACODEC 1

#ifdef AV_MEDIACODEC
#include <libavcodec/jni.h>
#endif

#include <libavutil/avutil.h>
#include <x264.h>
#include <opus/opus.h>
#include <sodium.h>

#ifdef __APPLE__
#include <mach/clock.h>
#include <mach/mach.h>
#endif

#ifndef OS_WIN32
#include <sys/time.h>
#endif


// ------- Android/JNI stuff -------
// #include <android/log.h>
#include <jni.h>
// ------- Android/JNI stuff -------


// ----------- version -----------
// ----------- version -----------
#define VERSION_MAJOR 0
#define VERSION_MINOR 99
#define VERSION_PATCH 96
static const char global_version_string[] = "0.99.96";
static const char global_version_asan_string[] = "0.99.96-ASAN";
// ----------- version -----------
// ----------- version -----------





/*
 * ------------------------------------------------------------
 * TOXCORE compatibility layer --------------------------------
 * ------------------------------------------------------------
 */
#ifndef TOXCOMPAT_H_
#define TOXCOMPAT_H_

#if TOX_VERSION_IS_API_COMPATIBLE(0, 2, 0)
#else
// no need to fake the function
#endif

#endif
/*
 * ------------------------------------------------------------
 * TOXCORE compatibility layer --------------------------------
 * ------------------------------------------------------------
 */




/*
 *
 * NGC flag
 *
 */
#define HAVE_TOX_NGC 1
/*
 *
 * NGC flag
 *
 */




#define CLEAR(x) memset(&(x), 0, sizeof(x))
#define c_sleep(x) usleep(1000*x)

#define max(a,b) \
   ({ __typeof__ (a) _a = (a); \
       __typeof__ (b) _b = (b); \
     _a > _b ? _a : _b; })

#define min(a,b) \
   ({ __typeof__ (a) _a = (a); \
       __typeof__ (b) _b = (b); \
     _a < _b ? _a : _b; })


#define CURRENT_LOG_LEVEL 9 // 0 -> error, 1 -> warn, 2 -> info, 9 -> debug
#define MAX_LOG_LINE_LENGTH 1000
#define MAX_FULL_PATH_LENGTH 1000

#define DEFAULT_FPS_SLEEP_MS 160 // default video fps (sleep in msecs. !!)

typedef struct
{
    bool incoming;
    uint32_t state;
    uint32_t audio_bit_rate;
    uint32_t video_bit_rate;
} CallControl;


static const char *savedata_filename = "savedata.tox";
static const char *savedata_tmp_filename = "savedata.tox.tmp";
static int toxav_video_thread_stop = 0;
static int toxav_audio_thread_stop = 0;
static int toxav_iterate_thread_stop = 0;

TOX_CONNECTION my_connection_status = TOX_CONNECTION_NONE;
Tox *tox_global = NULL;
ToxAV *tox_av_global = NULL;
void *tox_av_ngc_vcoders_global = NULL;
void *tox_av_ngc_acoders_global = NULL;
bool global_toxav_valid = false;

/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
MidState *mid_peerlist_global = NULL; /* persistent group roster middleware state */
#endif
/* MID_PEERLIST */


CallControl mytox_CC;
pthread_t tid[3]; // 0 -> toxav_iterate thread, 1 -> video iterate thread, 2 -> audio iterate thread

uint8_t filteraudio_active = 1;
uint8_t filteraudio_incompatible_1 = 1;
uint8_t filteraudio_incompatible_2 = 1;


// ----- JNI stuff -----
JNIEnv *jnienv;
JavaVM *cachedJVM = NULL;
jobject *android_activity;

char *app_data_dir = NULL;
jclass MainActivity = NULL;
jclass TrifaToxService_class = NULL;
jmethodID logger_method = NULL;
jmethodID safe_string_method = NULL;

uint8_t *video_buffer_1 = NULL;
uint8_t *video_buffer_1_u = NULL;
uint8_t *video_buffer_1_v = NULL;
long video_buffer_1_size = 0;
int video_buffer_1_width = 0;
int video_buffer_1_height = 0;
int video_buffer_1_y_size = 0;
int video_buffer_1_u_size = 0;
int video_buffer_1_v_size = 0;

uint8_t *video_buffer_2 = NULL;
uint8_t *video_buffer_2_u = NULL;
uint8_t *video_buffer_2_v = NULL;
long video_buffer_2_size = 0;
int video_buffer_2_y_size = 0;
int video_buffer_2_u_size = 0;
int video_buffer_2_v_size = 0;

uint8_t *audio_buffer_pcm_1 = NULL;
long audio_buffer_pcm_1_size = 0;

uint8_t *audio_buffer_pcm_2 = NULL;
long audio_buffer_pcm_2_size = 0;

/* limits of the NGC codec functions of toxav (they are not in toxav.h) */
#define NGC_AUDIO_MAX_SAMPLES_PER_FRAME 5760
#define NGC_VIDEO_MAX_ENCODED_FRAME_BYTES 36989
static int ngc_audio_channels_global = 1;

/* The send functions read from buffers that Java has set before. These
 * check that Java does not ask for more than such a buffer holds. */
static bool video_buffer_2_holds(jlong bytes)
{
    return (video_buffer_2 != NULL) && (bytes > 0) && (bytes <= (jlong)video_buffer_2_size);
}

static bool video_buffer_2_holds_yuv(jint frame_width_px, jint frame_height_px)
{
    if((frame_width_px <= 0) || (frame_height_px <= 0) || (frame_width_px > 0xffff) || (frame_height_px > 0xffff))
    {
        return false;
    }

    return video_buffer_2_holds((((jlong)frame_width_px * frame_height_px) * 3) / 2);
}

/* The memory of a direct ByteBuffer from Java, or NULL if it is not a
 * direct buffer or holds less than min_capacity bytes. */
static uint8_t *jni_direct_buffer(JNIEnv *env, jobject buffer, jlong min_capacity)
{
    if((buffer == NULL) || (min_capacity < 0))
    {
        return NULL;
    }

    uint8_t *address = (uint8_t *)(*env)->GetDirectBufferAddress(env, buffer);

    if((address == NULL) || ((*env)->GetDirectBufferCapacity(env, buffer) < min_capacity))
    {
        return NULL;
    }

    return address;
}

static bool audio_buffer_pcm_1_holds(jlong sample_count, jint channels)
{
    if((sample_count <= 0) || (sample_count > 0xffff) || (channels <= 0) || (channels > 2))
    {
        return false;
    }

    return (audio_buffer_pcm_1 != NULL) && ((sample_count * channels * 2) <= (jlong)audio_buffer_pcm_1_size);
}

uint8_t global_av_call_active = 0;

/* These two are defined further down in this file. They are declared here
 * because the call audio mutex helpers (av_audio_mutex_lock() and friends)
 * need them. */
extern pthread_mutex_t group_audio___mutex;
void dbg(int level, const char *fmt, ...);

/* ---------------------------------------------------------------------
 * Two simultaneous calls: friend number -> call slot mapping.
 *
 * Java owns this table. It tells us "friend X is call slot 0/1" when a
 * call starts and clears it (slot = -1) when the call ends. All the
 * native buffers below are indexed by that slot.
 *
 * An unknown friend maps to slot 0, which is exactly the old single
 * call behavior, so nothing changes as long as only one call exists.
 * --------------------------------------------------------------------- */
#define JNI_MAX_CALLS 2

static volatile int32_t call_slot_friend[JNI_MAX_CALLS] = { -1, -1 };

/* One incoming video buffer per call slot. Slot 0 is the buffer that
 * video_buffer_1 points to, so old code keeps working unchanged. */
typedef struct video_in_slot_s
{
    uint8_t *buf;
    long size;
    int width;
    int height;
} video_in_slot_t;

static video_in_slot_t video_in_slot[JNI_MAX_CALLS];

/* Java can hand us a new direct ByteBuffer (or take it away) at any
 * moment, while a toxav callback thread is copying a frame into the old
 * one. Two things keep that safe:
 *
 *  - a global reference per slot, so the ByteBuffer object (and with it
 *    its native memory) stays alive until WE release it, even if Java
 *    already dropped its own reference
 *  - one mutex around "change the pointer" and "write into the pointer",
 *    so a copy can never run against a buffer that is being replaced
 *
 * The Java callbacks are always called OUTSIDE this mutex. */
static jobject video_in_slot_ref[JNI_MAX_CALLS] = { NULL, NULL };
static pthread_mutex_t video_slot_mutex = PTHREAD_MUTEX_INITIALIZER;

/* Per call incoming audio info. The old global_* values below are kept as
 * "slot 0" aliases so existing single call readers do not change. */
typedef struct audio_in_slot_s
{
    uint64_t last_pts;
    uint32_t sample_rate;
    uint32_t channels;
    int32_t friend_number;
    int play_gain_percent;
} audio_in_slot_t;

/* scratch buffer used to mix the second call into the first one */
static int16_t *videocall_mix_buf = NULL;

static audio_in_slot_t audio_in_slot[JNI_MAX_CALLS] =
{
    { 0, 48000, 1, -1, 100 },
    { 0, 48000, 1, -1, 100 }
};

/* ---------------------------------------------------------------------
 * The call audio mutex (group_audio___mutex)
 *
 * It protects everything the AV threads and the Java threads share:
 *   - call_slot_friend[] (which friend is in which call slot)
 *   - audio_in_slot[]    (per call audio info, for example the gain)
 *   - the audio pipes
 *   - audio_buffer_pcm_2 and audio_buffer_pcm_2_size (the playback buffer)
 *
 * The mutex is RECURSIVE (see create_tox), so code that already owns it
 * may call a function that locks it again.
 *
 * The two helpers below wrap pthread_mutex_lock() / pthread_mutex_unlock()
 * and check the result. This is the C way of "try / catch": if locking
 * fails, the caller gets 0 back and MUST NOT touch the shared data.
 *
 * How to use them:
 *
 *     if (av_audio_mutex_lock() == 0)
 *     {
 *         return;     // could not lock: do nothing, leave the data alone
 *     }
 *
 *     ... read or write the shared data here ...
 *
 *     av_audio_mutex_unlock();
 * --------------------------------------------------------------------- */

/* returns 1 when we own the mutex now (call av_audio_mutex_unlock() later),
 * returns 0 when locking failed */
static int av_audio_mutex_lock(void)
{
    const int lock_result = pthread_mutex_lock(&group_audio___mutex);

    if (lock_result != 0)
    {
        dbg(0, "av_audio_mutex_lock:ERROR pthread_mutex_lock failed res=%d", lock_result);
        return 0;
    }

    return 1;
}

static void av_audio_mutex_unlock(void)
{
    const int unlock_result = pthread_mutex_unlock(&group_audio___mutex);

    if (unlock_result != 0)
    {
        dbg(0, "av_audio_mutex_unlock:ERROR pthread_mutex_unlock failed res=%d", unlock_result);
    }
}

/* Which call slot does this friend use?
 * An unknown friend (or a failed lock) gives slot 0, which is the old
 * single call behavior. The slot table is read under the mutex, because
 * set_call_slot() can change it at any time from a Java thread. */
static int slot_for_friend(uint32_t friend_number)
{
    int found_slot = 0;
    int i;

    if (av_audio_mutex_lock() == 0)
    {
        return 0;
    }

    for (i = 0; i < JNI_MAX_CALLS; i++)
    {
        if (call_slot_friend[i] == (int32_t)friend_number)
        {
            found_slot = i;
            break;
        }
    }

    av_audio_mutex_unlock();

    return found_slot;
}

int audio_play_volume_percent_c = 10;
float volumeMultiplier = -20.0f;

#define PROCESS_GROUP_INCOMING_AUDIO_EVERY_MS 40
long global_group_audio_acitve_num = -1;
long global_videocall_audio_acitve_num = -1;
int global_videocall_audio_sample_rate = 48000;
int global_videocall_audio_channels = 1;
long global_group_audio_peerbuffers = 0;
uint64_t global_call_audio_last_pts = 0;
uint64_t global_group_audio_last_process_incoming = 0;
int16_t *global_group_audio_peerbuffers_buffer = NULL;
size_t *global_group_audio_peerbuffers_buffer_start_pos = NULL; // byte position inside the buffer where valid data starts
size_t *global_group_audio_peerbuffers_buffer_end_pos = NULL; // byte position inside the buffer where valid can be added at
int16_t *global___audio_group_ret_buf = NULL;
int16_t *global___audio_group_temp_buf = NULL;
pthread_mutex_t group_audio___mutex;

#define GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES (48000*(PROCESS_GROUP_INCOMING_AUDIO_EVERY_MS * 20)/1000) // XY ms PCM16 buffer @48kHz mono int16_t values

// -------- _callbacks_ --------
jmethodID android_tox_callback_self_connection_status_cb_method = NULL;
jmethodID android_tox_callback_friend_name_cb_method = NULL;
jmethodID android_tox_callback_friend_status_message_cb_method = NULL;
jmethodID android_tox_callback_friend_lossless_packet_cb_method = NULL;
jmethodID android_tox_callback_friend_status_cb_method = NULL;
jmethodID android_tox_callback_friend_connection_status_cb_method = NULL;
jmethodID android_tox_callback_friend_typing_cb_method = NULL;
jmethodID android_tox_callback_friend_read_receipt_cb_method = NULL;
jmethodID android_tox_callback_friend_request_cb_method = NULL;
jmethodID android_tox_callback_friend_message_cb_method = NULL;
jmethodID android_tox_callback_friend_message_v2_cb_method = NULL;
jmethodID android_tox_callback_friend_sync_message_v2_cb_method = NULL;
jmethodID android_tox_callback_friend_correct_message_v2_cb_method = NULL;
jmethodID android_tox_callback_friend_reaction_v2_cb_method = NULL;
jmethodID android_tox_callback_friend_read_receipt_message_v2_cb_method = NULL;
jmethodID android_tox_callback_file_recv_control_cb_method = NULL;
jmethodID android_tox_callback_file_chunk_request_cb_method = NULL;
jmethodID android_tox_callback_file_recv_cb_method = NULL;
jmethodID android_tox_callback_file_recv_chunk_cb_method = NULL;
jmethodID android_tox_callback_conference_invite_cb_method = NULL;
jmethodID android_tox_callback_conference_connected_cb_method = NULL;
jmethodID android_tox_callback_conference_message_cb_method = NULL;
jmethodID android_tox_callback_conference_title_cb_method = NULL;
jmethodID android_tox_callback_conference_peer_name_cb_method = NULL;
jmethodID android_tox_callback_conference_peer_list_changed_cb_method = NULL;
jmethodID android_tox_callback_conference_namelist_change_cb_method = NULL;
jmethodID android_tox_log_cb_method = NULL;
// -------- _newGroup-callbacks_ -----
jmethodID android_tox_callback_group_message_cb_method = NULL;
jmethodID android_tox_callback_group_private_message_cb_method = NULL;
jmethodID android_tox_callback_group_invite_cb_method = NULL;
jmethodID android_tox_callback_group_peer_join_cb_method = NULL;
jmethodID android_tox_callback_group_peer_exit_cb_method = NULL;
jmethodID android_tox_callback_group_peer_name_cb_method = NULL;
jmethodID android_tox_callback_group_moderation_cb_method = NULL;
jmethodID android_tox_callback_group_connection_status_cb_method = NULL;
jmethodID android_tox_callback_group_join_fail_cb_method = NULL;
jmethodID android_tox_callback_group_self_join_cb_method = NULL;
jmethodID android_tox_callback_group_topic_cb_method = NULL;
jmethodID android_tox_callback_group_privacy_state_cb_method = NULL;
jmethodID android_tox_callback_group_custom_packet_cb_method = NULL;
jmethodID android_tox_callback_group_custom_private_packet_cb_method = NULL;
// -------- _newGroup-callbacks_ -----
/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
jmethodID android_tox_callback_group_mid_peer_list_changed_cb_method = NULL;
#endif
/* MID_PEERLIST */
// -------- _AV-callbacks_ -----
jmethodID android_toxav_callback_call_cb_method = NULL;
jmethodID android_toxav_callback_video_receive_frame_cb_method = NULL;
jmethodID android_toxav_callback_video_receive_frame_pts_cb_method = NULL;
jmethodID android_toxav_callback_video_receive_frame_h264_cb_method = NULL;
jmethodID android_toxav_callback_call_state_cb_method = NULL;
jmethodID android_toxav_callback_bit_rate_status_cb_method = NULL;
jmethodID android_toxav_callback_audio_receive_frame_cb_method = NULL;
jmethodID android_toxav_callback_audio_receive_frame_pts_cb_method = NULL;
jmethodID android_toxav_callback_group_audio_receive_frame_cb_method = NULL;
jmethodID android_toxav_callback_call_comm_cb_method = NULL;
// -------- _AV-callbacks_ -----
// -------- _callbacks_ --------

// ----- JNI stuff -----



typedef struct DHT_node
{
    const char *ip;
    uint16_t port;
    const char key_hex[TOX_PUBLIC_KEY_SIZE*2 + 1];
    unsigned char key_bin[TOX_PUBLIC_KEY_SIZE];
} DHT_node;




// functions -----------
// functions -----------
// functions -----------
void self_connection_status_cb(Tox *tox, TOX_CONNECTION connection_status, void *user_data);

void friend_name_cb(Tox *tox, uint32_t friend_number, const uint8_t *name, size_t length, void *user_data);
void friend_status_message_cb(Tox *tox, uint32_t friend_number, const uint8_t *message, size_t length, void *user_data);
void friend_lossless_packet_cb(Tox *tox, uint32_t friend_number, const uint8_t *data, size_t length, void *user_data);
void friend_status_cb(Tox *tox, uint32_t friend_number, TOX_USER_STATUS status, void *user_data);
void friend_connection_status_cb(Tox *tox, uint32_t friend_number, TOX_CONNECTION connection_status, void *user_data);
void friend_typing_cb(Tox *tox, uint32_t friend_number, bool is_typing, void *user_data);
void friend_read_receipt_cb(Tox *tox, uint32_t friend_number, uint32_t message_id, void *user_data);
void friend_request_cb(Tox *tox, const uint8_t *public_key, const uint8_t *message, size_t length, void *user_data);
void friend_message_cb(Tox *tox, uint32_t friend_number, TOX_MESSAGE_TYPE type, const uint8_t *message, size_t length,
                       void *user_data);
void friend_message_v2_cb(Tox *tox, uint32_t friend_number, const uint8_t *raw_message, size_t raw_message_len);
void friend_sync_message_v2_cb(Tox *tox, uint32_t friend_number, const uint8_t *raw_message, size_t raw_message_len);
void friend_correct_message_v2_cb(Tox *tox, uint32_t friend_number, const uint8_t *raw_message, size_t raw_message_len);
void friend_reaction_v2_cb(Tox *tox, uint32_t friend_number, const uint8_t *raw_message, size_t raw_message_len);
void friend_read_receipt_message_v2_cb(Tox *tox, uint32_t friend_number, uint32_t ts_sec, const uint8_t *msgid);

void file_recv_control_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, TOX_FILE_CONTROL control,
                          void *user_data);
void file_chunk_request_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint64_t position, size_t length,
                           void *user_data);
void file_recv_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint32_t kind, uint64_t file_size,
                  const uint8_t *filename, size_t filename_length, void *user_data);
void file_recv_chunk_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint64_t position, const uint8_t *data,
                        size_t length, void *user_data);

void conference_invite_cb(Tox *tox, uint32_t friend_number, TOX_CONFERENCE_TYPE type, const uint8_t *cookie,
                          size_t length, void *user_data);
void conference_connected_cb(Tox *tox, uint32_t conference_number, void *user_data);
void conference_message_cb(Tox *tox, uint32_t conference_number, uint32_t peer_number, TOX_MESSAGE_TYPE type,
                           const uint8_t *message, size_t length, void *user_data);
void conference_title_cb(Tox *tox, uint32_t conference_number, uint32_t peer_number, const uint8_t *title,
                         size_t length, void *user_data);

void conference_peer_name_cb(Tox *tox, uint32_t conference_number, uint32_t peer_number,
                             const uint8_t *name, size_t length, void *user_data);

void change_audio_volume_pcm_null(int16_t *buf, size_t buf_size_bytes);
void change_audio_volume_pcm(int16_t *buf, size_t num_samples);

static void group_audio_callback_func(void *tox, uint32_t groupnumber, uint32_t peernumber,
                                      const int16_t *pcm, unsigned int samples, uint8_t channels, uint32_t
                                      sample_rate, void *userdata);

// ------- new Group Callback forward defintions -------
void group_message_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, Tox_Message_Type type,
                      const uint8_t *message, size_t length, uint32_t message_id, void *user_data);

void group_private_message_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, Tox_Message_Type type,
                      const uint8_t *message, size_t length, uint32_t message_id, void *user_data);

void group_invite_cb(Tox *tox, uint32_t friend_number, const uint8_t *invite_data, size_t length,
                                 const uint8_t *group_name, size_t group_name_length, void *user_data);

void group_peer_join_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, void *user_data);

void group_peer_exit_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, Tox_Group_Exit_Type exit_type,
                        const uint8_t *name, size_t name_length, const uint8_t *part_message, size_t length, void *user_data);

void group_custom_packet_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, const uint8_t *data,
                        size_t length, void *user_data);

void group_custom_private_packet_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, const uint8_t *data,
                        size_t length, void *user_data);

/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
void group_mid_peer_list_changed_cb(const uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE], void *user_data);
#endif
/* MID_PEERLIST */

void group_peer_name_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, const uint8_t *name,
                                    size_t length, void *user_data);
void group_moderation_cb(Tox *tox, uint32_t group_number, uint32_t source_peer_id, uint32_t target_peer_id,
                                     Tox_Group_Mod_Event mod_type, void *user_data);
void group_connection_status_cb(Tox *tox, uint32_t group_number, int32_t status,
                                          void *user_data);

void group_join_fail_cb(Tox *tox, uint32_t group_number, Tox_Group_Join_Fail fail_type, void *user_data);

void group_self_join_cb(Tox *tox, uint32_t group_number, void *user_data);

void group_topic_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, const uint8_t *topic, size_t length,
                        void *user_data);

void group_privacy_state_cb(Tox *tox, uint32_t group_number, Tox_Group_Privacy_State privacy_state,
                            void *user_data);
// ------- new Group Callback forward defintions -------


#if TOX_VERSION_IS_API_COMPATIBLE(0, 2, 0)
void conference_peer_list_changed_cb(Tox *tox, uint32_t conference_number, void *user_data);
#else
void conference_namelist_change_cb(Tox *tox, uint32_t conference_number, uint32_t peer_number,
                                   TOX_CONFERENCE_STATE_CHANGE change, void *user_data);
#endif

void tox_log_cb__custom(Tox *tox, TOX_LOG_LEVEL level, const char *file, uint32_t line, const char *func,
                        const char *message, void *user_data);

void android_logger(int level, const char *logtext);
jstring c_safe_string_from_java(const char *instr, size_t len);

void videocall_audio_alloc_peer_buffer();
static int videocall_audio_pipe_ready(int slot);
void videocall_audio_free_peer_buffer();
void videocall_audio_clear_peer_buffer();
void videocall_audio_clear_peer_buffer_slot(int slot);
uint32_t videocall_audio_get_samples_in_buffer();
uint32_t videocall_audio_get_samples_in_buffer_slot(int slot);
uint32_t videocall_audio_any_have_sample_count_in_buffer_count(uint32_t sample_count);
uint32_t videocall_audio_any_have_sample_count_in_buffer_count_slot(uint32_t sample_count, int slot);
void videocall_audio_add_buffer(const int16_t *pcm, uint32_t num_samples);
void videocall_audio_add_buffer_slot(const int16_t *pcm, uint32_t num_samples, int slot);
size_t videocall_audio_read_buffer(uint32_t num_samples, int16_t *ret_buffer);
size_t videocall_audio_read_buffer_slot(uint32_t num_samples, int16_t *ret_buffer, int slot);
int process_incoming_videocall_audio_on_iterate(int delta_new, int want_ms_output, int channles, int sample_rate, int send_empty_buffer);

int16_t *upsample_to_48khz(int16_t *pcm, size_t sample_count, uint8_t channels, uint32_t sampling_rate, uint32_t *sample_count_new);
void group_audio_alloc_peer_buffer(uint32_t global_group_audio_acitve_number);
void group_audio_free_peer_buffer();
uint32_t group_audio_get_samples_in_buffer(uint32_t peernumber);
void group_audio_add_buffer(uint32_t peernumber, int16_t *pcm, uint32_t num_samples);
int16_t *group_audio_get_mixed_output_buffer(uint32_t num_samples);
void group_audio_read_buffer(uint32_t peernumber, uint32_t num_samples, int16_t *ret_buffer);
uint32_t group_audio_any_have_sample_count_in_buffer_count(uint32_t sample_count);
int process_incoming_group_audio_on_iterate(int delta_new, int want_ms_output);

void Pipe_updateIndex(size_t *index, size_t bytes);
size_t Pipe_getUsed(size_t *_rptr, size_t *_wptr);
size_t Pipe_write(const char* data, size_t bytes, void *_buf, size_t *_rptr, size_t *_wptr);
size_t Pipe_read(char* data, size_t bytes, void * check_buf, void *_buf, size_t *_rptr, size_t *_wptr);
size_t Pipe_getFree(size_t *_rptr, size_t *_wptr);
void Pipe_reset(size_t *_rptr, size_t *_wptr);
void Pipe_dump(void *_buf);

// functions -----------
// functions -----------
// functions -----------

#ifdef ANDROID_MEDIACODEC_LOGGING
#include <android/log.h>
static void ff_log_callback(void *ptr, int level, const char *fmt, va_list vl)
{

    switch (level) {
    case AV_LOG_DEBUG:
        __android_log_vprint(ANDROID_LOG_DEBUG, "FFMPEG", fmt, vl);
        break;
    case AV_LOG_VERBOSE:
        __android_log_vprint(ANDROID_LOG_VERBOSE, "FFMPEG", fmt, vl);
        break;
    case AV_LOG_INFO:
        __android_log_vprint(ANDROID_LOG_INFO, "FFMPEG", fmt, vl);
        break;
    case AV_LOG_WARNING:
        __android_log_vprint(ANDROID_LOG_WARN, "FFMPEG", fmt, vl);
        break;
    case AV_LOG_ERROR:
        __android_log_vprint(ANDROID_LOG_ERROR, "FFMPEG", fmt, vl);
        break;
    default:
        __android_log_vprint(ANDROID_LOG_DEBUG, "FFMPEG", fmt, vl);
        break;
    }
}
#endif

void dbg(int level, const char *fmt, ...)
{
    char *level_and_format = NULL;
    char *fmt_copy = NULL;
    char *log_line_str = NULL;

    if(fmt == NULL)
    {
        return;
    }

    if(strlen(fmt) < 1)
    {
        return;
    }

    if((level < 0) || (level > 9))
    {
        level = 0;
    }

    level_and_format = malloc(strlen(fmt) + 3);

    if(!level_and_format)
    {
        return;
    }

    fmt_copy = level_and_format + 2;
    strcpy(fmt_copy, fmt);
    level_and_format[1] = ':';

    if(level == 0)
    {
        level_and_format[0] = 'E';
    }
    else if(level == 1)
    {
        level_and_format[0] = 'W';
    }
    else if(level == 2)
    {
        level_and_format[0] = 'I';
    }
    else
    {
        level_and_format[0] = 'D';
    }

    if(level <= CURRENT_LOG_LEVEL)
    {
        log_line_str = malloc((size_t)MAX_LOG_LINE_LENGTH);
        // memset(log_line_str, 0, (size_t)MAX_LOG_LINE_LENGTH);
        va_list ap;
        va_start(ap, fmt);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
        vsnprintf(log_line_str, (size_t)MAX_LOG_LINE_LENGTH, level_and_format, ap);
#pragma GCC diagnostic pop
        // send "log_line_str" to android
        android_logger(level, log_line_str);
        va_end(ap);
        free(log_line_str);
    }

    if(level_and_format)
    {
        free(level_and_format);
    }
}

#ifdef DEBUG_ENABLE_TRACE_LOGGING
#define TRACE_LOGGER() trace_logger(__FILE__, __LINE__, __func__)
void trace_logger(const char *file, int line, const char *func)
{

    // Only pass the file name, not the entire file path, for privacy reasons.
    // The full path may contain PII of the person compiling toxcore (their
    // username and directory layout).
    const char *filename = strrchr(file, '/');
    file = filename != NULL ? filename + 1 : file;
#if defined(_WIN32) || defined(__CYGWIN__)
    // On Windows, the path separator *may* be a backslash, so we look for that
    // one too.
    const char *windows_filename = strrchr(file, '\\');
    file = windows_filename != nullptr ? windows_filename + 1 : file;
#endif

    dbg(9, "JNI-TRACE:%s:%d:%s", file, line, func);
}
#else
#define TRACE_LOGGER()
#endif

// gives the time in SECONDS sind the epoch (1.1.1970)
time_t get_unix_time(void)
{
    return time(NULL);
}

// gives a counter value that increaes every millisecond
static uint64_t current_time_monotonic_default()
{
    uint64_t time = 0;
#ifdef OS_WIN32
    /* Must hold mono_time->last_clock_lock here */

    /* GetTickCount provides only a 32 bit counter, but we can't use
     * GetTickCount64 for backwards compatibility, so we handle wraparound
     * ourselves.
     */
    uint32_t ticks = GetTickCount();

    /* the higher 32 bits count the number of wrap arounds */
    uint64_t old_ovf = mono_time->time & ~((uint64_t)UINT32_MAX);

    /* Check if time has decreased because of 32 bit wrap from GetTickCount() */
    if (ticks < mono_time->last_clock_mono) {
        /* account for overflow */
        old_ovf += UINT32_MAX + UINT64_C(1);
    }

    if (mono_time->last_clock_update) {
        mono_time->last_clock_mono = ticks;
        mono_time->last_clock_update = false;
    }

    /* splice the low and high bits back together */
    time = old_ovf + ticks;
#else
    struct timespec clock_mono;
#if defined(__APPLE__)
    clock_serv_t muhclock;
    mach_timespec_t machtime;

    host_get_clock_service(mach_host_self(), SYSTEM_CLOCK, &muhclock);
    clock_get_time(muhclock, &machtime);
    mach_port_deallocate(mach_task_self(), muhclock);

    clock_mono.tv_sec = machtime.tv_sec;
    clock_mono.tv_nsec = machtime.tv_nsec;
#else
    clock_gettime(CLOCK_MONOTONIC, &clock_mono);
#endif
    time = 1000ULL * clock_mono.tv_sec + (clock_mono.tv_nsec / 1000000ULL);
#endif
    return time;
}

size_t xnet_pack_u16(uint8_t *bytes, uint16_t v)
{
    bytes[0] = (v >> 8) & 0xff;
    bytes[1] = v & 0xff;
    return sizeof(v);
}

size_t xnet_pack_u32(uint8_t *bytes, uint32_t v)
{
    uint8_t *p = bytes;
    p += xnet_pack_u16(p, (v >> 16) & 0xffff);
    p += xnet_pack_u16(p, v & 0xffff);
    return p - bytes;
}

size_t xnet_unpack_u16(const uint8_t *bytes, uint16_t *v)
{
    uint8_t hi = bytes[0];
    uint8_t lo = bytes[1];
    *v = ((uint16_t)hi << 8) | lo;
    return sizeof(*v);
}

size_t xnet_unpack_u32(const uint8_t *bytes, uint32_t *v)
{
    const uint8_t *p = bytes;
    uint16_t hi;
    uint16_t lo;
    p += xnet_unpack_u16(p, &hi);
    p += xnet_unpack_u16(p, &lo);
    *v = ((uint32_t)hi << 16) | lo;
    return p - bytes;
}


/**
 * Safely extracts a Standard UTF-8 string from a Java jstring.
 * Handles both Desktop (Modified UTF-8 bypass) and Android (Standard UTF-8) quirks.
 * 
 * Returns a malloc'd uint8_t* buffer on success (caller MUST free() it).
 * Returns NULL on failure, and populates out_err with the error code.
 */
static uint8_t* jni_get_utf8_safe(JNIEnv *env, jstring jstr, size_t max_len, size_t *out_len, jint *out_err) {
    *out_err = 0;
    *out_len = 0;
    if (jstr == NULL) { *out_err = -4; return NULL; }

#ifdef JAVA_LINUX
    // --- DESKTOP LOGIC (Forces Standard UTF-8 via Reflection) ---
    jclass stringClass = (*env)->GetObjectClass(env, jstr);
    jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");
    
    jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");
    if (charsetName == NULL) { *out_err = -3; return NULL; } // OOM

    jbyteArray stringJbytes = (jbyteArray)(*env)->CallObjectMethod(env, jstr, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);
    if (stringJbytes == NULL) { *out_err = -3; return NULL; }

    jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    if (plength > (jsize)max_len) {
        (*env)->DeleteLocalRef(env, stringJbytes);
        *out_err = -2; // Too long
        return NULL;
    }

    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);
    if (pBytes == NULL) {
        (*env)->DeleteLocalRef(env, stringJbytes);
        *out_err = -4; // OOM
        return NULL;
    }

    // Allocate our own buffer and copy the bytes
    uint8_t* result = (uint8_t*)malloc((size_t)plength + 1);
    if (result == NULL) {
        (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
        (*env)->DeleteLocalRef(env, stringJbytes);
        *out_err = -4;
        return NULL;
    }

    memcpy(result, pBytes, (size_t)plength);
    result[plength] = '\0'; // Null-terminate for safety
    *out_len = (size_t)plength;

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);
    return result;

#else
    // --- ANDROID LOGIC (Direct C API) ---
    const char *s = (*env)->GetStringUTFChars(env, jstr, NULL);
    if (s == NULL) { *out_err = -4; return NULL; } // OOM

    size_t len = strlen(s);
    if (len > max_len) {
        (*env)->ReleaseStringUTFChars(env, jstr, s);
        *out_err = -2; // Too long
        return NULL;
    }

    // Allocate our own buffer and copy the bytes
    uint8_t* result = (uint8_t*)malloc(len + 1);
    if (result == NULL) {
        (*env)->ReleaseStringUTFChars(env, jstr, s);
        *out_err = -4;
        return NULL;
    }

    memcpy(result, s, len + 1);
    *out_len = len;

    (*env)->ReleaseStringUTFChars(env, jstr, s);
    return result;
#endif
}








/* ----------------------------------------------------------------------
 * Safe file writing: helpers used when the tox save files are written.
 * They work the same on Android, Linux, macOS and Windows.
 * ---------------------------------------------------------------------- */

/*
 * Moves the data of an open file from the OS cache to the storage.
 * Without this, a power loss right after rename() can leave an empty or
 * old file on some file systems. Returns true if it worked.
 */
static bool jni_sync_file(FILE *f)
{
    if (f == NULL)
    {
        return false;
    }
    if (fflush(f) != 0)
    {
        dbg(0, "jni_sync_file:ERROR:fflush failed errno=%d", errno);
        return false;
    }
#ifdef _WIN32
    if (_commit(_fileno(f)) != 0)
#else
    if (fsync(fileno(f)) != 0)
#endif
    {
        dbg(0, "jni_sync_file:ERROR:sync failed errno=%d", errno);
        return false;
    }
    return true;
}

/*
 * Moves the directory entry changes (a rename) of this directory to the
 * storage. Windows has no such call and needs none: there it does nothing.
 * Errors are only logged, some file systems do not support this.
 */
static void jni_sync_dir(const char *dir_path)
{
#ifndef _WIN32
    if (dir_path == NULL)
    {
        return;
    }
    int fd = open(dir_path, O_RDONLY);
    if (fd < 0)
    {
        dbg(0, "jni_sync_dir:ERROR:open failed errno=%d", errno);
        return;
    }
    if (fsync(fd) != 0)
    {
        dbg(0, "jni_sync_dir:ERROR:fsync failed errno=%d", errno);
    }
    close(fd);
#endif
}

/*
 * True while the running profile is NOT the one in savedata.tox: the file
 * exists but could not be decrypted (wrong passphrase or damaged). Then tox
 * runs with a new, temporary profile, and update_savedata_file() must never
 * write that over the real profile. No copy of the file is made: it simply
 * stays as it is, and opens again with the right passphrase.
 * Set in create_tox() before any thread runs, read by update_savedata_file().
 */
static volatile bool savedata_write_blocked = false;

/* ----------------------------------------------------------------------
 * Passphrase of the tox save files (savedata.tox and its mid file).
 * Used by the app to check and to change the passphrase while tox is
 * NOT running. Both files have the same format: one tox_pass_encrypt()
 * block over the whole file.
 * ---------------------------------------------------------------------- */

/* results of the savedata passphrase functions, the same numbers are used in Java */
#define SAVEDATA_PW_RESULT_OK 0
#define SAVEDATA_PW_RESULT_NO_FILE 1
#define SAVEDATA_PW_RESULT_NOT_ENCRYPTED 2
#define SAVEDATA_PW_RESULT_MID_NOT_CHANGED 3
#define SAVEDATA_PW_RESULT_WRONG_PASSPHRASE (-1)
#define SAVEDATA_PW_RESULT_IO_ERROR (-2)
#define SAVEDATA_PW_RESULT_BAD_ARGUMENT (-3)
#define SAVEDATA_PW_RESULT_TOO_BIG (-4)
#define SAVEDATA_PW_RESULT_VERIFY_FAILED (-5)
#define SAVEDATA_PW_RESULT_TOX_RUNNING (-6)
#define SAVEDATA_PW_RESULT_ENCRYPT_FAILED (-7)

/* a save file bigger than this is not read (they are a few hundred KB) */
#define SAVEDATA_PW_MAX_FILE_SIZE (64L * 1024L * 1024L)
/* a longer passphrase is refused (the app uses 44 characters) */
#define SAVEDATA_PW_MAX_PASSPHRASE_LEN 1024
/* name ending of the mid file, next to the save file (same as in create_tox()) */
#define MID_SAVE_FILE_SUFFIX ".mid.save"
/* name ending of the new file while a passphrase change writes it */
#define SAVEDATA_PW_TMP_SUFFIX ".pwchange.tmp"

#ifdef _WIN32
/*
 * Windows rename() can not replace an existing file, MoveFileExA() can, in
 * one step. It is declared here (exactly as in windows.h) instead of
 * including windows.h, whose many macros could clash with names in this file.
 */
#define JNI_MOVEFILE_REPLACE_EXISTING 0x00000001
#define JNI_MOVEFILE_WRITE_THROUGH 0x00000008
__declspec(dllimport) int __stdcall MoveFileExA(const char *existing_file_name, const char *new_file_name,
        unsigned long flags);
#endif

/* Zeroes a buffer that held secret data, then frees it. */
static void jni_pw_free_secret(uint8_t *data, size_t len)
{
    if (data == NULL)
    {
        return;
    }
    if (len > 0)
    {
        sodium_memzero(data, len);
    }
    free(data);
}

/*
 * Reads a whole file into a new buffer (*out_data, the caller frees it).
 * Returns SAVEDATA_PW_RESULT_OK, _NO_FILE, _IO_ERROR or _TOO_BIG.
 */
static int jni_pw_read_file(const char *path, uint8_t **out_data, size_t *out_len)
{
    *out_data = NULL;
    *out_len = 0;

    struct stat st;
    if (stat(path, &st) != 0)
    {
        return SAVEDATA_PW_RESULT_NO_FILE;
    }
    FILE *f = fopen(path, "rb");
    if (f == NULL)
    {
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    if (fseek(f, 0, SEEK_END) != 0)
    {
        fclose(f);
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    long size = ftell(f);
    if (size < 0)
    {
        fclose(f);
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    if (size > SAVEDATA_PW_MAX_FILE_SIZE)
    {
        fclose(f);
        return SAVEDATA_PW_RESULT_TOO_BIG;
    }
    if (fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    if (size == 0)
    {
        // an empty file: no data, the caller sees "not encrypted"
        fclose(f);
        return SAVEDATA_PW_RESULT_OK;
    }
    uint8_t *data = malloc((size_t)size);
    if (data == NULL)
    {
        fclose(f);
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    if (fread(data, 1, (size_t)size, f) != (size_t)size)
    {
        fclose(f);
        jni_pw_free_secret(data, (size_t)size);
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    fclose(f);
    *out_data = data;
    *out_len = (size_t)size;
    return SAVEDATA_PW_RESULT_OK;
}

/*
 * Decrypts the content of a save file into a new buffer (*out_plain, the
 * caller frees it with jni_pw_free_secret()).
 * Returns SAVEDATA_PW_RESULT_OK, _NOT_ENCRYPTED, _WRONG_PASSPHRASE or _IO_ERROR.
 */
static int jni_pw_decrypt(const uint8_t *enc, size_t enc_len, const uint8_t *passphrase, size_t passphrase_len,
                          uint8_t **out_plain, size_t *out_plain_len)
{
    *out_plain = NULL;
    *out_plain_len = 0;

    if ((enc == NULL) || (enc_len < TOX_PASS_ENCRYPTION_EXTRA_LENGTH) || (!tox_is_data_encrypted(enc)))
    {
        return SAVEDATA_PW_RESULT_NOT_ENCRYPTED;
    }
    size_t plain_len = enc_len - TOX_PASS_ENCRYPTION_EXTRA_LENGTH;
    // at least 1 byte, malloc(0) may return NULL
    uint8_t *plain = malloc((plain_len > 0) ? plain_len : 1);
    if (plain == NULL)
    {
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    TOX_ERR_DECRYPTION error;
    if (!tox_pass_decrypt(enc, enc_len, passphrase, passphrase_len, plain, &error))
    {
        jni_pw_free_secret(plain, plain_len);
        return SAVEDATA_PW_RESULT_WRONG_PASSPHRASE;
    }
    *out_plain = plain;
    *out_plain_len = plain_len;
    return SAVEDATA_PW_RESULT_OK;
}

/*
 * Checks if a save file can be decrypted with this passphrase.
 * Returns SAVEDATA_PW_RESULT_OK if it can, otherwise the reason.
 */
static int jni_pw_check_file(const char *path, const uint8_t *passphrase, size_t passphrase_len)
{
    uint8_t *enc = NULL;
    size_t enc_len = 0;
    int res = jni_pw_read_file(path, &enc, &enc_len);
    if (res != SAVEDATA_PW_RESULT_OK)
    {
        return res;
    }
    uint8_t *plain = NULL;
    size_t plain_len = 0;
    res = jni_pw_decrypt(enc, enc_len, passphrase, passphrase_len, &plain, &plain_len);
    jni_pw_free_secret(plain, plain_len);
    free(enc);
    return res;
}

/*
 * Replaces the file "to" with the file "from" in one step: afterwards "to"
 * is either the old or the new file, never missing or half written.
 * Returns true if it worked.
 */
static bool jni_pw_replace_file(const char *from, const char *to)
{
#ifdef _WIN32
    return (MoveFileExA(from, to, JNI_MOVEFILE_REPLACE_EXISTING | JNI_MOVEFILE_WRITE_THROUGH) != 0);
#else
    return (rename(from, to) == 0);
#endif
}

/*
 * Writes data to a new file and syncs it to the storage.
 * Returns SAVEDATA_PW_RESULT_OK or _IO_ERROR (then the file is removed again).
 */
static int jni_pw_write_new_file(const char *path, const uint8_t *data, size_t len)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL)
    {
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    bool ok = (fwrite(data, len, 1, f) == 1);
    if (ok)
    {
        ok = jni_sync_file(f);
    }
    if (fclose(f) != 0)
    {
        ok = false;
    }
    if (!ok)
    {
        remove(path);
        return SAVEDATA_PW_RESULT_IO_ERROR;
    }
    return SAVEDATA_PW_RESULT_OK;
}

/*
 * Changes the passphrase of one save file from old to new:
 *   1. decrypt with the old passphrase
 *   2. encrypt with the new passphrase into "<file>.pwchange.tmp" and sync it
 *   3. read that file back and check that it decrypts to the same data
 *   4. replace the file with it in one step, then sync the directory
 * The file is never half changed: it is either the old or the new one.
 * It is safe to call again after an interruption: a file that already
 * opens with the new passphrase is left as it is.
 * Returns SAVEDATA_PW_RESULT_OK (also for "already new"), _NO_FILE,
 * _NOT_ENCRYPTED (left as it is) or an error (negative).
 */
static int jni_pw_change_file(const char *path, const char *dir,
                              const uint8_t *old_pass, size_t old_pass_len,
                              const uint8_t *new_pass, size_t new_pass_len)
{
    uint8_t *enc = NULL;
    size_t enc_len = 0;
    uint8_t *plain = NULL;
    size_t plain_len = 0;
    uint8_t *new_enc = NULL;
    size_t new_enc_len = 0;
    uint8_t *check_enc = NULL;
    size_t check_enc_len = 0;
    uint8_t *check_plain = NULL;
    size_t check_plain_len = 0;
    char *tmp_path = NULL;

    int res = jni_pw_read_file(path, &enc, &enc_len);
    if (res != SAVEDATA_PW_RESULT_OK)
    {
        goto cleanup;
    }

    // already changed (for example by a run that was interrupted later)?
    res = jni_pw_decrypt(enc, enc_len, new_pass, new_pass_len, &plain, &plain_len);
    if ((res == SAVEDATA_PW_RESULT_OK) || (res == SAVEDATA_PW_RESULT_NOT_ENCRYPTED))
    {
        goto cleanup;
    }

    // 1. decrypt with the old passphrase
    res = jni_pw_decrypt(enc, enc_len, old_pass, old_pass_len, &plain, &plain_len);
    if (res != SAVEDATA_PW_RESULT_OK)
    {
        goto cleanup;
    }

    // 2. encrypt with the new passphrase and write the new file next to the old one
    new_enc_len = plain_len + TOX_PASS_ENCRYPTION_EXTRA_LENGTH;
    new_enc = malloc(new_enc_len);
    tmp_path = calloc(1, MAX_FULL_PATH_LENGTH);
    if ((new_enc == NULL) || (tmp_path == NULL))
    {
        res = SAVEDATA_PW_RESULT_IO_ERROR;
        goto cleanup;
    }
    TOX_ERR_ENCRYPTION enc_error;
    if (!tox_pass_encrypt(plain, plain_len, new_pass, new_pass_len, new_enc, &enc_error))
    {
        dbg(0, "jni_pw_change_file:ERROR:encryption failed error=%d", (int)enc_error);
        res = SAVEDATA_PW_RESULT_ENCRYPT_FAILED;
        goto cleanup;
    }
    int n = snprintf(tmp_path, (size_t)MAX_FULL_PATH_LENGTH, "%s%s", path, SAVEDATA_PW_TMP_SUFFIX);
    if ((n < 0) || (n >= MAX_FULL_PATH_LENGTH))
    {
        res = SAVEDATA_PW_RESULT_BAD_ARGUMENT;
        goto cleanup;
    }
    res = jni_pw_write_new_file(tmp_path, new_enc, new_enc_len);
    if (res != SAVEDATA_PW_RESULT_OK)
    {
        goto cleanup;
    }

    // 3. read the new file back and check it, before the old one is replaced
    res = jni_pw_read_file(tmp_path, &check_enc, &check_enc_len);
    if (res == SAVEDATA_PW_RESULT_OK)
    {
        res = jni_pw_decrypt(check_enc, check_enc_len, new_pass, new_pass_len, &check_plain, &check_plain_len);
    }
    if ((res != SAVEDATA_PW_RESULT_OK) || (check_plain_len != plain_len)
            || (memcmp(check_plain, plain, plain_len) != 0))
    {
        dbg(0, "jni_pw_change_file:ERROR:the new file did not check out");
        remove(tmp_path);
        res = SAVEDATA_PW_RESULT_VERIFY_FAILED;
        goto cleanup;
    }

    // 4. replace the old file in one step
    if (!jni_pw_replace_file(tmp_path, path))
    {
        dbg(0, "jni_pw_change_file:ERROR:replace failed errno=%d", errno);
        remove(tmp_path);
        res = SAVEDATA_PW_RESULT_IO_ERROR;
        goto cleanup;
    }
    jni_sync_dir(dir);
    res = SAVEDATA_PW_RESULT_OK;

cleanup:
    jni_pw_free_secret(plain, plain_len);
    jni_pw_free_secret(check_plain, check_plain_len);
    free(enc);
    free(new_enc);
    free(check_enc);
    free(tmp_path);
    return res;
}

/*
 * Name endings of files next to savedata.tox and its mid file that can hold
 * an older copy of them: the temp file of a normal save (".tmp", the same
 * for the mid file in toxcore), the temp file of an interrupted passphrase
 * change, and the "*.undecryptable" copies an earlier build made.
 */
static const char *SAVEDATA_LEFTOVER_ENDINGS[] = {".tmp", SAVEDATA_PW_TMP_SUFFIX, ".undecryptable"};
#define SAVEDATA_LEFTOVER_ENDING_COUNT (sizeof(SAVEDATA_LEFTOVER_ENDINGS) / sizeof(SAVEDATA_LEFTOVER_ENDINGS[0]))

/*
 * Removes the leftover copies (see SAVEDATA_LEFTOVER_ENDINGS) of one file,
 * so that after a passphrase change no copy with the old passphrase stays.
 * A leftover is only removed while the file itself exists: on Windows a
 * save deletes the file before the rename, so for a moment the temp file
 * can be the only copy. Returns how many files were removed.
 */
static int jni_pw_remove_leftovers_of(const char *path)
{
    struct stat st;
    if ((path == NULL) || (stat(path, &st) != 0))
    {
        return 0;
    }
    char *leftover = calloc(1, MAX_FULL_PATH_LENGTH);
    if (leftover == NULL)
    {
        return 0;
    }
    int removed = 0;
    for (size_t i = 0; i < SAVEDATA_LEFTOVER_ENDING_COUNT; i++)
    {
        int n = snprintf(leftover, (size_t)MAX_FULL_PATH_LENGTH, "%s%s", path, SAVEDATA_LEFTOVER_ENDINGS[i]);
        if ((n < 0) || (n >= MAX_FULL_PATH_LENGTH))
        {
            continue;
        }
        if (stat(leftover, &st) != 0)
        {
            continue;
        }
        if (remove(leftover) == 0)
        {
            removed++;
        }
        else
        {
            dbg(0, "jni_pw_remove_leftovers_of:ERROR:remove failed errno=%d", errno);
        }
    }
    free(leftover);
    return removed;
}

/* Removes the leftover copies of the save file and of the mid file, then syncs the directory. */
static void jni_pw_remove_leftovers(const char *dir, const char *save_path, const char *mid_path)
{
    int removed = jni_pw_remove_leftovers_of(save_path) + jni_pw_remove_leftovers_of(mid_path);
    if (removed > 0)
    {
        dbg(0, "jni_pw_remove_leftovers:removed %d old file(s)", removed);
        jni_sync_dir(dir);
    }
}

/*
 * Builds the paths of the save file and of its mid file in this directory,
 * the same way as create_tox() does. Both buffers need MAX_FULL_PATH_LENGTH bytes.
 * Returns false if a path does not fit.
 */
static bool jni_pw_build_paths(const char *dir, char *save_path, char *mid_path)
{
#ifdef __MINGW32__
    int n = snprintf(save_path, (size_t)MAX_FULL_PATH_LENGTH, "%s\\%s", dir, savedata_filename);
#else
    int n = snprintf(save_path, (size_t)MAX_FULL_PATH_LENGTH, "%s/%s", dir, savedata_filename);
#endif
    if ((n < 0) || (n >= MAX_FULL_PATH_LENGTH))
    {
        return false;
    }
    n = snprintf(mid_path, (size_t)MAX_FULL_PATH_LENGTH, "%s%s", save_path, MID_SAVE_FILE_SUFFIX);
    if ((n < 0) || (n >= MAX_FULL_PATH_LENGTH))
    {
        return false;
    }
    return true;
}

/*
 * Copies a Java string the same way as init() and update_savedata_file()
 * read the passphrase (GetStringUTFChars + strlen), so the bytes are exactly
 * the same on Android and desktop. The caller frees the copy with
 * jni_pw_free_secret(). Returns NULL for a null, empty or too long string.
 */
static char *jni_pw_copy_string(JNIEnv *env, jstring str_j, size_t *out_len)
{
    *out_len = 0;
    if (str_j == NULL)
    {
        return NULL;
    }
    const char *s = (*env)->GetStringUTFChars(env, str_j, NULL);
    if (s == NULL)
    {
        return NULL;
    }
    size_t len = strlen(s);
    char *copy = NULL;
    if ((len > 0) && (len <= SAVEDATA_PW_MAX_PASSPHRASE_LEN))
    {
        copy = strdup(s);
    }
    (*env)->ReleaseStringUTFChars(env, str_j, s);
    if (copy != NULL)
    {
        *out_len = len;
    }
    return copy;
}

static Tox *new_tox(const struct Tox_Options *options, TOX_ERR_NEW *error)
{
#ifdef TOX_HAVE_TOXUTIL
    return tox_utils_new(options, error);
#else
    return tox_new(options, error);
#endif
}

/*
 * Starts Tox. A computer without IPv6 can not open the network port with IPv6 on,
 * so then we try it again without IPv6.
 * return NULL on failure
 */
static Tox *new_tox_with_or_without_ipv6(struct Tox_Options *options, TOX_ERR_NEW *error)
{
    Tox *tox = new_tox(options, error);

    if ((tox == NULL) && (*error == TOX_ERR_NEW_PORT_ALLOC) && (options->ipv6_enabled))
    {
        dbg(1, "create_tox:can not open the network port with IPv6, trying without IPv6");
        options->ipv6_enabled = false;
        tox = new_tox(options, error);
        // HINT: if all ports were in use, then the next try must start with IPv6 again
        options->ipv6_enabled = true;
    }

    return tox;
}

/*
 * return NULL on failure
 */
Tox *create_tox(int udp_enabled, int orbot_enabled, const char *proxy_host, uint16_t proxy_port,
                int local_discovery_enabled_, const uint8_t *passphrase, size_t passphrase_len,
                int enable_ipv6, int force_udp_mode)
{
    /* The audio mutex is also held while we call into Java (the playback
     * callback). Java may call back into JNI on the SAME thread, for
     * example set_call_slot() when a call ends. With a normal mutex that
     * is an instant deadlock, so make it recursive. */
    pthread_mutexattr_t audio_mutex_attr;

    if (pthread_mutexattr_init(&audio_mutex_attr) != 0)
    {
        return NULL;
    }

    if (pthread_mutexattr_settype(&audio_mutex_attr, PTHREAD_MUTEX_RECURSIVE) != 0)
    {
        pthread_mutexattr_destroy(&audio_mutex_attr);
        return NULL;
    }

    const int audio_mutex_res = pthread_mutex_init(&group_audio___mutex, &audio_mutex_attr);
    pthread_mutexattr_destroy(&audio_mutex_attr);

    if (audio_mutex_res != 0)
    {
        return NULL;
    }

    Tox *tox = NULL;
    TOX_ERR_NEW error;
    struct Tox_Options options;
    CLEAR(options);
    dbg(9, "create_tox:1006");
    tox_options_default(&options);
    // uint16_t tcp_port = 33776;
    if (enable_ipv6 == 1)
    {
        options.ipv6_enabled = true;
    }
    else
    {
        options.ipv6_enabled = false;
    }

    if(orbot_enabled == 1)
    {
        options.proxy_type = TOX_PROXY_TYPE_SOCKS5;
        options.proxy_host = proxy_host;
        options.proxy_port = proxy_port;
    }
    else
    {
        options.proxy_type = TOX_PROXY_TYPE_NONE;
    }

    if(udp_enabled == 1)
    {
        options.udp_enabled = true;
    }
    else
    {
        options.udp_enabled = false; // set TCP as default mode for android !!
    }

    if(local_discovery_enabled_ == 1)
    {
        options.local_discovery_enabled = true;
    }
    else
    {
        options.local_discovery_enabled = false;
    }

    options.hole_punching_enabled = true;
    // options.tcp_port = tcp_port;
    options.tcp_port = 0; // TCP relay is disabled !!
    // ------------------------------------------------------------
    // set our own handler for c-toxcore logging messages!!
    options.log_callback = tox_log_cb__custom;
    // ------------------------------------------------------------
    dbg(9, "create_tox:1007");
    char *full_path_filename = calloc(1, MAX_FULL_PATH_LENGTH);
    if (full_path_filename == NULL)
    {
        pthread_mutex_destroy(&group_audio___mutex);
        return NULL;
    }
    dbg(9, "create_tox:1008");
    
    char *mid_save_filename = calloc(1, MAX_FULL_PATH_LENGTH);
    if (mid_save_filename == NULL)
    {
        free(full_path_filename);
        pthread_mutex_destroy(&group_audio___mutex);
        return NULL;
    }

    dbg(9, "create_tox:1008a");

#ifdef __MINGW32__
    snprintf(full_path_filename, (size_t)MAX_FULL_PATH_LENGTH, "%s\\%s", app_data_dir, savedata_filename);
#else
    snprintf(full_path_filename, (size_t)MAX_FULL_PATH_LENGTH, "%s/%s", app_data_dir, savedata_filename);
#endif

    /*
     * Middleware save file:
     * Example:
     *   /home/user/.config/app/tox_save.tox
     * becomes:
     *   /home/user/.config/app/tox_save.tox.mid.save
     */
    int n = snprintf(mid_save_filename,
                     (size_t)MAX_FULL_PATH_LENGTH,
                     "%s" MID_SAVE_FILE_SUFFIX,
                     full_path_filename);

    if (n < 0 || n >= MAX_FULL_PATH_LENGTH) {
        /*
         * Path was truncated or formatting failed.
         * Do not use mid_save_filename.
         */
        free(mid_save_filename);
        mid_save_filename = NULL;
    }

    dbg(9, "create_tox:1009");
    // a new start: the profile on disk is the one that runs, unless decrypting fails below
    savedata_write_blocked = false;
    FILE *f = fopen(full_path_filename, "rb");

    if(f)
    {
        fseek(f, 0, SEEK_END);
        long fsize = ftell(f);
        dbg(0, "create_tox:1009:1:ftell:savedata size=%ld", fsize);
        fseek(f, 0, SEEK_SET);
        uint8_t *savedata_enc = calloc(1, fsize);
        if (savedata_enc == NULL)
        {
            fclose(f);
            free(full_path_filename);
            free(mid_save_filename);
            mid_save_filename = NULL;
            pthread_mutex_destroy(&group_audio___mutex);
            return NULL;
        }

        size_t dummy = fread(savedata_enc, fsize, 1, f);

        if(dummy != 1)
        {
            dbg(0, "create_tox:ERROR:reading savedata_enc failed");
        }

        fclose(f);
        uint8_t *savedata = NULL;
        bool res1 = false;

        if(fsize < TOX_PASS_ENCRYPTION_EXTRA_LENGTH)
        {
        }
        else
        {
            res1 = tox_is_data_encrypted(savedata_enc);
        }

        dbg(9, "create_tox:tox_is_data_encrypted=%d", (int)res1);

        if(res1 == true)
        {
            size_t savedata_len = (size_t)(fsize - TOX_PASS_ENCRYPTION_EXTRA_LENGTH);
            savedata = calloc(1, savedata_len);

            // SECURITY FIX: Check for calloc failure to prevent NULL pointer dereference
            if (savedata == NULL) {
                dbg(0, "create_tox:ERROR:calloc for savedata failed");
                if (savedata_enc)
                {
                    free(savedata_enc);
                }
                free(full_path_filename);
                free(mid_save_filename);
                mid_save_filename = NULL;
                pthread_mutex_destroy(&group_audio___mutex);
                return NULL;
            }

            TOX_ERR_DECRYPTION error2;
            bool res_decrypt = tox_pass_decrypt(savedata_enc, (size_t)fsize, passphrase, passphrase_len, savedata, &error2);
            dbg(9, "create_tox:tox_pass_decrypt:res=%d", (int)res_decrypt);

            if(savedata_enc)
            {
                free(savedata_enc);
            }

            if (!res_decrypt) {
                /*
                 * SECURITY FIX: Decryption failed (e.g., wrong password or corrupted file).
                 * The 'savedata' buffer contains uninitialized memory.
                 * We must NOT pass it to tox_new, nor should we use the inflated 'fsize' length
                 * which would cause a Heap Out-Of-Bounds read inside tox_new!
                 */
                dbg(0, "create_tox:ERROR:tox_pass_decrypt failed (error=%d)", error2);
                /*
                 * A new, temporary profile is created below. It must never be saved:
                 * that would overwrite the real profile in savedata.tox for good.
                 */
                savedata_write_blocked = true;
                free(savedata);
                savedata = NULL;
                options.savedata_type = TOX_SAVEDATA_TYPE_NONE;
                options.savedata_data = NULL;
                options.savedata_length = 0;
            } else {
                options.savedata_type = TOX_SAVEDATA_TYPE_TOX_SAVE;
                options.savedata_data = savedata;
                /* SECURITY FIX: Use the actual decrypted length, not the encrypted file size 'fsize'! */
                options.savedata_length = savedata_len;
            }
        }
        else
        {
            // save data is not encrypted (yet) !
            savedata = savedata_enc;
            options.savedata_type = TOX_SAVEDATA_TYPE_TOX_SAVE;
            options.savedata_data = savedata;
            options.savedata_length = fsize;
        }

        dbg(9, "create_tox:1009:2");
        tox = new_tox_with_or_without_ipv6(&options, &error);
        dbg(9, "create_tox:1009:3 tox=%p error=%d", tox, error);
        int j = 0;

        while(error != 0)
        {
            j++;

            if(j > 100)
            {
                break;
            }

            // could not allocate network port, sleep and try again ...
            c_sleep(150);
            tox = new_tox_with_or_without_ipv6(&options, &error);
            dbg(9, "create_tox:1009:4 tox=%p error=%d", tox, error);
        }

        free((void *)savedata);
    }
    else
    {
        dbg(9, "create_tox:1010");
        tox = new_tox_with_or_without_ipv6(&options, &error);
        dbg(9, "create_tox:1011 tox=%p", tox);
    }

    bool local_discovery_enabled = tox_options_get_local_discovery_enabled(&options);
    dbg(9, "create_tox:local discovery enabled = %d", (int)local_discovery_enabled);
    free(full_path_filename);


    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (tox != NULL)
    {
        if (mid_peerlist_global != NULL)
        {
            mid_free(mid_peerlist_global);
            mid_peerlist_global = NULL;
        }

        if (tox_jni_activated_ngcmid == false) {
            // HINT: purge the savefile
            unlink(mid_save_filename);
        }

        mid_peerlist_global = mid_new(mid_save_filename, passphrase, passphrase_len);
        dbg(9, "MID_PEERLIST:mid_peerlist_global created in create_tox=%p", (void *)mid_peerlist_global);
    }
#endif
    /* MID_PEERLIST */

    free(mid_save_filename);
    mid_save_filename = NULL;

    return tox;
}

void update_savedata_file(const Tox *tox, const uint8_t *passphrase, size_t passphrase_len)
{
    if (tox == NULL)
    {
        dbg(9, "update_savedata_file:ERROR:tox ptr is NULL");
        return;
    }

    if (savedata_write_blocked)
    {
        // the running profile is a temporary one: never write it over the real one (also not the mid file)
        dbg(0, "update_savedata_file:NOT saving, savedata.tox could not be decrypted at the start");
        return;
    }

/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global != NULL)
    {
        if (tox_jni_activated_ngcmid) {
            mid_save(mid_peerlist_global, passphrase, passphrase_len);
        }
    }
#endif
/* MID_PEERLIST */

    bool save_unencrypted = false;
    size_t size_enc = 0;
    uint8_t *savedata_enc = NULL;

    // 1. Get initial estimate
    size_t estimate = tox_get_savedata_size(tox);

    if (estimate < 1)
    {
        dbg(9, "update_savedata_file:ERROR:save file zero bytes size!");
        return;
    }

    // 2. SECURITY FIX: Add a 1MB safety margin to prevent TOCTOU heap buffer overflow.
    // The background tox_iterate thread might process network events that increase 
    // the Tox state size between the estimate and the actual save.
    size_t safe_size = estimate + (1024 * 1024); // 1 MB margin

    char *savedata = calloc(1, safe_size);
    if (savedata == NULL)
    {
        dbg(0, "update_savedata_file:ERROR:calloc failed for safe_size");
        return;
    }

    // 3. Use the new thread-safe function that verifies the buffer size while holding the lock
    size_t final_size = tox_get_savedata_len(tox, (uint8_t *)savedata, safe_size);

    if (final_size == (size_t)-1)
    {
        // This should practically never happen with a 1MB margin, but handle it gracefully
        dbg(0, "update_savedata_file:ERROR:buffer too small due to rapid state growth");
        free(savedata);
        return;
    }

    char *full_path_filename = calloc(1, MAX_FULL_PATH_LENGTH);
    if (full_path_filename == NULL) {
        free(savedata);
        return;
    }

#ifdef __MINGW32__
    snprintf(full_path_filename, (size_t)MAX_FULL_PATH_LENGTH, "%s\\%s", app_data_dir, savedata_filename);
#else
    snprintf(full_path_filename, (size_t)MAX_FULL_PATH_LENGTH, "%s/%s", app_data_dir, savedata_filename);
#endif

    char *full_path_filename_tmp = malloc(MAX_FULL_PATH_LENGTH);
    if (full_path_filename_tmp == NULL) {
        free(savedata);
        free(full_path_filename);
        return;
    }

#ifdef __MINGW32__
    snprintf(full_path_filename_tmp, (size_t)MAX_FULL_PATH_LENGTH, "%s\\%s", app_data_dir, savedata_tmp_filename);
#else
    snprintf(full_path_filename_tmp, (size_t)MAX_FULL_PATH_LENGTH, "%s/%s", app_data_dir, savedata_tmp_filename);
#endif

    if ((passphrase == NULL) || (passphrase_len == 0))
    {
        dbg(9, "update_savedata_file:!!!!!!! saving UN-encrypted !!!!!!!");
        save_unencrypted = true;
    }
    else
    {
        // 4. Use final_size for encryption to ensure we encrypt exactly the valid data
        size_enc = final_size + TOX_PASS_ENCRYPTION_EXTRA_LENGTH;
        savedata_enc = calloc(1, size_enc);
        
        if (savedata_enc == NULL) {
            dbg(0, "update_savedata_file:ERROR:calloc failed for savedata_enc");
            free(savedata);
            free(full_path_filename);
            free(full_path_filename_tmp);
            return;
        }

        TOX_ERR_ENCRYPTION error;
        tox_pass_encrypt((const uint8_t *)savedata, final_size, passphrase, passphrase_len, savedata_enc, &error);

        if ((size_enc < TOX_PASS_ENCRYPTION_EXTRA_LENGTH) || (error != TOX_ERR_ENCRYPTION_OK))
        {
            dbg(9, "update_savedata_file:ERROR:encryption failed: error=%d", (int)error);
            free(savedata);
            free(savedata_enc);
            free(full_path_filename);
            free(full_path_filename_tmp);
            return;
        }
        else
        {
            bool res = tox_is_data_encrypted((const uint8_t *)savedata_enc);
            if (!res)
            {
                dbg(9, "update_savedata_file:ERROR:savedata_enc is corrupted");
                free(savedata);
                free(savedata_enc);
                free(full_path_filename);
                free(full_path_filename_tmp);
                return;
            }
        }
    }

    FILE *f = fopen(full_path_filename_tmp, "wb");
    /* SECURITY FIX: Check for fopen failure to prevent passing NULL to fwrite/fclose which causes segfaults */
    if (f == NULL) {
        dbg(0, "update_savedata_file:ERROR:fopen failed for %s", full_path_filename_tmp);
        free(savedata);
        free(savedata_enc);
        free(full_path_filename);
        free(full_path_filename_tmp);
        return;
    }
    
    // 5. Write exactly final_size bytes. Zero file bloat.
    if (save_unencrypted)
    {
        fwrite((const void *)savedata, final_size, 1, f);
    }
    else
    {
        fwrite((const void *)savedata_enc, size_enc, 1, f);
    }

    // the data must be on the storage before the rename below replaces the old file
    jni_sync_file(f);
    
    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    // dbg(0, "update_savedata_file:ftell:savedata size=%ld", fsize);
    fseek(f, 0, SEEK_SET);
    fclose(f);

    if (fsize < 1)
    {
        dbg(9, "update_savedata_file:ERROR:fsize < 1");
        free(savedata);
        free(savedata_enc);
        free(full_path_filename);
        free(full_path_filename_tmp);
        return;
    }

    // dbg(9, "update_savedata_file:rename src=%s dst=%s", full_path_filename_tmp, full_path_filename);

#ifdef __MINGW32__
    // HINT: rename() will refuse to overwrite existing files with WIN32 mingw
    unlink(full_path_filename);
#endif

    int res_rename = rename(full_path_filename_tmp, full_path_filename);
    // dbg(9, "update_savedata_file:rename src=%s dst=%s res=%d", full_path_filename_tmp, full_path_filename, res_rename);
    if (res_rename == 0)
    {
        // make the rename itself survive a power loss
        jni_sync_dir(app_data_dir);
    }
    free(savedata);
    free(savedata_enc);
    free(full_path_filename);
    free(full_path_filename_tmp);
}


void export_savedata_file_unsecure(const Tox *tox, const uint8_t *passphrase, size_t passphrase_len,
                                   const char *export_full_path_of_file)
{
    if (tox == NULL || export_full_path_of_file == NULL)
    {
        return;
    }

    // 1. Get initial estimate
    size_t estimate = tox_get_savedata_size(tox);
    dbg(9, "export_savedata_file_unsecure:tox_get_savedata_size=%d", (int)estimate);

    if (estimate < 1) {
        dbg(9, "export_savedata_file_unsecure:ERROR:size < 1");
        return;
    }

    // 2. SECURITY FIX: Add a 1MB safety margin to prevent TOCTOU heap buffer overflow.
    // The background tox_iterate thread might process network events that increase 
    // the Tox state size between the estimate and the actual save.
    size_t safe_size = estimate + (1024 * 1024); // 1 MB margin

    char *savedata = calloc(1, safe_size);
    /* SECURITY FIX: Check for calloc failure to prevent NULL pointer dereference */
    if (savedata == NULL) {
        dbg(0, "export_savedata_file_unsecure:ERROR:calloc failed for safe_size");
        return;
    }

    // 3. Use the new thread-safe function that verifies the buffer size while holding the lock
    size_t final_size = tox_get_savedata_len(tox, (uint8_t *)savedata, safe_size);

    if (final_size == (size_t)-1) {
        // This should practically never happen with a 1MB margin, but handle it gracefully
        dbg(0, "export_savedata_file_unsecure:ERROR:buffer too small due to rapid state growth");
        free(savedata);
        return;
    }

    FILE *f = fopen(export_full_path_of_file, "wb");
    /* SECURITY FIX: Check for fopen failure to prevent passing NULL to fwrite/fclose which causes segfaults */
    if (f == NULL) {
        dbg(0, "export_savedata_file_unsecure:ERROR:fopen failed for %s", export_full_path_of_file);
        free(savedata);
        return;
    }

    // 4. Write exactly final_size bytes. Zero file bloat.
    fwrite(savedata, final_size, 1, f);
    fclose(f);

    free(savedata);
}


// fill string with toxid in upper case hex.
// size of toxid_str needs to be: [TOX_ADDRESS_SIZE*2 + 1] !!
void get_my_toxid(Tox *tox, char *toxid_str)
{
    uint8_t tox_id_bin[TOX_ADDRESS_SIZE];
    tox_self_get_address(tox, tox_id_bin);
    char tox_id_hex_local[TOX_ADDRESS_SIZE*2 + 1];
    CLEAR(tox_id_hex_local);
    sodium_bin2hex(tox_id_hex_local, (TOX_ADDRESS_SIZE * 2 + 1), tox_id_bin, TOX_ADDRESS_SIZE);

    for(size_t i = 0; i < (TOX_ADDRESS_SIZE * 2); i ++)
    {
        tox_id_hex_local[i] = toupper(tox_id_hex_local[i]);
    }

    snprintf(toxid_str, (size_t)(TOX_ADDRESS_SIZE*2 + 1), "%s", (const char *)tox_id_hex_local);
}

void toxpk_hex_to_bin(unsigned char *public_key, const char *public_key_str)
{
    sodium_hex2bin(public_key, TOX_PUBLIC_KEY_SIZE, public_key_str, (TOX_PUBLIC_KEY_SIZE*2), NULL, NULL, NULL);
}

void toxid_hex_to_bin(unsigned char *toxid, const char *toxid_str)
{
    sodium_hex2bin(toxid, TOX_ADDRESS_SIZE, toxid_str, (TOX_ADDRESS_SIZE*2), NULL, NULL, NULL);
}

void toxid_bin_to_hex(const uint8_t *toxid, char *toxid_str)
{
    char tox_id_hex_local[TOX_ADDRESS_SIZE*2 + 1];
    CLEAR(tox_id_hex_local);
    sodium_bin2hex(tox_id_hex_local, (TOX_ADDRESS_SIZE * 2 + 1), toxid, TOX_ADDRESS_SIZE);

    for(size_t i = 0; i < (TOX_ADDRESS_SIZE * 2); i ++)
    {
        tox_id_hex_local[i] = toupper(tox_id_hex_local[i]);
    }

    snprintf(toxid_str, (size_t)(TOX_ADDRESS_SIZE*2 + 1), "%s", (const char *)tox_id_hex_local);
}

void toxpk_bin_to_hex(const uint8_t *public_key, char *public_key_str)
{
    char tox_pk_hex_local[TOX_PUBLIC_KEY_SIZE*2 + 1];
    CLEAR(tox_pk_hex_local);
    sodium_bin2hex(tox_pk_hex_local, (TOX_PUBLIC_KEY_SIZE * 2 + 1), public_key, TOX_PUBLIC_KEY_SIZE);

    for(size_t i = 0; i < (TOX_PUBLIC_KEY_SIZE * 2); i ++)
    {
        tox_pk_hex_local[i] = toupper(tox_pk_hex_local[i]);
    }

    snprintf(public_key_str, (size_t)(TOX_PUBLIC_KEY_SIZE*2 + 1), "%s", (const char *)tox_pk_hex_local);
}

void toxgppk_bin_to_hex(const uint8_t *public_key, char *public_key_str)
{
    char tox_pk_hex_local[TOX_GROUP_PEER_PUBLIC_KEY_SIZE*2 + 1];
    CLEAR(tox_pk_hex_local);
    sodium_bin2hex(tox_pk_hex_local, (TOX_GROUP_PEER_PUBLIC_KEY_SIZE * 2 + 1), public_key, TOX_GROUP_PEER_PUBLIC_KEY_SIZE);

    for(size_t i = 0; i < (TOX_GROUP_PEER_PUBLIC_KEY_SIZE * 2); i ++)
    {
        tox_pk_hex_local[i] = toupper(tox_pk_hex_local[i]);
    }

    snprintf(public_key_str, (size_t)(TOX_GROUP_PEER_PUBLIC_KEY_SIZE*2 + 1), "%s", (const char *)tox_pk_hex_local);
}

void print_tox_id(Tox *tox)
{
    char tox_id_hex[TOX_ADDRESS_SIZE*2 + 1];
    CLEAR(tox_id_hex);
    get_my_toxid(tox, tox_id_hex);
    // dbg(2, "MyToxID:%s", tox_id_hex);
}

void init_tox_callbacks()
{
#ifdef TOX_HAVE_TOXUTIL
    // -------- _callbacks_ --------
    tox_callback_friend_name(tox_global, friend_name_cb);
    tox_callback_friend_status_message(tox_global, friend_status_message_cb);
    tox_callback_friend_status(tox_global, friend_status_cb);
    tox_callback_friend_typing(tox_global, friend_typing_cb);
    tox_callback_friend_read_receipt(tox_global, friend_read_receipt_cb);
    tox_callback_friend_request(tox_global, friend_request_cb);
    tox_callback_friend_message(tox_global, friend_message_cb);
    tox_callback_conference_invite(tox_global, conference_invite_cb);
    tox_callback_conference_connected(tox_global, conference_connected_cb);
    tox_callback_conference_message(tox_global, conference_message_cb);
    tox_callback_conference_title(tox_global, conference_title_cb);
    tox_callback_conference_peer_name(tox_global, conference_peer_name_cb);
#if TOX_VERSION_IS_API_COMPATIBLE(0, 2, 0)
    tox_callback_conference_peer_list_changed(tox_global, conference_peer_list_changed_cb);
#else
    tox_callback_conference_namelist_change(tox_global, conference_namelist_change_cb);
#endif
    // --------------------
    tox_utils_callback_self_connection_status(tox_global, self_connection_status_cb);
    tox_callback_self_connection_status(tox_global, tox_utils_self_connection_status_cb);
    tox_utils_callback_friend_connection_status(tox_global, friend_connection_status_cb);
    tox_callback_friend_connection_status(tox_global, tox_utils_friend_connection_status_cb);
    // ----------- custom packets -----------
    // tox_utils_callback_friend_lossless_packet(tox_global, friend_lossless_packet_cb);
    // tox_callback_friend_lossless_packet(tox_global, tox_utils_friend_lossless_packet_cb);
    tox_utils_callback_friend_lossless_packet(tox_global, friend_lossless_packet_cb);
    tox_callback_friend_lossless_packet_per_pktid(tox_global, tox_utils_friend_lossless_packet_cb, 170);
    tox_callback_friend_lossless_packet_per_pktid(tox_global, friend_lossless_packet_cb, 176);
    tox_callback_friend_lossless_packet_per_pktid(tox_global, friend_lossless_packet_cb, 181);
    // ----------- custom packets -----------
    tox_utils_callback_file_recv_control(tox_global, file_recv_control_cb);
    tox_callback_file_recv_control(tox_global, tox_utils_file_recv_control_cb);
    tox_utils_callback_file_chunk_request(tox_global, file_chunk_request_cb);
    tox_callback_file_chunk_request(tox_global, tox_utils_file_chunk_request_cb);
    tox_utils_callback_file_recv(tox_global, file_recv_cb);
    tox_callback_file_recv(tox_global, tox_utils_file_recv_cb);
    tox_utils_callback_file_recv_chunk(tox_global, file_recv_chunk_cb);
    tox_callback_file_recv_chunk(tox_global, tox_utils_file_recv_chunk_cb);
    tox_utils_callback_friend_message_v2(tox_global, friend_message_v2_cb);
    tox_utils_callback_friend_sync_message_v2(tox_global, friend_sync_message_v2_cb);

    if(android_tox_callback_friend_correct_message_v2_cb_method != NULL)
    {
        tox_utils_callback_friend_correct_message_v2(tox_global, friend_correct_message_v2_cb);
    }

    if(android_tox_callback_friend_reaction_v2_cb_method != NULL)
    {
        tox_utils_callback_friend_reaction_v2(tox_global, friend_reaction_v2_cb);
    }

    tox_utils_callback_friend_read_receipt_message_v2(tox_global, friend_read_receipt_message_v2_cb);
    // -------- _callbacks_ --------
#else
    // -------- _callbacks_ --------
    tox_callback_self_connection_status(tox_global, self_connection_status_cb);
    tox_callback_friend_name(tox_global, friend_name_cb);
    tox_callback_friend_status_message(tox_global, friend_status_message_cb);
    tox_callback_friend_status(tox_global, friend_status_cb);
    tox_callback_friend_connection_status(tox_global, friend_connection_status_cb);
    tox_callback_friend_typing(tox_global, friend_typing_cb);
    tox_callback_friend_read_receipt(tox_global, friend_read_receipt_cb);
    tox_callback_friend_request(tox_global, friend_request_cb);
    tox_callback_friend_message(tox_global, friend_message_cb);
    tox_callback_file_recv_control(tox_global, file_recv_control_cb);
    tox_callback_file_chunk_request(tox_global, file_chunk_request_cb);
    tox_callback_file_recv(tox_global, file_recv_cb);
    tox_callback_file_recv_chunk(tox_global, file_recv_chunk_cb);
    tox_callback_conference_invite(tox_global, conference_invite_cb);
    tox_callback_conference_connected(tox_global, conference_connected_cb);
    tox_callback_conference_message(tox_global, conference_message_cb);
    tox_callback_conference_title(tox_global, conference_title_cb);
    tox_callback_conference_peer_name(tox_global, conference_peer_name_cb);
#if TOX_VERSION_IS_API_COMPATIBLE(0, 2, 0)
    tox_callback_conference_peer_list_changed(tox_global, conference_peer_list_changed_cb);
#else
    tox_callback_conference_namelist_change(tox_global, conference_namelist_change_cb);
#endif
    // tox_callback_friend_lossy_packet(tox_global, friend_lossy_packet_cb);
    // -------- _callbacks_ --------
#endif

    // -------- newGroups _callbacks_ --------
#ifdef HAVE_TOX_NGC
    tox_callback_group_message(tox_global, group_message_cb);
    tox_callback_group_private_message(tox_global, group_private_message_cb);
    tox_callback_group_invite(tox_global, group_invite_cb);
    tox_callback_group_peer_join(tox_global, group_peer_join_cb);
    tox_callback_group_peer_exit(tox_global, group_peer_exit_cb);
    tox_callback_group_join_fail(tox_global, group_join_fail_cb);
    tox_callback_group_self_join(tox_global, group_self_join_cb);
    tox_callback_group_peer_name(tox_global, group_peer_name_cb);
    tox_callback_group_moderation(tox_global, group_moderation_cb);
    tox_callback_group_connection_status(tox_global, group_connection_status_cb);
    tox_callback_group_topic(tox_global, group_topic_cb);
    tox_callback_group_privacy_state(tox_global, group_privacy_state_cb);
    tox_callback_group_custom_packet(tox_global, group_custom_packet_cb);
    tox_callback_group_custom_private_packet(tox_global, group_custom_private_packet_cb);
#endif
    // -------- newGroups _callbacks_ --------

    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global != NULL) {
        if (tox_jni_activated_ngcmid) {
            mid_set_peer_list_changed_cb(mid_peerlist_global, group_mid_peer_list_changed_cb, NULL);
            dbg(9, "MID_PEERLIST:peer_list_changed_cb registered");
        }
    }
#endif
   /* MID_PEERLIST */


}




// ------------- JNI -------------
// ------------- JNI -------------
// ------------- JNI -------------

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *jvm, void *reserved)
{
    TRACE_LOGGER();
    JNIEnv *env_this;
    cachedJVM = jvm;

    if((*jvm)->GetEnv(jvm, (void **) &env_this, JNI_VERSION_1_6))
    {
        // dbg(0,"Could not get JVM");
        return JNI_ERR;
    }

#ifdef AV_MEDIACODEC

    // Required for MediaCodec HW decoder
    if(av_jni_set_java_vm(jvm, NULL) != 0)
    {
    }

#ifdef ANDROID_MEDIACODEC_LOGGING
    av_log_set_level(AV_LOG_TRACE);
    av_log_set_callback(ff_log_callback);
#endif

#endif
    // dbg(0,"++ Found JVM ++");
    return JNI_VERSION_1_6;
}

JNIEnv *AttachJava();

JNIEnv *jni_getenv()
{
    JNIEnv *env_this = NULL;

    if (cachedJVM == NULL)
    {
        return NULL;
    }

    /* env_this used to be uninitialized: if GetEnv failed (thread not
     * attached, wrong JNI version) we returned a random stack value and
     * the caller dereferenced it. That is a native crash. */
    const jint res = (*cachedJVM)->GetEnv(cachedJVM, (void **) &env_this, JNI_VERSION_1_6);

    if (res == JNI_OK)
    {
        return env_this;
    }

    if (res == JNI_EDETACHED)
    {
        /* a toxcore thread that was never attached: attach it now, it
         * stays attached for the lifetime of the thread */
        return AttachJava();
    }

    return NULL;
}

/*
 * A Java callback that throws leaves a PENDING EXCEPTION on the JNIEnv.
 * The next JNI call on that thread then aborts the whole process with
 * "JNI DETECTED ERROR IN APPLICATION: ... with pending exception"
 * (this is checked even harder when -Xcheck:jni is on).
 *
 * Every AV callback below therefore clears a pending exception right
 * after the call. The Java side logs its own errors, one bad frame must
 * never take the tox thread down.
 */
static void jni_clear_pending_exception(JNIEnv *env)
{
    if (env == NULL)
    {
        return;
    }

    if ((*env)->ExceptionCheck(env) == JNI_TRUE)
    {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
    }
}


JNIEnv *AttachJava()
{
    JavaVMAttachArgs args = {JNI_VERSION_1_6, 0, 0};
    JNIEnv *java = NULL;

    if (cachedJVM == NULL)
    {
        return NULL;
    }
#ifdef JAVA_LINUX
    (*cachedJVM)->AttachCurrentThread(cachedJVM, (void **)&java, &args);
#else
    (*cachedJVM)->AttachCurrentThread(cachedJVM, &java, &args);
#endif
    return java;
}

int android_find_class_global(char *name, jclass *ret)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    *ret = (*jnienv2)->FindClass(jnienv2, name);

    if(!*ret)
    {
        return 0;
    }

    *ret = (*jnienv2)->NewGlobalRef(jnienv2, *ret);
    return 1;
}

int android_find_method(jclass class, char *name, char *args, jmethodID *ret)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    *ret = (*jnienv2)->GetMethodID(jnienv2, class, name, args);

    if(*ret == NULL)
    {
        return 0;
    }

    return 1;
}


int android_find_static_method(jclass class, char *name, char *args, jmethodID *ret)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    *ret = (*jnienv2)->GetStaticMethodID(jnienv2, class, name, args);

    if(*ret == NULL)
    {
        return 0;
    }

    return 1;
}

// -------- _callbacks_ --------
void android_tox_callback_self_connection_status_cb(int a_TOX_CONNECTION)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_self_connection_status_cb_method, (jint)a_TOX_CONNECTION);
}

void self_connection_status_cb(Tox *tox, TOX_CONNECTION connection_status, void *user_data)
{
    switch(connection_status)
    {
        case TOX_CONNECTION_NONE:
            // dbg(2, "Offline");
            my_connection_status = TOX_CONNECTION_NONE;
            android_tox_callback_self_connection_status_cb((int)my_connection_status);
            break;

        case TOX_CONNECTION_TCP:
            // dbg(2, "Online, using TCP");
            my_connection_status = TOX_CONNECTION_TCP;
            android_tox_callback_self_connection_status_cb((int)my_connection_status);
            break;

        case TOX_CONNECTION_UDP:
            // dbg(2, "Online, using UDP");
            my_connection_status = TOX_CONNECTION_UDP;
            android_tox_callback_self_connection_status_cb((int)my_connection_status);
            break;
    }
}

void android_tox_callback_friend_name_cb(uint32_t friend_number, const uint8_t *name, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jstring js1 = c_safe_string_from_java((char *)name, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_name_cb_method, (jlong)(unsigned long long)friend_number, js1,
                                     (jlong)(unsigned long long)length);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}

void friend_name_cb(Tox *tox, uint32_t friend_number, const uint8_t *name, size_t length, void *user_data)
{
    android_tox_callback_friend_name_cb(friend_number, name, length);
}

void android_tox_callback_friend_status_message_cb(uint32_t friend_number, const uint8_t *message, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jstring js1 = c_safe_string_from_java((char *)message, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_status_message_cb_method, (jlong)(unsigned long long)friend_number, js1,
                                     (jlong)(unsigned long long)length);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}

void friend_status_message_cb(Tox *tox, uint32_t friend_number, const uint8_t *message, size_t length, void *user_data)
{
    android_tox_callback_friend_status_message_cb(friend_number, message, length);
}

void android_tox_callback_friend_lossless_packet_cb(uint32_t friend_number, const uint8_t *data, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)length);

    if(data2 == NULL)
    {
        // TODO: catch this OOM error!!
        // return; // out of memory error thrown
    }

    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)length, (const jbyte *)data);
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_lossless_packet_cb_method,
                                     (jlong)(unsigned long long)friend_number,
                                     data2,
                                     (jlong)(unsigned long long)length);
    (*jnienv2)->DeleteLocalRef(jnienv2, data2);
}

void friend_lossless_packet_cb(Tox *tox, uint32_t friend_number, const uint8_t *data, size_t length,
                               void *user_data)
{
    android_tox_callback_friend_lossless_packet_cb(friend_number, data, length);
}

void android_tox_callback_friend_status_cb(uint32_t friend_number, TOX_USER_STATUS status)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_status_cb_method, (jlong)(unsigned long long)friend_number, (jint)status);
}

void friend_status_cb(Tox *tox, uint32_t friend_number, TOX_USER_STATUS status, void *user_data)
{
    android_tox_callback_friend_status_cb(friend_number, status);
}

void android_tox_callback_friend_connection_status_cb(uint32_t friend_number, TOX_CONNECTION connection_status)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    switch(connection_status)
    {
        case TOX_CONNECTION_NONE:
            // dbg(2, "friend# %d Offline", (int)friend_number);
            (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                             android_tox_callback_friend_connection_status_cb_method, (jlong)(unsigned long long)friend_number,
                                             (jint)connection_status);
            break;

        case TOX_CONNECTION_TCP:
            // dbg(2, "friend# %d Online, using TCP", (int)friend_number);
            (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                             android_tox_callback_friend_connection_status_cb_method, (jlong)(unsigned long long)friend_number,
                                             (jint)connection_status);
            break;

        case TOX_CONNECTION_UDP:
            // dbg(2, "friend# %d Online, using UDP", (int)friend_number);
            (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                             android_tox_callback_friend_connection_status_cb_method, (jlong)(unsigned long long)friend_number,
                                             (jint)connection_status);
            break;
    }
}

void friend_connection_status_cb(Tox *tox, uint32_t friend_number, TOX_CONNECTION connection_status, void *user_data)
{
    android_tox_callback_friend_connection_status_cb(friend_number, connection_status);
}

void android_tox_callback_friend_typing_cb(uint32_t friend_number, bool is_typing)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_typing_cb_method, (jlong)(unsigned long long)friend_number, (jlong)is_typing);
}

void friend_typing_cb(Tox *tox, uint32_t friend_number, bool is_typing, void *user_data)
{
    android_tox_callback_friend_typing_cb(friend_number, is_typing);
}

void android_tox_callback_friend_read_receipt_cb(uint32_t friend_number, uint32_t message_id)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_read_receipt_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)message_id);
}

void friend_read_receipt_cb(Tox *tox, uint32_t friend_number, uint32_t message_id, void *user_data)
{
    android_tox_callback_friend_read_receipt_cb(friend_number, message_id);
}

void android_tox_callback_friend_request_cb(const uint8_t *public_key, const uint8_t *message, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    char tox_pk_hex[TOX_PUBLIC_KEY_SIZE*2 + 1];
    CLEAR(tox_pk_hex);
    toxpk_bin_to_hex(public_key, tox_pk_hex);
    tox_pk_hex[TOX_PUBLIC_KEY_SIZE * 2] = '\0'; // fix to correct size of public key
    // dbg(9, "pubkey string=%s", tox_pk_hex);
    jstring js1 = (*jnienv2)->NewStringUTF(jnienv2, tox_pk_hex);
    jstring js2 = c_safe_string_from_java((char *)message, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_request_cb_method, js1, js2, (jlong)(unsigned long long)length);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
    (*jnienv2)->DeleteLocalRef(jnienv2, js2);
}


void friend_request_cb(Tox *tox, const uint8_t *public_key, const uint8_t *message, size_t length, void *user_data)
{
    android_tox_callback_friend_request_cb(public_key, message, length);
}




void android_tox_callback_friend_read_receipt_message_v2_cb(uint32_t friend_number,
        uint32_t ts_sec, const uint8_t *msgid)
{
#ifdef TOX_MESSAGE_V2_ACTIVE

    if(msgid)
    {
        JNIEnv *jnienv2;
        jnienv2 = jni_getenv();
        jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)TOX_PUBLIC_KEY_SIZE);

        if(data2 == NULL)
        {
            // TODO: catch this OOM error!!
            // return; // out of memory error thrown
        }

        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)TOX_PUBLIC_KEY_SIZE, (const jbyte *)msgid);
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                         android_tox_callback_friend_read_receipt_message_v2_cb_method,
                                         (jlong)(unsigned long long)friend_number,
                                         (jlong)ts_sec,
                                         data2
                                        );
        (*jnienv2)->DeleteLocalRef(jnienv2, data2);
    }

#endif
}

void friend_read_receipt_message_v2_cb(Tox *tox, uint32_t friend_number,
                                       uint32_t ts_sec, const uint8_t *msgid)
{
    android_tox_callback_friend_read_receipt_message_v2_cb(friend_number, ts_sec, msgid);
}


void android_tox_callback_friend_message_v2_cb(uint32_t friend_number, const uint8_t *raw_message,
        size_t raw_message_len)
{
#ifdef TOX_MESSAGE_V2_ACTIVE
    uint8_t *message_text = calloc(1, raw_message_len);

    if(message_text)
    {
        JNIEnv *jnienv2;
        jnienv2 = jni_getenv();
        jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)raw_message_len);

        if(data2 == NULL)
        {
            // TODO: catch this OOM error!!
            // return; // out of memory error thrown
        }

        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)raw_message_len, (const jbyte *)raw_message);
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        uint32_t ts_sec = tox_messagev2_get_ts_sec(raw_message);
        uint16_t ts_ms = tox_messagev2_get_ts_ms(raw_message);
        uint32_t text_length = 0;
        tox_messagev2_get_message_text(raw_message,
                   (uint32_t)raw_message_len,
                   (bool)false, (uint32_t)0,
                   message_text, &text_length);

        if(text_length > 0)
        {
            jstring js1 = c_safe_string_from_java((char *)message_text, text_length);
            // TODO: give back also the raw message bytes!
            (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                             android_tox_callback_friend_message_v2_cb_method,
                                             (jlong)(unsigned long long)friend_number,
                                             js1,
                                             (jlong)(unsigned long long)text_length,
                                             (jlong)ts_sec,
                                             (jlong)ts_ms,
                                             data2,
                                             (jlong)(unsigned long long)raw_message_len
                                            );
            (*jnienv2)->DeleteLocalRef(jnienv2, js1);
        }

        (*jnienv2)->DeleteLocalRef(jnienv2, data2);
        free(message_text);
    }

#endif
}


void friend_message_v2_cb(Tox *tox, uint32_t friend_number, const uint8_t *raw_message, size_t raw_message_len)
{
    android_tox_callback_friend_message_v2_cb(friend_number, raw_message, raw_message_len);
}

void android_tox_callback_friend_sync_message_v2_cb(uint32_t friend_number, const uint8_t *raw_message,
        size_t raw_message_len)
{
    // dbg(9, "friend_sync_message_v2_cb:fn=%d", (int)friend_number);
#ifdef TOX_MESSAGE_V2_ACTIVE
    uint8_t *message_data = calloc(1, raw_message_len);

    if(message_data)
    {
        JNIEnv *jnienv2;
        jnienv2 = jni_getenv();
        jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)raw_message_len);
        jbyteArray data3 = (*jnienv2)->NewByteArray(jnienv2, (int)raw_message_len);

        if(data2 == NULL)
        {
            // TODO: catch this OOM error!!
            // return; // out of memory error thrown
        }

        if(data3 == NULL)
        {
            // TODO: catch this OOM error!!
            // return; // out of memory error thrown
        }

        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)raw_message_len, (const jbyte *)raw_message);
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
        uint32_t ts_sec = tox_messagev2_get_ts_sec(raw_message);
        uint16_t ts_ms = tox_messagev2_get_ts_ms(raw_message);
        uint32_t data_length = 0;
        tox_messagev2_get_sync_message_data(raw_message,
                   (uint32_t)raw_message_len, message_data, &data_length);
        (*jnienv2)->SetByteArrayRegion(jnienv2, data3, 0, (int)data_length, (const jbyte *)message_data);



        if(raw_message_len > 0)
        {
            // TODO: give back also the raw message bytes!
            (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                             android_tox_callback_friend_sync_message_v2_cb_method,
                                             (jlong)(unsigned long long)friend_number,
                                             (jlong)ts_sec,
                                             (jlong)ts_ms,
                                             data2,
                                             (jlong)(unsigned long long)raw_message_len,
                                             data3,
                                             (jlong)(unsigned long long)data_length
                                            );
        }

        (*jnienv2)->DeleteLocalRef(jnienv2, data2);
        (*jnienv2)->DeleteLocalRef(jnienv2, data3);
        free(message_data);
    }

#endif
}


void friend_sync_message_v2_cb(Tox *tox, uint32_t friend_number, const uint8_t *raw_message, size_t raw_message_len)
{
    android_tox_callback_friend_sync_message_v2_cb(friend_number, raw_message, raw_message_len);
}

/*
 * A friend has sent a new text for one of his older messages.
 *
 * HINT: if anything goes wrong here, then Java is not called. So there is no
 *       receipt, and the friend sends the correction again later.
 */
void friend_correct_message_v2_cb(Tox *tox, uint32_t friend_number, const uint8_t *raw_message, size_t raw_message_len)
{
#ifdef TOX_MESSAGE_V2_ACTIVE

    if((raw_message == NULL) || (raw_message_len < 1) || (raw_message_len > TOX_MAX_FILETRANSFER_SIZE_MSGV2))
    {
        return;
    }

    if((MainActivity == NULL) || (android_tox_callback_friend_correct_message_v2_cb_method == NULL))
    {
        return;
    }

    JNIEnv *jnienv2 = jni_getenv();

    if(jnienv2 == NULL)
    {
        return;
    }

    /* no calls into Java are allowed while an error of another callback is still active */
    if((*jnienv2)->ExceptionCheck(jnienv2))
    {
        return;
    }

    uint8_t message_text[TOX_MAX_FILETRANSFER_SIZE_MSGV2];
    uint32_t text_length = 0;

    if(!tox_messagev2_get_message_text(raw_message, (uint32_t)raw_message_len, true, TOX_MESSAGEV2_ALTER_TYPE_CORRECT,
                                       message_text, &text_length))
    {
        return;
    }

    jstring text_java = c_safe_string_from_java((const char *)message_text, text_length);

    if(text_java == NULL)
    {
        return;
    }

    jbyteArray raw_message_java = (*jnienv2)->NewByteArray(jnienv2, (jsize)raw_message_len);

    if(raw_message_java == NULL)
    {
        /* Java has not enough memory */
        (*jnienv2)->ExceptionClear(jnienv2);
        (*jnienv2)->DeleteLocalRef(jnienv2, text_java);
        return;
    }

    (*jnienv2)->SetByteArrayRegion(jnienv2, raw_message_java, 0, (jsize)raw_message_len, (const jbyte *)raw_message);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_correct_message_v2_cb_method,
                                     (jlong)friend_number,
                                     text_java,
                                     (jlong)text_length,
                                     (jlong)tox_messagev2_get_ts_sec(raw_message),
                                     (jlong)tox_messagev2_get_ts_ms(raw_message),
                                     raw_message_java,
                                     (jlong)raw_message_len);

    /* an error in the Java code must not stay active, other callbacks still have to run after this one */
    if((*jnienv2)->ExceptionCheck(jnienv2))
    {
        (*jnienv2)->ExceptionDescribe(jnienv2);
        (*jnienv2)->ExceptionClear(jnienv2);
    }

    (*jnienv2)->DeleteLocalRef(jnienv2, text_java);
    (*jnienv2)->DeleteLocalRef(jnienv2, raw_message_java);
#endif
}

/*
 * A friend has sent a reaction (an emoji) to a message. Java gets only the raw
 * bytes, and reads them with tox_messagev2_get_reaction().
 *
 * HINT: if anything goes wrong here, then Java is not called. So there is no
 *       receipt, and the friend sends the reaction again later.
 */
void friend_reaction_v2_cb(Tox *tox, uint32_t friend_number, const uint8_t *raw_message, size_t raw_message_len)
{
#ifdef TOX_MESSAGE_V2_ACTIVE

    if((raw_message == NULL) || (raw_message_len < 1) || (raw_message_len > TOX_MAX_FILETRANSFER_SIZE_MSGV2))
    {
        return;
    }

    if((MainActivity == NULL) || (android_tox_callback_friend_reaction_v2_cb_method == NULL))
    {
        return;
    }

    JNIEnv *jnienv2 = jni_getenv();

    if(jnienv2 == NULL)
    {
        return;
    }

    /* no calls into Java are allowed while an error of another callback is still active */
    if((*jnienv2)->ExceptionCheck(jnienv2))
    {
        return;
    }

    jbyteArray raw_message_java = (*jnienv2)->NewByteArray(jnienv2, (jsize)raw_message_len);

    if(raw_message_java == NULL)
    {
        /* Java has not enough memory */
        (*jnienv2)->ExceptionClear(jnienv2);
        return;
    }

    (*jnienv2)->SetByteArrayRegion(jnienv2, raw_message_java, 0, (jsize)raw_message_len, (const jbyte *)raw_message);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_reaction_v2_cb_method,
                                     (jlong)friend_number,
                                     raw_message_java,
                                     (jlong)raw_message_len);

    /* an error in the Java code must not stay active, other callbacks still have to run after this one */
    if((*jnienv2)->ExceptionCheck(jnienv2))
    {
        (*jnienv2)->ExceptionDescribe(jnienv2);
        (*jnienv2)->ExceptionClear(jnienv2);
    }

    (*jnienv2)->DeleteLocalRef(jnienv2, raw_message_java);
#endif
}

void android_tox_callback_friend_message_cb(uint32_t friend_number, TOX_MESSAGE_TYPE type, const uint8_t *message,
        size_t length)
{
    JNIEnv *jnienv2 = jni_getenv();

    // CRITICAL SECURITY FIX: Check jnienv2 before dereferencing.
    // jni_getenv() can return NULL if the thread is not attached to the JVM.
    // Without this check, any subsequent JNI call will cause a NULL pointer
    // dereference crash (SIGSEGV).
    if (jnienv2 == NULL) {
        return;
    }

    uint8_t *message_copy = (uint8_t *)message;
    size_t new_length = length;
    int need_free = 0;
    jbyteArray msgV3_hash_jbuffer = NULL;
    uint32_t msgV3_timestamp = 0;

    //dbg(9, "friend_message_cb:------------- len=%d len2=%d msg=%p", length,
    //        (TOX_MSGV3_MSGID_LENGTH + TOX_MSGV3_TIMESTAMP_LENGTH + TOX_MSGV3_GUARD),
    //        message);

    if ((message != NULL) && (length > (TOX_MSGV3_MSGID_LENGTH + TOX_MSGV3_TIMESTAMP_LENGTH + TOX_MSGV3_GUARD)))
    {
        int pos = length - (TOX_MSGV3_MSGID_LENGTH + TOX_MSGV3_TIMESTAMP_LENGTH + TOX_MSGV3_GUARD);

        // check for guard
        uint8_t g1 = *(message + pos);
        uint8_t g2 = *(message + pos + 1);

        // dbg(9, "friend_message_cb:------------- g1=%d g2=%d", g1, g2);

        // check for the msgv3 guard
        if ((g1 == 0) && (g2 == 0))
        {
            // uint8_t m1 = *(message + 0);
            // uint8_t m2 = *(message + 1);
            // uint8_t m3 = *(message + 2);
            // uint8_t m4 = *(message + 3);
            // uint8_t m5 = *(message + 4);
            // dbg(9, "friend_message_cb:g %d %d : %d %d %d %d %d full len=%d", g1, g2, m1, m2, m3, m4, m5, length);

            message_copy = calloc(1, length);
            if (!message_copy)
            {
                dbg(9, "friend_message_cb:could not allocate buffer: incoming message discarded");
                return;
            }

            msgV3_hash_jbuffer = (*jnienv2)->NewByteArray(jnienv2, (int)TOX_MSGV3_MSGID_LENGTH);
            // dbg(9, "friend_message_cb:msgV3_hash_jbuffer:%p", msgV3_hash_jbuffer);
            if(msgV3_hash_jbuffer != NULL)
            {
                uint8_t *msgV3_hash_buffer_bin = (uint8_t *)(message + pos + 2);
                (*jnienv2)->SetByteArrayRegion(jnienv2, msgV3_hash_jbuffer, 0, (int)TOX_MSGV3_MSGID_LENGTH, (const jbyte *)msgV3_hash_buffer_bin);
                // dbg(9, "friend_message_cb:msgV3_hash_buffer_bin:%p", msgV3_hash_buffer_bin);
            }

            const uint8_t *p = (uint8_t *)(message + pos + 2);
            p = p + 32;
            p += xnet_unpack_u32(p, &msgV3_timestamp);

            new_length = pos;
            memcpy(message_copy, message, new_length);
            // NULL out the extra data
            memset(message_copy + pos, 0, (length - new_length));
            // indicate that we need to free the allocated buffer later
            need_free = 1;
        }
    }

    jstring js1 = c_safe_string_from_java((char *)message_copy, new_length);

    // Guard against NULL global references before calling Java
    if (MainActivity != NULL && android_tox_callback_friend_message_cb_method != NULL) {
          (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_friend_message_cb_method,
                                     (jlong)(unsigned long long)friend_number,
                                     (jint) type,
                                     js1,
                                     (jlong)(unsigned long long)new_length,
                                     msgV3_hash_jbuffer,
                                     (jlong)msgV3_timestamp);
    }

    if (js1 != NULL) {
        (*jnienv2)->DeleteLocalRef(jnienv2, js1);
    }

    if(msgV3_hash_jbuffer != NULL)
    {
        (*jnienv2)->DeleteLocalRef(jnienv2, msgV3_hash_jbuffer);
    }

    if (need_free == 1 && message_copy != NULL)
    {
        free(message_copy);
    }
}

void friend_message_cb(Tox *tox, uint32_t friend_number, TOX_MESSAGE_TYPE type, const uint8_t *message, size_t length,
                       void *user_data)
{
    android_tox_callback_friend_message_cb(friend_number, type, message, length);
}

void android_tox_callback_file_recv_control_cb(uint32_t friend_number, uint32_t file_number, TOX_FILE_CONTROL control)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_file_recv_control_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)file_number, (jint)control);
}

void file_recv_control_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, TOX_FILE_CONTROL control,
                          void *user_data)
{
    android_tox_callback_file_recv_control_cb(friend_number, file_number, control);
}

void android_tox_callback_file_chunk_request_cb(uint32_t friend_number, uint32_t file_number, uint64_t position,
        size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_file_chunk_request_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)file_number, (jlong)(unsigned long long)position, (jlong)(unsigned long long)length);
}

void file_chunk_request_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint64_t position, size_t length,
                           void *user_data)
{
    android_tox_callback_file_chunk_request_cb(friend_number, file_number, position, length);
}

void android_tox_callback_file_recv_cb(uint32_t friend_number, uint32_t file_number, uint32_t kind, uint64_t file_size,
                                       const uint8_t *filename, size_t filename_length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    char filename_unknown[] = "unknown.png";
    size_t len = filename_length;
    char *mystr = NULL;
    // dbg(9, "file_recv_cb:001:file_number=%d", (int)file_number);
    // dbg(9, "file_recv_cb:filename=%p filename_length=%d", filename, (int)filename_length);
    // dbg(9, "file_recv_cb:002");

    if((! filename)||(filename_length == 0))
    {
        // dbg(9, "file_recv_cb:003");
        // dbg(9, "file_recv_cb:004");
        len = strlen(filename_unknown);
        mystr = filename_unknown;
        // dbg(9, "file_recv_cb:005");
    }
    else
    {
        // dbg(9, "file_recv_cb:006");
        mystr = (char *)filename;
        // dbg(9, "file_recv_cb:007");
    }

    jstring js1 = c_safe_string_from_java(mystr, len);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_file_recv_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)file_number, (jint)kind, (jlong)(unsigned long long)file_size,
                                     js1, (jlong)(unsigned long long)len);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
    // dbg(9, "file_recv_cb:009");
}

/**
 * Safely converts a C string (which may contain invalid UTF-8 or binary data)
 * into a Java String using a dedicated Java-side sanitization method.
 *
 * WHY THIS IS USED:
 * Standard JNI functions like NewStringUTF() will crash the JVM (SIGABRT) if
 * the input C string contains invalid UTF-8 sequences. Tox core data (names,
 * status messages, etc.) is not guaranteed to be valid UTF-8. By passing the
 * raw bytes as a jbyteArray to a Java method (safe_string_method), we delegate
 * the UTF-8 sanitization and fallback handling to Java, which is much more
 * robust and prevents JVM crashes.
 *
 * SECURITY & ROBUSTNESS GUARANTEES:
 * 1. NULL pointer checks for instr, jnienv, class, and method.
 * 2. Length overflow protection: rejects lengths that exceed INT_MAX to prevent
 *    integer truncation when casting to (int) for JNI calls.
 * 3. Graceful degradation: returns NULL on any JNI failure (OOM, missing class)
 *    instead of crashing the native process.
 * 4. Proper cleanup: ensures the temporary jbyteArray is deleted even if the
 *    Java method call fails or throws an exception.
 *
 * @param instr Pointer to the raw C string/byte array. Can be NULL if len == 0.
 * @param len   Length of the string in bytes.
 * @return      A valid jstring on success, or NULL on any failure.
 */
jstring c_safe_string_from_java(const char *instr, size_t len)
{
    // 1. Handle zero-length strings explicitly to avoid NULL pointer issues in JNI
    if (len == 0) {
        JNIEnv *jnienv2 = jni_getenv();
        if (jnienv2 == NULL) return NULL;
        return (jstring)(*jnienv2)->NewStringUTF(jnienv2, "");
    }

    // 2. Reject NULL input for non-zero length to prevent segfaults
    if (instr == NULL) {
        return NULL;
    }

    // 3. Prevent integer overflow when casting size_t to jint (int)
    if (len > (size_t)INT_MAX) {
        return NULL;
    }

    JNIEnv *jnienv2 = jni_getenv();
    if (jnienv2 == NULL) {
        return NULL;
    }

    if (TrifaToxService_class == NULL || safe_string_method == NULL) {
        return NULL;
    }

    // 5. Allocate byte array. May return NULL on OutOfMemoryError.
    jbyteArray data = (*jnienv2)->NewByteArray(jnienv2, (jsize)len);
    if (data == NULL) {
        (*jnienv2)->ExceptionClear(jnienv2);
        return NULL;
    }

    // 6. Copy data. Safe because len <= INT_MAX and instr != NULL
    (*jnienv2)->SetByteArrayRegion(jnienv2, data, 0, (jsize)len, (const jbyte *)instr);

    // 7. Call Java sanitization method
    jstring js1 = (jstring)(*jnienv2)->CallStaticObjectMethod(jnienv2, TrifaToxService_class, safe_string_method, data);

    // Check for Java exceptions (e.g., if the Java method threw something)
    if ((*jnienv2)->ExceptionCheck(jnienv2)) {
        (*jnienv2)->ExceptionClear(jnienv2);
        (*jnienv2)->DeleteLocalRef(jnienv2, data);
        return NULL;
    }

    // 8. Clean up local reference
    (*jnienv2)->DeleteLocalRef(jnienv2, data);

    return js1;
}

void file_recv_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint32_t kind, uint64_t file_size,
                  const uint8_t *filename, size_t filename_length, void *user_data)
{
    android_tox_callback_file_recv_cb(friend_number, file_number, kind, file_size, filename, filename_length);
}








// ------------ Conference [2] ------------
// ------------ Conference [2] ------------
// ------------ Conference [2] ------------

#if TOX_VERSION_IS_API_COMPATIBLE(0, 2, 0)

void android_tox_callback_conference_peer_list_changed_cb(uint32_t conference_number)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_conference_peer_list_changed_cb_method,
                                     (jlong)(unsigned long long)conference_number);
}

void conference_peer_list_changed_cb(Tox *tox, uint32_t conference_number, void *user_data)
{
    if (!tox_global)
    {
        return;
    }

    if (global_group_audio_acitve_num == (long)conference_number)
    {
        TOX_ERR_CONFERENCE_GET_TYPE error;
        TOX_CONFERENCE_TYPE conf_type = tox_conference_get_type(tox_global, conference_number, &error);

        if ((error == TOX_ERR_CONFERENCE_GET_TYPE_OK) && (conf_type == TOX_CONFERENCE_TYPE_AV))
        {
            pthread_mutex_lock(&group_audio___mutex);
            // dbg(9, "conference_peer_list_changed_cb:START");

            global_group_audio_acitve_num = -1;
            global_group_audio_peerbuffers = 0;
            group_audio_free_peer_buffer();
            // -------------------
            global_group_audio_last_process_incoming = 0;
            group_audio_alloc_peer_buffer(conference_number);
            global_group_audio_acitve_num = conference_number;

            // dbg(9, "conference_peer_list_changed_cb:END");
            pthread_mutex_unlock(&group_audio___mutex);
        }
    }

    android_tox_callback_conference_peer_list_changed_cb(conference_number);
}

#else

void android_tox_callback_conference_namelist_change_cb(uint32_t conference_number, uint32_t peer_number,
        TOX_CONFERENCE_STATE_CHANGE change)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_conference_namelist_change_cb_method, (jlong)(unsigned long long)conference_number,
                                     (jlong)(unsigned long long)peer_number,
                                     (jint)change);
}

void conference_namelist_change_cb(Tox *tox, uint32_t conference_number, uint32_t peer_number,
                                   TOX_CONFERENCE_STATE_CHANGE change, void *user_data)
{
    android_tox_callback_conference_namelist_change_cb(conference_number, peer_number, change);
}

#endif

void android_tox_callback_conference_title_cb(uint32_t conference_number, uint32_t peer_number, const uint8_t *title,
        size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jstring js1 = c_safe_string_from_java((char *)title, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_conference_title_cb_method, (jlong)(unsigned long long)conference_number,
                                     (jlong)(unsigned long long)peer_number,
                                     js1, (jlong)(unsigned long long)length);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}

void conference_title_cb(Tox *tox, uint32_t conference_number, uint32_t peer_number, const uint8_t *title,
                         size_t length, void *user_data)
{
    android_tox_callback_conference_title_cb(conference_number, peer_number, title, length);
}

void android_tox_callback_conference_peer_name_cb(uint32_t conference_number, uint32_t peer_number,
        const uint8_t *name, size_t length)
{
    // TODO: write me
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jstring js1 = c_safe_string_from_java((char *)name, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_conference_peer_name_cb_method,
                                     (jlong)(unsigned long long)conference_number,
                                     (jlong)(unsigned long long)peer_number,
                                     js1, (jlong)(unsigned long long)length);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}


/** -----XX-----SPLIT-01-----XX----- */

void conference_peer_name_cb(Tox *tox, uint32_t conference_number, uint32_t peer_number,
                             const uint8_t *name, size_t length, void *user_data)
{
    android_tox_callback_conference_peer_name_cb(conference_number, peer_number,
            name, length);
}

void android_tox_callback_conference_message_cb(uint32_t conference_number, uint32_t peer_number, TOX_MESSAGE_TYPE type,
        const uint8_t *message, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jstring js1 = c_safe_string_from_java((char *)message, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_conference_message_cb_method, (jlong)(unsigned long long)conference_number,
                                     (jlong)(unsigned long long)peer_number,
                                     (jint) type, js1, (jlong)(unsigned long long)length);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}

void conference_message_cb(Tox *tox, uint32_t conference_number, uint32_t peer_number, TOX_MESSAGE_TYPE type,
                           const uint8_t *message, size_t length, void *user_data)
{
    android_tox_callback_conference_message_cb(conference_number, peer_number, type, message, length);
}

void android_tox_callback_conference_invite_cb(uint32_t friend_number, TOX_CONFERENCE_TYPE type, const uint8_t *cookie,
        size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)length);
    // dbg(9, "android_tox_callback_conference_invite_cb:cookie length=%d", (int)length);
    // dbg(9, "android_tox_callback_conference_invite_cb:byte 0=%d", (int)cookie[0]);
    // dbg(9, "android_tox_callback_conference_invite_cb:byte end=%d", (int)cookie[length - 1]);

    if(data2 == NULL)
    {
        // return NULL; // out of memory error thrown
    }

    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)length, (const jbyte *)cookie);
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_conference_invite_cb_method, (jlong)(unsigned long long)friend_number, (jint)type,
                                     data2, (jlong)(unsigned long long)length);
    // delete jobject --------
    (*jnienv2)->DeleteLocalRef(jnienv2, data2);
}

void conference_invite_cb(Tox *tox, uint32_t friend_number, TOX_CONFERENCE_TYPE type, const uint8_t *cookie,
                          size_t length, void *user_data)
{
    android_tox_callback_conference_invite_cb(friend_number, type, cookie, length);
}


void android_tox_callback_conference_connected_cb(uint32_t conference_number)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_conference_connected_cb_method,
                                     (jlong)(unsigned long long)conference_number);
}

void conference_connected_cb(Tox *tox, uint32_t conference_number, void *user_data)
{
    android_tox_callback_conference_connected_cb(conference_number);
}


// ------------ Conference [2] ------------
// ------------ Conference [2] ------------
// ------------ Conference [2] ------------






void android_tox_callback_file_recv_chunk_cb(uint32_t friend_number, uint32_t file_number, uint64_t position,
        const uint8_t *data, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)length);

    if(data2 == NULL)
    {
        // return NULL; // out of memory error thrown
    }

    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)length, (const jbyte *)data);
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_file_recv_chunk_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)file_number,
                                     (jlong)(unsigned long long)position, data2, (jlong)(unsigned long long)length);
    // delete jobject --------
    (*jnienv2)->DeleteLocalRef(jnienv2, data2);
}

void file_recv_chunk_cb(Tox *tox, uint32_t friend_number, uint32_t file_number, uint64_t position, const uint8_t *data,
                        size_t length, void *user_data)
{
    android_tox_callback_file_recv_chunk_cb(friend_number, file_number, position, data, length);
}

void android_tox_log_cb(TOX_LOG_LEVEL level, const char *file, uint32_t line, const char *func, const char *message)
{
    if(message == NULL)
    {
        return;
    }

    if(file == NULL)
    {
        return;
    }

    if(func == NULL)
    {
        return;
    }

    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    // jstring js1 = (*jnienv2)->NewStringUTF(jnienv2, file);
    jstring js1 = c_safe_string_from_java((const char *)file, strlen(file));
    // jstring js2 = (*jnienv2)->NewStringUTF(jnienv2, func);
    jstring js2 = c_safe_string_from_java((const char *)func, strlen(func));
    // jstring js3 = (*jnienv2)->NewStringUTF(jnienv2, message);
    jstring js3 = c_safe_string_from_java((const char *)message, strlen(message));

    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity, android_tox_log_cb_method, (int)level, js1,
                                     (jlong)(unsigned long long)line, js2, js3);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
    (*jnienv2)->DeleteLocalRef(jnienv2, js2);
    (*jnienv2)->DeleteLocalRef(jnienv2, js3);
}

void tox_log_cb__custom(Tox *tox, TOX_LOG_LEVEL level, const char *file, uint32_t line, const char *func,
                        const char *message, void *user_data)
{
    android_tox_log_cb(level, file, line, func, message);
}


// ------------- AV ------------
// ------------- AV ------------
void android_toxav_callback_call_state_cb(uint32_t friend_number, uint32_t state)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_call_state_cb_method, (jlong)(unsigned long long)friend_number, (jint)state);
    jni_clear_pending_exception(jnienv2);

}
void toxav_call_state_cb_(ToxAV *av, uint32_t friend_number, uint32_t state, void *user_data)
{
    android_toxav_callback_call_state_cb(friend_number, state);
}

void android_toxav_callback_bit_rate_status_cb(uint32_t friend_number, uint32_t audio_bit_rate, uint32_t video_bit_rate)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_bit_rate_status_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)audio_bit_rate, (jlong)(unsigned long long)video_bit_rate);
    jni_clear_pending_exception(jnienv2);

}

void toxav_bit_rate_status_cb_(ToxAV *av, uint32_t friend_number, uint32_t audio_bit_rate, uint32_t video_bit_rate,
                               void *user_data)
{
    android_toxav_callback_bit_rate_status_cb(friend_number, audio_bit_rate, video_bit_rate);
}

#ifdef TOX_HAVE_TOXAV_CALLBACKS_002
void android_toxav_callback_call_comm_cb(uint32_t friend_number, TOXAV_CALL_COMM_INFO comm_value,
        int64_t comm_number)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_call_comm_cb_method, (jlong)friend_number,
                                     (jlong)comm_value, (jlong)comm_number);
    jni_clear_pending_exception(jnienv2);

}

void toxav_call_comm_cb_(ToxAV *av, uint32_t friend_number, TOXAV_CALL_COMM_INFO comm_value,
                         int64_t comm_number, void *user_data)
{
    android_toxav_callback_call_comm_cb(friend_number, comm_value, comm_number);
}
#endif

void android_toxav_callback_audio_receive_frame_cb(uint32_t friend_number, size_t sample_count, uint8_t channels,
        uint32_t sampling_rate)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_audio_receive_frame_cb_method,
                                     (jlong)(unsigned long long)friend_number,
                                     (jlong)sample_count, (jint)channels,
                                     (jlong)sampling_rate
                                    );
    jni_clear_pending_exception(jnienv2);

}

void android_toxav_callback_audio_receive_frame_pts_cb(uint32_t friend_number, size_t sample_count, uint8_t channels,
        uint32_t sampling_rate, uint64_t pts)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_audio_receive_frame_pts_cb_method,
                                     (jlong)(unsigned long long)friend_number,
                                     (jlong)sample_count, (jint)channels,
                                     (jlong)sampling_rate,
                                     (jlong)(unsigned long long)pts
                                    );
    jni_clear_pending_exception(jnienv2);

}

/**
 * The function type for the audio_receive_frame callback. The callback can be
 * called multiple times per single iteration depending on the amount of queued
 * frames in the buffer. The received format is the same as in send function.
 *
 * @param friend_number The friend number of the friend who sent an audio frame.
 * @param pcm An array of audio samples (sample_count * channels elements).
 * @param sample_count The number of audio samples per channel in the PCM array.
 * @param channels Number of audio channels.
 * @param sampling_rate Sampling rate used in this frame.
 *
 */
void toxav_audio_receive_frame_cb_(ToxAV *av, uint32_t friend_number, const int16_t *pcm, size_t sample_count,
                                   uint8_t channels, uint32_t sampling_rate, void *user_data)
{
    pthread_mutex_lock(&group_audio___mutex);
    if (!global_group_audio_peerbuffers_buffer)
    {
        videocall_audio_alloc_peer_buffer();
    }

    /* Which call does this audio belong to? Java told us with set_call_slot(). */
    const int slot = slot_for_friend(friend_number);

    audio_in_slot[slot].friend_number = (int32_t)friend_number;
    audio_in_slot[slot].sample_rate = (sampling_rate > 0) ? sampling_rate : 48000;
    audio_in_slot[slot].channels = (channels > 0) ? channels : 1;

    if (slot == 0)
    {
        /* old single call globals, kept in sync for slot 0 */
        global_videocall_audio_acitve_num = friend_number;
        global_videocall_audio_sample_rate = (sampling_rate > 0) ? (int)sampling_rate : 48000;
        global_videocall_audio_channels = (channels > 0) ? (int)channels : 1;
    }

    pthread_mutex_unlock(&group_audio___mutex);

    pthread_mutex_lock(&group_audio___mutex);

    // dbg(9, "toxav_audio_receive_frame_cb_:sample_count=%d sampling_rate=%d channels=%d",
    //    sample_count,
    //    sampling_rate,
    //    channels);

    audio_in_slot[slot].last_pts = 0;

    if (slot == 0)
    {
        global_call_audio_last_pts = 0;
    }

    videocall_audio_add_buffer_slot(pcm, (sample_count * channels), slot);
    pthread_mutex_unlock(&group_audio___mutex);
#ifdef JAVA_LINUX
    if (sampling_rate > 0)
    {
        int want_ms = (int)((sample_count * 1000) / sampling_rate);
        if ((want_ms > 1) && (want_ms <= 120))
        {
            // dbg(9, "toxav_audio_receive_frame_cb_:want_ms=%d", want_ms);
            process_incoming_videocall_audio_on_iterate(1, want_ms, channels, sampling_rate, 0);
        }
    }
#endif
}

void toxav_audio_receive_frame_pts_cb_(ToxAV *av, uint32_t friend_number, const int16_t *pcm, size_t sample_count,
                                   uint8_t channels, uint32_t sampling_rate, void *user_data, uint64_t pts)
{
    pthread_mutex_lock(&group_audio___mutex);
    if (!global_group_audio_peerbuffers_buffer)
    {
        videocall_audio_alloc_peer_buffer();
    }

    /* Which call does this audio belong to? Java told us with set_call_slot(). */
    const int slot = slot_for_friend(friend_number);

    audio_in_slot[slot].friend_number = (int32_t)friend_number;
    audio_in_slot[slot].sample_rate = (sampling_rate > 0) ? sampling_rate : 48000;
    audio_in_slot[slot].channels = (channels > 0) ? channels : 1;

    if (slot == 0)
    {
        /* old single call globals, kept in sync for slot 0 */
        global_videocall_audio_acitve_num = friend_number;
        global_videocall_audio_sample_rate = (sampling_rate > 0) ? (int)sampling_rate : 48000;
        global_videocall_audio_channels = (channels > 0) ? (int)channels : 1;
    }

    pthread_mutex_unlock(&group_audio___mutex);

    pthread_mutex_lock(&group_audio___mutex);
    
    // dbg(9, "toxav_audio_receive_frame_cb_:sample_count=%d sampling_rate=%d channels=%d",
    //    sample_count,
    //    sampling_rate,
    //    channels);

    audio_in_slot[slot].last_pts = pts;

    if (slot == 0)
    {
        global_call_audio_last_pts = pts;
    }

    videocall_audio_add_buffer_slot(pcm, (sample_count * channels), slot);
    pthread_mutex_unlock(&group_audio___mutex);
#ifdef JAVA_LINUX
    if (sampling_rate > 0)
    {
        int want_ms = (int)((sample_count * 1000) / sampling_rate);
        if ((want_ms > 1) && (want_ms <= 120))
        {
            // dbg(9, "toxav_audio_receive_frame_cb_:want_ms=%d", want_ms);
            process_incoming_videocall_audio_on_iterate(1, want_ms, channels, sampling_rate, 0);
        }
    }
#endif
}

void android_toxav_callback_video_receive_frame_cb(uint32_t friend_number, uint16_t width, uint16_t height,
        int32_t ystride, int32_t ustride, int32_t vstride)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_video_receive_frame_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)width, (jlong)(unsigned long long)height,
                                     (jlong)(unsigned long long)ystride,
                                     (jlong)(unsigned long long)ustride, (jlong)(unsigned long long)vstride
                                    );
    jni_clear_pending_exception(jnienv2);

}

void android_toxav_callback_video_receive_frame_pts_cb(uint32_t friend_number, uint16_t width, uint16_t height,
        int32_t ystride, int32_t ustride, int32_t vstride, uint64_t pts)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_video_receive_frame_pts_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)width, (jlong)(unsigned long long)height,
                                     (jlong)(unsigned long long)ystride,
                                     (jlong)(unsigned long long)ustride, (jlong)(unsigned long long)vstride,
                                     (jlong)(unsigned long long)pts
                                    );
    jni_clear_pending_exception(jnienv2);

}

void android_toxav_callback_video_receive_frame_h264_cb(uint32_t friend_number, uint32_t buf_size)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_video_receive_frame_h264_cb_method, (jlong)(unsigned long long)friend_number,
                                     (jlong)(unsigned long long)buf_size
                                    );
    jni_clear_pending_exception(jnienv2);

}


/*
 * Java: "friend_number now uses call slot 'slot'".
 * slot == -1 removes the friend from the table (call ended).
 */
/*
 * Java: playback volume of one call, 0..100 percent. Applied before the
 * two calls are mixed, so muting one call does not touch the other one.
 */
JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1call_1audio_1play_1gain(JNIEnv *env, jobject thiz,
        jint slot, jint percent)
{
    TRACE_LOGGER();

    if ((slot < 0) || (slot >= JNI_MAX_CALLS))
    {
        return;
    }

    if ((percent < 0) || (percent > 100))
    {
        return;
    }

    /* The audio mixer reads the gain while it owns the call audio mutex,
     * so we must own it too while we write the new value. */
    if (av_audio_mutex_lock() == 0)
    {
        dbg(0, "set_call_audio_play_gain:ERROR could not lock the audio mutex, gain not changed");
        return;
    }

    audio_in_slot[slot].play_gain_percent = (int)percent;

    av_audio_mutex_unlock();
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1call_1slot(JNIEnv *env, jobject thiz, jlong friend_number,
        jint slot)
{
    TRACE_LOGGER();

    /* Tox friend numbers are uint32, -1 is our "no call" marker. */
    if ((friend_number < 0) || (friend_number > 0xffffffffLL))
    {
        return;
    }

    if ((slot >= 0) && (slot < JNI_MAX_CALLS))
    {
        int i;

        pthread_mutex_lock(&group_audio___mutex);

        /* One friend must never own two slots, that would mix his audio
         * with itself and route his video to the wrong tile. */
        for (i = 0; i < JNI_MAX_CALLS; i++)
        {
            if ((i != slot) && (call_slot_friend[i] == (int32_t)friend_number))
            {
                call_slot_friend[i] = -1;
                videocall_audio_clear_peer_buffer_slot(i);
            }
        }

        if (call_slot_friend[slot] != (int32_t)friend_number)
        {
            /* a new call in this slot starts with an empty pipe */
            videocall_audio_clear_peer_buffer_slot(slot);
            audio_in_slot[slot].last_pts = 0;
        }

        call_slot_friend[slot] = (int32_t)friend_number;
        audio_in_slot[slot].friend_number = (int32_t)friend_number;

        pthread_mutex_unlock(&group_audio___mutex);

        dbg(9, "set_call_slot:slot=%d friend=%d", (int)slot, (int)friend_number);
        return;
    }

    if (slot == -1)
    {
        int i;

        pthread_mutex_lock(&group_audio___mutex);

        for (i = 0; i < JNI_MAX_CALLS; i++)
        {
            if (call_slot_friend[i] == (int32_t)friend_number)
            {
                call_slot_friend[i] = -1;

                /* forget the audio of the call that just ended, so it
                 * cannot be mixed into the call that is still running */
                audio_in_slot[i].friend_number = -1;
                audio_in_slot[i].last_pts = 0;
                audio_in_slot[i].play_gain_percent = 100;
                videocall_audio_clear_peer_buffer_slot(i);

                if (i == 0)
                {
                    global_videocall_audio_acitve_num = -1;
                }

                dbg(9, "set_call_slot:cleared slot=%d friend=%d", i, (int)friend_number);
            }
        }

        pthread_mutex_unlock(&group_audio___mutex);
    }
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1av_1call_1status(JNIEnv *env, jobject thiz, jint status)
{
    TRACE_LOGGER();
    global_av_call_active = (uint8_t)status;
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1audio_1play_1volume_1percent(JNIEnv *env, jclass clazz,
        jint volume_percent)
{
    TRACE_LOGGER();
    if((volume_percent >= 0) && (volume_percent <= 100))
    {
        audio_play_volume_percent_c = volume_percent;
    }

    //volume in dB 0db = unity gain, no attenuation, full amplitude signal
    //           -20db = 10x attenuation, significantly more quiet
    // ** // float volumeLevelDb = -((float)((100 - volume_percent) / 5)) + 0.0001f;
    // ** // const float VOLUME_REFERENCE = 1.0f;
    // ** // volumeMultiplier = (VOLUME_REFERENCE * pow(10, (volumeLevelDb / 20.f)));
    float volumeLevelDb = ((float)volume_percent / 100.0f) - 1.0f;
    volumeMultiplier = powf(20, volumeLevelDb);
    // ** // volumeMultiplier = ((float)audio_play_volume_percent_c / 100.0f);
    // dbg(9, "set_audio_play_volume_percent:vol=%d mul=%f", volume_percent, volumeMultiplier);
}

void change_audio_volume_pcm_null(int16_t *buf, size_t buf_size_bytes)
{
    memset(buf, 0, buf_size_bytes);
}

void change_audio_volume_pcm(int16_t *buf, size_t num_samples)
{
    for(size_t i = 0; i < num_samples; i++)
    {
        buf[i] = buf[i] * volumeMultiplier;
    }
}


// ----- get video buffer from Java -----
// ----- get video buffer from Java -----
// ----- get video buffer from Java -----
/*
 * Java hands us the direct ByteBuffer for the incoming video of one call
 * slot. Setting slot 0 also updates the old video_buffer_1 globals, so
 * every existing reader keeps working.
 */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1video_1buffer_1slot(JNIEnv *env, jobject thiz,
        jobject buffer, jint frame_width_px, jint frame_height_px, jint slot)
{
    TRACE_LOGGER();

    if ((slot < 0) || (slot >= JNI_MAX_CALLS))
    {
        return 0;
    }

    JNIEnv *jnienv2 = jni_getenv();

    if (jnienv2 == NULL)
    {
        return 0;
    }

    uint8_t *buf = NULL;
    jlong capacity = 0;
    jobject new_ref = NULL;

    if (buffer != NULL)
    {
        buf = (uint8_t *)(*jnienv2)->GetDirectBufferAddress(jnienv2, buffer);
        capacity = (*jnienv2)->GetDirectBufferCapacity(jnienv2, buffer);

        if ((buf == NULL) || (capacity <= 0))
        {
            /* not a direct buffer, or an empty one: treat it as "no buffer"
             * instead of storing a pointer we must not write into */
            dbg(0, "set_JNI_video_buffer_slot:slot=%d not a usable direct buffer", (int)slot);
            buf = NULL;
            capacity = 0;
        }
        else
        {
            /* keep the buffer alive until we replace it ourselves */
            new_ref = (*jnienv2)->NewGlobalRef(jnienv2, buffer);

            if (new_ref == NULL)
            {
                dbg(0, "set_JNI_video_buffer_slot:slot=%d NewGlobalRef failed", (int)slot);
                return 0;
            }
        }
    }

    jobject old_ref = NULL;

    pthread_mutex_lock(&video_slot_mutex);

    old_ref = video_in_slot_ref[slot];
    video_in_slot_ref[slot] = new_ref;

    video_in_slot[slot].buf = buf;
    video_in_slot[slot].size = (long)capacity;
    video_in_slot[slot].width = (int)frame_width_px;
    video_in_slot[slot].height = (int)frame_height_px;

    if (slot == 0)
    {
        video_buffer_1 = buf;
        video_buffer_1_size = (long)capacity;
        video_buffer_1_width = (int)frame_width_px;
        video_buffer_1_height = (int)frame_height_px;
        video_buffer_1_y_size = (int)((long)frame_width_px * frame_height_px);
        video_buffer_1_u_size = (int)(video_buffer_1_y_size / 4);
        video_buffer_1_v_size = (int)(video_buffer_1_y_size / 4);

        if (buf != NULL)
        {
            video_buffer_1_u = (uint8_t *)(video_buffer_1 + video_buffer_1_y_size);
            video_buffer_1_v = (uint8_t *)(video_buffer_1 + video_buffer_1_y_size + video_buffer_1_u_size);
        }
        else
        {
            video_buffer_1_u = NULL;
            video_buffer_1_v = NULL;
        }
    }

    pthread_mutex_unlock(&video_slot_mutex);

    /* only now the old buffer can go away, no copy can be using it */
    if (old_ref != NULL)
    {
        (*jnienv2)->DeleteGlobalRef(jnienv2, old_ref);
    }

    dbg(9, "set_JNI_video_buffer_slot:slot=%d buf=%p size=%d w=%d h=%d",
        (int)slot, buf, (int)capacity, (int)frame_width_px, (int)frame_height_px);

    return (jlong)capacity;
}

/* Old single call entry point, kept so nothing breaks: it is slot 0. */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1video_1buffer(JNIEnv *env, jobject thiz, jobject buffer,
        jint frame_width_px, jint frame_height_px)
{
    TRACE_LOGGER();
    return Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1video_1buffer_1slot(env, thiz, buffer,
            frame_width_px, frame_height_px, 0);
}

// ----- get video buffer 2 from Java -----
// ----- get video buffer 2 from Java -----
// ----- get video buffer 2 from Java -----
JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1video_1buffer2(JNIEnv *env, jobject thiz, jobject buffer2,
        jint frame_width_px, jint frame_height_px)
{
    TRACE_LOGGER();
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if((jnienv2 == NULL) || (buffer2 == NULL))
    {
        video_buffer_2 = NULL;
        video_buffer_2_size = 0;
        return;
    }

    video_buffer_2 = (uint8_t *)(*jnienv2)->GetDirectBufferAddress(jnienv2, buffer2);
    dbg(9, "video_buffer_2=(call.a)%p buffer2=%p", video_buffer_2, buffer2);
    jlong capacity = (*jnienv2)->GetDirectBufferCapacity(jnienv2, buffer2);
    dbg(9, "video_buffer_2=(call.b)capacity");
    video_buffer_2_size = (long)capacity;
    dbg(9, "video_buffer_2=(call.b)capacity=%d", (int)video_buffer_2_size);
}
// ----- get video buffer 2 from Java -----
// ----- get video buffer 2 from Java -----
// ----- get video buffer 2 from Java -----



// ----- get audio buffer from Java -----
// ----- get audio buffer from Java -----
// ----- get audio buffer from Java -----
JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1audio_1buffer(JNIEnv *env, jobject thiz, jobject audio_buffer)
{
    TRACE_LOGGER();
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if((jnienv2 == NULL) || (audio_buffer == NULL))
    {
        audio_buffer_pcm_1 = NULL;
        audio_buffer_pcm_1_size = 0;
        return;
    }

    audio_buffer_pcm_1 = (uint8_t *)(*jnienv2)->GetDirectBufferAddress(jnienv2, audio_buffer);
    dbg(9, "audio_buffer_1=(call)%p audio_buffer=%p", audio_buffer_pcm_1, audio_buffer);
    jlong capacity = (*jnienv2)->GetDirectBufferCapacity(jnienv2, audio_buffer);
    audio_buffer_pcm_1_size = (long)capacity;
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1audio_1buffer2(JNIEnv *env, jobject thiz,
        jobject audio_buffer2)
{
    TRACE_LOGGER();

    /* Step 1: find out what the new playback buffer is. This only asks
     * Java, it does not change anything yet, so no mutex is needed. */
    uint8_t *new_buffer = NULL;
    long new_size = 0;

    if (audio_buffer2 != NULL)
    {
        JNIEnv *jnienv2 = jni_getenv();

        if (jnienv2 != NULL)
        {
            void *address = (*jnienv2)->GetDirectBufferAddress(jnienv2, audio_buffer2);
            const jlong capacity = (*jnienv2)->GetDirectBufferCapacity(jnienv2, audio_buffer2);

            if ((address != NULL) && (capacity > 0))
            {
                new_buffer = (uint8_t *)address;
                new_size = (long)capacity;
            }
        }
    }

    /* Step 2: switch to the new buffer. The pointer and the size are
     * changed together while we own the mutex. Without it, another thread
     * could see the NEW pointer with the OLD size and write past the end. */
    if (av_audio_mutex_lock() == 0)
    {
        dbg(0, "set_JNI_audio_buffer2:ERROR could not lock the audio mutex, buffer not changed");
        return;
    }

    audio_buffer_pcm_2 = new_buffer;
    audio_buffer_pcm_2_size = new_size;

    av_audio_mutex_unlock();

    if (new_buffer != NULL)
    {
        dbg(9, "audio_buffer_2_=(call)%p audio_buffer2=%p size in bytes=%d", new_buffer, audio_buffer2,
            (int)new_size);
    }
}

// ----- get audio buffer from Java -----
// ----- get audio buffer from Java -----
// ----- get audio buffer from Java -----

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_crgb2yuv(JNIEnv *env, jobject thiz, jobject rgba_buf,
        jobject yuv_buf, jint w_yuv, jint h_yuv, jint w_rgba, jint h_rgba)
{
    TRACE_LOGGER();
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();


    /* the loops below read w_rgba x h_rgba pixels of 4 bytes and write a
     * YUV frame of w_yuv x h_yuv (as they are used, both are the same size) */
    if((jnienv2 == NULL) || (w_rgba <= 0) || (h_rgba <= 0) || (w_rgba > 0x7fff) || (h_rgba > 0x7fff)
            || (w_yuv < w_rgba) || (h_yuv < h_rgba) || (w_yuv > 0x7fff) || (h_yuv > 0x7fff)
            || (jni_direct_buffer(jnienv2, rgba_buf, ((jlong)w_rgba * h_rgba) * 4) == NULL)
            || (jni_direct_buffer(jnienv2, yuv_buf, (((jlong)w_yuv * h_yuv) * 3) / 2) == NULL))
    {
        return;
    }

    uint8_t *video_buffer_rgba = (uint8_t *)(*jnienv2)->GetDirectBufferAddress(jnienv2, rgba_buf);
    // jlong capacity_rgba = (*jnienv2)->GetDirectBufferCapacity(jnienv2, rgba_buf);
    // long video_buffer_rgba_size = (long)capacity_rgba;

    uint8_t *video_buffer_yuv = (uint8_t *)(*jnienv2)->GetDirectBufferAddress(jnienv2, yuv_buf);
    // jlong capacity_yuv = (*jnienv2)->GetDirectBufferCapacity(jnienv2, yuv_buf);
    // long video_buffer_yuv_size = (long)capacity_yuv;

    int rgba_pos = 0;

    for (int j = 0; j < h_rgba; j++)
    {
        for (int i = 0; i < w_rgba; i++)
        {
            int color = (uint32_t)(video_buffer_rgba[rgba_pos]);

            // int alpha = color >> 24 & 0xff;
            int R = color >> 16 & 0xff;
            int G = color >> 8 & 0xff;
            int B = color & 0xff;

            //~ int y = (int) ((0.257 * red) + (0.504 * green) + (0.098 * blue) + 16);
            //~ int v = (int) ((0.439 * red) - (0.368 * green) - (0.071 * blue) + 128);
            //~ int u = (int) (-(0.148 * red) - (0.291 * green) + (0.439 * blue) + 128);

            int Y = (int) (R * .299000 + G * .587000 + B * 0.114000);
            int U = (int) (R * -.168736 + G * -.331264 + B * 0.500000 + 128);
            int V = (int) (R * .500000 + G * -.418688 + B * -0.081312 + 128);

            int arraySize = h_yuv * w_yuv;
            int yLoc = j * w_yuv + i;
            int uLoc = (j / 2) * (w_yuv / 2) + i / 2 + arraySize;
            int vLoc = (j / 2) * (w_yuv / 2) + i / 2 + arraySize + arraySize / 4;

            video_buffer_yuv[yLoc] = (uint8_t) Y;
            video_buffer_yuv[uLoc] = (uint8_t) U;
            video_buffer_yuv[vLoc] = (uint8_t) V;

            rgba_pos++;
        }
    }
}


/*
 * @param y Luminosity plane. Size = MAX(width, abs(ystride)) * height.
 * @param u U chroma plane. Size = MAX(width/2, abs(ustride)) * (height/2).
 * @param v V chroma plane. Size = MAX(width/2, abs(vstride)) * (height/2).
 */
/*
 * Copy one decoded incoming video frame into a buffer that Java handed us.
 * This used to be duplicated in the two video receive callbacks below.
 * It is a plain copy helper: it does not know anything about calls or
 * friends, it only gets a destination buffer and its size.
 */
static void copy_incoming_video_frame(uint8_t *dst, long dst_size,
                                      uint16_t width, uint16_t height,
                                      const uint8_t *y, const uint8_t *u, const uint8_t *v,
                                      int32_t ystride, int32_t ustride, int32_t vstride)
{
    if (dst == NULL)
    {
        return;
    }

    if ((y == NULL) || (u == NULL) || (v == NULL))
    {
        return;
    }

    if ((width == 0) || (height == 0) || (dst_size <= 0))
    {
        return;
    }

    /* The strides come from the network. Compute in 64 bit and reject
     * anything implausible BEFORE it is used in a memcpy size, otherwise
     * a bad frame could make us copy gigabytes and crash the process.
     * abs(INT32_MIN) is undefined, so widen first and negate by hand. */
    int64_t ys = (int64_t)ystride;
    int64_t us = (int64_t)ustride;
    int64_t vs = (int64_t)vstride;

    if (ys < 0)
    {
        ys = -ys;
    }

    if (us < 0)
    {
        us = -us;
    }

    if (vs < 0)
    {
        vs = -vs;
    }

    if (ys < (int64_t)width)
    {
        ys = (int64_t)width;
    }

    if (us < (int64_t)(width / 2))
    {
        us = (int64_t)(width / 2);
    }

    if (vs < (int64_t)(width / 2))
    {
        vs = (int64_t)(width / 2);
    }

    /* 8192 pixels per line and 8192 lines is far above anything we send */
    if ((width > 8192) || (height > 8192) || (ys > 65536) || (us > 65536) || (vs > 65536))
    {
        dbg(0, "copy_incoming_video_frame:implausible frame w=%d h=%d strides=%d %d %d",
            (int)width, (int)height, (int)ystride, (int)ustride, (int)vstride);
        return;
    }

    const int64_t actual_y_size = ys * (int64_t)height;
    const int64_t actual_u_size = us * (int64_t)(height / 2);
    const int64_t actual_v_size = vs * (int64_t)(height / 2);
    const int64_t total_size = actual_y_size + actual_u_size + actual_v_size;

    if (total_size > (int64_t)dst_size)
    {
        dbg(9, "Video buffer too small for incoming frame frame=%d buffer=%d",
            (int)total_size, (int)dst_size);
        // clear out any data in the video buffer
        // TODO: with all "0" the video frame is all green!
        memset(dst, 0, (size_t)dst_size);
        return;
    }

    uint8_t *dst_u = (uint8_t *)(dst + actual_y_size);
    uint8_t *dst_v = (uint8_t *)(dst + actual_y_size + actual_u_size);

    memcpy(dst, y, (size_t)actual_y_size);
    memcpy(dst_u, u, (size_t)actual_u_size);
    memcpy(dst_v, v, (size_t)actual_v_size);
}

/*
 * Copy a decoded frame into the buffer of one call slot. The mutex makes
 * sure the buffer cannot be replaced or freed while we write into it.
 * Never call Java from inside this function.
 */
static void copy_incoming_video_frame_slot(int slot, uint16_t width, uint16_t height,
                                           const uint8_t *y, const uint8_t *u, const uint8_t *v,
                                           int32_t ystride, int32_t ustride, int32_t vstride)
{
    if ((slot < 0) || (slot >= JNI_MAX_CALLS))
    {
        return;
    }

    pthread_mutex_lock(&video_slot_mutex);
    copy_incoming_video_frame(video_in_slot[slot].buf, video_in_slot[slot].size, width, height, y, u, v,
                              ystride, ustride, vstride);
    pthread_mutex_unlock(&video_slot_mutex);
}

/* Same for a H264 frame: copy it into the slot buffer under the mutex. */
static void copy_incoming_h264_frame_slot(int slot, const uint8_t *buf, uint32_t buf_size)
{
    if ((slot < 0) || (slot >= JNI_MAX_CALLS))
    {
        return;
    }

    if ((buf == NULL) || (buf_size == 0))
    {
        return;
    }

    pthread_mutex_lock(&video_slot_mutex);

    uint8_t *dst = video_in_slot[slot].buf;
    const long dst_size = video_in_slot[slot].size;

    if ((dst != NULL) && (dst_size > 0) && ((long)buf_size <= dst_size))
    {
        memcpy(dst, buf, (size_t)buf_size);
    }

    pthread_mutex_unlock(&video_slot_mutex);
}

void toxav_video_receive_frame_cb_(ToxAV *av, uint32_t friend_number, uint16_t width, uint16_t height,
                                   const uint8_t *y, const uint8_t *u, const uint8_t *v, int32_t ystride, int32_t ustride, int32_t vstride,
                                   void *user_data)
{
    const int slot = slot_for_friend(friend_number);

    copy_incoming_video_frame_slot(slot, width, height, y, u, v, ystride, ustride, vstride);

    android_toxav_callback_video_receive_frame_cb(friend_number, width, height, ystride, ustride, vstride);
}

void toxav_video_receive_frame_pts_cb_(ToxAV *av, uint32_t friend_number, uint16_t width, uint16_t height,
                                   const uint8_t *y, const uint8_t *u, const uint8_t *v, int32_t ystride, int32_t ustride, int32_t vstride,
                                   void *user_data, uint64_t pts)
{
    const int slot = slot_for_friend(friend_number);

    copy_incoming_video_frame_slot(slot, width, height, y, u, v, ystride, ustride, vstride);

    android_toxav_callback_video_receive_frame_pts_cb(friend_number, width, height, ystride, ustride, vstride, pts);
}

void toxav_video_receive_frame_h264_cb_(ToxAV *av, uint32_t friend_number, const uint8_t *buf,
                                        const uint32_t buf_size, void *user_data)
{
    const int slot = slot_for_friend(friend_number);

    copy_incoming_h264_frame_slot(slot, buf, buf_size);

    android_toxav_callback_video_receive_frame_h264_cb(friend_number, buf_size);
}


void android_toxav_callback_call_cb(uint32_t friend_number, bool audio_enabled, bool video_enabled)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if ((jnienv2 == NULL) || (MainActivity == NULL))
    {
        /* no Java environment on this thread, drop the callback instead
         * of calling through a NULL pointer */
        return;
    }
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_toxav_callback_call_cb_method, (jlong)(unsigned long long)friend_number, (jint)audio_enabled,
                                     (jint)video_enabled);
    jni_clear_pending_exception(jnienv2);

}

void toxav_call_cb_(ToxAV *av, uint32_t friend_number, bool audio_enabled, bool video_enabled, void *user_data)
{
    /* A new incoming call must not wipe the audio of a call that is already
     * running. Only clear the shared playback buffer when no other call is
     * active, and only clear the pipe of the slot this friend belongs to.
     *
     * Everything that looks at (or changes) the slot table, the playback
     * buffer or the pipes happens while we own the call audio mutex. */
    int other_call_active = 0;
    int i;

    if (av_audio_mutex_lock() == 1)
    {
        /* the mutex is recursive, so slot_for_friend() can lock it again */
        const int slot = slot_for_friend(friend_number);

        for (i = 0; i < JNI_MAX_CALLS; i++)
        {
            if ((call_slot_friend[i] >= 0) && (call_slot_friend[i] != (int32_t)friend_number))
            {
                other_call_active = 1;
            }
        }

        if (other_call_active == 0)
        {
            // clear jni incoming audio buffer
            if ((audio_buffer_pcm_2 != NULL) && (audio_buffer_pcm_2_size > 0))
            {
                memset((void *)audio_buffer_pcm_2, 0, (size_t)audio_buffer_pcm_2_size);
            }
        }

        videocall_audio_clear_peer_buffer_slot(slot);

        av_audio_mutex_unlock();
    }
    else
    {
        /* Could not lock: we leave the shared data alone. Java is still told
         * about the call below, so the call itself is not lost. */
        dbg(0, "toxav_call_cb_:ERROR could not lock the audio mutex, audio buffers not cleared");
    }

    /* The Java callback is always called OUTSIDE the mutex. */
    android_toxav_callback_call_cb(friend_number, audio_enabled, video_enabled);
}
// ------------- AV ------------
// ------------- AV ------------

// -------- _callbacks_ --------






void android_logger(int level, const char *logtext)
{
    if((TrifaToxService_class) && (logger_method) && (logtext))
    {
        if(strlen(logtext) > 0)
        {
            JNIEnv *jnienv2;
            jnienv2 = jni_getenv();
            // jstring js2 = (*jnienv2)->NewStringUTF(jnienv2, logtext);
            jstring js2 = c_safe_string_from_java((const char *)logtext, strlen(logtext));
            (*jnienv2)->CallStaticVoidMethod(jnienv2, TrifaToxService_class, logger_method, level, js2);
            (*jnienv2)->DeleteLocalRef(jnienv2, js2);
        }
    }
}

void yieldcpu(uint32_t ms)
{
    usleep(1000 * ms);
}

void *thread_av(void *data)
{
    JavaVMAttachArgs args = {JNI_VERSION_1_6, 0, 0};
    JNIEnv *env;
#ifdef JAVA_LINUX
    (*cachedJVM)->AttachCurrentThread(cachedJVM, (void **)&env, &args);
#else
    (*cachedJVM)->AttachCurrentThread(cachedJVM, &env, &args);
#endif
    dbg(9, "2001");
    // ToxAV *av = (ToxAV *) data;
    dbg(9, "2002");
    pthread_t id = pthread_self();
    dbg(9, "2003");
    dbg(2, "AV Thread #%d: starting", (int) id);

#ifndef __APPLE__
    pthread_setname_np(pthread_self(), "t_av()");
#endif

    while(toxav_iterate_thread_stop != 1)
    {
        // usleep(toxav_iteration_interval(av) * 1000);
        yieldcpu(200);
    }

    dbg(2, "ToxVideo:Clean thread exit!\n");
    (*cachedJVM)->DetachCurrentThread(cachedJVM);
    env = NULL;
    return (void *)NULL;
}


void *thread_video_av(void *data)
{
    JavaVMAttachArgs args = {JNI_VERSION_1_6, 0, 0};
    JNIEnv *env;
#ifdef JAVA_LINUX
    (*cachedJVM)->AttachCurrentThread(cachedJVM, (void **)&env, &args);
#else
    (*cachedJVM)->AttachCurrentThread(cachedJVM, &env, &args);
#endif
    dbg(9, "2001");
    ToxAV *av = (ToxAV *) data;
    dbg(9, "2002");
    pthread_t id = pthread_self();
    dbg(9, "2003");
    dbg(2, "AV video Thread #%d: starting", (int) id);
    // long av_iterate_interval = 1;

#ifndef __APPLE__
    pthread_setname_np(pthread_self(), "t_v_iter()");
#endif

    while(toxav_video_thread_stop != 1)
    {
        toxav_iterate(av);
        // dbg(9, "AV video Thread #%d running ...", (int) id);
        // av_iterate_interval = toxav_iteration_interval(av);

        //usleep((av_iterate_interval / 2) * 1000);
        if(global_av_call_active == 1)
        {
            usleep(10 * 1000);
        }
        else
        {
            usleep(300 * 1000);
        }
    }

    dbg(2, "ToxVideo:Clean video thread exit!\n");
    (*cachedJVM)->DetachCurrentThread(cachedJVM);
    env = NULL;
    return (void *)NULL;
}

void *thread_audio_av(void *data)
{
    JavaVMAttachArgs args = {JNI_VERSION_1_6, 0, 0};
    JNIEnv *env;

#ifdef JAVA_LINUX
    (*cachedJVM)->AttachCurrentThread(cachedJVM, (void **)&env, &args);
#else
    (*cachedJVM)->AttachCurrentThread(cachedJVM, &env, &args);
#endif
    ToxAV *av = (ToxAV *) data;
    pthread_t id = pthread_self();
    dbg(2, "AV audio Thread #%d: starting", (int) id);
    // long av_iterate_interval = 1;

#ifndef __APPLE__
    pthread_setname_np(pthread_self(), "t_a_iter()");
#endif

    int delta = 0;
    int want_iterate_ms = 5;
    int will_sleep_ms = want_iterate_ms;
    int64_t start_time = current_time_monotonic_default();
    while(toxav_audio_thread_stop != 1)
    {
        start_time = current_time_monotonic_default();
        toxav_audio_iterate(av);
        delta = (int)(current_time_monotonic_default() - start_time);
        // dbg(9, "AV audio Thread #%d running ...", (int) id);
        // av_iterate_interval = toxav_iteration_interval(av);

        //usleep((av_iterate_interval / 2) * 1000);
        if(global_av_call_active == 1)
        {
            will_sleep_ms = want_iterate_ms - delta;
            if (will_sleep_ms < 1)
            {
                will_sleep_ms = 1;
            }
            else if (will_sleep_ms > (want_iterate_ms + 5))
            {
                will_sleep_ms = want_iterate_ms + 5;
            }
            // dbg(9, "aiterate_sleep:delta=%d will_sleep_ms=%d", delta, will_sleep_ms);
            usleep(will_sleep_ms * 1000);
        }
        else
        {
            usleep(300 * 1000);
        }
    }

    dbg(2, "ToxVideo:Clean audio thread exit!\n");
    (*cachedJVM)->DetachCurrentThread(cachedJVM);
    env = NULL;
    return (void *)NULL;
}


void Java_com_zoffcc_applications_trifa_MainActivity_init__real(JNIEnv *env, jobject thiz, jobject datadir,
        jint udp_enabled, jint local_discovery_enabled, jint orbot_enabled, jstring proxy_host, jlong proxy_port,
        jstring passphrase_j, jint enable_ipv6, jint force_udp_mode, jint ngc_video_bitrate, jint max_quantizer,
        jint ngc_audio_bitrate, jint ngc_audio_sampling_rate, jint ngc_audio_channel_count)
{
    const char *s = NULL;
    // SET GLOBAL JNIENV here, this is bad!!
    // SET GLOBAL JNIENV here, this is bad!!
    // SET GLOBAL JNIENV here, this is bad!!
    // jnienv = env;
    // dbg(0,"jnienv=%p", env);
    // SET GLOBAL JNIENV here, this is bad!!
    // SET GLOBAL JNIENV here, this is bad!!
    // SET GLOBAL JNIENV here, this is bad!!
    // ------------------- *********** -------------------
    // ------------------- *********** -------------------
    // ------------------- *********** -------------------
    TrifaToxService_class = NULL;
    android_find_class_global("com/zoffcc/applications/trifa/TrifaToxService", &TrifaToxService_class);
    logger_method = (*env)->GetStaticMethodID(env, TrifaToxService_class, "logger", "(ILjava/lang/String;)V");
    safe_string_method = (*env)->GetStaticMethodID(env, TrifaToxService_class, "safe_string", "([B)Ljava/lang/String;");
    dbg(9, "TrifaToxService=%p", TrifaToxService_class);
    dbg(9, "safe_string_method=%p", safe_string_method);
    dbg(9, "logger_method=%p", logger_method);
    // ------------------- *********** -------------------
    // ------------------- *********** -------------------
    // ------------------- *********** -------------------

    jclass cls_local = (*env)->GetObjectClass(env, thiz);
#ifndef JAVA_LINUX
    MainActivity = (*env)->NewGlobalRef(env, cls_local);
#else
    android_find_class_global("com/zoffcc/applications/trifa/MainActivity", &MainActivity);
#endif

    dbg(9, "cls_local=%p", cls_local);
    dbg(9, "MainActivity=%p", MainActivity);
    dbg(9, "Logging test ---***---");

#ifndef SYS_gettid
    // no gettid() available
    int thread_id = 0;
#else
    int thread_id = gettid();
#endif
    dbg(9, "THREAD ID=%d", thread_id);
    s = (*env)->GetStringUTFChars(env, datadir, NULL);
    app_data_dir = strdup(s);
    dbg(9, "app_data_dir=%s", app_data_dir);
    (*env)->ReleaseStringUTFChars(env, datadir, s);
    s = (*env)->GetStringUTFChars(env, passphrase_j, NULL);
    char *passphrase = strdup(s);
    // WARNING // dbg(9, "passphrase=%s", passphraseXX);
    (*env)->ReleaseStringUTFChars(env, passphrase_j, s);
    size_t passphrase_len = (size_t)strlen(passphrase);
    // jclass class2 = NULL;
    // android_find_class_global("com/zoffcc/applications/trifa/MainActivity", &class2);
    // dbg(9, "class2=%p", class2);
    // safe_string_method = (*env)->GetStaticMethodID(env, MainActivity, "safe_string", "([B)Ljava/lang/String;");
    // jmethodID test_method = NULL;
    // android_find_method(class2, "test", "(I)V", &test_method);
    // dbg(9, "test_method=%p", test_method);
    // (*env)->CallVoidMethod(env, thiz, test_method, 79);
    // -------- _callbacks_ --------
    dbg(9, "linking callbacks ... START");
    android_tox_callback_self_connection_status_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_self_connection_status_cb_method", "(I)V");
    android_tox_callback_friend_name_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_name_cb_method", "(JLjava/lang/String;J)V");
    android_tox_callback_friend_status_message_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_status_message_cb_method", "(JLjava/lang/String;J)V");
    android_tox_callback_friend_lossless_packet_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_lossless_packet_cb_method", "(J[BJ)V");
    android_tox_callback_friend_status_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_status_cb_method", "(JI)V");
    android_tox_callback_friend_connection_status_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_connection_status_cb_method", "(JI)V");
    android_tox_callback_friend_typing_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_typing_cb_method", "(JI)V");
    android_tox_callback_friend_read_receipt_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_read_receipt_cb_method", "(JJ)V");
    android_tox_callback_friend_request_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_request_cb_method", "(Ljava/lang/String;Ljava/lang/String;J)V");
    android_tox_callback_friend_message_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_message_cb_method", "(JILjava/lang/String;J[BJ)V");
    android_tox_callback_friend_message_v2_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_message_v2_cb_method", "(JLjava/lang/String;JJJ[BJ)V");
    android_tox_callback_friend_sync_message_v2_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_sync_message_v2_cb_method", "(JJJ[BJ[BJ)V");
    android_tox_callback_friend_correct_message_v2_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_correct_message_v2_cb_method", "(JLjava/lang/String;JJJ[BJ)V");

    /* an app that does not have this method yet must still start */
    if(android_tox_callback_friend_correct_message_v2_cb_method == NULL)
    {
        (*env)->ExceptionClear(env);
        dbg(1, "this app can not handle corrections of messages");
    }

    android_tox_callback_friend_reaction_v2_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_reaction_v2_cb_method", "(J[BJ)V");

    /* an app that does not have this method yet must still start */
    if(android_tox_callback_friend_reaction_v2_cb_method == NULL)
    {
        (*env)->ExceptionClear(env);
        dbg(1, "this app can not handle reactions to messages");
    }

    android_tox_callback_friend_read_receipt_message_v2_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_friend_read_receipt_message_v2_cb_method", "(JJ[B)V");
    android_tox_callback_file_recv_control_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_file_recv_control_cb_method", "(JJI)V");
    android_tox_callback_file_chunk_request_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_file_chunk_request_cb_method", "(JJJJ)V");
    android_tox_callback_file_recv_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_file_recv_cb_method", "(JJIJLjava/lang/String;J)V");
    android_tox_callback_file_recv_chunk_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_file_recv_chunk_cb_method", "(JJJ[BJ)V");
    android_tox_callback_conference_invite_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_conference_invite_cb_method", "(JI[BJ)V");
    android_tox_callback_conference_connected_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_conference_connected_cb_method", "(J)V");
    android_tox_callback_conference_message_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_conference_message_cb_method", "(JJILjava/lang/String;J)V");
    android_tox_callback_conference_title_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_conference_title_cb_method", "(JJLjava/lang/String;J)V");
    android_tox_callback_conference_peer_name_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_conference_peer_name_cb_method", "(JJLjava/lang/String;J)V");
    android_tox_callback_conference_peer_list_changed_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_conference_peer_list_changed_cb_method", "(J)V");
    android_tox_callback_conference_namelist_change_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_conference_namelist_change_cb_method", "(JJI)V");
    android_tox_log_cb_method = (*env)->GetStaticMethodID(env, MainActivity, "android_tox_log_cb_method",
                                "(ILjava/lang/String;JLjava/lang/String;Ljava/lang/String;)V");

    // -------- _newGroup callbacks_ --------
    android_tox_callback_group_message_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_message_cb_method", "(JJILjava/lang/String;JJ)V");
    android_tox_callback_group_private_message_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_private_message_cb_method", "(JJILjava/lang/String;JJ)V");
    android_tox_callback_group_invite_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_invite_cb_method", "(J[BJLjava/lang/String;)V");
    android_tox_callback_group_peer_join_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_peer_join_cb_method", "(JJ)V");
    android_tox_callback_group_peer_exit_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_peer_exit_cb_method", "(JJI)V");
    android_tox_callback_group_peer_name_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_peer_name_cb_method", "(JJ)V");
    android_tox_callback_group_moderation_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_moderation_cb_method", "(JJJI)V");
    android_tox_callback_group_connection_status_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_connection_status_cb_method", "(JI)V");
    android_tox_callback_group_join_fail_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_join_fail_cb_method", "(JI)V");
    android_tox_callback_group_self_join_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_self_join_cb_method", "(J)V");
    android_tox_callback_group_topic_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_topic_cb_method", "(JJLjava/lang/String;J)V");
    android_tox_callback_group_privacy_state_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_privacy_state_cb_method", "(JI)V");
    android_tox_callback_group_custom_packet_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_custom_packet_cb_method", "(JJ[BJ)V");
    android_tox_callback_group_custom_private_packet_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_custom_private_packet_cb_method", "(JJ[BJ)V");
    // -------- _newGroup _callbacks_ --------


    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    android_tox_callback_group_mid_peer_list_changed_cb_method =
        (*env)->GetStaticMethodID(env, MainActivity,
            "android_tox_callback_group_mid_peer_list_changed_cb", "(Ljava/lang/String;)V");
    if (android_tox_callback_group_mid_peer_list_changed_cb_method == NULL)
    {
        dbg(0, "MID_PEERLIST:cannot find android_tox_callback_group_mid_peer_list_changed_cb");
    }
    /* MID_PEERLIST */
#endif

    dbg(9, "linking callbacks ... READY");
    // -------- _callbacks_ --------

    android_tox_log_cb(1, "xxx.c", 1234, "function_name", "logging test");

    // -------- resumable FTs: not working fully yet, so turn it off --------
    //**NEW**// tox_set_filetransfer_resumable(true);
    // tox_set_filetransfer_resumable(false);
    // -------- resumable FTs: not working fully yet, so turn it off --------

    if (force_udp_mode == 1)
    {
        tox_set_force_udp_only_mode(true);
    }

    // ----------- create Tox instance -----------
    const char *proxy_host_str = (*env)->GetStringUTFChars(env, proxy_host, NULL);
    tox_global = create_tox((int)udp_enabled, (int)orbot_enabled, (const char *)proxy_host_str, (uint16_t)proxy_port,
                            (int)local_discovery_enabled, (const uint8_t *)passphrase, (size_t)passphrase_len,
                            (int)enable_ipv6, (int)force_udp_mode);
    (*env)->ReleaseStringUTFChars(env, proxy_host, proxy_host_str);
    dbg(9, "tox_global=%p", tox_global);
    // ----------- create Tox instance -----------
    // dbg(9, "1001");
    // const char *name = "TRIfA";
    // dbg(9, "1002");
    // tox_self_set_name(tox_global, (uint8_t *)name, strlen(name), NULL);
    // dbg(9, "1003");
    // const char *status_message = "This is TRIfA";
    // dbg(9, "1004");
    // tox_self_set_status_message(tox_global, (uint8_t *)status_message, strlen(status_message), NULL);
    // dbg(9, "1005");
    dbg(9, "MainActivity=%p", MainActivity);
    // ----------- create Tox AV instance --------
    TOXAV_ERR_NEW rc;
    dbg(2, "new Tox AV");
    tox_av_global = toxav_new(tox_global, &rc);

    if(rc != TOXAV_ERR_NEW_OK)
    {
        dbg(0, "Error at toxav_new: %d", rc);
    }

    global_toxav_valid = true;
    memset(&mytox_CC, 0, sizeof(CallControl));
    // ----------- create Tox AV instance --------
    toxav_audio_iterate_seperation(tox_av_global, true);
    // init AV callbacks -------------------------------
    dbg(9, "linking AV callbacks ... START");
    android_toxav_callback_call_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
                                            "android_toxav_callback_call_cb_method", "(JII)V");
    toxav_callback_call(tox_av_global, toxav_call_cb_, &mytox_CC);
    android_toxav_callback_video_receive_frame_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_video_receive_frame_cb_method", "(JJJJJJ)V");
    toxav_callback_video_receive_frame(tox_av_global, toxav_video_receive_frame_cb_, &mytox_CC);
    android_toxav_callback_video_receive_frame_pts_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_video_receive_frame_pts_cb_method", "(JJJJJJJ)V");
    toxav_callback_video_receive_frame_pts(tox_av_global, toxav_video_receive_frame_pts_cb_, &mytox_CC);

    // --------------------
    // --------------------
    android_toxav_callback_video_receive_frame_h264_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_video_receive_frame_h264_cb_method", "(JJ)V");
    // toxav_callback_video_receive_frame_h264(tox_av_global, toxav_video_receive_frame_h264_cb_, &mytox_CC);
    // --------------------
    // --------------------
    android_toxav_callback_call_state_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_call_state_cb_method", "(JI)V");
    toxav_callback_call_state(tox_av_global, toxav_call_state_cb_, &mytox_CC);
    android_toxav_callback_bit_rate_status_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_bit_rate_status_cb_method", "(JJJ)V");
    toxav_callback_bit_rate_status(tox_av_global, toxav_bit_rate_status_cb_, &mytox_CC);

    android_toxav_callback_audio_receive_frame_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_audio_receive_frame_cb_method", "(JJIJ)V");
    android_toxav_callback_audio_receive_frame_pts_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_audio_receive_frame_pts_cb_method", "(JJIJJ)V");
    android_toxav_callback_group_audio_receive_frame_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_group_audio_receive_frame_cb_method", "(JJJIJ)V");
    toxav_callback_audio_receive_frame(tox_av_global, toxav_audio_receive_frame_cb_, &mytox_CC);
    toxav_callback_audio_receive_frame_pts(tox_av_global, toxav_audio_receive_frame_pts_cb_, &mytox_CC);
#ifdef TOX_HAVE_TOXAV_CALLBACKS_002
    android_toxav_callback_call_comm_cb_method = (*env)->GetStaticMethodID(env, MainActivity,
            "android_toxav_callback_call_comm_cb_method", "(JJJ)V");
    dbg(9, "android_toxav_callback_call_comm_cb_method:%p", (void *)android_toxav_callback_call_comm_cb_method);
    toxav_callback_call_comm(tox_av_global, toxav_call_comm_cb_, &mytox_CC);
#endif
    dbg(9, "linking AV callbacks ... READY");
    // init AV callbacks -------------------------------

    tox_av_ngc_vcoders_global = toxav_ngc_video_init(ngc_video_bitrate, max_quantizer);
    tox_av_ngc_acoders_global = toxav_ngc_audio_init(ngc_audio_bitrate, ngc_audio_sampling_rate, ngc_audio_channel_count);
    ngc_audio_channels_global = (ngc_audio_channel_count == 2) ? 2 : 1;

    // start toxav thread ------------------------------
    toxav_iterate_thread_stop = 0;

    if(pthread_create(&(tid[0]), NULL, thread_av, (void *)tox_av_global) != 0)
    {
        dbg(0, "AV iterate Thread create failed");
    }
    else
    {
        dbg(2, "AV iterate Thread successfully created");
    }

    toxav_video_thread_stop = 0;

    if(pthread_create(&(tid[1]), NULL, thread_video_av, (void *)tox_av_global) != 0)
    {
        dbg(0, "AV video Thread create failed");
    }
    else
    {
        dbg(2, "AV video Thread successfully created");
    }

    toxav_audio_thread_stop = 0;

    if(pthread_create(&(tid[2]), NULL, thread_audio_av, (void *)tox_av_global) != 0)
    {
        dbg(0, "AV audio Thread create failed");
    }
    else
    {
        dbg(2, "AV audio Thread successfully created");
    }

    // start toxav thread ------------------------------

    if(passphrase)
    {
        free(passphrase);
    }
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_init(JNIEnv *env, jobject thiz, jobject datadir, jint udp_enabled,
        jint local_discovery_enabled, jint orbot_enabled, jstring proxy_host, jlong proxy_port, jstring passphrase_j,
        jint enable_ipv6, jint force_udp_mode, jint ngc_video_bitrate, jint max_quantizer,
        jint ngc_audio_bitrate, jint ngc_audio_sampling_rate, jint ngc_audio_channel_count)
{
    TRACE_LOGGER();
    Java_com_zoffcc_applications_trifa_MainActivity_init__real(env, thiz, datadir, udp_enabled,
                   local_discovery_enabled, orbot_enabled, proxy_host, proxy_port, passphrase_j,
                   enable_ipv6, force_udp_mode,
                   ngc_video_bitrate, max_quantizer,
                   ngc_audio_bitrate, ngc_audio_sampling_rate, ngc_audio_channel_count);
}


JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_ngcmidenable(JNIEnv *env, jobject thiz, jint enable)
{
    TRACE_LOGGER();
/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (enable == 1)
    {
        tox_jni_activated_ngcmid = true;
    }
    else
    {
        tox_jni_activated_ngcmid = false;
    }
#endif
/* MID_PEERLIST */
}

// --------------- _toxfuncs_ ---------------
// --------------- _toxfuncs_ ---------------
// --------------- _toxfuncs_ ---------------
void Java_com_zoffcc_applications_trifa_MainActivity_update_1savedata_1file__real(JNIEnv *env, jobject thiz,
        jstring passphrase_j)
{
    if(tox_global == NULL)
    {
        return;
    }

    if(passphrase_j == NULL)
    {
        return;
    }

    const char *s = (*env)->GetStringUTFChars(env, passphrase_j, NULL);
    char *passphrase = strdup(s);
    (*env)->ReleaseStringUTFChars(env, passphrase_j, s);
    size_t passphrase_len = (size_t)strlen(passphrase);
    // dbg(9, "update_savedata_file");
    update_savedata_file(tox_global, (const uint8_t *)passphrase, (size_t)passphrase_len);

    if(passphrase)
    {
        free(passphrase);
    }
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_update_1savedata_1file(JNIEnv *env, jobject thiz, jstring passphrase_j)
{
    TRACE_LOGGER();
    Java_com_zoffcc_applications_trifa_MainActivity_update_1savedata_1file__real(env, thiz,
                   passphrase_j);
    TRACE_LOGGER();
}

/*
 * Checks if savedata.tox in datadir can be decrypted with this passphrase,
 * without starting tox. Returns SAVEDATA_PW_RESULT_OK if it can, otherwise
 * the reason (_NO_FILE, _NOT_ENCRYPTED, _WRONG_PASSPHRASE, ...).
 */
jint Java_com_zoffcc_applications_trifa_MainActivity_tox_1savedata_1check_1passphrase__real(JNIEnv *env,
        jobject thiz, jstring datadir_j, jstring passphrase_j)
{
    size_t dir_len = 0;
    char *dir = jni_pw_copy_string(env, datadir_j, &dir_len);
    size_t passphrase_len = 0;
    char *passphrase = jni_pw_copy_string(env, passphrase_j, &passphrase_len);
    char *save_path = calloc(1, MAX_FULL_PATH_LENGTH);
    char *mid_path = calloc(1, MAX_FULL_PATH_LENGTH);

    int res = SAVEDATA_PW_RESULT_BAD_ARGUMENT;
    if ((dir != NULL) && (passphrase != NULL) && (save_path != NULL) && (mid_path != NULL))
    {
        if (jni_pw_build_paths(dir, save_path, mid_path))
        {
            res = jni_pw_check_file(save_path, (const uint8_t *)passphrase, passphrase_len);
        }
    }

    jni_pw_free_secret((uint8_t *)passphrase, passphrase_len);
    free(dir);
    free(save_path);
    free(mid_path);
    return (jint)res;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1savedata_1check_1passphrase(JNIEnv *env, jobject thiz,
        jstring datadir_j, jstring passphrase_j)
{
    TRACE_LOGGER();
    jint res = Java_com_zoffcc_applications_trifa_MainActivity_tox_1savedata_1check_1passphrase__real(env, thiz,
               datadir_j, passphrase_j);
    TRACE_LOGGER();
    return res;
}

/*
 * Changes the passphrase of savedata.tox and of its mid file in datadir
 * from old to new. Only allowed while tox is NOT running (tox would save
 * again with its own passphrase). The save file is changed first: if that
 * fails, nothing was changed. Safe to call again after an interruption.
 * First it removes every leftover older copy of both files (temp files),
 * so afterwards no file with the old passphrase is left. With old == new
 * it only does that cleanup.
 * Returns SAVEDATA_PW_RESULT_OK, _NO_FILE, _NOT_ENCRYPTED,
 * _MID_NOT_CHANGED (the profile was changed, only the mid file was not:
 * it is just a cache) or an error (negative).
 */
jint Java_com_zoffcc_applications_trifa_MainActivity_tox_1savedata_1change_1passphrase__real(JNIEnv *env,
        jobject thiz, jstring datadir_j, jstring old_passphrase_j, jstring new_passphrase_j)
{
    if (tox_global != NULL)
    {
        return (jint)SAVEDATA_PW_RESULT_TOX_RUNNING;
    }

    size_t dir_len = 0;
    char *dir = jni_pw_copy_string(env, datadir_j, &dir_len);
    size_t old_len = 0;
    char *old_pass = jni_pw_copy_string(env, old_passphrase_j, &old_len);
    size_t new_len = 0;
    char *new_pass = jni_pw_copy_string(env, new_passphrase_j, &new_len);
    char *save_path = calloc(1, MAX_FULL_PATH_LENGTH);
    char *mid_path = calloc(1, MAX_FULL_PATH_LENGTH);

    int res = SAVEDATA_PW_RESULT_BAD_ARGUMENT;
    if ((dir != NULL) && (old_pass != NULL) && (new_pass != NULL) && (save_path != NULL) && (mid_path != NULL))
    {
        if (jni_pw_build_paths(dir, save_path, mid_path))
        {
            // no older copy (temp file of a save, of an interrupted change, ...) may keep the old passphrase
            jni_pw_remove_leftovers(dir, save_path, mid_path);
            // the profile first: it holds the Tox ID
            res = jni_pw_change_file(save_path, dir, (const uint8_t *)old_pass, old_len,
                                     (const uint8_t *)new_pass, new_len);
            if (res >= 0)
            {
                int mid_res = jni_pw_change_file(mid_path, dir, (const uint8_t *)old_pass, old_len,
                                                 (const uint8_t *)new_pass, new_len);
                if (mid_res < 0)
                {
                    dbg(0, "tox_savedata_change_passphrase:mid file not changed res=%d", mid_res);
                    res = SAVEDATA_PW_RESULT_MID_NOT_CHANGED;
                }
            }
        }
    }

    jni_pw_free_secret((uint8_t *)old_pass, old_len);
    jni_pw_free_secret((uint8_t *)new_pass, new_len);
    free(dir);
    free(save_path);
    free(mid_path);
    return (jint)res;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1savedata_1change_1passphrase(JNIEnv *env, jobject thiz,
        jstring datadir_j, jstring old_passphrase_j, jstring new_passphrase_j)
{
    TRACE_LOGGER();
    jint res = Java_com_zoffcc_applications_trifa_MainActivity_tox_1savedata_1change_1passphrase__real(env, thiz,
               datadir_j, old_passphrase_j, new_passphrase_j);
    TRACE_LOGGER();
    return res;
}

void Java_com_zoffcc_applications_trifa_MainActivity_export_1savedata_1file_1unsecure(JNIEnv *env, jobject thiz,
        jstring passphrase_j, jstring export_full_path_of_file_j)
{
    if(tox_global == NULL)
    {
        return;
    }

    const char *export_full_path_of_file = (*env)->GetStringUTFChars(env, export_full_path_of_file_j, NULL);
    const char *s = (*env)->GetStringUTFChars(env, passphrase_j, NULL);
    char *passphrase = strdup(s);
    char *filename_with_path = strdup(export_full_path_of_file);
    (*env)->ReleaseStringUTFChars(env, passphrase_j, s);
    (*env)->ReleaseStringUTFChars(env, export_full_path_of_file_j, export_full_path_of_file);
    size_t passphrase_len = (size_t)strlen(passphrase);
    dbg(9, "export_savedata_file_unsecure");
    export_savedata_file_unsecure(tox_global, (const uint8_t *)passphrase, (size_t)passphrase_len, filename_with_path);

    if(passphrase)
    {
        free(passphrase);
    }

    if(filename_with_path)
    {
        free(filename_with_path);
    }
}

// -----------------
// -----------------
// -----------------
int add_tcp_relay_single(Tox *tox, const char *ip, uint16_t port, const char *key_hex)
{
    unsigned char key_bin[TOX_PUBLIC_KEY_SIZE];
    toxpk_hex_to_bin(key_bin, key_hex);
    TOX_ERR_BOOTSTRAP error;
    bool res = tox_add_tcp_relay(tox, ip, port, key_bin, &error); // also try as TCP relay

    if(res != true)
    {
        if(error == TOX_ERR_BOOTSTRAP_OK)
        {
            return 0;
        }
        else if(error == TOX_ERR_BOOTSTRAP_NULL)
        {
            return 1;
        }
        else if(error == TOX_ERR_BOOTSTRAP_BAD_HOST)
        {
            return 2;
        }
        else if(error == TOX_ERR_BOOTSTRAP_BAD_PORT)
        {
            return 3;
        }
        else
        {
            return 99;
        }
    }
    else
    {
        return 0;
    }
}

int Java_com_zoffcc_applications_trifa_MainActivity_add_1tcp_1relay_1single__real(JNIEnv *env, jobject thiz, jstring ip,
        jstring key_hex, long port)
{
    if (ip == NULL)
    {
        return 1;
    }

    if (key_hex == NULL)
    {
        return 1;
    }

    if (tox_global == NULL)
    {
        return 1;
    }

    // dbg(9, "add_tcp_relay_single1");
    const char *key_hex_str = NULL;
    const char *ip_str = NULL;
    key_hex_str = (*env)->GetStringUTFChars(env, key_hex, NULL);
    char *key_hex_str2 = strdup(key_hex_str);
    ip_str = (*env)->GetStringUTFChars(env, ip, NULL);
    char *ip_str2 = strdup(ip_str);
    int res = add_tcp_relay_single(tox_global, ip_str2, (uint16_t)port, key_hex_str2);
    (*env)->ReleaseStringUTFChars(env, ip, ip_str);
    (*env)->ReleaseStringUTFChars(env, key_hex, key_hex_str);

    if(ip_str2)
    {
        free(ip_str2);
    }

    if(key_hex_str2)
    {
        free(key_hex_str2);
    }

    return res;
}

JNIEXPORT int JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_add_1tcp_1relay_1single(JNIEnv *env, jobject thiz, jstring ip,
        jstring key_hex, long port)
{
    TRACE_LOGGER();
    jint retcode = 0;
    retcode = Java_com_zoffcc_applications_trifa_MainActivity_add_1tcp_1relay_1single__real(env, thiz,
                                  ip, key_hex, port);
    return retcode;
}

int bootstrap_single(Tox *tox, const char *ip, uint16_t port, const char *key_hex)
{
    if (ip == NULL)
    {
        return 1;
    }

    if (key_hex == NULL)
    {
        return 1;
    }

    if (tox_global == NULL)
    {
        return 1;
    }

    unsigned char key_bin[TOX_PUBLIC_KEY_SIZE];
    toxpk_hex_to_bin(key_bin, key_hex);
    TOX_ERR_BOOTSTRAP error;
    bool res = tox_bootstrap(tox, ip, port, key_bin, &error);

    if(res != true)
    {
        if(error == TOX_ERR_BOOTSTRAP_OK)
        {
            return 0;
        }
        else if(error == TOX_ERR_BOOTSTRAP_NULL)
        {
            return 1;
        }
        else if(error == TOX_ERR_BOOTSTRAP_BAD_HOST)
        {
            return 2;
        }
        else if(error == TOX_ERR_BOOTSTRAP_BAD_PORT)
        {
            return 3;
        }
        else
        {
            return 99;
        }
    }
    else
    {
        return 0;
    }
}

int Java_com_zoffcc_applications_trifa_MainActivity_bootstrap_1single__real(JNIEnv *env, jobject thiz, jobject ip,
        jobject key_hex, long port)
{
    // dbg(9, "bootstrap_single");
    if (ip == NULL)
    {
        return 1;
    }

    if (key_hex == NULL)
    {
        return 1;
    }

    if (tox_global == NULL)
    {
        return 1;
    }

    const char *ip_str = (*env)->GetStringUTFChars(env, ip, NULL);
    const char *key_hex_str = (*env)->GetStringUTFChars(env, key_hex, NULL);
    int res = bootstrap_single(tox_global, ip_str, (uint16_t)port, key_hex_str);
    (*env)->ReleaseStringUTFChars(env, key_hex, key_hex_str);
    (*env)->ReleaseStringUTFChars(env, ip, ip_str);
    return res;
}

JNIEXPORT int JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_bootstrap_1single(JNIEnv *env, jobject thiz, jobject ip,
        jobject key_hex, long port)
{
    TRACE_LOGGER();
    jint retcode = 0;
    retcode = Java_com_zoffcc_applications_trifa_MainActivity_bootstrap_1single__real(env, thiz, ip,
                                  key_hex, port);
    return retcode;
}
// -----------------
// -----------------
// -----------------

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1get_1all_1tcp_1relays(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    size_t length = 60301; // minimum according to tox.h
    char result_c[length];
    CLEAR(result_c);

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    tox_get_all_tcp_relays(tox_global, (char *)result_c);
    jstring result = c_safe_string_from_java((char *)result_c, length);
    return result;
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1get_1all_1udp_1connections(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    size_t length = 60301; // minimum according to tox.h
    char result_c[length];
    CLEAR(result_c);

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    tox_get_all_udp_connections(tox_global, (char *)result_c);
    jstring result = c_safe_string_from_java((char *)result_c, length);
    return result;
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1callback_1friend_1lossless_1packet_1per_1pktid(JNIEnv *env, jobject thiz, int pktid)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return -1;
    }
    tox_callback_friend_lossless_packet_per_pktid(tox_global, friend_lossless_packet_cb, pktid);

    // HINT: since we have no return value from c-toxcore, we just return "1" (== true)
    return 1;
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_get_1my_1toxid(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    jstring result;
    // dbg(9, "get_my_toxid");
    char tox_id_hex[TOX_ADDRESS_SIZE*2 + 1];
    CLEAR(tox_id_hex);

    if(tox_global == NULL)
    {
        // dbg(9, "get_my_toxid:NULL:1");
        return (jstring)NULL;
    }

    get_my_toxid(tox_global, tox_id_hex);
    // dbg(2, "MyToxID:%s", tox_id_hex);
    result = (*env)->NewStringUTF(env, tox_id_hex); // C style string to Java String
    return result;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1network_1health(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return TOX_NETWORK_HEALTH_UNKNOWN;
    }

    return (jint)tox_self_get_network_health(tox_global);
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1connection_1status(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        dbg(9, "tox_self_get_connection_status:NULL:1");
        return (jint)TOX_CONNECTION_NONE;
    }

    return (jint)(tox_self_get_connection_status(tox_global));
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1capabilities(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    return (jlong)(tox_self_get_capabilities());
}


void Java_com_zoffcc_applications_trifa_MainActivity_init_1tox_1callbacks__real(JNIEnv *env, jobject thiz)
{
    dbg(9, "init_tox_callbacks");
    init_tox_callbacks();
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_init_1tox_1callbacks(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    Java_com_zoffcc_applications_trifa_MainActivity_init_1tox_1callbacks__real(env, thiz);
}


void Java_com_zoffcc_applications_trifa_MainActivity_tox_1iterate__real(JNIEnv *env, jobject thiz)
{
    if(tox_global == NULL)
    {
        return;
    }

    tox_iterate(tox_global, NULL);

    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global == NULL)
    {
        return;
    }

    if (tox_jni_activated_ngcmid) {
        mid_iterate(mid_peerlist_global, tox_global);
    }
#endif
    /* MID_PEERLIST */
}

jint Java_com_zoffcc_applications_trifa_MainActivity_jni_1iterate_1group_1audio(JNIEnv *env, jobject thiz, jint delta_new, jint want_ms_output)
{
    return (jint)process_incoming_group_audio_on_iterate(delta_new, want_ms_output);
}

jint Java_com_zoffcc_applications_trifa_MainActivity_jni_1iterate_1videocall_1audio(JNIEnv *env, jobject thiz, jint delta_new, jint want_ms_output, jint channels, jint sample_rate, jint send_empty_buffer)
{
    return (jint)process_incoming_videocall_audio_on_iterate(delta_new, want_ms_output, channels, sample_rate, send_empty_buffer);
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1iterate(JNIEnv *env, jobject thiz)
{
    //***// HINT: thats just too much output // TRACE_LOGGER();
    Java_com_zoffcc_applications_trifa_MainActivity_tox_1iterate__real(env, thiz);
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1friend_1list_1size(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return -1;
    }

    size_t numfriends = tox_self_get_friend_list_size(tox_global);
    return (jlong)(unsigned long long)numfriends;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1get_1capabilities(JNIEnv *env, jobject thiz,
        jlong friend_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return 0; // 0 --> TOX_CAPABILITY_BASIC
    }

    return (jlong)(tox_friend_get_capabilities(tox_global, (uint32_t)friend_number));
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1get_1name(JNIEnv *env, jobject thiz, jlong friend_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return NULL;
    }

    Tox_Err_Friend_Query error;
    size_t length = tox_friend_get_name_size(tox_global, (uint32_t)friend_number, &error);
    if (error != 0)
    {
        return NULL;
    }

    // HIGH SECURITY FIX: Reject the operation if the name size exceeds TOX_MAX_NAME_LENGTH.
    // tox_friend_get_name_size() returns the size of the friend's name stored in toxcore.
    // Under normal conditions this is at most TOX_MAX_NAME_LENGTH (128 bytes), but if the
    // toxcore state is corrupted or a future bug causes it to return an excessively large
    // value, the VLA "char name[length + 1]" would allocate a massive buffer on the stack,
    // causing stack exhaustion and a crash. If length is SIZE_MAX, then "length + 1" wraps
    // to 0, creating a zero-length VLA which is undefined behavior in C.
    // We must reject the operation entirely rather than trying to truncate, because
    // tox_friend_get_name() will write the full name into the buffer, and truncating the
    // length would cause a buffer overflow.
    if(length > TOX_MAX_NAME_LENGTH)
    {
        return NULL;
    }

    char name[length + 1];
    CLEAR(name);

    tox_friend_get_name(tox_global, friend_number, (uint8_t *)name, &error);
    if (error != 0)
    {
        return NULL;
    }

    jstring js1 = c_safe_string_from_java((char *)name, length);
    return js1;
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1get_1public_1key(JNIEnv *env, jobject thiz,
        jlong friend_number)
{
    TRACE_LOGGER();
    jstring result;

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    uint8_t public_key[TOX_PUBLIC_KEY_SIZE];
    TOX_ERR_FRIEND_GET_PUBLIC_KEY error;
    bool res = tox_friend_get_public_key(tox_global, (uint32_t)friend_number, public_key, &error);

    if(res == false)
    {
        result = (*env)->NewStringUTF(env, "-1"); // C style string to Java String
    }
    else
    {
        char tox_pk_hex[TOX_PUBLIC_KEY_SIZE*2 + 1];
        CLEAR(tox_pk_hex);
        toxpk_bin_to_hex(public_key, tox_pk_hex);
        tox_pk_hex[TOX_PUBLIC_KEY_SIZE * 2] = '\0'; // fix to correct size of public key
        result = (*env)->NewStringUTF(env, tox_pk_hex); // C style string to Java String
    }

    return result;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1by_1public_1key(JNIEnv *env, jobject thiz,
        jobject public_key_str)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-1;
    }

    unsigned char public_key_bin[TOX_PUBLIC_KEY_SIZE];
    char *public_key_str2 = NULL;
    const char *s = NULL;

    if(public_key_str == NULL)
    {
        return (jlong)-1;
    }

    s = (*env)->GetStringUTFChars(env, public_key_str, NULL);

    if(s == NULL)
    {
        (*env)->ReleaseStringUTFChars(env, public_key_str, s);
        return (jlong)-1;
    }

    public_key_str2 = strdup(s);
    (*env)->ReleaseStringUTFChars(env, public_key_str, s);
    toxpk_hex_to_bin(public_key_bin, public_key_str2);
    TOX_ERR_FRIEND_BY_PUBLIC_KEY error;
    uint32_t friendnum = tox_friend_by_public_key(tox_global, (uint8_t *)public_key_bin, &error);

    if(public_key_str2)
    {
        free(public_key_str2);
    }

    if(error != TOX_ERR_FRIEND_BY_PUBLIC_KEY_OK)
    {
        return (jlong)-1;
    }
    else
    {
        return (jlong)friendnum;
    }
}

JNIEXPORT jlongArray JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1friend_1list(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return NULL;
    }

    size_t numfriends = tox_self_get_friend_list_size(tox_global);
    size_t memsize = (numfriends * sizeof(uint32_t));
    uint32_t *friend_list = malloc(memsize);
    uint32_t *friend_list_iter = friend_list;
    jlongArray result;
    tox_self_get_friend_list(tox_global, friend_list);
    result = (*env)->NewLongArray(env, numfriends);

    if(result == NULL)
    {
        // TODO this would be bad!!
    }

    jlong buffer[numfriends];
    size_t i = 0;

    for(i=0; i<numfriends; i++)
    {
        buffer[i] = (long)friend_list_iter[i];
    }

    (*env)->SetLongArrayRegion(env, result, 0, numfriends, buffer);

    if(friend_list)
    {
        free(friend_list);
    }

    return result;
}


void Java_com_zoffcc_applications_trifa_MainActivity_tox_1kill__real(JNIEnv *env, jobject thiz)
{
    if(tox_global == NULL)
    {
        /* not started, or killed already: the threads must not be joined twice */
        return;
    }

    global_toxav_valid = false;
    dbg(9, "tox_kill ... START");
    toxav_iterate_thread_stop = 1;
    pthread_join(tid[0], NULL); // wait for toxav iterate thread to end
    toxav_video_thread_stop = 1;
    pthread_join(tid[1], NULL); // wait for toxav video thread to end
    toxav_audio_thread_stop = 1;
    pthread_join(tid[2], NULL); // wait for toxav audio thread to end
    toxav_ngc_video_kill(tox_av_ngc_vcoders_global);
    tox_av_ngc_vcoders_global = NULL;
    toxav_ngc_audio_kill(tox_av_ngc_acoders_global);
    tox_av_ngc_acoders_global = NULL;

    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    dbg(9, "MID_PEERLIST:freeing mid_peerlist_global=%p", (void *)mid_peerlist_global);
    mid_free(mid_peerlist_global);
    mid_peerlist_global = NULL;
#endif
    /* MID_PEERLIST */

    // HINT: set pointers to NULL, and then really kill tox and toxav after that
    Tox *tox_global_copy = tox_global;
    ToxAV *tox_av_global_copy = tox_av_global;
    tox_av_global = NULL;
    tox_global = NULL;

    toxav_kill(tox_av_global_copy);
#ifdef TOX_HAVE_TOXUTIL
    tox_utils_kill(tox_global_copy);
#else
    tox_kill(tox_global_copy);
#endif

    pthread_mutex_destroy(&group_audio___mutex);

    dbg(9, "tox_kill ... READY");
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1kill(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    Java_com_zoffcc_applications_trifa_MainActivity_tox_1kill__real(env, thiz);
}

JNIEXPORT void JNICALL Java_com_zoffcc_applications_trifa_MainActivity_exit(JNIEnv *env, jobject thiz) __attribute__((noreturn));
JNIEXPORT void JNICALL Java_com_zoffcc_applications_trifa_MainActivity_exit(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    dbg(9, "Exit Program");
    exit(0);
}



JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1iteration_1interval(JNIEnv *env, jobject thiz)
{
    if(tox_global == NULL)
    {
        return (jlong)50;
    }
    //***// HINT: thats just too much output // TRACE_LOGGER();
    long long l = (long long)tox_iteration_interval(tox_global);
    // dbg(9, "tox_iteration_interval=%lld", (long long)l);
    return (jlong)(unsigned long long)l;
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1max_1message_1length(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    long long l = (long long)tox_max_message_length();
    return (jlong)(unsigned long long)l;
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1file_1id_1length(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    long long l = (long long)tox_file_id_length();
    return (jlong)(unsigned long long)l;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1max_1filename_1length(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    long long l = (long long)tox_max_filename_length();
    return (jlong)(unsigned long long)l;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1version_1major(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    long long l = (long long)tox_version_major();
    return (jlong)(unsigned long long)l;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1version_1minor(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    long long l = (long long)tox_version_minor();
    return (jlong)(unsigned long long)l;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1version_1patch(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    long long l = (long long)tox_version_patch();
    return (jlong)(unsigned long long)l;
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_jnictoxcore_1version(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
#if defined(__SANITIZE_ADDRESS__)
    return (*env)->NewStringUTF(env, global_version_asan_string);
#else
    return (*env)->NewStringUTF(env, global_version_string);
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_libavutil_1version(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    char libavutil_version_str[2000];
    CLEAR(libavutil_version_str);
    snprintf(libavutil_version_str, 1999, "%d.%d.%d", (int)LIBAVUTIL_VERSION_MAJOR, (int)LIBAVUTIL_VERSION_MINOR, (int)LIBAVUTIL_VERSION_MICRO);
    return (*env)->NewStringUTF(env, libavutil_version_str);
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_x264_1version(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    return (*env)->NewStringUTF(env, X264_VERSION);
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_libopus_1version(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    return (*env)->NewStringUTF(env, opus_get_version_string());
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_libsodium_1version(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    return (*env)->NewStringUTF(env, sodium_version_string());
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_libvpx_1version(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    return (*env)->NewStringUTF(env, vpx_codec_version_str());
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1util_1friend_1send_1msg_1receipt_1v2(JNIEnv *env,
        jobject thiz, jlong friend_number, jlong ts_sec,
        jobject msgid_buffer)
{
    TRACE_LOGGER();
#ifdef TOX_HAVE_TOXUTIL

    if(msgid_buffer == NULL)
    {
        return (jint)-3;
    }

    uint8_t *msgid_buffer_c = jni_direct_buffer(env, msgid_buffer, TOX_PUBLIC_KEY_SIZE);

    if((msgid_buffer_c == NULL) || (tox_global == NULL))
    {
        return (jint)-3;
    }

    bool res = tox_util_friend_send_msg_receipt_v2(tox_global,
               (uint32_t)friend_number, msgid_buffer_c, (uint32_t)ts_sec);

    if(res == true)
    {
        return (jint)0;
    }
    else
    {
        return (jint)1;
    }

#else
    return (jint)-99;
#endif
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1util_1friend_1resend_1message_1v2(JNIEnv *env,
        jobject thiz, jlong friend_number,
        jobject raw_message_buffer,
        jlong raw_msg_len)
{
    TRACE_LOGGER();
#ifdef TOX_HAVE_TOXUTIL

    if(raw_message_buffer == NULL)
    {
        return (jint)-2;
    }

    if(raw_msg_len < 1)
    {
        return (jint)-3;
    }

    long capacity = 0;
    uint8_t *raw_message_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, raw_message_buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, raw_message_buffer);

    if(capacity < raw_msg_len)
    {
        return (jint)-4;
    }

    TOX_ERR_FRIEND_SEND_MESSAGE error;
    bool res = tox_util_friend_resend_message_v2(tox_global, (uint32_t) friend_number,
               (const uint8_t *)raw_message_buffer_c,
               (const uint32_t)raw_msg_len,
               &error);

    if(res == false)
    {
        return (jint)-1;
    }
    else
    {
        return (jint)0;
    }

#else
    return (jint)-99;
#endif
}


/** -----XX-----SPLIT-02-----XX----- */

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1util_1friend_1send_1message_1v2(JNIEnv *env,
        jobject thiz, jlong friend_number, jint type, jlong ts_sec,
        jobject message, jlong length,
        jobject raw_message_back_buffer,
        jobject raw_msg_len_back,
        jobject msgid_back_buffer)
{
    TRACE_LOGGER();
#ifdef TOX_HAVE_TOXUTIL
    long capacity = 0;

    if(tox_global == NULL)
    {
        return (jlong)-9991;
    }

    if(raw_message_back_buffer == NULL)
    {
        return (jlong)-9991;
    }

    if(msgid_back_buffer == NULL)
    {
        return (jlong)-9991;
    }

    if(raw_msg_len_back == NULL)
    {
        return (jlong)-9991;
    }

    if(message == NULL)
    {
        return (jlong)-9991;
    }

    /* toxcore writes the raw message, its id and its length into these.
     * HINT: do not use TOX_MAX_FILETRANSFER_SIZE_MSGV2 here. That value is
     *       larger in toxcore than in the Java code. */
    const jlong longest_raw_message = (jlong)tox_messagev2_size(TOX_MESSAGEV2_MAX_TEXT_LENGTH,
                                      TOX_FILE_KIND_MESSAGEV2_SEND, 0);
    uint8_t *raw_message_back_buffer_c = jni_direct_buffer(env, raw_message_back_buffer,
                                         longest_raw_message);
    uint8_t *msgid_back_buffer_c = jni_direct_buffer(env, msgid_back_buffer, TOX_PUBLIC_KEY_SIZE);
    uint8_t *raw_msg_len_back_c_2 = jni_direct_buffer(env, raw_msg_len_back, 2);
    (void)capacity;

    if((raw_message_back_buffer_c == NULL) || (msgid_back_buffer_c == NULL) || (raw_msg_len_back_c_2 == NULL))
    {
        return (jlong)-9991;
    }

    uint32_t raw_msg_len_back_c;
    const char *message_str = NULL;
    // TODO: UTF-8
    message_str = (*env)->GetStringUTFChars(env, message, NULL);


#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)message);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");

    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");
    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)message, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    TOX_ERR_FRIEND_SEND_MESSAGE error;
    int64_t res = tox_util_friend_send_message_v2(tox_global, (uint32_t) friend_number,
                  (int)type, (uint32_t) ts_sec,
                  (const uint8_t *)pBytes, (size_t)plength,
                  (uint8_t *)raw_message_back_buffer_c, &raw_msg_len_back_c, (uint8_t *)msgid_back_buffer_c,
                  &error);
    (*env)->ReleaseStringUTFChars(env, message, message_str);
    // HINT: give number back as 2 bytes in ByteBuffer
    //       a bit hacky, but it works
    raw_msg_len_back_c_2[0] = (uint8_t)(raw_msg_len_back_c % 256); // low byte
    raw_msg_len_back_c_2[1] = (uint8_t)(raw_msg_len_back_c / 256); // high byte

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

#else

    TOX_ERR_FRIEND_SEND_MESSAGE error;
    int64_t res = tox_util_friend_send_message_v2(tox_global, (uint32_t) friend_number,
                  (int)type, (uint32_t) ts_sec,
                  (const uint8_t *)message_str, (size_t)strlen(message_str),
                  (uint8_t *)raw_message_back_buffer_c, &raw_msg_len_back_c, (uint8_t *)msgid_back_buffer_c,
                  &error);
    (*env)->ReleaseStringUTFChars(env, message, message_str);
    // HINT: give number back as 2 bytes in ByteBuffer
    //       a bit hacky, but it works
    raw_msg_len_back_c_2[0] = (uint8_t)(raw_msg_len_back_c % 256); // low byte
    raw_msg_len_back_c_2[1] = (uint8_t)(raw_msg_len_back_c / 256); // high byte

#endif

    if(res == -1)
    {
        // MSG V2 was used to send message
        if(error == 0)
        {
            // return OK
            return (jlong)-9999;
        }

        // otherwise give some error
        return (jlong)-9991;
    }

    if(error != 0)
    {
        if(error == TOX_ERR_FRIEND_SEND_MESSAGE_NULL)
        {
            dbg(9, "tox_util_friend_send_message_v2:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_NULL");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_FOUND)
        {
            dbg(9, "tox_util_friend_send_message_v2:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_CONNECTED)
        {
            dbg(9, "tox_util_friend_send_message_v2:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_CONNECTED");
            return (jlong)-3;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_SENDQ)
        {
            dbg(9, "tox_util_friend_send_message_v2:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_SENDQ");
            return (jlong)-4;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_TOO_LONG)
        {
            dbg(9, "tox_util_friend_send_message_v2:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_TOO_LONG");
            return (jlong)-5;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_EMPTY)
        {
            dbg(9, "tox_util_friend_send_message_v2:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_EMPTY");
            return (jlong)-6;
        }
        else
        {
            dbg(9, "tox_util_friend_send_message_v2:ERROR:%d", (int)error);
            return (jlong)-99;
        }
    }
    else
    {
        // dbg(9, "tox_util_friend_send_message_v2");
        return (jlong)res;
    }

#else
    return (jlong)-99;
#endif
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev3_1get_1new_1message_1id(JNIEnv *env, jobject thiz, jobject hash_buffer)
{
    TRACE_LOGGER();

    if(hash_buffer == NULL)
    {
        return -2;
    }

    uint8_t *hash_buffer_c = NULL;
    long capacity_hash = 0;
    hash_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, hash_buffer);
    capacity_hash = (*env)->GetDirectBufferCapacity(env, hash_buffer);

    if(capacity_hash < TOX_MSGV3_MSGID_LENGTH)
    {
        return -2;
    }

    // CRITICAL SECURITY FIX: Validate that the direct buffer address is not NULL.
    // GetDirectBufferAddress() can return NULL if the buffer is invalid or has been freed.
    // Without this check, passing NULL to tox_messagev3_get_new_message_id() would cause
    // a NULL pointer dereference, leading to a crash (Denial of Service vulnerability).
    if (hash_buffer_c == NULL) {
        return -2;  // Return error code for invalid buffer
    }

    bool res = tox_messagev3_get_new_message_id(hash_buffer_c);

    if(res != true)
    {
        return -1;
    }
    else
    {
        return 0;
    }
}



JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev3_1friend_1send_1message(JNIEnv *env, jobject thiz,
        jlong friend_number, jint type, jobject message, jobject hash_buffer, jlong timestamp)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    if((hash_buffer == NULL) || (message == NULL))
    {
        return -98;
    }

    uint8_t *hash_buffer_c = NULL;
    long capacity_hash = 0;
    hash_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, hash_buffer);
    capacity_hash = (*env)->GetDirectBufferCapacity(env, hash_buffer);

    if((hash_buffer_c == NULL) || (capacity_hash < TOX_MSGV3_MSGID_LENGTH))
    {
        return -98;
    }

    uint32_t timestamp_unix = (uint32_t)timestamp;
    uint32_t timestamp_unix_buf = 0;
    xnet_pack_u32((uint8_t *)&timestamp_unix_buf, timestamp_unix);

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)message);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");

    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");
    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)message, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    if (plength > TOX_MSGV3_MAX_MESSAGE_LENGTH)
    {
        (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
        (*env)->DeleteLocalRef(env, stringJbytes);
        dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_TOO_LONG:TOX_MSGV3_MAX_MESSAGE_LENGTH");
        return (jlong)-5;
    }

    uint8_t *message_str_v3 = (uint8_t *)calloc(1, (size_t)(plength + TOX_MSGV3_GUARD + TOX_MSGV3_MSGID_LENGTH + TOX_MSGV3_TIMESTAMP_LENGTH));
    if (!message_str_v3)
    {
        (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
        (*env)->DeleteLocalRef(env, stringJbytes);
        dbg(9, "tox_friend_send_message:ERROR:TOX_MSGV3:can not allocate buffer");
        return (jlong)-5;
    }

    uint8_t* position = message_str_v3;
    memcpy(position, pBytes, (size_t)(plength));
    position = position + plength;
    position = position + TOX_MSGV3_GUARD;
    memcpy(position, hash_buffer_c, (size_t)(TOX_MSGV3_MSGID_LENGTH));
    position = position + TOX_MSGV3_MSGID_LENGTH;
    memcpy(position, &timestamp_unix_buf, (size_t)(TOX_MSGV3_TIMESTAMP_LENGTH));

    size_t new_len = plength + TOX_MSGV3_GUARD + TOX_MSGV3_MSGID_LENGTH + TOX_MSGV3_TIMESTAMP_LENGTH;

    TOX_ERR_FRIEND_SEND_MESSAGE error;
    uint32_t res = tox_friend_send_message(tox_global, (uint32_t)friend_number, (int)type, (uint8_t *)message_str_v3,
                                           (size_t)new_len, &error);

    free(message_str_v3);

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

#else

    const char *message_str = NULL;
    // TODO: UTF-8
    message_str = (*env)->GetStringUTFChars(env, message, NULL);
    TOX_ERR_FRIEND_SEND_MESSAGE error;

    if (strlen(message_str) > TOX_MSGV3_MAX_MESSAGE_LENGTH)
    {
        (*env)->ReleaseStringUTFChars(env, message, message_str);
        dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_TOO_LONG:TOX_MSGV3_MAX_MESSAGE_LENGTH");
        return (jlong)-5;
    }

    uint8_t *message_str_v3 = (uint8_t *)calloc(1, (size_t)(strlen(message_str) + TOX_MSGV3_GUARD + TOX_MSGV3_MSGID_LENGTH + TOX_MSGV3_TIMESTAMP_LENGTH));
    if (!message_str_v3)
    {
        (*env)->ReleaseStringUTFChars(env, message, message_str);
        dbg(9, "tox_friend_send_message:ERROR:TOX_MSGV3:can not allocate buffer");
        return (jlong)-5;
    }

    uint8_t* position = message_str_v3;
    memcpy(position, message_str, (size_t)(strlen(message_str)));
    position = position + strlen(message_str);
    position = position + TOX_MSGV3_GUARD;
    memcpy(position, hash_buffer_c, (size_t)(TOX_MSGV3_MSGID_LENGTH));
    position = position + TOX_MSGV3_MSGID_LENGTH;
    memcpy(position, &timestamp_unix_buf, (size_t)(TOX_MSGV3_TIMESTAMP_LENGTH));

    size_t new_len = strlen(message_str) + TOX_MSGV3_GUARD + TOX_MSGV3_MSGID_LENGTH + TOX_MSGV3_TIMESTAMP_LENGTH;

    uint32_t res = tox_friend_send_message(tox_global, (uint32_t)friend_number, (int)type, (uint8_t *)message_str_v3,
                                           new_len, &error);

    free(message_str_v3);

#endif

    if(error != 0)
    {
        if(error == TOX_ERR_FRIEND_SEND_MESSAGE_NULL)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_NULL");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_FOUND)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_CONNECTED)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_CONNECTED");
            return (jlong)-3;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_SENDQ)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_SENDQ");
            return (jlong)-4;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_TOO_LONG)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_TOO_LONG");
            return (jlong)-5;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_EMPTY)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_EMPTY");
            return (jlong)-6;
        }
        else
        {
            dbg(9, "tox_friend_send_message:ERROR:%d", (int)error);
            return (jlong)-99;
        }
    }
    else
    {
        // dbg(9, "tox_friend_send_message");
        return (jlong)(unsigned long long)res;
    }
}



JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1send_1message(JNIEnv *env, jobject thiz,
        jlong friend_number, jint type, jobject message)
{
    TRACE_LOGGER();
    TOX_ERR_FRIEND_SEND_MESSAGE error;
    uint32_t res = 0;

    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    if(message == NULL)
    {
        return (jlong)-99;
    }

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)message);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");

    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");
    // MEDIUM SECURITY FIX: NewStringUTF can return NULL on out-of-memory.
    if(charsetName == NULL)
    {
        return (jlong)-98;
    }

    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)message, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    // MEDIUM SECURITY FIX: Validate message length before passing to toxcore.
    // The Tox protocol limits messages to TOX_MAX_MESSAGE_LENGTH.
    // Without this check, a malicious caller could pass an arbitrarily long
    // message string, which would be forwarded to toxcore.
    if(plength > TOX_MAX_MESSAGE_LENGTH)
    {
        (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
        (*env)->DeleteLocalRef(env, stringJbytes);
        return (jlong)-97;
    }

    res = tox_friend_send_message(tox_global, (uint32_t)friend_number, (int)type, (uint8_t *)pBytes,
                                  (size_t)plength, &error);
    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

#else

    const char *message_str = NULL;
    // TODO: UTF-8
    message_str = (*env)->GetStringUTFChars(env, message, NULL);

    // MEDIUM SECURITY FIX: GetStringUTFChars can return NULL on out-of-memory.
    if(message_str == NULL)
    {
        return (jlong)-98;
    }

    // MEDIUM SECURITY FIX: Validate message length before passing to toxcore.
    // The Tox protocol limits messages to TOX_MAX_MESSAGE_LENGTH.
    if(strlen(message_str) > TOX_MAX_MESSAGE_LENGTH)
    {
        (*env)->ReleaseStringUTFChars(env, message, message_str);
        return (jlong)-97;
    }

    res = tox_friend_send_message(tox_global, (uint32_t)friend_number, (int)type, (uint8_t *)message_str,
                                  (size_t)strlen(message_str), &error);
    (*env)->ReleaseStringUTFChars(env, message, message_str);

#endif

    if(error != 0)
    {
        if(error == TOX_ERR_FRIEND_SEND_MESSAGE_NULL)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_NULL");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_FOUND)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_CONNECTED)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_CONNECTED");
            return (jlong)-3;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_SENDQ)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_SENDQ");
            return (jlong)-4;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_TOO_LONG)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_TOO_LONG");
            return (jlong)-5;
        }
        else if(error == TOX_ERR_FRIEND_SEND_MESSAGE_EMPTY)
        {
            dbg(9, "tox_friend_send_message:ERROR:TOX_ERR_FRIEND_SEND_MESSAGE_EMPTY");
            return (jlong)-6;
        }
        else
        {
            dbg(9, "tox_friend_send_message:ERROR:%d", (int)error);
            return (jlong)-99;
        }
    }
    else
    {
        // dbg(9, "tox_friend_send_message");
        return (jlong)(unsigned long long)res;
    }
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1send_1lossless_1packet(JNIEnv *env, jobject thiz,
        jlong friend_number, jbyteArray data, jint data_length)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-9991;
    }

    if((data == NULL) || (data_length < 0))
    {
        return (jlong)-99;
    }

    jbyte *data2 = (*env)->GetByteArrayElements(env, data, 0);

    // CRITICAL SECURITY FIX: Validate that data_length does not exceed the actual Java array length.
    // Without this check, a malicious caller could pass a data_length larger than the array,
    // causing toxcore to read beyond the buffer boundary (Out-Of-Bounds Read vulnerability).
    jsize actual_array_length = (*env)->GetArrayLength(env, data);
    if (data_length > actual_array_length) {
        (*env)->ReleaseByteArrayElements(env, data, data2, JNI_ABORT);
        return (jlong)-99;  // Return error code for invalid length
    }

    TOX_ERR_FRIEND_CUSTOM_PACKET error;
    uint32_t res = tox_friend_send_lossless_packet(tox_global, (uint32_t)friend_number, (const uint8_t *)data2,
                   (size_t)data_length, &error);

    (*env)->ReleaseByteArrayElements(env, data, data2, JNI_ABORT); /* abort to not copy back contents */

    if(error != 0)
    {
        // dbg(9, "tox_friend_send_lossless_packet:ERROR:%d", (int)error);
        return (jlong)-99;
    }
    else
    {
        // dbg(9, "tox_friend_send_lossless_packet");
        return (jlong)(unsigned long long)res;
    }
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1add(JNIEnv *env, jobject thiz, jobject toxid_str,
        jobject message)
{
    TRACE_LOGGER();

    if(tox_global == NULL)
    {
        return (jlong)-3;
    }

    unsigned char public_key_bin[TOX_ADDRESS_SIZE];
    char *public_key_str2 = NULL;
    const char *s = NULL;
    const char *message_str = NULL;
    s = (*env)->GetStringUTFChars(env, toxid_str, NULL);
    // dbg(9, "add friend:s=%p", s);
    public_key_str2 = strdup(s);
    // dbg(9, "add friend:public_key_str2=%p", public_key_str2);
    // dbg(9, "add friend:TOX_PUBLIC_KEY_SIZE len=%d", (int)TOX_ADDRESS_SIZE);
    // dbg(9, "add friend:public_key_str2 len=%d", strlen(public_key_str2));
    message_str = (*env)->GetStringUTFChars(env, message, NULL);
    TOX_ERR_FRIEND_ADD error;

    // HIGH SECURITY FIX: Validate hex string length before conversion.
    // A Tox address must be exactly TOX_ADDRESS_SIZE * 2 hex characters (76 chars).
    // Without this check, a hex string that is too long will cause toxid_hex_to_bin()
    // to write beyond the public_key_bin buffer (buffer overflow vulnerability).
    // A string that is too short may result in incomplete or incorrect conversion.
    // Both cases can lead to memory corruption or adding the wrong friend.
    if(public_key_str2 == NULL || strlen(public_key_str2) != TOX_ADDRESS_SIZE * 2)
    {
        if(public_key_str2)
        {
            free(public_key_str2);
        }
        (*env)->ReleaseStringUTFChars(env, message, message_str);
        (*env)->ReleaseStringUTFChars(env, toxid_str, s);
        return (jlong)-4;  // Return error code for invalid Tox ID length
    }

    toxid_hex_to_bin(public_key_bin, public_key_str2);
    // dbg(9, "add friend:public_key_bin=%p", public_key_bin);
    // dbg(9, "add friend:public_key_bin len=%d", strlen(public_key_bin));
    // dbg(9, "add friend:message_str=%p", message_str);
    uint32_t friendnum = tox_friend_add(tox_global, (uint8_t *)public_key_bin, (uint8_t *)message_str,
                                        (size_t)strlen(message_str), &error);

    if(public_key_str2)
    {
        free(public_key_str2);
    }

    (*env)->ReleaseStringUTFChars(env, message, message_str);
    (*env)->ReleaseStringUTFChars(env, toxid_str, s);

    if(error != 0)
    {
        if(error == TOX_ERR_FRIEND_ADD_ALREADY_SENT)
        {
            dbg(9, "add friend:ERROR:TOX_ERR_FRIEND_ADD_ALREADY_SENT");
            return (jlong)-1;
        }
        else
        {
            dbg(9, "add friend:ERROR:%d", (int)error);
            return (jlong)-2;
        }
    }
    else
    {
        dbg(9, "add friend");
        return (jlong)(unsigned long long)friendnum;
    }
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1add_1norequest(JNIEnv *env, jobject thiz,
        jobject public_key_str)
{
    TRACE_LOGGER();

    // MEDIUM SECURITY FIX: Check tox_global before using it.
    // Without this check, calling tox_friend_add_norequest() with a NULL tox_global
    // pointer would cause a NULL pointer dereference crash inside toxcore.
    if(tox_global == NULL)
    {
        return (jlong)-3;
    }

    unsigned char public_key_bin[TOX_PUBLIC_KEY_SIZE];
    char *public_key_str2 = NULL;
    const char *s = NULL;
    s = (*env)->GetStringUTFChars(env, public_key_str, NULL);

    // HIGH SECURITY FIX: GetStringUTFChars can return NULL on out-of-memory
    // or if the string cannot be converted. Without this check, passing NULL
    // to strdup() is undefined behavior (crashes on glibc with SIGSEGV),
    // and later strlen(public_key_str2) would also crash.
    if(s == NULL)
    {
        return (jlong)-2;
    }

    public_key_str2 = strdup(s);
    (*env)->ReleaseStringUTFChars(env, public_key_str, s);

    // HIGH SECURITY FIX: Validate hex string length before conversion.
    // A Tox public key must be exactly TOX_PUBLIC_KEY_SIZE * 2 hex characters (64 chars).
    // Without this check, a hex string that is too long will cause toxpk_hex_to_bin()
    // to write beyond the public_key_bin buffer (buffer overflow vulnerability).
    // A string that is too short may result in incomplete or incorrect conversion.
    // Both cases can lead to memory corruption or adding the wrong friend.
    // Also check strdup() result - it can return NULL on OOM.
    if(public_key_str2 == NULL || strlen(public_key_str2) != TOX_PUBLIC_KEY_SIZE * 2)
    {
        if(public_key_str2)
        {
            free(public_key_str2);
        }
        return (jlong)-1;
    }

    toxpk_hex_to_bin(public_key_bin, public_key_str2);
    uint32_t friendnum = tox_friend_add_norequest(tox_global, (uint8_t *)public_key_bin, NULL);

    if(public_key_str2)
    {
        free(public_key_str2);
    }

    dbg(9, "add friend norequest");
    return (jlong)(unsigned long long)friendnum;
}



JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1set_1name(JNIEnv *env, jobject thiz, jobject name)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)-1;
    }

    if(name == NULL)
    {
        return (jint)-1;
    }

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)name);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");

    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");

    // MEDIUM SECURITY FIX: NewStringUTF can return NULL on out-of-memory.
    // Without this check, passing NULL to CallObjectMethod would cause
    // undefined behavior or a crash.
    if(charsetName == NULL)
    {
        return (jint)-3;
    }

    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)name, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    // MEDIUM SECURITY FIX: Validate name length before passing to toxcore.
    // The Tox protocol limits names to TOX_MAX_NAME_LENGTH (128 bytes).
    // Without this check, a malicious caller could pass an arbitrarily long
    // name string, which would be forwarded to toxcore. While toxcore may
    // reject it internally, passing oversized data wastes resources and
    // could expose the system to edge cases or future vulnerabilities in
    // the toxcore name handling path.
    if(plength > TOX_MAX_NAME_LENGTH)
    {
        (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
        (*env)->DeleteLocalRef(env, stringJbytes);
        return (jint)-2;
    }

    TOX_ERR_SET_INFO error;
    bool res = tox_self_set_name(tox_global, (uint8_t *)pBytes, (size_t)plength, &error);

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

    return (jint)res;

#else

    const char *s = NULL;
    // TODO: UTF-8
    s = (*env)->GetStringUTFChars(env, name, NULL);

    // MEDIUM SECURITY FIX: GetStringUTFChars can return NULL on out-of-memory.
    // Without this check, passing NULL to strlen() would cause undefined
    // behavior (crash), and ReleaseStringUTFChars with NULL is also invalid.
    if(s == NULL)
    {
        return (jint)-4;
    }

    // MEDIUM SECURITY FIX: Validate name length before passing to toxcore.
    // The Tox protocol limits names to TOX_MAX_NAME_LENGTH (128 bytes).
    // Without this check, a malicious caller could pass an arbitrarily long
    // name string, which would be forwarded to toxcore.
    if(strlen(s) > TOX_MAX_NAME_LENGTH)
    {
        (*env)->ReleaseStringUTFChars(env, name, s);
        return (jint)-2;
    }

    TOX_ERR_SET_INFO error;
    bool res = tox_self_set_name(tox_global, (uint8_t *)s, (size_t)strlen(s), &error);
    (*env)->ReleaseStringUTFChars(env, name, s);
    return (jint)res;

#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1set_1status_1message(JNIEnv *env, jobject thiz, jobject status_message)
{
    TRACE_LOGGER();
    if (tox_global == NULL) return (jint)-1;

    size_t len = 0;
    jint err = 0;
    
    // 1. Get the safely converted Standard UTF-8 string
    uint8_t* data = jni_get_utf8_safe(env, (jstring)status_message, TOX_MAX_STATUS_MESSAGE_LENGTH, &len, &err);
    
    if (data == NULL) {
        return -1;
    }

    // 2. Pass to Toxcore
    TOX_ERR_SET_INFO error;
    bool res = tox_self_set_status_message(tox_global, data, len, &error);

    // 3. Clean up and return
    free(data);
    return (jint)res;
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1set_1status(JNIEnv *env, jobject thiz, jint status)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return;
    }

    tox_self_set_status(tox_global, (TOX_USER_STATUS)status);
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1set_1typing(JNIEnv *env, jobject thiz, jlong friend_number,
        jint typing)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)-1;
    }

    TOX_ERR_SET_TYPING error;
    bool res = tox_self_set_typing(tox_global, (uint32_t)friend_number, (bool)typing, &error);
    return (jint)res;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1get_1connection_1status(JNIEnv *env, jobject thiz,
        jlong friend_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)TOX_CONNECTION_NONE;
    }

    TOX_ERR_FRIEND_QUERY error;
    TOX_CONNECTION res = tox_friend_get_connection_status(tox_global, (uint32_t)friend_number, &error);
    return (jint)res;
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1get_1connection_1ip(JNIEnv *env, jobject thiz,
        jlong friend_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return NULL;
    }

/*
    const int ipv6_strlen_max = 39;
    const int port_strlen_max = 5;
    const int space_char_strlen_max = 1;
    const int max_tcp_relays_per_friend = 6;
    const int max_length = ((ipv6_strlen_max + space_char_strlen_max + port_strlen_max + 2) * max_tcp_relays_per_friend) + 10;
*/
// compiler hates humanity, so its a define now. silly.
#define IP_STR_MAX_STR_LEN (((39 + 1 + 5 + 2) * 6) + 10)
    char ip_str[IP_STR_MAX_STR_LEN + 1];
    CLEAR(ip_str);
    tox_friend_get_connection_ip(tox_global, (uint32_t)friend_number, (uint8_t *)ip_str);
    jstring js1 = c_safe_string_from_java((char *)ip_str, IP_STR_MAX_STR_LEN);
    return js1;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1friend_1delete(JNIEnv *env, jobject thiz, jlong friend_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)false;
    }

    TOX_ERR_FRIEND_DELETE error;
#ifdef TOX_HAVE_TOXUTIL
    bool res = tox_utils_friend_delete(tox_global, (uint32_t)friend_number, &error);
    return (jint)res;
#else
    bool res = tox_friend_delete(tox_global, (uint32_t)friend_number, &error);
    return (jint)res;
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1name(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return NULL;
    }
    size_t length = tox_self_get_name_size(tox_global);

    // HIGH SECURITY FIX: Reject the operation if the name size exceeds TOX_MAX_NAME_LENGTH.
    // tox_self_get_name_size() returns the size of the name stored in toxcore.
    // Under normal conditions this is at most TOX_MAX_NAME_LENGTH (128 bytes), but if the
    // toxcore state is corrupted or a future bug causes it to return an excessively large
    // value, the VLA "char name[length + 1]" would allocate a massive buffer on the stack,
    // causing stack exhaustion and a crash. If length is SIZE_MAX, then "length + 1" wraps
    // to 0, creating a zero-length VLA which is undefined behavior in C.
    // We must reject the operation entirely rather than trying to truncate, because
    // tox_self_get_name() will write the full name into the buffer, and truncating the
    // length would cause a buffer overflow.
    if(length > TOX_MAX_NAME_LENGTH)
    {
        return NULL;
    }

    char name[length + 1];
    CLEAR(name);
    // dbg(9, "name len=%d", (int)length);
    tox_self_get_name(tox_global, (uint8_t *)name);
    // dbg(9, "name=%s", (char *)name);
    // return (*env)->NewStringUTF(env, (uint8_t *)name);
    jstring js1 = c_safe_string_from_java((char *)name, length);
    return js1;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1name_1size(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)0;
    }

    long long l = (long long)tox_self_get_name_size(tox_global);
    return (jlong)(unsigned long long)l;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1status_1message_1size(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)0;
    }
    long long l = (long long)tox_self_get_status_message_size(tox_global);
    return (jlong)(unsigned long long)l;
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1status_1message(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if (tox_global == NULL) {
        return NULL;
    }
    size_t length = tox_self_get_status_message_size(tox_global);

    // HIGH SECURITY FIX: Reject the operation if the status message size exceeds TOX_MAX_STATUS_MESSAGE_LENGTH.
    // tox_self_get_status_message_size() returns the size of the status message stored in toxcore.
    // Under normal conditions this is at most TOX_MAX_STATUS_MESSAGE_LENGTH (1007 bytes), but if the
    // toxcore state is corrupted or a future bug causes it to return an excessively large value,
    // the VLA "char message[length + 1]" would allocate a massive buffer on the stack, causing
    // stack exhaustion and a crash. If length is SIZE_MAX, then "length + 1" wraps to 0, creating
    // a zero-length VLA which is undefined behavior in C.
    // We must reject the operation entirely rather than trying to truncate, because
    // tox_self_get_status_message() will write the full message into the buffer, and truncating
    // the length would cause a buffer overflow.
    if(length > TOX_MAX_STATUS_MESSAGE_LENGTH)
    {
        return NULL;
    }

    char message[length + 1];
    CLEAR(message);
    tox_self_get_status_message(tox_global, (uint8_t *)message);
    jstring js1 = c_safe_string_from_java((char *)message, length);
    return js1;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1file_1control(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong file_number, jint control)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)-1;
    }
    TOX_ERR_FILE_CONTROL error;
    bool res = tox_file_control(tox_global, (uint32_t)friend_number, (uint32_t)file_number, (TOX_FILE_CONTROL)control,
                                &error);

    if(res == true)
    {
        return (jint)0;
    }
    else
    {
        return (jint)-1;
    }
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1hash(JNIEnv *env, jobject thiz, jobject hash_buffer,
        jobject data_buffer, jlong data_length)
{
    TRACE_LOGGER();
    uint8_t *hash_buffer_c = NULL;
    long capacity_hash = 0;
    uint8_t *data_buffer_c = NULL;
    long capacity_data = 0;

    if(hash_buffer == NULL)
    {
        return -2;
    }

    hash_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, hash_buffer);
    capacity_hash = (*env)->GetDirectBufferCapacity(env, hash_buffer);

    if(capacity_hash < TOX_HASH_LENGTH)
    {
        return -2;
    }

    if(data_buffer != NULL)
    {
        data_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, data_buffer);
        capacity_data = (*env)->GetDirectBufferCapacity(env, data_buffer);
    }

    if((data_length < 0) || (capacity_data < data_length))
    {
        return -3;
    }

    bool res = tox_hash(hash_buffer_c, data_buffer_c, (size_t)data_length);

    if(res != true)
    {
        return -1;
    }
    else
    {
        return 0;
    }
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1file_1seek(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong file_number, jlong position)
{
    TRACE_LOGGER();
    if (tox_global == NULL) {
        return -98;
    }
    TOX_ERR_FILE_SEEK error;
    bool res = tox_file_seek(tox_global, (uint32_t)friend_number, (uint32_t)file_number, (uint64_t)position, &error);

    if(res != true)
    {
        if(error == TOX_ERR_FILE_SEEK_FRIEND_NOT_FOUND)
        {
            dbg(9, "tox_file_seek:ERROR:TOX_ERR_FILE_SEEK_FRIEND_NOT_FOUND");
            return (jint)-1;
        }
        else if(error == TOX_ERR_FILE_SEEK_FRIEND_NOT_CONNECTED)
        {
            dbg(9, "tox_file_seek:ERROR:TOX_ERR_FILE_SEEK_FRIEND_NOT_CONNECTED");
            return (jint)-2;
        }
        else if(error == TOX_ERR_FILE_SEEK_NOT_FOUND)
        {
            dbg(9, "tox_file_seek:ERROR:TOX_ERR_FILE_SEEK_NOT_FOUND");
            return (jint)-3;
        }
        else if(error == TOX_ERR_FILE_SEEK_DENIED)
        {
            dbg(9, "tox_file_seek:ERROR:TOX_ERR_FILE_SEEK_DENIED");
            return (jint)-4;
        }
        else if(error == TOX_ERR_FILE_SEEK_INVALID_POSITION)
        {
            dbg(9, "tox_file_seek:ERROR:TOX_ERR_FILE_SEEK_INVALID_POSITION");
            return (jint)-5;
        }
        else if(error == TOX_ERR_FILE_SEEK_SENDQ)
        {
            dbg(9, "tox_file_seek:ERROR:TOX_ERR_FILE_SEEK_SENDQ");
            return (jint)-6;
        }
        else
        {
            dbg(9, "tox_file_seek:ERROR:%d", (int)error);
            return (jint)-99;
        }
    }
    else
    {
        // dbg(9, "tox_file_seek");
        return (jint)res;
    }
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1file_1get_1file_1id(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong file_number, jobject file_id_buffer)
{
    TRACE_LOGGER();
    if (tox_global == NULL) {
        return -4;
    }
    uint8_t *file_id_buffer_c = NULL;
    long capacity = 0;

    if(file_id_buffer == NULL)
    {
        return -3;
    }

    file_id_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, file_id_buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, file_id_buffer);

    if(capacity < TOX_FILE_ID_LENGTH)
    {
        return -2;
    }

    TOX_ERR_FILE_GET error;
    bool res = tox_file_get_file_id(tox_global, (uint32_t)friend_number, (uint32_t)file_number, file_id_buffer_c, &error);

    if(res != true)
    {
        return -1;
    }
    else
    {
        return 0;
    }
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1file_1sending_1active(JNIEnv *env, jobject thiz, jlong friend_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return -1;
    }

    return (jlong)0; //**NEW**// tox_file_sending_active(tox_global, (uint32_t)friend_number);
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1file_1receiving_1active(JNIEnv *env, jobject thiz, jlong friend_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return -1;
    }

    return (jlong)0; //**NEW**// tox_file_receiving_active(tox_global, (uint32_t)friend_number);
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1file_1send(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong kind, jlong file_size, jobject file_id_buffer, jstring file_name, jlong filename_length)
{
    TRACE_LOGGER();
    if (tox_global == NULL) {
        return -23;
    }
    uint8_t *file_id_buffer_c = NULL;
    long capacity = 0;

    // TODO: this can be NULL !! -- fix me --
    if(file_id_buffer == NULL)
    {
        return -21;
    }

    // TODO: this can be NULL !! -- fix me --
    file_id_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, file_id_buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, file_id_buffer);

    if(capacity < TOX_FILE_ID_LENGTH)
    {
        return -22;
    }

    const char *filename_str = NULL;
    filename_str = (*env)->GetStringUTFChars(env, file_name, NULL);
    TOX_ERR_FILE_SEND error;
    uint32_t res = tox_file_send(tox_global, (uint32_t)friend_number, (uint32_t)kind, (uint64_t)file_size, file_id_buffer_c,
                                 (uint8_t *)filename_str, (size_t)filename_length, &error);
    (*env)->ReleaseStringUTFChars(env, file_name, filename_str);

    if(error == TOX_ERR_FILE_SEND_NULL)
    {
        dbg(0, "tox_file_send:TOX_ERR_FILE_SEND_NULL");
        return (jlong)-1;
    }
    else if(error == TOX_ERR_FILE_SEND_FRIEND_NOT_FOUND)
    {
        dbg(0, "tox_file_send:TOX_ERR_FILE_SEND_FRIEND_NOT_FOUND");
        return (jlong)-2;
    }
    else if(error == TOX_ERR_FILE_SEND_FRIEND_NOT_CONNECTED)
    {
        dbg(0, "tox_file_send:TOX_ERR_FILE_SEND_FRIEND_NOT_CONNECTED");
        return (jlong)-3;
    }
    else if(error == TOX_ERR_FILE_SEND_NAME_TOO_LONG)
    {
        dbg(0, "tox_file_send:TOX_ERR_FILE_SEND_NAME_TOO_LONG");
        return (jlong)-4;
    }
    else if(error == TOX_ERR_FILE_SEND_TOO_MANY)
    {
        dbg(0, "tox_file_send:TOX_ERR_FILE_SEND_TOO_MANY");
        return (jlong)-5;
    }
    else
    {
        return (jlong)res;
    }
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1file_1send_1chunk(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong file_number, jlong position, jobject data_buffer, jlong data_length)
{
    TRACE_LOGGER();
    if (tox_global == NULL) {
        return -24;
    }
    uint8_t *data_buffer_c = NULL;
    long capacity = 0;

    if(data_buffer == NULL)
    {
        return -21;
    }

    data_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, data_buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, data_buffer);

    // CRITICAL SECURITY FIX #1: Validate that GetDirectBufferAddress() returned a non-NULL pointer.
    // GetDirectBufferAddress() can return NULL even when data_buffer itself is non-NULL, for example
    // if the DirectByteBuffer was freed, is invalid, or the JVM failed to map it.
    // Without this check, passing NULL as data_buffer_c to tox_file_send_chunk() would cause a
    // NULL pointer dereference inside toxcore, leading to an application crash (DoS vulnerability).
    if(data_buffer_c == NULL)
    {
        return -22;
    }

    // CRITICAL SECURITY FIX #2: Validate that data_length does not exceed the buffer capacity.
    // data_length comes from Java as a jlong parameter. Without this check, a malicious caller
    // could pass a data_length larger than the actual buffer capacity, causing toxcore to read
    // beyond the buffer boundary (Out-Of-Bounds Read vulnerability).
    // This could lead to information disclosure (reading heap memory) or application crashes.
    // Note: data_length is jlong (signed), so also reject negative values.
    if(data_length < 0 || data_length > (jlong)capacity)
    {
        return -23;
    }

    TOX_ERR_FILE_SEND_CHUNK error;
    bool res = tox_file_send_chunk(tox_global, (uint32_t)friend_number, (uint32_t)file_number, (uint64_t)position,
                                   data_buffer_c,
                                   (size_t)data_length, &error);

    if(res != true)
    {
        if(error == TOX_ERR_FILE_SEND_CHUNK_NULL)
        {
            dbg(0, "tox_file_send_chunk:TOX_ERR_FILE_SEND_CHUNK_NULL");
            return (jint)-1;
        }
        else if(error == TOX_ERR_FILE_SEND_CHUNK_FRIEND_NOT_FOUND)
        {
            dbg(0, "tox_file_send_chunk:TOX_ERR_FILE_SEND_CHUNK_FRIEND_NOT_FOUND");
            return (jint)-2;
        }
        else if(error == TOX_ERR_FILE_SEND_CHUNK_FRIEND_NOT_CONNECTED)
        {
            dbg(0, "tox_file_send_chunk:TOX_ERR_FILE_SEND_CHUNK_FRIEND_NOT_CONNECTED");
            return (jint)-3;
        }
        else if(error == TOX_ERR_FILE_SEND_CHUNK_NOT_FOUND)
        {
            dbg(0, "tox_file_send_chunk:TOX_ERR_FILE_SEND_CHUNK_NOT_FOUND");
            return (jint)-4;
        }
        else if(error == TOX_ERR_FILE_SEND_CHUNK_NOT_TRANSFERRING)
        {
            dbg(0, "tox_file_send_chunk:TOX_ERR_FILE_SEND_CHUNK_NOT_TRANSFERRING");
            return (jint)-5;
        }
        else if(error == TOX_ERR_FILE_SEND_CHUNK_INVALID_LENGTH)
        {
            dbg(0, "tox_file_send_chunk:TOX_ERR_FILE_SEND_CHUNK_INVALID_LENGTH");
            return (jint)-6;
        }
        else if(error == TOX_ERR_FILE_SEND_CHUNK_SENDQ)
        {
            dbg(0, "tox_file_send_chunk:TOX_ERR_FILE_SEND_CHUNK_SENDQ");
            return (jint)-7;
        }
        else if(error == TOX_ERR_FILE_SEND_CHUNK_WRONG_POSITION)
        {
            dbg(0, "tox_file_send_chunk:TOX_ERR_FILE_SEND_CHUNK_WRONG_POSITION");
            return (jint)-8;
        }
        else
        {
            return (jint)-99;
        }
    }

    return (jint)0;
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1set_1nospam(JNIEnv *env, jobject thiz, jlong nospam)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return;
    }

    tox_self_set_nospam(tox_global, (uint32_t)nospam);
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1self_1get_1nospam(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return -1;
    }

    uint32_t nospam = tox_self_get_nospam(tox_global);
    return (jlong)nospam;
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1set_1do_1not_1sync_1av(JNIEnv *env, jobject thiz, jint do_not_sync_av)
{
    TRACE_LOGGER();
    if (do_not_sync_av == 1)
    {
        tox_set_do_not_sync_av(true);
    }
    else
    {
        tox_set_do_not_sync_av(false);
    }
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1set_1onion_1active(JNIEnv *env, jobject thiz, jint active)
{
    TRACE_LOGGER();
    if (active == 1)
    {
        tox_set_onion_active(true);
    }
    else
    {
        tox_set_onion_active(false);
    }
}

// -----------------------
// TODO
// -----------------------
/*
void tox_self_get_public_key(const Tox *tox, uint8_t *public_key);
void tox_self_get_secret_key(const Tox *tox, uint8_t *secret_key);
bool tox_friend_exists(const Tox *tox, uint32_t friend_number);
uint64_t tox_friend_get_last_online(const Tox *tox, uint32_t friend_number, TOX_ERR_FRIEND_GET_LAST_ONLINE *error);
TOX_USER_STATUS tox_friend_get_status(const Tox *tox, uint32_t friend_number, TOX_ERR_FRIEND_QUERY *error);
*/
// -----------------------
// TODO
// -----------------------








/*
 * ------------------------------------------------------------
 * ----------------- MessageV2 --------------------------------
 * ------------------------------------------------------------
 */
#ifdef TOX_MESSAGE_V2_ACTIVE

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1size(JNIEnv *env, jobject thiz, jlong text_length,
        jlong type, jlong alter_type)
{
    TRACE_LOGGER();
    uint32_t tox_msg_size = tox_messagev2_size((uint32_t)text_length, (uint32_t)type, (uint32_t)alter_type);
    return (jlong)tox_msg_size;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1wrap(JNIEnv *env, jobject thiz,
        jlong text_length, jlong type,
        jlong alter_type,
        jobject message_text_buffer, jlong ts_sec,
        jlong ts_ms, jobject raw_message_buffer,
        jobject msgid_buffer)
{
    TRACE_LOGGER();
    if(message_text_buffer == NULL)
    {
        return -1;
    }

    if(raw_message_buffer == NULL)
    {
        return -2;
    }

    if(msgid_buffer == NULL)
    {
        return -3;
    }

    // dbg(0, "tox_messagev2_wrap:001");
    if((text_length < 0) || (text_length > TOX_MESSAGEV2_MAX_TEXT_LENGTH))
    {
        return -4;
    }

    uint8_t *message_text_buffer_c = jni_direct_buffer(env, message_text_buffer, text_length);
    // dbg(0, "tox_messagev2_wrap:002");
    // long message_text_buffer_capacity = (*env)->GetDirectBufferCapacity(env, message_text_buffer);
    // dbg(0, "tox_messagev2_wrap:00");
    uint8_t *raw_message_buffer_c = jni_direct_buffer(env, raw_message_buffer,
                                    (jlong)tox_messagev2_size((uint32_t)text_length, (uint32_t)type, (uint32_t)alter_type));
    // dbg(0, "tox_messagev2_wrap:003");
    // long raw_message_buffer_capacity = (*env)->GetDirectBufferCapacity(env, raw_message_buffer);
    // dbg(0, "tox_messagev2_wrap:004");
    uint8_t *msgid_buffer_c = jni_direct_buffer(env, msgid_buffer, TOX_PUBLIC_KEY_SIZE);
    // dbg(0, "tox_messagev2_wrap:005");
    // long msgid_buffer_capacity = (*env)->GetDirectBufferCapacity(env, msgid_buffer);
    // dbg(0, "tox_messagev2_wrap:006");
    // dbg(0, "tox_messagev2_wrap:007");
    if((message_text_buffer_c == NULL) || (raw_message_buffer_c == NULL) || (msgid_buffer_c == NULL))
    {
        return -4;
    }

    bool res = tox_messagev2_wrap((uint32_t)text_length, (uint32_t)type,
                                  (uint32_t)alter_type, message_text_buffer_c, (uint32_t)ts_sec,
                                  (uint16_t)ts_ms, raw_message_buffer_c, msgid_buffer_c);
    // dbg(0, "tox_messagev2_wrap:008");

    if(res == true)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1get_1sync_1message_1pubkey(JNIEnv *env, jobject thiz,
        jobject raw_message_buffer)
{
    TRACE_LOGGER();
    if(raw_message_buffer == NULL)
    {
        return (jstring)NULL;
    }

    jstring result = NULL;
    uint8_t *raw_message_buffer_c = jni_direct_buffer(env, raw_message_buffer, TOX_MESSAGEV2_MAX_HEADER_SIZE);

    if(raw_message_buffer_c == NULL)
    {
        return (jstring)NULL;
    }

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    uint8_t public_key[TOX_PUBLIC_KEY_SIZE];
    bool res = tox_messagev2_get_sync_message_pubkey(raw_message_buffer_c, public_key);

    if(res == false)
    {
        result = (*env)->NewStringUTF(env, "-1"); // C style string to Java String
    }
    else
    {
        char tox_pk_hex[TOX_PUBLIC_KEY_SIZE*2 + 1];
        CLEAR(tox_pk_hex);
        toxpk_bin_to_hex(public_key, tox_pk_hex);
        tox_pk_hex[TOX_PUBLIC_KEY_SIZE * 2] = '\0'; // fix to correct size of public key
        result = (*env)->NewStringUTF(env, tox_pk_hex); // C style string to Java String
    }

    return result;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1get_1sync_1message_1type(JNIEnv *env, jobject thiz,
        jobject raw_message_buffer)
{
    TRACE_LOGGER();
    if(raw_message_buffer == NULL)
    {
        return (jlong)-1;
    }

    uint8_t *raw_message_buffer_c = jni_direct_buffer(env, raw_message_buffer, TOX_MESSAGEV2_MAX_HEADER_SIZE);

    if(raw_message_buffer_c == NULL)
    {
        return (jlong)-1;
    }

    if(tox_global == NULL)
    {
        return (jlong)-2;
    }

    uint32_t result = tox_messagev2_get_sync_message_type(raw_message_buffer_c);

    if(result == UINT32_MAX)
    {
        return (jlong)-3;
    }
    else
    {
        return (jlong)result;
    }
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1get_1message_1id(JNIEnv *env, jobject thiz,
        jobject raw_message_buffer, jobject msgid_buffer)
{
    TRACE_LOGGER();
    if(raw_message_buffer == NULL)
    {
        return -1;
    }

    if(msgid_buffer == NULL)
    {
        return -2;
    }

    uint8_t *raw_message_buffer_c = jni_direct_buffer(env, raw_message_buffer, TOX_PUBLIC_KEY_SIZE);
    uint8_t *msgid_buffer_c = jni_direct_buffer(env, msgid_buffer, TOX_PUBLIC_KEY_SIZE);

    if((raw_message_buffer_c == NULL) || (msgid_buffer_c == NULL))
    {
        return -3;
    }

    bool res = tox_messagev2_get_message_id(raw_message_buffer_c, msgid_buffer_c);

    if(res == true)
    {
        return 0;
    }
    else
    {
        return 1;
    }
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1get_1ts_1sec(JNIEnv *env, jobject thiz,
        jobject raw_message_buffer)
{
    TRACE_LOGGER();
    if(raw_message_buffer == NULL)
    {
        return -1;
    }

    uint8_t *raw_message_buffer_c = jni_direct_buffer(env, raw_message_buffer, TOX_PUBLIC_KEY_SIZE + 4 + 2);

    if(raw_message_buffer_c == NULL)
    {
        return -1;
    }

    uint32_t res = tox_messagev2_get_ts_sec(raw_message_buffer_c);
    return (jlong)res;
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1get_1ts_1ms(JNIEnv *env, jobject thiz,
        jobject raw_message_buffer)
{
    TRACE_LOGGER();
    if(raw_message_buffer == NULL)
    {
        return -1;
    }

    uint8_t *raw_message_buffer_c = jni_direct_buffer(env, raw_message_buffer, TOX_PUBLIC_KEY_SIZE + 4 + 2);

    if(raw_message_buffer_c == NULL)
    {
        return -1;
    }

    uint16_t res = tox_messagev2_get_ts_ms(raw_message_buffer_c);
    return (jlong)res;
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1get_1message_1text(JNIEnv *env, jobject thiz,
        jobject raw_message_buffer, jlong raw_message_len,
        jint is_alter_msg,
        jlong alter_type,
        jobject message_text_buffer)
{
    TRACE_LOGGER();
    if(message_text_buffer == NULL)
    {
        return -1;
    }

    if(raw_message_buffer == NULL)
    {
        return -2;
    }

    uint32_t text_length = 0;
    /* the text is a part of the raw message, so it is never longer than that */
    if((raw_message_len < 1) || (raw_message_len > TOX_MAX_FILETRANSFER_SIZE_MSGV2))
    {
        return -3;
    }

    uint8_t *message_text_buffer_c = jni_direct_buffer(env, message_text_buffer, raw_message_len);
    uint8_t *raw_message_buffer_c = jni_direct_buffer(env, raw_message_buffer, raw_message_len);

    if((message_text_buffer_c == NULL) || (raw_message_buffer_c == NULL))
    {
        return -3;
    }

    bool res = tox_messagev2_get_message_text(raw_message_buffer_c, (uint32_t)raw_message_len,
               (bool)is_alter_msg,
               (uint32_t)alter_type, message_text_buffer_c,
               &text_length);

    if(res == true)
    {
        return (long)text_length;
    }
    else
    {
        return -3;
    }
}


/*
 * MessageV2 corrections: a new text for a message that was sent before.
 *
 * HINT: texts are given as UTF-8 bytes in a ByteBuffer and not as a String.
 *       So this is the same code for Android and for the desktop.
 */

/*
 * Gives the bytes of a raw correction, or NULL if the buffer from Java is too
 * small or if this can not be a correction with at least 1 byte of text.
 */
static uint8_t *jni_raw_correction(JNIEnv *env, jobject raw_message_buffer, jlong raw_message_len)
{
    const jlong shortest = (jlong)tox_messagev2_size(1, TOX_FILE_KIND_MESSAGEV2_ALTER,
                           TOX_MESSAGEV2_ALTER_TYPE_CORRECT);
    const jlong longest = (jlong)tox_messagev2_size(TOX_MESSAGEV2_MAX_TEXT_LENGTH, TOX_FILE_KIND_MESSAGEV2_ALTER,
                          TOX_MESSAGEV2_ALTER_TYPE_CORRECT);

    if((raw_message_len < shortest) || (raw_message_len > longest))
    {
        return NULL;
    }

    return jni_direct_buffer(env, raw_message_buffer, raw_message_len);
}

/*
 * Makes the raw message for a correction.
 *
 * alter_id_buffer:    the id (hash) of the message to correct
 * raw_message_buffer: the raw message is written here. It needs space for
 *                     tox_messagev2_size(text_length, TOX_FILE_KIND_MESSAGEV2_ALTER, 1) bytes
 * msgid_buffer:       the id (hash) of the correction itself is written here
 *
 * returns the length of the raw message in bytes, or a negative number on any error
 */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1correct_1wrap(JNIEnv *env, jobject thiz,
        jobject message_text_buffer, jlong text_length,
        jobject alter_id_buffer, jlong ts_sec, jlong ts_ms,
        jobject raw_message_buffer, jobject msgid_buffer)
{
    TRACE_LOGGER();

    if((text_length < 1) || (text_length > TOX_MESSAGEV2_MAX_TEXT_LENGTH))
    {
        return (jlong)-1;
    }

    if((ts_sec < 0) || (ts_sec > UINT32_MAX) || (ts_ms < 0) || (ts_ms > UINT16_MAX))
    {
        return (jlong)-2;
    }

    const jlong raw_message_len = (jlong)tox_messagev2_size((uint32_t)text_length, TOX_FILE_KIND_MESSAGEV2_ALTER,
                                  TOX_MESSAGEV2_ALTER_TYPE_CORRECT);
    const uint8_t *message_text = jni_direct_buffer(env, message_text_buffer, text_length);
    const uint8_t *alter_id = jni_direct_buffer(env, alter_id_buffer, TOX_PUBLIC_KEY_SIZE);
    uint8_t *raw_message = jni_direct_buffer(env, raw_message_buffer, raw_message_len);
    uint8_t *msgid = jni_direct_buffer(env, msgid_buffer, TOX_PUBLIC_KEY_SIZE);

    if((message_text == NULL) || (alter_id == NULL) || (raw_message == NULL) || (msgid == NULL))
    {
        return (jlong)-3;
    }

    if(!tox_messagev2_correct_wrap((uint32_t)text_length, message_text, alter_id, (uint32_t)ts_sec, (uint16_t)ts_ms,
                                   raw_message, msgid))
    {
        return (jlong)-4;
    }

    return raw_message_len;
}

/*
 * Gives the id (hash) of the message that this correction is for.
 *
 * returns 0 if OK, or a negative number if this is not a good correction
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1get_1message_1alter_1id(JNIEnv *env, jobject thiz,
        jobject raw_message_buffer, jlong raw_message_len, jobject alter_id_buffer)
{
    TRACE_LOGGER();
    const uint8_t *raw_message = jni_raw_correction(env, raw_message_buffer, raw_message_len);
    uint8_t *alter_id = jni_direct_buffer(env, alter_id_buffer, TOX_PUBLIC_KEY_SIZE);

    if((raw_message == NULL) || (alter_id == NULL))
    {
        return (jint)-1;
    }

    /* the other type is "delete", and that is not supported */
    if(tox_messagev2_get_alter_type(raw_message) != TOX_MESSAGEV2_ALTER_TYPE_CORRECT)
    {
        return (jint)-2;
    }

    if(!tox_messagev2_get_message_alter_id(raw_message, alter_id))
    {
        return (jint)-3;
    }

    return (jint)0;
}

/* a friend number from Java that is too large must not become the number of another friend */
static bool jni_is_friend_number(jlong friend_number)
{
    return (friend_number >= 0) && (friend_number < UINT32_MAX);
}

/*
 * returns 1 if this friend (or relay) can handle corrections, otherwise 0
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1util_1friend_1can_1correct_1message_1v2(JNIEnv *env, jobject thiz,
        jlong friend_number)
{
    TRACE_LOGGER();
#ifdef TOX_HAVE_TOXUTIL

    if((tox_global == NULL) || (!jni_is_friend_number(friend_number)))
    {
        return (jint)0;
    }

    if(tox_util_friend_can_correct_message_v2(tox_global, (uint32_t)friend_number))
    {
        return (jint)1;
    }

#endif
    return (jint)0;
}

/*
 * Sends a raw message that was made with tox_messagev2_correct_wrap(). Use the
 * same raw message again to resend it.
 *
 * returns 0 if it was sent, or a negative number on any error
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1util_1friend_1send_1correct_1message_1v2(JNIEnv *env, jobject thiz,
        jlong friend_number, jobject raw_message_buffer, jlong raw_message_len)
{
    TRACE_LOGGER();
#ifdef TOX_HAVE_TOXUTIL

    if(tox_global == NULL)
    {
        return (jint)-1;
    }

    if(!jni_is_friend_number(friend_number))
    {
        return (jint)-2;
    }

    const uint8_t *raw_message = jni_raw_correction(env, raw_message_buffer, raw_message_len);

    if(raw_message == NULL)
    {
        return (jint)-3;
    }

    if(!tox_util_friend_send_correct_message_v2(tox_global, (uint32_t)friend_number, raw_message,
            (uint32_t)raw_message_len))
    {
        return (jint)-4;
    }

    return (jint)0;
#else
    return (jint)-99;
#endif
}


/*
 * MessageV2 reactions: an emoji for a message of a friend, or for an own message.
 *
 * HINT: here an emoji is only a number of bytes. What these bytes mean is the job of Java.
 */

/*
 * Gives the bytes of a raw reaction, or NULL if the buffer from Java is too
 * small or if this can not be a reaction.
 */
static uint8_t *jni_raw_reaction(JNIEnv *env, jobject raw_message_buffer, jlong raw_message_len)
{
    /* HINT: there is always 1 byte for the action */
    const jlong shortest = (jlong)tox_messagev2_size(1, TOX_FILE_KIND_MESSAGEV2_ALTER,
                           TOX_MESSAGEV2_ALTER_TYPE_REACTION);
    const jlong longest = shortest + TOX_MESSAGEV2_MAX_REACTION_LENGTH;

    if((raw_message_len < shortest) || (raw_message_len > longest))
    {
        return NULL;
    }

    return jni_direct_buffer(env, raw_message_buffer, raw_message_len);
}

/*
 * Makes the raw message for a reaction.
 *
 * action:             1 -> set the reaction, 2 -> remove the reaction
 * emoji_buffer:       the bytes of the emoji, can be null to remove the reaction
 * emoji_length:       1 to 64 bytes, or 0 to remove the reaction
 * alter_id_buffer:    the id (hash) of the message to react to
 * raw_message_buffer: the raw message is written here. It needs space for
 *                     tox_messagev2_size(1 + emoji_length, TOX_FILE_KIND_MESSAGEV2_ALTER, 2) bytes
 * msgid_buffer:       the id (hash) of the reaction itself is written here
 *
 * returns the length of the raw message in bytes, or a negative number on any error
 */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1reaction_1wrap(JNIEnv *env, jobject thiz,
        jint action, jobject emoji_buffer, jlong emoji_length,
        jobject alter_id_buffer, jlong ts_sec, jlong ts_ms,
        jobject raw_message_buffer, jobject msgid_buffer)
{
    TRACE_LOGGER();

    if((emoji_length < 0) || (emoji_length > TOX_MESSAGEV2_MAX_REACTION_LENGTH))
    {
        return (jlong)-1;
    }

    if((ts_sec < 0) || (ts_sec > UINT32_MAX) || (ts_ms < 0) || (ts_ms > UINT16_MAX))
    {
        return (jlong)-2;
    }

    const jlong raw_message_len = (jlong)tox_messagev2_size(1 + (uint32_t)emoji_length, TOX_FILE_KIND_MESSAGEV2_ALTER,
                                  TOX_MESSAGEV2_ALTER_TYPE_REACTION);
    const uint8_t *emoji = jni_direct_buffer(env, emoji_buffer, emoji_length);
    const uint8_t *alter_id = jni_direct_buffer(env, alter_id_buffer, TOX_PUBLIC_KEY_SIZE);
    uint8_t *raw_message = jni_direct_buffer(env, raw_message_buffer, raw_message_len);
    uint8_t *msgid = jni_direct_buffer(env, msgid_buffer, TOX_PUBLIC_KEY_SIZE);

    if((alter_id == NULL) || (raw_message == NULL) || (msgid == NULL))
    {
        return (jlong)-3;
    }

    /* HINT: this also checks the action, and that there is an emoji when it is needed */
    if(!tox_messagev2_reaction_wrap((TOX_MESSAGEV2_REACTION_ACTION)action, emoji, (uint32_t)emoji_length, alter_id,
                                    (uint32_t)ts_sec, (uint16_t)ts_ms, raw_message, msgid))
    {
        return (jlong)-4;
    }

    return raw_message_len;
}

/*
 * Reads a raw reaction.
 *
 * alter_id_buffer: the id (hash) of the message that it belongs to is written here
 * emoji_buffer:    the bytes of the emoji are written here. It needs space for 64 bytes.
 *                  ATTENTION: they come from a friend and are not checked here, they can be
 *                  anything. Java has to check them before they are used
 *
 * returns the length of the emoji in bytes, 0 if the reaction is removed,
 * or a negative number if this is not a good reaction
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1messagev2_1get_1reaction(JNIEnv *env, jobject thiz,
        jobject raw_message_buffer, jlong raw_message_len, jobject alter_id_buffer, jobject emoji_buffer)
{
    TRACE_LOGGER();
    const uint8_t *raw_message = jni_raw_reaction(env, raw_message_buffer, raw_message_len);
    uint8_t *alter_id = jni_direct_buffer(env, alter_id_buffer, TOX_PUBLIC_KEY_SIZE);
    uint8_t *emoji = jni_direct_buffer(env, emoji_buffer, TOX_MESSAGEV2_MAX_REACTION_LENGTH);

    if((raw_message == NULL) || (alter_id == NULL) || (emoji == NULL))
    {
        return (jint)-1;
    }

    TOX_MESSAGEV2_REACTION_ACTION action;
    uint32_t emoji_length = 0;

    if(!tox_messagev2_get_reaction(raw_message, (uint32_t)raw_message_len, &action, emoji, &emoji_length))
    {
        return (jint)-2;
    }

    if(!tox_messagev2_get_message_alter_id(raw_message, alter_id))
    {
        return (jint)-3;
    }

    /* HINT: toxcore has checked that there is no emoji only when the reaction is removed */
    return (jint)emoji_length;
}

/*
 * returns 1 if this friend can use reactions, otherwise 0
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1util_1friend_1can_1reaction_1v2(JNIEnv *env, jobject thiz,
        jlong friend_number)
{
    TRACE_LOGGER();
#ifdef TOX_HAVE_TOXUTIL

    if((tox_global == NULL) || (!jni_is_friend_number(friend_number)))
    {
        return (jint)0;
    }

    if(tox_util_friend_can_reaction_v2(tox_global, (uint32_t)friend_number))
    {
        return (jint)1;
    }

#endif
    return (jint)0;
}

/*
 * Sends a raw message that was made with tox_messagev2_reaction_wrap(). Use the
 * same raw message again to resend it.
 *
 * is_relay: 1 -> friend_number is the relay (ToxProxy) of a friend, otherwise 0.
 *           ATTENTION: check first that the friend himself can use reactions. An
 *           older app would change the text of the message to the emoji
 *
 * returns 0 if it was sent, or a negative number on any error
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1util_1friend_1send_1reaction_1v2(JNIEnv *env, jobject thiz,
        jlong friend_number, jint is_relay, jobject raw_message_buffer, jlong raw_message_len)
{
    TRACE_LOGGER();
#ifdef TOX_HAVE_TOXUTIL

    if(tox_global == NULL)
    {
        return (jint)-1;
    }

    if(!jni_is_friend_number(friend_number))
    {
        return (jint)-2;
    }

    const uint8_t *raw_message = jni_raw_reaction(env, raw_message_buffer, raw_message_len);

    if(raw_message == NULL)
    {
        return (jint)-3;
    }

    if(!tox_util_friend_send_reaction_v2(tox_global, (uint32_t)friend_number, is_relay == 1, raw_message,
                                         (uint32_t)raw_message_len))
    {
        return (jint)-4;
    }

    return (jint)0;
#else
    return (jint)-99;
#endif
}


#endif
/*
 * ------------------------------------------------------------
 * ----------------- MessageV2 --------------------------------
 * ------------------------------------------------------------
 */




// ------------------- AV - Conference -------------------
// ------------------- AV - Conference -------------------
// ------------------- AV - Conference -------------------


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1join_1av_1groupchat(JNIEnv *env, jobject thiz, jlong friend_number,
        jobject cookie_buffer, jlong cookie_length)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-2;
    }

    uint8_t *cookie_buffer_c = NULL;
    long capacity = 0;

    if(cookie_buffer == NULL)
    {
        return (jlong)-21;
    }

    cookie_buffer_c = jni_direct_buffer(env, cookie_buffer, cookie_length);
    (void)capacity;

    if(cookie_buffer_c == NULL)
    {
        return (jlong)-21;
    }

    int32_t res = toxav_join_av_groupchat(tox_global, (uint32_t)friend_number, cookie_buffer_c, (size_t)cookie_length,
                                        group_audio_callback_func, (void *)NULL);

    if (res != -1)
    {
        toxav_groupchat_disable_av(tox_global, (uint32_t)res);
    }

    return (jlong)res;
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1add_1av_1groupchat(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-2;
    }

    int32_t res = toxav_add_av_groupchat(tox_global, group_audio_callback_func, (void *)NULL);
    
    if (res != -1)
    {
        toxav_groupchat_disable_av(tox_global, (uint32_t)res);
    }
    
    return (jlong)res;
}


static void group_audio_callback_func(void *tox, uint32_t groupnumber, uint32_t peernumber,
                                      const int16_t *pcm, unsigned int samples, uint8_t channels, uint32_t
                                      sample_rate, void *userdata)
{
    // check first without locking
    if (global_group_audio_acitve_num == -1)
    {
        return;
    }

    if (!pcm)
    {
        return;
    }

    pthread_mutex_lock(&group_audio___mutex);
    // dbg(9, "group_audio_callback_func:START");

    if (global_group_audio_acitve_num != (long)groupnumber)
    {
        // dbg(9, "group_audio_callback_func:RET:01");
        pthread_mutex_unlock(&group_audio___mutex);
        return;
    }    
    // *** // dbg(9, "group_audio_callback_func:rate=%d samples=%d channels=%d peernumber=%d", (int)sample_rate, (int)samples, (int)channels, (int)peernumber);

    if ((channels == 1) && (sample_rate == 48000))
    {
        group_audio_add_buffer(peernumber, (int16_t *)pcm, samples);
        // dbg(9, "group_audio_callback_func:RET:02");
        pthread_mutex_unlock(&group_audio___mutex);
        return;
    }

    uint32_t sample_count_new = 0;

    // allowed input sample rates: 8000, 12000, 16000, 24000, 48000
    int16_t *new_pcm_buffer = upsample_to_48khz((int16_t *)pcm, (size_t)samples, (uint8_t)channels, (uint32_t)sample_rate, &sample_count_new);

    if (!new_pcm_buffer)
    {
        if ((channels == 1) && (sample_rate == 48000))
        {
            group_audio_add_buffer(peernumber, (int16_t *)pcm, samples);
            // dbg(9, "group_audio_callback_func:ADD:03");
        }
        else
        {
            // some error on upsampling, we skip this audio frame
        }
    }
    else
    {
        // use new_pcm_buffer with upsampled data
        group_audio_add_buffer(peernumber, new_pcm_buffer, sample_count_new);
        // dbg(9, "group_audio_callback_func:ADD:04");
        free(new_pcm_buffer);
    }

    // dbg(9, "group_audio_callback_func:END");
    pthread_mutex_unlock(&group_audio___mutex);
}

/*
 * Per call playback volume, applied BEFORE the two calls are mixed.
 * 100 means "unchanged", 0 means "silent". Java sets this per call slot.
 */
static void videocall_pcm_gain_percent(int16_t *pcm, size_t samples, int percent)
{
    if (pcm == NULL)
    {
        return;
    }

    if (percent >= 100)
    {
        return;
    }

    if (percent <= 0)
    {
        memset(pcm, 0, samples * 2);
        return;
    }

    size_t i;

    for (i = 0; i < samples; i++)
    {
        int32_t v = ((int32_t)pcm[i] * percent) / 100;
        pcm[i] = (int16_t)v;
    }
}

/* Add src into dst with 16 bit saturation, so mixing two calls can never
 * wrap around and produce loud crackling. */
static void videocall_pcm_mix_add(int16_t *dst, const int16_t *src, size_t samples)
{
    if ((dst == NULL) || (src == NULL))
    {
        return;
    }

    size_t i;

    for (i = 0; i < samples; i++)
    {
        int32_t v = (int32_t)dst[i] + (int32_t)src[i];

        if (v > 32767)
        {
            v = 32767;
        }
        else if (v < -32768)
        {
            v = -32768;
        }

        dst[i] = (int16_t)v;
    }
}

int process_incoming_videocall_audio_on_iterate(int delta_new, int want_ms_output, int channles, int sample_rate,
                                                int send_empty_buffer)
{
    pthread_mutex_lock(&group_audio___mutex);

    /* The first slot that has a friend assigned is the one we report to
     * Java. With a single call that is slot 0, exactly as before. */
    int primary_slot = 0;
    int i;

    for (i = 0; i < JNI_MAX_CALLS; i++)
    {
        if (call_slot_friend[i] >= 0)
        {
            primary_slot = i;
            break;
        }
    }

    long report_friend = global_videocall_audio_acitve_num;

    if (audio_in_slot[primary_slot].friend_number >= 0)
    {
        report_friend = (long)audio_in_slot[primary_slot].friend_number;
    }

    /* These two values are used as divisors below. A zero here would be
     * a division by zero, which kills the process, so clamp them. */
    if (global_videocall_audio_channels <= 0)
    {
        global_videocall_audio_channels = 1;
    }

    if (global_videocall_audio_sample_rate <= 0)
    {
        global_videocall_audio_sample_rate = 48000;
    }

    if ((channles <= 0) || (sample_rate <= 0) || (want_ms_output <= 0))
    {
        pthread_mutex_unlock(&group_audio___mutex);
        return -1;
    }

    if (audio_buffer_pcm_2 == NULL)
    {
        // callback with sample_count == 0
        android_toxav_callback_audio_receive_frame_pts_cb(
            report_friend,
            0,
            global_videocall_audio_channels,
            global_videocall_audio_sample_rate,
            audio_in_slot[primary_slot].last_pts);
    }

    if (audio_buffer_pcm_2 != NULL)
    {
        if (global_group_audio_peerbuffers_buffer)
        {
            const long want_long = ((long)sample_rate * want_ms_output / 1000) * channles;

            if ((want_long <= 0) || (want_long > GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES))
            {
                pthread_mutex_unlock(&group_audio___mutex);
                return -1;
            }

            const int want_sample_count = (int)want_long;

            /* The playback buffer belongs to Java. Never write more into
             * it than it can hold, that would corrupt the Java heap. */
            if (((long)want_sample_count * 2) > audio_buffer_pcm_2_size)
            {
                dbg(0, "process_incoming_videocall_audio:playback buffer too small need=%d have=%d",
                    (int)(want_sample_count * 2), (int)audio_buffer_pcm_2_size);
                pthread_mutex_unlock(&group_audio___mutex);
                return -1;
            }

            /* Play if ANY active call slot has samples. The old code only
             * looked at the primary slot, so a quiet primary (e.g. right
             * after a swap cleared both pipes) muted the whole playback
             * while the other call kept buffering. */
            int any_samples = 0;

            for (i = 0; i < JNI_MAX_CALLS; i++)
            {
                if ((call_slot_friend[i] >= 0) &&
                    (videocall_audio_get_samples_in_buffer_slot(i) > 0))
                {
                    any_samples = 1;
                    break;
                }
            }

            if (any_samples == 0)
            {
                if (send_empty_buffer == 1)
                {
                    // send empty buffer
                    memset((void *)audio_buffer_pcm_2, 0, (size_t)(want_sample_count * 2));

                    android_toxav_callback_audio_receive_frame_pts_cb(
                        report_friend,
                        (size_t)(want_sample_count / global_videocall_audio_channels),
                        global_videocall_audio_channels,
                        global_videocall_audio_sample_rate,
                        audio_in_slot[primary_slot].last_pts);
                }
                pthread_mutex_unlock(&group_audio___mutex);
                return -1;
            }

            int16_t *temp_buf = global___audio_group_temp_buf;

            if ((temp_buf != NULL) && (videocall_mix_buf != NULL))
            {
                /* Start from silence, then add EVERY active slot that has
                 * samples. No slot is privileged; read_buffer_slot()
                 * zero-pads partial blocks, so a slot that is slightly
                 * behind still contributes instead of being skipped. */
                memset(temp_buf, 0, (size_t)(want_sample_count * 2));

                for (i = 0; i < JNI_MAX_CALLS; i++)
                {
                    if (call_slot_friend[i] < 0)
                    {
                        continue;
                    }

                    if (videocall_audio_get_samples_in_buffer_slot(i) == 0)
                    {
                        continue;
                    }

                    videocall_audio_read_buffer_slot((uint32_t)want_sample_count, videocall_mix_buf, i);
                    videocall_pcm_gain_percent(videocall_mix_buf, (size_t)want_sample_count,
                                               audio_in_slot[i].play_gain_percent);
                    videocall_pcm_mix_add(temp_buf, videocall_mix_buf, (size_t)want_sample_count);
                }

                memcpy((void *)audio_buffer_pcm_2, (void *)temp_buf, (size_t)(want_sample_count * 2));

                // ------------ change PCM volume here ------------
                if (want_sample_count > 0)
                {
                    if(audio_play_volume_percent_c < 100)
                    {
                        if(audio_play_volume_percent_c == 0)
                        {
                            change_audio_volume_pcm_null((int16_t *)audio_buffer_pcm_2, (size_t)(want_sample_count * 2));
                        }
                        else
                        {
                            change_audio_volume_pcm((int16_t *)audio_buffer_pcm_2, (size_t)(want_sample_count));
                        }
                    }
                }

                // ------------ change PCM volume here ------------

                android_toxav_callback_audio_receive_frame_pts_cb(
                    report_friend,
                    (size_t)(want_sample_count / global_videocall_audio_channels),
                    global_videocall_audio_channels,
                    global_videocall_audio_sample_rate,
                    audio_in_slot[primary_slot].last_pts);
            }
        }
    }

    pthread_mutex_unlock(&group_audio___mutex);

    return 0;
}

int process_incoming_group_audio_on_iterate(int delta_new, int want_ms_output)
{
    int64_t start_time = current_time_monotonic_default();

    pthread_mutex_lock(&group_audio___mutex);

    if (global_group_audio_acitve_num == -1)
    {
        pthread_mutex_unlock(&group_audio___mutex);
        return (int32_t)(current_time_monotonic_default() - start_time);
    }

    int16_t *pcm_mixed = NULL;

    const int want_sample_count_40ms = (int)(48000*want_ms_output/1000);
    int j = 1;
    int loops = 1;

    if (audio_buffer_pcm_2 == NULL)
    {
        pthread_mutex_unlock(&group_audio___mutex);

        JNIEnv *jnienv2;
        jnienv2 = jni_getenv();
        (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                 android_toxav_callback_group_audio_receive_frame_cb_method,
                                 (jlong)(unsigned long long)global_group_audio_acitve_num,
                                 (jlong)(unsigned long long)0,
                                 (jlong)0, (jint)1,
                                 (jlong)48000
                                );

        pthread_mutex_lock(&group_audio___mutex);

    }

    for(j=0;j < loops;j++)
    {
        if (audio_buffer_pcm_2 != NULL)
        {
            pcm_mixed = group_audio_get_mixed_output_buffer(want_sample_count_40ms);

            if (pcm_mixed)
            {
                // memset((void *)audio_buffer_pcm_2, 0,(size_t)audio_buffer_pcm_2_size);
                memcpy((void *)audio_buffer_pcm_2, (void *)pcm_mixed, (size_t)(want_sample_count_40ms * 2));

                pthread_mutex_unlock(&group_audio___mutex);

                JNIEnv *jnienv2;
                jnienv2 = jni_getenv();
                (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                         android_toxav_callback_group_audio_receive_frame_cb_method,
                                         (jlong)(unsigned long long)global_group_audio_acitve_num,
                                         (jlong)(unsigned long long)0,
                                         (jlong)want_sample_count_40ms, (jint)1,
                                         (jlong)48000
                                        );
                pthread_mutex_lock(&group_audio___mutex);
            }
            else
            {
                // send empty buffer
                memset((void *)audio_buffer_pcm_2, 0,(size_t)audio_buffer_pcm_2_size);

                pthread_mutex_unlock(&group_audio___mutex);

                // dbg(9, "process_incoming_group_audio_on_iterate:send_empty_buffer");


                JNIEnv *jnienv2;
                jnienv2 = jni_getenv();
                (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                         android_toxav_callback_group_audio_receive_frame_cb_method,
                                         (jlong)(unsigned long long)global_group_audio_acitve_num,
                                         (jlong)(unsigned long long)0,
                                         (jlong)want_sample_count_40ms, (jint)1,
                                         (jlong)48000
                                        );
                pthread_mutex_lock(&group_audio___mutex);
            }
        }
        else
        {
            // audio_buffer_pcm_2 still NULL, there must be some problem
        }
    }

    pthread_mutex_unlock(&group_audio___mutex);

    return (int32_t)(current_time_monotonic_default() - start_time);
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1groupchat_1enable_1av(JNIEnv *env, jobject thiz, jlong conference_number)
{
    TRACE_LOGGER();
    pthread_mutex_lock(&group_audio___mutex);
    // dbg(9, "toxav_1groupchat_1enable_1av:START");

    global_group_audio_acitve_num = -1;
    global_group_audio_peerbuffers = 0;
    group_audio_free_peer_buffer();
    // -------------------
    global_group_audio_last_process_incoming = 0;
    group_audio_alloc_peer_buffer(conference_number);
    global_group_audio_acitve_num = conference_number;

    // dbg(9, "toxav_1groupchat_1enable_1av:END");
    pthread_mutex_unlock(&group_audio___mutex);

    if(tox_global == NULL)
    {
        return (jlong)-2;
    }

    int32_t res = toxav_groupchat_enable_av(tox_global, (uint32_t)conference_number, group_audio_callback_func, (void *)NULL);
    return (jlong)res;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1groupchat_1disable_1av(JNIEnv *env, jobject thiz, jlong conference_number)
{
    TRACE_LOGGER();
    pthread_mutex_lock(&group_audio___mutex);
    dbg(9, "toxav_1groupchat_1disable_1av:START");

    global_group_audio_acitve_num = -1;
    global_group_audio_last_process_incoming = 0;
    global_group_audio_peerbuffers = 0;
    group_audio_free_peer_buffer();

    dbg(9, "toxav_1groupchat_1disable_1av:END");
    pthread_mutex_unlock(&group_audio___mutex);

    if(tox_global == NULL)
    {
        dbg(9, "toxav_1groupchat_1disable_1av:RET:01");
        return (jlong)-2;
    }

    int32_t res = toxav_groupchat_disable_av(tox_global, (uint32_t)conference_number);
    dbg(9, "toxav_1groupchat_1disable_1av:099:res=%d gnum=%d", res, conference_number);
    return (jlong)res;
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1groupchat_1av_1enabled(JNIEnv *env, jobject thiz, jlong conference_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-2;
    }

    bool res = toxav_groupchat_av_enabled(tox_global, (uint32_t)conference_number);

    if (res == false)
    {
        return (jint)-1;
    }
    else
    {
        return (jint)0;
    }
}


/* Send audio to the group chat.
 *
 * return 0 on success.
 * return -1 on failure.
 *
 * Note that total size of pcm in bytes is equal to `(samples * channels * sizeof(int16_t))`.
 *
 * Valid number of samples are `((sample rate) * (audio length) / 1000)` (Valid values for audio length: 2.5, 5, 10, 20, 40 or 60 ms)
 * Valid number of channels are 1 or 2.
 * Valid sample rates are 8000, 12000, 16000, 24000, or 48000.
 *
 * Recommended values are: samples = 960, channels = 1, sample_rate = 48000
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1group_1send_1audio(JNIEnv *env, jobject thiz,
        jlong groupnumber, jlong sample_count, jint channels, jlong sampling_rate)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)-2;
    }

    if(!audio_buffer_pcm_1_holds(sample_count, channels))
    {
        return (jint)-98;
    }

    if(audio_buffer_pcm_1)
    {
        int16_t *pcm = (int16_t *)audio_buffer_pcm_1;
        int res = toxav_group_send_audio(tox_global, (uint32_t)groupnumber, pcm, (size_t)sample_count,
                                          (uint8_t)channels, (uint32_t)sampling_rate);

        if (res == 0)
        {
            return (jint)0;
        }
        else
        {
            return (jint)-1;
        }

    }

    return (jint)-4;
}


// ------------------- AV - Conference -------------------
// ------------------- AV - Conference -------------------
// ------------------- AV - Conference -------------------








// ------------------- Conference -------------------
// ------------------- Conference -------------------
// ------------------- Conference -------------------


/**
 * This function deletes a conference.
 *
 * @param conference_number The conference number of the conference to be deleted.
 *
 * @return true on success.
 */
// !! this actually means -> leave conference !!
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1delete(JNIEnv *env, jobject thiz,
        jlong conference_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)-1;
    }
    TOX_ERR_CONFERENCE_DELETE error;
    bool res = tox_conference_delete(tox_global, (uint32_t)conference_number, &error);

    if(error != TOX_ERR_CONFERENCE_DELETE_OK)
    {
        dbg(0, "tox_conference_delete:ERROR=%d", (int)error);
        return (jint)-1;
    }

    return (jint)res;
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1join(JNIEnv *env, jobject thiz, jlong friend_number,
        jobject cookie_buffer, jlong cookie_length)
{
    TRACE_LOGGER();
    uint8_t *cookie_buffer_c = NULL;
    long capacity = 0;

    if(cookie_buffer == NULL)
    {
        return -21;
    }

    cookie_buffer_c = jni_direct_buffer(env, cookie_buffer, cookie_length);
    (void)capacity;

    if((cookie_buffer_c == NULL) || (tox_global == NULL))
    {
        return -21;
    }

    // dbg(0, "tox_conference_join:cookie length=%d", (int)capacity);
    // dbg(0, "tox_conference_join:cookie start byte=%d", (int)cookie_buffer_c[0]);
    // dbg(0, "tox_conference_join:cookie end byte=%d", (int)cookie_buffer_c[cookie_length - 1]);
    TOX_ERR_CONFERENCE_JOIN error;
    uint32_t res = tox_conference_join(tox_global, (uint32_t)friend_number, cookie_buffer_c, (size_t)cookie_length, &error);

    if(error != TOX_ERR_CONFERENCE_JOIN_OK)
    {
        if(error == TOX_ERR_CONFERENCE_JOIN_INVALID_LENGTH)
        {
            dbg(0, "tox_conference_join:TOX_ERR_CONFERENCE_JOIN_INVALID_LENGTH");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_JOIN_WRONG_TYPE)
        {
            dbg(0, "tox_conference_join:TOX_ERR_CONFERENCE_JOIN_WRONG_TYPE");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_JOIN_FRIEND_NOT_FOUND)
        {
            dbg(0, "tox_conference_join:TOX_ERR_CONFERENCE_JOIN_FRIEND_NOT_FOUND");
            return (jlong)-3;
        }
        else if(error == TOX_ERR_CONFERENCE_JOIN_DUPLICATE)
        {
            dbg(0, "tox_conference_join:TOX_ERR_CONFERENCE_JOIN_DUPLICATE");
            return (jlong)-4;
        }
        else if(error == TOX_ERR_CONFERENCE_JOIN_INIT_FAIL)
        {
            dbg(0, "tox_conference_join:TOX_ERR_CONFERENCE_JOIN_INIT_FAIL");
            return (jlong)-5;
        }
        else if(error == TOX_ERR_CONFERENCE_JOIN_FAIL_SEND)
        {
            dbg(0, "tox_conference_join:TOX_ERR_CONFERENCE_JOIN_FAIL_SEND");
            return (jlong)-6;
        }
        else
        {
            dbg(0, "tox_conference_join:*OTHER ERROR*");
            return (jlong)-99;
        }
    }

    return (jlong)res;
}





/**
 * Send a text chat message to the conference.
 *
 * This function creates a conference message packet and pushes it into the send
 * queue.
 *
 * The message length may not exceed TOX_MAX_MESSAGE_LENGTH. Larger messages
 * must be split by the client and sent as separate messages. Other clients can
 * then reassemble the fragments.
 *
 * @param conference_number The conference number of the conference the message is intended for.
 * @param type Message type (normal, action, ...).
 * @param message A non-NULL pointer to the first element of a byte array
 *   containing the message text.
 * @param length Length of the message to be sent.
 *
 * @return true on success.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1send_1message(JNIEnv *env, jobject thiz,
        jlong conference_number, jint type, jobject message)
{
    TRACE_LOGGER();

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)message);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");

    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");
    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)message, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    TOX_ERR_CONFERENCE_SEND_MESSAGE error;
    bool res = tox_conference_send_message(tox_global, (uint32_t)conference_number, (int)type, (uint8_t *)pBytes,
                                           (size_t)plength, &error);
    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

#else

    const char *message_str = NULL;
    // TODO: UTF-8
    message_str = (*env)->GetStringUTFChars(env, message, NULL);
    TOX_ERR_CONFERENCE_SEND_MESSAGE error;
    bool res = tox_conference_send_message(tox_global, (uint32_t)conference_number, (int)type, (uint8_t *)message_str,
                                           (size_t)strlen(message_str), &error);
    (*env)->ReleaseStringUTFChars(env, message, message_str);

#endif

    if(res == false)
    {
        if(error == TOX_ERR_CONFERENCE_SEND_MESSAGE_CONFERENCE_NOT_FOUND)
        {
            dbg(9, "tox_conference_send_message:ERROR:TOX_ERR_CONFERENCE_SEND_MESSAGE_CONFERENCE_NOT_FOUND");
            return (jint)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_SEND_MESSAGE_TOO_LONG)
        {
            dbg(9, "tox_conference_send_message:ERROR:TOX_ERR_CONFERENCE_SEND_MESSAGE_TOO_LONG");
            return (jint)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_SEND_MESSAGE_NO_CONNECTION)
        {
            dbg(9, "tox_conference_send_message:ERROR:TOX_ERR_CONFERENCE_SEND_MESSAGE_NO_CONNECTION");
            return (jint)-3;
        }
        else if(error == TOX_ERR_CONFERENCE_SEND_MESSAGE_FAIL_SEND)
        {
            dbg(9, "tox_conference_send_message:ERROR:TOX_ERR_CONFERENCE_SEND_MESSAGE_FAIL_SEND");
            return (jint)-4;
        }
        else
        {
            dbg(9, "tox_conference_send_message:ERROR:%d", (int)error);
            return (jint)-99;
        }
    }
    else
    {
        return (jint)res;
    }
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1set_1title(JNIEnv *env, jobject thiz,
        jlong conference_number, jobject title)
{
    TRACE_LOGGER();

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)title);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");

    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");
    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)title, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    TOX_ERR_CONFERENCE_TITLE error;
    bool res = tox_conference_set_title(tox_global, (uint32_t)conference_number, (uint8_t *)pBytes,
                                           (size_t)plength, &error);
    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

#else

    const char *title_str = NULL;
    // TODO: UTF-8
    title_str = (*env)->GetStringUTFChars(env, title, NULL);
    TOX_ERR_CONFERENCE_TITLE error;
    bool res = tox_conference_set_title(tox_global, (uint32_t)conference_number, (uint8_t *)title_str,
                                           (size_t)strlen(title_str), &error);
    (*env)->ReleaseStringUTFChars(env, title, title_str);

#endif

    if(res == false)
    {
        if(error == TOX_ERR_CONFERENCE_TITLE_CONFERENCE_NOT_FOUND)
        {
            dbg(9, "tox_conference_set_title:ERROR:TOX_ERR_CONFERENCE_TITLE_CONFERENCE_NOT_FOUND");
            return (jint)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_TITLE_INVALID_LENGTH)
        {
            dbg(9, "tox_conference_set_title:ERROR:TOX_ERR_CONFERENCE_TITLE_INVALID_LENGTH");
            return (jint)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_TITLE_FAIL_SEND)
        {
            dbg(9, "tox_conference_set_title:ERROR:TOX_ERR_CONFERENCE_TITLE_FAIL_SEND");
            return (jint)-3;
        }
        else
        {
            dbg(9, "tox_conference_set_title:ERROR:%d", (int)error);
            return (jint)-99;
        }
    }
    else
    {
        return (jint)res;
    }
}

/**
 * Returns the type of conference (TOX_CONFERENCE_TYPE) that conference_number is. Return value is
 * unspecified on failure.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1get_1type(JNIEnv *env, jobject thiz,
        jlong conference_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)-2;
    }

    TOX_ERR_CONFERENCE_GET_TYPE error;
    TOX_CONFERENCE_TYPE type = tox_conference_get_type(tox_global, (uint32_t)conference_number, &error);

    if(error != TOX_ERR_CONFERENCE_GET_TYPE_OK)
    {
        dbg(0, "tox_conference_get_type:ERROR=%d", (int)error);
        return (jint)-1;
    }

    return (jint)type;
}



JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1peer_1get_1public_1key(JNIEnv *env, jobject thiz,
        jlong conference_number, jlong peer_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    jstring result;
    uint8_t public_key[TOX_PUBLIC_KEY_SIZE];
    TOX_ERR_CONFERENCE_PEER_QUERY error;
    bool res = tox_conference_peer_get_public_key(tox_global, (uint32_t)conference_number, (uint32_t)peer_number,
               public_key, &error);

    if(res == false)
    {
        result = (*env)->NewStringUTF(env, "-1"); // C style string to Java String
    }
    else
    {
        char tox_pk_hex[TOX_PUBLIC_KEY_SIZE*2 + 1];
        CLEAR(tox_pk_hex);
        toxpk_bin_to_hex(public_key, tox_pk_hex);
        tox_pk_hex[TOX_PUBLIC_KEY_SIZE * 2] = '\0'; // fix to correct size of public key
        result = (*env)->NewStringUTF(env, tox_pk_hex); // C style string to Java String
    }

    return result;
}

/**
 * Return the number of peers in the conference. Return value is unspecified on failure.
 */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1peer_1count(JNIEnv *env, jobject thiz,
        jlong conference_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    TOX_ERR_CONFERENCE_PEER_QUERY error;
    uint32_t res = tox_conference_peer_count(tox_global, (uint32_t)conference_number, &error);

    if(error != TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        if(error == TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND)
        {
            dbg(0, "tox_conference_peer_count:TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND)
        {
            dbg(0, "tox_conference_peer_count:TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION)
        {
            dbg(0, "tox_conference_peer_count:TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION");
            return (jlong)-3;
        }
        else
        {
            return (jlong)-99;
        }
    }

    return (jlong)res;
}

/**
 * Return the number of offline peers in the conference. Return value is unspecified on failure.
 */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1offline_1peer_1count(JNIEnv *env, jobject thiz,
        jlong conference_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    TOX_ERR_CONFERENCE_PEER_QUERY error;
    uint32_t res = tox_conference_offline_peer_count(tox_global, (uint32_t)conference_number, &error);

    if(error != TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        if(error == TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND)
        {
            dbg(0, "tox_conference_offline_peer_count:TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND)
        {
            dbg(0, "tox_conference_offline_peer_count:TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION)
        {
            dbg(0, "tox_conference_offline_peer_count:TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION");
            return (jlong)-3;
        }
        else
        {
            return (jlong)-99;
        }
    }

    return (jlong)res;
}


/**
 * Return the length of the peer's name. Return value is unspecified on failure.
 */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1peer_1get_1name_1size(JNIEnv *env, jobject thiz,
        jlong conference_number, jlong peer_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    TOX_ERR_CONFERENCE_PEER_QUERY error;
    size_t res = tox_conference_peer_get_name_size(tox_global, (uint32_t)conference_number, (uint32_t)peer_number, &error);

    if(error != TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        if(error == TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND)
        {
            dbg(0, "tox_conference_peer_get_name_size:TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND)
        {
            dbg(0, "tox_conference_peer_get_name_size:TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION)
        {
            dbg(0, "tox_conference_peer_get_name_size:TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION");
            return (jlong)-3;
        }
        else
        {
            return (jlong)-99;
        }
    }

    return (jlong)(unsigned long long)res;
}


/**
 * Copy the name of peer_number who is in conference_number to name.
 * name must be at least TOX_MAX_NAME_LENGTH long.
 *
 * @return true on success.
 */
JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1peer_1get_1name(JNIEnv *env, jobject thiz,
        jlong conference_number, jlong peer_number)
{
    TRACE_LOGGER();
    TOX_ERR_CONFERENCE_PEER_QUERY error;
    size_t length = tox_conference_peer_get_name_size(tox_global, (uint32_t)conference_number, (uint32_t)peer_number,
                    &error);

    if(error != TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        return NULL;
    }
    else
    {
        char name[length + 1];
        CLEAR(name);
        bool res = tox_conference_peer_get_name(tox_global, (uint32_t)conference_number, (uint32_t)peer_number, (uint8_t *)name, &error);

        if(res == false)
        {
            return (*env)->NewStringUTF(env, "-1"); // C style string to Java String
        }
        else
        {
            jstring js1 = c_safe_string_from_java((char *)name, length);
            return js1;
        }
    }
}

/**
 * Return true if passed peer_number corresponds to our own.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1peer_1number_1is_1ours(JNIEnv *env, jobject thiz,
        jlong conference_number, jlong peer_number)
{
    TRACE_LOGGER();
    TOX_ERR_CONFERENCE_PEER_QUERY error;
    bool res = tox_conference_peer_number_is_ours(tox_global, (uint32_t)conference_number, (uint32_t)peer_number, &error);

    if(error != TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        // dbg(0, "tox_conference_peer_number_is_ours:ERROR=%d", (int)error);
        return (jint)-1;
    }

    return (jint)res;
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1offline_1peer_1get_1name_1size(JNIEnv *env, jobject thiz,
        jlong conference_number, jlong offline_peer_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    TOX_ERR_CONFERENCE_PEER_QUERY error;
    size_t res = tox_conference_offline_peer_get_name_size(tox_global, (uint32_t)conference_number, (uint32_t)offline_peer_number, &error);

    if(error != TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        if(error == TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND)
        {
            dbg(0, "tox_conference_offline_peer_get_name_size:TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND)
        {
            dbg(0, "tox_conference_offline_peer_get_name_size:TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION)
        {
            dbg(0, "tox_conference_offline_peer_get_name_size:TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION");
            return (jlong)-3;
        }
        else
        {
            return (jlong)-99;
        }
    }

    return (jlong)(unsigned long long)res;
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1offline_1peer_1get_1name(JNIEnv *env, jobject thiz,
        jlong conference_number, jlong offline_peer_number)
{
    TRACE_LOGGER();
    TOX_ERR_CONFERENCE_PEER_QUERY error;
    size_t length = tox_conference_offline_peer_get_name_size(tox_global, (uint32_t)conference_number, (uint32_t)offline_peer_number,
                    &error);

    if(error != TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        return NULL;
    }
    else
    {
        char name[length + 1];
        CLEAR(name);
        bool res = tox_conference_offline_peer_get_name(tox_global, (uint32_t)conference_number, (uint32_t)offline_peer_number, (uint8_t *)name, &error);

        if(res == false)
        {
            return (*env)->NewStringUTF(env, "-1"); // C style string to Java String
        }
        else
        {
            jstring js1 = c_safe_string_from_java((char *)name, length);
            return js1;
        }
    }
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1offline_1peer_1get_1public_1key(JNIEnv *env, jobject thiz,
        jlong conference_number, jlong offline_peer_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    jstring result;
    uint8_t public_key[TOX_PUBLIC_KEY_SIZE];
    TOX_ERR_CONFERENCE_PEER_QUERY error;
    bool res = tox_conference_offline_peer_get_public_key(tox_global, (uint32_t)conference_number, (uint32_t)offline_peer_number,
               public_key, &error);

    if(res == false)
    {
        result = (*env)->NewStringUTF(env, "-1"); // C style string to Java String
    }
    else
    {
        char tox_pk_hex[TOX_PUBLIC_KEY_SIZE*2 + 1];
        CLEAR(tox_pk_hex);
        toxpk_bin_to_hex(public_key, tox_pk_hex);
        tox_pk_hex[TOX_PUBLIC_KEY_SIZE * 2] = '\0'; // fix to correct size of public key
        result = (*env)->NewStringUTF(env, tox_pk_hex); // C style string to Java String
    }

    return result;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1offline_1peer_1get_1last_1active(JNIEnv *env, jobject thiz,
        jlong conference_number, jlong offline_peer_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    TOX_ERR_CONFERENCE_PEER_QUERY error;
    uint64_t res = tox_conference_offline_peer_get_last_active(tox_global, (uint32_t)conference_number, (uint32_t)offline_peer_number, &error);

    if(error != TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        if(error == TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND)
        {
            dbg(0, "tox_conference_offline_peer_get_last_active:TOX_ERR_CONFERENCE_PEER_QUERY_CONFERENCE_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND)
        {
            dbg(0, "tox_conference_offline_peer_get_last_active:TOX_ERR_CONFERENCE_PEER_QUERY_PEER_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION)
        {
            dbg(0, "tox_conference_offline_peer_get_last_active:TOX_ERR_CONFERENCE_PEER_QUERY_NO_CONNECTION");
            return (jlong)-3;
        }
        else
        {
            return (jlong)-99;
        }
    }

    if (res == UINT64_MAX)
    {
        return (jlong)-98;
    }

    return (jlong)(unsigned long long)res;
}

/**
 * Return the length of the conference title. Return value is unspecified on failure.
 *
 * The return value is equal to the `length` argument received by the last
 * `conference_title` callback.
 */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1get_1title_1size(JNIEnv *env, jobject thiz,
        jlong conference_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    TOX_ERR_CONFERENCE_TITLE error;
    size_t res = tox_conference_get_title_size(tox_global, (uint32_t)conference_number, &error);

    if(error != TOX_ERR_CONFERENCE_TITLE_OK)
    {
        if(error == TOX_ERR_CONFERENCE_TITLE_CONFERENCE_NOT_FOUND)
        {
            dbg(0, "tox_conference_get_title_size:TOX_ERR_CONFERENCE_TITLE_CONFERENCE_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_TITLE_INVALID_LENGTH)
        {
            dbg(0, "tox_conference_get_title_size:TOX_ERR_CONFERENCE_TITLE_INVALID_LENGTH");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_TITLE_FAIL_SEND)
        {
            dbg(0, "tox_conference_get_title_size:TOX_ERR_CONFERENCE_TITLE_FAIL_SEND");
            return (jlong)-3;
        }
        else
        {
            return (jlong)-99;
        }
    }

    return (jlong)(unsigned long long)res;
}


/**
 * Write the title designated by the given conference number to a byte array.
 *
 * Call tox_conference_get_title_size to determine the allocation size for the `title` parameter.
 *
 * The data written to `title` is equal to the data received by the last
 * `conference_title` callback.
 *
 * @param title A valid memory region large enough to store the title.
 *   If this parameter is NULL, this function has no effect.
 *
 * @return true on success.
 */
JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1get_1title(JNIEnv *env, jobject thiz,
        jlong conference_number)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    TOX_ERR_CONFERENCE_TITLE error;
    size_t length = tox_conference_get_title_size(tox_global, (uint32_t)conference_number, &error);

    if(error != TOX_ERR_CONFERENCE_TITLE_OK)
    {
        return NULL;
    }
    else
    {
        char title[length + 1];
        CLEAR(title);
        bool res = tox_conference_get_title(tox_global, (uint32_t)conference_number, (uint8_t *)title, &error);

        if(res == false)
        {
            return (*env)->NewStringUTF(env, "-1"); // C style string to Java String
        }
        else
        {
            jstring js1 = c_safe_string_from_java((char *)title, length);
            return js1;
        }
    }
}

/**
 * Return the number of conferences in the Tox instance.
 * This should be used to determine how much memory to allocate for `tox_conference_get_chatlist`.
 */

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1get_1chatlist_1size(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jlong)(unsigned long long)0;
    }
    size_t res = tox_conference_get_chatlist_size(tox_global);
    // dbg(9, "tox_conference_get_chatlist_size=%d", (int)res);
    return (jlong)(unsigned long long)res;
}

/**
 * Copy a list of valid conference numbers into the array chatlist. Determine how much space
 * to allocate for the array with the `tox_conference_get_chatlist_size` function.
 */

JNIEXPORT jlongArray JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1get_1chatlist(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    size_t numconferences = tox_conference_get_chatlist_size(tox_global);
    size_t memsize = (numconferences * sizeof(uint32_t));
    uint32_t *conferences_list = malloc(memsize);
    uint32_t *conferences_list_iter = conferences_list;
    jlongArray result;
    tox_conference_get_chatlist(tox_global, conferences_list);
    result = (*env)->NewLongArray(env, numconferences);

    if(result == NULL)
    {
        // TODO this would be bad!!
    }

    jlong buffer[numconferences];
    size_t i = 0;

    for(i=0; i<numconferences; i++)
    {
        buffer[i] = (long)conferences_list_iter[i];
    }

    (*env)->SetLongArrayRegion(env, result, 0, numconferences, buffer);

    if(conferences_list)
    {
        free(conferences_list);
    }

    return result;
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1get_1id(JNIEnv *env, jobject thiz,
        jlong conference_number, jobject cookie_buffer)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    uint8_t *cookie_buffer_c = NULL;
    long capacity = 0;

    if(cookie_buffer == NULL)
    {
        return -21;
    }

    cookie_buffer_c = jni_direct_buffer(env, cookie_buffer, TOX_CONFERENCE_ID_SIZE);
    (void)capacity;

    if(cookie_buffer_c == NULL)
    {
        return -21;
    }

    bool res = tox_conference_get_id(tox_global, (uint32_t)conference_number, (uint8_t *)cookie_buffer_c);

    if(res == true)
    {
        return (jint)0;
    }
    else
    {
        return (jint)-1;
    }
}



/**
 * Creates a new conference.
 *
 * This function creates a new text conference.
 *
 * @return conference number on success, or an unspecified value on failure.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1new(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    TOX_ERR_CONFERENCE_NEW error;
    uint32_t res = tox_conference_new(tox_global, &error);

    if(error != TOX_ERR_CONFERENCE_NEW_OK)
    {
        if(error == TOX_ERR_CONFERENCE_NEW_INIT)
        {
            dbg(0, "tox_conference_new:TOX_ERR_CONFERENCE_NEW_INIT");
            return (jint)-1;
        }
        else
        {
            return (jint)-99;
        }
    }

    return (jint)res;
}


/**
 * Invites a friend to a conference.
 *
 * We must be connected to the conference, meaning that the conference has not
 * been deleted, and either we created the conference with the tox_conference_new function,
 * or a `conference_connected` event has occurred for the conference.
 *
 * @param friend_number The friend number of the friend we want to invite.
 * @param conference_number The conference number of the conference we want to invite the friend to.
 *
 * @return true on success.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1conference_1invite(JNIEnv *env, jobject thiz,
        jlong friend_number, jlong conference_number)
{
    TRACE_LOGGER();
    TOX_ERR_CONFERENCE_INVITE error;
    bool res = tox_conference_invite(tox_global, (uint32_t)friend_number, (uint32_t)conference_number, &error);

    if(error != TOX_ERR_CONFERENCE_INVITE_OK)
    {
        if(error == TOX_ERR_CONFERENCE_INVITE_CONFERENCE_NOT_FOUND)
        {
            dbg(0, "tox_conference_invite:TOX_ERR_CONFERENCE_INVITE_CONFERENCE_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_CONFERENCE_INVITE_FAIL_SEND)
        {
            dbg(0, "tox_conference_invite:TOX_ERR_CONFERENCE_INVITE_FAIL_SEND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_CONFERENCE_INVITE_NO_CONNECTION)
        {
            dbg(0, "tox_conference_invite:TOX_ERR_CONFERENCE_INVITE_NO_CONNECTION");
            return (jlong)-3;
        }
        else
        {
            return (jint)-99;
        }
    }

    return (jint)res;
}

// ------------------- Conference -------------------
// ------------------- Conference -------------------
// ------------------- Conference -------------------


// ------------------- new Groups -------------------
// ------------------- new Groups -------------------
// ------------------- new Groups -------------------


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1self_1get_1peer_1id(JNIEnv *env, jobject thiz,
        jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    Tox_Err_Group_Self_Query error;
    uint32_t own_peer_id = tox_group_self_get_peer_id(tox_global, (uint32_t)group_number, &error);

    if (error != TOX_ERR_GROUP_SELF_QUERY_OK)
    {
        return (jlong)(-(error));
    }
    else
    {
        return (jlong)own_peer_id;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1leave(JNIEnv *env, jobject thiz,
        jlong group_number, jstring part_message)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    // TODO: acutally use 'part_message'
    Tox_Err_Group_Leave error;
    bool res = tox_group_leave(tox_global, (uint32_t)group_number, NULL, 0, &error);

    if(res == false)
    {
        return (jint)-1;
    }
    else
    {
        return (jint)0;
    }
#endif
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1health(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return TOX_GROUP_HEALTH_UNKNOWN;
    }

    return (jint)tox_group_get_health(tox_global);
#endif
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1disconnect(JNIEnv *env, jobject thiz,
        jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Disconnect error;
    bool res = tox_group_disconnect(tox_global, (uint32_t)group_number, &error);

    if(res == false)
    {
        return (jint)-1;
    }
    else
    {
        return (jint)0;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1self_1set_1name(JNIEnv *env, jobject thiz,
        jlong group_number, jstring name)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Self_Name_Set error;
    bool res = false;

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)name);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");
    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");

    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)name, getBytes, charsetName);
    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    res = tox_group_self_set_name(tox_global,
            (uint32_t)group_number,
            (uint8_t *)pBytes, (size_t)plength,
            &error);

/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global != NULL)
    {
        if (tox_jni_activated_ngcmid) {
            bool unused = mid_self_set_name(mid_peerlist_global, tox_global, (uint32_t)group_number, (uint8_t *)pBytes, (size_t)plength);
        }
    }
#endif
/* MID_PEERLIST */

    (*env)->DeleteLocalRef(env, charsetName);

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);
#else
    const char *my_peer_name_str = NULL;
    my_peer_name_str = (*env)->GetStringUTFChars(env, name, NULL);

    res = tox_group_self_set_name(tox_global,
            (uint32_t)group_number,
            (uint8_t *)my_peer_name_str, (size_t)strlen(my_peer_name_str),
            &error);

/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global != NULL)
    {
        if (tox_jni_activated_ngcmid) {
            bool unused = mid_self_set_name(mid_peerlist_global, tox_global, (uint32_t)group_number, (uint8_t *)my_peer_name_str, (size_t)strlen(my_peer_name_str));
        }
    }
#endif
/* MID_PEERLIST */

    (*env)->ReleaseStringUTFChars(env, name, my_peer_name_str);
#endif

    if(error != TOX_ERR_GROUP_SELF_NAME_SET_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1self_1get_1public_1key(JNIEnv *env, jobject thiz,
        jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jstring)NULL;
#else
    jstring result;

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    uint8_t key_bin[TOX_GROUP_PEER_PUBLIC_KEY_SIZE];
    CLEAR(key_bin);
    Tox_Err_Group_Self_Query error;
    bool res = tox_group_self_get_public_key(tox_global, (uint32_t)group_number, key_bin, &error);

    if(res == false)
    {
        result = (*env)->NewStringUTF(env, "-1"); // C style string to Java String
    }
    else
    {
        char key_hex[TOX_GROUP_PEER_PUBLIC_KEY_SIZE*2 + 1];
        CLEAR(key_hex);
        toxgppk_bin_to_hex(key_bin, key_hex);
        key_hex[TOX_GROUP_PEER_PUBLIC_KEY_SIZE * 2] = '\0'; // fix to correct size of public key
        result = (*env)->NewStringUTF(env, key_hex); // C style string to Java String
    }

    return result;
#endif
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1join(JNIEnv *env, jobject thiz,
        jobject chat_id_buffer, jlong chat_id_length, jobject my_peer_name, jobject password)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    uint8_t *chat_id_buffer_c = NULL;
    long capacity = 0;

    if(chat_id_buffer == NULL)
    {
        return (jlong)-21;
    }

    if(my_peer_name == NULL)
    {
        return (jlong)-22;
    }

    chat_id_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, chat_id_buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, chat_id_buffer);

    if (capacity != TOX_GROUP_CHAT_ID_SIZE)
    {
        return (jlong)-23;
    }

    Tox_Err_Group_Join error;
    uint32_t res = 0;

#ifdef JAVA_LINUX
    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)my_peer_name);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");
    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");

    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)my_peer_name, getBytes, charsetName);
    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    jbyte* pBytes2 = NULL;
    jbyteArray stringJbytes2 = NULL;
    jsize plength2 = 0;
    if (password != NULL)
    {
        stringJbytes2 = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)password, getBytes, charsetName);
        plength2 = (*env)->GetArrayLength(env, stringJbytes2);
        pBytes2 = (*env)->GetByteArrayElements(env, stringJbytes2, NULL);
    }

    res = tox_group_join(tox_global,
                         chat_id_buffer_c,
                         (uint8_t *)pBytes, (size_t)plength,
                         (uint8_t *)pBytes2, (size_t)plength2,
                         &error);

    (*env)->DeleteLocalRef(env, charsetName);

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);
    if (password != NULL)
    {
        (*env)->ReleaseByteArrayElements(env, stringJbytes2, pBytes2, JNI_ABORT);
        (*env)->DeleteLocalRef(env, stringJbytes2);
    }
#else
    const char *my_peer_name_str = NULL;
    my_peer_name_str = (*env)->GetStringUTFChars(env, my_peer_name, NULL);

    const char *password_str = NULL;
    size_t password_str_len = 0;

    if (password != NULL)
    {
        password_str = (*env)->GetStringUTFChars(env, password, NULL);
        password_str_len = (size_t)strlen(password_str);
    }

    res = tox_group_join(tox_global,
                         chat_id_buffer_c,
                         (uint8_t *)my_peer_name_str, (size_t)strlen(my_peer_name_str),
                         (uint8_t *)password_str, password_str_len,
                         &error);

    (*env)->ReleaseStringUTFChars(env, my_peer_name, my_peer_name_str);
    if (password != NULL)
    {
        (*env)->ReleaseStringUTFChars(env, password, password_str);
    }
#endif


    if(error != TOX_ERR_GROUP_JOIN_OK)
    {
        if(error == TOX_ERR_GROUP_JOIN_INIT)
        {
            dbg(0, "tox_group_join:TOX_ERR_GROUP_JOIN_INIT");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_GROUP_JOIN_BAD_CHAT_ID)
        {
            dbg(0, "tox_group_join:TOX_ERR_GROUP_JOIN_BAD_CHAT_ID");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_GROUP_JOIN_EMPTY)
        {
            dbg(0, "tox_group_join:TOX_ERR_GROUP_JOIN_EMPTY");
            return (jlong)-3;
        }
        else if(error == TOX_ERR_GROUP_JOIN_TOO_LONG)
        {
            dbg(0, "tox_group_join:TOX_ERR_GROUP_JOIN_TOO_LONG");
            return (jlong)-4;
        }
        else if(error == TOX_ERR_GROUP_JOIN_PASSWORD)
        {
            dbg(0, "tox_group_join:TOX_ERR_GROUP_JOIN_PASSWORD");
            return (jlong)-5;
        }
        else if(error == TOX_ERR_GROUP_JOIN_CORE)
        {
            dbg(0, "tox_group_join:TOX_ERR_GROUP_JOIN_CORE");
            return (jlong)-6;
        }
        else
        {
            dbg(0, "tox_group_join:*OTHER ERROR*");
            return (jlong)-99;
        }
    }

    return (jlong)res;
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1savedpeer_1get_1public_1key(JNIEnv *env, jobject thiz,
        jlong group_number, jlong slot_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jstring)NULL;
#else
    jstring result;

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    uint8_t key_bin[TOX_GROUP_PEER_PUBLIC_KEY_SIZE];
    CLEAR(key_bin);
    Tox_Err_Group_Peer_Query error;
    bool res = tox_group_savedpeer_get_public_key(tox_global, (uint32_t)group_number, (uint32_t)slot_number, key_bin, &error);

    if(res == false)
    {
        result = (*env)->NewStringUTF(env, "-1"); // C style string to Java String
    }
    else
    {
        char key_hex[TOX_GROUP_PEER_PUBLIC_KEY_SIZE*2 + 1];
        CLEAR(key_hex);
        toxgppk_bin_to_hex(key_bin, key_hex);
        key_hex[TOX_GROUP_PEER_PUBLIC_KEY_SIZE * 2] = '\0'; // fix to correct size of public key
        result = (*env)->NewStringUTF(env, key_hex); // C style string to Java String
    }

    return result;
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1peer_1get_1public_1key(JNIEnv *env, jobject thiz,
        jlong group_number, jlong peer_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jstring)NULL;
#else
    jstring result;

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    uint8_t key_bin[TOX_GROUP_PEER_PUBLIC_KEY_SIZE];
    CLEAR(key_bin);
    Tox_Err_Group_Peer_Query error;
    bool res = tox_group_peer_get_public_key(tox_global, (uint32_t)group_number, (uint32_t)peer_id, key_bin, &error);

    if(res == false)
    {
        result = (*env)->NewStringUTF(env, "-1"); // C style string to Java String
    }
    else
    {
        char key_hex[TOX_GROUP_PEER_PUBLIC_KEY_SIZE*2 + 1];
        CLEAR(key_hex);
        toxgppk_bin_to_hex(key_bin, key_hex);
        key_hex[TOX_GROUP_PEER_PUBLIC_KEY_SIZE * 2] = '\0'; // fix to correct size of public key
        result = (*env)->NewStringUTF(env, key_hex); // C style string to Java String
    }

    return result;
#endif
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1peer_1by_1public_1key(JNIEnv *env, jobject thiz,
        jlong group_number, jobject public_key_str)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-1;
#else

    if(tox_global == NULL)
    {
        return (jlong)-1;
    }

    unsigned char public_key_bin[TOX_PUBLIC_KEY_SIZE];
    char *public_key_str2 = NULL;
    const char *s = NULL;

    if(public_key_str == NULL)
    {
        return (jlong)-1;
    }

    s = (*env)->GetStringUTFChars(env, public_key_str, NULL);

    if(s == NULL)
    {
        (*env)->ReleaseStringUTFChars(env, public_key_str, s);
        return (jlong)-1;
    }

    public_key_str2 = strdup(s);
    (*env)->ReleaseStringUTFChars(env, public_key_str, s);
    toxpk_hex_to_bin(public_key_bin, public_key_str2);
    Tox_Err_Group_Peer_Query error;
    uint32_t peernum = tox_group_peer_by_public_key(tox_global, (uint32_t)group_number, (uint8_t *)public_key_bin, &error);

    if(public_key_str2)
    {
        free(public_key_str2);
    }

    if(error != TOX_ERR_GROUP_PEER_QUERY_OK)
    {
        return (jlong)-1;
    }
    else
    {
        return (jlong)peernum;
    }
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1peer_1get_1name(JNIEnv *env, jobject thiz,
        jlong group_number, jlong peer_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jstring)NULL;
#else

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    Tox_Err_Group_Peer_Query error;
    size_t length = tox_group_peer_get_name_size(tox_global, (uint32_t)group_number, (uint32_t)peer_id, &error);

    if(error != TOX_ERR_GROUP_PEER_QUERY_OK)
    {
        return (jstring)NULL;
    }
    else
    {
        char title[length + 1];
        CLEAR(title);
        bool res = tox_group_peer_get_name(tox_global, (uint32_t)group_number, (uint32_t)peer_id, (uint8_t *)title, &error);

        if(res == false)
        {
            return (*env)->NewStringUTF(env, "-1"); // C style string to Java String
        }
        else
        {
            jstring js1 = c_safe_string_from_java((char *)title, length);
            return js1;
        }
    }
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1name(JNIEnv *env, jobject thiz,
        jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jstring)NULL;
#else

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    Tox_Err_Group_State_Queries error;
    size_t length = tox_group_get_name_size(tox_global, (uint32_t)group_number, &error);

    if(error != TOX_ERR_GROUP_STATE_QUERIES_OK)
    {
        return (jstring)NULL;
    }
    else
    {
        char title[length + 1];
        CLEAR(title);
        bool res = tox_group_get_name(tox_global, (uint32_t)group_number, (uint8_t *)title, &error);

        if(res == false)
        {
            return (*env)->NewStringUTF(env, "-1"); // C style string to Java String
        }
        else
        {
            jstring js1 = c_safe_string_from_java((char *)title, length);
            return js1;
        }
    }
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1topic(JNIEnv *env, jobject thiz,
        jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jstring)NULL;
#else

    if(tox_global == NULL)
    {
        return (jstring)NULL;
    }

    Tox_Err_Group_State_Queries error;
    size_t length = tox_group_get_topic_size(tox_global, (uint32_t)group_number, &error);

    if(error != TOX_ERR_GROUP_STATE_QUERIES_OK)
    {
        return (jstring)NULL;
    }
    else
    {
        char title[length + 1];
        CLEAR(title);
        bool res = tox_group_get_topic(tox_global, (uint32_t)group_number, (uint8_t *)title, &error);

        if(res == false)
        {
            return (*env)->NewStringUTF(env, "-1"); // C style string to Java String
        }
        else
        {
            jstring js1 = c_safe_string_from_java((char *)title, length);
            return js1;
        }
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mod_1kick_1peer(JNIEnv *env, jobject thiz, jlong group_number,
            jlong peer_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    /*
     * IMPORTANT: The peer that INITIATES a kick does NOT receive the
     * group_moderation or group_peer_exit event (see tox.h).
     * Therefore the middleware cannot auto-delete the kicked peer on the
     * kicker's side. We must:
     *   1. Get the kicked peer's identity key BEFORE the kick
     *      (after the kick, the peer is no longer queryable in Toxcore)
     *   2. Perform the kick
     *   3. Explicitly delete the kicked peer from the middleware roster
     */
    uint8_t kicked_identity_key[TOX_GROUP_PEER_PUBLIC_KEY_SIZE];
    bool have_kicked_key = false;

    Tox_Err_Group_Peer_Query pq_error;
    if (tox_group_peer_get_public_key(tox_global, (uint32_t)group_number,
                                      (uint32_t)peer_id, kicked_identity_key, &pq_error))
    {
        if (pq_error == TOX_ERR_GROUP_PEER_QUERY_OK)
        {
            have_kicked_key = true;
        }
    }

    Tox_Err_Group_Mod_Kick_Peer error;
    uint32_t res = tox_group_mod_kick_peer(tox_global, (uint32_t)group_number, (uint32_t)peer_id, &error);

    if (error != TOX_ERR_GROUP_MOD_KICK_PEER_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        /*
         * Kick succeeded. Explicitly remove the kicked peer from the
         * middleware persistent roster. Without this, the kicked peer
         * would remain in the roster forever on the kicker's side.
         */
/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
        if ((mid_peerlist_global != NULL) && (have_kicked_key))
        {
            if (tox_jni_activated_ngcmid) {
                uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE];
                Tox_Err_Group_State_Queries sq_error;
                if (tox_group_get_chat_id(tox_global, (uint32_t)group_number, chat_id, &sq_error))
                {
                    if (sq_error == TOX_ERR_GROUP_STATE_QUERIES_OK)
                    {
                        bool mid_del_res = mid_delete_peer_by_identity(mid_peerlist_global,
                                                                       chat_id,
                                                                       kicked_identity_key);
#ifdef NGCMID_DEBUG
                        dbg(9, "MID_PEERLIST:mod_kick_peer:deleted kicked peer from roster:res=%d", (int)mid_del_res);
#endif
                    }
                }
            }
        }
#endif
/* MID_PEERLIST */
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mod_1set_1role(JNIEnv *env, jobject thiz, jlong group_number,
            jlong peer_id, jint role)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Mod_Set_Role error;
    uint32_t res = tox_group_mod_set_role(tox_global, (uint32_t)group_number, (uint32_t)peer_id, (Tox_Group_Role)role, &error);

    if (error != TOX_ERR_GROUP_MOD_SET_ROLE_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1peer_1limit(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_State_Queries error;
    uint16_t res = tox_group_get_peer_limit(tox_global, (uint32_t)group_number, &error);

    if (error != TOX_ERR_GROUP_STATE_QUERIES_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1voice_1state(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_State_Queries error;
    uint16_t res = tox_group_get_voice_state(tox_global, (uint32_t)group_number, &error);

    if (error != TOX_ERR_GROUP_STATE_QUERIES_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1founder_1set_1voice_1state(JNIEnv *env, jobject thiz, jlong group_number, jint voice_state)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Founder_Set_Voice_State error;
    bool res = tox_group_founder_set_voice_state(tox_global, (uint32_t)group_number, (Tox_Group_Voice_State)voice_state, &error);

    if (error != TOX_ERR_GROUP_FOUNDER_SET_VOICE_STATE_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1founder_1set_1peer_1limit(JNIEnv *env, jobject thiz, jlong group_number,
            jint max_peers)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    if ((max_peers > UINT16_MAX) || (max_peers < 1))
    {
        return (jint)-98;
    }

    Tox_Err_Group_Founder_Set_Peer_Limit error;
    bool res = tox_group_founder_set_peer_limit(tox_global, (uint32_t)group_number, (uint16_t)max_peers, &error);

    if (error != TOX_ERR_GROUP_FOUNDER_SET_PEER_LIMIT_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1peer_1get_1connection_1status(JNIEnv *env, jobject thiz, jlong group_number,
            jlong peer_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Peer_Query error;
    uint32_t res = tox_group_peer_get_connection_status(tox_global, (uint32_t)group_number, (uint32_t)peer_id, &error);

    if (error != TOX_ERR_GROUP_PEER_QUERY_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1self_1get_1role(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Self_Query error;
    uint32_t res = tox_group_self_get_role(tox_global, (uint32_t)group_number, &error);

    if (error != TOX_ERR_GROUP_SELF_QUERY_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1peer_1get_1role(JNIEnv *env, jobject thiz, jlong group_number, jlong peer_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Peer_Query error;
    Tox_Group_Role peer_role = tox_group_peer_get_role(tox_global, (uint32_t)group_number, (uint32_t)peer_id, &error);

    if (error != TOX_ERR_GROUP_PEER_QUERY_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)peer_role;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1chat_1id(JNIEnv *env, jobject thiz,
        jlong group_number, jobject chat_id_buffer)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    uint8_t *chat_id_buffer_c = NULL;
    long capacity = 0;

    if(chat_id_buffer == NULL)
    {
        return (jint)-21;
    }

    chat_id_buffer_c = jni_direct_buffer(env, chat_id_buffer, TOX_GROUP_CHAT_ID_SIZE);
    (void)capacity;

    if(chat_id_buffer_c == NULL)
    {
        return (jint)-21;
    }

    bool res = tox_group_get_chat_id(tox_global, (uint32_t)group_number, (uint8_t *)chat_id_buffer_c, NULL);

    if(res == true)
    {
        return (jint)0;
    }
    else
    {
        return (jint)-1;
    }
#endif
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1by_1chat_1id(JNIEnv *env, jobject thiz,
        jobject chat_id_buffer)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    uint8_t *chat_id_buffer_c = NULL;
    long capacity = 0;

    if(chat_id_buffer == NULL)
    {
        return (jlong)-21;
    }

    chat_id_buffer_c = jni_direct_buffer(env, chat_id_buffer, TOX_GROUP_CHAT_ID_SIZE);
    (void)capacity;

    if(chat_id_buffer_c == NULL)
    {
        return (jlong)-21;
    }

    long res = tox_group_by_chat_id(tox_global, (uint8_t *)chat_id_buffer_c, NULL);

    if(res == (long)(UINT32_MAX))
    {
        return (jlong)-1;
    }
    else
    {
        return (jlong)res;
    }
#endif
}

JNIEXPORT jlongArray JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1grouplist(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return NULL;
    }

    uint32_t numgroups = tox_group_get_number_groups(tox_global);
    size_t memsize = (numgroups * sizeof(uint32_t));
    uint32_t *groups_list = malloc(memsize);
    uint32_t *groups_list_iter = groups_list;
    jlongArray result;
    tox_group_get_grouplist(tox_global, groups_list);
    result = (*env)->NewLongArray(env, numgroups);

    if(result == NULL)
    {
        // TODO this would be bad!!
    }

    jlong buffer[numgroups];
    size_t i = 0;

    for(i=0; i<numgroups; i++)
    {
        buffer[i] = (long)groups_list_iter[i];
    }

    (*env)->SetLongArrayRegion(env, result, 0, numgroups, buffer);

    if(groups_list)
    {
        free(groups_list);
    }

    return result;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1number_1groups(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    uint32_t res = tox_group_get_number_groups(tox_global);
    return (jlong)res;
#endif
}

JNIEXPORT jlongArray JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1peerlist(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
    Tox_Err_Group_Peer_Query error;
    size_t numpeers = tox_group_peer_count(tox_global, (uint32_t)group_number, &error);
    if (error != TOX_ERR_GROUP_PEER_QUERY_OK)
    {
        return NULL;
    }

    size_t memsize = (numpeers * sizeof(uint32_t));
    uint32_t *peer_list = malloc(memsize);
    uint32_t *peer_list_iter = peer_list;
    jlongArray result;
    Tox_Err_Group_Peer_Query error2;
    tox_group_get_peerlist(tox_global, (uint32_t)group_number, peer_list, &error2);

    if (error2 != TOX_ERR_GROUP_PEER_QUERY_OK)
    {
        if(peer_list)
        {
            free(peer_list);
        }
        return NULL;
    }

    result = (*env)->NewLongArray(env, numpeers);

    if(result == NULL)
    {
        // TODO this would be bad!!
    }

    jlong buffer[numpeers];
    size_t i = 0;

    for(i=0; i<numpeers; i++)
    {
        buffer[i] = (long)peer_list_iter[i];
    }

    (*env)->SetLongArrayRegion(env, result, 0, numpeers, buffer);

    if(peer_list)
    {
        free(peer_list);
    }

    return result;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1peer_1count(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    Tox_Err_Group_Peer_Query error;
    size_t res = tox_group_peer_count(tox_global, (uint32_t)group_number, &error);
    if (error != TOX_ERR_GROUP_PEER_QUERY_OK)
    {
        return (jlong)-98;
    }
    else
    {
        return (jlong)res;
    }
#endif
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1offline_1peer_1count(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    Tox_Err_Group_Peer_Query error;
    size_t res = tox_group_offline_peer_count(tox_global, (uint32_t)group_number, &error);
    if (error != TOX_ERR_GROUP_PEER_QUERY_OK)
    {
        return (jlong)-98;
    }
    else
    {
        return (jlong)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1privacy_1state(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_State_Queries error;
    uint32_t res = tox_group_get_privacy_state(tox_global, (uint32_t)group_number, &error);

    if (error != TOX_ERR_GROUP_STATE_QUERIES_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1is_1connected(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Is_Connected error;
    int32_t res = tox_group_is_connected(tox_global, (uint32_t)group_number, &error);

    if (error != TOX_ERR_GROUP_IS_CONNECTED_OK)
    {
        return (jint)(-99);
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1ngc_1video_1decode(JNIEnv *env, jobject thiz,
        jbyteArray encoded_frame_bytes,
        jint encoded_frame_size_bytes,
        jint width, jint height,
        jbyteArray y,
        jbyteArray u,
        jbyteArray v,
        jint flush_decoder
        )
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    if(global_toxav_valid != true)
    {
        return (jint)-99;
    }

    if (tox_av_ngc_vcoders_global == NULL)
    {
        return (jint)-99;
    }

    if ((y == NULL) || (u == NULL) || (v == NULL) || (encoded_frame_bytes == NULL))
    {
        return (jint)-21;
    }

    /* the decoded frame is written into y, u and v: they must hold a
     * frame of width x height, and the input must be as long as Java says */
    if ((width <= 0) || (height <= 0) || (width > 0xffff) || (height > 0xffff)
            || (encoded_frame_size_bytes <= 0)
            || ((*env)->GetArrayLength(env, encoded_frame_bytes) < encoded_frame_size_bytes)
            || ((jlong)(*env)->GetArrayLength(env, y) < ((jlong)width * height))
            || ((jlong)(*env)->GetArrayLength(env, u) < ((jlong)(width / 2) * (height / 2)))
            || ((jlong)(*env)->GetArrayLength(env, v) < ((jlong)(width / 2) * (height / 2))))
    {
        return (jint)-21;
    }

    jbyte *y_c = (*env)->GetByteArrayElements(env, y, 0);
    jbyte *u_c = (*env)->GetByteArrayElements(env, u, 0);
    jbyte *v_c = (*env)->GetByteArrayElements(env, v, 0);
    jbyte *enc_c = (*env)->GetByteArrayElements(env, encoded_frame_bytes, 0);

    int32_t y_stride;
    int32_t u_stride;
    int32_t v_stride;
    bool res = toxav_ngc_video_decode(tox_av_ngc_vcoders_global,
                                      (uint8_t *)enc_c, encoded_frame_size_bytes,
                                      width, height,
                                      (uint8_t *)y_c, (uint8_t *)u_c, (uint8_t *)v_c,
                                      &y_stride, &u_stride, &v_stride,
                                      flush_decoder);

    (*env)->ReleaseByteArrayElements(env, y, y_c, 0); /* copy back the contents and free the copy */
    (*env)->ReleaseByteArrayElements(env, u, u_c, 0); /* copy back the contents and free the copy */
    (*env)->ReleaseByteArrayElements(env, v, v_c, 0); /* copy back the contents and free the copy */
    (*env)->ReleaseByteArrayElements(env, encoded_frame_bytes, enc_c, JNI_ABORT); /* abort to not copy back contents */

    if(res == true)
    {
        return (jint)y_stride;
    }
    else
    {
        return (jint)-1;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1ngc_1video_1encode(JNIEnv *env, jobject thiz,
        jint vbitrate, jint max_quantizer,
        jint width, jint height,
        jbyteArray y, jint y_bytes,
        jbyteArray u, jint u_bytes,
        jbyteArray v, jint v_bytes,
        jbyteArray encoded_frame_bytes)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    if(global_toxav_valid != true)
    {
        return (jint)-99;
    }

    if (tox_av_ngc_vcoders_global == NULL)
    {
        return (jint)-99;
    }

    if ((y == NULL) || (u == NULL) || (v == NULL) || (encoded_frame_bytes == NULL))
    {
        return (jint)-21;
    }

    /* y, u and v must hold a frame of width x height, and the result
     * array the largest frame that toxav_ngc_video_encode() gives back */
    if ((width <= 0) || (height <= 0) || (width > 0xffff) || (height > 0xffff)
            || ((jlong)(*env)->GetArrayLength(env, y) < ((jlong)width * height))
            || ((jlong)(*env)->GetArrayLength(env, u) < ((jlong)(width / 2) * (height / 2)))
            || ((jlong)(*env)->GetArrayLength(env, v) < ((jlong)(width / 2) * (height / 2)))
            || ((*env)->GetArrayLength(env, encoded_frame_bytes) < NGC_VIDEO_MAX_ENCODED_FRAME_BYTES))
    {
        return (jint)-21;
    }

    jbyte *y_c = (*env)->GetByteArrayElements(env, y, 0);
    jbyte *u_c = (*env)->GetByteArrayElements(env, u, 0);
    jbyte *v_c = (*env)->GetByteArrayElements(env, v, 0);
    jbyte *enc_c = (*env)->GetByteArrayElements(env, encoded_frame_bytes, 0);

    uint32_t encoded_frame_size_bytes = 0;
    bool res = toxav_ngc_video_encode(tox_av_ngc_vcoders_global,
                                      vbitrate,
                                      max_quantizer,
                                      width, height,
                                      (const uint8_t *)y_c, (const uint8_t *)u_c, (const uint8_t *)v_c,
                                      (uint8_t *)enc_c, &encoded_frame_size_bytes);
    (*env)->ReleaseByteArrayElements(env, y, y_c, JNI_ABORT); /* abort to not copy back contents */
    (*env)->ReleaseByteArrayElements(env, u, u_c, JNI_ABORT); /* abort to not copy back contents */
    (*env)->ReleaseByteArrayElements(env, v, v_c, JNI_ABORT); /* abort to not copy back contents */
    (*env)->ReleaseByteArrayElements(env, encoded_frame_bytes, enc_c, 0); /* copy back the contents and free the copy */

    if(res == true)
    {
        return (jint)encoded_frame_size_bytes;
    }
    else
    {
        return (jint)-1;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1ngc_1audio_1encode(JNIEnv *env, jobject thiz,
        jbyteArray pcm,
        jint sample_count_per_frame,
        jbyteArray encoded_frame_bytes)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    if(global_toxav_valid != true)
    {
        return (jint)-99;
    }

    if (tox_av_ngc_acoders_global == NULL)
    {
        return (jint)-99;
    }

    if ((pcm == NULL) || (encoded_frame_bytes == NULL))
    {
        return (jint)-21;
    }

    if ((sample_count_per_frame <= 0) || (sample_count_per_frame > NGC_AUDIO_MAX_SAMPLES_PER_FRAME)
            || ((jlong)(*env)->GetArrayLength(env, pcm) < ((jlong)sample_count_per_frame * 2 * ngc_audio_channels_global)))
    {
        return (jint)-21;
    }

    jbyte *pcm_c = (*env)->GetByteArrayElements(env, pcm, 0);

    /* toxav_ngc_audio_encode() can write up to a full custom packet. The
     * array from Java can be smaller, so encode into our own buffer. */
    uint8_t enc_c[TOX_MAX_CUSTOM_PACKET_SIZE];
    uint32_t encoded_frame_size_bytes = 0;
    bool res = toxav_ngc_audio_encode(tox_av_ngc_acoders_global,
                                      (const int16_t *)pcm_c,
                                      (const int32_t)sample_count_per_frame,
                                      (uint8_t *)enc_c, &encoded_frame_size_bytes);
    (*env)->ReleaseByteArrayElements(env, pcm, pcm_c, JNI_ABORT); /* abort to not copy back contents */

    if((res == true) && ((jlong)encoded_frame_size_bytes <= (jlong)(*env)->GetArrayLength(env, encoded_frame_bytes)))
    {
        (*env)->SetByteArrayRegion(env, encoded_frame_bytes, 0, (jsize)encoded_frame_size_bytes, (const jbyte *)enc_c);
    }
    else
    {
        res = false;
    }

    if(res == true)
    {
        return (jint)encoded_frame_size_bytes;
    }
    else
    {
        return (jint)-1;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1ngc_1audio_1decode(JNIEnv *env, jobject thiz,
        jbyteArray encoded_frame_bytes,
        jint encoded_frame_size_bytes,
        jbyteArray pcm_decoded
        )
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    if(global_toxav_valid != true)
    {
        return (jint)-99;
    }

    if (tox_av_ngc_acoders_global == NULL)
    {
        return (jint)-99;
    }

    if ((pcm_decoded == NULL) || (encoded_frame_bytes == NULL))
    {
        return (jint)-21;
    }

    /* toxav_ngc_audio_decode() can write the longest opus frame (120 ms) */
    if ((encoded_frame_size_bytes <= 0)
            || ((*env)->GetArrayLength(env, encoded_frame_bytes) < encoded_frame_size_bytes)
            || ((jlong)(*env)->GetArrayLength(env, pcm_decoded) <
                ((jlong)NGC_AUDIO_MAX_SAMPLES_PER_FRAME * 2 * ngc_audio_channels_global)))
    {
        return (jint)-21;
    }

    jbyte *pcm_decoded_c = (*env)->GetByteArrayElements(env, pcm_decoded, 0);
    jbyte *enc_c = (*env)->GetByteArrayElements(env, encoded_frame_bytes, 0);

    int samples_decoded = toxav_ngc_audio_decode(tox_av_ngc_acoders_global,
                                                (const uint8_t *)enc_c, encoded_frame_size_bytes,
                                                (int16_t *)pcm_decoded_c);

    (*env)->ReleaseByteArrayElements(env, pcm_decoded, pcm_decoded_c, 0); /* copy back the contents and free the copy */
    (*env)->ReleaseByteArrayElements(env, encoded_frame_bytes, enc_c, JNI_ABORT); /* abort to not copy back contents */

    if(samples_decoded > 0)
    {
        return (jint)samples_decoded;
    }
    else
    {
        return (jint)-1;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1send_1custom_1packet(JNIEnv *env, jobject thiz, jlong group_number,
        jint lossless, jbyteArray data, jint data_length)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    bool lossless_b = false;
    if (lossless == 1)
    {
        lossless_b = true;
    }

    jbyte *data2 = (*env)->GetByteArrayElements(env, data, 0);
    Tox_Err_Group_Send_Custom_Packet error;
    bool res = tox_group_send_custom_packet(tox_global,
                                            (uint32_t)group_number,
                                            lossless_b,
                                            (const uint8_t *)data2,
                                            (size_t)data_length,
                                            &error);
    (*env)->ReleaseByteArrayElements(env, data, data2, JNI_ABORT); /* abort to not copy back contents */

    if (error != TOX_ERR_GROUP_SEND_CUSTOM_PACKET_OK)
    {
        return (jint)(-99);
    }
    else
    {
        return (jint)res;
    }
#endif
}

bool tox_group_send_custom_private_packet(const Tox *tox, uint32_t group_number, uint32_t peer_id, bool lossless,
        const uint8_t *data, size_t length,
        Tox_Err_Group_Send_Custom_Private_Packet *error);

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1send_1custom_1private_1packet(JNIEnv *env, jobject thiz, jlong group_number,
        jlong peer_id, jint lossless, jbyteArray data, jint data_length)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    bool lossless_b = false;
    if (lossless == 1)
    {
        lossless_b = true;
    }

    jbyte *data2 = (*env)->GetByteArrayElements(env, data, 0);
    Tox_Err_Group_Send_Custom_Private_Packet error;
    bool res = tox_group_send_custom_private_packet(tox_global,
                                            (uint32_t)group_number,
                                            (uint32_t)peer_id,
                                            lossless_b,
                                            (const uint8_t *)data2,
                                            (size_t)data_length,
                                            &error);
    (*env)->ReleaseByteArrayElements(env, data, data2, JNI_ABORT); /* abort to not copy back contents */

    if (error != TOX_ERR_GROUP_SEND_CUSTOM_PRIVATE_PACKET_OK)
    {
        return (jint)(-99);
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1reconnect(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Reconnect error;
    bool res = tox_group_reconnect(tox_global, (uint32_t)group_number, &error);

    if (error != TOX_ERR_GROUP_RECONNECT_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1invite_1friend(JNIEnv *env, jobject thiz, jlong group_number, jlong friend_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if(tox_global == NULL)
    {
        return (jint)-99;
    }

    Tox_Err_Group_Invite_Friend error;
    bool res = tox_group_invite_friend(tox_global, (uint32_t)group_number, (uint32_t)friend_number, &error);

    if (error != TOX_ERR_GROUP_INVITE_FRIEND_OK)
    {
        return (jint)(-(error));
    }
    else
    {
        return (jint)res;
    }
#endif
}

JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1get_1peer_1connection_1ip(JNIEnv *env, jobject thiz,
        jlong group_number, jlong peer_id)
{
    TRACE_LOGGER();
    if(tox_global == NULL)
    {
        return NULL;
    }

/*
    const int ipv6_strlen_max = 39;
    const int port_strlen_max = 5;
    const int space_char_strlen_max = 1;
    const int max_tcp_relays_per_friend = 6;
    const int max_length = ((ipv6_strlen_max + space_char_strlen_max + port_strlen_max + 2) * max_tcp_relays_per_friend) + 10;
*/
// compiler hates humanity, so its a define now. silly.
#define IP_STR_MAX_STR_LEN (((39 + 1 + 5 + 2) * 6) + 10)
    char ip_str[IP_STR_MAX_STR_LEN + 1];
    CLEAR(ip_str);
    tox_group_get_peer_connection_ip(tox_global, (uint32_t)group_number, (uint32_t)peer_id, (uint8_t *)ip_str);
    jstring js1 = c_safe_string_from_java((char *)ip_str, IP_STR_MAX_STR_LEN);
    return js1;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1new(JNIEnv *env, jobject thiz,
        jint privacy_state, jobject group_name, jobject my_peer_name)
{
    TRACE_LOGGER();

#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else

    if(tox_global == NULL)
    {
        return (jlong)-99;
    }

    if(group_name == NULL)
    {
        return (jlong)-21;
    }

    if(my_peer_name == NULL)
    {
        return (jlong)-22;
    }

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)group_name);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");
    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");

    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)group_name, getBytes, charsetName);
    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    const jbyteArray stringJbytes2 = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)my_peer_name, getBytes, charsetName);
    const jsize plength2 = (*env)->GetArrayLength(env, stringJbytes2);
    jbyte* pBytes2 = (*env)->GetByteArrayElements(env, stringJbytes2, NULL);

    Tox_Err_Group_New error;
    uint32_t res = tox_group_new(tox_global, privacy_state,
                    (uint8_t *)pBytes, (size_t)plength,
                    (uint8_t *)pBytes2, (size_t)plength2,
                    &error);

    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if ((error == TOX_ERR_GROUP_NEW_OK) && (mid_peerlist_global != NULL))
    {
        if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
            dbg(9, "MID_PEERLIST:tox_group_new:calling mid_on_group_self_join:g=%u", res);
#endif
            mid_on_group_self_join(mid_peerlist_global, tox_global, res,
                                (const uint8_t *)pBytes2, (size_t)plength2);
        }
    }
#endif
    /* MID_PEERLIST */

    (*env)->DeleteLocalRef(env, charsetName);

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);
    (*env)->ReleaseByteArrayElements(env, stringJbytes2, pBytes2, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes2);

#else

    Tox_Err_Group_New error;

    const char *group_name_str = NULL;
    group_name_str = (*env)->GetStringUTFChars(env, group_name, NULL);

    const char *my_peer_name_str = NULL;
    my_peer_name_str = (*env)->GetStringUTFChars(env, my_peer_name, NULL);

    uint32_t res = tox_group_new(tox_global, privacy_state,
                    (uint8_t *)group_name_str, (size_t)strlen(group_name_str),
                    (uint8_t *)my_peer_name_str, (size_t)strlen(my_peer_name_str),
                    &error);

    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if ((error == TOX_ERR_GROUP_NEW_OK) && (mid_peerlist_global != NULL))
    {
        if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
            dbg(9, "MID_PEERLIST:tox_group_new:calling mid_on_group_self_join:g=%u", res);
#endif
            mid_on_group_self_join(mid_peerlist_global, tox_global, res,
                                (const uint8_t *)my_peer_name_str, (size_t)strlen(my_peer_name_str));
        }
    }
#endif
    /* MID_PEERLIST */

    (*env)->ReleaseStringUTFChars(env, group_name, group_name_str);
    (*env)->ReleaseStringUTFChars(env, my_peer_name, my_peer_name_str);

#endif

    if(error != TOX_ERR_GROUP_NEW_OK)
    {
        dbg(0, "tox_group_new:Tox_Err_Group_New errnum=%d", (-(error)));
        return (jlong)(-(error));
    }

    return (jlong)res;
#endif
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1invite_1accept(JNIEnv *env, jobject thiz,
        jlong friend_number, jobject invite_data_buffer, jlong invite_data_length, jobject my_peer_name, jobject password)
{
    TRACE_LOGGER();

#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if(tox_global == NULL)
    {
        return (jlong)-2;
    }

    if(my_peer_name == NULL)
    {
        return (jlong)-22;
    }

    uint8_t *invite_data_buffer_c = NULL;
    long capacity = 0;

    if(invite_data_buffer == NULL)
    {
        return (jlong)-21;
    }

    invite_data_buffer_c = (uint8_t *)(*env)->GetDirectBufferAddress(env, invite_data_buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, invite_data_buffer);

    /*
     * SECURITY FIX: Validate that the requested length does not exceed the actual capacity
     * of the direct buffer. Passing a length larger than the capacity causes a Heap-Buffer-Overflow
     * (Out-Of-Bounds Read) inside tox_group_invite_accept.
     */
    if (invite_data_length < 0 || (size_t)invite_data_length > (size_t)capacity) {
        dbg(0, "tox_group_invite_accept:ERROR:invite_data_length (%lld) exceeds buffer capacity (%ld)", (long long)invite_data_length, capacity);
        return (jlong)-23;
    }

    Tox_Err_Group_Invite_Accept error;
    uint32_t res = 0;

#ifdef JAVA_LINUX
    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)my_peer_name);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");
    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");

    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)my_peer_name, getBytes, charsetName);
    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    jbyte* pBytes2 = NULL;
    jbyteArray stringJbytes2 = NULL;
    jsize plength2 = 0;
    if (password != NULL)
    {
        stringJbytes2 = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)password, getBytes, charsetName);
        plength2 = (*env)->GetArrayLength(env, stringJbytes2);
        pBytes2 = (*env)->GetByteArrayElements(env, stringJbytes2, NULL);
    }

    res = tox_group_invite_accept(tox_global, (uint32_t)friend_number,
                                 invite_data_buffer_c, (size_t)invite_data_length,
                                 (uint8_t *)pBytes, (size_t)plength,
                                 (uint8_t *)pBytes2, (size_t)plength2,
                                 &error);

    (*env)->DeleteLocalRef(env, charsetName);

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);
    if (password != NULL)
    {
        (*env)->ReleaseByteArrayElements(env, stringJbytes2, pBytes2, JNI_ABORT);
        (*env)->DeleteLocalRef(env, stringJbytes2);
    }
#else
    const char *my_peer_name_str = NULL;
    my_peer_name_str = (*env)->GetStringUTFChars(env, my_peer_name, NULL);

    const char *password_str = NULL;
    size_t password_str_len = 0;

    if (password != NULL)
    {
        password_str = (*env)->GetStringUTFChars(env, password, NULL);
        password_str_len = (size_t)strlen(password_str);
    }

    res = tox_group_invite_accept(tox_global, (uint32_t)friend_number,
                                 invite_data_buffer_c, (size_t)invite_data_length,
                                 (uint8_t *)my_peer_name_str, (size_t)strlen(my_peer_name_str),
                                 (uint8_t *)password_str, password_str_len,
                                 &error);

    (*env)->ReleaseStringUTFChars(env, my_peer_name, my_peer_name_str);
    if (password != NULL)
    {
        (*env)->ReleaseStringUTFChars(env, password, password_str);
    }
#endif

    if (error != TOX_ERR_GROUP_INVITE_ACCEPT_OK)
    {
        return (jlong)(-(error));
    }
    else
    {
        if (res == UINT32_MAX)
        {
            return (jlong)-98;
        }
        else
        {
            return (jlong)res;
        }
    }
#endif
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1send_1message(JNIEnv *env, jobject thiz,
        jlong group_number, jint type, jobject message)
{
    TRACE_LOGGER();

#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else

    if(message == NULL)
    {
        return (jlong)-22;
    }

    uint32_t message_id = -1;
    bool res;
    Tox_Err_Group_Send_Message error;

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)message);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");

    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");
    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)message, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    res = tox_group_send_message(tox_global, (uint32_t)group_number, (int)type, (const uint8_t *)pBytes,
                                           (size_t)plength, &message_id, &error);
    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

#else

    const char *message_str = NULL;
    // TODO: UTF-8
    message_str = (*env)->GetStringUTFChars(env, message, NULL);
    res = tox_group_send_message(tox_global, (uint32_t)group_number, (int)type, (const uint8_t *)message_str,
                                           (size_t)strlen(message_str), &message_id, &error);
    (*env)->ReleaseStringUTFChars(env, message, message_str);

#endif

    if(res == false)
    {
        if(error == TOX_ERR_GROUP_SEND_MESSAGE_GROUP_NOT_FOUND)
        {
            dbg(9, "tox_group_send_message:ERROR:TOX_ERR_GROUP_SEND_MESSAGE_GROUP_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_GROUP_SEND_MESSAGE_TOO_LONG)
        {
            dbg(9, "tox_group_send_message:ERROR:TOX_ERR_GROUP_SEND_MESSAGE_TOO_LONG");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_GROUP_SEND_MESSAGE_EMPTY)
        {
            dbg(9, "tox_group_send_message:ERROR:TOX_ERR_GROUP_SEND_MESSAGE_EMPTY");
            return (jlong)-3;
        }
        else if(error == TOX_ERR_GROUP_SEND_MESSAGE_BAD_TYPE)
        {
            dbg(9, "tox_group_send_message:ERROR:TOX_ERR_GROUP_SEND_MESSAGE_BAD_TYPE");
            return (jlong)-4;
        }
        else
        {
            dbg(9, "tox_group_send_message:ERROR:%d", (int)error);
            return (jlong)-99;
        }
    }
    else
    {
        return (jlong)message_id;
    }
#endif
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1send_1private_1message(JNIEnv *env, jobject thiz,
        jlong group_number, jlong peer_id, jint type, jobject message)
{
    TRACE_LOGGER();

#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else

    if(message == NULL)
    {
        return (jlong)-22;
    }

    int64_t res;
    Tox_Err_Group_Send_Private_Message error;

#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)message);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");

    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");
    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)message, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);

    res = tox_group_send_private_message(tox_global, (uint32_t)group_number, (uint32_t)peer_id, (int)type,
                                           (const uint8_t *)pBytes,
                                           (size_t)plength, &error);

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

#else

    const char *message_str = NULL;
    // TODO: UTF-8
    message_str = (*env)->GetStringUTFChars(env, message, NULL);
    res = tox_group_send_private_message(tox_global, (uint32_t)group_number, (uint32_t)peer_id, (int)type,
                                           (const uint8_t *)message_str,
                                           (size_t)strlen(message_str), &error);
    (*env)->ReleaseStringUTFChars(env, message, message_str);

#endif

    if(error != TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_OK)
    {
        if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_GROUP_NOT_FOUND)
        {
            dbg(9, "tox_group_send_private_message:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_GROUP_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_PEER_NOT_FOUND)
        {
            dbg(9, "tox_group_send_private_message:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_PEER_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_TOO_LONG)
        {
            dbg(9, "tox_group_send_private_message:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_TOO_LONG");
            return (jlong)-3;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_EMPTY)
        {
            dbg(9, "tox_group_send_private_message:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_EMPTY");
            return (jlong)-4;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_PERMISSIONS)
        {
            dbg(9, "tox_group_send_private_message:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_PERMISSIONS");
            return (jlong)-5;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_FAIL_SEND)
        {
            dbg(9, "tox_group_send_private_message:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_FAIL_SEND");
            return (jlong)-6;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_DISCONNECTED)
        {
            dbg(9, "tox_group_send_private_message:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_DISCONNECTED");
            return (jlong)-7;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_BAD_TYPE)
        {
            dbg(9, "tox_group_send_private_message:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_BAD_TYPE");
            return (jlong)-8;
        }
        else
        {
            dbg(9, "tox_group_send_private_message:ERROR:%d", (int)error);
            return (jlong)-99;
        }
    }
    else
    {
        return (jlong)res;
    }
#endif
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1send_1private_1message_1by_1peerpubkey(JNIEnv *env, jobject thiz,
        jlong group_number, jobject peer_public_key_string, jint type, jobject message)
{
    TRACE_LOGGER();

#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else

    if(message == NULL)
    {
        return (jlong)-22;
    }

    int64_t res;
    Tox_Err_Group_Send_Private_Message error;


#ifdef JAVA_LINUX

    const jclass stringClass = (*env)->GetObjectClass(env, (jstring)peer_public_key_string);
    const jmethodID getBytes = (*env)->GetMethodID(env, stringClass, "getBytes", "(Ljava/lang/String;)[B");
    const jstring charsetName = (*env)->NewStringUTF(env, "UTF-8");

    const jbyteArray stringJbytes1 = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)peer_public_key_string, getBytes, charsetName);
    jbyte* pBytes1 = (*env)->GetByteArrayElements(env, stringJbytes1, NULL);

    const jbyteArray stringJbytes = (jbyteArray) (*env)->CallObjectMethod(env, (jstring)message, getBytes, charsetName);
    (*env)->DeleteLocalRef(env, charsetName);

    const jsize plength = (*env)->GetArrayLength(env, stringJbytes);
    jbyte* pBytes = (*env)->GetByteArrayElements(env, stringJbytes, NULL);


    unsigned char peer_public_key_bin[TOX_PUBLIC_KEY_SIZE];
    char *peer_public_key_string2 = NULL;
    const char *s = NULL;

    peer_public_key_string2 = strdup(pBytes1);
    toxpk_hex_to_bin(peer_public_key_bin, peer_public_key_string2);

    if(peer_public_key_string2)
    {
        free(peer_public_key_string2);
    }

    res = tox_group_send_private_message_by_peerpubkey(tox_global, (uint32_t)group_number, (const uint8_t *)peer_public_key_bin, (int)type,
                                           (const uint8_t *)pBytes,
                                           (size_t)plength, &error);

    (*env)->ReleaseByteArrayElements(env, stringJbytes, pBytes, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes);

    (*env)->ReleaseByteArrayElements(env, stringJbytes1, pBytes1, JNI_ABORT);
    (*env)->DeleteLocalRef(env, stringJbytes1);

#else

    unsigned char peer_public_key_bin[TOX_PUBLIC_KEY_SIZE];
    char *peer_public_key_string2 = NULL;
    const char *s = NULL;

    if(peer_public_key_string == NULL)
    {
        return (jlong)-1;
    }

    s = (*env)->GetStringUTFChars(env, peer_public_key_string, NULL);
    if(s == NULL) {
        dbg(0, "tox_group_send_private_message_by_peerpubkey:ERROR:GetStringUTFChars failed");
        return (jlong)-1;
    }

    /* SECURITY FIX: Validate the public key string length before passing it to hex-to-bin conversion.
     * A tox public key is exactly TOX_PUBLIC_KEY_SIZE bytes (32 bytes), which is 64 hex characters.
     * Passing a shorter string causes Out-Of-Bounds reads inside toxpk_hex_to_bin. */
    if (strlen(s) != (TOX_PUBLIC_KEY_SIZE * 2)) {
        dbg(0, "tox_group_send_private_message_by_peerpubkey:ERROR:Invalid public key length");
        (*env)->ReleaseStringUTFChars(env, peer_public_key_string, s);
        return (jlong)-1;
    }

    peer_public_key_string2 = strdup(s);
    (*env)->ReleaseStringUTFChars(env, peer_public_key_string, s);

    if (peer_public_key_string2 == NULL) {
         dbg(0, "tox_group_send_private_message_by_peerpubkey:ERROR:strdup failed");
         return (jlong)-1;
    }

    toxpk_hex_to_bin(peer_public_key_bin, peer_public_key_string2);

    if(peer_public_key_string2)
    {
        free(peer_public_key_string2);
    }

    const char *message_str = NULL;
    // TODO: UTF-8
    message_str = (*env)->GetStringUTFChars(env, message, NULL);
    res = tox_group_send_private_message_by_peerpubkey(tox_global, (uint32_t)group_number, (const uint8_t *)peer_public_key_bin, (int)type,
                                           (const uint8_t *)message_str,
                                           (size_t)strlen(message_str), &error);
    (*env)->ReleaseStringUTFChars(env, message, message_str);

#endif

    if(error != TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_OK)
    {
        if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_GROUP_NOT_FOUND)
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_GROUP_NOT_FOUND");
            return (jlong)-1;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_PEER_NOT_FOUND)
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_PEER_NOT_FOUND");
            return (jlong)-2;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_TOO_LONG)
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_TOO_LONG");
            return (jlong)-3;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_EMPTY)
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_EMPTY");
            return (jlong)-4;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_PERMISSIONS)
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_PERMISSIONS");
            return (jlong)-5;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_FAIL_SEND)
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_FAIL_SEND");
            return (jlong)-6;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_DISCONNECTED)
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_DISCONNECTED");
            return (jlong)-7;
        }
        else if(error == TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_BAD_TYPE)
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:TOX_ERR_GROUP_SEND_PRIVATE_MESSAGE_BAD_TYPE");
            return (jlong)-8;
        }
        else
        {
            dbg(9, "tox_group_send_private_message_by_peerpubkey:ERROR:%d", (int)error);
            return (jlong)-99;
        }
    }
    else
    {
        return (jlong)res;
    }
#endif
}

void android_tox_callback_group_message_cb(uint32_t group_number, uint32_t peer_id, Tox_Message_Type type,
        const uint8_t *message, size_t length, uint32_t message_id)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jstring js1 = c_safe_string_from_java((char *)message, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_message_cb_method, (jlong)(unsigned long long)group_number,
                                     (jlong)(unsigned long long)peer_id,
                                     (jint) type, js1, (jlong)(unsigned long long)length, (jlong)(int64_t)message_id);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}

void group_message_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, Tox_Message_Type type,
                      const uint8_t *message, size_t length, uint32_t message_id, void *user_data)
{
    android_tox_callback_group_message_cb(group_number, peer_id, type, message, length, message_id);
}

void android_tox_callback_group_private_message_cb(uint32_t group_number, uint32_t peer_id, Tox_Message_Type type,
        const uint8_t *message, size_t length, uint32_t message_id)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jstring js1 = c_safe_string_from_java((char *)message, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_private_message_cb_method, (jlong)(unsigned long long)group_number,
                                     (jlong)(unsigned long long)peer_id,
                                     (jint) type, js1, (jlong)(unsigned long long)length,
                                     (jlong)message_id);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}

void group_private_message_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, Tox_Message_Type type,
                      const uint8_t *message, size_t length, uint32_t message_id, void *user_data)
{
    android_tox_callback_group_private_message_cb(group_number, peer_id, type, message, length, message_id);
}


void android_tox_callback_group_invite_cb(uint32_t friend_number, const uint8_t *invite_data,
        size_t length, const uint8_t *group_name, size_t group_name_length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)length);

    if(data2 == NULL)
    {
        // return NULL; // out of memory error thrown
    }

    jstring js1 = c_safe_string_from_java((char *)group_name, group_name_length);

    (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)length, (const jbyte *)invite_data);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_invite_cb_method, (jlong)(unsigned long long)friend_number,
                                     data2, (jlong)(unsigned long long)length, js1);

    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
    (*jnienv2)->DeleteLocalRef(jnienv2, data2);
}

void group_invite_cb(Tox *tox, uint32_t friend_number, const uint8_t *invite_data, size_t length,
                                 const uint8_t *group_name, size_t group_name_length, void *user_data)
{
    android_tox_callback_group_invite_cb(friend_number, invite_data, length, group_name, group_name_length);
}

void android_tox_callback_group_peer_join_cb(uint32_t group_number, uint32_t peer_id)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_peer_join_cb_method,
                                     (jlong)group_number,
                                     (jlong)peer_id);
}

void group_peer_join_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, void *user_data)
{
    android_tox_callback_group_peer_join_cb(group_number, peer_id);
    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global == NULL)
    {
        return;
    }
    if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
        dbg(9, "MID_PEERLIST:group_peer_join_cb:g=%u peer_id=%u", group_number, peer_id);
#endif
        mid_on_group_peer_join(mid_peerlist_global, tox, group_number, peer_id);
    }
#endif
    /* MID_PEERLIST */
}

void android_tox_callback_group_peer_exit_cb(uint32_t group_number, uint32_t peer_id, Tox_Group_Exit_Type exit_type)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_peer_exit_cb_method,
                                     (jlong)group_number,
                                     (jlong)peer_id,
                                     (jint)exit_type);
}

void group_peer_exit_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, Tox_Group_Exit_Type exit_type,
                        const uint8_t *name, size_t name_length, const uint8_t *part_message, size_t length, void *user_data)

{
    android_tox_callback_group_peer_exit_cb(group_number, peer_id, exit_type);
    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global == NULL)
    {
        return;
    }

    if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
        dbg(9, "MID_PEERLIST:group_peer_exit_cb:g=%u peer_id=%u exit_type=%d", group_number, peer_id, (int)exit_type);
#endif
        mid_on_group_peer_exit(mid_peerlist_global, tox, group_number, exit_type);
    }
#endif
    /* MID_PEERLIST */
}

void android_tox_callback_group_custom_packet_cb(uint32_t group_number, uint32_t peer_id, const uint8_t *data, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)length);

    if(data2 == NULL)
    {
    }

    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)length, (const jbyte *)data);
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_custom_packet_cb_method, (jlong)(unsigned long long)group_number,
                                     (jlong)(unsigned long long)peer_id,
                                     data2, (jlong)(unsigned long long)length);
    // delete jobject --------
    (*jnienv2)->DeleteLocalRef(jnienv2, data2);
}

void group_custom_packet_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, const uint8_t *data,
                        size_t length, void *user_data)
{
    android_tox_callback_group_custom_packet_cb(group_number, peer_id, data, length);
    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global == NULL)
    {
        return;
    }

    if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
        dbg(9, "MID_PEERLIST:group_custom_packet_cb:g=%u peer_id=%u len=%zu", group_number, peer_id, length);
#endif
        mid_on_group_custom_packet(mid_peerlist_global, tox, group_number, peer_id, data, length);
    }
#endif
    /* MID_PEERLIST */
}

void android_tox_callback_group_custom_private_packet_cb(uint32_t group_number, uint32_t peer_id, const uint8_t *data, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jbyteArray data2 = (*jnienv2)->NewByteArray(jnienv2, (int)length);

    if(data2 == NULL)
    {
    }

    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->SetByteArrayRegion(jnienv2, data2, 0, (int)length, (const jbyte *)data);
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    // TODO: !! assuming sizeof(jbyte) == sizeof(uint8_t) !!
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_custom_private_packet_cb_method, (jlong)(unsigned long long)group_number,
                                     (jlong)(unsigned long long)peer_id,
                                     data2, (jlong)(unsigned long long)length);
    // delete jobject --------
    (*jnienv2)->DeleteLocalRef(jnienv2, data2);
}

void group_custom_private_packet_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, const uint8_t *data,
                        size_t length, void *user_data)
{
    android_tox_callback_group_custom_private_packet_cb(group_number, peer_id, data, length);
}

/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
void android_tox_callback_group_mid_peer_list_changed_cb(const uint8_t *chat_id)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    if (jnienv2 == NULL) return;
    if (chat_id == NULL) return;

    char chat_id_hex[TOX_GROUP_CHAT_ID_SIZE * 2 + 1];
    CLEAR(chat_id_hex);
    sodium_bin2hex(chat_id_hex, sizeof(chat_id_hex), chat_id, TOX_GROUP_CHAT_ID_SIZE);

    jstring js1 = (*jnienv2)->NewStringUTF(jnienv2, chat_id_hex);

    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_mid_peer_list_changed_cb_method,
                                     js1);

    if (js1 != NULL) (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}

void group_mid_peer_list_changed_cb(const uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE], void *user_data)
{
    android_tox_callback_group_mid_peer_list_changed_cb(chat_id);
}
#endif
/* MID_PEERLIST */



void android_tox_callback_group_peer_name_cb(uint32_t group_number, uint32_t peer_id, const uint8_t *name, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    // TODO: give back acutal name aswell
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_peer_name_cb_method,
                                     (jlong)group_number,
                                     (jlong)peer_id);
}

void group_peer_name_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, const uint8_t *name,
                                    size_t length, void *user_data)

{
    android_tox_callback_group_peer_name_cb(group_number, peer_id, name, length);
    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global == NULL)
    {
        return;
    }

    if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
        dbg(9, "MID_PEERLIST:group_peer_name_cb:g=%u peer_id=%u", group_number, peer_id);
#endif
        mid_on_group_peer_name(mid_peerlist_global, tox, group_number, peer_id);
    }
#endif
    /* MID_PEERLIST */
}



void android_tox_callback_group_moderation_cb(uint32_t group_number, uint32_t source_peer_id, uint32_t target_peer_id, int mod_type)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_moderation_cb_method,
                                     (jlong)group_number,
                                     (jlong)source_peer_id,
                                     (jlong)target_peer_id,
                                     (jint)mod_type);
}

void group_moderation_cb(Tox *tox, uint32_t group_number, uint32_t source_peer_id, uint32_t target_peer_id,
                                     Tox_Group_Mod_Event mod_type, void *user_data)

{
    android_tox_callback_group_moderation_cb(group_number, source_peer_id, target_peer_id, mod_type);
    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
    if (mid_peerlist_global == NULL)
    {
        return;
    }

    if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
        dbg(9, "MID_PEERLIST:group_moderation_cb:g=%u src=%u dst=%u type=%d", group_number, source_peer_id, target_peer_id, (int)mod_type);
#endif
        bool mid_we_were_kicked = mid_on_group_moderation(mid_peerlist_global, tox, group_number, source_peer_id, target_peer_id, mod_type);
        if (mid_we_were_kicked)
        {
            dbg(0, "MID_PEERLIST:we were KICKED from group %u ! middleware wiped group state", group_number);
            /* HINT: the Java side should also clear its group reference for this group_number */
        }
    }
#endif
    /* MID_PEERLIST */
}




void android_tox_callback_group_connection_status_cb(uint32_t group_number, int32_t status)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_connection_status_cb_method,
                                     (jlong)group_number,
                                     (jint)status);
}

void group_connection_status_cb(Tox *tox, uint32_t group_number, int32_t status, void *user_data)

{
    android_tox_callback_group_connection_status_cb(group_number, status);
}

void android_tox_callback_group_join_fail_cb(uint32_t group_number, Tox_Group_Join_Fail fail_type)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_join_fail_cb_method,
                                     (jlong)group_number,
                                     (jint)fail_type);
}

void group_join_fail_cb(Tox *tox, uint32_t group_number, Tox_Group_Join_Fail fail_type, void *user_data)
{
    android_tox_callback_group_join_fail_cb(group_number, fail_type);
}

void android_tox_callback_group_self_join_cb(uint32_t group_number)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();

    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_self_join_cb_method,
                                     (jlong)group_number);
}

void group_self_join_cb(Tox *tox, uint32_t group_number, void *user_data)
{
    android_tox_callback_group_self_join_cb(group_number);
    /* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID

    if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
        dbg(9, "MID_PEERLIST:group_self_join_cb:g=%u", group_number);
#endif
        if ((mid_peerlist_global != NULL) && (tox != NULL))
        {
            Tox_Err_Group_Self_Query self_name_err;
            size_t mid_self_name_size = tox_group_self_get_name_size(tox, group_number, &self_name_err);
            uint8_t *mid_self_name_buf = NULL;

            if ((self_name_err == TOX_ERR_GROUP_SELF_QUERY_OK) && (mid_self_name_size > 0))
            {
                mid_self_name_buf = calloc(1, mid_self_name_size + 1);
                if (mid_self_name_buf)
                {
                    bool name_ok = tox_group_self_get_name(tox, group_number, mid_self_name_buf, &self_name_err);
                    if (!name_ok || self_name_err != TOX_ERR_GROUP_SELF_QUERY_OK)
                    {
                        free(mid_self_name_buf);
                        mid_self_name_buf = NULL;
                        mid_self_name_size = 0;
                    }
                }
                else
                {
                    mid_self_name_size = 0;
                }
            }
            else
            {
                mid_self_name_size = 0;
            }

            if (mid_self_name_size > TOX_MAX_NAME_LENGTH)
            {
                mid_self_name_size = TOX_MAX_NAME_LENGTH;
            }

            if (mid_self_name_buf)
            {
                mid_on_group_self_join(mid_peerlist_global, tox, group_number,
                                      (const uint8_t *)mid_self_name_buf, mid_self_name_size);
                free(mid_self_name_buf);
            }
            else
            {
                mid_on_group_self_join(mid_peerlist_global, tox, group_number, NULL, 0);
            }
        }
    }
#endif
    /* MID_PEERLIST */
}

void android_tox_callback_group_topic_cb(uint32_t group_number, uint32_t peer_id, const uint8_t *topic, size_t length)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    jstring js1 = c_safe_string_from_java((char *)topic, length);
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_topic_cb_method,
                                     (jlong)group_number,
                                     (jlong)peer_id,
                                     js1,
                                     (jlong)length);
    (*jnienv2)->DeleteLocalRef(jnienv2, js1);
}

void group_topic_cb(Tox *tox, uint32_t group_number, uint32_t peer_id, const uint8_t *topic, size_t length,
                        void *user_data)
{
    android_tox_callback_group_topic_cb(group_number, peer_id, topic, length);
}

void android_tox_callback_group_privacy_state_cb(uint32_t group_number, uint32_t privacy_state)
{
    JNIEnv *jnienv2;
    jnienv2 = jni_getenv();
    (*jnienv2)->CallStaticVoidMethod(jnienv2, MainActivity,
                                     android_tox_callback_group_privacy_state_cb_method,
                                     (jlong)group_number,
                                     (jint)privacy_state);
}

void group_privacy_state_cb(Tox *tox, uint32_t group_number, Tox_Group_Privacy_State privacy_state,
                            void *user_data)
{
    android_tox_callback_group_privacy_state_cb(group_number, privacy_state);
}


/* MID_PEERLIST */
#ifdef TOX_HAVE_NGCMID
/******************************************************************************
 * JNI exports for the persistent peer-list middleware (mid_roster)
 * These allow the Java/Kotlin side to query the persistent roster and
 * to properly announce leave / delete groups.
 ******************************************************************************/

/*
 * Call this IMMEDIATELY BEFORE calling tox_group_leave() from Java.
 * It broadcasts a signed LEFT tombstone so other peers know we left permanently.
 * Returns: 1 on success, 0 on failure, -99 if tox is NULL.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1announce_1leave(JNIEnv *env, jobject thiz, jlong group_number)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if (tox_global == NULL)
    {
        return (jint)-99;
    }
    if (mid_peerlist_global == NULL)
    {
        return (jint)-99;
    }

    if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
        dbg(9, "MID_PEERLIST:tox_group_mid_announce_leave:g=%ld", (long)group_number);
#endif
        bool res = mid_announce_leave(mid_peerlist_global, tox_global, (int64_t)group_number);
        return (jint)(res ? 1 : 0);
    } else {
        return (jint)0;
    }
#endif
}

/*
 * Call this AFTER calling tox_group_leave() from Java.
 * It wipes the middleware state (keys + roster) for this group.
 * Always call this even if tox_group_leave() returned an error.
 * Returns: 0 on success, -99 if tox is NULL.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1on_1group_1delete(JNIEnv *env, jobject thiz, jobject group_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jint)-99;
#else
    if (mid_peerlist_global == NULL)
    {
        return (jint)-99;
    }

    if (tox_jni_activated_ngcmid) {
#ifdef NGCMID_DEBUG
        dbg(9, "MID_PEERLIST:mid_on_group_chat_delete");
#endif

        const char *group_id_str = (*env)->GetStringUTFChars(env, (jstring)group_id, NULL);
        if (group_id_str == NULL)
        {
            return (jlong)-98;
        }

        if (strlen(group_id_str) != (TOX_GROUP_CHAT_ID_SIZE * 2))
        {
            (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
            return (jlong)-97;
        }

        uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE];
        if (sodium_hex2bin(chat_id, TOX_GROUP_CHAT_ID_SIZE, group_id_str, (TOX_GROUP_CHAT_ID_SIZE * 2), NULL, NULL, NULL) != 0)
        {
            (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
            return (jlong)-96;
        }

        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);

        mid_on_group_chat_delete(mid_peerlist_global, chat_id);
    }
    return (jint)0;
#endif
}


/*
* Return the total bytes sent and received by the middleware custom packets.
* Returns a long array of size 2: [sent_bytes, recv_bytes].
* Returns NULL if the middleware is not initialized or NGC is disabled.
*/
JNIEXPORT jlongArray JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1get_1network_1stats(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return NULL;
#else
    if (mid_peerlist_global == NULL)
    {
        return NULL;
    }

    uint64_t sent_bytes = 0;
    uint64_t recv_bytes = 0;

    mid_get_network_stats(mid_peerlist_global, &sent_bytes, &recv_bytes);

    jlongArray result = (*env)->NewLongArray(env, 2);
    if (result == NULL)
    {
        return NULL; // OutOfMemoryError
    }

    jlong buffer[2];
    buffer[0] = (jlong)sent_bytes;
    buffer[1] = (jlong)recv_bytes;

    (*env)->SetLongArrayRegion(env, result, 0, 2, buffer);
    return result;
#endif
}


/*
* Return the number of peers in the persistent middleware roster for a group.
* This includes offline peers and LEFT tombstones.
* Returns: count >= 0, or -99 if middleware is not initialized or invalid input.
*/
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1peer_1list_1count(JNIEnv *env, jobject thiz, jobject group_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if (mid_peerlist_global == NULL)
    {
        return (jlong)-99;
    }
    if (group_id == NULL)
    {
        return (jlong)-99;
    }

    const char *group_id_str = (*env)->GetStringUTFChars(env, (jstring)group_id, NULL);
    if (group_id_str == NULL)
    {
        return (jlong)-99;
    }

    /* A 32-byte chat_id must be exactly 64 hex characters */
    if (strlen(group_id_str) != (TOX_GROUP_CHAT_ID_SIZE * 2))
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE];
    if (sodium_hex2bin(chat_id, TOX_GROUP_CHAT_ID_SIZE, group_id_str, (TOX_GROUP_CHAT_ID_SIZE * 2), NULL, NULL, NULL) != 0)
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);

    size_t res = mid_peer_list_count(mid_peerlist_global, chat_id);
    return (jlong)res;
#endif
}

/*
* Get one peer entry from the persistent middleware roster by index.
* Returns an Object array with:
*   [0] identity_key hex (String, 64 chars)
*   [1] signing_key hex (String, 64 chars)
*   [2] status (Integer: 0=ACTIVE, 1=LEFT)
*   [3] connection_status (Integer: 0=NONE, 1=TCP, 2=UDP)
*   [4] has_signature (Integer: 0 or 1)
*   [5] last_seen (Long: unix timestamp)
*   [6] nickname (String, safely converted from raw bytes)
*   [7] role (Integer: 0=FOUNDER, 1=MOD, 2=USER, 3=OBSERVER)
* Returns NULL on failure.
*/
JNIEXPORT jobjectArray JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1peer_1list_1get(JNIEnv *env, jobject thiz, jobject group_id, jlong index)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return NULL;
#else
    if (mid_peerlist_global == NULL)
    {
        return NULL;
    }
    if (group_id == NULL)
    {
        return NULL;
    }

    const char *group_id_str = (*env)->GetStringUTFChars(env, (jstring)group_id, NULL);
    if (group_id_str == NULL)
    {
        return NULL;
    }

    if (strlen(group_id_str) != (TOX_GROUP_CHAT_ID_SIZE * 2))
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return NULL;
    }

    uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE];
    if (sodium_hex2bin(chat_id, TOX_GROUP_CHAT_ID_SIZE, group_id_str, (TOX_GROUP_CHAT_ID_SIZE * 2), NULL, NULL, NULL) != 0)
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return NULL;
    }

    (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);

    MidPeerInfo info;
    CLEAR(info);
    bool res = mid_peer_list_get(mid_peerlist_global, chat_id, (size_t)index, &info);
    if (!res)
    {
        return NULL;
    }

    /* convert binary keys to hex strings */
    char id_hex[(MID_IDENTITY_KEY_SIZE * 2) + 1];
    char sig_hex[(MID_SIGNING_KEY_SIZE * 2) + 1];
    CLEAR(id_hex);
    CLEAR(sig_hex);
    sodium_bin2hex(id_hex, sizeof(id_hex), info.identity_key, MID_IDENTITY_KEY_SIZE);
    sodium_bin2hex(sig_hex, sizeof(sig_hex), info.signing_key, MID_SIGNING_KEY_SIZE);

    /* Use java/lang/Object so the array can hold mixed String, Integer, and Long types */
    jclass objectClass = (*env)->FindClass(env, "java/lang/Object");
    if (objectClass == NULL)
    {
        return NULL;
    }

    jobjectArray result = (*env)->NewObjectArray(env, 8, objectClass, NULL);
    if (result == NULL)
    {
        (*env)->DeleteLocalRef(env, objectClass);
        return NULL;
    }

    jstring s0 = (*env)->NewStringUTF(env, id_hex);
    jstring s1 = (*env)->NewStringUTF(env, sig_hex);

    /* Create Integer objects for numeric flags */
    jclass integerClass = (*env)->FindClass(env, "java/lang/Integer");
    jmethodID integerInit = (*env)->GetMethodID(env, integerClass, "<init>", "(I)V");
    jobject o2 = (*env)->NewObject(env, integerClass, integerInit, (jint)info.status);
    jobject o3 = (*env)->NewObject(env, integerClass, integerInit, (jint)info.connection_status);
    jobject o4 = (*env)->NewObject(env, integerClass, integerInit, (jint)info.has_signature);

    /* Create Long object for last_seen timestamp */
    jclass longClass = (*env)->FindClass(env, "java/lang/Long");
    jmethodID longInit = (*env)->GetMethodID(env, longClass, "<init>", "(J)V");
    jobject o5 = (*env)->NewObject(env, longClass, longInit, (jlong)info.last_seen);

    /* Create Integer object for role */
    jobject o7 = (*env)->NewObject(env, integerClass, integerInit, (jint)info.role);

    (*env)->SetObjectArrayElement(env, result, 0, s0);
    (*env)->SetObjectArrayElement(env, result, 1, s1);
    (*env)->SetObjectArrayElement(env, result, 2, o2);
    (*env)->SetObjectArrayElement(env, result, 3, o3);
    (*env)->SetObjectArrayElement(env, result, 4, o4);
    (*env)->SetObjectArrayElement(env, result, 5, o5);
    /* 6 is set later */
    (*env)->SetObjectArrayElement(env, result, 7, o7);

    if (s0 != NULL) (*env)->DeleteLocalRef(env, s0);
    if (s1 != NULL) (*env)->DeleteLocalRef(env, s1);
    if (o2 != NULL) (*env)->DeleteLocalRef(env, o2);
    if (o3 != NULL) (*env)->DeleteLocalRef(env, o3);
    if (o4 != NULL) (*env)->DeleteLocalRef(env, o4);
    if (o5 != NULL) (*env)->DeleteLocalRef(env, o5);
    if (o7 != NULL) (*env)->DeleteLocalRef(env, o7);

    /* MID_PEERLIST: handle random byte buffers as nickname safely using explicit length */
    jstring nick_str = c_safe_string_from_java((const char *)info.nickname, info.nickname_len);
    (*env)->SetObjectArrayElement(env, result, 6, nick_str);
    if (nick_str != NULL)
    {
        (*env)->DeleteLocalRef(env, nick_str);
    }

    /* Clean up class references */
    if (integerClass != NULL) (*env)->DeleteLocalRef(env, integerClass);
    if (longClass != NULL) (*env)->DeleteLocalRef(env, longClass);
    if (objectClass != NULL) (*env)->DeleteLocalRef(env, objectClass);

    return result;
#endif
}


/*
* Return the total number of peers in the persistent middleware roster for a group.
* This includes ALL peers: online, offline, and LEFT tombstones.
* Returns: count >= 0, or -99 on error.
*/
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1peer_1count(JNIEnv *env, jobject thiz, jobject group_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if (mid_peerlist_global == NULL)
    {
        return (jlong)-99;
    }
    if (group_id == NULL)
    {
        return (jlong)-99;
    }

    const char *group_id_str = (*env)->GetStringUTFChars(env, (jstring)group_id, NULL);
    if (group_id_str == NULL)
    {
        return (jlong)-99;
    }

    if (strlen(group_id_str) != (TOX_GROUP_CHAT_ID_SIZE * 2))
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE];
    if (sodium_hex2bin(chat_id, TOX_GROUP_CHAT_ID_SIZE, group_id_str, (TOX_GROUP_CHAT_ID_SIZE * 2), NULL, NULL, NULL) != 0)
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);

    size_t res = mid_peer_count(mid_peerlist_global, chat_id);
    return (jlong)res;
#endif
}

/*
* Return the number of SIGNED peers in the persistent middleware roster for a group.
* A signed peer has a cryptographically verified presence record (Ed25519 signature).
* This includes signed peers that are online, offline, or have LEFT.
* Returns: count >= 0, or -99 on error.
*/
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1signed_1count(JNIEnv *env, jobject thiz, jobject group_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if (mid_peerlist_global == NULL)
    {
        return (jlong)-99;
    }
    if (group_id == NULL)
    {
        return (jlong)-99;
    }

    const char *group_id_str = (*env)->GetStringUTFChars(env, (jstring)group_id, NULL);
    if (group_id_str == NULL)
    {
        return (jlong)-99;
    }

    if (strlen(group_id_str) != (TOX_GROUP_CHAT_ID_SIZE * 2))
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE];
    if (sodium_hex2bin(chat_id, TOX_GROUP_CHAT_ID_SIZE, group_id_str, (TOX_GROUP_CHAT_ID_SIZE * 2), NULL, NULL, NULL) != 0)
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);

    size_t res = mid_signed_count(mid_peerlist_global, chat_id);
    return (jlong)res;
#endif
}

/*
* Return the number of ONLINE peers in the persistent middleware roster for a group.
* A peer is considered online if its connection_status is TCP or UDP (not NONE).
* LEFT tombstones are never counted as online.
* Returns: count >= 0, or -99 on error.
*/
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1online_1count(JNIEnv *env, jobject thiz, jobject group_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if (mid_peerlist_global == NULL)
    {
        return (jlong)-99;
    }
    if (group_id == NULL)
    {
        return (jlong)-99;
    }

    const char *group_id_str = (*env)->GetStringUTFChars(env, (jstring)group_id, NULL);
    if (group_id_str == NULL)
    {
        return (jlong)-99;
    }

    if (strlen(group_id_str) != (TOX_GROUP_CHAT_ID_SIZE * 2))
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE];
    if (sodium_hex2bin(chat_id, TOX_GROUP_CHAT_ID_SIZE, group_id_str, (TOX_GROUP_CHAT_ID_SIZE * 2), NULL, NULL, NULL) != 0)
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);

    size_t res = mid_online_count(mid_peerlist_global, chat_id);
    return (jlong)res;
#endif
}


/*
* Return the number of OFFLINE (but not LEFT) peers in the persistent middleware roster for a group.
* These are peers who are still ACTIVE members but currently disconnected.
* LEFT tombstones and online peers are NOT counted.
* Returns: count >= 0, or -99 on error.
*/
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1group_1mid_1offline_1count(JNIEnv *env, jobject thiz, jobject group_id)
{
    TRACE_LOGGER();
#ifndef HAVE_TOX_NGC
    return (jlong)-99;
#else
    if (mid_peerlist_global == NULL)
    {
        return (jlong)-99;
    }
    if (group_id == NULL)
    {
        return (jlong)-99;
    }

    const char *group_id_str = (*env)->GetStringUTFChars(env, (jstring)group_id, NULL);
    if (group_id_str == NULL)
    {
        return (jlong)-99;
    }

    if (strlen(group_id_str) != (TOX_GROUP_CHAT_ID_SIZE * 2))
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    uint8_t chat_id[TOX_GROUP_CHAT_ID_SIZE];
    if (sodium_hex2bin(chat_id, TOX_GROUP_CHAT_ID_SIZE, group_id_str, (TOX_GROUP_CHAT_ID_SIZE * 2), NULL, NULL, NULL) != 0)
    {
        (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);
        return (jlong)-99;
    }

    (*env)->ReleaseStringUTFChars(env, (jstring)group_id, group_id_str);

    size_t res = mid_offline_count(mid_peerlist_global, chat_id);
    return (jlong)res;
#endif
}



#endif
/* MID_PEERLIST */




// ------------------- new Groups -------------------
// ------------------- new Groups -------------------
// ------------------- new Groups -------------------



// ------------------- CPU cycles Profiling -------------------
// ------------------- CPU cycles Profiling -------------------
// ------------------- CPU cycles Profiling -------------------


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1get_1estimated_1cpu_1cycles(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    if (tox_global == NULL)
    {
        return (jlong)0;
    }
    return (jlong)(unsigned long long)tox_get_estimated_cpu_cycles();
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1reset_1estimated_1cpu_1cycles(JNIEnv *env, jobject thiz)
{
    tox_reset_estimated_cpu_cycles();
}

// ------------------- CPU cycles Profiling -------------------
// ------------------- CPU cycles Profiling -------------------
// ------------------- CPU cycles Profiling -------------------


// ------------------- Network Profiling (netprof) -------------------
// ------------------- Network Profiling (netprof) -------------------
// ------------------- Network Profiling (netprof) -------------------

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1netprof_1get_1packet_1id_1count(JNIEnv *env, jobject thiz,
        jint type, jint id, jint direction)
{
    TRACE_LOGGER();
    if (tox_global == NULL)
    {
        return (jlong)0;
    }
    uint64_t res = tox_netprof_get_packet_id_count(tox_global,
                         (Tox_Netprof_Packet_Type)type,
                         (uint8_t)id,
                         (Tox_Netprof_Direction)direction);
    return (jlong)(unsigned long long)res;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1netprof_1get_1packet_1total_1count(JNIEnv *env, jobject thiz,
        jint type, jint direction)
{
    TRACE_LOGGER();
    if (tox_global == NULL)
    {
        return (jlong)0;
    }
    uint64_t res = tox_netprof_get_packet_total_count(tox_global,
                         (Tox_Netprof_Packet_Type)type,
                         (Tox_Netprof_Direction)direction);
    return (jlong)(unsigned long long)res;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1netprof_1get_1packet_1id_1bytes(JNIEnv *env, jobject thiz,
        jint type, jint id, jint direction)
{
    TRACE_LOGGER();
    if (tox_global == NULL)
    {
        return (jlong)0;
    }
    uint64_t res = tox_netprof_get_packet_id_bytes(tox_global,
                         (Tox_Netprof_Packet_Type)type,
                         (uint8_t)id,
                         (Tox_Netprof_Direction)direction);
    return (jlong)(unsigned long long)res;
}

JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_tox_1netprof_1get_1packet_1total_1bytes(JNIEnv *env, jobject thiz,
        jint type, jint direction)
{
    TRACE_LOGGER();
    if (tox_global == NULL)
    {
        return (jlong)0;
    }
    uint64_t res = tox_netprof_get_packet_total_bytes(tox_global,
                         (Tox_Netprof_Packet_Type)type,
                         (Tox_Netprof_Direction)direction);
    return (jlong)(unsigned long long)res;
}

// ------------------- Network Profiling (netprof) -------------------
// ------------------- Network Profiling (netprof) -------------------
// ------------------- Network Profiling (netprof) -------------------








// ------------------- AV -------------------
// ------------------- AV -------------------
// ------------------- AV -------------------
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1answer(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong audio_bit_rate, jlong video_bit_rate)
{
    TRACE_LOGGER();
    TOXAV_ERR_ANSWER error;
    bool res = toxav_answer(tox_av_global, (uint32_t)friend_number, (uint32_t)audio_bit_rate, (uint32_t)video_bit_rate,
                            &error);
    return (jint)res;
}


JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1iteration_1interval(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();
    long long l = (long long)toxav_iteration_interval(tox_av_global);
    // dbg(9, "toxav_iteration_interval=%lld", (long long)l);
    return (jlong)(unsigned long long)l;
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1call(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong audio_bit_rate, jlong video_bit_rate)
{
    TRACE_LOGGER();
    // clear jni incoming audio buffer
    if (audio_buffer_pcm_2 != NULL)
    {
        memset((void *)audio_buffer_pcm_2, 0,(size_t)audio_buffer_pcm_2_size);
    }
    pthread_mutex_lock(&group_audio___mutex);
    videocall_audio_clear_peer_buffer();
    pthread_mutex_unlock(&group_audio___mutex);

    TOXAV_ERR_CALL error;
    bool res = toxav_call(tox_av_global, (uint32_t)friend_number, (uint32_t)audio_bit_rate, (uint32_t)video_bit_rate,
                          &error);
    return (jint)res;
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1bit_1rate_1set(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong audio_bit_rate, jlong video_bit_rate)
{
    TRACE_LOGGER();
    TOXAV_ERR_BIT_RATE_SET error;
    bool res = toxav_bit_rate_set(tox_av_global, (uint32_t)friend_number, (uint32_t)audio_bit_rate,
                                  (uint32_t)video_bit_rate, &error);
    return (jint)res;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1audio_1set_1bit_1rate(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong audio_bit_rate)
{
    TRACE_LOGGER();
    TOXAV_ERR_BIT_RATE_SET error;
    bool res = toxav_audio_set_bit_rate(tox_av_global, (uint32_t)friend_number, (uint32_t)audio_bit_rate, &error);
    return (jint)res;
}

#ifdef HAVE_TOXAV_OPTION_SET
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1option_1set(JNIEnv *env, jobject thiz, jlong friend_number,
        jlong option, jlong value)
{
    TRACE_LOGGER();
    TOXAV_ERR_OPTION_SET error;
    int res = toxav_option_set(tox_av_global, (uint32_t)friend_number, (TOXAV_OPTIONS_OPTION)option, (int32_t)value,
                               &error);
    return (jint)res;
}
#endif

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1call_1control(JNIEnv *env, jobject thiz, jlong friend_number,
        jint control)
{
    TRACE_LOGGER();
    // dbg(9, "JNI:toxav_call_control:ENTER");
    TOXAV_ERR_CALL_CONTROL error;
    bool res = toxav_call_control(tox_av_global, (uint32_t)friend_number, (TOXAV_CALL_CONTROL)control, &error);
    // dbg(9, "JNI:toxav_call_control:FINISHED");
    return (jint)res;
}



// reverse the order of the U and V planes ---------------
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1video_1send_1frame_1uv_1reversed(JNIEnv *env, jobject thiz,
        jlong friend_number, jint frame_width_px, jint frame_height_px)
{
    TRACE_LOGGER();
    if(tox_av_global == NULL)
    {
        return (jint)-99;
    }

    if(!video_buffer_2_holds_yuv(frame_width_px, frame_height_px))
    {
        return (jint)-98;
    }

    TOXAV_ERR_SEND_FRAME error;
    video_buffer_2_y_size = (int)(frame_width_px * frame_height_px);
    video_buffer_2_u_size = (int)(video_buffer_2_y_size / 4);
    video_buffer_2_v_size = (int)(video_buffer_2_y_size / 4);
    // reversed -----------
    // reversed -----------
    video_buffer_2_v = (uint8_t *)(video_buffer_2 + video_buffer_2_y_size);
    video_buffer_2_u = (uint8_t *)(video_buffer_2 + video_buffer_2_y_size + video_buffer_2_u_size);
    // reversed -----------
    // reversed -----------
    bool res = toxav_video_send_frame(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                      (uint16_t)frame_height_px,
                                      (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error);

    if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
    {
        // yieldcpu(1); // sleep 1 ms

        res = toxav_video_send_frame(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                     (uint16_t)frame_height_px,
                                     (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error);

        if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
        {
            yieldcpu(1); // sleep 1 ms

            res = toxav_video_send_frame(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                         (uint16_t)frame_height_px,
                                         (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error);

        }
    }

    return (jint)error;
}
// reverse the order of the U and V planes ---------------


/**
 * Send a video frame to a friend.
 *
 * Y - plane should be of size: height * width
 * U - plane should be of size: (height/2) * (width/2)
 * V - plane should be of size: (height/2) * (width/2)
 *
 * @param friend_number The friend number of the friend to which to send a video
 * frame.
 * @param width Width of the frame in pixels.
 * @param height Height of the frame in pixels.
 * @param y Y (Luminance) plane data.
 * @param u U (Chroma) plane data.
 * @param v V (Chroma) plane data.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1video_1send_1frame(JNIEnv *env, jobject thiz,
        jlong friend_number, jint frame_width_px, jint frame_height_px)
{
    TRACE_LOGGER();
    if(tox_av_global == NULL)
    {
        return (jint)-99;
    }

    if(!video_buffer_2_holds_yuv(frame_width_px, frame_height_px))
    {
        return (jint)-98;
    }

    TOXAV_ERR_SEND_FRAME error;
    video_buffer_2_y_size = (int)(frame_width_px * frame_height_px);
    video_buffer_2_u_size = (int)(video_buffer_2_y_size / 4);
    video_buffer_2_v_size = (int)(video_buffer_2_y_size / 4);
    video_buffer_2_u = (uint8_t *)(video_buffer_2 + video_buffer_2_y_size);
    video_buffer_2_v = (uint8_t *)(video_buffer_2 + video_buffer_2_y_size + video_buffer_2_u_size);
    // dbg(9, "toxav_video_send_frame:fn=%d,video_buffer_2=%p,w=%d,h=%d", (int)friend_number, video_buffer_2, (int)frame_width_px, (int)frame_height_px);
    bool res = toxav_video_send_frame(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                      (uint16_t)frame_height_px,
                                      (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error);

    if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
    {
        // yieldcpu(1); // sleep 1 ms

        res = toxav_video_send_frame(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                     (uint16_t)frame_height_px,
                                     (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error);

        if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
        {
            yieldcpu(1); // sleep 1 ms

            res = toxav_video_send_frame(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                         (uint16_t)frame_height_px,
                                         (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error);

        }
    }

    // dbg(9, "toxav_video_send_frame:res=%d,error=%d", (int)res, (int)error);
    return (jint)error;
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1video_1send_1frame_1age(JNIEnv *env, jobject thiz,
        jlong friend_number, jint frame_width_px, jint frame_height_px, jint age_ms)
{
    TRACE_LOGGER();
    if(tox_av_global == NULL)
    {
        return (jint)-99;
    }

    if(!video_buffer_2_holds_yuv(frame_width_px, frame_height_px))
    {
        return (jint)-98;
    }

    TOXAV_ERR_SEND_FRAME error;
    video_buffer_2_y_size = (int)(frame_width_px * frame_height_px);
    video_buffer_2_u_size = (int)(video_buffer_2_y_size / 4);
    video_buffer_2_v_size = (int)(video_buffer_2_y_size / 4);
    video_buffer_2_u = (uint8_t *)(video_buffer_2 + video_buffer_2_y_size);
    video_buffer_2_v = (uint8_t *)(video_buffer_2 + video_buffer_2_y_size + video_buffer_2_u_size);
    // dbg(9, "toxav_video_send_frame_age:fn=%d,video_buffer_2=%p,w=%d,h=%d", (int)friend_number, video_buffer_2, (int)frame_width_px, (int)frame_height_px);
    bool res = toxav_video_send_frame_age(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                      (uint16_t)frame_height_px,
                                      (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error, (uint32_t)age_ms);

    if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
    {
        // yieldcpu(1); // sleep 1 ms

        res = toxav_video_send_frame_age(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                     (uint16_t)frame_height_px,
                                     (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error, (uint32_t)age_ms);

        if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
        {
            yieldcpu(1); // sleep 1 ms

            res = toxav_video_send_frame_age(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                         (uint16_t)frame_height_px,
                                         (uint8_t *)video_buffer_2, video_buffer_2_u, video_buffer_2_v, &error, (uint32_t)age_ms + 1);

        }
    }

    // dbg(9, "toxav_video_send_frame_age:res=%d,error=%d", (int)res, (int)error);
    return (jint)error;
}

JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1video_1send_1frame_1h264_1age(JNIEnv *env, jobject thiz,
        jlong friend_number, jint frame_width_px, jint frame_height_px, jlong data_len, jint age_ms)
{
    TRACE_LOGGER();
    if(tox_av_global == NULL)
    {
        return (jint)-99;
    }

    if(!video_buffer_2_holds(data_len))
    {
        return (jint)-98;
    }

    TOXAV_ERR_SEND_FRAME error;
    bool res = toxav_video_send_frame_h264_age(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                           (uint16_t)frame_height_px,
                                           (uint8_t *)video_buffer_2,
                                           (uint32_t)data_len, &error, (uint32_t)age_ms);

    if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
    {
        // yieldcpu(1); // sleep 1 ms
        res = toxav_video_send_frame_h264_age(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                          (uint16_t)frame_height_px,
                                          (uint8_t *)video_buffer_2,
                                          (uint32_t)data_len, &error, (uint32_t)(age_ms));

        if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
        {
            yieldcpu(1); // sleep 1 ms
            res = toxav_video_send_frame_h264_age(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                              (uint16_t)frame_height_px,
                                              (uint8_t *)video_buffer_2,
                                              (uint32_t)data_len, &error, (uint32_t)(age_ms + 1));
        }
    }

    // dbg(9, "toxav_video_send_frame_h264:res=%d,error=%d", (int)res, (int)error);
    return (jint)error;
}


JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1video_1send_1frame_1h264(JNIEnv *env, jobject thiz,
        jlong friend_number, jint frame_width_px, jint frame_height_px, jlong data_len)
{
    TRACE_LOGGER();
    if(tox_av_global == NULL)
    {
        return (jint)-99;
    }

    if(!video_buffer_2_holds(data_len))
    {
        return (jint)-98;
    }

    TOXAV_ERR_SEND_FRAME error;
    bool res = toxav_video_send_frame_h264(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                           (uint16_t)frame_height_px,
                                           (uint8_t *)video_buffer_2,
                                           (uint32_t)data_len, &error);

    if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
    {
        // yieldcpu(1); // sleep 1 ms
        res = toxav_video_send_frame_h264(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                          (uint16_t)frame_height_px,
                                          (uint8_t *)video_buffer_2,
                                          (uint32_t)data_len, &error);

        if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
        {
            yieldcpu(1); // sleep 1 ms
            res = toxav_video_send_frame_h264(tox_av_global, (uint32_t)friend_number, (uint16_t)frame_width_px,
                                              (uint16_t)frame_height_px,
                                              (uint8_t *)video_buffer_2,
                                              (uint32_t)data_len, &error);
        }
    }

    // dbg(9, "toxav_video_send_frame_h264:res=%d,error=%d", (int)res, (int)error);
    return (jint)error;
}



/**
 * Send an audio frame to a friend.
 *
 * The expected format of the PCM data is: [s1c1][s1c2][...][s2c1][s2c2][...]...
 * Meaning: sample 1 for channel 1, sample 1 for channel 2, ...
 * For mono audio, this has no meaning, every sample is subsequent. For stereo,
 * this means the expected format is LRLRLR... with samples for left and right
 * alternating.
 *
 * @param friend_number The friend number of the friend to which to send an
 * audio frame.
 * @param pcm An array of audio samples. The size of this array must be
 * sample_count * channels.
 * @param sample_count Number of samples in this frame. Valid numbers here are
 * ((sample rate) * (audio length) / 1000), where audio length can be
 * 2.5, 5, 10, 20, 40 or 60 millseconds.
 * @param channels Number of audio channels. Supported values are 1 and 2.
 * @param sampling_rate Audio sampling rate used in this frame. Valid sampling
 * rates are 8000, 12000, 16000, 24000, or 48000.
 */
JNIEXPORT jint JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_toxav_1audio_1send_1frame(JNIEnv *env, jobject thiz,
        jlong friend_number, jlong sample_count, jint channels, jlong sampling_rate)
{
    TRACE_LOGGER();
    TOXAV_ERR_SEND_FRAME error = 0;

    if(global_toxav_valid != true)
    {
        return (jint)TOXAV_ERR_SEND_FRAME_FRIEND_NOT_IN_CALL;
    }

    if(!audio_buffer_pcm_1_holds(sample_count, channels))
    {
        return (jint)-98;
    }

    if(audio_buffer_pcm_1)
    {
        int16_t *pcm = (int16_t *)audio_buffer_pcm_1;
#if 0
        const int8_t *pcm2 = (int8_t *)pcm;
        dbg(9, "toxav_audio_send_frame: ch:%d r:%d c:%d - %d %d %d %d %d %d %d",
            (int)channels,
            (int)sampling_rate,
            (int)sample_count,
            (int8_t)pcm[0], (int8_t)pcm[1], (int8_t)pcm[2],
            (int8_t)pcm[3], (int8_t)pcm[4], (int8_t)pcm[5],
            (int8_t)pcm[6]);
#endif
        bool res = toxav_audio_send_frame(tox_av_global, (uint32_t)friend_number, pcm, (size_t)sample_count,
                                          (uint8_t)channels, (uint32_t)sampling_rate, &error);


        if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
        {
            res = toxav_audio_send_frame(tox_av_global, (uint32_t)friend_number, pcm, (size_t)sample_count,
                                              (uint8_t)channels, (uint32_t)sampling_rate, &error);

            if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
            {
                // yieldcpu(1); // sleep 1 ms
                res = toxav_audio_send_frame(tox_av_global, (uint32_t)friend_number, pcm, (size_t)sample_count,
                                                  (uint8_t)channels, (uint32_t)sampling_rate, &error);

                if ((res == false) && (error == TOXAV_ERR_SEND_FRAME_SYNC))
                {
                    yieldcpu(1); // sleep 1 ms
                    res = toxav_audio_send_frame(tox_av_global, (uint32_t)friend_number, pcm, (size_t)sample_count,
                                                      (uint8_t)channels, (uint32_t)sampling_rate, &error);
                }

            }
        }
    }

    return (jint)error;
}
// ------------------- AV -------------------
// ------------------- AV -------------------
// ------------------- AV -------------------



// ------------------- audio util function -------------------
// ------------------- audio util function -------------------
// ------------------- audio util function -------------------


/* Do we have a complete, usable set of call audio pipes for this slot?
 * The group audio code shares these pointers and can free them or
 * allocate them for a smaller peer count, so every caller must ask. */
static int videocall_audio_pipe_ready(int slot)
{
    if ((slot < 0) || (slot >= JNI_MAX_CALLS))
    {
        return 0;
    }

    if ((global_group_audio_peerbuffers_buffer == NULL) ||
        (global_group_audio_peerbuffers_buffer_start_pos == NULL) ||
        (global_group_audio_peerbuffers_buffer_end_pos == NULL))
    {
        return 0;
    }

    if ((long)global_group_audio_peerbuffers <= (long)slot)
    {
        return 0;
    }

    return 1;
}

void videocall_audio_alloc_peer_buffer()
{
    /* Idempotent: drop any previous allocation (e.g. a group-audio
     * allocation with a different peer count) before creating the two
     * call pipes. */
    videocall_audio_free_peer_buffer();

    /* one pipe per call slot, so two calls can no longer mix their raw PCM */
    uint32_t num_peers = JNI_MAX_CALLS;
    global___audio_group_ret_buf = (int16_t *)calloc(1, GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);
    global___audio_group_temp_buf = (int16_t *)calloc(1, GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);

    global_group_audio_peerbuffers_buffer =
                (int16_t *)calloc(1, (size_t)(num_peers * GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2));

    global_group_audio_peerbuffers_buffer_start_pos = (size_t *)calloc(1, (size_t)(num_peers * sizeof(size_t)));
    global_group_audio_peerbuffers_buffer_end_pos = (size_t *)calloc(1, (size_t)(num_peers * sizeof(size_t)));
    global_group_audio_peerbuffers = num_peers;

    if (videocall_mix_buf == NULL)
    {
        videocall_mix_buf = (int16_t *)calloc(1, GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);
    }

    if ((global___audio_group_ret_buf == NULL) || (global___audio_group_temp_buf == NULL) ||
        (global_group_audio_peerbuffers_buffer == NULL) ||
        (global_group_audio_peerbuffers_buffer_start_pos == NULL) ||
        (global_group_audio_peerbuffers_buffer_end_pos == NULL))
    {
        /* out of memory: leave NO half allocated pipes behind, every
         * reader checks the pointers before it uses them */
        dbg(0, "videocall_audio_alloc_peer_buffer:out of memory");
        videocall_audio_free_peer_buffer();
        global_group_audio_peerbuffers = 0;
    }
}

/* Clear only the pipe of one call slot. */
void videocall_audio_clear_peer_buffer_slot(int slot)
{
    if (!videocall_audio_pipe_ready(slot))
    {
        return;
    }

    memset(global_group_audio_peerbuffers_buffer + (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * slot), 0,
           GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);

    global_group_audio_peerbuffers_buffer_start_pos[slot] = 0;
    global_group_audio_peerbuffers_buffer_end_pos[slot] = 0;
}

void videocall_audio_clear_peer_buffer()
{
    if (global___audio_group_ret_buf)
    {
        memset(global___audio_group_ret_buf, 0, GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);
    }
    if (global___audio_group_temp_buf)
    {
        memset(global___audio_group_temp_buf, 0, GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);
    }

    /* Reset every call slot: data AND read/write positions. The old
     * version zeroed only slot 0's bytes and left both slots' pointers,
     * so readers kept draining "used" bytes of silence afterwards. */
    int i;
    for (i = 0; i < JNI_MAX_CALLS; i++)
    {
        videocall_audio_clear_peer_buffer_slot(i);
    }
}


void videocall_audio_free_peer_buffer()
{
    free(global_group_audio_peerbuffers_buffer);
    global_group_audio_peerbuffers_buffer = NULL;

    free(global___audio_group_ret_buf);
    global___audio_group_ret_buf = NULL;

    free(global___audio_group_temp_buf);
    global___audio_group_temp_buf = NULL;

    free(global_group_audio_peerbuffers_buffer_start_pos);
    global_group_audio_peerbuffers_buffer_start_pos = NULL;

    free(global_group_audio_peerbuffers_buffer_end_pos);
    global_group_audio_peerbuffers_buffer_end_pos = NULL;

    free(videocall_mix_buf);
    videocall_mix_buf = NULL;

    global_group_audio_peerbuffers = 0;
}

uint32_t videocall_audio_get_samples_in_buffer_slot(int slot)
{
    if (!videocall_audio_pipe_ready(slot))
    {
        return 0;
    }

    uint32_t peernumber = (uint32_t)slot;
    /* Pipe_getUsed() returns bytes; one int16 sample is 2 bytes. */
    return (uint32_t)(Pipe_getUsed(
                &global_group_audio_peerbuffers_buffer_start_pos[peernumber],
                &global_group_audio_peerbuffers_buffer_end_pos[peernumber]) / 2);
}

uint32_t videocall_audio_get_samples_in_buffer()
{
    return videocall_audio_get_samples_in_buffer_slot(0);
}

uint32_t videocall_audio_any_have_sample_count_in_buffer_count_slot(uint32_t sample_count, int slot)
{
    uint32_t ret = 0;

    uint32_t has_samples;
    has_samples = videocall_audio_get_samples_in_buffer_slot(slot);
    if (has_samples >= sample_count)
    {
        ret++;
    }

    return ret;
}

uint32_t videocall_audio_any_have_sample_count_in_buffer_count(uint32_t sample_count)
{
    return videocall_audio_any_have_sample_count_in_buffer_count_slot(sample_count, 0);
}

void videocall_audio_add_buffer__OLD_UNUSED(const int16_t *pcm, uint32_t num_samples)
{
    uint32_t peernumber = 0;

    size_t bytes_free = Pipe_getFree(global_group_audio_peerbuffers_buffer_start_pos + peernumber,
                                     global_group_audio_peerbuffers_buffer_end_pos + peernumber);

    if ((size_t)(num_samples * 2) > bytes_free)
    {
        // not enough space in the ringbuffer
        Pipe_reset(global_group_audio_peerbuffers_buffer_start_pos + peernumber,
                   global_group_audio_peerbuffers_buffer_end_pos + peernumber);
    }

    Pipe_write((const char*)pcm, (size_t)(num_samples * 2),
            global_group_audio_peerbuffers_buffer + (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * peernumber),
            global_group_audio_peerbuffers_buffer_start_pos + peernumber,
            global_group_audio_peerbuffers_buffer_end_pos + peernumber);
}

void videocall_audio_add_buffer(const int16_t *pcm, uint32_t num_samples)
{
    videocall_audio_add_buffer_slot(pcm, num_samples, 0);
}

void videocall_audio_add_buffer_slot(const int16_t *pcm, uint32_t num_samples, int slot)
{
    if (!videocall_audio_pipe_ready(slot))
    {
        return;
    }

    if ((pcm == NULL) || (num_samples == 0))
    {
        return;
    }

    /* one pipe holds GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES samples, a frame
     * that does not fit at all is dropped instead of overflowing */
    if (num_samples >= (uint32_t)GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES)
    {
        return;
    }

    uint32_t peernumber = (uint32_t)slot;
    size_t write_bytes = (size_t)num_samples * 2;
    size_t *rptr = global_group_audio_peerbuffers_buffer_start_pos + peernumber;
    size_t *wptr = global_group_audio_peerbuffers_buffer_end_pos + peernumber;
    void *buf = global_group_audio_peerbuffers_buffer + (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * peernumber);

    size_t bytes_free = Pipe_getFree(rptr, wptr);

    if (write_bytes > bytes_free)
    {
        // Drop oldest samples to make room. Advance read pointer by the deficit.
        // This preserves all recent data and only discards the oldest portion.
        size_t bytes_to_drop = write_bytes - bytes_free;

        // Align to sample boundary (2 bytes per int16_t)
        bytes_to_drop = (bytes_to_drop + 1) & ~(size_t)1;

        // Clamp to total used bytes (never drop more than exists)
        size_t used = Pipe_getUsed(rptr, wptr);
        if (bytes_to_drop > used)
        {
            bytes_to_drop = used;
        }

        // Advance read pointer using existing Pipe function
        Pipe_updateIndex(rptr, bytes_to_drop);
    }

    // Now guaranteed to have enough space. Pipe_write will succeed fully.
    Pipe_write((const char *)pcm, write_bytes, buf, rptr, wptr);
}

size_t videocall_audio_read_buffer(uint32_t num_samples, int16_t *ret_buffer)
{
    return videocall_audio_read_buffer_slot(num_samples, ret_buffer, 0);
}

size_t videocall_audio_read_buffer_slot(uint32_t num_samples, int16_t *ret_buffer, int slot)
{
    if ((!videocall_audio_pipe_ready(slot)) || (ret_buffer == NULL) || (num_samples == 0))
    {
        return 0;
    }

    if (num_samples > (uint32_t)GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES)
    {
        return 0;
    }

    const uint32_t peernumber = (uint32_t)slot;
    const size_t want_bytes = (size_t)num_samples * 2;

    const size_t got_bytes = Pipe_read((char *)ret_buffer, want_bytes,
                                       global_group_audio_peerbuffers_buffer,
                                       global_group_audio_peerbuffers_buffer + (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * peernumber),
                                       global_group_audio_peerbuffers_buffer_start_pos + peernumber,
                                       global_group_audio_peerbuffers_buffer_end_pos + peernumber);

    /* Pipe_read() clamps to what is available. Never leave stale scratch
     * data in the unfilled tail - pad with silence. */
    if (got_bytes < want_bytes)
    {
        memset((char *)ret_buffer + got_bytes, 0, want_bytes - got_bytes);
    }

    return got_bytes;
}







void group_audio_alloc_peer_buffer(uint32_t global_group_audio_acitve_number)
{    
    TOX_ERR_CONFERENCE_PEER_QUERY error;
    // dbg(9, "tox_conference_peer_count:START");
    uint32_t num_peers = tox_conference_peer_count(tox_global,
                                        global_group_audio_acitve_number,
                                        &error);
    // dbg(9, "tox_conference_peer_count:END");

    if (error == TOX_ERR_CONFERENCE_PEER_QUERY_OK)
    {
        // dbg(9, "AAA1");
        global___audio_group_ret_buf = (int16_t *)calloc(1, GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);
        global___audio_group_temp_buf = (int16_t *)calloc(1, GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);

        global_group_audio_peerbuffers_buffer =
                    (int16_t *)calloc(1, (size_t)(num_peers * GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2));
        // dbg(9, "bbb:001:global_group_audio_peerbuffers_buffer=%p", global_group_audio_peerbuffers_buffer);

        global_group_audio_peerbuffers_buffer_start_pos = (size_t *)calloc(1, (size_t)(num_peers * sizeof(size_t)));
        global_group_audio_peerbuffers_buffer_end_pos = (size_t *)calloc(1, (size_t)(num_peers * sizeof(size_t)));
        global_group_audio_peerbuffers = num_peers;
    }
}

void group_audio_free_peer_buffer()
{
    // FFF2
    // dbg(9, "FFF2");
    free(global_group_audio_peerbuffers_buffer);
    global_group_audio_peerbuffers_buffer = NULL;

    free(global___audio_group_ret_buf);
    global___audio_group_ret_buf = NULL;

    free(global___audio_group_temp_buf);
    global___audio_group_temp_buf = NULL;

    free(global_group_audio_peerbuffers_buffer_start_pos);
    global_group_audio_peerbuffers_buffer_start_pos = NULL;

    free(global_group_audio_peerbuffers_buffer_end_pos);
    global_group_audio_peerbuffers_buffer_end_pos = NULL;
}

uint32_t group_audio_get_samples_in_buffer(uint32_t peernumber)
{
    if (global_group_audio_acitve_num == -1)
    {
        return 0;
    }

    /* Pipe_getUsed() returns bytes; one int16 sample is 2 bytes. */
    return (uint32_t)(Pipe_getUsed(
                &global_group_audio_peerbuffers_buffer_start_pos[peernumber],
                &global_group_audio_peerbuffers_buffer_end_pos[peernumber]) / 2);
}

// return how many buffers have more or equal to `sample_count` samples available to read
uint32_t group_audio_any_have_sample_count_in_buffer_count(uint32_t sample_count)
{
    uint32_t ret = 0;

    long i;
    uint32_t has_samples;
    for(i=0;i<global_group_audio_peerbuffers;i++)
    {
        has_samples = group_audio_get_samples_in_buffer(i);
        if (has_samples >= sample_count)
        {
            ret++;
        }
    }

    return ret;
}

// return: allocated new pcm16 buffer, caller needs to free it after use (buffer contains exactly `num_samples` mixed samples)
//         NULL -> some error
int16_t *group_audio_get_mixed_output_buffer(uint32_t num_samples)
{
    if (global_group_audio_acitve_num == -1)
    {
        return NULL;
    }

    // dbg(9, "group_audio_get_mixed_output_buffer:001");
    /* Count peers with ANY samples: partial blocks are mixed too (the
     * per-peer read below is zero-padded via memset). */
    uint32_t num_bufs_ready = group_audio_any_have_sample_count_in_buffer_count(1);
    // dbg(9, "group_audio_get_mixed_output_buffer:002");
    // dbg(9, "group_audio_get_mixed_output_buffer:num_bufs_ready=%d", num_bufs_ready);

    if (num_bufs_ready < 1)
    {
        return NULL;
    }

    const size_t buf_size = (size_t)(num_samples * 2);

    float damping_factor = 1; // (float)num_bufs_ready * 1.5f;
    if (damping_factor < 1)
    {
        damping_factor = 1;
    }
    // dbg(9, "damping_factor:1=%f", damping_factor);

    // ------------ change PCM volume here ------------
    if(audio_play_volume_percent_c < 100)
    {
        if(audio_play_volume_percent_c == 0)
        {
            return NULL;
        }
        else
        {
            damping_factor = damping_factor / volumeMultiplier;
            
            if(audio_play_volume_percent_c < 30)
            {
                damping_factor = damping_factor * 4;
            }
            else if(audio_play_volume_percent_c < 20)
            {
                damping_factor = damping_factor * 7;
            }

            // dbg(9, "damping_factor:2=%f mult=%f vol=%d", damping_factor, volumeMultiplier, audio_play_volume_percent_c);
        }
    }
    // ------------ change PCM volume here ------------



    int16_t *ret_buf = global___audio_group_ret_buf; // (int16_t *)calloc(1, buf_size * 2);
    memset((void *)ret_buf, 0, buf_size);
    //if (!ret_buf)
    //{
    //    return NULL;
    //}

    int16_t *temp_buf = global___audio_group_temp_buf; // (int16_t *)calloc(1, buf_size * 2);

    //if (!temp_buf)
    //{
    //    // FFF3
    //    // dbg(9, "FFF3");
    //    // free(ret_buf);
    //    return NULL;
    //}

    long i;
    uint32_t has_samples;
    for(i=0;i<global_group_audio_peerbuffers;i++)
    {
        has_samples = group_audio_get_samples_in_buffer(i);
        if (has_samples > 0)
        {
            // read and mix from this buffer
            memset((void *)temp_buf, 0, buf_size);
            group_audio_read_buffer((uint32_t)(i), num_samples, temp_buf);

            // ------ now mix it ---------------------------------
            uint32_t j;
            for(j=0;j<num_samples;j++)
            {
                int32_t mixed_sample = (int32_t)ret_buf[j] + (int32_t)( (int32_t)temp_buf[j] / (int32_t)damping_factor );

                if (mixed_sample > INT16_MAX)
                {
                    ret_buf[j] = INT16_MAX;
                }
                else if (mixed_sample < INT16_MIN)
                {
                    ret_buf[j] = INT16_MIN;
                }
                else
                {
                    ret_buf[j] = (int16_t)mixed_sample;
                }
            }
            // ------ now mix it ---------------------------------
        }
    }

    // dbg(9, "group_audio_get_mixed_output_buffer:088");
    // FFF4
    // dbg(9, "FFF4");
    // free(temp_buf);
    // dbg(9, "group_audio_get_mixed_output_buffer:099");

    return ret_buf;
}

void group_audio_add_buffer(uint32_t peernumber, int16_t *pcm, uint32_t num_samples)
{
    if (global_group_audio_acitve_num == -1)
    {
        return;
    }
    
    if ((long)peernumber >= global_group_audio_peerbuffers)
    {
        return;
    }

    size_t bytes_free = Pipe_getFree(global_group_audio_peerbuffers_buffer_start_pos + peernumber,
                                     global_group_audio_peerbuffers_buffer_end_pos + peernumber);

    if ((size_t)(num_samples * 2) > bytes_free)
    {
        // not enough space in the ringbuffer
        // dbg(9, "group_audio_add_buffer:not enough space in the ringbuffer");
        Pipe_reset(global_group_audio_peerbuffers_buffer_start_pos + peernumber,
                   global_group_audio_peerbuffers_buffer_end_pos + peernumber);
    }

    // dbg(9, "bbb:002:global_group_audio_peerbuffers_buffer=%p", global_group_audio_peerbuffers_buffer);

    Pipe_write((const char*)pcm, (size_t)(num_samples * 2),
            global_group_audio_peerbuffers_buffer + (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * peernumber),
            global_group_audio_peerbuffers_buffer_start_pos + peernumber,
            global_group_audio_peerbuffers_buffer_end_pos + peernumber);
}

void group_audio_read_buffer(uint32_t peernumber, uint32_t num_samples, int16_t *ret_buffer)
{
    // dbg(9, "group_audio_read_buffer:001");

    if ((long)peernumber >= global_group_audio_peerbuffers)
    {
        return;
    }

    if (!ret_buffer)
    {
        // dbg(9, "group_audio_read_buffer:002");
        return;
    }

    if (global_group_audio_acitve_num == -1)
    {
        // dbg(9, "group_audio_read_buffer:003");
        return;
    }

    // dbg(9, "group_audio_read_buffer:004");
    // dbg(9, "bbb:003:global_group_audio_peerbuffers_buffer=%p", global_group_audio_peerbuffers_buffer);

    Pipe_read((char *)ret_buffer, (size_t)(num_samples * 2),
            global_group_audio_peerbuffers_buffer,
            global_group_audio_peerbuffers_buffer + (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * peernumber),
            global_group_audio_peerbuffers_buffer_start_pos + peernumber,
            global_group_audio_peerbuffers_buffer_end_pos + peernumber);

    // dbg(9, "group_audio_read_buffer:005");
}

float interpolate_linear(int16_t start, int16_t end, float interpolation_position)
{
    if (interpolation_position <= 0.0)
    {
        return (float)start;
    }
    else if (interpolation_position >= 1.0)
    {
        return (float)end;
    }
    else
    {
        return (
                ((1.0f - interpolation_position) * (float)start)
                +
                (interpolation_position * (float)end)
               );
    }
}


// allowed input sample rates: 8000, 12000, 16000, 24000, 48000
//
// return: allocated new pcm16 buffer, caller needs to free it after use
//         NULL -> some error
int16_t *upsample_to_48khz(int16_t *pcm, size_t sample_count, uint8_t channels, uint32_t sampling_rate, uint32_t *sample_count_new)
{    
    if (sample_count < 2)
    {
        return NULL;
    }

    int upsample_factor = 1;

    if (sampling_rate == 8000)
    {
        upsample_factor = 6;
    }
    else if (sampling_rate == 12000)
    {
        upsample_factor = 4;
    }
    else if (sampling_rate == 16000)
    {
        upsample_factor = 3;
    }
    else if (sampling_rate == 24000)
    {
        upsample_factor = 2;
    }
    else if (sampling_rate == 48000)
    {
        upsample_factor = 1;
    }
    else
    {
        return NULL;
    }
    
    if (!sample_count_new)
    {
        return NULL;
    }
    
    *sample_count_new = sample_count * upsample_factor;

    int32_t new_buffer_byte_size = (*sample_count_new) * 2;
    int16_t *new_pcm_buffer = calloc(1, (size_t)new_buffer_byte_size); // 48kHz , mono, PCM Int16 signed
    memset(new_pcm_buffer, 0, new_buffer_byte_size);
    int16_t *new_pcm_buffer_pos = new_pcm_buffer;

    int32_t i;
    int32_t j;
    int16_t *pcm_next;

    if ((sampling_rate == 48000) && (channels == 2))
    {
        pcm_next = pcm;
        for (i = 0; i < (int32_t)sample_count; i++)
        {
            // copy each int16 sample from the LEFT channel to the result buffer
            memcpy(new_pcm_buffer_pos, pcm_next, 2);
            pcm_next++; // current sample for RIGHT channel
            pcm_next++; // next sample for LEFT channel
            new_pcm_buffer_pos++; // advance result buffer
        }

        return new_pcm_buffer;
    }


    for (i = 0; i < ((int32_t)sample_count - 1); i++)
    {
        pcm_next = pcm + 1;
        if (channels == 2)
        {
            pcm_next++;
        }

        for (j = 0; j < upsample_factor; j++)
        {

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wbad-function-cast"
            // we are converting the returned "float" to "int16_t"
            *new_pcm_buffer_pos = (int16_t)interpolate_linear(*pcm, *pcm_next, (float)j / (float)upsample_factor);
#pragma GCC diagnostic pop

            new_pcm_buffer_pos++;
        }

        pcm++;
        if (channels == 2)
        {
            pcm++;
        }
    }

    *new_pcm_buffer_pos = *pcm;
    return new_pcm_buffer;
}


void Pipe_reset(size_t *_rptr, size_t *_wptr)
{
    *_wptr = 0;
    *_rptr = 0;
}

size_t Pipe_read(char* data, size_t bytes, void * check_buf, void *_buf, size_t *_rptr, size_t *_wptr)
{
    if (!data)
    {
        return 0;
    }

    if (!check_buf)
    {
        return 0;
    }

    bytes = min(bytes, Pipe_getUsed(_rptr, _wptr));
    const size_t bytes_read1 = min(bytes, (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2) - (*_rptr));
    // dbg(9, "Pipe_read:006:data=%p check_buf=%p _buf=%p _rptr=%p, _rptr=%d bytes_read1=%d bytes=%d", data, check_buf, _buf, _rptr, (int)(*_rptr), bytes_read1, bytes);
    memcpy(data, (char *)_buf + (*_rptr), bytes_read1);
    memcpy(data + bytes_read1, _buf, bytes - bytes_read1);
    Pipe_updateIndex(_rptr, bytes);

    return bytes;
}

size_t Pipe_write(const char* data, size_t bytes, void *_buf, size_t *_rptr, size_t *_wptr)
{

    if (!data)
    {
        return 0;
    }

    if (!_buf)
    {
        return 0;
    }

    bytes = min(bytes, Pipe_getFree(_rptr, _wptr));
    const size_t bytes_write1 = min(bytes, (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2) - *_wptr); 
    memcpy((char *)_buf + *_wptr, data, bytes_write1);
    memcpy(_buf, data + bytes_write1, bytes - bytes_write1);
    Pipe_updateIndex(_wptr, bytes);


    return bytes;
}

void Pipe_dump(void *_buf)
{
    printf("buf=");
    int i;
    for (i=0;i<(GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);i++)
    {
        printf("%d;", ((uint8_t *)_buf)[i]);
    }
    printf("\n");
}

size_t Pipe_getUsed(size_t *_rptr, size_t *_wptr)
{
    if (*_wptr >= *_rptr)
    {
        return *_wptr - *_rptr;
    }
    else
    {
        return (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2) - *_rptr + *_wptr;
    }
}

void Pipe_updateIndex(size_t *index, size_t bytes)
{
    if (bytes >= (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2) - *index)
    {
        *index = *index + bytes - (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);
    }
    else
    {
        *index = *index + bytes;
    }
}

size_t Pipe_getFree(size_t *_rptr, size_t *_wptr)
{
    return ((GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2) - 1 - *_wptr + *_rptr) % (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);
}



// ------------------- audio util function -------------------
// ------------------- audio util function -------------------
// ------------------- audio util function -------------------



// --------------- _toxfuncs_ ---------------
// --------------- _toxfuncs_ ---------------
// --------------- _toxfuncs_ ---------------


JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_getNativeLibTOXGITHASH(JNIEnv *env, jobject thiz)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunreachable-code-return"

    TRACE_LOGGER();

#if defined(TOX_GIT_COMMIT_HASH)
    if (strlen(TOX_GIT_COMMIT_HASH) < 2)
    {
        return (*env)->NewStringUTF(env, "00000002");
    }
    else
    {
        return (*env)->NewStringUTF(env, TOX_GIT_COMMIT_HASH);
    }
#else
    return (*env)->NewStringUTF(env, "00000001");
#endif

#pragma GCC diagnostic pop
}


JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_getNativeLibGITHASH(JNIEnv *env, jobject thiz)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunreachable-code-return"

    TRACE_LOGGER();

#if defined(GIT_HASH)
    if (strlen(GIT_HASH) < 2)
    {
        return (*env)->NewStringUTF(env, "00000002");
    }
    else
    {
        return (*env)->NewStringUTF(env, GIT_HASH);
    }
#else
    return (*env)->NewStringUTF(env, "00000001");
#endif

#pragma GCC diagnostic pop
}

// JNIEXPORT void JNICALL
// Java_com_zoffcc_applications_trifa_MainActivity_toxloop(JNIEnv* env, jobject thiz)
// {
//  _main_();
// }

// ------------------------------------------------------------------------------------------------
// taken from:
// https://github.com/googlesamples/android-ndk/blob/master/hello-jni/app/src/main/cpp/hello-jni.c
// ------------------------------------------------------------------------------------------------


JNIEXPORT jstring JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_getNativeLibAPI(JNIEnv *env, jobject thiz)
{
    TRACE_LOGGER();

#if defined(__arm__)
#if defined(__ARM_ARCH_7A__)
#if defined(__ARM_NEON__)
#if defined(__ARM_PCS_VFP)
#define ABI "armeabi-v7a/NEON (hard-float)"
#else
#define ABI "armeabi-v7a/NEON"
#endif
#else
#if defined(__ARM_PCS_VFP)
#define ABI "armeabi-v7a (hard-float)"
#else
#define ABI "armeabi-v7a"
#endif
#endif
#else
#define ABI "armeabi"
#endif
#elif defined(__i386__)
#define ABI "x86"
#elif defined(__x86_64__)
#define ABI "x86_64"
#elif defined(__mips64)  /* mips64el-* toolchain defines __mips__ too */
#define ABI "mips64"
#elif defined(__mips__)
#define ABI "mips"
#elif defined(__aarch64__)
#define ABI "arm64-v8a"
#else
#define ABI "unknown"
#endif
    return (*env)->NewStringUTF(env, "Native Code Compiled with ABI:" ABI "");
}


// ------------- JNI -------------
// ------------- JNI -------------
// ------------- JNI -------------


// ----------- produce a Crash to test Crash Detector -----------
// ----------- produce a Crash to test Crash Detector -----------
// ----------- produce a Crash to test Crash Detector -----------
// void Java_com_zoffcc_applications_trifa_MainActivity_AppCrashC__XX_real(JNIEnv* env, jobject thiz) __attribute__((optimize("-O0")));
// void Java_com_zoffcc_applications_trifa_MainActivity_AppCrashC__XX_real(JNIEnv* env, jobject thiz) __attribute__((optimize("O0")));
void Java_com_zoffcc_applications_trifa_MainActivity_AppCrashC__XX_real(JNIEnv *env, jobject thiz)
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wnull-dereference"

    // int i = 3;
    // i = (1 / 0);
    char *name = NULL;
    name = (char *)0;
    name = "ekrpowekrp";
    int *pi;
    int c;
    pi = NULL;
    c = *pi;
    int *x = NULL;
    int y = *x;
    y = y + 1;
    *(long *)0 = 0xDEADBEEF;

#pragma GCC diagnostic pop
}

JNIEXPORT void JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_AppCrashC(JNIEnv *env, jobject thiz)
{
    Java_com_zoffcc_applications_trifa_MainActivity_AppCrashC__XX_real(env, thiz);
}
// ----------- produce a Crash to test Crash Detector -----------
// ----------- produce a Crash to test Crash Detector -----------
// ----------- produce a Crash to test Crash Detector -----------





