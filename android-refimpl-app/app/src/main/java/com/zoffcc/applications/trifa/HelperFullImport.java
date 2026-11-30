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
import android.content.Context;
import android.content.DialogInterface;
import android.content.SharedPreferences;
import android.net.Uri;

import androidx.appcompat.app.AlertDialog;
import androidx.preference.PreferenceManager;

import com.google.gson.JsonArray;
import com.google.gson.JsonElement;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;
import com.zoffcc.applications.sorm.OrmaDatabase;

import net.lingala.zip4j.io.inputstream.ZipInputStream;
import net.lingala.zip4j.model.LocalFileHeader;

import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.Set;

import static com.zoffcc.applications.trifa.HelperGeneric.display_toast;
import static com.zoffcc.applications.trifa.HelperGeneric.vfs__unmount;
import static com.zoffcc.applications.trifa.MainActivity.DB_SHM_EXT;
import static com.zoffcc.applications.trifa.MainActivity.DB_WAL_EXT;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_DB_NAME;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_VFS_NAME;
import static com.zoffcc.applications.trifa.MainActivity.app_files_directory;
import static com.zoffcc.applications.trifa.MainActivity.global_stop_tox;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_COPY_BUFFER_BYTES;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SETTINGS_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SETTINGS_FORMAT_VERSION;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_BATTERY_TIMEOUT_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_DARK_MODE_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_FONT_SIZE_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MAX_DB_KEY_LENGTH;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MAX_MUTED_PEERS_LENGTH;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MAX_SEARCH_FILTER_LENGTH;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MAX_STRING_LENGTH;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MIC_GAIN_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_NUMERIC_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_STOP_TIMEOUT_MS;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_WAIT_FOR_TOX_STOP_SLEEP_MS;
import static com.zoffcc.applications.trifa.TrifaToxService.is_tox_started;
import static com.zoffcc.applications.trifa.TrifaToxService.stop_tox_fg_done;

/**
 * "Full import" from the Maintenance screen.
 *
 * Restores ALL app data from a zip created by the full export:
 *   - the main database (main.db) and its -shm / -wal side files
 *   - the encrypted file database (files.db) and its -shm / -wal side files
 *   - the tox save files (savedata.tox and savedata.tox.mid.save),
 *     simply by overwriting the current files
 *   - every known setting from settings.json (unknown settings are
 *     ignored, every imported setting is sanity checked)
 *
 * The zip is read DIRECTLY from the user-selected file (SAF). It is never
 * copied to a temporary file and never extracted to a temporary directory,
 * because the zip can be many gigabytes in size. Each data file is streamed
 * straight from the zip into its final location, so it is written only once.
 *
 * The zip is read twice: first to validate it (without changing anything),
 * then to actually restore the data. Only after the validation succeeds is
 * tox stopped and the data replaced.
 *
 * The restore uses the same blueprint as the old "import savedata" button:
 * stop tox, wait for the tox thread to end, replace the data, then restart
 * the app with System.exit(0).
 */
public class HelperFullImport
{
    private static final String TAG = "TRIFA.HelperFullImport";

    /**
     * Entry point, called from MaintenanceActivity after the user picked
     * the zip file and the password dialog is done. Runs the import on a
     * background thread.
     *
     * @param activity the Maintenance activity
     * @param zip_uri  the SAF Uri of the selected zip file
     * @param password the zip password, or null when the zip has no password
     */
    public static void start_full_import(final Activity activity, final Uri zip_uri, final String password)
    {
        Thread import_thread = new Thread(new Runnable()
        {
            @Override
            public void run()
            {
                run_full_import(activity, zip_uri, password);
            }
        });
        import_thread.setName("full_import");
        import_thread.start();
    }

