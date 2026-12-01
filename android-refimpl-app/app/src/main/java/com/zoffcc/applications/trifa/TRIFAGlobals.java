/**
 * [TRIfA], Java part of Tox Reference Implementation for Android
 * Copyright (C) 2017 Zoff <zoff@zoff.cc>
 * <p>
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * version 2 as published by the Free Software Foundation.
 * <p>
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * <p>
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA  02110-1301, USA.
 */

package com.zoffcc.applications.trifa;

import android.graphics.Color;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import static com.zoffcc.applications.trifa.ToxVars.MAX_FILE_DATA_SIZE;

public class TRIFAGlobals
{
    static String global_my_toxid = "";
    static String global_my_name = "";
    static String global_my_status_message = "";
    static boolean bootstrapping = false;
    static int global_self_connection_status = ToxVars.TOX_CONNECTION.TOX_CONNECTION_NONE.value;
    static long global_self_last_went_online_timestamp = -1;
    static long global_self_last_went_offline_timestamp = -1;
    static long global_last_activity_for_battery_savings_ts = -1;
    static String global_last_activity_for_battery_savings_reason = "";
    static long global_last_activity_for_FRIEND_MSG_INCOMING_ts = -1;
    static long global_last_activity_for_GROUP_MSG_INCOMING_ts = -1;
    static boolean global_showing_messageview = false;
    static boolean global_showing_anygroupview = false;
    final static int TOX_MIN_NORMAL_ITERATE_DELTA_MS = 100;
    static int global_tox_self_status = ToxVars.TOX_USER_STATUS.TOX_USER_STATUS_NONE.value;

    static String global_notification_token = null;
    final static int MAX_PUSH_URL_LENGTH = 3000;
    final static String NOTIFICATION_TOKEN_DB_KEY = "NotificationToken";
    final static String NOTIFICATION_TOKEN_DB_KEY_NEED_ACK = "NotificationTokenNeedACK";
    final static String NOTIFICATION_FCM_PUSH_URL_PREFIX = "https://tox.zoff.xyz/toxfcm/fcm.php?id=";
    final static String NOTIFICATION_FCM_PUSH_URL_PREFIX_OLD = "https://toxcon2020.zoff.cc/toxfcm/fcm.php?id=";
    final static String NOTIFICATION_UP_PUSH_URL_PREFIX = "https://gotify1.unifiedpush.org/UP?token=";
    final static String NOTIFICATION_NTFY_PUSH_URL_PREFIX = "https://ntfy.sh/";
    final static String NOTIFICATION_SUNUP_PUSH_URL_PREFIX = "https://updates.push.services.mozilla.com/wpush/";

    final static String TOX_PUSH_MSG_APP_WEBDOWNLOAD = "https://github.com/zoff99/tox_push_msg_app/releases/latest/download/play.pushmsg.apk";
    final static String TOX_PUSH_MSG_APP_PLAYSTORE = "https://play.google.com/store/apps/details?id=com.zoffcc.applications.pushmsg";
    final static String TOX_PUSH_SETUP_HOWTO_URL = "https://zoff99.github.io/ToxAndroidRefImpl/PUSH_NOTIFICATION.html";

    final static String TRIFA_GITHUB_REPO_URL = "https://github.com/zoff99/ToxAndroidRefImpl";
    final static String TRIFA_GITHUB_NEW_ISSUE_URL = TRIFA_GITHUB_REPO_URL + "/issues/new";

    final static int FAST_ITERATION_THRESHOLD_MS = 15;
    final static int FAST_ITERATION_THRESHOLD_DURATION_MS = 5000;

    // fraction of the list width the user must swipe to commit a pin/unpin swipe.
    // unpinning is intentionally harder: it needs a much longer swipe than pinning.
    final static float SWIPE_PIN_THRESHOLD = 0.45f; // right swipe (pin): xx% of the list width
    final static float SWIPE_UNPIN_THRESHOLD = 0.6f; // left swipe (unpin): xx% of the list width
    // once a swipe passes its commit threshold the reveal icon "arms": it changes
    // color and gently grows to this scale, then shrinks back below the threshold.
    final static float SWIPE_ICON_ARMED_SCALE = 1.25f; // armed icon size: 125% of normal
    final static int SWIPE_ICON_ANIM_MS = 150; // grow/shrink animation duration in ms
    // fraction of the list width the user must swipe to quote (reply to) an
    // incoming message in the friend/group/conference message lists.
    final static float SWIPE_REPLY_THRESHOLD = 0.25f;
    // the reply icon grows even larger than the friendlist swipe icons when
    // armed, so the "release to quote" moment is unmistakable.
    final static float SWIPE_REPLY_ICON_ARMED_SCALE = 1.5f; // armed reply icon: 150% of normal

