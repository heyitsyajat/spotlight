package com.spotlight.island.monitors

import android.content.Context
import android.graphics.Bitmap
import android.media.session.MediaController
import android.media.session.MediaSessionManager
import android.os.Handler
import android.os.Looper
import com.spotlight.island.island.ActivityKind
import com.spotlight.island.island.IslandActivity
import com.spotlight.island.island.Priorities
import com.spotlight.island.service.IslandNotificationService
import com.spotlight.island.util.Accent

/**
 * Observes the system media sessions and publishes the current track as an
 * [IslandActivity]. Requires the user to have enabled notification access; without
 * it the monitor fails closed and simply publishes nothing.
 */
class MediaSessionMonitor(
    private val context: Context,
    private val onActivity: (IslandActivity?) -> Unit,
) {

    private val manager: MediaSessionManager? =
        context.getSystemService(Context.MEDIA_SESSION_SERVICE) as? MediaSessionManager

    private val mainHandler = Handler(Looper.getMainLooper())
    private var controllers: List<MediaController> = emptyList()
    private var selected: MediaController? = null

    private val sessionListener = MediaSessionManager.OnActiveSessionsChangedListener { list ->
        controllers = list ?: emptyList()
        selectBest()
    }

    private val callback = object : MediaController.Callback() {
        override fun onMetadataChanged(metadata: android.media.MediaMetadata?) {
            publish()
        }

        override fun onPlaybackStateChanged(state: android.media.session.PlaybackState?) {
            publish()
        }

        override fun onSessionDestroyed() {
            publish()
        }
    }

    fun start() {
        val mgr = manager ?: run {
            onActivity(null)
            return
        }
        if (!IslandNotificationService.isEnabled(context)) {
            onActivity(null)
            return
        }
        try {
            controllers = mgr.getActiveSessions(IslandNotificationService.componentName(context))
            mgr.addOnActiveSessionsChangedListener(
                sessionListener,
                IslandNotificationService.componentName(context),
                mainHandler,
            )
            selectBest()
        } catch (e: SecurityException) {
            // Notification access was revoked between the check and the call.
            controllers = emptyList()
            onActivity(null)
        } catch (e: Exception) {
            controllers = emptyList()
            onActivity(null)
        }
    }

    fun stop() {
        val mgr = manager ?: return
        try {
            mgr.removeOnActiveSessionsChangedListener(sessionListener)
        } catch (_: Exception) {
        }
        unregisterCallback()
        controllers = emptyList()
        selected = null
    }

    fun togglePlay() {
        val controller = selected ?: return
        val state = controller.playbackState?.state
        if (state == android.media.session.PlaybackState.STATE_PLAYING) {
            controller.transportControls?.pause()
        } else {
            controller.transportControls?.play()
        }
    }

    fun next() {
        selected?.transportControls?.skipToNext()
    }

    fun previous() {
        selected?.transportControls?.skipToPrevious()
    }

    private fun selectBest() {
        val best = controllers.firstOrNull { it.metadata != null } ?: controllers.firstOrNull()
        if (best !== selected) {
            unregisterCallback()
            selected = best
            best?.registerCallback(callback, mainHandler)
        }
        publish()
    }

    private fun unregisterCallback() {
        selected?.unregisterCallback(callback)
    }

    private fun publish() {
        val controller = selected
        if (controller == null) {
            onActivity(null)
            return
        }
        val metadata = controller.metadata
        if (metadata == null) {
            onActivity(null)
            return
        }

        val title = metadata.getString(android.media.MediaMetadata.METADATA_KEY_TITLE)
            ?.takeIf { it.isNotBlank() }
            ?: context.getString(com.spotlight.island.R.string.media_no_title)
        val artist = metadata.getString(android.media.MediaMetadata.METADATA_KEY_ARTIST)
            ?: metadata.getString(android.media.MediaMetadata.METADATA_KEY_ALBUM_ARTIST)
            ?: metadata.getString(android.media.MediaMetadata.METADATA_KEY_AUTHOR)

        val artwork: Bitmap? = metadata.getBitmap(android.media.MediaMetadata.METADATA_KEY_ALBUM_ART)
            ?: metadata.getBitmap(android.media.MediaMetadata.METADATA_KEY_ART)
            ?: metadata.getBitmap(android.media.MediaMetadata.METADATA_KEY_DISPLAY_ICON)

        val duration = metadata.getLong(android.media.MediaMetadata.METADATA_KEY_DURATION)
        val playback = controller.playbackState
        val playing = playback?.state == android.media.session.PlaybackState.STATE_PLAYING
        val position = playback?.position ?: 0L
        val accent = Accent.fromArtwork(artwork)

        val activity = IslandActivity(
            id = "media",
            kind = ActivityKind.MEDIA,
            priority = Priorities.MEDIA,
            title = title,
            subtitle = artist,
            artwork = artwork,
            accent = accent,
            positionMs = position.coerceAtLeast(0L),
            durationMs = duration.coerceAtLeast(0L),
            playing = playing,
            sticky = true,
        )
        onActivity(activity)
    }
}
