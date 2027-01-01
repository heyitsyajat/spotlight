package com.spotlight.island.service

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.Context
import android.content.Intent
import android.content.pm.ServiceInfo
import android.graphics.Color
import android.graphics.PixelFormat
import android.os.Build
import android.os.Handler
import android.os.IBinder
import android.os.Looper
import android.provider.Settings
import android.view.Gravity
import android.view.View
import android.view.WindowManager
import androidx.core.app.NotificationCompat
import com.spotlight.island.MainActivity
import com.spotlight.island.R
import com.spotlight.island.SpotlightApp
import com.spotlight.island.island.ActivityCoordinator
import com.spotlight.island.island.IslandAction
import com.spotlight.island.island.IslandActivity
import com.spotlight.island.island.IslandGeometry
import com.spotlight.island.island.IslandView
import com.spotlight.island.island.Priorities
import com.spotlight.island.monitors.MediaSessionMonitor
import com.spotlight.island.settings.IslandSettings
import com.spotlight.island.settings.SettingsRepository
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.launch

/**
 * Owns the island overlay and keeps it alive as a foreground service.
 *
 * The service does no polling: media arrives from [MediaSessionMonitor], the
 * overlay redraws only while springs or the equaliser are moving, and settings
 * changes arrive as a Flow from DataStore.
 */