    static volatile boolean HAVE_INTERNET_CONNECTIVITY = true;
    final static int TOX_BOOTSTRAP_MIN_INTERVAL_SECS = 60; // 60 seconds
    final static int TOX_BOOTSTRAP_AGAIN_AFTER_OFFLINE_MILLIS =
            1000 * 60 * 2; // bootstrap again after 2 minutes offline
    final static int SECONDS_TO_STAY_ONLINE_IN_BATTERY_SAVINGS_MODE = 60 * 4; // 4 minutes
    static long BATTERY_OPTIMIZATION_SLEEP_IN_MILLIS = 15 * 1000 * 60; // 15 minutes default
    final static int HIGH_NETWORK_ACTIVITY_THRESHOLD_KBYTES = 100;
    final static int NETWORK_SPEED_SAMPLE_EVERY_SECONDS = 20;

    // Reconnect flaps must NOT restart the "recently online" battery-sleep cooldown.
    // Only the very first connect, or a real outage (offline >= this value), resets
    // global_self_last_went_online_timestamp. Observed flap outages on bad mobile links
    // are 7-15 s; real events (sleep wake, minutes-long outages) are far above this.
    static final long SELF_RECONNECT_COOLDOWN_MS = 60 * 1000;

    static int AUTO_ACCEPT_FT_MAX_IMAGE_SIZE_IN_MB = 12;
    static int AUTO_ACCEPT_FT_MAX_VIDEO_SIZE_IN_MB = 40;
    static int AUTO_ACCEPT_FT_MAX_ANYKIND_SIZE_IN_MB = 200;

    public static final String MY_PACKAGE_NAME = "com.zoffcc.applications.trifa";
    public static final int CONFERENCE_COOKIE_LENGTH = 35;
    public static final int CONFERENCE_ID_LENGTH = 32;
    public static final int GROUP_ID_LENGTH = 32;

    public static final String TEXT_QUOTE_STRING_1 = "----\n";
    public static final String TEXT_QUOTE_STRING_2 = "\n----";

    public static final int MAX_TEXTMSG_RESEND_COUNT_OLDMSG_VERSION = 4;

    public static final int TOX_NGC_HISTORY_SYNC_MAX_PEERNAME_BYTES = 25;
    public static final int TOX_NGC_HISTORY_SYNC_MAX_FILENAME_BYTES = 255;
    public static final int TOX_NGC_HISTORY_SYNC_MAX_SECONDS_BACK = 130 * 60; // 130 minutes

    public static final long NGC_NEW_PEERS_TIMEDELTA_IN_MS = (2 * 3600) * 1000; // 2hrs in millis

    public static final int FAB_SCROLL_TO_BOTTOM_FADEOUT_MS = 300;
    public static final int FAB_SCROLL_TO_BOTTOM_FADEIN_MS = 200;

    public static final long UINT32_MAX_JAVA = 4294967295L; // 0xffffffff == UINT32_MAX
    public static final long MiByte_BYTES = (1014 * 1024);
    public static final long MAX_ALLOWED_INCOMING_FILESIZE_BYTES = 10 * 1024 * MiByte_BYTES; // 10 GiBytes max incoming files !
    /*
     // HINT: java does NOT have an unsigned 64 bit number!
    public static final long UINT64_MAX_JAVA = 0xffffffffffffffffL; // 0xffffffffffffffff == UINT64_MAX
     */

    // ----------
    // https://toxme.io/u/echobot
    //  echobot@toxme.io
    final static String ECHOBOT_TOXID = "76518406F6A9F2217E8DC487CC783C25CC16A15EB36FF32E335A235342C48A39218F515C39A6";
    final static String ECHOBOT_INIT_NAME = "Echobot";
    final static String ECHOBOT_INIT_STATUSMSG = "A tiny bot to test Tox audio and video.";
    //
    final static String TOXIRC_TOKTOK_CONFID = "836eaf5f6af15a9608feb231e48112f074b7625c054446163a4d8311a5abbb19";
    final static String TOXIRC_PUBKEY = "A922A51E1C91205B9F7992E2273107D47C72E8AE909C61C28A77A4A2A115431B";
    //
    final static String TOXIRC_TOKTOK_GROUPID = "fcd19cef34d5fcc970562c849808c370fb6c54fbc1a1c74d9691582ed597dd61";
    final static String TOXIRC_NGC_PUBKEY = "7C6F258261CB4BB3A1ADD7756728558926E8BD794E340FC1DED13343726FDB75";
    final static String TOXIRC_TOKTOK_IRC_USER_PUBKEY = "05D78D2393A4DFB689912C567341EC5B1B2E1591B1FE14B46CBD31899F6F5";
    //
    final static String TOX_TRIFA_PUBLIC_GROUPID = "154b3973bd0e66304fd6179a8a54759073649e09e6e368f0334fc6ed666ab762";
    // ----------

