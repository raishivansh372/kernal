package com.fable.app

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.util.Log

/**
 * Starts [FableService] after device reboot so Fable is always ready.
 */
class BootReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action == Intent.ACTION_BOOT_COMPLETED) {
            Log.d("BootReceiver", "Boot completed — starting Fable")
            val serviceIntent = Intent(context, FableService::class.java)
            context.startForegroundService(serviceIntent)
        }
    }
}
