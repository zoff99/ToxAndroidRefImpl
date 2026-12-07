#ifdef FUNCTION_FILE_INCLUDED_BY_TEST
/* whitebox group: included by the test file, not compiled on its own */
/* Extracted from ../jni-c-toxcore.c: define:min */
#define min(a,b) \
   ({ __typeof__ (a) _a = (a); \
       __typeof__ (b) _b = (b); \
     _a < _b ? _a : _b; })

/* Extracted from ../jni-c-toxcore.c: define:PROCESS_GROUP_INCOMING_AUDIO_EVERY_MS */
#define PROCESS_GROUP_INCOMING_AUDIO_EVERY_MS 40

/* Extracted from ../jni-c-toxcore.c: define:GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES */
#define GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES (48000*(PROCESS_GROUP_INCOMING_AUDIO_EVERY_MS * 20)/1000) // XY ms PCM16 buffer @48kHz mono int16_t values

/* Extracted from ../jni-c-toxcore.c: var:cachedJVM */
JavaVM *cachedJVM = NULL;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1 */
uint8_t *video_buffer_1 = NULL;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1_u */
uint8_t *video_buffer_1_u = NULL;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1_v */
uint8_t *video_buffer_1_v = NULL;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1_size */
long video_buffer_1_size = 0;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1_width */
int video_buffer_1_width = 0;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1_height */
int video_buffer_1_height = 0;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1_y_size */
int video_buffer_1_y_size = 0;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1_u_size */
int video_buffer_1_u_size = 0;

/* Extracted from ../jni-c-toxcore.c: var:video_buffer_1_v_size */
int video_buffer_1_v_size = 0;

/* Extracted from ../jni-c-toxcore.c: var:audio_buffer_pcm_2 */
uint8_t *audio_buffer_pcm_2 = NULL;

/* Extracted from ../jni-c-toxcore.c: var:audio_buffer_pcm_2_size */
long audio_buffer_pcm_2_size = 0;

/* Extracted from ../jni-c-toxcore.c: var:audio_play_volume_percent_c */
int audio_play_volume_percent_c = 10;

/* Extracted from ../jni-c-toxcore.c: var:volumeMultiplier */
float volumeMultiplier = -20.0f;

/* Extracted from ../jni-c-toxcore.c: var:global_group_audio_acitve_num */
long global_group_audio_acitve_num = -1;

/* Extracted from ../jni-c-toxcore.c: var:global_videocall_audio_acitve_num */
long global_videocall_audio_acitve_num = -1;

/* Extracted from ../jni-c-toxcore.c: var:global_videocall_audio_sample_rate */
int global_videocall_audio_sample_rate = 48000;

/* Extracted from ../jni-c-toxcore.c: var:global_videocall_audio_channels */
int global_videocall_audio_channels = 1;

/* Extracted from ../jni-c-toxcore.c: var:global_group_audio_peerbuffers */
long global_group_audio_peerbuffers = 0;

/* Extracted from ../jni-c-toxcore.c: var:global_call_audio_last_pts */
uint64_t global_call_audio_last_pts = 0;

/* Extracted from ../jni-c-toxcore.c: var:global_group_audio_peerbuffers_buffer */
int16_t *global_group_audio_peerbuffers_buffer = NULL;

/* Extracted from ../jni-c-toxcore.c: var:global_group_audio_peerbuffers_buffer_start_pos */
size_t *global_group_audio_peerbuffers_buffer_start_pos = NULL; // byte position inside the buffer where valid data starts

/* Extracted from ../jni-c-toxcore.c: var:global_group_audio_peerbuffers_buffer_end_pos */
size_t *global_group_audio_peerbuffers_buffer_end_pos = NULL; // byte position inside the buffer where valid can be added at

/* Extracted from ../jni-c-toxcore.c: var:global___audio_group_ret_buf */
int16_t *global___audio_group_ret_buf = NULL;

/* Extracted from ../jni-c-toxcore.c: var:global___audio_group_temp_buf */
int16_t *global___audio_group_temp_buf = NULL;

