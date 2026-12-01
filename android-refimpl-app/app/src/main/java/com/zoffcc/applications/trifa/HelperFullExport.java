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
import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.net.Uri;
import android.os.Build;
import android.provider.DocumentsContract;
import android.text.format.Formatter;

import androidx.core.app.NotificationCompat;
import androidx.documentfile.provider.DocumentFile;
import androidx.preference.PreferenceManager;

import com.google.gson.JsonArray;
import com.google.gson.JsonObject;
import com.google.gson.Gson;

import net.lingala.zip4j.io.outputstream.ZipOutputStream;
import net.lingala.zip4j.model.ZipParameters;
import net.lingala.zip4j.model.enums.AesKeyStrength;
import net.lingala.zip4j.model.enums.EncryptionMethod;

import java.io.File;
import java.io.FileInputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.LinkedHashMap;
import java.util.Locale;
import java.util.Map;
import java.util.Set;

import static com.zoffcc.applications.trifa.HelperGeneric.display_toast;
import static com.zoffcc.applications.trifa.HelperGeneric.trigger_proper_wakeup_outside_tox_service_thread;
import static com.zoffcc.applications.trifa.MainActivity.DB_SHM_EXT;
import static com.zoffcc.applications.trifa.MainActivity.DB_WAL_EXT;
import static com.zoffcc.applications.trifa.MainActivity.HALT_TOX_THREAD;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_DB_NAME;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_VFS_NAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_COPY_BUFFER_BYTES;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_NOTIFICATION_CHANNEL_ID;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_NOTIFICATION_ID;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_NOTIFICATION_UPDATE_INTERVAL_MS;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_RESULT_NOTIFICATION_ID;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_OUTGOING_DIR_NAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_OUTGOING_ENTRY_PREFIX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_PREF_LINGVER_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SETTINGS_FILENAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SHARED_PREFS_DIR_NAME;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_SETTINGS_FORMAT_VERSION;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_ZIP_MIME_TYPE;
import static com.zoffcc.applications.trifa.TRIFAGlobals.FULL_EXPORT_ZIP_NAME_PREFIX;
import static com.zoffcc.applications.trifa.TRIFAGlobals.HALT_TOX_THREAD_SLEEP_MS;

/**
 * "Full export" from the Maintenance screen.
 *
 * Exports ALL app data into one zip file:
 *   - the main database (main.db) and its optional -shm / -wal files
 *   - the encrypted file database (files.db) and its optional -shm / -wal files
 *   - the tox save files (savedata.tox and savedata.tox.mid.save)
 *   - every setting (as settings.json), including the default value of
 *     settings the user never changed
 *   - the emoji-recent-manager.xml and lingver_preference.xml preference
 *     files, but only when they exist
 *   - every file below the external "outgoing" file-transfer directory,
 *     streamed one file at a time because it can be many gigabytes
 *
 * The zip is streamed DIRECTLY into the user-selected folder. It is never
 * written to a temporary file first and then copied, because the zip can
 * be many gigabytes in size.
 *
 * While the export runs, the tox thread is halted (HALT_TOX_THREAD), so
 * nothing writes to these files during the export. An ongoing notification
 * tells the user that the export is running and that tox is stopped.
 * The zip can optionally be protected with a password (AES-256).
 */
public class HelperFullExport
{
    private static final String TAG = "TRIFA.HelperFullExport";