    /**
     * The actual import. Runs on a background thread.
     */
    private static void run_full_import(Activity activity, Uri zip_uri, String password)
    {
        ZipInputStream zip_check = null;
        ZipInputStream zip_restore = null;
        boolean tox_stopped = false;

        try
        {
            // ---------- 1. validation pass: read the zip, change nothing ----------
            Set<String> entry_names = new HashSet<>();
            String settings_json = null;

            zip_check = open_zip_stream(activity, zip_uri, password);
            LocalFileHeader header;
            while ((header = zip_check.getNextEntry()) != null)
            {
                if (header.isDirectory())
                {
                    continue;
                }
                String name = header.getFileName();
                entry_names.add(name);
                if (FULL_EXPORT_SETTINGS_FILENAME.equals(name))
                {
                    // the settings file is small -> read it fully into memory
                    settings_json = read_entry_to_string(zip_check);
                }
                else
                {
                    // skip the data of every other entry (just read past it)
                    discard_entry(zip_check);
                }
            }
            close_zip_stream(zip_check);
            zip_check = null;

            // all required entries must be present in the zip
            if ((!entry_names.contains(MAIN_DB_NAME)) || (!entry_names.contains(MAIN_VFS_NAME)) ||
                (!entry_names.contains("savedata.tox")) || (!entry_names.contains(FULL_EXPORT_SETTINGS_FILENAME)) ||
                (settings_json == null))
            {
                throw new Exception(activity.getString(R.string.full_import_error_invalid));
            }

            // sanity check every setting before anything is touched
            ArrayList<JsonObject> checked_settings = parse_and_check_settings(activity, settings_json);

            // ---------- 2. open the zip again for the restore pass ----------
            // opened BEFORE stopping tox, so a provider problem here does not
            // leave the app with a stopped tox thread
            zip_restore = open_zip_stream(activity, zip_uri, password);

            // ---------- 3. stop tox (blueprint: import_toxsave_file_unsecure) ----------
            global_stop_tox();
            wait_for_tox_stop();
            tox_stopped = true;

            // close the database connection and unmount the encrypted file
            // database, so the files can be safely overwritten
            OrmaDatabase.shutdown();
            vfs__unmount();

            // ---------- 4. restore the data files ----------
            String dbs_dir = activity.getDir("dbs", Context.MODE_PRIVATE).getAbsolutePath();
            String vfs_dir = activity.getDir("vfs", Context.MODE_PRIVATE).getAbsolutePath();

            // delete the OLD -shm/-wal side files and the old intermediate tox
            // save first: they belong to the OLD data and would corrupt the
            // imported data if left behind. New versions are written below
            // when they are present in the zip.
            delete_quietly(new File(dbs_dir + "/" + MAIN_DB_NAME + DB_SHM_EXT));
            delete_quietly(new File(dbs_dir + "/" + MAIN_DB_NAME + DB_WAL_EXT));
            delete_quietly(new File(vfs_dir + "/" + MAIN_VFS_NAME + DB_SHM_EXT));
            delete_quietly(new File(vfs_dir + "/" + MAIN_VFS_NAME + DB_WAL_EXT));
            delete_quietly(new File(app_files_directory + "/" + "savedata.tox.mid.save"));

            // stream every entry straight into its final location
            while ((header = zip_restore.getNextEntry()) != null)
            {
                if (header.isDirectory())
                {
                    continue;
                }
                String name = header.getFileName();
                String dest_dir = dest_dir_for_entry(name, dbs_dir, vfs_dir);
                if (dest_dir == null)
                {
                    // settings.json (already handled) or an unknown file -> skip
                    discard_entry(zip_restore);
                    continue;
                }
                File dest_file = new File(dest_dir + "/" + name);
                stream_entry_to_file(zip_restore, dest_file);
            }
            close_zip_stream(zip_restore);
            zip_restore = null;

            // ---------- 5. restore the settings ----------
            apply_settings(activity, checked_settings);

            // ---------- 6. restart ----------
            show_success_dialog_and_restart(activity);
        }
        catch (Exception e)
        {
            e.printStackTrace();
            close_zip_stream(zip_check);
            close_zip_stream(zip_restore);
            show_error_dialog(activity, e.getMessage(), tox_stopped);
        }
    }

    /**
     * Opens the selected zip as a streaming zip input stream, setting the
     * password when one was given. A wrong password throws on the first
     * read, which happens during the validation pass (before tox is stopped).
     */
    private static ZipInputStream open_zip_stream(Activity activity, Uri zip_uri, String password) throws Exception
    {
        InputStream in = activity.getContentResolver().openInputStream(zip_uri);
        if (in == null)
        {
            throw new Exception("could not open the selected zip file");
        }
        ZipInputStream zip_in = new ZipInputStream(in);
        if (password != null)
        {
            zip_in.setPassword(password.toCharArray());
        }
        return zip_in;
    }

