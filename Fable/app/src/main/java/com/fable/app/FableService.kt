package com.fable.app

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.Service
import android.content.Intent
import android.os.IBinder
import android.util.Log
import androidx.core.app.NotificationCompat
import androidx.core.app.ServiceCompat

/**
 * Foreground service that keeps Fable alive in the background.
 * Receives chat messages via intent extras and routes them to [FableBrain].
 */
class FableService : Service() {

    companion object {
        private const val TAG = "FableService"
        private const val CHANNEL_ID = "fable_channel"
        private const val NOTIFICATION_ID = 1

        // Backward-compatible with the original JarvisService contract:
        // accepts both the legacy "message" extra and the new "fable_message" extra.
        const val EXTRA_MESSAGE = "fable_message"
        const val EXTRA_MESSAGE_LEGACY = "message"
    }

    private val brain = FableBrain()

    override fun onCreate() {
        super.onCreate()
        createNotificationChannel()
        startForeground(NOTIFICATION_ID, buildNotification())
        Log.d(TAG, "FableService started")
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        // Accept both the new "fable_message" extra and the legacy "message" extra
        // from the original JarvisService contract.
        val message = intent?.getStringExtra(EXTRA_MESSAGE)
            ?: intent?.getStringExtra(EXTRA_MESSAGE_LEGACY)
        if (!message.isNullOrEmpty()) {
            Log.d(TAG, "Message received: $message")
            brain.getReply(message) { reply ->
                // Broadcast the reply so the UI can pick it up (or handle offline)
                val resultIntent = Intent("com.fable.app.REPLY").apply {
                    putExtra("reply", reply)
                    putExtra("original", message)
                    setPackage(packageName)
                }
                sendBroadcast(resultIntent)
            }
        }
        return START_STICKY
    }

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onDestroy() {
        super.onDestroy()
        Log.d(TAG, "FableService destroyed")
    }

    private fun createNotificationChannel() {
        val channel = NotificationChannel(
            CHANNEL_ID,
            getString(R.string.fable_channel_name),
            NotificationManager.IMPORTANCE_LOW
        ).apply {
            description = getString(R.string.fable_channel_desc)
        }
        val manager = getSystemService(NotificationManager::class.java)
        manager.createNotificationChannel(channel)
    }

    private fun buildNotification(): Notification {
        return NotificationCompat.Builder(this, CHANNEL_ID)
            .setContentTitle("Fable")
            .setContentText("Your AI assistant is active")
            .setSmallIcon(android.R.drawable.ic_dialog_info)
            .setOngoing(true)
            .setPriority(NotificationCompat.PRIORITY_LOW)
            .build()
    }
}