    /**
     * Entry point, called from MaintenanceActivity after the confirmation
     * dialog and the (optional) password dialog.
     *
     * Step 1: pick the destination folder with the DocumentExporter.
     *         Nothing is exported yet at this point.
     * Step 2: when the folder is ready, run the actual export on a
     *         background thread (it can take a long time).
     *
     * @param activity the Maintenance activity
     * @param exporter the DocumentExporter instance owned by the activity
     * @param password the zip password, or null to export without a password
     */
    public static void start_full_export(final Activity activity, final DocumentExporter exporter,
                                         final String password)
    {
        try
        {
            Runnable on_directory_ready = new Runnable()
            {
                @Override
                public void run()
                {
                    // the folder is selected and writable -> start the export
                    // on its own thread, so the UI stays responsive
                    Thread export_thread = new Thread(new Runnable()
                    {
                        @Override
                        public void run()
                        {
                            run_full_export(activity, exporter, password);
                        }
                    });
                    export_thread.setName("full_export");
                    export_thread.start();
                }
            };

            DocumentExporter.ErrorCallback on_directory_error = new DocumentExporter.ErrorCallback()
            {
                @Override
                public void onError(String message)
                {
                    display_toast(activity.getString(R.string.full_export_folder_error, message), false, 800);
                }
            };

            // this only picks (or reuses) the destination folder,
            // it does NOT export anything yet
            exporter.ensureDirectory(on_directory_ready, on_directory_error);
        }
        catch (Exception e)
        {
            e.printStackTrace();
            display_toast(activity.getString(R.string.full_export_error_generic, e.getMessage()), false, 800);
        }
    }

