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

import android.annotation.SuppressLint;
import android.app.Activity;
import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.app.ProgressDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.database.Cursor;
import android.media.AudioManager;
import android.media.MediaPlayer;
import android.media.Ringtone;
import android.media.RingtoneManager;
import android.net.SSLCertificateSocketFactory;
import android.net.Uri;
import android.os.AsyncTask;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.util.Log;
import android.view.View;
import android.text.InputType;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

import com.google.gson.Gson;
import com.yariksoffice.lingver.Lingver;
import com.zoffcc.applications.sorm.ConferenceDB;
import com.zoffcc.applications.sorm.ConferenceMessage;
import com.zoffcc.applications.sorm.FriendList;
import com.zoffcc.applications.sorm.Message;
import com.zoffcc.applications.sorm.OrmaDatabase;

import org.apache.http.conn.ssl.AllowAllHostnameVerifier;

import java.io.BufferedReader;
import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.InputStreamReader;
import java.io.OutputStream;
import java.io.PrintWriter;
import java.net.HttpURLConnection;
import java.net.URLEncoder;
import java.nio.charset.StandardCharsets;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.Iterator;
import java.util.List;
import java.util.Locale;
import java.util.concurrent.TimeUnit;
import java.util.zip.GZIPInputStream;

import javax.net.ssl.HttpsURLConnection;
import javax.net.ssl.SSLContext;
import javax.net.ssl.TrustManager;
import javax.net.ssl.X509TrustManager;

import androidx.annotation.NonNull;
import androidx.appcompat.app.AlertDialog;
import androidx.appcompat.app.AppCompatActivity;
import androidx.appcompat.widget.Toolbar;
import info.guardianproject.netcipher.client.StrongBuilder;
import info.guardianproject.netcipher.client.StrongOkHttpClientBuilder2;
import okhttp3.Interceptor;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.Response;

import static com.zoffcc.applications.trifa.BootstrapNodeEntryDB.insert_default_tcprelay_nodes_into_db;
import static com.zoffcc.applications.trifa.BootstrapNodeEntryDB.insert_default_udp_nodes_into_db;
import static com.zoffcc.applications.trifa.HelperGeneric.delete_vfs_file;
import static com.zoffcc.applications.trifa.HelperGeneric.display_toast;
import static com.zoffcc.applications.trifa.HelperGeneric.dp2px;
import static com.zoffcc.applications.trifa.HelperGeneric.get_trifa_build_str;
import static com.zoffcc.applications.trifa.HelperGeneric.import_toxsave_file_unsecure;
import static com.zoffcc.applications.trifa.HelperGeneric.long_date_time_format_for_filename;
import static com.zoffcc.applications.trifa.HelperGeneric.touch;
import static com.zoffcc.applications.trifa.IOBrowser.getFilesInDir;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_DB_NAME;
import static com.zoffcc.applications.trifa.MainActivity.MAIN_VFS_NAME;
import static com.zoffcc.applications.trifa.MainActivity.PREF__DB_secrect_key;
import static com.zoffcc.applications.trifa.MainActivity.PREF__orbot_enabled;
import static com.zoffcc.applications.trifa.MainActivity.PREF__trust_all_webcerts;
import static com.zoffcc.applications.trifa.MainActivity.SD_CARD_ENC_CHATS_EXPORT_DIR;
import static com.zoffcc.applications.trifa.MainActivity.SD_CARD_ENC_FILES_EXPORT_DIR;
import static com.zoffcc.applications.trifa.MainActivity.SD_CARD_FILES_EXPORT_DIR;
import static com.zoffcc.applications.trifa.MainActivity.SelectLanguageActivity_ID;
import static com.zoffcc.applications.trifa.MainActivity.context_s;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_frame_played;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_pkt_incoming;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_buf01;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_buf02;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_buf03;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_buf04;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_buf05;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_buf06;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_buf_count_max;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_factor;
import static com.zoffcc.applications.trifa.MainActivity.debug__audio_play_iter;
import static com.zoffcc.applications.trifa.MainActivity.export_savedata_file_unsecure;
import static com.zoffcc.applications.trifa.MainActivity.libavutil_version;
import static com.zoffcc.applications.trifa.MainActivity.libopus_version;
import static com.zoffcc.applications.trifa.MainActivity.libsodium_version;
import static com.zoffcc.applications.trifa.MainActivity.libvpx_version;
import static com.zoffcc.applications.trifa.TRIFAGlobals.GENERIC_TOR_USERAGENT;
import static com.zoffcc.applications.trifa.TRIFAGlobals.TOX_NODELIST_URL;
import static com.zoffcc.applications.trifa.TRIFAGlobals.TRIFA_GITHUB_NEW_ISSUE_URL;
import static com.zoffcc.applications.trifa.ToxVars.TOX_CONFERENCE_TYPE.TOX_CONFERENCE_TYPE_TEXT;
import static com.zoffcc.applications.trifa.TrifaSetPatternActivity.filter_out_specials_from_filepath_stricter;
import static com.zoffcc.applications.trifa.TrifaToxService.orma;
import static com.zoffcc.applications.trifa.TrifaToxService.vfs;

public class MaintenanceActivity extends AppCompatActivity implements StrongBuilder.Callback<OkHttpClient>
{
    private static final String TAG = "trifa.MaintActy";

    Button button_clear_glide_cache;
    Button button_set_app_language;
    Button button_sql_vacuum;
    Button button_sql_analyze;
    Button button_convert_outgoing_paths;
    Button button_fav_emoji_reset;
    Button button_avatar_icons_delete;
    Button button_update_nodelist;
    Button button_reset_nodelist;
    Button button_test_notification;
    Button button_test_ringtone;
    Button button_iobrowser_start;
    Button button_netprofiler_start;
    Button button_audio_roundtrip_test_start;
    Button button_export_savedata;
    Button button_export_encrypted_files;
    Button button_export_encrypted_chats;
    Button button_import_savedata;
    Button button_full_export;
    Button button_full_import;
    Button button_report_issue;
    Button reveal_passwords;
    Button share_crash_report;

    Boolean button_test_ringtone_start = true;
    MediaPlayer mMediaPlayer = null;

    TextView text_sqlstats = null;
    TextView debug_output = null;

    Handler maint_handler_s = null;

    // ----------------------------------------------------
    // TODO: this is copied over from:
    //       https://github.com/vanniktech/Emoji/blob/master/emoji/src/main/java/com/vanniktech/emoji/RecentEmojiManager.java
    //
    private static final String PREFERENCE_NAME = "emoji-recent-manager";
    // private static final String TIME_DELIMITER = ";";
    // private static final String EMOJI_DELIMITER = "~";
    private static final String RECENT_EMOJIS = "recent-emojis";
    //
    // ----------------------------------------------------

    private static final int REQUEST_CODE_SAVEDATA_EXPORT = 4501;
    private static final int REQUEST_CODE_SAVEDATA_IMPORT = 4572;
    private static final int REQUEST_CODE_FULL_EXPORT = 4503;
    private static final int REQUEST_CODE_FULL_IMPORT = 4573;
    private static final String PREFS_KEY_SAVEDATA_EXPORT = "savedata_export_dir";
    private static final String PREFS_KEY_FULL_EXPORT = "full_export_dir";

    // Hold the active exporter instance so onActivityResult can forward the result to it
    @SuppressLint("StaticFieldLeak")
    private static DocumentExporter exporter = null;

    @SuppressLint("StaticFieldLeak")
    private static DocumentImporter importer = null;

    // exporter instance for the "full export" button, so onActivityResult
    // can forward the folder picker result to it
    @SuppressLint("StaticFieldLeak")
    private static DocumentExporter full_export_exporter = null;

    // importer instance for the "full import" button, so onActivityResult
    // can forward the file picker result to it
    @SuppressLint("StaticFieldLeak")
    private static DocumentImporter full_import_importer = null;

    @SuppressLint("SetTextI18n")
    @Override
    protected void onCreate(Bundle savedInstanceState)
    {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_maintenance);

        FullImportLog.info("MaintenanceActivity.onCreate: activity=" + FullImportLog.describe_activity(this) +
                           " saved_instance_state_present=" + (savedInstanceState != null) +
                           " full_import_importer=" + FullImportLog.object_id(full_import_importer));

        button_clear_glide_cache = (Button) findViewById(R.id.button_clear_glide_cache);
        button_set_app_language = (Button) findViewById(R.id.button_set_app_language);
        button_sql_vacuum = (Button) findViewById(R.id.button_sql_vacuum);
        button_sql_analyze = (Button) findViewById(R.id.button_sql_analyze);
        button_convert_outgoing_paths = (Button) findViewById(R.id.button_convert_outgoing_paths);
        button_fav_emoji_reset = (Button) findViewById(R.id.button_fav_emoji_reset);
        button_avatar_icons_delete = (Button) findViewById(R.id.button_avatar_icons_delete);
        button_update_nodelist = (Button) findViewById(R.id.button_update_nodelist);
        button_reset_nodelist = (Button) findViewById(R.id.button_reset_nodelist);
        button_test_notification = (Button) findViewById(R.id.button_test_notification);
        button_test_ringtone = (Button) findViewById(R.id.button_test_ringtone);
        button_netprofiler_start = (Button) findViewById(R.id.button_netprofiler_start);
        button_iobrowser_start = (Button) findViewById(R.id.button_iobrowser_start);
        button_audio_roundtrip_test_start = (Button) findViewById(R.id.button_audio_roundtrip_test_start);
        button_export_savedata = (Button) findViewById(R.id.button_export_savedata);
        button_export_encrypted_files = (Button) findViewById(R.id.button_export_encrypted_files);
        button_export_encrypted_chats = (Button) findViewById(R.id.button_export_encrypted_chats);
        button_import_savedata = (Button) findViewById(R.id.button_import_savedata);
        button_full_export = (Button) findViewById(R.id.button_full_export);
        button_full_import = (Button) findViewById(R.id.button_full_import);
        button_report_issue = (Button) findViewById(R.id.button_report_issue);
        reveal_passwords = (Button) findViewById(R.id.reveal_passwords);
        share_crash_report = (Button) findViewById(R.id.share_crash_report);
        text_sqlstats = (TextView) findViewById(R.id.text_sqlstats);
        debug_output = (TextView) findViewById(R.id.debug_output);

        Toolbar toolbar = (Toolbar) findViewById(R.id.toolbar);
        setSupportActionBar(toolbar);