    final static String DEBUG_VIDEO_CAPTURE_TAG = "DEBUG_VIDEO_CAPTURE"; // grep-able tag for video capture/send debug logs (adb logcat -s DEBUG_VIDEO_CAPTURE)

    final static boolean ADD_BOTS_ON_STARTUP = true;
    final static boolean DELETE_SQL_AND_VFS_ON_ERROR = false; // true -> will delete all data on any ERROR with SQL and VFS !!!

    final static String VFS_TMP_FILE_DIR = "/tempdir/files/";
    // final static String VFS_TMP_AVATAR_DIR = "/avatar_tempdir/files/"; // TODO: avatar should get their own directory!
    final static String VFS_FILE_DIR = "/datadir/files/";
    final static String VFS_OWN_AVATAR_DIR = "/datadir/myavatar/";
    final static String VFS_OWN_AVATAR_DIR_FILE_EXTENSION = ".png";
    final static String VFS_OWN_AVATAR_DIR_FILENAME_NO_EXTENSION = "avatar";
    final static String VFS_OWN_AVATAR_DIR_FILENAME_WITH_EXTENSION =
            VFS_OWN_AVATAR_DIR_FILENAME_NO_EXTENSION + VFS_OWN_AVATAR_DIR_FILE_EXTENSION;
    static String VFS_PREFIX = ""; // only set for normal (unencrypted) storage

    final static String FRIEND_AVATAR_FILENAME = "_____xyz____avatar.png";

    final static long AVATAR_INCOMING_MAX_BYTE_SIZE = 1 * 1024 * 1024; // limit incoming avatars at 1MByte size
    final static long AVATAR_SELF_MAX_BYTE_SIZE = 1 * 1024 * 1024; // limit incoming avatars at 1MByte size

    final static long FT_OUTGOING_FILESIZE_BYTE_USE_STORAGE_FRAMEWORK =
            2 * 1024 * MiByte_BYTES; // above this size we need Storage Framework for outgoing FTs
    final static long FT_OUTGOING_FILESIZE_NGC_MAX_TOTAL = 20 * 1024 * 1024; // 20MByte max outgoing NGC filesize
    final static long FT_OUTGOING_FILESIZE_FRIEND_MAX_TOTAL = 10 * 1024 * MiByte_BYTES; // 20Gbyte max outoing filesize

    static boolean orbot_is_really_running = false;

    static final String LOGFRIEND_ON_STARTUP_DONE_DB_KEY = "ADD_LOGFRIEND_ON_STARTUP_done";
    static final String LOGFRIEND_TOXID_DB_KEY = "LOGFRIEND_TOXID";
    static final String LOG_FRIEND_INIT_STATUSMSG = "contains application log messages";
    static final String LOG_FRIEND_INIT_NAME = "internal logger";
    static String LOG_FRIEND_TOXID = null;

    final static int HIGHER_GLOBAL_VIDEO_BITRATE = 2500;
    final static int NORMAL_GLOBAL_VIDEO_BITRATE = 1200;
    final static int LOWER_GLOBAL_VIDEO_BITRATE = 250;

    final static int HIGHER_NGC_VIDEO_BITRATE = 400;
    final static int LOWER_NGC_VIDEO_BITRATE = 90;

    final static int NGC_AUDIO_BITRATE = 12000;

    final static int HIGHER_NGC_VIDEO_QUANTIZER = 38; // higher here means "higer video quality" which is a lower q value!
    final static int LOWER_NGC_VIDEO_QUANTIZER = 51;

    final static int HIGHER_GLOBAL_AUDIO_BITRATE = 64;
    final static int NORMAL_GLOBAL_AUDIO_BITRATE = 20;
    final static int LOWER_GLOBAL_AUDIO_BITRATE = 8;