    /**
     * The actual export. Runs on a background thread.
     *
     * The order is important:
     *   1. show the ongoing "export running" notification immediately
     *   2. wake the tox thread up if it is in battery saving sleep
     *   3. halt the tox thread and wait a moment, so it really stops
     *   4. stream the zip directly into the user-selected folder (SAF),
     *      updating the notification with file/byte progress
     *   5. show a success or error notification
     *   6. ALWAYS un-halt the tox thread again (finally block)
     */
    private static void run_full_export(Activity activity, DocumentExporter exporter, String password)
    {
        Uri saf_destination_uri = null;
        OutputStream saf_out = null;
        ZipOutputStream zip_out = null;
        boolean success = false;
        String error_text = null;
        final Context app_context = activity.getApplicationContext();

        // Show the notification immediately, before halting tox or copying
        // any data, so a large export does not look like nothing is happening.
        show_ongoing_notification(app_context);

        try
        {
            // 1. if the tox thread is in battery saving sleep, wake it up now.
            //    while HALT_TOX_THREAD is set it can not go back to sleep.
            trigger_proper_wakeup_outside_tox_service_thread("FULL_EXPORT");

            // 2. halt the tox thread, then wait a moment so the running
            //    iteration can finish and the thread reaches the halted state
            HALT_TOX_THREAD = true;
            try
            {
                Thread.sleep(HALT_TOX_THREAD_SLEEP_MS);
            }
            catch (Exception e)
            {
                e.printStackTrace();
            }

            // 3. tell the user that tox is now stopped and the export is running
            update_ongoing_notification(app_context,
                                        app_context.getString(R.string.full_export_notification_running_text));

            // 4. collect the files and build the settings json (in memory)
            ArrayList<ExportEntry> files_to_export = collect_files_to_export(activity);
            String settings_json = build_settings_json(activity);

            // total source bytes, used for the notification progress bar
            long total_source_bytes = 0;
            for (ExportEntry entry : files_to_export)
            {
                total_source_bytes += entry.file.length();
            }
            long overall_bytes_read = 0;

            // the zip file name contains the current date and time,
            // so exports never overwrite each other
            String timestamp = new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(new Date());
            String zip_name = FULL_EXPORT_ZIP_NAME_PREFIX + timestamp + ".zip";

            // create the destination file directly in the user-selected folder
            saf_destination_uri = exporter.createFileUri(zip_name, FULL_EXPORT_ZIP_MIME_TYPE);
            if (saf_destination_uri == null)
            {
                error_text = activity.getString(R.string.full_export_error_saf_create);
                return;
            }

            // open the SAF output stream and wrap it in a zip output stream.
            // the zip is written straight to the final location, no temp file.
            saf_out = activity.getContentResolver().openOutputStream(saf_destination_uri);
            if (saf_out == null)
            {
                throw new Exception("could not open output stream for the selected folder");
            }
            if (password != null)
            {
                zip_out = new ZipOutputStream(saf_out, password.toCharArray());
            }
            else
            {
                zip_out = new ZipOutputStream(saf_out);
            }

            ZipParameters zip_params = new ZipParameters();
            if (password != null)
            {
                zip_params.setEncryptFiles(true);
                zip_params.setEncryptionMethod(EncryptionMethod.AES);
                zip_params.setAesKeyStrength(AesKeyStrength.KEY_STRENGTH_256);
            }

            // add every data file as one zip entry, streaming its bytes
            int file_count = files_to_export.size();
            int file_index = 0;
            for (ExportEntry entry : files_to_export)
            {
                file_index++;

                // Core data files use their plain name. Outgoing files keep
                // their relative path below the "outgoing/" prefix, so nested
                // directories can be restored without name collisions.
                zip_params.setFileNameInZip(entry.name_in_zip);
                zip_out.putNextEntry(zip_params);
                overall_bytes_read += stream_file_into_zip(entry.file, zip_out, app_context,
                                                           file_index, file_count,
                                                           overall_bytes_read, total_source_bytes,
                                                           entry.name_in_zip);
                zip_out.closeEntry();
            }

            // add the settings as the last entry, straight from memory
            update_ongoing_notification(app_context,
                                        app_context.getString(R.string.full_export_notification_settings_text),
                                        100);
            zip_params.setFileNameInZip(FULL_EXPORT_SETTINGS_FILENAME);
            zip_out.putNextEntry(zip_params);
            zip_out.write(settings_json.getBytes(StandardCharsets.UTF_8));
            zip_out.closeEntry();

            // closing the zip stream writes the central directory and
            // finishes the zip file
            update_ongoing_notification(app_context,
                                        app_context.getString(R.string.full_export_notification_finishing_text),
                                        100);
            zip_out.close();
            zip_out = null;
            saf_out.close();
            saf_out = null;

            // 5. success! the zip is now in the user-selected folder
            success = true;
        }
        catch (Exception e)
        {
            e.printStackTrace();
            // a disk-full error during writing also ends up here.
            // the partial file in the selected folder is removed below,
            // so the disk gets some room again.
            error_text = activity.getString(R.string.full_export_error_generic, e.getMessage());
        }
        finally
        {
            // 6. ALWAYS un-halt the tox thread, even when the export failed
            HALT_TOX_THREAD = false;

            // remove the ongoing "export running" notification
            cancel_ongoing_notification(app_context);

            // close the streams if they are still open (error path)
            if (zip_out != null)
            {
                try
                {
                    zip_out.close();
                }
                catch (Exception ignored)
                {
                }
            }
            if (saf_out != null)
            {
                try
                {
                    saf_out.close();
                }
                catch (Exception ignored)
                {
                }
            }

            if (success)
            {
                show_success_notification(activity, exporter, saf_destination_uri);
            }
            else
            {
                // on error: delete the partial file in the selected folder,
                // so no broken zip is left behind
                if (saf_destination_uri != null)
                {
                    try
                    {
                        DocumentsContract.deleteDocument(activity.getContentResolver(), saf_destination_uri);
                    }
                    catch (Exception ignored)
                    {
                    }
                }
                if (error_text == null)
                {
                    error_text = activity.getString(R.string.full_export_error_generic, "unknown");
                }
                show_error_notification(activity, error_text);
            }
        }
    }

