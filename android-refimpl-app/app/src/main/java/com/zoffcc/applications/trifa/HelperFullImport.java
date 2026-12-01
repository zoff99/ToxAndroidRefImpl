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
import android.app.AlarmManager;
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Build;
import android.os.Process;
import android.text.format.Formatter;

import androidx.appcompat.app.AlertDialog;
import androidx.core.app.NotificationCompat;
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
import java.util.concurrent.atomic.AtomicLong;

import static com.zoffcc.applications.trifa.HelperGeneric.display_toast;
import static com.zoffcc.applications.trifa.HelperGeneric.vfs__unmount;
import static com.zoffcc.applications.trifa.MainActivity.DB_SHM_EXT;
import static com.zoffcc.applications.trifa.MainActivity.DB_WAL_EXT;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_DB_NAME;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_VFS_NAME;
import static com.zoffcc.applications.trifa.MainActivity.app_files_directory;
import static com.zoffcc.applications.trifa.MainActivity.global_stop_tox;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_COPY_BUFFER_BYTES;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_OUTGOING_DIR_NAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_OUTGOING_ENTRY_PREFIX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_PREF_LINGVER_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SETTINGS_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SHARED_PREFS_DIR_NAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SETTINGS_FORMAT_VERSION;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_BATTERY_TIMEOUT_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_DARK_MODE_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_FONT_SIZE_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MAX_DB_KEY_LENGTH;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MAX_MUTED_PEERS_LENGTH;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MAX_SEARCH_FILTER_LENGTH;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MAX_STRING_LENGTH;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_MIC_GAIN_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_NOTIFICATION_CHANNEL_ID;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_NOTIFICATION_UPDATE_INTERVAL_MS;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_NUMERIC_MAX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_ONGOING_NOTIFICATION_ID;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_RESTART_DELAY_MS;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_RESTART_REQUEST_CODE;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_IMPORT_RESULT_NOTIFICATION_ID;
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
 *     ignored, every imported setting is sanity checked). Before the
 *     settings import starts, the old "DB_secrect_key" preference is
 *     always deleted, so the previous database key can never survive
 *     into the imported configuration.
 *   - the emoji-recent-manager.xml and lingver_preference.xml preference
 *     files, when they are present in the zip. The old copies are deleted
 *     before the restore/settings phase, so stale preference files can
 *     never survive into the imported configuration.
 *   - every file below the "outgoing/" zip prefix back into the external
 *     outgoing file-transfer directory. These entries are streamed one by
 *     one because they can be many gigabytes. Unsafe relative paths are
 *     rejected during validation, before anything is changed.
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
 * The restore stops tox, waits for the tox thread to end and replaces the
 * data. Afterwards it shows a result notification, schedules a fresh app
 * start with AlarmManager and exits the current process. The restart does
 * not depend on an activity or dialog staying alive: committing the
 * imported settings can change the dark-mode preference, which recreates
 * activities and would destroy a success dialog before its OK button could
 * restart the app.
 *
 * While the import runs, an ongoing notification shows the current phase
 * and how many bytes have been read/written, so a large import does not
 * look like the app is doing nothing.
 *
 * Diagnostics: every important step logs to the tag TRIFA.FullImport.
 * The logs intentionally do not contain passwords, database keys or
 * setting values.
 */
public class HelperFullImport
{
    // Used only to correlate log lines belonging to one import attempt.
    private static final AtomicLong IMPORT_COUNTER = new AtomicLong(0);

    // Log long-running copy/discard progress at most every 64 MiB.
    private static final long PROGRESS_LOG_INTERVAL_BYTES = 64L * 1024L * 1024L;

    // Log the tox-stop wait state at most once per second.
    private static final long TOX_STOP_LOG_INTERVAL_MS = 1000;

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
        final long import_id = IMPORT_COUNTER.incrementAndGet();

        FullImportLog.info("start_full_import: import_id=" + import_id +
                           " activity=" + FullImportLog.describe_activity(activity) +
                           " zip_uri=" + FullImportLog.describe_uri(zip_uri) +
                           " password_provided=" + (password != null));

        Thread import_thread = new Thread(new Runnable()
        {
            @Override
            public void run()
            {
                FullImportLog.info("worker begin: import_id=" + import_id);
                try
                {
                    run_full_import(activity, zip_uri, password, import_id);
                }
                catch (RuntimeException e)
                {
                    FullImportLog.error("worker crashed: import_id=" + import_id, e);
                    throw e;
                }
                catch (Error e)
                {
                    FullImportLog.error("worker crashed with error: import_id=" + import_id, e);
                    throw e;
                }
                finally
                {
                    FullImportLog.info("worker end: import_id=" + import_id);
                }
            }
        });
        import_thread.setName("full_import_" + import_id);