    static int GLOBAL_VIDEO_BITRATE = NORMAL_GLOBAL_VIDEO_BITRATE; // this works nice: 2500;
    static int GLOBAL_AUDIO_BITRATE = LOWER_GLOBAL_AUDIO_BITRATE; // allowed values: (xx>=6) && (xx<=510)

    static final int MESSAGE_PAGING_LAST_PAGE_MARGIN = 40;
    static final String MESSAGE_PAGING_SHOW_OLDER_HASH = "00000000000000001";
    static final String MESSAGE_PAGING_SHOW_NEWER_HASH = "00000000000000002";
    static final String MESSAGE_PAGING_LOAD_ALL_HASH = "00000000000000003";

    static final int CONNECTION_STATUS_MANUAL_LOGOUT = 99;

    static final int MAX_FRIEND_AUDIO_RECORDING_MSG_SECONDS = 10 * 60; // 10 minutes
    static final int MAX_NGC_AUDIO_RECORDING_MSG_SECONDS = 10; // x seconds

    static int VIDEO_FRAME_RATE_OUTGOING = 0;
    static long last_video_frame_sent = -1;
    static int count_video_frame_sent = 0;
    static int VIDEO_FRAME_RATE_INCOMING = 0;
    static long last_video_frame_received = -1;
    static int count_video_frame_received = 0;

    final static int NGC_AUDIO_PCM_BUFFER_BYTES = 3840;
    final static int NGC_AUDIO_PCM_BUFFER_SAMPLES = 5760;

    final static int VIDEO_DECODER_BUFFER_DELAY = 0; // 50; // delay video and audio playback this many milliseconds
    final static int DECODER_VIDEO_ADD_DELAY_MS = 0; // -80; // additionally delay audio playback this many milliseconds

    final static int VIDEO_ENCODER_MAX_QUANTIZER_LOW = 63;
    final static int VIDEO_ENCODER_MAX_QUANTIZER_MED = 45;
    final static int VIDEO_ENCODER_MAX_QUANTIZER_HIGH = 10;

    final static int VIDEO_ENCODER_MAX_BITRATE_LOW = 250;
    final static int VIDEO_ENCODER_MAX_BITRATE_MED = 1200;
    final static int VIDEO_ENCODER_MAX_BITRATE_HIGH = 2500;

    final static int VIDEO_ENCODER_MIN_BITRATE_LOW = 0; // use 0 here since other factors will set a limit anyway
    final static int VIDEO_ENCODER_MIN_BITRATE_MED = 400;
    final static int VIDEO_ENCODER_MIN_BITRATE_HIGH = 1000;

    final static int GLOBAL_MIN_VIDEO_BITRATE = 100;
    final static int GLOBAL_MIN_AUDIO_BITRATE = 6; // allowed values: (xx>=6) && (xx<=510)

    final static int GLOBAL_INIT_PLAY_DELAY = 5;
    final static String GLOBAL_PLAY_DELAY_SETTING_NAME = "video_play_delay_ms4";

    static final int CAMPREVIEW_NUM_BUFFERS = 4;
    static final float CAM_REMOVE_BACKGROUND_CONFIDENCE_THRESHOLD = 0.90f;

    static final String ORBOT_PROXY_HOST = "127.0.0.1";
    static final long ORBOT_PROXY_PORT = 9050;

    static final String GENERIC_TOR_USERAGENT = "Mozilla/5.0 (Windows NT 6.1; rv:60.0) Gecko/20100101 Firefox/60.0";
    static final int PUSH_URL_TRIGGER_AGAIN_MAX_COUNT = 8;
    static final int PUSH_URL_TRIGGER_AGAIN_SECONDS = 21;
    static final int PUSH_URL_TRIGGER_GET_MESSAGE_FOR_delta_ms_prev = 100;
    static final int PUSH_URL_TRIGGER_GET_MESSAGE_FOR_delta_ms_after = 1000;

    static final int GENERIC_UNIFIED_WEBPUSH_TTL_SECONDS = 5 * 60 * 60; // 5 hours in seconds
    static final String GENERIC_UNIFIED_WEBPUSH_CONTENT_ENCODING = "aes128gcm";


    static final String TOX_NODELIST_HOST = "nodes.tox.chat";
    static final String TOX_NODELIST_URL = "https://" + TOX_NODELIST_HOST + "/json";

    static final String TOXURL_PATTERN = "(?:^|\\s|$)[Tt][Oo][Xx]:[a-fA-F0-9]*";

    static String PREF__DB_secrect_key__user_hash = "";

