package com.spotlight.island.util

import android.content.Context
import android.os.Build
import android.view.WindowManager

/**
 * Geometry of the display cutout (front camera) as reported by the platform.
 *
 * Nothing here is hardcoded: the cutout bounds come from [WindowManager] on
 * Android 11+ and from the status-bar resource on older releases. The island is
 * positioned from these values at runtime, so the same build adapts to a
 * punch-hole, a waterdrop notch or no cutout at all.
 */
data class CutoutInfo(
    val present: Boolean,
    val left: Int,
    val top: Int,
    val right: Int,
    val bottom: Int,
    /** Height of the status bar; used as a fallback when no cutout is reported. */
    val safeTop: Int,
) {
    val width: Int get() = right - left
    val height: Int get() = bottom - top
    val centerX: Int get() = (left + right) / 2
    val centerY: Int get() = (top + bottom) / 2
}

object DisplayUtil {

    fun density(context: Context): Float = context.resources.displayMetrics.density

    fun dp(context: Context, dp: Float): Float = dp * density(context)

    fun screenWidthPx(context: Context): Int = context.resources.displayMetrics.widthPixels

    fun screenHeightPx(context: Context): Int = context.resources.displayMetrics.heightPixels

    fun statusBarHeightPx(context: Context): Int {
        val res = context.resources
        val id = res.getIdentifier("status_bar_height", "dimen", "android")
        return if (id > 0) res.getDimensionPixelSize(id) else (24f * density(context)).toInt()
    }

    /**
     * Returns the camera cutout rectangle. On Android 11+ this is read from the
     * window metrics insets; on Android 9/10 it is approximated by the status bar
     * because a service has no activity insets to read. Callers treat the result as
     * "best available geometry", never as a fixed size.
     */
    fun detectCutout(context: Context): CutoutInfo {
        val screenWidth = screenWidthPx(context)
        val statusBar = statusBarHeightPx(context)
        var left = 0
        var top = 0
        var right = screenWidth
        var bottom = statusBar
        var present = false

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            val wm = context.getSystemService(Context.WINDOW_SERVICE) as WindowManager
            val insets = wm.currentWindowMetrics.windowInsets
            val cutout = insets.displayCutout
            if (cutout != null && cutout.boundingRects.isNotEmpty()) {
                val rects = cutout.boundingRects
                val onTop = rects.filter { it.top <= statusBar }
                val chosen = onTop.maxByOrNull { it.width() * it.height() }
                    ?: rects.maxByOrNull { it.width() * it.height() }
                if (chosen != null) {
                    left = chosen.left
                    top = chosen.top
                    right = chosen.right
                    bottom = chosen.bottom
                    present = true
                }
            }
        }

        return CutoutInfo(
            present = present,
            left = left,
            top = top,
            right = right,
            bottom = bottom,
            safeTop = statusBar,
        )
    }
}
