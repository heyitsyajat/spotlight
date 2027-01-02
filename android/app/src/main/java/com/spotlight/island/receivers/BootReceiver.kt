package com.spotlight.island.receivers

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.provider.Settings
import android.util.Log
import com.spotlight.island.SpotlightApp
import com.spotlight.island.service.IslandService
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.launch

/**
 * Restarts the island after a reboot when the user had it enabled and has already
 * granted the overlay permission. If either is missing, it stays quiet rather than
 * throwing a background-start exception.
 *
 * Only the unlocked-boot broadcast is handled: the island needs the overlay
 * permission and the foreground-service notification, neither of which is
 * available before the user unlocks the device.
 */
class BootReceiver : BroadcastReceiver() {

    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action != Intent.ACTION_BOOT_COMPLETED) return

        val pending = goAsync()
        val app = context.applicationContext as? SpotlightApp
        if (app == null) {
            pending.finish()
            return
        }

        scope.launch {
            try {
                val settings = app.settingsRepository.current()
                if (settings.enabled && Settings.canDrawOverlays(context)) {
                    IslandService.start(context)
                }
            } catch (e: Exception) {
                Log.w("Spotlight", "Could not restart the island after boot", e)
            } finally {
                pending.finish()
            }
        }
    }

    private companion object {
        // A receiver instance lives only for one broadcast, so the job is short-lived;
        // goAsync keeps the process alive until it finishes.
        val scope = CoroutineScope(SupervisorJob() + Dispatchers.Default)
    }
}