    static String PREF_KEY_CUSTOM_BOOTSTRAP_UDP_IP = "custom_bootstrap_udp_ip";
    static String PREF_KEY_CUSTOM_BOOTSTRAP_UDP_PORT = "custom_bootstrap_udp_port";
    static String PREF_KEY_CUSTOM_BOOTSTRAP_UDP_KEYHEX = "custom_bootstrap_udp_keyhex";
    static String PREF_KEY_CUSTOM_BOOTSTRAP_TCP_IP = "custom_bootstrap_tcp_ip";
    static String PREF_KEY_CUSTOM_BOOTSTRAP_TCP_PORT = "custom_bootstrap_tcp_port";
    static String PREF_KEY_CUSTOM_BOOTSTRAP_TCP_KEYHEX = "custom_bootstrap_tcp_keyhex";

    static final long UPDATE_MESSAGE_PROGRESS_AFTER_BYTES =
            300L * MAX_FILE_DATA_SIZE; // update FT and progress bars every XX bytes
    static final long UPDATE_MESSAGE_PROGRESS_AFTER_BYTES_SMALL_FILES = 8L * MAX_FILE_DATA_SIZE;
    static final long UPDATE_MESSAGE_PROGRESS_SMALL_FILE_IS_LESS_THAN_BYTES = 250000L; // less than this in bytes is a small file

    static final int FILE_PICK_METHOD = 2;
    static final String TRIFA_SYSTEM_MESSAGE_PEER_PUBKEY = "-1";
    static final int TRIFA_SYSTEM_MESSAGE_PEER_CHATCOLOR = Color.parseColor("#C35838"); // red-ish

    static final int FL_NOTIFICATION_ICON_ALPHA_SELECTED = 135;
    static final int FL_NOTIFICATION_ICON_ALPHA_NOT_SELECTED = 50;
    static final int FL_NOTIFICATION_ICON_SIZE_DP_SELECTED = 90;
    static final int FL_NOTIFICATION_ICON_SIZE_DP_NOT_SELECTED = 15;

    static final String TOX_SERVICE_NOTIFICATION_TEXT_COLOR = "#3498DB"; // blue-ish

    static final int VIDEO_CODEC_VP8 = 0;
    static final int VIDEO_CODEC_H264 = 1;
    static final int VIDEO_CODEC_H265 = 2;

    static final int MAX_LEN_TOXENCRYPTSAVE_PASSPHRASE = 256;
    static final int LEN_TRIFA_AUTOGEN_PASSWORD = 32;
    static final int LEN_TRIFA_MANUAL_PASSWORD_MIN_LEN = 7;

    static final int USE_MAX_NUMBER_OF_BOOTSTRAP_NODES = 20;
    static final int USE_MAX_NUMBER_OF_BOOTSTRAP_TCP_RELAYS = 20;

    static final int INTERVAL_ADD_ALL_FRIENDS_CLEAR_MS = 1000;
    static final int INTERVAL_UPDATE_NGC_GROUP_ALL_USERS_MS = 1000;

    // ---- lookup cache ----
    // static Map<String, info.guardianproject.iocipher.RandomAccessFile> cache_ft_fos = new HashMap<String, info.guardianproject.iocipher.RandomAccessFile>();
    static Map<String, BufferedOutputStreamCustom> cache_ft_fos = new HashMap<String, BufferedOutputStreamCustom>();
    // static Map<String, java.io.FileOutputStream> cache_ft_fos_normal = new HashMap<String, java.io.FileOutputStream>();
    static Map<String, PositionInputStream> cache_ft_fis_saf = new HashMap<String, PositionInputStream>();
    // ---- lookup cache ----

    static List<com.zoffcc.applications.sorm.BootstrapNodeEntryDB> bootstrap_node_list = new ArrayList<>();
    public static List<com.zoffcc.applications.sorm.BootstrapNodeEntryDB> tcprelay_node_list = new ArrayList<>();

    static final int[] MESSAGE_TEXT_SIZE = {9, 11, 15, 20,   25, 30, 45}; // values in "sp"
    static final int[] MESSAGE_EMOJI_SIZE = {13, 18, 25, 36,   40, 40, 40}; // values in "dp"
    static final int[] MESSAGE_AVATAR_HEIGHT_COMPACT_LAYOUT = {17, 17, 22, 30,   30, 30, 30}; // values in "dp"
    static final int MESSAGE_TEXT_SIZE_FT_SMALL = 12;
    static final int MESSAGE_TEXT_SIZE_FT_NORMAL = 13;
    static final int[] MESSAGE_EMOJI_ONLY_EMOJI_SIZE = {13 * 2, 18 * 2, 25 * 2, 36 * 2,   40 * 2, 40 * 2, 40 * 2}; // values in "dp"