/* Extracted from ../jni-c-toxcore.c: var:group_audio___mutex */
pthread_mutex_t group_audio___mutex;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_call_cb_method */
jmethodID android_toxav_callback_call_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_video_receive_frame_cb_method */
jmethodID android_toxav_callback_video_receive_frame_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_video_receive_frame_pts_cb_method */
jmethodID android_toxav_callback_video_receive_frame_pts_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_video_receive_frame_h264_cb_method */
jmethodID android_toxav_callback_video_receive_frame_h264_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_call_state_cb_method */
jmethodID android_toxav_callback_call_state_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_bit_rate_status_cb_method */
jmethodID android_toxav_callback_bit_rate_status_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_audio_receive_frame_cb_method */
jmethodID android_toxav_callback_audio_receive_frame_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_audio_receive_frame_pts_cb_method */
jmethodID android_toxav_callback_audio_receive_frame_pts_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: var:android_toxav_callback_call_comm_cb_method */
jmethodID android_toxav_callback_call_comm_cb_method = NULL;

/* Extracted from ../jni-c-toxcore.c: region:JNI_MAX_CALLS..slot_for_friend */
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

/* Extracted from ../jni-c-toxcore.c: Pipe_updateIndex */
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

/* Extracted from ../jni-c-toxcore.c: Pipe_getUsed */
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

/* Extracted from ../jni-c-toxcore.c: Pipe_getFree */
size_t Pipe_getFree(size_t *_rptr, size_t *_wptr)
{
    return ((GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2) - 1 - *_wptr + *_rptr) % (GROUPAUDIO_PCM_BUFFER_SIZE_SAMPLES * 2);
}

/* Extracted from ../jni-c-toxcore.c: Pipe_reset */
void Pipe_reset(size_t *_rptr, size_t *_wptr)
{
    *_wptr = 0;
    *_rptr = 0;
}

/* Extracted from ../jni-c-toxcore.c: Pipe_read */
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

/* Extracted from ../jni-c-toxcore.c: Pipe_write */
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

/* Extracted from ../jni-c-toxcore.c: change_audio_volume_pcm_null */
void change_audio_volume_pcm_null(int16_t *buf, size_t buf_size_bytes)
{
    memset(buf, 0, buf_size_bytes);
}

/* Extracted from ../jni-c-toxcore.c: change_audio_volume_pcm */
void change_audio_volume_pcm(int16_t *buf, size_t num_samples)
{
    for(size_t i = 0; i < num_samples; i++)
    {
        buf[i] = buf[i] * volumeMultiplier;
    }
}

/* Extracted from ../jni-c-toxcore.c: videocall_pcm_gain_percent */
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

/* Extracted from ../jni-c-toxcore.c: videocall_pcm_mix_add */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_pipe_ready */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_alloc_peer_buffer */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_clear_peer_buffer_slot */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_clear_peer_buffer */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_free_peer_buffer */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_get_samples_in_buffer_slot */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_get_samples_in_buffer */
uint32_t videocall_audio_get_samples_in_buffer()
{
    return videocall_audio_get_samples_in_buffer_slot(0);
}

/* Extracted from ../jni-c-toxcore.c: videocall_audio_any_have_sample_count_in_buffer_count_slot */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_any_have_sample_count_in_buffer_count */
uint32_t videocall_audio_any_have_sample_count_in_buffer_count(uint32_t sample_count)
{
    return videocall_audio_any_have_sample_count_in_buffer_count_slot(sample_count, 0);
}

/* Extracted from ../jni-c-toxcore.c: videocall_audio_add_buffer_slot */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_add_buffer */
void videocall_audio_add_buffer(const int16_t *pcm, uint32_t num_samples)
{
    videocall_audio_add_buffer_slot(pcm, num_samples, 0);
}

/* Extracted from ../jni-c-toxcore.c: videocall_audio_read_buffer_slot */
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

/* Extracted from ../jni-c-toxcore.c: videocall_audio_read_buffer */
size_t videocall_audio_read_buffer(uint32_t num_samples, int16_t *ret_buffer)
{
    return videocall_audio_read_buffer_slot(num_samples, ret_buffer, 0);
}

/* Extracted from ../jni-c-toxcore.c: group_audio_get_samples_in_buffer */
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

/* Extracted from ../jni-c-toxcore.c: process_incoming_videocall_audio_on_iterate */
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

