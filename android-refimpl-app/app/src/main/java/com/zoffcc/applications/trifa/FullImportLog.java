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

import android.app.Activity;
import android.net.Uri;
import android.util.Log;

import static com.zoffcc.applications.trifa.MainActivity.DB_SHM_EXT;
import static com.zoffcc.applications.trifa.MainActivity.DB_WAL_EXT;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_DB_NAME;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_VFS_NAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_PREF_LINGVER_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SETTINGS_FILENAME;

/**
 * Small logging helper for the full import flow.
 *
 * All messages use one log tag and one prefix, so the whole flow can be
 * captured with:
 *
 *   adb logcat -s TRIFA.FullImport:* AndroidRuntime:E System.err:W
 *
 * The helper methods below deliberately avoid logging raw SAF Uris, unknown
 * zip entry names, unknown setting keys, passwords or setting values.
 */
class FullImportLog
{
    static final String TAG = "TRIFA.FullImport";

    private static final String PREFIX = "FULL_IMPORT: ";

    static void info(String message)
    {
        Log.i(TAG, decorate(message));
    }

    static void warn(String message)
    {
        Log.w(TAG, decorate(message));
    }

    static void warn(String message, Throwable error)
    {
        Log.w(TAG, decorate(message), error);
    }

    static void error(String message)
    {
        Log.e(TAG, decorate(message));
    }

    static void error(String message, Throwable error)
    {
        Log.e(TAG, decorate(message), error);
    }

    private static String decorate(String message)
    {
        String safe_message = message;
        if (safe_message == null)
        {
            safe_message = "null";
        }

        try
        {
            return PREFIX + safe_message + " thread=" + Thread.currentThread().getName() +
                   "/" + Thread.currentThread().getId();
        }
        catch (Exception e)
        {
            return PREFIX + safe_message;
        }
    }

    /**
     * Identifies an activity instance without logging its intent or extras.
     */
    static String describe_activity(Activity activity)
    {
        if (activity == null)
        {
            return "null";
        }

        try
        {
            return activity.getClass().getSimpleName() + "@" +
                   Integer.toHexString(System.identityHashCode(activity)) +
                   " finishing=" + activity.isFinishing() +
                   " destroyed=" + activity.isDestroyed();
        }
        catch (Exception e)
        {
            return "activity@" + Integer.toHexString(System.identityHashCode(activity));
        }
    }

    /**
     * Describes a SAF Uri without logging the document path or document id.
     * The hash is only used to correlate the same Uri between log lines.
     */
    static String describe_uri(Uri uri)
    {
        if (uri == null)
        {
            return "null";
        }

        try
        {
            return "scheme=" + uri.getScheme() +
                   " authority=" + uri.getAuthority() +
                   " path_segments=" + uri.getPathSegments().size() +
                   " uri_hash=" + Integer.toHexString(uri.toString().hashCode());
        }
        catch (Exception e)
        {
            return "uri_description_unavailable";
        }
    }

    static String object_id(Object value)
    {
        if (value == null)
        {
            return "null";
        }

        try
        {
            return value.getClass().getSimpleName() + "@" +
                   Integer.toHexString(System.identityHashCode(value));
        }
        catch (Exception e)
        {
            return "object";
        }
    }

    /**
     * Only the entry names written by the full export are logged verbatim.
     * Anything else is reduced to a hash so a crafted zip cannot inject
     * arbitrary text into the log.
     */
    static String entry_name(String name)
    {
        if (name == null)
        {
            return "null";
        }

        try
        {
            if ((MAIN_DB_NAME.equals(name)) ||
                (MAIN_DB_NAME + DB_SHM_EXT).equals(name) ||
                (MAIN_DB_NAME + DB_WAL_EXT).equals(name) ||
                (MAIN_VFS_NAME.equals(name)) ||
                (MAIN_VFS_NAME + DB_SHM_EXT).equals(name) ||
                (MAIN_VFS_NAME + DB_WAL_EXT).equals(name) ||
                ("savedata.tox".equals(name)) ||
                ("savedata.tox.mid.save".equals(name)) ||
                (FULL_EXPORT_SETTINGS_FILENAME.equals(name)) ||
                (FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME.equals(name)) ||
                (FULL_EXPORT_PREF_LINGVER_FILENAME.equals(name)))
            {
                return name;
            }

            return "unknown_entry_" + Integer.toHexString(name.hashCode());
        }
        catch (Exception e)
        {
            return "unknown_entry";
        }
    }

    /**
     * Known setting keys are safe to log. Unknown keys are hashed.
     * Setting values are never logged by this helper.
     */
    static String setting_key(String key)
    {
        if (key == null)
        {
            return "null";
        }

        try
        {
            if (HelperSettingsBackup.SETTING_DEFAULTS.containsKey(key))
            {
                return key;
            }

            return "unknown_setting_" + Integer.toHexString(key.hashCode());
        }
        catch (Exception e)
        {
            return "unknown_setting";
        }
    }
}