    /**
     * Closes a zip stream without throwing (also closes the underlying
     * SAF input stream).
     */
    private static void close_zip_stream(ZipInputStream zip_in)
    {
        if (zip_in != null)
        {
            try
            {
                zip_in.close();
            }
            catch (Exception ignored)
            {
            }
        }
    }

    /**
     * Maps a zip entry name to the directory it must be restored into.
     * Returns null for entries that are not data files (settings.json or
     * unknown files), which are skipped.
     */
    private static String dest_dir_for_entry(String name, String dbs_dir, String vfs_dir)
    {
        if ((MAIN_DB_NAME.equals(name)) || (MAIN_DB_NAME + DB_SHM_EXT).equals(name) ||
            (MAIN_DB_NAME + DB_WAL_EXT).equals(name))
        {
            return dbs_dir;
        }
        if ((MAIN_VFS_NAME.equals(name)) || (MAIN_VFS_NAME + DB_SHM_EXT).equals(name) ||
            (MAIN_VFS_NAME + DB_WAL_EXT).equals(name))
        {
            return vfs_dir;
        }
        if (("savedata.tox".equals(name)) || ("savedata.tox.mid.save".equals(name)))
        {
            return app_files_directory;
        }
        return null;
    }

    /**
     * Streams the current zip entry directly into its destination file.
     * The zip stream is NOT closed here, only the file output stream.
     */
    private static void stream_entry_to_file(ZipInputStream zip_in, File dest_file) throws Exception
    {
        OutputStream out = null;
        try
        {
            out = new FileOutputStream(dest_file);
            byte[] buffer = new byte[FULL_EXPORT_COPY_BUFFER_BYTES];
            int bytes_read;
            while ((bytes_read = zip_in.read(buffer)) != -1)
            {
                out.write(buffer, 0, bytes_read);
            }
            out.flush();
        }
        finally
        {
            if (out != null)
            {
                try
                {
                    out.close();
                }
                catch (Exception ignored)
                {
                }
            }
        }
    }

    /**
     * Reads the current (small) zip entry fully into a string.
     */
    private static String read_entry_to_string(ZipInputStream zip_in) throws Exception
    {
        ByteArrayOutputStream buffer = new ByteArrayOutputStream();
        byte[] chunk = new byte[FULL_EXPORT_COPY_BUFFER_BYTES];
        int bytes_read;
        while ((bytes_read = zip_in.read(chunk)) != -1)
        {
            buffer.write(chunk, 0, bytes_read);
        }
        return new String(buffer.toByteArray(), StandardCharsets.UTF_8);
    }

    /**
     * Reads and discards the data of the current zip entry, so the stream
     * advances to the next entry.
     */
    private static void discard_entry(ZipInputStream zip_in) throws Exception
    {
        byte[] chunk = new byte[FULL_EXPORT_COPY_BUFFER_BYTES];
        while (zip_in.read(chunk) != -1)
        {
            // just read past this entry
        }
    }

    /**
     * Waits until the tox thread has really ended (same blueprint as the
     * old savedata import). A timeout protects against waiting forever.
     */
    private static void wait_for_tox_stop() throws Exception
    {
        long start_ms = System.currentTimeMillis();
        while (true)
        {
            if ((stop_tox_fg_done) && (!is_tox_started))
            {
                return;
            }
            if ((System.currentTimeMillis() - start_ms) > FULL_IMPORT_STOP_TIMEOUT_MS)
            {
                throw new Exception("timeout while waiting for the tox thread to stop");
            }
            try
            {
                Thread.sleep(FULL_IMPORT_WAIT_FOR_TOX_STOP_SLEEP_MS);
            }
            catch (Exception e)
            {
                e.printStackTrace();
            }
        }
    }

