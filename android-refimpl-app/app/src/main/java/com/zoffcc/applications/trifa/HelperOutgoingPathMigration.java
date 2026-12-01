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

import android.util.Log;

import com.zoffcc.applications.sorm.OrmaDatabase;

import java.sql.Connection;
import java.sql.PreparedStatement;

/**
 * Converts stored outgoing file-transfer paths from the TRIfAma package
 * directory back to the TRIfA package directory.
 *
 * Old path part: /com.zoffcc.applications.trifama/files/outgoing/
 * New path part: /com.zoffcc.applications.trifa/files/outgoing/
 *
 * This only changes database path strings. It does not move, rename or
 * delete any files. It touches friend and group file transfers only.
 * Conferences are not touched.
 */
public class HelperOutgoingPathMigration
{
    private static final String TAG = "trifa.OutPathMig";

    // The exact directory part that must be replaced.
    public static final String OLD_OUTGOING_PATH_PART = "/com.zoffcc.applications.trifama/files/outgoing/";
    public static final String NEW_OUTGOING_PATH_PART = "/com.zoffcc.applications.trifa/files/outgoing/";

    /**
     * Simple result object, so the UI can show what was changed.
     */
    public static class Result
    {
        public long friend_filetransfer_rows = 0;
        public long friend_message_rows = 0;
        public long group_message_rows = 0;

        public long total_rows()
        {
            return friend_filetransfer_rows + friend_message_rows + group_message_rows;
        }
    }

    /**
     * Runs all conversion steps while holding the Orma write lock.
     * The write lock keeps other database writers away while we update.
     */
    public static Result convert_all_outgoing_paths() throws Exception
    {
        Result result = new Result();

        OrmaDatabase.orma_global_writeLock.lock();
        try
        {
            Connection connection = OrmaDatabase.getSqldb();
            if (connection == null)
            {
                throw new IllegalStateException("database connection is null");
            }

            result.friend_filetransfer_rows = update_friend_filetransfer_paths(connection);
            result.friend_message_rows = update_friend_message_paths(connection);
            result.group_message_rows = update_group_message_paths(connection);

            Log.i(TAG, "convert_all_outgoing_paths: total_rows=" + result.total_rows());
            return result;
        }
        finally
        {
            OrmaDatabase.orma_global_writeLock.unlock();
        }
    }

    /**
     * Friend file transfers: Filetransfer.path_name
     */
    private static long update_friend_filetransfer_paths(Connection connection) throws Exception
    {
        final String sql = "UPDATE \"Filetransfer\" " +
                           "SET \"path_name\" = REPLACE(\"path_name\", ?, ?) " +
                           "WHERE \"direction\" = ? AND INSTR(\"path_name\", ?) > 0";

        try (PreparedStatement statement = connection.prepareStatement(sql))
        {
            statement.setString(1, OLD_OUTGOING_PATH_PART);
            statement.setString(2, NEW_OUTGOING_PATH_PART);
            statement.setInt(3, TRIFAGlobals.TRIFA_FT_DIRECTION.TRIFA_FT_DIRECTION_OUTGOING.value);
            statement.setString(4, OLD_OUTGOING_PATH_PART);

            long changed_rows = statement.executeUpdate();
            Log.i(TAG, "Filetransfer.path_name changed_rows=" + changed_rows);
            return changed_rows;
        }
    }

    /**
     * Friend file transfer messages: Message.filename_fullpath
     */
    private static long update_friend_message_paths(Connection connection) throws Exception
    {
        final String sql = "UPDATE \"Message\" " +
                           "SET \"filename_fullpath\" = REPLACE(\"filename_fullpath\", ?, ?) " +
                           "WHERE \"direction\" = ? AND INSTR(\"filename_fullpath\", ?) > 0";

        try (PreparedStatement statement = connection.prepareStatement(sql))
        {
            statement.setString(1, OLD_OUTGOING_PATH_PART);
            statement.setString(2, NEW_OUTGOING_PATH_PART);
            statement.setInt(3, TRIFAGlobals.TRIFA_FT_DIRECTION.TRIFA_FT_DIRECTION_OUTGOING.value);
            statement.setString(4, OLD_OUTGOING_PATH_PART);

            long changed_rows = statement.executeUpdate();
            Log.i(TAG, "Message.filename_fullpath changed_rows=" + changed_rows);
            return changed_rows;
        }
    }

    /**
     * Group file transfer messages: GroupMessage.path_name and
     * GroupMessage.filename_fullpath. Both columns are updated in one step,
     * so a group message row is counted only once.
     */
    private static long update_group_message_paths(Connection connection) throws Exception
    {
        final String sql = "UPDATE \"GroupMessage\" " +
                           "SET \"path_name\" = REPLACE(\"path_name\", ?, ?), " +
                           "\"filename_fullpath\" = REPLACE(\"filename_fullpath\", ?, ?) " +
                           "WHERE \"direction\" = ? AND " +
                           "(INSTR(\"path_name\", ?) > 0 OR INSTR(\"filename_fullpath\", ?) > 0)";

        try (PreparedStatement statement = connection.prepareStatement(sql))
        {
            statement.setString(1, OLD_OUTGOING_PATH_PART);
            statement.setString(2, NEW_OUTGOING_PATH_PART);
            statement.setString(3, OLD_OUTGOING_PATH_PART);
            statement.setString(4, NEW_OUTGOING_PATH_PART);
            statement.setInt(5, TRIFAGlobals.TRIFA_FT_DIRECTION.TRIFA_FT_DIRECTION_OUTGOING.value);
            statement.setString(6, OLD_OUTGOING_PATH_PART);
            statement.setString(7, OLD_OUTGOING_PATH_PART);

            long changed_rows = statement.executeUpdate();
            Log.i(TAG, "GroupMessage path columns changed_rows=" + changed_rows);
            return changed_rows;
        }
    }
}
