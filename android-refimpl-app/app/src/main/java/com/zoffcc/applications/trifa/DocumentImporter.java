package com.zoffcc.applications.trifa;

import android.app.Activity;
import android.content.Intent;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.OutputStream;

/**
 * Reusable helper class for importing files using the Android Storage Access Framework (SAF).
 * Handles file selection and copying the contents to a specified internal destination path.
 */
public class DocumentImporter {
    private final Activity activity;
    private final int requestCode;

    private boolean pendingAction = false;
    private String pendingDestPath = null;
    private String pendingDestFileName = null;
    private ImportCallback pendingCallback = null;
    private UriPickCallback pendingUriCallback = null;

    private final Handler mainHandler = new Handler(Looper.getMainLooper());

    public interface ImportCallback {
        void onSuccess();
        void onError(String message);
    }

    // Callback for pickFileUri: delivers the picked Uri without copying the file.
    public interface UriPickCallback
    {
        void onUriPicked(Uri uri);
        void onError(String message);
    }

    /**
     * @param activity    The calling Activity (needed for startActivityForResult and ContentResolver)
     * @param requestCode The request code to use for the SAF file picker Intent
     */
    public DocumentImporter(Activity activity, int requestCode) {
        this.activity = activity;
        this.requestCode = requestCode;
    }

    /**
     * Launches the file picker to select a file for import.
     *
     * @param destPath      The internal directory path where the file should be saved.
     * @param destFileName  The filename to use when saving the imported file.
     * @param mimeType      The MIME type to filter the file picker (e.g., "application/octet-stream" or "" or null for any file type)
     * @param callback      The callback to notify of success or failure.
     */
    public void importFile(String destPath, String destFileName, String mimeType, ImportCallback callback) {
        pendingAction = true;
        pendingDestPath = destPath;
        pendingDestFileName = destFileName;
        pendingCallback = callback;

        try {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            // Fallback to all files if mimeType is null or empty
            intent.setType((mimeType != null && !mimeType.isEmpty()) ? mimeType : "*/*");
            activity.startActivityForResult(intent, requestCode);
        } catch (Exception e) {
            pendingAction = false;
            if (pendingCallback != null) {
                pendingCallback.onError("Could not open file picker: " + e.getMessage());
            }
            pendingCallback = null;
        }
    }

    /**
     * Launches the file picker and delivers the selected Uri directly,
     * WITHOUT copying the file to internal storage. Used by the full
     * import, which streams the zip straight from the selected Uri so a
     * multi-gigabyte zip is never copied to a temporary file.
     *
     * @param mimeType The MIME type to filter the file picker (or null/empty for any file)
     * @param callback The callback to notify with the picked Uri or an error
     */
    public void pickFileUri(String mimeType, UriPickCallback callback)
    {
        FullImportLog.info("DocumentImporter.pickFileUri begin: importer=" + FullImportLog.object_id(this) +
                           " activity=" + FullImportLog.describe_activity(activity) +
                           " request_code=" + requestCode +
                           " mime_type=" + mimeType +
                           " callback=" + FullImportLog.object_id(callback) +
                           " previous_uri_callback=" + FullImportLog.object_id(pendingUriCallback) +
                           " pending_copy_action=" + pendingAction);

        pendingUriCallback = callback;
        try
        {
            Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
            intent.addCategory(Intent.CATEGORY_OPENABLE);
            intent.setType((mimeType != null && !mimeType.isEmpty()) ? mimeType : "*/*");

            FullImportLog.info("DocumentImporter.pickFileUri launching picker: request_code=" + requestCode +
                               " intent_type=" + intent.getType());
            activity.startActivityForResult(intent, requestCode);
            FullImportLog.info("DocumentImporter.pickFileUri startActivityForResult returned: request_code=" +
                               requestCode);
        }
        catch (Exception e)
        {
            FullImportLog.error("DocumentImporter.pickFileUri failed: request_code=" + requestCode, e);
            pendingUriCallback = null;
            if (callback != null)
            {
                callback.onError("Could not open file picker: " + e.getMessage());
            }
            else
            {
                FullImportLog.warn("DocumentImporter.pickFileUri failed and callback is null");
            }
        }
    }