    static long LAST_ONLINE_TIMSTAMP_ONLINE_NOW = Long.MAX_VALUE - 1;
    static long LAST_ONLINE_TIMSTAMP_ONLINE_OFFLINE = -1;

    static long global_last_activity_outgoung_ft_ts = -1;
    static long global_last_activity_incoming_ft_ts = -1;
    static long global_last_bootstrap_ts = -1;

    static long ONE_HOUR_IN_MS = 3600 * 1000;
    static int MESSAGES_TIMEDELTA_NO_TIMESTAMP_MS = 30 * 1000;

    // While MainActivity.HALT_TOX_THREAD is true, the tox main loop does
    // nothing except wait this many milliseconds between checks. The full
    // export also waits this long after setting the flag, to give the tox
    // thread time to reach the halted state before files are copied.
    public static final int HALT_TOX_THREAD_SLEEP_MS = 100;

    // ---- full export (Maintenance screen) ----
    // notification ids: unique values, different from all other notifications
    public static final int FULL_EXPORT_NOTIFICATION_ID = 293821040;
    public static final int FULL_EXPORT_RESULT_NOTIFICATION_ID = 293821041;
    public static final String FULL_EXPORT_NOTIFICATION_CHANNEL_ID = "trifa_full_export";
    // update the ongoing export notification at most once per this interval
    public static final int FULL_EXPORT_NOTIFICATION_UPDATE_INTERVAL_MS = 1000;
    // name of the settings file inside the export zip
    public static final String FULL_EXPORT_SETTINGS_FILENAME = "settings.json";

    // Additional SharedPreferences XML files exported by the full export.
    // They are only exported when they exist, and the old copies are deleted
    // on import before the imported settings are applied.
    public static final String FULL_EXPORT_SHARED_PREFS_DIR_NAME = "shared_prefs";
    public static final String FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME = "emoji-recent-manager.xml";
    public static final String FULL_EXPORT_PREF_LINGVER_FILENAME = "lingver_preference.xml";

    // Outgoing file-transfer wrapper directory. It can contain many GiB, so
    // it is streamed file-by-file and never loaded into memory.
    public static final String FULL_EXPORT_OUTGOING_DIR_NAME = "outgoing";
    public static final String FULL_EXPORT_OUTGOING_ENTRY_PREFIX = "outgoing/";
    public static final int FULL_EXPORT_SETTINGS_FORMAT_VERSION = 1;
    // the zip file name is this prefix + timestamp + ".zip"
    public static final String FULL_EXPORT_ZIP_NAME_PREFIX = "trifa_full_export_";
    public static final String FULL_EXPORT_ZIP_MIME_TYPE = "application/zip";
    // buffer size for copying the zip into the user-selected folder
    // 64 KiB copy buffer: large enough for multi-GiB full exports/imports
    // without putting pressure on memory.
    public static final int FULL_EXPORT_COPY_BUFFER_BYTES = 65536;
    // padding around the password input in the export password dialog
    public static final int FULL_EXPORT_PASSWORD_DIALOG_PADDING_DP = 20;

    // ---- full import (Maintenance screen) ----
    // wait loop while the tox thread stops (blueprint: savedata import)
    public static final int FULL_IMPORT_WAIT_FOR_TOX_STOP_SLEEP_MS = 50;
    public static final int FULL_IMPORT_STOP_TIMEOUT_MS = 60000;
    // sanity check limits for imported settings
    public static final int FULL_IMPORT_MAX_STRING_LENGTH = 4096;
    public static final int FULL_IMPORT_MAX_MUTED_PEERS_LENGTH = 65536;
    public static final int FULL_IMPORT_MAX_DB_KEY_LENGTH = 256;
    public static final int FULL_IMPORT_MAX_SEARCH_FILTER_LENGTH = 256;
    public static final int FULL_IMPORT_FONT_SIZE_MAX = 6;
    public static final int FULL_IMPORT_DARK_MODE_MAX = 2;
    public static final int FULL_IMPORT_BATTERY_TIMEOUT_MAX = 1440;
    public static final int FULL_IMPORT_MIC_GAIN_MAX = 100;
    public static final int FULL_IMPORT_NUMERIC_MAX = 1000000;
    // notification shown after a full import finishes (success or failure)
    public static final String FULL_IMPORT_NOTIFICATION_CHANNEL_ID = "trifa_full_import";
    public static final int FULL_IMPORT_RESULT_NOTIFICATION_ID = 293821042;
    // ongoing notification shown while a full import is running
    public static final int FULL_IMPORT_ONGOING_NOTIFICATION_ID = 293821043;
    // update the ongoing import notification at most once per this interval
    public static final int FULL_IMPORT_NOTIFICATION_UPDATE_INTERVAL_MS = 1000;
    // after a full import the process is exited and restarted via AlarmManager,
    // because the database connection is closed and the old UI must not live on
    public static final int FULL_IMPORT_RESTART_DELAY_MS = 500;
    public static final int FULL_IMPORT_RESTART_REQUEST_CODE = 4574;