        try
        {
            import_thread.start();
            FullImportLog.info("worker started: import_id=" + import_id +
                               " thread_name=" + import_thread.getName());
        }
        catch (RuntimeException e)
        {
            FullImportLog.error("worker start failed: import_id=" + import_id, e);
            throw e;
        }
    }

    /**
     * The actual import. Runs on a background thread.
     */
    private static void run_full_import(Activity activity, Uri zip_uri, String password, long import_id)
    {
        ZipInputStream zip_check = null;
        ZipInputStream zip_restore = null;
        boolean tox_stopped = false;
        final long run_start_ms = System.currentTimeMillis();
        // Use the application context for the final notification/restart, so
        // it still works when the importing activity is recreated or destroyed.
        final Context app_context = activity.getApplicationContext();

        FullImportLog.info("run begin: import_id=" + import_id +
                           " activity=" + FullImportLog.describe_activity(activity) +
                           " zip_uri=" + FullImportLog.describe_uri(zip_uri) +
                           " password_provided=" + (password != null) +
                           " is_tox_started=" + is_tox_started +
                           " stop_tox_fg_done=" + stop_tox_fg_done +
                           " tox_service_present=" + (MainActivity.tox_service_fg != null) +
                           " halt_tox_thread=" + MainActivity.HALT_TOX_THREAD);

        // Tell the user that the import is running. This is especially
        // important for large zip files, where validation alone can take
        // a long time before anything is restored.
        show_ongoing_notification(app_context);

        try
        {
            // ---------- 1. validation pass: read the zip, change nothing ----------
            FullImportLog.info("validation begin: import_id=" + import_id);
            Set<String> entry_names = new HashSet<>();
            String settings_json = null;
            boolean has_outgoing_entries = false;
            int entry_count = 0;
            int directory_count = 0;

            zip_check = open_zip_stream(activity, zip_uri, password);
            LocalFileHeader header;
            while ((header = zip_check.getNextEntry()) != null)
            {
                entry_count++;
                String name = header.getFileName();
                String safe_name = FullImportLog.entry_name(name);

                FullImportLog.info("validation entry: import_id=" + import_id +
                                   " index=" + entry_count +
                                   " name=" + safe_name +
                                   " directory=" + header.isDirectory() +
                                   " encrypted=" + header.isEncrypted() +
                                   " compression=" + header.getCompressionMethod() +
                                   " uncompressed_bytes=" + header.getUncompressedSize() +
                                   " compressed_bytes=" + header.getCompressedSize());

                if (header.isDirectory())
                {
                    directory_count++;
                    FullImportLog.info("validation directory skipped: import_id=" + import_id +
                                       " name=" + safe_name);
                    continue;
                }

                if (name.startsWith(FULL_EXPORT_OUTGOING_ENTRY_PREFIX))
                {
                    if (!is_safe_outgoing_entry_name(name))
                    {
                        FullImportLog.error("validation failed: unsafe outgoing entry, import_id=" + import_id);
                        throw new Exception(activity.getString(R.string.full_import_error_invalid));
                    }
                    has_outgoing_entries = true;
                }

                entry_names.add(name);
                if (FULL_EXPORT_SETTINGS_FILENAME.equals(name))
                {
                    // the settings file is small -> read it fully into memory
                    settings_json = read_entry_to_string(zip_check);
                    FullImportLog.info("validation settings read: import_id=" + import_id +
                                       " chars=" + (settings_json == null ? -1 : settings_json.length()));
                }
                else
                {
                    // skip the data of every other entry (just read past it)
                    long discarded_bytes = discard_entry(zip_check, safe_name, app_context, true);
                    FullImportLog.info("validation entry discarded: import_id=" + import_id +
                                       " name=" + safe_name +
                                       " bytes=" + discarded_bytes);
                }
            }
            close_zip_stream(zip_check);
            zip_check = null;

            FullImportLog.info("validation entries complete: import_id=" + import_id +
                               " entries=" + entry_count +
                               " directories=" + directory_count +
                               " unique_file_names=" + entry_names.size());

            // all required entries must be present in the zip
            boolean has_main_db = entry_names.contains(MAIN_DB_NAME);
            boolean has_files_db = entry_names.contains(MAIN_VFS_NAME);
            boolean has_savedata = entry_names.contains("savedata.tox");
            boolean has_settings = entry_names.contains(FULL_EXPORT_SETTINGS_FILENAME);

            FullImportLog.info("validation required entries: import_id=" + import_id +
                               " main_db=" + has_main_db +
                               " files_db=" + has_files_db +
                               " savedata=" + has_savedata +
                               " settings=" + has_settings +
                               " settings_json_read=" + (settings_json != null));

            if ((!has_main_db) || (!has_files_db) || (!has_savedata) || (!has_settings) ||
                (settings_json == null))
            {
                FullImportLog.error("validation failed: required entry missing, import_id=" + import_id);
                throw new Exception(activity.getString(R.string.full_import_error_invalid));
            }

            // If the zip contains outgoing files, the external outgoing
            // directory must be available before tox is stopped.
            if (has_outgoing_entries)
            {
                if (activity.getExternalFilesDir(null) == null)
                {
                    FullImportLog.error("validation failed: external files dir unavailable, import_id=" + import_id);
                    throw new Exception("could not restore outgoing files: external files directory is unavailable");
                }
            }

            // sanity check every setting before anything is touched
            ArrayList<JsonObject> checked_settings = parse_and_check_settings(activity, settings_json);
            FullImportLog.info("validation complete: import_id=" + import_id +
                               " accepted_settings=" + checked_settings.size() +
                               " elapsed_ms=" + (System.currentTimeMillis() - run_start_ms));

            // ---------- 2. open the zip again for the restore pass ----------
            // opened BEFORE stopping tox, so a provider problem here does not
            // leave the app with a stopped tox thread
            FullImportLog.info("restore stream open begin: import_id=" + import_id);
            zip_restore = open_zip_stream(activity, zip_uri, password);
            FullImportLog.info("restore stream open complete: import_id=" + import_id);

            // ---------- 3. stop tox (blueprint: import_toxsave_file_unsecure) ----------
            update_ongoing_notification(app_context,
                                        app_context.getString(R.string.full_import_notification_stopping_tox_text));
            FullImportLog.info("tox stop begin: import_id=" + import_id +
                               " is_tox_started=" + is_tox_started +
                               " stop_tox_fg_done=" + stop_tox_fg_done +
                               " tox_service_present=" + (MainActivity.tox_service_fg != null) +
                               " halt_tox_thread=" + MainActivity.HALT_TOX_THREAD);
            global_stop_tox();
            FullImportLog.info("global_stop_tox returned: import_id=" + import_id +
                               " is_tox_started=" + is_tox_started +
                               " stop_tox_fg_done=" + stop_tox_fg_done);
            wait_for_tox_stop();
            tox_stopped = true;
            FullImportLog.info("tox stop complete: import_id=" + import_id +
                               " is_tox_started=" + is_tox_started +
                               " stop_tox_fg_done=" + stop_tox_fg_done);

            // close the database connection and unmount the encrypted file
            // database, so the files can be safely overwritten
            FullImportLog.info("OrmaDatabase.shutdown begin: import_id=" + import_id);
            OrmaDatabase.shutdown();
            FullImportLog.info("OrmaDatabase.shutdown complete: import_id=" + import_id);

            FullImportLog.info("vfs__unmount begin: import_id=" + import_id);
            vfs__unmount();
            FullImportLog.info("vfs__unmount complete: import_id=" + import_id);

            // ---------- 4. restore the data files ----------
            String dbs_dir = activity.getDir("dbs", Context.MODE_PRIVATE).getAbsolutePath();
            String vfs_dir = activity.getDir("vfs", Context.MODE_PRIVATE).getAbsolutePath();
            String prefs_dir = new File(activity.getFilesDir().getParentFile(),
                                        FULL_EXPORT_SHARED_PREFS_DIR_NAME).getAbsolutePath();

            File external_files_dir = activity.getExternalFilesDir(null);
            String outgoing_dir = null;
            if (external_files_dir != null)
            {
                outgoing_dir = new File(external_files_dir, FULL_EXPORT_OUTGOING_DIR_NAME).getAbsolutePath();
            }

            FullImportLog.info("restore destinations: import_id=" + import_id +
                               " dbs_dir=" + dbs_dir +
                               " vfs_dir=" + vfs_dir +
                               " files_dir=" + app_files_directory +
                               " prefs_dir=" + prefs_dir +
                               " outgoing_dir=" + outgoing_dir);

            // delete the OLD -shm/-wal side files and the old intermediate tox
            // save first: they belong to the OLD data and would corrupt the
            // imported data if left behind. New versions are written below
            // when they are present in the zip.
            delete_quietly(new File(dbs_dir + "/" + MAIN_DB_NAME + DB_SHM_EXT));
            delete_quietly(new File(dbs_dir + "/" + MAIN_DB_NAME + DB_WAL_EXT));
            delete_quietly(new File(vfs_dir + "/" + MAIN_VFS_NAME + DB_SHM_EXT));
            delete_quietly(new File(vfs_dir + "/" + MAIN_VFS_NAME + DB_WAL_EXT));
            delete_quietly(new File(app_files_directory + "/" + "savedata.tox.mid.save"));

            // Delete the OLD extra preference XML files before the imported
            // settings are applied. If the zip contains new copies, they are
            // written below; if it does not, the old files stay deleted.
            delete_quietly(new File(prefs_dir + "/" + FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME));
            delete_quietly(new File(prefs_dir + "/" + FULL_EXPORT_PREF_LINGVER_FILENAME));

            // stream every entry straight into its final location
            int restore_entry_count = 0;
            int restored_file_count = 0;
            int skipped_file_count = 0;
            while ((header = zip_restore.getNextEntry()) != null)
            {
                restore_entry_count++;
                String name = header.getFileName();
                String safe_name = FullImportLog.entry_name(name);

                FullImportLog.info("restore entry: import_id=" + import_id +
                                   " index=" + restore_entry_count +
                                   " name=" + safe_name +
                                   " directory=" + header.isDirectory() +
                                   " encrypted=" + header.isEncrypted() +
                                   " uncompressed_bytes=" + header.getUncompressedSize());

                if (header.isDirectory())
                {
                    FullImportLog.info("restore directory skipped: import_id=" + import_id +
                                       " name=" + safe_name);
                    continue;
                }

                File dest_file;
                if (name.startsWith(FULL_EXPORT_OUTGOING_ENTRY_PREFIX))
                {
                    // Outgoing files keep their relative path below outgoing/.
                    // The path was already validated, but check again here so
                    // a crafted entry can never escape the outgoing directory.
                    if (!is_safe_outgoing_entry_name(name))
                    {
                        skipped_file_count++;
                        FullImportLog.warn("restore entry skipped: unsafe outgoing path, import_id=" + import_id +
                                           " name=" + safe_name);
                        long discarded_bytes = discard_entry(zip_restore, safe_name, app_context, false);
                        FullImportLog.info("restore entry discarded: import_id=" + import_id +
                                           " name=" + safe_name +
                                           " bytes=" + discarded_bytes);
                        continue;
                    }

                    if (outgoing_dir == null)
                    {
                        throw new Exception("could not restore outgoing files: external files directory is unavailable");
                    }

                    String relative_name = name.substring(FULL_EXPORT_OUTGOING_ENTRY_PREFIX.length());
                    dest_file = new File(outgoing_dir, relative_name);
                }
                else
                {
                    String dest_dir = dest_dir_for_entry(name, dbs_dir, vfs_dir, prefs_dir);
                    if (dest_dir == null)
                    {
                        // settings.json (already handled) or an unknown file -> skip
                        skipped_file_count++;
                        FullImportLog.info("restore entry skipped: import_id=" + import_id +
                                           " name=" + safe_name);
                        long discarded_bytes = discard_entry(zip_restore, safe_name, app_context, false);
                        FullImportLog.info("restore entry discarded: import_id=" + import_id +
                                           " name=" + safe_name +
                                           " bytes=" + discarded_bytes);
                        continue;
                    }

                    dest_file = new File(dest_dir + "/" + name);
                }

                stream_entry_to_file(zip_restore, dest_file, app_context);
                restored_file_count++;
                FullImportLog.info("restore entry complete: import_id=" + import_id +
                                   " name=" + safe_name +
                                   " destination_bytes=" + dest_file.length());
            }
            close_zip_stream(zip_restore);
            zip_restore = null;

            FullImportLog.info("restore files complete: import_id=" + import_id +
                               " entries=" + restore_entry_count +
                               " restored_files=" + restored_file_count +
                               " skipped_files=" + skipped_file_count);

            // ---------- 5. restore the settings ----------
            // The old database key must always be removed BEFORE the
            // imported settings are written. If the import does not set a
            // new DB_secrect_key, the old one must not remain behind.
            delete_db_secret_key_pref(activity);
            update_ongoing_notification(app_context,
                                        app_context.getString(R.string.full_import_notification_applying_settings_text));
            apply_settings(activity, checked_settings);

            // ---------- 6. restart ----------
            FullImportLog.info("run success: import_id=" + import_id +
                               " elapsed_ms=" + (System.currentTimeMillis() - run_start_ms));
            cancel_ongoing_notification(app_context);
            show_result_notification(app_context, true, null, import_id);
            schedule_restart_and_exit(app_context, import_id, true);
        }
        catch (Exception e)
        {
            FullImportLog.error("run failed: import_id=" + import_id +
                                " tox_stopped=" + tox_stopped +
                                " elapsed_ms=" + (System.currentTimeMillis() - run_start_ms) +
                                " exception=" + e.getClass().getName(), e);
            close_zip_stream(zip_check);
            close_zip_stream(zip_restore);
            cancel_ongoing_notification(app_context);

            if (tox_stopped)
            {
                // The running instance can not be used safely anymore: tox is
                // stopped and the database connection was closed. Show the
                // error as a notification and restart, just like the success
                // path, so the closed-database state can not persist.
                String error_text = e.getMessage();
                if (error_text == null)
                {
                    error_text = "unknown error";
                }
                show_result_notification(app_context, false, error_text, import_id);
                schedule_restart_and_exit(app_context, import_id, false);
            }
            else
            {
                // Nothing was replaced yet, so the running app is still
                // usable and a normal error dialog is safe.
                show_error_dialog(activity, e.getMessage(), import_id);
            }
        }
        finally
        {
            // Safety net: never leave the "import running" notification
            // behind when the import ends or fails.
            cancel_ongoing_notification(app_context);
            FullImportLog.info("run end: import_id=" + import_id +
                               " tox_stopped=" + tox_stopped +
                               " elapsed_ms=" + (System.currentTimeMillis() - run_start_ms));
        }
    }

    /**
     * Opens the selected zip as a streaming zip input stream, setting the
     * password when one was given. A wrong password throws on the first
     * read, which happens during the validation pass (before tox is stopped).
     */
    private static ZipInputStream open_zip_stream(Activity activity, Uri zip_uri, String password) throws Exception
    {
        FullImportLog.info("open_zip_stream begin: zip_uri=" + FullImportLog.describe_uri(zip_uri) +
                           " password_provided=" + (password != null));

        String mime_type = null;
        try
        {
            mime_type = activity.getContentResolver().getType(zip_uri);
        }
        catch (Exception e)
        {
            FullImportLog.warn("open_zip_stream could not query MIME type", e);
        }
        FullImportLog.info("open_zip_stream MIME type=" + mime_type);

        InputStream in = activity.getContentResolver().openInputStream(zip_uri);
        if (in == null)
        {
            FullImportLog.error("open_zip_stream failed: ContentResolver.openInputStream returned null");
            throw new Exception("could not open the selected zip file");
        }

        FullImportLog.info("open_zip_stream input stream opened: class=" + in.getClass().getName());

        ZipInputStream zip_in = new ZipInputStream(in);
        if (password != null)
        {
            zip_in.setPassword(password.toCharArray());
            FullImportLog.info("open_zip_stream password configured");
        }

        FullImportLog.info("open_zip_stream complete");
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
                FullImportLog.info("close_zip_stream begin");
                zip_in.close();
                FullImportLog.info("close_zip_stream complete");
            }
            catch (Exception e)
            {
                FullImportLog.warn("close_zip_stream failed", e);
            }
        }
    }

    /**
     * Outgoing zip entries must stay below the outgoing directory.
     * Reject absolute paths, backslashes, empty path parts, "." and ".."
     * parts, and NUL characters. This prevents a crafted zip from writing
     * outside the outgoing directory during import. Colons are allowed,
     * because Android filenames may contain them.
     */
    private static boolean is_safe_outgoing_entry_name(String name)
    {
        try
        {
            if (name == null)
            {
                return false;
            }
            if (!name.startsWith(FULL_EXPORT_OUTGOING_ENTRY_PREFIX))
            {
                return false;
            }

            String relative = name.substring(FULL_EXPORT_OUTGOING_ENTRY_PREFIX.length());
            if (relative.length() == 0)
            {
                return false;
            }
            if (relative.startsWith("/"))
            {
                return false;
            }
            if (relative.contains("\\") || relative.contains("\0"))
            {
                return false;
            }

            String[] parts = relative.split("/", -1);
            for (String part : parts)
            {
                if (part.length() == 0)
                {
                    return false;
                }
                if (".".equals(part) || "..".equals(part))
                {
                    return false;
                }
            }

            return true;
        }
        catch (Exception e)
        {
            return false;
        }
    }

    /**
     * Maps a zip entry name to the directory it must be restored into.
     * Returns null for entries that are not data files (settings.json or
     * unknown files), which are skipped.
     */
    private static String dest_dir_for_entry(String name, String dbs_dir, String vfs_dir, String prefs_dir)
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
        if ((FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME.equals(name)) ||
            (FULL_EXPORT_PREF_LINGVER_FILENAME.equals(name)))
        {
            return prefs_dir;
        }
        return null;
    }

    /**
     * Streams the current zip entry directly into its destination file.
     * The zip stream is NOT closed here, only the file output stream.
     */
    private static void stream_entry_to_file(ZipInputStream zip_in, File dest_file, Context c) throws Exception
    {
        String safe_name = FullImportLog.entry_name(dest_file.getName());
        FullImportLog.info("stream_entry_to_file begin: name=" + safe_name);

        OutputStream out = null;
        long total_bytes = 0;
        long next_progress_bytes = PROGRESS_LOG_INTERVAL_BYTES;
        long next_notification_ms = 0;
        final long start_ms = System.currentTimeMillis();

        update_ongoing_notification(c, c.getString(R.string.full_import_notification_restoring_text,
                                                   safe_name, Formatter.formatFileSize(c, 0)));
        next_notification_ms = System.currentTimeMillis() + FULL_IMPORT_NOTIFICATION_UPDATE_INTERVAL_MS;

        try
        {
            // Make sure the destination directory exists. This is needed for
            // preference files and for nested outgoing file-transfer paths.
            File parent_dir = dest_file.getParentFile();
            if (parent_dir != null)
            {
                if ((!parent_dir.exists()) && (!parent_dir.mkdirs()))
                {
                    throw new Exception("could not create destination directory: " + parent_dir.getAbsolutePath());
                }
            }

            out = new FileOutputStream(dest_file);
            byte[] buffer = new byte[FULL_EXPORT_COPY_BUFFER_BYTES];
            int bytes_read;
            while ((bytes_read = zip_in.read(buffer)) != -1)
            {
                out.write(buffer, 0, bytes_read);
                total_bytes += bytes_read;

                if (total_bytes >= next_progress_bytes)
                {
                    FullImportLog.info("stream_entry_to_file progress: name=" + safe_name +
                                       " bytes=" + total_bytes +
                                       " elapsed_ms=" + (System.currentTimeMillis() - start_ms));
                    next_progress_bytes += PROGRESS_LOG_INTERVAL_BYTES;
                }

                long now_ms = System.currentTimeMillis();
                if (now_ms >= next_notification_ms)
                {
                    update_ongoing_notification(c, c.getString(R.string.full_import_notification_restoring_text,
                                                               safe_name, Formatter.formatFileSize(c, total_bytes)));
                    next_notification_ms = now_ms + FULL_IMPORT_NOTIFICATION_UPDATE_INTERVAL_MS;
                }
            }
            out.flush();
            update_ongoing_notification(c, c.getString(R.string.full_import_notification_restoring_text,
                                                       safe_name, Formatter.formatFileSize(c, total_bytes)));
            FullImportLog.info("stream_entry_to_file flushed: name=" + safe_name +
                               " bytes=" + total_bytes +
                               " elapsed_ms=" + (System.currentTimeMillis() - start_ms));
        }
        finally
        {
            if (out != null)
            {
                try
                {
                    out.close();
                    FullImportLog.info("stream_entry_to_file output closed: name=" + safe_name);
                }
                catch (Exception e)
                {
                    FullImportLog.warn("stream_entry_to_file output close failed: name=" + safe_name, e);
                }
            }
        }
    }

    /**
     * Reads the current (small) zip entry fully into a string.
     */
    private static String read_entry_to_string(ZipInputStream zip_in) throws Exception
    {
        FullImportLog.info("read_entry_to_string begin");
        ByteArrayOutputStream buffer = new ByteArrayOutputStream();
        byte[] chunk = new byte[FULL_EXPORT_COPY_BUFFER_BYTES];
        int bytes_read;
        long total_bytes = 0;
        while ((bytes_read = zip_in.read(chunk)) != -1)
        {
            buffer.write(chunk, 0, bytes_read);
            total_bytes += bytes_read;
        }
        FullImportLog.info("read_entry_to_string complete: bytes=" + total_bytes);
        return new String(buffer.toByteArray(), StandardCharsets.UTF_8);
    }

    /**
     * Reads and discards the data of the current zip entry, so the stream
     * advances to the next entry. Returns the number of bytes discarded.
     */
    private static long discard_entry(ZipInputStream zip_in, String safe_name, Context c,
                                      boolean validating) throws Exception
    {
        FullImportLog.info("discard_entry begin: name=" + safe_name);
        byte[] chunk = new byte[FULL_EXPORT_COPY_BUFFER_BYTES];
        long total_bytes = 0;
        long next_progress_bytes = PROGRESS_LOG_INTERVAL_BYTES;
        long next_notification_ms = 0;
        final long start_ms = System.currentTimeMillis();
        int bytes_read;

        final int notification_text_res;
        if (validating)
        {
            notification_text_res = R.string.full_import_notification_validating_text;
        }
        else
        {
            notification_text_res = R.string.full_import_notification_restoring_text;
        }

        update_ongoing_notification(c, c.getString(notification_text_res,
                                                   safe_name, Formatter.formatFileSize(c, 0)));
        next_notification_ms = System.currentTimeMillis() + FULL_IMPORT_NOTIFICATION_UPDATE_INTERVAL_MS;

        while ((bytes_read = zip_in.read(chunk)) != -1)
        {
            // just read past this entry
            total_bytes += bytes_read;

            if (total_bytes >= next_progress_bytes)
            {
                FullImportLog.info("discard_entry progress: name=" + safe_name +
                                   " bytes=" + total_bytes +
                                   " elapsed_ms=" + (System.currentTimeMillis() - start_ms));
                next_progress_bytes += PROGRESS_LOG_INTERVAL_BYTES;
            }

            long now_ms = System.currentTimeMillis();
            if (now_ms >= next_notification_ms)
            {
                update_ongoing_notification(c, c.getString(notification_text_res,
                                                           safe_name, Formatter.formatFileSize(c, total_bytes)));
                next_notification_ms = now_ms + FULL_IMPORT_NOTIFICATION_UPDATE_INTERVAL_MS;
            }
        }

        update_ongoing_notification(c, c.getString(notification_text_res,
                                                   safe_name, Formatter.formatFileSize(c, total_bytes)));
        FullImportLog.info("discard_entry complete: name=" + safe_name +
                           " bytes=" + total_bytes +
                           " elapsed_ms=" + (System.currentTimeMillis() - start_ms));
        return total_bytes;
    }

    /**
     * Waits until the tox thread has really ended (same blueprint as the
     * old savedata import). A timeout protects against waiting forever.
     */
    private static void wait_for_tox_stop() throws Exception
    {
        final long start_ms = System.currentTimeMillis();
        long next_log_ms = start_ms + TOX_STOP_LOG_INTERVAL_MS;

        FullImportLog.info("wait_for_tox_stop begin: is_tox_started=" + is_tox_started +
                           " stop_tox_fg_done=" + stop_tox_fg_done +
                           " timeout_ms=" + FULL_IMPORT_STOP_TIMEOUT_MS);

        while (true)
        {
            if ((stop_tox_fg_done) && (!is_tox_started))
            {
                FullImportLog.info("wait_for_tox_stop complete: elapsed_ms=" +
                                   (System.currentTimeMillis() - start_ms));
                return;
            }

            long now_ms = System.currentTimeMillis();
            if (now_ms >= next_log_ms)
            {
                FullImportLog.info("wait_for_tox_stop waiting: elapsed_ms=" + (now_ms - start_ms) +
                                   " is_tox_started=" + is_tox_started +
                                   " stop_tox_fg_done=" + stop_tox_fg_done);
                next_log_ms = now_ms + TOX_STOP_LOG_INTERVAL_MS;
            }

            if ((now_ms - start_ms) > FULL_IMPORT_STOP_TIMEOUT_MS)
            {
                FullImportLog.error("wait_for_tox_stop timeout: elapsed_ms=" + (now_ms - start_ms) +
                                    " is_tox_started=" + is_tox_started +
                                    " stop_tox_fg_done=" + stop_tox_fg_done);
                throw new Exception("timeout while waiting for the tox thread to stop");
            }
            try
            {
                Thread.sleep(FULL_IMPORT_WAIT_FOR_TOX_STOP_SLEEP_MS);
            }
            catch (Exception e)
            {
                FullImportLog.warn("wait_for_tox_stop sleep failed", e);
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
        FullImportLog.info("parse_and_check_settings begin: chars=" +
                           (json_text == null ? -1 : json_text.length()));

        JsonElement root_element = JsonParser.parseString(json_text);
        if (!root_element.isJsonObject())
        {
            FullImportLog.error("parse_and_check_settings failed: root is not a JSON object");
            throw new Exception(activity.getString(R.string.full_import_error_invalid));
        }
        JsonObject root = root_element.getAsJsonObject();

        if ((!root.has("trifa_full_export_version")) ||
            (root.get("trifa_full_export_version").getAsInt() != FULL_EXPORT_SETTINGS_FORMAT_VERSION))
        {
            FullImportLog.error("parse_and_check_settings failed: missing or unsupported export version");
            throw new Exception(activity.getString(R.string.full_import_error_invalid));
        }
        if ((!root.has("settings")) || (!root.get("settings").isJsonArray()))
        {
            FullImportLog.error("parse_and_check_settings failed: settings array missing");
            throw new Exception(activity.getString(R.string.full_import_error_invalid));
        }

        ArrayList<JsonObject> checked = new ArrayList<>();
        JsonArray entries = root.getAsJsonArray("settings");
        FullImportLog.info("parse_and_check_settings entries=" + entries.size());

        int index = 0;
        int malformed_count = 0;
        for (JsonElement element : entries)
        {
            index++;
            if (!element.isJsonObject())
            {
                malformed_count++;
                FullImportLog.warn("setting entry skipped: index=" + index + " reason=not_an_object");
                continue;
            }
            JsonObject entry = element.getAsJsonObject();
            if ((!entry.has("key")) || (!entry.has("type")) || (!entry.has("value")))
            {
                malformed_count++;
                FullImportLog.warn("setting entry skipped: index=" + index + " reason=missing_field");
                continue;
            }

            String key = entry.get("key").getAsString();
            String type = entry.get("type").getAsString();
            JsonElement value = entry.get("value");
            String safe_key = FullImportLog.setting_key(key);

            if (is_setting_sane(key, type, value))
            {
                checked.add(entry);
                FullImportLog.info("setting accepted: index=" + index +
                                   " key=" + safe_key +
                                   " type=" + type);
            }
            else
            {
                FullImportLog.warn("setting rejected: index=" + index +
                                   " key=" + safe_key +
                                   " type=" + type);
            }
            // unknown or insane entries are simply skipped,
            // the import continues with the next setting
        }

        FullImportLog.info("parse_and_check_settings complete: accepted=" + checked.size() +
                           " malformed=" + malformed_count +
                           " total=" + entries.size());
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
        String safe_key = FullImportLog.setting_key(key);

        try
        {
            // the key must be known and the type must match the default
            String expected_type = HelperSettingsBackup.expected_type(key);
            if ((expected_type == null) || (!expected_type.equals(type)))
            {
                FullImportLog.warn("setting check rejected: key=" + safe_key +
                                   " reason=unknown_key_or_type_mismatch" +
                                   " expected_type=" + expected_type +
                                   " actual_type=" + type);
                return false;
            }

            if ("boolean".equals(type))
            {
                boolean sane = (value.isJsonPrimitive()) && (value.getAsJsonPrimitive().isBoolean());
                if (!sane)
                {
                    FullImportLog.warn("setting check rejected: key=" + safe_key +
                                       " reason=not_a_boolean");
                }
                return sane;
            }

            if ("int".equals(type))
            {
                if ((!value.isJsonPrimitive()) || (!value.getAsJsonPrimitive().isNumber()))
                {
                    FullImportLog.warn("setting check rejected: key=" + safe_key +
                                       " reason=not_a_number");
                    return false;
                }
                int int_value = value.getAsInt();
                if ("mic_gain_factor".equals(key))
                {
                    boolean sane = (int_value >= 0) && (int_value <= FULL_IMPORT_MIC_GAIN_MAX);
                    if (!sane)
                    {
                        FullImportLog.warn("setting check rejected: key=" + safe_key +
                                           " reason=int_out_of_range" +
                                           " min=0 max=" + FULL_IMPORT_MIC_GAIN_MAX);
                    }
                    return sane;
                }
                boolean sane = (int_value >= 0) && (int_value <= FULL_IMPORT_NUMERIC_MAX);
                if (!sane)
                {
                    FullImportLog.warn("setting check rejected: key=" + safe_key +
                                       " reason=int_out_of_range" +
                                       " min=0 max=" + FULL_IMPORT_NUMERIC_MAX);
                }
                return sane;
            }

            if ("string".equals(type))
            {
                if ((!value.isJsonPrimitive()) || (!value.getAsJsonPrimitive().isString()))
                {
                    FullImportLog.warn("setting check rejected: key=" + safe_key +
                                       " reason=not_a_string");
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
                        FullImportLog.warn("setting check rejected: key=" + safe_key +
                                           " reason=empty_db_key");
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
                    FullImportLog.warn("setting check rejected: key=" + safe_key +
                                       " reason=string_too_long" +
                                       " length=" + string_value.length() +
                                       " max_length=" + max_length);
                    return false;
                }

                // the camera preview format has only two possible values
                if ("camera_get_preview_format".equals(key))
                {
                    boolean sane = ("YV12".equals(string_value)) || ("NV21".equals(string_value));
                    if (!sane)
                    {
                        FullImportLog.warn("setting check rejected: key=" + safe_key +
                                           " reason=invalid_camera_preview_format" +
                                           " allowed=YV12,NV21");
                    }
                    return sane;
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
                        // Do not log the exception or the string: both could
                        // contain the setting value.
                        FullImportLog.warn("setting check rejected: key=" + safe_key +
                                           " reason=numeric_string_not_parseable");
                        return false;
                    }
                    if ("global_font_size".equals(key))
                    {
                        boolean sane = (number >= 0) && (number <= FULL_IMPORT_FONT_SIZE_MAX);
                        if (!sane)
                        {
                            FullImportLog.warn("setting check rejected: key=" + safe_key +
                                               " reason=numeric_string_out_of_range" +
                                               " min=0 max=" + FULL_IMPORT_FONT_SIZE_MAX);
                        }
                        return sane;
                    }
                    if ("dark_mode_pref".equals(key))
                    {
                        boolean sane = (number >= 0) && (number <= FULL_IMPORT_DARK_MODE_MAX);
                        if (!sane)
                        {
                            FullImportLog.warn("setting check rejected: key=" + safe_key +
                                               " reason=numeric_string_out_of_range" +
                                               " min=0 max=" + FULL_IMPORT_DARK_MODE_MAX);
                        }
                        return sane;
                    }
                    if ("X_battery_saving_timeout".equals(key))
                    {
                        boolean sane = (number >= 1) && (number <= FULL_IMPORT_BATTERY_TIMEOUT_MAX);
                        if (!sane)
                        {
                            FullImportLog.warn("setting check rejected: key=" + safe_key +
                                               " reason=numeric_string_out_of_range" +
                                               " min=1 max=" + FULL_IMPORT_BATTERY_TIMEOUT_MAX);
                        }
                        return sane;
                    }
                    if ("message_paging_num_msgs_per_page".equals(key))
                    {
                        boolean sane = (number >= 1) && (number <= FULL_IMPORT_NUMERIC_MAX);
                        if (!sane)
                        {
                            FullImportLog.warn("setting check rejected: key=" + safe_key +
                                               " reason=numeric_string_out_of_range" +
                                               " min=1 max=" + FULL_IMPORT_NUMERIC_MAX);
                        }
                        return sane;
                    }
                    boolean sane = (number >= 0) && (number <= FULL_IMPORT_NUMERIC_MAX);
                    if (!sane)
                    {
                        FullImportLog.warn("setting check rejected: key=" + safe_key +
                                           " reason=numeric_string_out_of_range" +
                                           " min=0 max=" + FULL_IMPORT_NUMERIC_MAX);
                    }
                    return sane;
                }

                return true;
            }

            // any other type is not used by the current settings -> ignore it
            FullImportLog.warn("setting check rejected: key=" + safe_key +
                               " reason=unsupported_type type=" + type);
            return false;
        }
        catch (Exception e)
        {
            // Do not log the exception message here: Gson/number parsing can
            // include the offending setting value in it.
            FullImportLog.warn("setting check rejected: key=" + safe_key +
                               " reason=exception exception_class=" + e.getClass().getName());
            return false;
        }
    }

    /**
     * Deletes the old "DB_secrect_key" preference before the settings
     * import starts. This is done in its own committed edit, so the old
     * database key is gone even if the imported settings do not contain a
     * new DB_secrect_key (or contain one that is rejected by the sanity
     * checks).
     *
     * Only the fact that the key existed/is deleted is logged, never its
     * value.
     */
    private static void delete_db_secret_key_pref(Context c) throws Exception
    {
        FullImportLog.info("delete_db_secret_key_pref begin");

        SharedPreferences prefs = PreferenceManager.getDefaultSharedPreferences(c);
        boolean existed = prefs.contains("DB_secrect_key");

        SharedPreferences.Editor editor = prefs.edit();
        editor.remove("DB_secrect_key");
        boolean committed = editor.commit();

        boolean still_present = prefs.contains("DB_secrect_key");
        FullImportLog.info("delete_db_secret_key_pref commit: existed=" + existed +
                           " committed=" + committed +
                           " still_present=" + still_present);

        if ((!committed) || (still_present))
        {
            throw new Exception("could not delete the old DB_secrect_key preference before settings import");
        }

        FullImportLog.info("delete_db_secret_key_pref complete");
    }

    /**
     * Writes all checked settings into the default SharedPreferences.
     * commit() is used (not apply()) because the app restarts right after.
     */
    private static void apply_settings(Context c, ArrayList<JsonObject> checked_settings)
    {
        FullImportLog.info("apply_settings begin: count=" + checked_settings.size());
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

            FullImportLog.info("apply_settings staged: key=" + FullImportLog.setting_key(key) +
                               " type=" + type);
        }

        boolean committed = editor.commit();
        if (committed)
        {
            FullImportLog.info("apply_settings commit complete: count=" + checked_settings.size());
        }
        else
        {
            FullImportLog.error("apply_settings commit returned false: count=" + checked_settings.size());
        }
    }

    /**
     * Shows the ongoing "import running" notification. It can not be swiped
     * away while the import is running, so the user always sees that TRIfA
     * is busy. If notifications are disabled or fail for any reason, the
     * import still continues.
     */
    private static void show_ongoing_notification(Context c)
    {
        FullImportLog.info("ongoing notification begin");

        try
        {
            ensure_notification_channel(c);
            Notification notification = new NotificationCompat.Builder(c, FULL_IMPORT_NOTIFICATION_CHANNEL_ID)
                    .setSmallIcon(R.drawable.circle_manuallyoffline_notification)
                    .setContentTitle(c.getString(R.string.full_import_notification_running_title))
                    .setContentText(c.getString(R.string.full_import_notification_running_text))
                    .setStyle(new NotificationCompat.BigTextStyle()
                            .bigText(c.getString(R.string.full_import_notification_running_text)))
                    .setOngoing(true)
                    .setOnlyAlertOnce(true)
                    .setProgress(0, 0, true)
                    .build();

            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                nm.notify(FULL_IMPORT_ONGOING_NOTIFICATION_ID, notification);
                FullImportLog.info("ongoing notification posted");
            }
        }
        catch (Exception e)
        {
            FullImportLog.warn("ongoing notification failed", e);
        }
    }

    /**
     * Updates the text of the ongoing "import running" notification.
     * This is called at most once per second while large zip entries are
     * read or written, so the notification does not spam the system.
     */
    private static void update_ongoing_notification(Context c, String text)
    {
        try
        {
            Notification notification = new NotificationCompat.Builder(c, FULL_IMPORT_NOTIFICATION_CHANNEL_ID)
                    .setSmallIcon(R.drawable.circle_manuallyoffline_notification)
                    .setContentTitle(c.getString(R.string.full_import_notification_running_title))
                    .setContentText(text)
                    .setStyle(new NotificationCompat.BigTextStyle().bigText(text))
                    .setOngoing(true)
                    .setOnlyAlertOnce(true)
                    .setProgress(0, 0, true)
                    .build();

            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                nm.notify(FULL_IMPORT_ONGOING_NOTIFICATION_ID, notification);
            }
        }
        catch (Exception e)
        {
            // A notification problem must never stop the import itself.
            FullImportLog.warn("ongoing notification update failed", e);
        }
    }

    /**
     * Removes the ongoing "import running" notification.
     */
    private static void cancel_ongoing_notification(Context c)
    {
        try
        {
            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                nm.cancel(FULL_IMPORT_ONGOING_NOTIFICATION_ID);
                FullImportLog.info("ongoing notification cancelled");
            }
        }
        catch (Exception e)
        {
            FullImportLog.warn("ongoing notification cancel failed", e);
        }
    }

    /**
     * Creates the notification channel for the full import result
     * (Android 8+). Low importance: no sound, no vibration, but it shows in
     * the status bar.
     */
    private static void ensure_notification_channel(Context c)
    {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O)
        {
            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm == null)
            {
                FullImportLog.warn("ensure_notification_channel: NotificationManager is null");
                return;
            }

            NotificationChannel channel = new NotificationChannel(FULL_IMPORT_NOTIFICATION_CHANNEL_ID,
                                                                  c.getString(R.string.full_import_notification_channel),
                                                                  NotificationManager.IMPORTANCE_LOW);
            nm.createNotificationChannel(channel);
            FullImportLog.info("ensure_notification_channel complete");
        }
    }

    /**
     * Shows the import result as a notification. A notification is used
     * instead of a dialog because it survives activity recreation and
     * process exit. If notifications are disabled or fail for any reason,
     * the restart still happens: the notification is only informational.
     */
    private static void show_result_notification(Context c, boolean success, String error_text, long import_id)
    {
        FullImportLog.info("result notification begin: import_id=" + import_id +
                           " success=" + success);

        try
        {
            ensure_notification_channel(c);

            final String title;
            final String message;
            final int icon;
            if (success)
            {
                title = c.getString(R.string.full_import_success_title);
                message = c.getString(R.string.full_import_success_message);
                icon = R.drawable.circle_green_notification;
            }
            else
            {
                title = c.getString(R.string.full_import_error_title);
                message = c.getString(R.string.full_import_notification_error_text, error_text);
                icon = R.drawable.circle_red_notification;
            }

            Notification notification = new NotificationCompat.Builder(c, FULL_IMPORT_NOTIFICATION_CHANNEL_ID)
                    .setSmallIcon(icon)
                    .setContentTitle(title)
                    .setContentText(message)
                    .setStyle(new NotificationCompat.BigTextStyle().bigText(message))
                    .setAutoCancel(true)
                    .setOnlyAlertOnce(true)
                    .build();

            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm == null)
            {
                FullImportLog.warn("result notification skipped: NotificationManager is null, import_id=" + import_id);
                return;
            }

            nm.notify(FULL_IMPORT_RESULT_NOTIFICATION_ID, notification);
            FullImportLog.info("result notification posted: import_id=" + import_id +
                               " success=" + success);
        }
        catch (Exception e)
        {
            // Never let a notification problem prevent the restart.
            FullImportLog.warn("result notification failed: import_id=" + import_id +
                               " success=" + success, e);
        }
    }

    /**
     * Schedules a fresh start of the app and exits the current process.
     *
     * This is the same restart blueprint as CrashActivity: an AlarmManager
     * PendingIntent starts StartMainActivityWrapper shortly after the process
     * has exited. It does not need any activity, dialog or user click, so it
     * is not broken by the activity recreation that the imported dark-mode
     * setting can trigger.
     *
     * The exit happens even when scheduling the restart fails, because after
     * a restore the current process must not keep running with a closed
     * database connection.
     */
    private static void schedule_restart_and_exit(Context c, long import_id, boolean success)
    {
        FullImportLog.info("restart scheduling begin: import_id=" + import_id +
                           " success=" + success +
                           " delay_ms=" + FULL_IMPORT_RESTART_DELAY_MS);

        boolean restart_scheduled = false;
        try
        {
            Intent restart_intent = new Intent(c, StartMainActivityWrapper.class);
            restart_intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK);

            int pending_intent_flags = PendingIntent.FLAG_CANCEL_CURRENT;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.M)
            {
                pending_intent_flags = pending_intent_flags | PendingIntent.FLAG_IMMUTABLE;
            }

            PendingIntent restart_pending_intent = PendingIntent.getActivity(c, FULL_IMPORT_RESTART_REQUEST_CODE,
                                                                             restart_intent, pending_intent_flags);
            AlarmManager alarm_manager = (AlarmManager) c.getSystemService(Context.ALARM_SERVICE);
            if (alarm_manager == null)
            {
                throw new Exception("AlarmManager is null");
            }

            long restart_at_ms = System.currentTimeMillis() + FULL_IMPORT_RESTART_DELAY_MS;
            // Inexact set() is intentional: it does not need the exact-alarm
            // permission and the app is in the foreground while importing.
            alarm_manager.set(AlarmManager.RTC, restart_at_ms, restart_pending_intent);
            restart_scheduled = true;
            FullImportLog.info("restart scheduled: import_id=" + import_id +
                               " success=" + success +
                               " restart_at_ms=" + restart_at_ms);
        }
        catch (Exception e)
        {
            FullImportLog.error("restart scheduling failed: import_id=" + import_id +
                                " success=" + success, e);
        }
        finally
        {
            FullImportLog.info("process exit requested: import_id=" + import_id +
                               " success=" + success +
                               " restart_scheduled=" + restart_scheduled);
            try
            {
                System.exit(0);
            }
            catch (Exception e)
            {
                FullImportLog.error("System.exit(0) failed: import_id=" + import_id, e);
            }

            // Fallback for the rare case that System.exit() is blocked.
            try
            {
                FullImportLog.info("Process.killProcess fallback requested: import_id=" + import_id);
                Process.killProcess(Process.myPid());
            }
            catch (Exception e)
            {
                FullImportLog.error("Process.killProcess failed: import_id=" + import_id, e);
            }
        }
    }

    /**
     * Error dialog (on the UI thread), used only when the import failed
     * before tox was stopped. In that case no data was replaced yet and the
     * running app is still usable. Failures after tox was stopped use a
     * notification plus automatic restart instead.
     */
    private static void show_error_dialog(final Activity activity, final String message, final long import_id)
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

        FullImportLog.error("error dialog scheduling: import_id=" + import_id +
                            " activity=" + FullImportLog.describe_activity(activity) +
                            " message=" + error_text);

        activity.runOnUiThread(new Runnable()
        {
            @Override
            public void run()
            {
                FullImportLog.info("error dialog UI begin: import_id=" + import_id +
                                   " activity=" + FullImportLog.describe_activity(activity));
                try
                {
                    String full_message = activity.getString(R.string.full_import_error_generic, error_text);
                    AlertDialog.Builder builder = new AlertDialog.Builder(activity);
                    builder.setTitle(R.string.full_import_error_title);
                    builder.setMessage(full_message);
                    builder.setPositiveButton(android.R.string.ok, null);
                    AlertDialog dialog = builder.create();
                    dialog.show();
                    FullImportLog.info("error dialog shown: import_id=" + import_id);
                }
                catch (Exception e)
                {
                    FullImportLog.error("error dialog failed: import_id=" + import_id, e);
                    display_toast(error_text, false, 800);
                    FullImportLog.info("error toast requested: import_id=" + import_id);
                }
            }
        });
    }

    /**
     * Deletes a file without throwing.
     */
    private static void delete_quietly(File f)
    {
        String safe_name = (f == null ? "null" : FullImportLog.entry_name(f.getName()));

        try
        {
            if (f != null && f.exists())
            {
                boolean deleted = f.delete();
                if (deleted)
                {
                    FullImportLog.info("delete_quietly deleted: name=" + safe_name);
                }
                else
                {
                    FullImportLog.warn("delete_quietly delete returned false: name=" + safe_name);
                }
            }
            else
            {
                FullImportLog.info("delete_quietly skipped: name=" + safe_name + " reason=missing_or_null");
            }
        }
        catch (Exception e)
        {
            FullImportLog.warn("delete_quietly failed: name=" + safe_name, e);
        }
    }
}