        button_iobrowser_start.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    Intent intent = new Intent(getBaseContext(), IOBrowser.class);
                    startActivity(intent);
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_netprofiler_start.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    Intent intent = new Intent(v.getContext(), NetProfiler.class);
                    startActivity(intent);
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_audio_roundtrip_test_start.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    Intent intent = new Intent(getBaseContext(), AudioRoundtripActivity.class);
                    startActivity(intent);
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_set_app_language.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    Intent intent = new Intent(getBaseContext(), SelectLanguageActivity.class);
                    startActivityForResult(intent, SelectLanguageActivity_ID);
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_clear_glide_cache.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    HelperGeneric.clearCache_s();
                    // Toast.makeText(v.getContext(), "cleared Glide Cache", Toast.LENGTH_SHORT).show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_sql_vacuum.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    final Thread t2 = new Thread()
                    {
                        @Override
                        public void run()
                        {
                            try
                            {
                                Log.i(TAG, "VACUUM:start");
                                orma.run_multi_sql("VACUUM");
                                Log.i(TAG, "VACUUM:ready");
                            }
                            catch (Exception e2)
                            {
                                e2.printStackTrace();
                                Log.i(TAG, "VACUUM:EE:" + e2.getMessage());
                            }
                        }
                    };
                    t2.start();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_sql_analyze.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    final Thread t2 = new Thread()
                    {
                        @Override
                        public void run()
                        {
                            try
                            {
                                Log.i(TAG, "ANALYZE:start");
                                orma.run_multi_sql("ANALYZE");
                                Log.i(TAG, "ANALYZE:ready");
                            }
                            catch (Exception e2)
                            {
                                e2.printStackTrace();
                                Log.i(TAG, "ANALYZE:EE:" + e2.getMessage());
                            }
                        }
                    };
                    t2.start();

                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_convert_outgoing_paths.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    confirm_convert_outgoing_paths();
                }
                catch (Exception e)
                {
                    Log.e(TAG, "convert outgoing paths button failed", e);
                }
            }
        });

        button_fav_emoji_reset.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    getSharedPreferences(PREFERENCE_NAME, Context.MODE_PRIVATE).
                            edit().putString(RECENT_EMOJIS, "").commit();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });


        button_avatar_icons_delete.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    Iterator it = orma.selectFromFriendList().toList().iterator();
                    while (it.hasNext())
                    {
                        FriendList f = (FriendList) it.next();
                        if ((f.avatar_pathname != null) && (f.avatar_filename != null))
                        {
                            delete_vfs_file(f.avatar_pathname, f.avatar_filename);
                        }
                    }
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_update_nodelist.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                Log.i(TAG, "StrongOkHttpClientBuilder:001");
                try
                {
                    if (PREF__orbot_enabled)
                    {
                        Log.i(TAG, "StrongOkHttpClientBuilder:002T");
                        StrongOkHttpClientBuilder2 bb = StrongOkHttpClientBuilder2.
                                forMaxSecurity(MaintenanceActivity.this).
                                withTorValidation();
                        bb.build(MaintenanceActivity.this);
                        Log.i(TAG, "StrongOkHttpClientBuilder:003T");
                    }
                    else
                    {
                        /*
                         *
                         * this will trust all CERTS
                         * !!DANGER!! !!DANGER!!
                         */
                        TrustManager[] trustAllCerts = new TrustManager[]{
                                new X509TrustManager() {
                                    @Override
                                    public void checkClientTrusted(java.security.cert.X509Certificate[] chain, String authType) {
                                    }

                                    @Override
                                    public void checkServerTrusted(java.security.cert.X509Certificate[] chain, String authType) {
                                    }

                                    @Override
                                    public java.security.cert.X509Certificate[] getAcceptedIssuers() {
                                        return new java.security.cert.X509Certificate[]{};
                                    }
                                }
                        };
                        SSLContext sslContext = SSLContext.getInstance("SSL");
                        sslContext.init(null, trustAllCerts, new java.security.SecureRandom());
                        /*
                         *
                         * this will trust all CERTS
                         * !!DANGER!! !!DANGER!!
                         */

                        // this is correct call in all cases -------------
                        // this is correct call in all cases -------------
                        OkHttpClient.Builder newBuilder = new OkHttpClient.Builder();
                        // this is correct call in all cases -------------
                        // this is correct call in all cases -------------

                        /*
                         *
                         * this will trust all CERTS
                         * !!DANGER!! !!DANGER!!
                         * to avoid this: java.security.cert.CertPathValidatorException: Trust anchor for certification path not found.
                         * when your android is just too old
                         */
                        if (PREF__trust_all_webcerts)
                        {
                            newBuilder.sslSocketFactory(sslContext.getSocketFactory(), (X509TrustManager) trustAllCerts[0]);
                            newBuilder.hostnameVerifier((hostname, session) -> true);
                        }
                        /*
                         *
                         * this will trust all CERTS
                         * !!DANGER!! !!DANGER!!
                         */

                        Log.i(TAG, "StrongOkHttpClientBuilder:002");
                        onConnected(newBuilder.
                                addNetworkInterceptor(new Interceptor()
                                {
                                    @NonNull
                                    @Override
                                    public Response intercept(@NonNull Chain chain) throws IOException
                                    {
                                        Request request = chain.request();
                                        Request new_request = request.newBuilder().removeHeader("User-Agent").addHeader(
                                                "User-Agent", GENERIC_TOR_USERAGENT).
                                                build();
                                        return chain.proceed(new_request);
                                    }
                                }).
                                connectTimeout(20, TimeUnit.SECONDS).
                                writeTimeout(20, TimeUnit.SECONDS).
                                connectTimeout(20, TimeUnit.SECONDS).
                                build());
                        Log.i(TAG, "StrongOkHttpClientBuilder:003");
                    }
                }
                catch (Exception e)
                {
                    Log.i(TAG, "StrongOkHttpClientBuilder:EE:" + e.getMessage());
                }
            }
        });

        final Context this_context = this;
        final Activity this_activity = this;

        button_export_savedata.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    export_savedata_unsecure(this_activity);
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_report_issue.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    AlertDialog.Builder builder = new AlertDialog.Builder(this_context);
                    builder.setTitle("Report a bug");
                    builder.setMessage(
                            "This will open a webbrowser to github.com and let you report a bug or issue");

                    builder.setPositiveButton("Yes, I want to report a bug", new DialogInterface.OnClickListener()
                    {
                        public void onClick(DialogInterface dialog, int id)
                        {
                            String url = TRIFA_GITHUB_NEW_ISSUE_URL;
                            url = url + "?labels=bug";
                            url = url + "&title=Bug:%20";
                            url = url + "&template=bug.yaml";
                            try
                            {
                                url = url + "&trifa_version=" + URLEncoder.encode(MainActivity.versionName, "UTF-8");
                            }
                            catch (Exception e)
                            {
                                url = url + "&trifa_version=" + "unknown";
                            }

                            try
                            {
                                url = url + "&build=" + URLEncoder.encode(get_trifa_build_str(), "UTF-8");
                            }
                            catch (Exception e)
                            {
                                url = url + "&build=" + "unknown";
                            }

                            // Log.i(TAG, "GITHUB_NEW_ISSUE_URL:" + url);
                            Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
                            v.getContext().startActivity(intent);
                        }
                    });
                    builder.setNegativeButton("Cancel", null);

                    AlertDialog dialog = builder.create();
                    dialog.show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_export_encrypted_files.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    AlertDialog.Builder builder = new AlertDialog.Builder(this_context);
                    builder.setTitle("Export Encrypted Files");
                    builder.setMessage(
                            "Your Encrypted received files will be exported unencrypted to this location:" + "\n\n" +
                            MainActivity.SD_CARD_FILES_EXPORT_DIR + SD_CARD_ENC_FILES_EXPORT_DIR);

                    builder.setPositiveButton("Yes, I want to export", new DialogInterface.OnClickListener()
                    {
                        public void onClick(DialogInterface dialog, int id)
                        {
                            export_encrypted_files_unsecure(this_context);
                            return;
                        }
                    });
                    builder.setNegativeButton("Cancel", null);

                    AlertDialog dialog = builder.create();
                    dialog.show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_export_encrypted_chats.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    AlertDialog.Builder builder = new AlertDialog.Builder(this_context);
                    builder.setTitle("Export Encrypted Chats");
                    builder.setMessage("Your Encrypted Chats will be exported unencrypted to this location:" + "\n\n" +
                                       MainActivity.SD_CARD_FILES_EXPORT_DIR + SD_CARD_ENC_CHATS_EXPORT_DIR);

                    builder.setPositiveButton("Yes, I want to export", new DialogInterface.OnClickListener()
                    {
                        public void onClick(DialogInterface dialog, int id)
                        {
                            export_encrypted_chats_unsecure(this_context);
                            return;
                        }
                    });
                    builder.setNegativeButton("Cancel", null);

                    AlertDialog dialog = builder.create();
                    dialog.show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_full_import.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                FullImportLog.info("button_full_import clicked: activity=" +
                                   FullImportLog.describe_activity(this_activity));

                try
                {
                    AlertDialog.Builder builder = new AlertDialog.Builder(this_context);
                    builder.setIcon(R.drawable.ic_full_import_warning);
                    builder.setTitle(R.string.full_import_confirm_title);
                    builder.setMessage(R.string.full_import_confirm_message);

                    builder.setPositiveButton(R.string.full_import_confirm_ok, new DialogInterface.OnClickListener()
                    {
                        public void onClick(DialogInterface dialog, int id)
                        {
                            FullImportLog.info("first import warning accepted");
                            confirm_full_import_again(this_activity);
                        }
                    });
                    builder.setNegativeButton(R.string.cancel, new DialogInterface.OnClickListener()
                    {
                        public void onClick(DialogInterface dialog, int id)
                        {
                            FullImportLog.info("first import warning cancelled");
                        }
                    });

                    AlertDialog dialog = builder.create();
                    dialog.setOnCancelListener(new DialogInterface.OnCancelListener()
                    {
                        @Override
                        public void onCancel(DialogInterface dialog)
                        {
                            FullImportLog.info("first import warning dialog cancelled");
                        }
                    });
                    dialog.setOnDismissListener(new DialogInterface.OnDismissListener()
                    {
                        @Override
                        public void onDismiss(DialogInterface dialog)
                        {
                            FullImportLog.info("first import warning dialog dismissed");
                        }
                    });
                    dialog.show();
                    FullImportLog.info("first import warning dialog shown");
                }
                catch (Exception e)
                {
                    FullImportLog.error("first import warning dialog failed", e);
                }
            }
        });

        button_full_export.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    AlertDialog.Builder builder = new AlertDialog.Builder(this_context);
                    builder.setTitle(R.string.full_export_confirm_title);
                    builder.setMessage(R.string.full_export_confirm_message);

                    builder.setPositiveButton(R.string.full_export_password_ok, new DialogInterface.OnClickListener()
                    {
                        public void onClick(DialogInterface dialog, int id)
                        {
                            ask_full_export_password(this_activity);
                        }
                    });
                    builder.setNegativeButton(R.string.cancel, null);

                    AlertDialog dialog = builder.create();
                    dialog.show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_import_savedata.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    AlertDialog.Builder builder = new AlertDialog.Builder(this_context);
                    builder.setTitle("Import Tox Savedata");
                    builder.setMessage("Select a Tox Savedata file to import. This will wipe all current data and replace it with the imported save.");

                    builder.setPositiveButton("Select File & Import",
                                              new DialogInterface.OnClickListener()
                                              {
                                                  public void onClick(DialogInterface dialog, int id)
                                                  {
                                                      if (importer == null)
                                                      {
                                                          importer = new DocumentImporter(MaintenanceActivity.this, REQUEST_CODE_SAVEDATA_IMPORT);
                                                      }

                                                      final String destDir = MainActivity.SD_CARD_FILES_EXPORT_DIR;
                                                      final String destFileName = "I_WANT_TO_IMPORT_savedata.tox";

                                                      importer.importFile(destDir, destFileName, "application/octet-stream",
                                                                          new DocumentImporter.ImportCallback()
                                                                          {
                                                                              @Override
                                                                              public void onSuccess()
                                                                              {
                                                                                  // File has been copied to destDir/destFileName via SAF
                                                                                  // Now run the actual import on a background thread
                                                                                  final Thread import_thread = new Thread()
                                                                                  {
                                                                                      @Override
                                                                                      public void run()
                                                                                      {
                                                                                          try
                                                                                          {
                                                                                              import_toxsave_file_unsecure(this_context);
                                                                                          }
                                                                                          catch (Exception ignored)
                                                                                          {
                                                                                          }
                                                                                      }
                                                                                  };
                                                                                  import_thread.start();
                                                                              }

                                                                              @Override
                                                                              public void onError(String message)
                                                                              {
                                                                                  display_toast("Import failed: " + message, false, 800);
                                                                              }
                                                                          });
                                                  }
                                              });
                    builder.setNegativeButton("Cancel", null);

                    // create and show the alert dialog
                    AlertDialog dialog = builder.create();
                    dialog.show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        share_crash_report.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    shareFirstTombstoneData(v.getContext());
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        reveal_passwords.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    AlertDialog.Builder builder = new AlertDialog.Builder(this_context);
                    builder.setTitle("Show Passwords");
                    builder.setMessage("This will show the Database and Tox passwords");

                    builder.setPositiveButton("Yes, I really want to see the passwords in clear text",
                                              new DialogInterface.OnClickListener()
                                              {
                                                  public void onClick(DialogInterface dialog, int id)
                                                  {
                                                      Intent intent = new Intent(v.getContext(), ExportActivity.class);
                                                      intent.putExtra("act", "MaintenanceActivity");
                                                      startActivity(intent);
                                                  }
                                              });
                    builder.setNegativeButton("Cancel", null);

                    // create and show the alert dialog
                    AlertDialog dialog = builder.create();
                    dialog.show();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });

        button_reset_nodelist.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    orma.deleteFromBootstrapNodeEntryDB().execute();
                    insert_default_udp_nodes_into_db();
                    insert_default_tcprelay_nodes_into_db();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        });


        button_test_notification.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                try
                {
                    //play notification sound
                    Uri ringtone_uri = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_NOTIFICATION);
                    Ringtone ringtone = RingtoneManager.getRingtone(getApplicationContext(), ringtone_uri);
                    ringtone.play();

                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }

            }
        });

        button_test_ringtone.setOnClickListener(new View.OnClickListener()
        {
            @Override
            public void onClick(View v)
            {
                if (button_test_ringtone_start == true)
                {
                    button_test_ringtone_start = false;
                    button_test_ringtone.setText("-- stop Ringtone --");

                    try
                    {
                        Uri ringtone_uri = RingtoneManager.getDefaultUri(RingtoneManager.TYPE_RINGTONE);
                        mMediaPlayer = new MediaPlayer();
                        mMediaPlayer.setDataSource(getApplicationContext(), ringtone_uri);
                        final AudioManager audioManager = (AudioManager) getSystemService(Context.AUDIO_SERVICE);
                        if (audioManager.getStreamVolume(AudioManager.STREAM_RING) != 0)
                        {
                            mMediaPlayer.setAudioStreamType(AudioManager.STREAM_RING);
                            mMediaPlayer.setLooping(true);
                            try
                            {
                                mMediaPlayer.prepare();
                            }
                            catch (Exception e1)
                            {
                                e1.printStackTrace();
                            }
                            mMediaPlayer.start();
                        }
                    }
                    catch (Exception e)
                    {
                        e.printStackTrace();
                    }
                }
                else
                {
                    button_test_ringtone_start = true;
                    button_test_ringtone.setText("test Ringtone sound");
                    try
                    {
                        mMediaPlayer.stop();
                    }
                    catch (Exception e)
                    {
                        e.printStackTrace();
                    }

                    try
                    {
                        mMediaPlayer.release();
                    }
                    catch (Exception e)
                    {
                        e.printStackTrace();
                    }
                }
            }
        });

        String debug__sqlite_user_version = "unknown";
        try
        {
            debug__sqlite_user_version = orma.run_query_for_single_result("PRAGMA user_version");
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }
        Log.i(TAG, "DB:user_version=" + debug__sqlite_user_version);

        String debug__sqlite_version = "unknown";
        try
        {
            debug__sqlite_version = orma.run_query_for_single_result("SELECT sqlite_version()");
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String debug__cipher_version = "unknown";
        try
        {
            debug__cipher_version = orma.run_query_for_single_result("PRAGMA cipher_version");
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String debug__cipher_provider = "unknown";
        try
        {
            debug__cipher_provider = orma.run_query_for_single_result("PRAGMA cipher_provider");
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String debug__cipher_provider_version = "unknown";
        try
        {
            debug__cipher_provider_version = orma.run_query_for_single_result("PRAGMA cipher_provider_version");
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        debug_output_clear();
        //
        debug_output_append("--- IOCipher ---");
        debug_output_append("iocipherjni_version=" + vfs.iocipherJNIVersion());
        debug_output_append("iocipher_version=" + vfs.iocipherVersion());
        debug_output_append("sqlfs_version=" + vfs.sqlfsVersion());
        //
        debug_output_append("");
        debug_output_append("--- sorma2 ---");
        debug_output_append("sorma_version=" + OrmaDatabase.getVersion());
        debug_output_append("cipher_version=" + debug__cipher_version);
        debug_output_append("sqlite_version=" + debug__sqlite_version);
        debug_output_append("cipher_provider=" + debug__cipher_provider);
        debug_output_append("cipher_provider_version=" + debug__cipher_provider_version);
        //
        debug_output_append("");
        debug_output_append("--- ToxAV ---");
        debug_output_append("libavutil_version=" + libavutil_version());
        debug_output_append("libopus_version=" + libopus_version());
        debug_output_append("libvpx_version=" + libvpx_version());
        //
        debug_output_append("");
        debug_output_append("--- Tox ---");
        debug_output_append("libsodium_version=" + libsodium_version());
        debug_output_append("JNI_commit=" + MainActivity.getNativeLibGITHASH());
        debug_output_append("c-toxcore_commit=" + MainActivity.getNativeLibTOXGITHASH());
        //
        debug_output_append("");
        debug_output_append("--- Last App Exit ---");
        try
        {
            debug_output_append(getLastExitReasonMessage());
        }
        catch(Exception e)
        {
            debug_output_append("error getting info");
        }
        //
        debug_output_append("");
        debug_output_append("--- other info ---");
        debug_output_append("audio_pkt_incoming=" + debug__audio_pkt_incoming);
        debug_output_append("audio_frame_played=" + debug__audio_frame_played);
        debug_output_append("audio_play_buf_count_max=" + debug__audio_play_buf_count_max);
        debug_output_append("audio_play_buf01=" + debug__audio_play_buf01);
        debug_output_append("audio_play_buf02=" + debug__audio_play_buf02);
        debug_output_append("audio_play_buf03=" + debug__audio_play_buf03);
        debug_output_append("audio_play_buf04=" + debug__audio_play_buf04);
        debug_output_append("audio_play_buf05=" + debug__audio_play_buf05);
        debug_output_append("audio_play_buf06=" + debug__audio_play_buf06);
        debug_output_append("audio_play_factor=" + debug__audio_play_factor);
        debug_output_append("audio_play_iter=" + debug__audio_play_iter);

        String num_msgs = "*ERROR*";
        try
        {
            num_msgs = "" + orma.selectFromMessage().count();
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String num_confmsgs = "*ERROR*";
        try
        {
            num_confmsgs = "" + orma.selectFromConferenceMessage().count();
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String num_groupmsgs = "*ERROR*";
        try
        {
            num_groupmsgs = "" + orma.selectFromGroupMessage().count();
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String num_dbfriends = "*ERROR*";
        try
        {
            num_dbfriends = "" + orma.selectFromFriendList().count();
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String num_dbconfs = "*ERROR*";
        try
        {
            num_dbconfs = "" + orma.selectFromConferenceDB().count();
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String num_dbgroups = "*ERROR*";
        try
        {
            num_dbgroups = "" + orma.selectFromGroupDB().count();
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String vfs_size = "*ERROR*";
        try
        {
            String dbFile = getDir("vfs", MODE_PRIVATE).getAbsolutePath() + "/" + MAIN_VFS_NAME;
            File database_dir = new File(new File(dbFile).getParent());
            vfs_size = files_and_sizes_in_dir(database_dir);

        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        String dbmain_size = "*ERROR*";
        try
        {
            String dbs_path = getDir("dbs", MODE_PRIVATE).getAbsolutePath() + "/" + MAIN_DB_NAME;
            File database_dir = new File(new File(dbs_path).getParent());
            dbmain_size = files_and_sizes_in_dir(database_dir);
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        text_sqlstats.setText("Database:\n" + "Messages: " + num_msgs + "\nConference Messages: " + num_confmsgs +
                              "\nGroup Messages: " + num_groupmsgs + "\nFriends: " + num_dbfriends + "\nConferences: " +
                              num_dbconfs + "\nGroups: " + num_dbgroups + "\n\n" + vfs_size + "\n\n" + dbmain_size);

        maint_handler_s = maint_handler;
    }

    Handler maint_handler = new Handler()
    {
        @Override
        public void handleMessage(android.os.Message msg)
        {
            super.handleMessage(msg);
            int id = msg.what;
        }
    };

    private String getLastExitReasonMessage() {
        // This API requires Android 11 (API 30) or higher
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R) {
            return "Exit diagnosis requires Android 11 or higher.";
        }

        ActivityManager am = (ActivityManager) getSystemService(Context.ACTIVITY_SERVICE);
        if (am == null) {
            return "System service unavailable.";
        }

        // Retrieve only the single most recent exit reason
        List<ApplicationExitInfo> exitList = am.getHistoricalProcessExitReasons(null, 0, 1);

        if (exitList == null || exitList.isEmpty()) {
            return "No previous exit history found.";
        }

        ApplicationExitInfo lastExit = exitList.get(0);
        int reason = lastExit.getReason();
        int status = lastExit.getStatus();
        int importance = lastExit.getImportance();
        String systemDescription = lastExit.getDescription();

        StringBuilder message = new StringBuilder();

        // 1. Map all official Main Reason Codes
        switch (reason) {
            case ApplicationExitInfo.REASON_UNKNOWN:
                message.append("Status: Unknown Reason\n");
                message.append("The process died or was killed for an unmapped or unknown reason.\n");
                break;
            case ApplicationExitInfo.REASON_EXIT_SELF:
                message.append("Status: Intentional Shutdown\n");
                message.append("The app code explicitly requested to close itself (e.g., System.exit()).\n");
                break;
            case ApplicationExitInfo.REASON_CRASH:
                message.append("Status: Application Crash (Java/Kotlin)\n");
                message.append("An unhandled exception in the runtime environment caused the app to close.\n");
                break;
            case ApplicationExitInfo.REASON_CRASH_NATIVE:
                message.append("Status: Native Code Crash\n");
                message.append("The process died because of a crash within native C/C++ libraries.\n");
                break;
            case ApplicationExitInfo.REASON_ANR:
                message.append("Status: Application Not Responding (ANR)\n");
                message.append("The system terminated the app because the main UI thread froze for too long.\n");
                break;
            case ApplicationExitInfo.REASON_INITIALIZATION_FAILURE:
                message.append("Status: Initialization Failure\n");
                message.append("The process failed to initialize properly or timed out while attaching to the system.\n");
                break;
            case ApplicationExitInfo.REASON_LOW_MEMORY:
                message.append("Status: Killed by System (Low Memory)\n");
                message.append("The LMKD (Low Memory Killer Daemon) reclaimed the app to free up device RAM.\n");
                break;
            case ApplicationExitInfo.REASON_EXCESSIVE_RESOURCE_USAGE:
                message.append("Status: Excessive Resource Usage\n");
                message.append("The system terminated the app for consuming too much CPU, battery, or memory background resources.\n");
                break;
            case ApplicationExitInfo.REASON_USER_REQUESTED:
                message.append("Status: Closed by User\n");
                message.append("The app was closed because you swiped it away from recents or forced it to stop.\n");
                break;
            case ApplicationExitInfo.REASON_USER_STOPPED:
                message.append("Status: User Stopped\n");
                message.append("The process was terminated because the user was switched or stopped via system management.\n");
                break;
            case ApplicationExitInfo.REASON_SIGNALED:
                message.append("Status: Terminated by System Signal\n");
                message.append("The process was forcefully terminated via a low-level OS command.\n");
                // Decode specific common Linux signals
                if (status == 9) {
                    message.append("Detail: Process was forced killed via SIGKILL (Signal 9).\n");
                } else if (status == 11) {
                    message.append("Detail: Native Segmentation Fault (SIGSEGV - Signal 11).\n");
                } else {
                    message.append("Detail: Linux OS Signal Code: ").append(status).append("\n");
                }
                break;
            case ApplicationExitInfo.REASON_DEPENDENCY_DIED:
                message.append("Status: Dependency Died\n");
                message.append("The process was killed because an external subsystem or ContentProvider it relied on died.\n");
                break;
            case ApplicationExitInfo.REASON_OTHER:
                message.append("Status: Other Reason\n");
                message.append("The process was killed by the system for specific internal runtime or maintenance optimization rules.\n");
                break;
            case ApplicationExitInfo.REASON_FREEZER:
                message.append("Status: Killed by App Freezer\n");
                message.append("The app received unexpected sync binder transactions or ran amok while in a frozen state.\n");
                break;
            case ApplicationExitInfo.REASON_PACKAGE_STATE_CHANGE:
                message.append("Status: Package State Changed\n");
                message.append("The app process was cleared because the application component was updated, disabled, or changed.\n");
                break;
            case ApplicationExitInfo.REASON_PACKAGE_UPDATED:
                message.append("Status: Package Updated\n");
                message.append("The application process was stopped because a new version of the APK was being installed.\n");
                break;
            default:
                message.append("Status: Unrecognized System Code (").append(reason).append(")\n");
                message.append("Detail: Process ended with status ").append(status).append(".\n");
                break;
        }

        // 2. Add App Process State at time of death
        message.append("\nApp Visibility State: ");
        if (importance == ActivityManager.RunningAppProcessInfo.IMPORTANCE_FOREGROUND) {
            message.append("Foreground (Active on screen)\n");
        } else if (importance == ActivityManager.RunningAppProcessInfo.IMPORTANCE_BACKGROUND) {
            message.append("Background (Running hidden)\n");
        } else if (importance >= ActivityManager.RunningAppProcessInfo.IMPORTANCE_CACHED) {
            message.append("Cached (Suspended memory state)\n");
        } else {
            message.append("Code ").append(importance).append("\n");
        }

        // 3. Append raw truncated System Description if it exists
        if (systemDescription != null && !systemDescription.isEmpty()) {
            message.append("\nSystem Note: ").append(systemDescription).append("\n");
        }

        /*
        // 4. Safely pull full untruncated system logs/traces if applicable
        if (reason == ApplicationExitInfo.REASON_ANR ||
            reason == ApplicationExitInfo.REASON_CRASH ||
            reason == ApplicationExitInfo.REASON_CRASH_NATIVE) {

            try (InputStream inputStream = lastExit.getTraceInputStream()) {
                if (inputStream != null) {
                    BufferedReader reader = new BufferedReader(new InputStreamReader(inputStream));
                    StringBuilder traceBuilder = new StringBuilder();
                    String line;
                    while ((line = reader.readLine()) != null) {
                        traceBuilder.append(line).append("\n");
                    }
                    if (traceBuilder.length() > 0) {
                        message.append("\n--- Untruncated Trace Log ---\n").append(traceBuilder.toString());
                    }
                }
            } catch (Exception e) {
                message.append("\n[Could not parse deeper trace logs: ").append(e.getMessage()).append("]");
            }
        }
        */

        return message.toString();
    }

    public static int getTombstoneCount(Context c) {
        // This API requires Android 11 (API Level 30) or higher
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            ActivityManager activityManager = (ActivityManager) c.getSystemService(Context.ACTIVITY_SERVICE);

            if (activityManager != null) {
                String packageName = c.getPackageName();
                List<ApplicationExitInfo> exitReasons = activityManager.getHistoricalProcessExitReasons(
                        null, 0, 10 // Pull up to 10 entries to scan for tombstones
                );

                int count = 0;
                for (ApplicationExitInfo info : exitReasons) {
                    Log.i(TAG, "" + info.getReason());
                    if (info.getReason() == ApplicationExitInfo.REASON_CRASH_NATIVE) {
                        count++;
                    }
                }
                return count;
            }
            else
            {
                return -2;
            }
        }
        else
        {
            return -1;
        }
    }

    public static String getTombstoneTextData(Context c, int targetTombstoneNumber) {
        // Tombstone stream extraction requires Android 12 (API Level 31) or higher
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            ActivityManager activityManager = (ActivityManager) c.getSystemService(Context.ACTIVITY_SERVICE);

            if (activityManager != null) {
                String packageName = c.getPackageName();
                List<ApplicationExitInfo> exitReasons = activityManager.getHistoricalProcessExitReasons(
                        null, 0, 10
                );

                int currentTombstoneIndex = 0;
                for (ApplicationExitInfo info : exitReasons) {
                    if (info.getReason() == ApplicationExitInfo.REASON_CRASH_NATIVE) {
                        currentTombstoneIndex++;

                        // Match the 1-based index requested by the user
                        if (currentTombstoneIndex == targetTombstoneNumber) {
                            try (InputStream traceStream = info.getTraceInputStream()) {
                                if (traceStream != null) {
                                    // 1. Drain the stream fully into memory once
                                    ByteArrayOutputStream baos = new ByteArrayOutputStream();
                                    byte[] buf = new byte[4096];
                                    int len;
                                    while ((len = traceStream.read(buf)) != -1) {
                                        baos.write(buf, 0, len);
                                    }
                                    byte[] rawTombstoneBytes = baos.toByteArray();

                                    // 2. Decode the crash reason using the new independent helper
                                    String crashReason = TombstoneSignalDecoder.parseCrashReason(new ByteArrayInputStream(rawTombstoneBytes));

                                    // 3. Decode the raw backtrace frames using your current working decoder
                                    String stacktrace = TombstoneDecoder.parseNativeStacktrace(new ByteArrayInputStream(rawTombstoneBytes));

                                    // 4. Combine them cleanly into the final output text block
                                    return "=== NATIVE CRASH DETAILS ===\n" +
                                           crashReason + "\n\n" +
                                           "=== BACKTRACE ===\n" +
                                           stacktrace;
                                }
                            } catch (Exception e) {
                                return "Error reading tombstone stream: " + e.getMessage();
                            }
                            return "Tombstone found, but trace stream data is empty.";
                        }
                    }
                }
                return "Tombstone #" + targetTombstoneNumber + " not found in exit history.";
            }
        }
        return "Tombstone text extraction is only supported on Android 12 (API 31) or higher.";
    }

    public static void shareFirstTombstoneData(Context c) {
        int totalTombstones = getTombstoneCount(c);

        if (totalTombstones > 0) {
            String tombstoneText = getTombstoneTextData(c, 1);

            if (tombstoneText != null) {
                // 1. Truncate the text to a maximum of 150,000 bytes safely
                byte[] rawBytes = tombstoneText.getBytes(StandardCharsets.UTF_8);
                final int MAX_BYTES = 150000;

                if (rawBytes.length > MAX_BYTES) {
                    // Construct a new string using only the first 150,000 bytes
                    tombstoneText = new String(rawBytes, 0, MAX_BYTES, StandardCharsets.UTF_8)
                                    + "\n\n[... TRUNCATED TO 150KB TO PREVENT TRANSACTION CRASHES ...]";
                }
            }

            // 2. Build the standard text share intent
            Intent shareIntent = new Intent(Intent.ACTION_SEND);
            shareIntent.setType("text/plain");
            shareIntent.putExtra(Intent.EXTRA_SUBJECT, "TRIfA Native Crash Log");
            shareIntent.putExtra(Intent.EXTRA_TEXT, tombstoneText);

            Intent chooserIntent = Intent.createChooser(shareIntent, "Share Tombstone Log Via:");

            // Ensure flag compatibility if called outside an Activity
            if (!(c instanceof android.app.Activity)) {
                chooserIntent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            }

            // 3. Execute safely inside a try-catch block
            try {
                c.startActivity(chooserIntent);
            } catch (android.content.ActivityNotFoundException e) {
                Toast.makeText(c, "No apps found to handle text sharing.", Toast.LENGTH_SHORT).show();
            }

        } else {
            Toast.makeText(c, "No tombstones found to share.", Toast.LENGTH_SHORT).show();
        }
    }

    void debug_output_clear()
    {
        debug_output.setText("");
    }

    @SuppressLint("SetTextI18n")
    void debug_output_append(String log_line)
    {
        debug_output.setText(debug_output.getText().toString() + log_line + "\n");
    }

    @Override
    public void onConnected(final OkHttpClient okHttpClient)
    {
        Log.i(TAG, "onConnected:001");

        new Thread()
        {
            @Override
            public void run()
            {
                Response response = null;
                try
                {
                    Log.i(TAG, "onConnected:002");
                    Request request = new Request.
                            Builder().
                            url(TOX_NODELIST_URL).
                            header("User-Agent", GENERIC_TOR_USERAGENT).
                            build();

                    response = okHttpClient.
                            newCall(request).
                            execute();
                    Log.i(TAG, "onConnected:003");

                    // Type type = new TypeToken<List<NodeListJS>>()
                    // {
                    // }.getType();
                    // List<NodeListJS> fromJson = new Gson().fromJson(response.body().charStream(), type);

                    NodeListJS fromJson = new Gson().fromJson(response.body().charStream(), NodeListJS.class);
                    Log.i(TAG, "getLastRefresh=" + fromJson.getLastRefresh().longValue());
                    Log.i(TAG, "getLastScan=" + fromJson.getLastScan().longValue());
                    Log.i(TAG, "getNodes=" + fromJson.getNodes().size());

                    List<NodeJS> bootstrap_nodes_list_from_internet = fromJson.getNodes();

                    List<com.zoffcc.applications.sorm.BootstrapNodeEntryDB> BootstrapNodeEntryDB_ids_full = orma.selectFromBootstrapNodeEntryDB().orderByIdAsc().toList();
                    List<Long> BootstrapNodeEntryDB_ids = new ArrayList<Long>();
                    for (com.zoffcc.applications.sorm.BootstrapNodeEntryDB bn1 : BootstrapNodeEntryDB_ids_full)
                    {
                        BootstrapNodeEntryDB_ids.add(bn1.id);
                    }
                    // HINT: set null to GC it soon
                    BootstrapNodeEntryDB_ids_full = null;

                    int num_udp = 0;
                    int num_tcp = 0;
                    for (NodeJS nl_entry : bootstrap_nodes_list_from_internet)
                    {
                        try
                        {
                            if (nl_entry.getStatusUdp())
                            {
                                try
                                {
                                    com.zoffcc.applications.sorm.BootstrapNodeEntryDB bn2 = new com.zoffcc.applications.sorm.BootstrapNodeEntryDB();
                                    bn2.ip = nl_entry.getIpv4();
                                    bn2.port = nl_entry.getPort();
                                    bn2.key_hex = nl_entry.getPublicKey().toUpperCase();
                                    bn2.udp_node = true;
                                    bn2.num = num_udp;
                                    if ((bn2.ip != null) && (!bn2.ip.equalsIgnoreCase("none")) && (bn2.port > 0) && (bn2.key_hex != null))
                                    {
                                        orma.insertIntoBootstrapNodeEntryDB(bn2);
                                        Log.i(TAG, "add UDP node:" + bn2);
                                        num_udp++;
                                    }

                                    com.zoffcc.applications.sorm.BootstrapNodeEntryDB bn2_ip6 = new com.zoffcc.applications.sorm.BootstrapNodeEntryDB();
                                    bn2_ip6.ip = nl_entry.getIpv6();
                                    bn2_ip6.port = nl_entry.getPort();
                                    bn2_ip6.key_hex = nl_entry.getPublicKey().toUpperCase();
                                    bn2_ip6.udp_node = true;
                                    bn2_ip6.num = num_udp;
                                    if ((!bn2_ip6.ip.equalsIgnoreCase("-")) && (bn2_ip6.port > 0) && (bn2_ip6.key_hex != null))
                                    {
                                        orma.insertIntoBootstrapNodeEntryDB(bn2_ip6);
                                        Log.i(TAG, "add UDP ipv6 node:" + bn2_ip6);
                                        num_udp++;
                                    }
                                }
                                catch (Exception e)
                                {
                                    Log.i(TAG, "add UDP node:EE4:" + e.getMessage());
                                    e.printStackTrace();
                                }
                            }

                            if (nl_entry.getStatusTcp())
                            {
                                int k = 0;
                                //for (k = 0; k < nl_entry.getTcpPorts().size(); k++)
                                // HINT: use only the first port for now!
                                {
                                    try
                                    {
                                        com.zoffcc.applications.sorm.BootstrapNodeEntryDB bn2 = new com.zoffcc.applications.sorm.BootstrapNodeEntryDB();
                                        bn2.ip = nl_entry.getIpv4();
                                        int tcp_ports_count = nl_entry.getTcpPorts().size();
                                        bn2.port = nl_entry.getTcpPorts().get(k);
                                        bn2.key_hex = nl_entry.getPublicKey().toUpperCase();
                                        bn2.udp_node = false;
                                        if ((bn2.ip != null) && (!bn2.ip.equalsIgnoreCase("none")) && (bn2.port > 0) && (bn2.key_hex != null))
                                        {
                                            for (int p=0;p<tcp_ports_count;p++)
                                            {
                                                bn2.num = num_tcp;
                                                bn2.port = nl_entry.getTcpPorts().get(p);
                                                orma.insertIntoBootstrapNodeEntryDB(bn2);
                                                Log.i(TAG, "add tcp node:" + bn2);
                                                num_tcp++;
                                            }
                                        }

                                        com.zoffcc.applications.sorm.BootstrapNodeEntryDB bn2_ip6 = new com.zoffcc.applications.sorm.BootstrapNodeEntryDB();
                                        bn2_ip6.ip = nl_entry.getIpv6();
                                        int tcp_ports_count_ip6 = nl_entry.getTcpPorts().size();
                                        bn2_ip6.key_hex = nl_entry.getPublicKey().toUpperCase();
                                        bn2_ip6.udp_node = false;
                                        bn2_ip6.num = num_tcp;
                                        if ((!bn2_ip6.ip.equalsIgnoreCase("-")) && (tcp_ports_count_ip6 > 0) && (bn2_ip6.key_hex != null))
                                        {
                                            for (int p=0;p<tcp_ports_count_ip6;p++)
                                            {
                                                com.zoffcc.applications.sorm.BootstrapNodeEntryDB bn2_ip6_ = new com.zoffcc.applications.sorm.BootstrapNodeEntryDB();
                                                bn2_ip6_.ip = nl_entry.getIpv6();
                                                bn2_ip6_.port = nl_entry.getTcpPorts().get(p);
                                                bn2_ip6_.key_hex = nl_entry.getPublicKey().toUpperCase();
                                                bn2_ip6_.udp_node = false;
                                                bn2_ip6_.num = num_tcp;

                                                orma.insertIntoBootstrapNodeEntryDB(bn2_ip6_);
                                                Log.i(TAG, "add tcp ipv6 node:" + bn2_ip6_);
                                                num_tcp++;
                                            }
                                        }
                                    }
                                    catch (Exception e)
                                    {
                                        Log.i(TAG, "add tcp node:EE5:" + e.getMessage());
                                        e.printStackTrace();
                                    }
                                }
                            }
                        }
                        catch (Exception e)
                        {
                            Log.i(TAG, "onConnected:EE3:" + e.getMessage());
                            e.printStackTrace();
                        }
                    }

                    try
                    {
                        if ((num_tcp > 1) && (num_udp > 1))
                        {
                            // HINT: we added at least 2 UDP and 2 TCP nodes
                            // delete previous nodes from DB
                            for (Long bn_old__id : BootstrapNodeEntryDB_ids)
                            {
                                orma.deleteFromBootstrapNodeEntryDB().idEq((long) bn_old__id).execute();
                            }
                        }
                    }
                    catch (Exception e)
                    {
                        Log.i(TAG, "onConnected:EE6:" + e.getMessage());
                        e.printStackTrace();
                    }
                }
                catch (IOException e)
                {
                    Log.i(TAG, "onConnected:EE1:" + e.getMessage());
                    onConnectionException(e);
                }
                catch (Exception e)
                {
                    Log.i(TAG, "onConnected:EE2:" + e.getMessage());
                }
                try
                {
                    response.body().close();
                }
                catch(Exception e2)
                {
                }
            }
        }.start();
    }

    @Override
    public void onConnectionException(Exception e)
    {

    }

    @Override
    public void onTimeout()
    {

    }

    @Override
    public void onInvalid()
    {

    }

    @Override
    public void onPause()
    {
        FullImportLog.info("MaintenanceActivity.onPause: activity=" + FullImportLog.describe_activity(this) +
                           " full_import_importer=" + FullImportLog.object_id(full_import_importer) +
                           " changing_configurations=" + isChangingConfigurations());

        button_test_ringtone_start = true;
        try
        {
            button_test_ringtone.setText("test Ringtone sound");
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        try
        {
            mMediaPlayer.stop();
        }
        catch (Exception e)
        {
            // e.printStackTrace();
        }

        try
        {
            mMediaPlayer.release();
        }
        catch (Exception e)
        {
            // e.printStackTrace();
        }

        super.onPause();
    }

    @Override
    public void onResume()
    {
        super.onResume();
        log_full_import_state("MaintenanceActivity.onResume", this);
    }

    @Override
    public void onDestroy()
    {
        log_full_import_state("MaintenanceActivity.onDestroy", this);
        super.onDestroy();
    }

    /**
     * Logs the activity instance and the static full-import picker instance.
     * This makes it visible when the picker result comes back to a different
     * activity instance than the one that started the picker.
     */
    private static void log_full_import_state(String where, Activity activity)
    {
        FullImportLog.info(where + ": activity=" + FullImportLog.describe_activity(activity) +
                           " full_import_importer=" + FullImportLog.object_id(full_import_importer));
    }

    /**
     * Asks the user before converting outgoing file-transfer paths.
     * The conversion only changes database path strings, not the files.
     */
    private void confirm_convert_outgoing_paths()
    {
        try
        {
            AlertDialog.Builder builder = new AlertDialog.Builder(MaintenanceActivity.this);
            builder.setTitle(R.string.outgoing_path_migration_confirm_title);
            builder.setMessage(R.string.outgoing_path_migration_confirm_message);

            builder.setPositiveButton(android.R.string.ok, new DialogInterface.OnClickListener()
            {
                public void onClick(DialogInterface dialog, int id)
                {
                    try
                    {
                        new convert_outgoing_paths_async_task(MaintenanceActivity.this).execute();
                    }
                    catch (Exception e)
                    {
                        Log.e(TAG, "could not start outgoing path conversion", e);
                    }
                }
            });
            builder.setNegativeButton(R.string.cancel, null);

            AlertDialog dialog = builder.create();
            dialog.show();
        }
        catch (Exception e)
        {
            Log.e(TAG, "outgoing path conversion confirmation failed", e);
        }
    }

    /**
     * Second confirmation for the full import, with the big red warning
     * icon again. Only after this dialog the file picker is opened.
     */
    private static void confirm_full_import_again(final Activity activity)
    {
        FullImportLog.info("second import warning begin: activity=" + FullImportLog.describe_activity(activity));

        try
        {
            AlertDialog.Builder builder = new AlertDialog.Builder(activity);
            builder.setIcon(R.drawable.ic_full_import_warning);
            builder.setTitle(R.string.full_import_confirm2_title);
            builder.setMessage(R.string.full_import_confirm2_message);

            builder.setPositiveButton(R.string.full_import_confirm2_ok, new DialogInterface.OnClickListener()
            {
                public void onClick(DialogInterface dialog, int id)
                {
                    FullImportLog.info("second import warning accepted");
                    pick_full_import_file(activity);
                }
            });
            builder.setNegativeButton(R.string.cancel, new DialogInterface.OnClickListener()
            {
                public void onClick(DialogInterface dialog, int id)
                {
                    FullImportLog.info("second import warning cancelled");
                }
            });

            AlertDialog dialog = builder.create();
            dialog.setOnCancelListener(new DialogInterface.OnCancelListener()
            {
                @Override
                public void onCancel(DialogInterface dialog)
                {
                    FullImportLog.info("second import warning dialog cancelled");
                }
            });
            dialog.setOnDismissListener(new DialogInterface.OnDismissListener()
            {
                @Override
                public void onDismiss(DialogInterface dialog)
                {
                    FullImportLog.info("second import warning dialog dismissed");
                }
            });
            dialog.show();
            FullImportLog.info("second import warning dialog shown");
        }
        catch (Exception e)
        {
            FullImportLog.error("second import warning dialog failed", e);
        }
    }

    /**
     * Opens the file picker and copies the selected zip into the staging
     * directory. Nothing is imported yet at this point.
     */
    private static void pick_full_import_file(final Activity activity)
    {
        FullImportLog.info("pick_full_import_file begin: activity=" + FullImportLog.describe_activity(activity) +
                           " request_code=" + REQUEST_CODE_FULL_IMPORT +
                           " mime_type=" + TRIFAGlobals.FULL_EXPORT_ZIP_MIME_TYPE +
                           " existing_importer=" + FullImportLog.object_id(full_import_importer));

        try
        {
            if (full_import_importer == null)
            {
                full_import_importer = new DocumentImporter(activity, REQUEST_CODE_FULL_IMPORT);
                FullImportLog.info("pick_full_import_file created importer=" +
                                   FullImportLog.object_id(full_import_importer));
            }
            else
            {
                FullImportLog.info("pick_full_import_file reusing importer=" +
                                   FullImportLog.object_id(full_import_importer));
            }

            // pick the zip and get its Uri directly. The file is NOT copied
            // anywhere; the import streams straight from this Uri.
            full_import_importer.pickFileUri(TRIFAGlobals.FULL_EXPORT_ZIP_MIME_TYPE,
                                             new DocumentImporter.UriPickCallback()
                                             {
                                                 @Override
                                                 public void onUriPicked(Uri uri)
                                                 {
                                                     FullImportLog.info("picker callback onUriPicked: activity=" +
                                                                        FullImportLog.describe_activity(activity) +
                                                                        " zip_uri=" + FullImportLog.describe_uri(uri));
                                                     ask_full_import_password(activity, uri);
                                                 }

                                                 @Override
                                                 public void onError(String message)
                                                 {
                                                     FullImportLog.warn("picker callback onError: activity=" +
                                                                        FullImportLog.describe_activity(activity) +
                                                                        " message=" + message);
                                                     display_toast(activity.getString(R.string.full_import_error_generic,
                                                                                      message), false, 800);
                                                 }
                                             });

            FullImportLog.info("pick_full_import_file picker launch returned");
        }
        catch (Exception e)
        {
            FullImportLog.error("pick_full_import_file failed", e);
        }
    }

    /**
     * Asks for the zip password before the full import.
     * "Import" uses the entered password (empty means no password),
     * "Import without password" tries to import without a password.
     */
    private static void ask_full_import_password(final Activity activity, final Uri zip_uri)
    {
        FullImportLog.info("ask_full_import_password begin: activity=" + FullImportLog.describe_activity(activity) +
                           " zip_uri=" + FullImportLog.describe_uri(zip_uri));

        try
        {
            final EditText password_input = new EditText(activity);
            password_input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
            password_input.setHint(R.string.full_export_password_hint);

            // wrap the input field so it has some padding inside the dialog
            LinearLayout wrapper = new LinearLayout(activity);
            wrapper.setOrientation(LinearLayout.VERTICAL);
            int padding = (int) dp2px(TRIFAGlobals.FULL_EXPORT_PASSWORD_DIALOG_PADDING_DP);
            wrapper.setPadding(padding, padding, padding, padding);
            wrapper.addView(password_input);

            AlertDialog.Builder builder = new AlertDialog.Builder(activity);
            builder.setTitle(R.string.full_import_password_title);
            builder.setMessage(R.string.full_import_password_message);
            builder.setView(wrapper);

            builder.setPositiveButton(R.string.full_import_password_ok, new DialogInterface.OnClickListener()
            {
                public void onClick(DialogInterface dialog, int id)
                {
                    String password = password_input.getText().toString();
                    if (password.isEmpty())
                    {
                        password = null;
                    }

                    FullImportLog.info("password dialog import clicked: password_provided=" + (password != null));
                    HelperFullImport.start_full_import(activity, zip_uri, password);
                }
            });
            builder.setNeutralButton(R.string.full_import_password_skip, new DialogInterface.OnClickListener()
            {
                public void onClick(DialogInterface dialog, int id)
                {
                    FullImportLog.info("password dialog skip clicked: password_provided=false");
                    HelperFullImport.start_full_import(activity, zip_uri, null);
                }
            });
            builder.setNegativeButton(R.string.cancel, new DialogInterface.OnClickListener()
            {
                public void onClick(DialogInterface dialog, int id)
                {
                    FullImportLog.info("password dialog cancelled");
                }
            });

            AlertDialog dialog = builder.create();
            dialog.setOnCancelListener(new DialogInterface.OnCancelListener()
            {
                @Override
                public void onCancel(DialogInterface dialog)
                {
                    FullImportLog.info("password dialog cancelled");
                }
            });
            dialog.setOnDismissListener(new DialogInterface.OnDismissListener()
            {
                @Override
                public void onDismiss(DialogInterface dialog)
                {
                    FullImportLog.info("password dialog dismissed");
                }
            });
            dialog.show();
            FullImportLog.info("password dialog shown");
        }
        catch (Exception e)
        {
            FullImportLog.error("ask_full_import_password failed", e);
        }
    }

    /**
     * Asks for an optional zip password before the full export.
     * "Export" uses the entered password (empty means no password),
     * "Skip password" always exports without a password.
     */
    private static void ask_full_export_password(final Activity activity)
    {
        try
        {
            final EditText password_input = new EditText(activity);
            password_input.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_VARIATION_PASSWORD);
            password_input.setHint(R.string.full_export_password_hint);

            // wrap the input field so it has some padding inside the dialog
            LinearLayout wrapper = new LinearLayout(activity);
            wrapper.setOrientation(LinearLayout.VERTICAL);
            int padding = (int) dp2px(TRIFAGlobals.FULL_EXPORT_PASSWORD_DIALOG_PADDING_DP);
            wrapper.setPadding(padding, padding, padding, padding);
            wrapper.addView(password_input);

            AlertDialog.Builder builder = new AlertDialog.Builder(activity);
            builder.setTitle(R.string.full_export_password_title);
            builder.setMessage(R.string.full_export_password_message);
            builder.setView(wrapper);

            builder.setPositiveButton(R.string.full_export_password_ok, new DialogInterface.OnClickListener()
            {
                public void onClick(DialogInterface dialog, int id)
                {
                    String password = password_input.getText().toString();
                    if (password.isEmpty())
                    {
                        password = null;
                    }
                    begin_full_export(activity, password);
                }
            });
            builder.setNeutralButton(R.string.full_export_password_skip, new DialogInterface.OnClickListener()
            {
                public void onClick(DialogInterface dialog, int id)
                {
                    begin_full_export(activity, null);
                }
            });
            builder.setNegativeButton(R.string.cancel, null);

            AlertDialog dialog = builder.create();
            dialog.show();
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }
    }

    /**
     * Creates the DocumentExporter for the full export (once) and starts it.
     */
    private static void begin_full_export(Activity activity, String password)
    {
        try
        {
            if (full_export_exporter == null)
            {
                full_export_exporter = new DocumentExporter(activity, PREFS_KEY_FULL_EXPORT, REQUEST_CODE_FULL_EXPORT);
            }
            HelperFullExport.start_full_export(activity, full_export_exporter, password);
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }
    }

    public static void export_savedata_unsecure(final Activity activity) {
        final String fileName = "unsecure_export_savedata.tox";
        final String tempFilePath = SD_CARD_FILES_EXPORT_DIR + "/" + fileName;

        try {
            if (exporter == null) {
                exporter = new DocumentExporter(activity, PREFS_KEY_SAVEDATA_EXPORT, REQUEST_CODE_SAVEDATA_EXPORT);
            }

            // Check if a valid directory is already saved and has permissions
            final boolean hasDir = exporter.hasDirectorySelected();

            AlertDialog.Builder builder = new AlertDialog.Builder(activity);
            builder.setTitle("Export Tox Savedata");

            if (hasDir) {
                builder.setMessage("Tox Savedata File will be exported unencrypted to the previously selected folder.");

                builder.setPositiveButton("Export", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int id) {
                        // Just export using the existing directory
                        runExport(activity, exporter, tempFilePath, fileName, false);
                    }
                });

                builder.setNeutralButton("Change directory & Export", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int id) {
                        // Force the folder picker to open, then export
                        runExport(activity, exporter, tempFilePath, fileName, true);
                    }
                });
            } else {
                builder.setMessage("Tox Savedata File will be exported unencrypted. Please select a destination folder.");

                builder.setPositiveButton("Select Folder & Export", new DialogInterface.OnClickListener() {
                    public void onClick(DialogInterface dialog, int id) {
                        // Open folder picker, then export
                        runExport(activity, exporter, tempFilePath, fileName, false);
                    }
                });
            }

            builder.setNegativeButton("Cancel", null);
            AlertDialog dialog = builder.create();
            dialog.show();
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    /**
     * Helper method to handle the actual export logic, preventing code duplication.
     */
    private static void runExport(final Activity activity, final DocumentExporter exporter, final String tempFilePath, final String fileName, final boolean forceChange) {
        Runnable onSuccess = new Runnable() {
            @Override
            public void run() {
                new Thread(new Runnable() {
                    @Override
                    public void run() {
                        try {
                            // === Ensure the directory exists before native fopen ===
                            File exportDir = new File(SD_CARD_FILES_EXPORT_DIR);
                            if (!exportDir.exists()) {
                                boolean created = exportDir.mkdirs();
                                if (!created && !exportDir.exists()) {
                                    showError(activity, "Failed to create export directory.");
                                    return;
                                }
                            }
                            // ==========================================================

                            // Step A: Let the native code write to the hardcoded location
                            export_savedata_file_unsecure("_", tempFilePath);

                            // Step B: Verify the file was actually created
                            File tempFile = new File(tempFilePath);
                            if (!tempFile.exists() || tempFile.length() == 0) {
                                showError(activity, "Failed to generate savedata file.");
                                return;
                            }

                            // Step C: Create the destination file in the user-selected SAF directory
                            Uri destUri = exporter.createFileUri(fileName, "application/octet-stream");
                            if (destUri == null) {
                                showError(activity, "Failed to create destination file in selected folder.");
                                return;
                            }

                            // Step D: Copy the file contents from the hardcoded path to the SAF Uri
                            InputStream in = null;
                            OutputStream out = null;
                            try {
                                in = new FileInputStream(tempFile);
                                out = activity.getContentResolver().openOutputStream(destUri);

                                byte[] buffer = new byte[8192];
                                int bytesRead;
                                while ((bytesRead = in.read(buffer)) != -1) {
                                    out.write(buffer, 0, bytesRead);
                                }
                                out.flush();

                                // Step E: SUCCESS! Clean up the temporary unencrypted file immediately
                                tempFile.delete();

                                showSuccess(activity, "Savedata exported successfully.");
                            } finally {
                                // Ensure streams are closed even if an exception occurs
                                if (in != null) try { in.close(); } catch (Exception ignored) {}
                                if (out != null) try { out.close(); } catch (Exception ignored) {}
                            }
                        } catch (final Exception e) {
                            e.printStackTrace();
                            showError(activity, "Export failed: " + e.getMessage());
                        }
                    }
                }).start();
            }
        };

        DocumentExporter.ErrorCallback onError = new DocumentExporter.ErrorCallback() {
            @Override
            public void onError(String message) {
                showError(activity, "Export cancelled or failed: " + message);
            }
        };

        // If forceChange is true, we bypass the saved directory check and force the picker
        if (forceChange) {
            exporter.changeDirectory(onSuccess, onError);
        } else {
            exporter.ensureDirectory(onSuccess, onError);
        }
    }

    // --- Helper methods to safely show Toasts from background threads ---

    private static void showError(final Activity activity, final String message) {
        display_toast(message, false, 800);
    }

    private static void showSuccess(final Activity activity, final String message) {
        display_toast(message, false, 800);
    }

    public static void export_savedata_unsecure___OLD_UNUSED(final Context context)
    {
        // create directory in case it does not exist yet
        try
        {
            File export_dir = new File(SD_CARD_FILES_EXPORT_DIR + "/");
            export_dir.mkdirs();
        }
        catch (Exception e)
        {
        }

        AlertDialog.Builder builder = new AlertDialog.Builder(context);
        builder.setTitle("Export Tox Savedata");
        builder.setMessage(
                "Tox Savedata File will be exported unencrypted to this location:" + "\n\n" + SD_CARD_FILES_EXPORT_DIR +
                "/" + "unsecure_export_savedata.tox");

        builder.setPositiveButton("Yes, I want to export", new DialogInterface.OnClickListener()
        {
            public void onClick(DialogInterface dialog, int id)
            {
                try
                {
                    // passphrase is unused for now!
                    export_savedata_file_unsecure("_", SD_CARD_FILES_EXPORT_DIR + "/" + "unsecure_export_savedata.tox");
                }
                catch(Exception ignored)
                {
                }
            }
        });
        builder.setNegativeButton("Cancel", null);

        // create and show the alert dialog
        AlertDialog dialog = builder.create();
        dialog.show();
    }

    public static void export_encrypted_chats_unsecure(final Context context)
    {
        try
        {
            new export_enc_chats_async_task(context).execute();
        }
        catch (Exception e)
        {
        }
    }

    public static void export_encrypted_files_unsecure(final Context context)
    {
        try
        {
            new export_enc_files_async_task(context).execute();
        }
        catch (Exception e)
        {
        }
    }

    private static class export_enc_chats_async_task extends AsyncTask<Void, Void, Void>
    {
        private ProgressDialog dialog;
        private final Context c;

        public export_enc_chats_async_task(Context c)
        {
            this.c = c;
            dialog = new ProgressDialog(c);
        }

        @Override
        protected void onPreExecute()
        {
            dialog.setMessage("exporting ...");
            dialog.setCancelable(false);
            dialog.show();
        }

        @Override
        protected Void doInBackground(Void... args)
        {
            String export_dir_string = MainActivity.SD_CARD_FILES_EXPORT_DIR + SD_CARD_ENC_CHATS_EXPORT_DIR;

            try
            {
                File export_dir = new File(export_dir_string);
                export_dir.mkdirs();

                List<com.zoffcc.applications.sorm.FriendList> fl = orma.selectFromFriendList().
                    is_relayEq(false).
                    orderByTox_public_key_stringAsc().
                    toList();
                // Log.i(TAG, "export_friends:" + fl.size());
                for (com.zoffcc.applications.sorm.FriendList f : fl)
                {
                    String dirpath = export_dir_string + "/" + f.tox_public_key_string + "_" +
                                     filter_out_specials_from_filepath_stricter(f.name);
                    // Log.i(TAG, "friend:xxx:F:" + dirpath);
                    new File(dirpath).mkdirs();

                    List<com.zoffcc.applications.sorm.Message> ml = orma.selectFromMessage().tox_friendpubkeyEq(f.tox_public_key_string).toList();
                    // Log.i(TAG, "export_messages_count:" + ml.size() + " friend=" + f.tox_public_key_string);
                    long counter = 0;
                    for (Message m : ml)
                    {
                        counter++;
                        // Log.i(TAG, "export_message:" + m.text + " friend=" + f.tox_public_key_string);

                        long ts = 0;
                        String msg_type_state = "";
                        if (m.direction == 0)
                        {
                            // incoming msg
                            ts = m.rcvd_timestamp;
                            msg_type_state = "I_";
                        }
                        else
                        {
                            // outgoing msg
                            ts = m.sent_timestamp;
                            if (m.read)
                            {
                                msg_type_state = "OR";
                            }
                            else
                            {
                                msg_type_state = "OU";
                            }
                        }
                        String msg_path = dirpath + "/" + long_date_time_format_for_filename(ts) + "_" + String.format("%03d", counter) + "_" + msg_type_state + ".txt";
                        // Log.i(TAG, "friend:xxx:F:M:" + msg_path);

                        try
                        {
                            PrintWriter pr = new PrintWriter(msg_path, "UTF-8");
                            pr.print(m.text);
                            pr.close();
                        }
                        catch (Exception e)
                        {
                        }
                    }
                }

                List<com.zoffcc.applications.sorm.ConferenceDB> cl = orma.selectFromConferenceDB().kindEq(
                        TOX_CONFERENCE_TYPE_TEXT.value).orderByConference_identifierAsc().toList();
                long counter = 0;
                for (ConferenceDB conf : cl)
                {
                    counter++;
                    String dirpath = export_dir_string + "/" + conf.conference_identifier + "_" +
                                     filter_out_specials_from_filepath_stricter(conf.name);
                    // Log.i(TAG, "friend:xxx:C:" + dirpath);
                    new File(dirpath).mkdirs();

                    List<com.zoffcc.applications.sorm.ConferenceMessage> cml = orma.selectFromConferenceMessage().conference_identifierEq(
                            conf.conference_identifier).toList();
                    for (ConferenceMessage cm : cml)
                    {
                        long ts = 0;
                        String msg_type_state = "";
                        if (cm.direction == 0)
                        {
                            // incoming msg
                            ts = cm.rcvd_timestamp;
                            msg_type_state = "I_";
                        }
                        else
                        {
                            // outgoing msg
                            ts = cm.sent_timestamp;
                            if (cm.read)
                            {
                                msg_type_state = "OR";
                            }
                            else
                            {
                                msg_type_state = "OU";
                            }
                        }
                        String msg_path = dirpath + "/" + long_date_time_format_for_filename(ts) + "_" + String.format("%03d", counter) + "_" + msg_type_state + "_" +
                                          cm.tox_peerpubkey + "_" + filter_out_specials_from_filepath_stricter(cm.tox_peername) + ".txt";
                        // Log.i(TAG, "friend:xxx:C:M:" + msg_path);

                        try
                        {
                            PrintWriter pr = new PrintWriter(msg_path, "UTF-8");
                            pr.print(cm.text);
                            pr.close();
                        }
                        catch (Exception e)
                        {
                        }
                    }
                }

                // now dump the DB to file in SQL format -------------
                // now dump the DB to file in SQL format -------------
                final String dbs_path = c.getDir("dbs", MODE_PRIVATE).getAbsolutePath() + "/" + MAIN_DB_NAME;
                final String sql_export_filename = export_dir_string + "/" + "export.sqlite";

                try
                {
                    new java.io.File(sql_export_filename).delete();
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }

                touch(new java.io.File(sql_export_filename));
                String sql_01 = "ATTACH DATABASE '" + sql_export_filename + "' AS export KEY '';";
                String sql_02 = "SELECT sqlcipher_export('export');";
                String sql_03 = "DETACH DATABASE export;";
                OrmaDatabase.run_query_for_single_result(sql_01);
                OrmaDatabase.run_query_for_single_result(sql_02);
                OrmaDatabase.run_query_for_single_result(sql_03);
                // now dump the DB to file in SQL format -------------
                // now dump the DB to file in SQL format -------------
            }
            catch (Exception e)
            {
                Log.i(TAG, "export:chats:EE01:" + e.getMessage());
                e.printStackTrace();
            }

            return null;
        }

        @Override
        protected void onPostExecute(Void result)
        {
            if (dialog.isShowing())
            {
                dialog.dismiss();
            }

            Toast.makeText(c, "export ready", Toast.LENGTH_LONG).show();
        }
    }

    private static class export_enc_files_async_task extends AsyncTask<Void, Void, Void>
    {
        private ProgressDialog dialog;
        private final Context c;

        public export_enc_files_async_task(Context c)
        {
            this.c = c;
            dialog = new ProgressDialog(c);
        }

        @Override
        protected void onPreExecute()
        {
            dialog.setMessage("exporting ...");
            dialog.setCancelable(false);
            dialog.show();
        }

        @Override
        protected Void doInBackground(Void... args)
        {
            String export_dir_string = MainActivity.SD_CARD_FILES_EXPORT_DIR + SD_CARD_ENC_FILES_EXPORT_DIR;

            try
            {
                File export_dir = new File(export_dir_string);
                export_dir.mkdirs();
                List<IOBrowser.dir_item> l = getFilesInDir("/datadir/files/");

                for (IOBrowser.dir_item friend_dir : l)
                {
                    if (friend_dir.get_is_dir())
                    {
                        File export_friend_dir = new File(export_dir_string + "/" + friend_dir.get_path());
                        // Log.i(TAG, "export:mkdir1:" + export_friend_dir);
                        export_friend_dir.mkdirs();
                        List<IOBrowser.dir_item> f = getFilesInDir("/datadir/files/" + friend_dir.get_path());

                        for (IOBrowser.dir_item friend_file : f)
                        {
                            if (!friend_file.get_is_dir())
                            {
                                // Log.i(TAG, "export:mkdir2:" + export_friend_dir);
                                export_friend_dir.mkdirs();

                                //Log.i(TAG, "export:2:" +
                                //           ("/datadir/files/" + friend_dir.get_path() + "/" + friend_file.get_path()) +
                                //           " --> " + export_friend_dir + "/" + friend_file.get_path());

                                try
                                {
                                    HelperGeneric.export_vfs_file_to_real_file(
                                            "/datadir/files/" + friend_dir.get_path() + "/", friend_file.get_path(),
                                            export_friend_dir + "/", friend_file.get_path());
                                }
                                catch (Exception e)
                                {
                                }
                            }
                        }
                    }
                }
            }
            catch (Exception e)
            {
            }

            return null;
        }

        @Override
        protected void onPostExecute(Void result)
        {
            if (dialog.isShowing())
            {
                dialog.dismiss();
            }

            Toast.makeText(c, "export ready", Toast.LENGTH_LONG).show();
        }
    }

    public static String files_and_sizes_in_dir(File directory)
    {
        StringBuilder ret = new StringBuilder("Files:");
        long size_sum = 0L;

        // Log.i(TAG, "files_and_sizes_in_dir:" + directory);

        try
        {
            for (File file : directory.listFiles())
            {
                // Log.i(TAG, "files_and_sizes_in_dir:file=" + file);

                try
                {
                    if (file.isFile())
                    {
                        // Log.i(TAG, "files_and_sizes_in_dir:file name=" + file.getName());
                        // Log.i(TAG, "files_and_sizes_in_dir:file len=" + file.length());
                        if ((file.length() / 1024 / 1024) < 1)
                        {
                            ret.append("\n").append(file.getName()).append("  \t").append(file.length()).append(
                                    " Bytes");
                        }
                        else
                        {
                            ret.append("\n").append(file.getName()).append("  \t").append(
                                    file.length() / 1024 / 1024).append(" MBytes");
                        }
                        size_sum = size_sum + file.length();
                        // Log.i(TAG, "files_and_sizes_in_dir:size_sum=" + size_sum);
                    }
                    else
                    {
                        // Log.i(TAG, "files_and_sizes_in_dir:file? " + file);
                    }
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        }
        catch (Exception e)
        {
            e.printStackTrace();
        }

        if ((size_sum / 1024 / 1024) < 1)
        {
            ret.append("\nSize:  ").append(size_sum).append(" Bytes");
        }
        else
        {
            ret.append("\nSize:  ").append(size_sum / 1024 / 1024).append(" MBytes");
        }

        return ret.toString();
    }

    @Override
    public void onActivityResult(int requestCode, int resultCode, Intent data)
    {
        super.onActivityResult(requestCode, resultCode, data);

        if (requestCode == REQUEST_CODE_FULL_IMPORT)
        {
            FullImportLog.info("MaintenanceActivity.onActivityResult full import: activity=" +
                               FullImportLog.describe_activity(this) +
                               " request_code=" + requestCode +
                               " result_code=" + resultCode +
                               " data_present=" + (data != null) +
                               " full_import_importer=" + FullImportLog.object_id(full_import_importer));
        }

        if (requestCode == SelectLanguageActivity_ID)
        {
            if (resultCode == RESULT_OK)
            {
                try
                {
                    String result_lang = data.getData().toString();
                    if (result_lang != null)
                    {
                        if (result_lang.length() > 0)
                        {
                            Log.i(TAG, "onActivityResult:result_lang:" + result_lang);

                            if (result_lang.compareTo("_default_") == 0)
                            {
                                Lingver.getInstance().setFollowSystemLocale(this);
                            }
                            else if (result_lang.compareTo("en") == 0)
                            {
                                Lingver.getInstance().setLocale(this, Locale.ENGLISH);
                            }
                            else if (result_lang.compareTo("de") == 0)
                            {
                                Lingver.getInstance().setLocale(this, Locale.GERMAN);
                            }
                            else if (result_lang.compareTo("zh-rCN") == 0)
                            {
                                Lingver.getInstance().setLocale(this, Locale.SIMPLIFIED_CHINESE);
                            }
                            // ------------------
                            // ------------------
                            // ------------------
                            //else if (result_lang.compareTo("ar") == 0)
                            //{
                            //    // TODO: left to right languages corrupt the layout now
                            //    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                            //}
                            else if (result_lang.compareTo("es") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            //else if (result_lang.compareTo("fa") == 0)
                            //{
                            //    // TODO: left to right languages corrupt the layout now
                            //    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                            //}
                            else if (result_lang.compareTo("fr") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            else if (result_lang.compareTo("hi") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            else if (result_lang.compareTo("hu") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            else if (result_lang.compareTo("it") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            else if (result_lang.compareTo("kn") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            else if (result_lang.compareTo("tr") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            else if (result_lang.compareTo("sv") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            else if (result_lang.compareTo("ru") == 0)
                            {
                                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP)
                                {
                                    Lingver.getInstance().setLocale(this, Locale.forLanguageTag(result_lang));
                                }
                            }
                            // ------------------
                            // ------------------
                            // ------------------
                        }
                    }
                }
                catch (Exception e)
                {
                    e.printStackTrace();
                }
            }
        }
        else if (requestCode == REQUEST_CODE_SAVEDATA_EXPORT)
        {
            if (exporter != null)
            {
                try
                {
                    exporter.handleActivityResult(requestCode, resultCode, data);
                }
                catch(Exception ignored)
                {
                }
            }
        }
        else if (requestCode == REQUEST_CODE_SAVEDATA_IMPORT)
        {
            if (importer != null)
            {
                try
                {
                    importer.handleActivityResult(requestCode, resultCode, data);
                }
                catch(Exception ignored)
                {
                }
            }
        }
        else if (requestCode == REQUEST_CODE_FULL_EXPORT)
        {
            if (full_export_exporter != null)
            {
                try
                {
                    full_export_exporter.handleActivityResult(requestCode, resultCode, data);
                }
                catch (Exception ignored)
                {
                }
            }
        }
        else if (requestCode == REQUEST_CODE_FULL_IMPORT)
        {
            if (full_import_importer != null)
            {
                try
                {
                    boolean handled = full_import_importer.handleActivityResult(requestCode, resultCode, data);
                    FullImportLog.info("MaintenanceActivity.onActivityResult full import handled=" + handled +
                                       " importer=" + FullImportLog.object_id(full_import_importer));
                }
                catch (Exception e)
                {
                    FullImportLog.error("MaintenanceActivity.onActivityResult full import failed", e);
                }
            }
            else
            {
                FullImportLog.warn("MaintenanceActivity.onActivityResult full import: importer is null");
            }
        }
    }

    /**
     * Runs the outgoing path conversion in the background and shows a
     * simple result dialog when it is done.
     */
    private static class convert_outgoing_paths_async_task
        extends AsyncTask<Void, Void, HelperOutgoingPathMigration.Result>
    {
        private final Activity activity;
        private final ProgressDialog dialog;
        private Exception error = null;

        convert_outgoing_paths_async_task(Activity activity)
        {
            this.activity = activity;
            this.dialog = new ProgressDialog(activity);
        }

        @Override
        protected void onPreExecute()
        {
            try
            {
                dialog.setMessage(activity.getString(R.string.outgoing_path_migration_running));
                dialog.setCancelable(false);
                dialog.show();
            }
            catch (Exception e)
            {
                Log.e(TAG, "could not show outgoing path conversion progress", e);
            }
        }

        @Override
        protected HelperOutgoingPathMigration.Result doInBackground(Void... args)
        {
            try
            {
                return HelperOutgoingPathMigration.convert_all_outgoing_paths();
            }
            catch (Exception e)
            {
                error = e;
                return null;
            }
        }

        @Override
        protected void onPostExecute(HelperOutgoingPathMigration.Result result)
        {
            try
            {
                dialog.dismiss();
            }
            catch (Exception e)
            {
                Log.e(TAG, "could not dismiss outgoing path conversion progress", e);
            }

            if (activity == null || activity.isFinishing() || activity.isDestroyed())
            {
                return;
            }

            try
            {
                AlertDialog.Builder builder = new AlertDialog.Builder(activity);
                builder.setPositiveButton(android.R.string.ok, null);

                if (error != null)
                {
                    String error_message = error.getMessage();
                    if (error_message == null)
                    {
                        error_message = error.toString();
                    }

                    builder.setTitle(R.string.outgoing_path_migration_error_title);
                    builder.setMessage(activity.getString(R.string.outgoing_path_migration_error_message,
                                                        error_message));
                }
                else if (result == null)
                {
                    builder.setTitle(R.string.outgoing_path_migration_error_title);
                    builder.setMessage(activity.getString(R.string.outgoing_path_migration_error_message,
                                                        "unknown error"));
                }
                else if (result.total_rows() == 0)
                {
                    builder.setTitle(R.string.outgoing_path_migration_result_title);
                    builder.setMessage(R.string.outgoing_path_migration_nothing);
                }
                else
                {
                    builder.setTitle(R.string.outgoing_path_migration_result_title);
                    builder.setMessage(activity.getString(R.string.outgoing_path_migration_result_message,
                                                        result.friend_filetransfer_rows,
                                                        result.friend_message_rows,
                                                        result.group_message_rows,
                                                        result.total_rows()));
                }

                AlertDialog dialog = builder.create();
                dialog.show();
            }
            catch (Exception e)
            {
                Log.e(TAG, "could not show outgoing path conversion result", e);
            }
        }
    }
}