    /**
     * Call this from your Activity's onActivityResult.
     * @return true if the request code matched and was handled by this importer.
     */
    public boolean handleActivityResult(int requestCode, int resultCode, Intent data) {
        FullImportLog.info("DocumentImporter.handleActivityResult: importer=" + FullImportLog.object_id(this) +
                           " activity=" + FullImportLog.describe_activity(activity) +
                           " request_code=" + requestCode +
                           " expected_request_code=" + this.requestCode +
                           " result_code=" + resultCode +
                           " data_present=" + (data != null) +
                           " intent_flags=" + (data == null ? "null" : "0x" + Integer.toHexString(data.getFlags())) +
                           " uri_callback=" + FullImportLog.object_id(pendingUriCallback) +
                           " pending_copy_action=" + pendingAction);

        if (requestCode != this.requestCode)
        {
            FullImportLog.info("DocumentImporter.handleActivityResult request code mismatch");
            return false;
        }

        // URI-only pick path (full import): deliver the picked Uri as-is,
        // the file is NOT copied anywhere.
        if (pendingUriCallback != null)
        {
            final UriPickCallback callback = pendingUriCallback;
            pendingUriCallback = null;
            if (resultCode != Activity.RESULT_OK || data == null || data.getData() == null)
            {
                FullImportLog.warn("DocumentImporter URI pick cancelled or invalid: result_code=" + resultCode +
                                   " data_present=" + (data != null) +
                                   " uri_present=" + (data != null && data.getData() != null));

                boolean posted = mainHandler.post(new Runnable()
                {
                    @Override
                    public void run()
                    {
                        FullImportLog.info("DocumentImporter invoking onError callback: callback=" +
                                           FullImportLog.object_id(callback));
                        try
                        {
                            callback.onError("File selection cancelled");
                        }
                        catch (RuntimeException e)
                        {
                            FullImportLog.error("DocumentImporter onError callback threw", e);
                            throw e;
                        }
                    }
                });
                FullImportLog.info("DocumentImporter onError callback posted=" + posted);
            }
            else
            {
                final Uri picked_uri = data.getData();
                FullImportLog.info("DocumentImporter URI pick succeeded: zip_uri=" +
                                   FullImportLog.describe_uri(picked_uri));

                boolean posted = mainHandler.post(new Runnable()
                {
                    @Override
                    public void run()
                    {
                        FullImportLog.info("DocumentImporter invoking onUriPicked callback: callback=" +
                                           FullImportLog.object_id(callback) +
                                           " zip_uri=" + FullImportLog.describe_uri(picked_uri));
                        try
                        {
                            callback.onUriPicked(picked_uri);
                        }
                        catch (RuntimeException e)
                        {
                            FullImportLog.error("DocumentImporter onUriPicked callback threw", e);
                            throw e;
                        }
                    }
                });
                FullImportLog.info("DocumentImporter onUriPicked callback posted=" + posted);
            }
            return true;
        }

        if (!pendingAction)
        {
            FullImportLog.warn("DocumentImporter.handleActivityResult has no pending URI callback and no pending copy action");
            return false;
        }

        if (resultCode != Activity.RESULT_OK || data == null) {
            pendingAction = false;
            if (pendingCallback != null) {
                pendingCallback.onError("File selection cancelled");
            }
            pendingCallback = null;
            return true;
        }

        final Uri pickedUri = data.getData();
        if (pickedUri == null) {
            pendingAction = false;
            if (pendingCallback != null) {
                pendingCallback.onError("Invalid file selected");
            }
            pendingCallback = null;
            return true;
        }

        // Capture variables for the background thread
        final String finalDestPath = pendingDestPath;
        final String finalDestFileName = pendingDestFileName;
        final ImportCallback finalCallback = pendingCallback;

        // Reset pending state immediately to prevent memory leaks
        pendingAction = false;
        pendingDestPath = null;
        pendingDestFileName = null;
        pendingCallback = null;

        // Perform the file copy on a background thread to avoid ANRs
        new Thread(new Runnable() {
            @Override
            public void run() {
                InputStream in = null;
                OutputStream out = null;
                try {
                    // Ensure destination directory exists
                    File destDir = new File(finalDestPath);
                    if (!destDir.exists()) {
                        destDir.mkdirs();
                    }

                    File destFile = new File(destDir, finalDestFileName);

                    in = activity.getContentResolver().openInputStream(pickedUri);
                    if (in == null) {
                        throw new Exception("Could not open input stream from selected file");
                    }

                    out = new FileOutputStream(destFile);

                    byte[] buffer = new byte[8192];
                    int bytesRead;
                    while ((bytesRead = in.read(buffer)) != -1) {
                        out.write(buffer, 0, bytesRead);
                    }
                    out.flush();

                    // Success
                    if (finalCallback != null) {
                        mainHandler.post(new Runnable() {
                            @Override
                            public void run() {
                                finalCallback.onSuccess();
                            }
                        });
                    }
                } catch (final Exception e) {
                    e.printStackTrace();
                    if (finalCallback != null) {
                        mainHandler.post(new Runnable() {
                            @Override
                            public void run() {
                                finalCallback.onError("Import failed: " + e.getMessage());
                            }
                        });
                    }
                } finally {
                    // Ensure streams are closed even if an exception occurs
                    if (in != null) {
                        try { in.close(); } catch (Exception ignored) {}
                    }
                    if (out != null) {
                        try { out.close(); } catch (Exception ignored) {}
                    }
                }
            }
        }).start();

        return true;
    }
}
