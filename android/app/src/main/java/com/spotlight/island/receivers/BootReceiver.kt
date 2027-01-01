package com.spotlight.island.receivers

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.provider.Settings
import android.util.Log
import com.spotlight.island.SpotlightApp
import com.spotlight.island.service.IslandService
import kotlinx.coroutines.runBlocking

/**
 * Restarts the island after a reboot when the user had it enabled and has already
 * granted the overlay permission. If either is missing, it stays quiet rather than
 * throwing a background-start exception.
 */
class BootReceiver : BroadcastReceiver() {

    override fun onReceive(context: Context, intent: Intent) {
        val action = intent.action ?: return
        if (action != Intent.ACTION_BOOT_COMPLETED &&
            action != Intent.ACTION_LOCKED_BOOT_COMPLETED
        ) return

        val app = context.applicationContext as? SpotlightApp ?: return
        val settings = runBlocking { app.settingsRepository.current() }
        if (!settings.enabled) return
        if (!Settings.canDrawOverlays(context)) return

        try {
            IslandService.start(context)
        } catch (e: Exception) {
            Log.w("Spotlight", "Could not restart the island after boot", e)
        }
    }
}