    /**
     * Copies one file into the current zip entry. The zip stream is NOT
     * closed here (the caller closes the entry and the stream).
     *
     * While the file is copied, the ongoing notification is updated with
     * the current file number, file name and how many bytes have been read.
     * Updates are throttled to at most once per second.
     *
     * @return the number of source bytes read from this file
     */
    private static long stream_file_into_zip(File f, ZipOutputStream zip_out, Context c,
                                             int file_index, int file_count,
                                             long overall_bytes_before, long total_source_bytes,
                                             String display_name) throws Exception
    {
        FileInputStream in = null;
        long total_bytes = 0;
        long next_notification_ms = 0;

        try
        {
            in = new FileInputStream(f);
            byte[] buffer = new byte[FULL_EXPORT_COPY_BUFFER_BYTES];
            int bytes_read;

            update_export_file_notification(c, display_name, file_index, file_count,
                                            0, overall_bytes_before, total_source_bytes);
            next_notification_ms = System.currentTimeMillis() + FULL_EXPORT_NOTIFICATION_UPDATE_INTERVAL_MS;

            while ((bytes_read = in.read(buffer)) != -1)
            {
                zip_out.write(buffer, 0, bytes_read);
                total_bytes += bytes_read;

                long now_ms = System.currentTimeMillis();
                if (now_ms >= next_notification_ms)
                {
                    update_export_file_notification(c, display_name, file_index, file_count,
                                                    total_bytes, overall_bytes_before + total_bytes,
                                                    total_source_bytes);
                    next_notification_ms = now_ms + FULL_EXPORT_NOTIFICATION_UPDATE_INTERVAL_MS;
                }
            }

            update_export_file_notification(c, display_name, file_index, file_count,
                                            total_bytes, overall_bytes_before + total_bytes,
                                            total_source_bytes);
            return total_bytes;
        }
        finally
        {
            if (in != null)
            {
                try
                {
                    in.close();
                }
                catch (Exception ignored)
                {
                }
            }
        }
    }

    /**
     * Updates the ongoing export notification for one file.
     * The progress bar is based on source bytes read across all files.
     */
    private static void update_export_file_notification(Context c, String file_name,
                                                        int file_index, int file_count,
                                                        long file_bytes_read, long overall_bytes_read,
                                                        long total_source_bytes)
    {
        String text = c.getString(R.string.full_export_notification_exporting_text,
                                  file_index, file_count, file_name,
                                  Formatter.formatFileSize(c, file_bytes_read));

        int progress_percent = -1;
        if (total_source_bytes > 0)
        {
            progress_percent = (int) ((overall_bytes_read * 100L) / total_source_bytes);
            if (progress_percent < 0)
            {
                progress_percent = 0;
            }
            if (progress_percent > 100)
            {
                progress_percent = 100;
            }
        }

        update_ongoing_notification(c, text, progress_percent);
    }

    /**
     * One file that belongs into the full export zip, together with the
     * exact entry name it must have inside the zip.
     */
    private static class ExportEntry
    {
        final File file;
        final String name_in_zip;

        ExportEntry(File file, String name_in_zip)
        {
            this.file = file;
            this.name_in_zip = name_in_zip;
        }
    }