    /**
     * Parses the settings json, sanity checks every entry and returns only
     * the entries that are safe to import. Unknown keys are ignored. A
     * broken json structure throws, so nothing is imported from a damaged
     * file.
     */
    private static ArrayList<JsonObject> parse_and_check_settings(Activity activity, String json_text) throws Exception
    {
        JsonElement root_element = JsonParser.parseString(json_text);
        if (!root_element.isJsonObject())
        {
            throw new Exception(activity.getString(R.string.full_import_error_invalid));
        }
        JsonObject root = root_element.getAsJsonObject();

        if ((!root.has("trifa_full_export_version")) ||
            (root.get("trifa_full_export_version").getAsInt() != FULL_EXPORT_SETTINGS_FORMAT_VERSION))
        {
            throw new Exception(activity.getString(R.string.full_import_error_invalid));
        }
        if ((!root.has("settings")) || (!root.get("settings").isJsonArray()))
        {
            throw new Exception(activity.getString(R.string.full_import_error_invalid));
        }

        ArrayList<JsonObject> checked = new ArrayList<>();
        JsonArray entries = root.getAsJsonArray("settings");
        for (JsonElement element : entries)
        {
            if (!element.isJsonObject())
            {
                continue;
            }
            JsonObject entry = element.getAsJsonObject();
            if ((!entry.has("key")) || (!entry.has("type")) || (!entry.has("value")))
            {
                continue;
            }

            String key = entry.get("key").getAsString();
            String type = entry.get("type").getAsString();
            JsonElement value = entry.get("value");

            if (is_setting_sane(key, type, value))
            {
                checked.add(entry);
            }
            // unknown or insane entries are simply skipped,
            // the import continues with the next setting
        }

        return checked;
    }

    /**
     * Sanity check for one setting:
     * - the key must be known AND the type must match the whitelist
     * - booleans must be real booleans
     * - numbers must be in a sane range
     * - strings must not be too long, numeric strings must parse as a
     *   number in a sane range, and a few special keys have fixed values
     */
    private static boolean is_setting_sane(String key, String type, JsonElement value)
    {
        try
        {
            // the key must be known and the type must match the default
            String expected_type = HelperSettingsBackup.expected_type(key);
            if ((expected_type == null) || (!expected_type.equals(type)))
            {
                return false;
            }

            if ("boolean".equals(type))
            {
                return (value.isJsonPrimitive()) && (value.getAsJsonPrimitive().isBoolean());
            }

            if ("int".equals(type))
            {
                if ((!value.isJsonPrimitive()) || (!value.getAsJsonPrimitive().isNumber()))
                {
                    return false;
                }
                int int_value = value.getAsInt();
                if ("mic_gain_factor".equals(key))
                {
                    return (int_value >= 0) && (int_value <= FULL_IMPORT_MIC_GAIN_MAX);
                }
                return (int_value >= 0) && (int_value <= FULL_IMPORT_NUMERIC_MAX);
            }

            if ("string".equals(type))
            {
                if ((!value.isJsonPrimitive()) || (!value.getAsJsonPrimitive().isString()))
                {
                    return false;
                }
                String string_value = value.getAsString();

                // length limits per key
                int max_length = FULL_IMPORT_MAX_STRING_LENGTH;
                if ("DB_secrect_key".equals(key))
                {
                    max_length = FULL_IMPORT_MAX_DB_KEY_LENGTH;
                    if (string_value.isEmpty())
                    {
                        return false;
                    }
                }
                else if (("toxirc_muted_peers_01".equals(key)) || ("toxirc_muted_peers_02".equals(key)) ||
                         ("toxirc_muted_peers_03".equals(key)) || ("custom_bootstrap_nodes".equals(key)))
                {
                    max_length = FULL_IMPORT_MAX_MUTED_PEERS_LENGTH;
                }
                else if ("MAIN_SEARCH_FILTER".equals(key))
                {
                    max_length = FULL_IMPORT_MAX_SEARCH_FILTER_LENGTH;
                }
                if (string_value.length() > max_length)
                {
                    return false;
                }

                // the camera preview format has only two possible values
                if ("camera_get_preview_format".equals(key))
                {
                    return ("YV12".equals(string_value)) || ("NV21".equals(string_value));
                }

                // numeric strings must parse as a number in a sane range
                if (HelperSettingsBackup.is_numeric_string_key(key))
                {
                    int number;
                    try
                    {
                        number = Integer.parseInt(string_value);
                    }
                    catch (Exception e)
                    {
                        return false;
                    }
                    if ("global_font_size".equals(key))
                    {
                        return (number >= 0) && (number <= FULL_IMPORT_FONT_SIZE_MAX);
                    }
                    if ("dark_mode_pref".equals(key))
                    {
                        return (number >= 0) && (number <= FULL_IMPORT_DARK_MODE_MAX);
                    }
                    if ("X_battery_saving_timeout".equals(key))
                    {
                        return (number >= 1) && (number <= FULL_IMPORT_BATTERY_TIMEOUT_MAX);
                    }
                    if ("message_paging_num_msgs_per_page".equals(key))
                    {
                        return (number >= 1) && (number <= FULL_IMPORT_NUMERIC_MAX);
                    }
                    return (number >= 0) && (number <= FULL_IMPORT_NUMERIC_MAX);
                }

                return true;
            }

            // any other type is not used by the current settings -> ignore it
            return false;
        }
        catch (Exception e)
        {
            e.printStackTrace();
            return false;
        }
    }

