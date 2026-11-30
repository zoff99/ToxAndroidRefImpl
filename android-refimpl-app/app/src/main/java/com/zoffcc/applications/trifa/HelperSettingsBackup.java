/**
 * [TRIfA], Java part of Tox Reference Implementation for Android
 * Copyright (C) 2026 Zoff <zoff@zoff.cc>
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

import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.Map;

/**
 * Single source of truth for the settings that the full export/import
 * handles.
 *
 * SETTING_DEFAULTS lists every known setting together with its default
 * value. The defaults mirror the values that MainActivity uses when it
 * loads the settings (settings.getBoolean / getInt / getString with a
 * default), plus the defaults from the preference XML for the few
 * settings that are only defined there.
 *
 * The full export writes ALL of these settings, even the ones the user
 * never changed (it uses the default value for those). The full import
 * uses the same list as a whitelist: only known keys are imported, and
 * the type must match.
 *
 * If a new setting is added to the app, add it here too.
 */
public class HelperSettingsBackup
{
    // key -> default value. The value type (Boolean / Integer / String)
    // is also the type that the import expects for that key.
    static final Map<String, Object> SETTING_DEFAULTS;

    static
    {
        Map<String, Object> m = new LinkedHashMap<>();

        // ---- boolean settings ----
        m.put("U_keep_nospam", false);
        m.put("X_battery_saving_mode", false);
        m.put("X_misc_button_enabled", false);
        m.put("X_persistent_peerlist", false);
        m.put("X_tox_set_do_not_sync_av", false);
        m.put("X_use_native_audio_play", true);
        m.put("X_zoom_incoming_video", false);
        m.put("allow_file_sharing_to_trifa_via_intent", true);
        m.put("allow_open_encrypted_file_via_intent", false);
        m.put("allow_push_server_ntfy", false);
        m.put("allow_push_server_sunup", false);
        m.put("allow_screen_off_in_audio_call", true);
        m.put("auto_accept_all_upto", false);
        m.put("auto_accept_image", true);
        m.put("auto_accept_video", false);
        m.put("conference_show_system_messages", false);
        m.put("force_udp_only", false);
        m.put("fps_half", false);
        m.put("gainprocessing_active", true);
        m.put("h264_encoder_use_intra_refresh", true);
        m.put("local_discovery_enabled", false);
        m.put("mic_gain_factor_toggle", false);
        m.put("notification_show_content", false);
        m.put("notifications_new_message", true);
        m.put("notifications_new_message_sound", true);
        m.put("notifications_new_message_vibrate", false);
        m.put("orbot_enabled", false);
        m.put("rnnoise_active", false);
        m.put("set_fps", false);
        m.put("software_echo_cancel", false);
        m.put("speakerphone_tweak", false);
        m.put("start_on_boot", false);
        m.put("udp_enabled", false);
        m.put("use_H264_hw_encoding", true);
        m.put("use_incognito_keyboard", true);
        m.put("use_push_service", true);
        m.put("video_uv_reversed", true);
        m.put("window_security", true);

        // ---- int settings ----
        m.put("mic_gain_factor", 1);

        // ---- string settings ----
        m.put("DB_secrect_key", "");
        m.put("MAIN_SEARCH_FILTER", "");
        m.put("X_audio_play_buffer_custom", "0");
        m.put("X_audio_recording_frame_size", "40");
        m.put("X_battery_saving_timeout", "15");
        m.put("X_eac_delay_ms_2", "80");
        m.put("camera_get_preview_format", "YV12");
        m.put("custom_bootstrap_nodes", "");
        m.put("dark_mode_pref", "0");
        m.put("global_font_size", "2");
        m.put("higher_audio_quality", "1");
        m.put("message_paging_num_msgs_per_page", "2000");
        m.put("min_audio_samplingrate_out", "8000");
        m.put("notifications_new_message_ringtone", "content://settings/system/notification_sound");
        m.put("toxirc_muted_peers_01", "");
        m.put("toxirc_muted_peers_02", "");
        m.put("toxirc_muted_peers_03", "");
        m.put("video_call_quality", "0");
        m.put("video_cam_resolution", "0");

        SETTING_DEFAULTS = Collections.unmodifiableMap(m);
    }

    // these string settings hold a number and are parsed with
    // Integer.parseInt() by the app, so they must contain a valid number
    static final String[] NUMERIC_STRING_KEYS =
    {
        "X_audio_play_buffer_custom",
        "X_audio_recording_frame_size",
        "X_battery_saving_timeout",
        "X_eac_delay_ms_2",
        "dark_mode_pref",
        "global_font_size",
        "higher_audio_quality",
        "message_paging_num_msgs_per_page",
        "min_audio_samplingrate_out",
        "video_call_quality",
        "video_cam_resolution"
    };

    /**
     * Returns the type ("boolean", "int" or "string") that the given
     * setting key must have, or null when the key is not known.
     */
    static String expected_type(String key)
    {
        Object default_value = SETTING_DEFAULTS.get(key);
        if (default_value instanceof Boolean)
        {
            return "boolean";
        }
        if (default_value instanceof Integer)
        {
            return "int";
        }
        if (default_value instanceof String)
        {
            return "string";
        }
        return null;
    }

    /**
     * Checks if a key is in the numeric-string list.
     */
    static boolean is_numeric_string_key(String key)
    {
        for (String numeric_key : NUMERIC_STRING_KEYS)
        {
            if (numeric_key.equals(key))
            {
                return true;
            }
        }
        return false;
    }
}
