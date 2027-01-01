package com.spotlight.island.service

import android.content.ComponentName
import android.content.Context
import android.provider.Settings
import android.service.notification.NotificationListenerService
import android.service.notification.StatusBarNotification

/**
 * The notification listener has two jobs:
 *
 * 1. It is the component handed to [android.media.session.MediaSessionManager] so the
 *    island can read and control the active media session (a normal app cannot call
 *    getActiveSessions without it).
 * 2. It is the source of notification previews in the longer-term feature set.
 *
 * It never requests accessibility access and never reads notification content unless
 * the user explicitly grants notification access.
 */
class IslandNotificationService : NotificationListenerService() {

    override fun onListenerConnected() {
        super.onListenerConnected()
        NotificationRepository.connected = true
    }

    override fun onListenerDisconnected() {
        super.onListenerDisconnected()
        NotificationRepository.connected = false
    }

    override fun onNotificationPosted(sbn: StatusBarNotification?) {
        if (sbn == null) return
        NotificationRepository.onPosted(sbn)
    }

    override fun onNotificationRemoved(sbn: StatusBarNotification?) {
        if (sbn == null) return
        NotificationRepository.onRemoved(sbn.key)
    }

    companion object {
        fun componentName(context: Context): ComponentName =
            ComponentName(context, IslandNotificationService::class.java)

        /** True only when the user has actually enabled notification access. */
        fun isEnabled(context: Context): Boolean {
            val flat = Settings.Secure.getString(
                context.contentResolver,
                "enabled_notification_listeners",
            ) ?: return false
            if (flat.isEmpty()) return false
            return flat.split(":").any { entry ->
                val cn = ComponentName.unflattenFromString(entry)
                cn != null && cn.packageName == context.packageName
            }
        }
    }
}

/**
 * Minimal in-memory notification store. The island service subscribes to it once the
 * notification activity is implemented; keeping it separate avoids coupling the
 * listener lifecycle to the renderer.
 */
object NotificationRepository {
    @Volatile
    var connected: Boolean = false

    private val active = LinkedHashMap<String, StatusBarNotification>()

    @Synchronized
    fun onPosted(sbn: StatusBarNotification) {
        active[sbn.key] = sbn
    }

    @Synchronized
    fun onRemoved(key: String) {
        active.remove(key)
    }

    @Synchronized
    fun snapshot(): List<StatusBarNotification> = active.values.toList()
}
