package com.spotlight.island.island

import android.graphics.Bitmap

enum class ActivityKind {
    MEDIA,
    TIMER,
    CHARGING,
    CALL,
    NOTIFICATION,
    CAMERA,
    MIC,
    NAVIGATION,
    CALENDAR,
    BLUETOOTH,
    HEADPHONES,
    HOTSPOT,
    DOWNLOAD,
    ALARM,
    GENERIC,
}

/** Higher numbers win when several activities are live at once. */
object Priorities {
    const val CALL = 200
    const val ALARM = 150
    const val NAVIGATION = 110
    const val MEDIA = 100
    const val PRIVACY = 90
    const val TIMER = 80
    const val CHARGING = 70
    const val NOTIFICATION = 60
    const val DOWNLOAD = 50
    const val CALENDAR = 50
    const val BLUETOOTH = 40
    const val HEADPHONES = 30
    const val HOTSPOT = 20
    const val GENERIC = 10
}

/**
 * One live activity shown by the island. It is a plain value type so the render
 * loop can draw it without touching any monitor.
 */
data class IslandActivity(
    val id: String,
    val kind: ActivityKind,
    val priority: Int,
    val title: String,
    val subtitle: String? = null,
    val artwork: Bitmap? = null,
    val accent: Int? = null,
    /** 0..1 when the activity has a determinate progress. */
    val progress: Float? = null,
    /** Playback position and total duration in milliseconds, when known. */
    val positionMs: Long = 0L,
    val durationMs: Long = 0L,
    val playing: Boolean? = null,
    /** Wall-clock deadline; null means the activity stays until cleared. */
    val expiresAt: Long? = null,
    val sticky: Boolean = false,
    val expandedHeightDp: Int = 232,
) {
    fun isExpired(now: Long): Boolean = expiresAt != null && now >= expiresAt

    /** Progress fraction, falling back to position/duration when not supplied. */
    fun progressFraction(): Float {
        progress?.let { return it.coerceIn(0f, 1f) }
        if (durationMs > 0L) return (positionMs.toFloat() / durationMs.toFloat()).coerceIn(0f, 1f)
        return 0f
    }
}