/* Extracted from ../jni-c-toxcore.c: jni_getenv=real_jni_getenv */
JNIEnv *real_jni_getenv()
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

/* Extracted from ../jni-c-toxcore.c: AttachJava */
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

/* Extracted from ../jni-c-toxcore.c: jni_clear_pending_exception */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_call_state_cb */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_bit_rate_status_cb */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_call_comm_cb */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_audio_receive_frame_cb */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_audio_receive_frame_pts_cb */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_video_receive_frame_cb */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_video_receive_frame_pts_cb */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_video_receive_frame_h264_cb */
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

/* Extracted from ../jni-c-toxcore.c: android_toxav_callback_call_cb */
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

/* Extracted from ../jni-c-toxcore.c: copy_incoming_video_frame */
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

/* Extracted from ../jni-c-toxcore.c: copy_incoming_video_frame_slot */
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

/* Extracted from ../jni-c-toxcore.c: copy_incoming_h264_frame_slot */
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

/* Extracted from ../jni-c-toxcore.c: toxav_video_receive_frame_cb_ */
void toxav_video_receive_frame_cb_(ToxAV *av, uint32_t friend_number, uint16_t width, uint16_t height,
                                   const uint8_t *y, const uint8_t *u, const uint8_t *v, int32_t ystride, int32_t ustride, int32_t vstride,
                                   void *user_data)
{
    const int slot = slot_for_friend(friend_number);

    copy_incoming_video_frame_slot(slot, width, height, y, u, v, ystride, ustride, vstride);

    android_toxav_callback_video_receive_frame_cb(friend_number, width, height, ystride, ustride, vstride);
}

/* Extracted from ../jni-c-toxcore.c: toxav_video_receive_frame_pts_cb_ */
void toxav_video_receive_frame_pts_cb_(ToxAV *av, uint32_t friend_number, uint16_t width, uint16_t height,
                                   const uint8_t *y, const uint8_t *u, const uint8_t *v, int32_t ystride, int32_t ustride, int32_t vstride,
                                   void *user_data, uint64_t pts)
{
    const int slot = slot_for_friend(friend_number);

    copy_incoming_video_frame_slot(slot, width, height, y, u, v, ystride, ustride, vstride);

    android_toxav_callback_video_receive_frame_pts_cb(friend_number, width, height, ystride, ustride, vstride, pts);
}

/* Extracted from ../jni-c-toxcore.c: toxav_video_receive_frame_h264_cb_ */
void toxav_video_receive_frame_h264_cb_(ToxAV *av, uint32_t friend_number, const uint8_t *buf,
                                        const uint32_t buf_size, void *user_data)
{
    const int slot = slot_for_friend(friend_number);

    copy_incoming_h264_frame_slot(slot, buf, buf_size);

    android_toxav_callback_video_receive_frame_h264_cb(friend_number, buf_size);
}

/* Extracted from ../jni-c-toxcore.c: toxav_audio_receive_frame_cb_ */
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

/* Extracted from ../jni-c-toxcore.c: toxav_audio_receive_frame_pts_cb_ */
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

/* Extracted from ../jni-c-toxcore.c: toxav_call_cb_ */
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

/* Extracted from ../jni-c-toxcore.c: Java_com_zoffcc_applications_trifa_MainActivity_set_1call_1slot */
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

/* Extracted from ../jni-c-toxcore.c: Java_com_zoffcc_applications_trifa_MainActivity_set_1call_1audio_1play_1gain */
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

/* Extracted from ../jni-c-toxcore.c: Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1video_1buffer_1slot */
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

/* Extracted from ../jni-c-toxcore.c: Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1video_1buffer */
/* Old single call entry point, kept so nothing breaks: it is slot 0. */
JNIEXPORT jlong JNICALL
Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1video_1buffer(JNIEnv *env, jobject thiz, jobject buffer,
        jint frame_width_px, jint frame_height_px)
{
    TRACE_LOGGER();
    return Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1video_1buffer_1slot(env, thiz, buffer,
            frame_width_px, frame_height_px, 0);
}

/* Extracted from ../jni-c-toxcore.c: Java_com_zoffcc_applications_trifa_MainActivity_set_1JNI_1audio_1buffer2 */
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
#endif /* FUNCTION_FILE_INCLUDED_BY_TEST */