    static int CONFERENCE_CHAT_BG_CORNER_RADIUS_IN_PX = 10;
    static int CONFERENCE_CHAT_DRAWER_ICON_CORNER_RADIUS_IN_PX = 20;

    static int MESSAGE_SYNC_DOUBLE_INTERVAL_SECS = 20;
    static int MESSAGE_GROUP_SYNC_DOUBLE_INTERVAL_SECS = 300;
    static int MESSAGE_GROUP_HISTORY_SYNC_DOUBLE_INTERVAL_SECS = 60 * 60 * 24 * 1; // 1 day
    static long MESSAGE_V2_MSG_SENT_OK = (Long.MAX_VALUE - 1);

    public static enum TRIFA_FT_DIRECTION
    {
        TRIFA_FT_DIRECTION_INCOMING(0), TRIFA_FT_DIRECTION_OUTGOING(1);

        public int value;

        private TRIFA_FT_DIRECTION(int value)
        {
            this.value = value;
        }


    }

    public static enum TRIFA_MSG_TYPE
    {
        TRIFA_MSG_TYPE_TEXT(0), TRIFA_MSG_FILE(1);

        public int value;

        private TRIFA_MSG_TYPE(int value)
        {
            this.value = value;
        }
    }

    public static enum TRIFA_SYNC_TYPE
    {
        TRIFA_SYNC_TYPE_NONE(0), TRIFA_SYNC_TYPE_TOXPROXY(1), TRIFA_SYNC_TYPE_NGC_PEERS(2);

        public int value;

        private TRIFA_SYNC_TYPE(int value)
        {
            this.value = value;
        }
    }

    public static enum CONTROL_PROXY_MESSAGE_TYPE
    {
        CONTROL_PROXY_MESSAGE_TYPE_FRIEND_PUBKEY_FOR_PROXY(175), CONTROL_PROXY_MESSAGE_TYPE_PROXY_PUBKEY_FOR_FRIEND(
            176), CONTROL_PROXY_MESSAGE_TYPE_ALL_MESSAGES_SENT(177), CONTROL_PROXY_MESSAGE_TYPE_PROXY_KILLSWITCH(
            178), CONTROL_PROXY_MESSAGE_TYPE_NOTIFICATION_TOKEN(179), CONTROL_PROXY_MESSAGE_TYPE_PUSH_URL_FOR_FRIEND(
            181), CONTROL_PROXY_MESSAGE_TYPE_GROUP_ID_FOR_PROXY(182);

        public int value;

        private CONTROL_PROXY_MESSAGE_TYPE(int value)
        {
            this.value = value;
        }
    }

    public static enum NOTIFICATION_EDIT_ACTION
    {
        NOTIFICATION_EDIT_ACTION_CLEAR(0), NOTIFICATION_EDIT_ACTION_ADD(1), NOTIFICATION_EDIT_ACTION_REMOVE(
            2), NOTIFICATION_EDIT_ACTION_EMPTY_THE_LIST(3);

        public int value;

        private NOTIFICATION_EDIT_ACTION(int value)
        {
            this.value = value;
        }
    }

    public enum TOX_GROUP_CONNECTION_STATUS
    {
        TOX_GROUP_CONNECTION_STATUS_ERROR(-1),
        TOX_GROUP_CONNECTION_STATUS_CONNECTING(0),
        TOX_GROUP_CONNECTION_STATUS_CONNECTED(1);

        public final int value;

        TOX_GROUP_CONNECTION_STATUS(int value)
        {
            this.value = value;
        }