    /**
     * Collects all files that belong into the full export zip.
     * The main database, the file database and the tox save file are
     * required. The -shm / -wal side files, the intermediate tox save,
     * the extra preference XML files and the outgoing file-transfer
     * directory are optional: they are only added when they exist.
     */
    private static ArrayList<ExportEntry> collect_files_to_export(Context c) throws Exception
    {
        ArrayList<ExportEntry> files = new ArrayList<>();

        String dbs_dir = c.getDir("dbs", Context.MODE_PRIVATE).getAbsolutePath();
        String vfs_dir = c.getDir("vfs", Context.MODE_PRIVATE).getAbsolutePath();
        String files_dir = c.getFilesDir().getAbsolutePath();

        // required files
        files.add(new ExportEntry(new File(dbs_dir + "/" + MAIN_DB_NAME), MAIN_DB_NAME));
        files.add(new ExportEntry(new File(vfs_dir + "/" + MAIN_VFS_NAME), MAIN_VFS_NAME));
        files.add(new ExportEntry(new File(files_dir + "/" + "savedata.tox"), "savedata.tox"));

        // optional files (only added when they exist)
        File[] optional = new File[]
        {
            new File(dbs_dir + "/" + MAIN_DB_NAME + DB_SHM_EXT),
            new File(dbs_dir + "/" + MAIN_DB_NAME + DB_WAL_EXT),
            new File(vfs_dir + "/" + MAIN_VFS_NAME + DB_SHM_EXT),
            new File(vfs_dir + "/" + MAIN_VFS_NAME + DB_WAL_EXT),
            new File(files_dir + "/" + "savedata.tox.mid.save")
        };
        for (File f : optional)
        {
            if (f.exists())
            {
                files.add(new ExportEntry(f, f.getName()));
            }
        }

        // Optional SharedPreferences XML files. They live in the app's
        // shared_prefs directory, next to the default preferences file.
        try
        {
            File app_data_dir = c.getFilesDir().getParentFile();
            if (app_data_dir != null)
            {
                File shared_prefs_dir = new File(app_data_dir, FULL_EXPORT_SHARED_PREFS_DIR_NAME);
                File emoji_recent_prefs = new File(shared_prefs_dir, FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME);
                File lingver_prefs = new File(shared_prefs_dir, FULL_EXPORT_PREF_LINGVER_FILENAME);

                if (emoji_recent_prefs.exists())
                {
                    files.add(new ExportEntry(emoji_recent_prefs, FULL_EXPORT_PREF_EMOJI_RECENT_FILENAME));
                }
                if (lingver_prefs.exists())
                {
                    files.add(new ExportEntry(lingver_prefs, FULL_EXPORT_PREF_LINGVER_FILENAME));
                }
            }
        }
        catch (Exception e)
        {
            // These files are optional. If they cannot be located, the
            // export still contains all required data.
            e.printStackTrace();
        }

        // Optional outgoing file-transfer directory. This can be many GiB,
        // so only File objects are collected here; the bytes are streamed
        // later, one file at a time.
        try
        {
            File external_files_dir = c.getExternalFilesDir(null);
            if (external_files_dir != null)
            {
                File outgoing_dir = new File(external_files_dir, FULL_EXPORT_OUTGOING_DIR_NAME);
                if (outgoing_dir.exists() && outgoing_dir.isDirectory())
                {
                    collect_outgoing_files(outgoing_dir, "", files);
                }
            }
        }
        catch (Exception e)
        {
            // Outgoing files are optional. If the directory cannot be read,
            // the export still contains all required data.
            e.printStackTrace();
        }

        // every required file must exist, otherwise the export is pointless
        for (ExportEntry entry : files)
        {
            if (!entry.file.exists())
            {
                throw new Exception("required file is missing: " + entry.file.getName());
            }
        }

        return files;
    }

    /**
     * Recursively collects regular files below the outgoing directory.
     * The zip entry name is "outgoing/" plus the relative path, so the
     * import side can restore nested directories safely.
     */
    private static void collect_outgoing_files(File dir, String relative_prefix,
                                               ArrayList<ExportEntry> files) throws Exception
    {
        File[] children = dir.listFiles();
        if (children == null)
        {
            return;
        }

        for (File child : children)
        {
            if (child.isDirectory())
            {
                collect_outgoing_files(child, relative_prefix + child.getName() + "/", files);
            }
            else if (child.isFile())
            {
                String name_in_zip = FULL_EXPORT_OUTGOING_ENTRY_PREFIX + relative_prefix + child.getName();
                files.add(new ExportEntry(child, name_in_zip));
            }
        }
    }