    /**
     * Writes all checked settings into the default SharedPreferences.
     * commit() is used (not apply()) because the app restarts right after.
     */
    private static void apply_settings(Context c, ArrayList<JsonObject> checked_settings)
    {
        SharedPreferences.Editor editor = PreferenceManager.getDefaultSharedPreferences(c).edit();
        for (JsonObject entry : checked_settings)
        {
            String key = entry.get("key").getAsString();
            String type = entry.get("type").getAsString();
            JsonElement value = entry.get("value");

            if ("boolean".equals(type))
            {
                editor.putBoolean(key, value.getAsBoolean());
            }
            else if ("int".equals(type))
            {
                editor.putInt(key, value.getAsInt());
            }
            else if ("string".equals(type))
            {
                editor.putString(key, value.getAsString());
            }
        }
        editor.commit();
    }

    /**
     * Success dialog (on the UI thread). When the user presses OK the app
     * exits, so it restarts with the imported data (same blueprint as the
     * old savedata import).
     */
    private static void show_success_dialog_and_restart(final Activity activity)
    {
        activity.runOnUiThread(new Runnable()
        {
            @Override
            public void run()
            {
                try
                {
                    AlertDialog.Builder builder = new AlertDialog.Builder(activity);
                    builder.setTitle(R.string.full_import_success_title);
                    builder.setMessage(R.string.full_import_success_message);
                    builder.setCancelable(false);
                    builder.setPositiveButton(android.R.string.ok, new DialogInterface.OnClickListener()
                    {
                        public void onClick(DialogInterface dialog, int id)
                        {
                            try
                            {
                                System.exit(0);
                            }
                            catch (Exception ignored)
                            {
                            }
                        }
                    });
                    AlertDialog dialog = builder.create();
                    dialog.show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                    // can not show the dialog -> restart anyway, the data
                    // was already imported successfully
                    try
                    {
                        System.exit(0);
                    }
                    catch (Exception ignored)
                    {
                    }
                }
            }
        });
    }

    /**
     * Error dialog (on the UI thread). When tox was already stopped the
     * user must restart the app manually, because the running instance
     * has no active tox thread anymore.
     */
    private static void show_error_dialog(final Activity activity, final String message, final boolean tox_stopped)
    {
        final String error_text;
        if (message == null)
        {
            error_text = "unknown error";
        }
        else
        {
            error_text = message;
        }

        activity.runOnUiThread(new Runnable()
        {
            @Override
            public void run()
            {
                try
                {
                    String full_message = activity.getString(R.string.full_import_error_generic, error_text);
                    if (tox_stopped)
                    {
                        full_message = full_message + activity.getString(R.string.full_import_error_restart_hint);
                    }
                    AlertDialog.Builder builder = new AlertDialog.Builder(activity);
                    builder.setTitle(R.string.full_import_error_title);
                    builder.setMessage(full_message);
                    builder.setPositiveButton(android.R.string.ok, null);
                    AlertDialog dialog = builder.create();
                    dialog.show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                    display_toast(error_text, false, 800);
                }
            }
        });
    }

    /**
     * Deletes a file without throwing.
     */
    private static void delete_quietly(File f)
    {
        try
        {
            if (f != null && f.exists())
            {
                f.delete();
            }
        }
        catch (Exception ignored)
        {
        }
    }
}