        public static String value_str(int value)
        {
            if (value == TOX_GROUP_CONNECTION_STATUS.TOX_GROUP_CONNECTION_STATUS_ERROR.value)
            {
                return "STATUS_ERROR";
            }
            else if (value == TOX_GROUP_CONNECTION_STATUS.TOX_GROUP_CONNECTION_STATUS_CONNECTING.value)
            {
                return "STATUS_CONNECTING ...";
            }
            else if (value == TOX_GROUP_CONNECTION_STATUS.TOX_GROUP_CONNECTION_STATUS_CONNECTED.value)
            {
                return "STATUS_CONNECTED";
            }

            return "STATUS_UNKNOWN";
        }
    }

    public static enum APP_STATE
    {
        /** Fallback / uninitialized state. - Lowest Priority */
        STATE_UNKNOWN(0),

        /** Gap filled when battery sleep freezes the loop. */
        STATE_ASLEEP(1),

        /** Offline, sleeping/waiting for 2-min retry. */
        STATE_OFFLINE_IDLE(2),

        /** Android OS says no network. */
        STATE_NO_INTERNET(3),

        /** Idle, but inside 3-min window before sleep. */
        STATE_AWAKE_COOLDOWN(4),

        /** Connected via TCP Relay. */
        STATE_ONLINE_TCP(5),

        /** Connected directly via UDP */
        STATE_ONLINE_UDP(6),

        /** User looking at chat/group view. */
        STATE_UI_FOREGROUND(7),

        /** Processing large queue of unsent messages. */
        STATE_RESENDING_MSGS(8),

        STATE_FRIEND_MSG_INCOMING(9),

        STATE_GROUP_MSG_INCOMING(10),


        /** Active NGC/Conference A/V call */
        STATE_CALL_GROUP(11),

        /** Active 1:1 A/V call. */
        STATE_CALL_1ON1(12),

        /** Active incoming file transfer. */
        STATE_FT_IN(13),

        /** Active outgoing file transfer. */
        STATE_FT_OUT(14),

        /** bootstraping. */
        STATE_BOOTSTRAPPING(15),

        /** High bytes/sec, but no active FT/Call. */
        STATE_HIGH_NETWORK_ACTIVITY(16),

        /** CPU/Radio storm (< 20ms loop). - Highest Priority */
        STATE_ITERATE_FAST(17);

        /**
         * Holder-class workaround: an enum constructor may not reference
         * static fields of its OWN enum class (JLS 8.9.2), because the enum
         * constants are initialized before all other static fields.
         * A nested class is initialized independently on first access,
         * so reading from it inside the constructor is legal and safe.
         */
        private static final class PRIORITY_PALETTE
        {
            // index = priority value; 16 = Red (hottest), 0 = Grey (coldest)
            static final int[] COLORS = {
                    0xFF9E9E9E, // 0:  Grey
                    0xFFEA80FC, // 1:  Light Magenta (Asleep slot)
                    0xFF546E7A, // 2:  Blue Grey
                    0xFF3F51B5, // 3:  Indigo
                    0xFF2196F3, // 4:  Blue
                    0xFF03A9F4, // 5:  Light Blue
                    0xFF00BCD4, // 6:  Cyan
                    0xFF009688, // 7:  Teal
                    0xFF4CAF50, // 8:  Green
                    0xFF4CAF50, // 9:  Green STATE_FRIEND_MSG_INCOMING
                    0xFFCDDC39, // 10: Green STATE_GROUP_MSG_INCOMING
                    0xFF8BC34A, // 11: Light Green
                    0xFFCDDC39, // 12: Lime
                    0xFFFFEB3B, // 13: Yellow
                    0xFFFFC107, // 14: Amber
                    0xFFFF9800, // 15: Orange
                    0xFFFF5722, // 15: Deep Orange
                    0xFFFF0055  // 16: Red
            };
        }

        public final int value;
        public final int color;

        private APP_STATE(int value)
        {
            this.value = value;
            // Color is strictly derived from the priority value,
            // read via the nested holder class (safe inside constructor).
            this.color = PRIORITY_PALETTE.COLORS[value];
        }

        public static APP_STATE fromValue(int value)
        {
            for (APP_STATE state : values())
            {
                if (state.value == value) return state;
            }
            return STATE_UNKNOWN;
        }

        public static int getColorForState(int stateValue)
        {
            if (stateValue >= 0 && stateValue < PRIORITY_PALETTE.COLORS.length)
            {
                return PRIORITY_PALETTE.COLORS[stateValue];
            }
            return PRIORITY_PALETTE.COLORS[0]; // fallback Grey
        }

        public static String value_str(int value)
        {
            return fromValue(value).name();
        }
    }
}