    /**
     * Builds the settings json as a string (held in memory, it is small).
     *
     * It starts from the default value of every known setting and then
     * overlays the actual stored preferences. This way settings that the
     * user never changed are still exported with their default value.
     * Any extra stored preference is exported too.
     */
    private static String build_settings_json(Context c)
    {
        // start with all defaults, then overlay the real stored values
        Map<String, Object> effective_settings = new LinkedHashMap<>(HelperSettingsBackup.SETTING_DEFAULTS);
        Map<String, ?> stored_settings = PreferenceManager.getDefaultSharedPreferences(c).getAll();
        for (Map.Entry<String, ?> entry : stored_settings.entrySet())
        {
            effective_settings.put(entry.getKey(), entry.getValue());
        }

        JsonObject root = new JsonObject();
        root.addProperty("trifa_full_export_version", FULL_EXPORT_SETTINGS_FORMAT_VERSION);

        JsonArray entries = new JsonArray();
        for (Map.Entry<String, Object> entry : effective_settings.entrySet())
        {
            Object value = entry.getValue();
            JsonObject json_entry = new JsonObject();
            json_entry.addProperty("key", entry.getKey());

            if (value instanceof Boolean)
            {
                json_entry.addProperty("type", "boolean");
                json_entry.addProperty("value", ((Boolean) value).booleanValue());
            }
            else if (value instanceof Integer)
            {
                json_entry.addProperty("type", "int");
                json_entry.addProperty("value", ((Integer) value).intValue());
            }
            else if (value instanceof Long)
            {
                json_entry.addProperty("type", "long");
                json_entry.addProperty("value", ((Long) value).longValue());
            }
            else if (value instanceof Float)
            {
                json_entry.addProperty("type", "float");
                json_entry.addProperty("value", ((Float) value).floatValue());
            }
            else if (value instanceof String)
            {
                json_entry.addProperty("type", "string");
                json_entry.addProperty("value", (String) value);
            }
            else if (value instanceof Set)
            {
                json_entry.addProperty("type", "stringset");
                JsonArray values = new JsonArray();
                for (Object item : (Set<?>) value)
                {
                    if (item instanceof String)
                    {
                        values.add((String) item);
                    }
                }
                json_entry.add("value", values);
            }
            else
            {
                // unknown value type -> skip this setting
                continue;
            }

            entries.add(json_entry);
        }
        root.add("settings", entries);

        return new Gson().toJson(root);
    }