class IslandService : Service() {

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main)
    private val mainHandler = Handler(Looper.getMainLooper())

    private lateinit var settingsRepository: SettingsRepository
    private val coordinator = ActivityCoordinator()

    private var settings: IslandSettings = IslandSettings()
    private var islandView: IslandView? = null
    private var scrimView: View? = null
    private var scrimParams: WindowManager.LayoutParams? = null
    private var mediaMonitor: MediaSessionMonitor? = null
    private var lastPrimaryId: String? = null

    private val collapseRunnable = Runnable { setExpanded(false) }

    override fun onCreate() {
        super.onCreate()
        settingsRepository = (application as SpotlightApp).settingsRepository
        createChannel()
        startForegroundCompat()
        mediaMonitor = MediaSessionMonitor(this) { activity -> onMediaActivity(activity) }

        scope.launch {
            settingsRepository.settings.collect { next ->
                settings = next
                applySettings()
            }
        }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        if (intent?.action == ACTION_COLLAPSE) setExpanded(false)
        if (intent?.action == ACTION_EXPAND) setExpanded(true)
        if (settings.enabled) {
            if (Settings.canDrawOverlays(this)) {
                ensureOverlay()
                mediaMonitor?.start()
            } else {
                removeOverlay()
            }
        }
        return START_STICKY
    }

    override fun onDestroy() {
        mainHandler.removeCallbacks(collapseRunnable)
        removeOverlay()
        mediaMonitor?.stop()
        scope.cancel()
        super.onDestroy()
    }

    override fun onBind(intent: Intent?): IBinder? = null

    // ------------------------------------------------------------------ setup

    private fun createChannel() {
        val channel = NotificationChannel(
            CHANNEL_ID,
            getString(R.string.channel_island_name),
            NotificationManager.IMPORTANCE_LOW,
        ).apply {
            description = getString(R.string.channel_island_desc)
            setShowBadge(false)
        }
        val nm = getSystemService(NotificationManager::class.java)
        nm.createNotificationChannel(channel)
    }

    private fun startForegroundCompat() {
        val tapIntent = PendingIntent.getActivity(
            this,
            0,
            Intent(this, MainActivity::class.java),
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT,
        )
        val notification: Notification = NotificationCompat.Builder(this, CHANNEL_ID)
            .setSmallIcon(R.drawable.ic_stat_island)
            .setContentTitle(getString(R.string.notif_island_title))
            .setContentText(getString(R.string.notif_island_text))
            .setOngoing(true)
            .setSilent(true)
            .setPriority(NotificationCompat.PRIORITY_LOW)
            .setContentIntent(tapIntent)
            .build()

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.UPSIDE_DOWN_CAKE) {
            startForeground(NOTIFICATION_ID, notification, ServiceInfo.FOREGROUND_SERVICE_TYPE_SPECIAL_USE)
        } else {
            startForeground(NOTIFICATION_ID, notification)
        }
    }

    private fun applySettings() {
        val view = islandView
        if (!settings.enabled) {
            removeOverlay()
            mediaMonitor?.stop()
            return
        }
        if (!Settings.canDrawOverlays(this)) {
            removeOverlay()
            return
        }
        if (view == null) {
            ensureOverlay()
            mediaMonitor?.start()
            return
        }
        view.settings = settings
        applyBlur()
        if (!settings.mediaEnabled) {
            coordinator.clear(ID_MEDIA)
            view.activity = coordinator.primary(System.currentTimeMillis())
        }
    }

    private fun applyBlur() {
        val view = islandView ?: return
        val lp = view.layoutParams as? WindowManager.LayoutParams ?: return
        val radius = if (settings.blur && settings.glass) BLUR_RADIUS else 0
        if (!setBlurRadius(lp, radius)) return
        val wm = getSystemService(WindowManager::class.java)
        wm.updateViewLayout(view, lp)
    }

    /**
     * Window blur behind an overlay is only reachable through a hidden layout-param field.
     * It is a visual nicety, so failure is ignored and the glass painter carries the look.
     */
    private fun setBlurRadius(lp: WindowManager.LayoutParams, radius: Int): Boolean {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.S) return false
        return try {
            val field = WindowManager.LayoutParams::class.java.getField("backgroundBlurRadius")
            field.setInt(lp, radius)
            true
        } catch (e: Throwable) {
            false
        }
    }

    // ---------------------------------------------------------------- overlay

    private fun ensureOverlay() {
        if (islandView != null) return
        val wm = getSystemService(WindowManager::class.java)

        // The scrim is added first so the island window sits above it.
        ensureScrim(wm)

        val view = IslandView(this)
        view.settings = settings
        view.activity = coordinator.primary(System.currentTimeMillis())
        view.onAction = { action -> handleAction(action) }

        val geometry = IslandGeometry(this)
        val size = geometry.compactSize(settings)
        val lp = WindowManager.LayoutParams(
            size.width.toInt().coerceAtLeast(1),
            size.height.toInt().coerceAtLeast(1),
            WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                or WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                or WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS
                or WindowManager.LayoutParams.FLAG_HARDWARE_ACCELERATED,
            PixelFormat.TRANSLUCENT,
        )
        lp.gravity = Gravity.TOP or Gravity.LEFT
        lp.x = geometry.leftFor(geometry.centerX(settings, size.width), size.width)
        lp.y = geometry.topFor(settings, size.height).toInt()
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            lp.layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
        }
        setBlurRadius(lp, if (settings.blur && settings.glass) BLUR_RADIUS else 0)
        wm.addView(view, lp)
        islandView = view
    }

    private fun ensureScrim(wm: WindowManager) {
        if (scrimView != null) return
        val view = View(this)
        view.setBackgroundColor(Color.TRANSPARENT)
        view.setOnClickListener { setExpanded(false) }
        val lp = WindowManager.LayoutParams(
            WindowManager.LayoutParams.MATCH_PARENT,
            WindowManager.LayoutParams.MATCH_PARENT,
            WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE
                or WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL
                or WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
                or WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
            PixelFormat.TRANSLUCENT,
        )
        lp.gravity = Gravity.TOP or Gravity.LEFT
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {
            lp.layoutInDisplayCutoutMode =
                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_ALWAYS
        }
        wm.addView(view, lp)
        scrimView = view
        scrimParams = lp
    }

    private fun removeOverlay() {
        val wm = getSystemService(WindowManager::class.java)
        islandView?.let {
            try {
                wm.removeView(it)
            } catch (_: Exception) {
            }
        }
        islandView = null
        scrimView?.let {
            try {
                wm.removeView(it)
            } catch (_: Exception) {
            }
        }
        scrimView = null
        scrimParams = null
    }

    private fun setExpanded(expanded: Boolean) {
        val view = islandView ?: return
        if (view.expanded == expanded) return
        view.expanded = expanded
        updateScrim(expanded)
        if (expanded) {
            mainHandler.removeCallbacks(collapseRunnable)
        }
    }

    private fun updateScrim(expanded: Boolean) {
        val scrim = scrimView ?: return
        val lp = scrimParams ?: return
        val wm = getSystemService(WindowManager::class.java)
        if (expanded) {
            scrim.setBackgroundColor(Color.argb(96, 0, 0, 0))
            lp.flags = lp.flags and WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE.inv()
        } else {
            scrim.setBackgroundColor(Color.TRANSPARENT)
            lp.flags = lp.flags or WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
        }
        wm.updateViewLayout(scrim, lp)
    }

    // --------------------------------------------------------------- activities

    private fun onMediaActivity(activity: IslandActivity?) {
        if (!settings.mediaEnabled) {
            coordinator.clear(ID_MEDIA)
        } else {
            coordinator.set(ID_MEDIA, activity)
        }
        applyPrimary()
    }

    private fun applyPrimary() {
        val now = System.currentTimeMillis()
        val primary = coordinator.primary(now)
        val view = islandView ?: return
        if (primary?.id != lastPrimaryId) {
            lastPrimaryId = primary?.id
            view.activity = primary
            if (primary != null && settings.autoExpandImportant && primary.priority >= Priorities.MEDIA) {
                setExpanded(true)
                mainHandler.removeCallbacks(collapseRunnable)
                mainHandler.postDelayed(collapseRunnable, AUTO_COLLAPSE_MS)
            }
        } else {
            view.activity = primary
        }
    }

    private fun handleAction(action: IslandAction) {
        when (action) {
            IslandAction.Expand -> setExpanded(true)
            IslandAction.Collapse -> setExpanded(false)
            IslandAction.TogglePlay -> mediaMonitor?.togglePlay()
            IslandAction.Next -> mediaMonitor?.next()
            IslandAction.Previous -> mediaMonitor?.previous()
        }
    }

    companion object {
        private const val CHANNEL_ID = "spotlight_island"
        private const val NOTIFICATION_ID = 1001
        private const val ID_MEDIA = "media"
        private const val BLUR_RADIUS = 28
        private const val AUTO_COLLAPSE_MS = 7000L

        private const val ACTION_EXPAND = "com.spotlight.island.action.EXPAND"
        private const val ACTION_COLLAPSE = "com.spotlight.island.action.COLLAPSE"

        fun start(context: Context) {
            val intent = Intent(context, IslandService::class.java)
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                context.startForegroundService(intent)
            } else {
                context.startService(intent)
            }
        }

        fun stop(context: Context) {
            context.stopService(Intent(context, IslandService::class.java))
        }

        fun expand(context: Context) {
            context.startService(
                Intent(context, IslandService::class.java).setAction(ACTION_EXPAND),
            )
        }

        fun collapse(context: Context) {
            context.startService(
                Intent(context, IslandService::class.java).setAction(ACTION_COLLAPSE),
            )
        }
    }
}