    /**
     * Creates the notification channel for the full export (Android 8+).
     * Low importance: no sound, no vibration, but it shows in the status bar.
     */
    private static void ensure_notification_channel(Context c)
    {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O)
        {
            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                NotificationChannel channel = new NotificationChannel(FULL_EXPORT_NOTIFICATION_CHANNEL_ID,
                                                                      c.getString(R.string.full_export_notification_channel),
                                                                      NotificationManager.IMPORTANCE_LOW);
                nm.createNotificationChannel(channel);
            }
        }
    }

    /**
     * The ongoing notification shown while the export is running.
     * It can not be swiped away, so the user always sees that an export
     * is in progress and that tox is stopped until it finishes.
     */
    private static void show_ongoing_notification(Context c)
    {
        try
        {
            ensure_notification_channel(c);
            Notification notification = new NotificationCompat.Builder(c, FULL_EXPORT_NOTIFICATION_CHANNEL_ID)
                    .setSmallIcon(R.drawable.circle_manuallyoffline_notification)
                    .setContentTitle(c.getString(R.string.full_export_notification_running_title))
                    .setContentText(c.getString(R.string.full_export_notification_preparing_text))
                    .setStyle(new NotificationCompat.BigTextStyle()
                            .bigText(c.getString(R.string.full_export_notification_preparing_text)))
                    .setOngoing(true)
                    .setOnlyAlertOnce(true)
                    .setProgress(0, 0, true)
                    .build();
            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                nm.notify(FULL_EXPORT_NOTIFICATION_ID, notification);
            }
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }
    }

    /**
     * Updates the ongoing export notification with an indeterminate progress bar.
     */
    private static void update_ongoing_notification(Context c, String text)
    {
        update_ongoing_notification(c, text, -1);
    }

    /**
     * Updates the ongoing export notification.
     *
     * @param progress_percent 0..100 for a determinate progress bar,
     *                         or -1 for an indeterminate progress bar
     */
    private static void update_ongoing_notification(Context c, String text, int progress_percent)
    {
        try
        {
            NotificationCompat.Builder builder = new NotificationCompat.Builder(c, FULL_EXPORT_NOTIFICATION_CHANNEL_ID)
                    .setSmallIcon(R.drawable.circle_manuallyoffline_notification)
                    .setContentTitle(c.getString(R.string.full_export_notification_running_title))
                    .setContentText(text)
                    .setStyle(new NotificationCompat.BigTextStyle().bigText(text))
                    .setOngoing(true)
                    .setOnlyAlertOnce(true);

            if (progress_percent >= 0)
            {
                builder.setProgress(100, progress_percent, false);
            }
            else
            {
                builder.setProgress(0, 0, true);
            }

            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                nm.notify(FULL_EXPORT_NOTIFICATION_ID, builder.build());
            }
        }
        catch (Exception e)
        {
            // A notification problem must never stop the export itself.
            e.printStackTrace();
        }
    }

    /**
     * Removes the ongoing "export running" notification.
     */
    private static void cancel_ongoing_notification(Context c)
    {
        try
        {
            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                nm.cancel(FULL_EXPORT_NOTIFICATION_ID);
            }
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }
    }

    /**
     * Success notification. It tells the user where the zip was saved.
     * Clicking it opens a file manager in the export folder.
     */
    private static void show_success_notification(Activity activity, DocumentExporter exporter, Uri zip_uri)
    {
        try
        {
            // find a human readable name for the selected export folder
            String location = "";
            try
            {
                Uri tree_uri = exporter.getTreeUri();
                if (tree_uri != null)
                {
                    DocumentFile dir = DocumentFile.fromTreeUri(activity, tree_uri);
                    if (dir != null && dir.getName() != null)
                    {
                        location = dir.getName();
                    }
                }
            }
            catch (Exception ignored)
            {
            }
            if (location.isEmpty() && zip_uri != null)
            {
                location = zip_uri.toString();
            }

            // clicking the notification opens a file manager in the
            // directory where the zip file was saved
            PendingIntent open_folder_intent = null;
            try
            {
                Uri tree_uri = exporter.getTreeUri();
                if (tree_uri != null)
                {
                    Uri dir_uri = DocumentsContract.buildDocumentUriUsingTree(tree_uri,
                                                                              DocumentsContract.getTreeDocumentId(tree_uri));
                    Intent intent = new Intent(Intent.ACTION_VIEW);
                    intent.setDataAndType(dir_uri, DocumentsContract.Document.MIME_TYPE_DIR);
                    intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
                    open_folder_intent = PendingIntent.getActivity(activity, 0, intent,
                                                                   PendingIntent.FLAG_IMMUTABLE |
                                                                   PendingIntent.FLAG_UPDATE_CURRENT);
                }
            }
            catch (Exception e)
            {
                e.printStackTrace();
            }

            NotificationCompat.Builder builder = new NotificationCompat.Builder(activity, FULL_EXPORT_NOTIFICATION_CHANNEL_ID)
                    .setSmallIcon(R.drawable.circle_green_notification)
                    .setContentTitle(activity.getString(R.string.full_export_notification_success_title))
                    .setContentText(activity.getString(R.string.full_export_notification_success_text, location))
                    .setStyle(new NotificationCompat.BigTextStyle()
                            .bigText(activity.getString(R.string.full_export_notification_success_text, location)))
                    .setAutoCancel(true);
            if (open_folder_intent != null)
            {
                builder.setContentIntent(open_folder_intent);
            }

            NotificationManager nm = (NotificationManager) activity.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                nm.notify(FULL_EXPORT_RESULT_NOTIFICATION_ID, builder.build());
            }
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }
    }

    /**
     * Error notification: the export failed (for example because the disk
     * ran full). The partial file has already been deleted at this point.
     */
    private static void show_error_notification(Context c, String error_text)
    {
        try
        {
            ensure_notification_channel(c);
            Notification notification = new NotificationCompat.Builder(c, FULL_EXPORT_NOTIFICATION_CHANNEL_ID)
                    .setSmallIcon(R.drawable.circle_red_notification)
                    .setContentTitle(c.getString(R.string.full_export_notification_error_title))
                    .setContentText(c.getString(R.string.full_export_notification_error_text, error_text))
                    .setStyle(new NotificationCompat.BigTextStyle()
                            .bigText(c.getString(R.string.full_export_notification_error_text, error_text)))
                    .setAutoCancel(true)
                    .build();
            NotificationManager nm = (NotificationManager) c.getSystemService(Context.NOTIFICATION_SERVICE);
            if (nm != null)
            {
                nm.notify(FULL_EXPORT_RESULT_NOTIFICATION_ID, notification);
            }
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }
    }
}
