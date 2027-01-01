package com.spotlight.island.island

import android.content.Context
import com.spotlight.island.settings.IslandSettings
import com.spotlight.island.settings.IslandStyle
import com.spotlight.island.util.CutoutInfo
import com.spotlight.island.util.DisplayUtil
import kotlin.math.max
import kotlin.math.min

data class SizeF(val width: Float, val height: Float)

/**
 * Turns the platform-reported cutout geometry plus user settings into pixel sizes
 * and positions for the compact and expanded island.
 *
 * No dimension is fixed: everything derives from [DisplayUtil.detectCutout] at
 * runtime. Settings only act as overrides (offset, explicit width/height, radius),
 * which exist because OEM cutouts vary and the user may want to fine-tune.
 */
class IslandGeometry(private val context: Context) {

    private val cutout: CutoutInfo = DisplayUtil.detectCutout(context)
    private val density: Float = DisplayUtil.density(context)
    private val screenWidth: Int = DisplayUtil.screenWidthPx(context)
    private val screenHeight: Int = DisplayUtil.screenHeightPx(context)

    val cutoutInfo: CutoutInfo get() = cutout

    fun compactSize(s: IslandSettings): SizeF {
        val minWidth = DisplayUtil.dp(context, 116f)
        val minHeight = DisplayUtil.dp(context, 40f)
        val width = if (s.widthDp > 0) {
            DisplayUtil.dp(context, s.widthDp.toFloat())
        } else {
            max(minWidth, cutout.width + DisplayUtil.dp(context, 32f))
        }
        val height = if (s.heightDp > 0) {
            DisplayUtil.dp(context, s.heightDp.toFloat())
        } else {
            max(minHeight, cutout.height + DisplayUtil.dp(context, 18f))
        }
        return SizeF(width, height)
    }

    fun expandedSize(s: IslandSettings): SizeF {
        val maxWidth = screenWidth - DisplayUtil.dp(context, 28f)
        val width = min(DisplayUtil.dp(context, 360f), maxWidth).coerceAtLeast(
            DisplayUtil.dp(context, 260f),
        )
        val height = DisplayUtil.dp(context, s.expandedHeightDp.toFloat())
        return SizeF(width, height)
    }

    fun compactRadius(s: IslandSettings, heightPx: Float): Float = when (s.style) {
        IslandStyle.NOTCH -> heightPx * 0.42f
        else -> heightPx / 2f
    }

    fun expandedRadius(s: IslandSettings): Float {
        val manual = if (s.cornerRadiusDp > 0) DisplayUtil.dp(context, s.cornerRadiusDp.toFloat()) else 0f
        val height = DisplayUtil.dp(context, s.expandedHeightDp.toFloat())
        return if (manual > 0f) min(manual, height / 2f) else DisplayUtil.dp(context, 34f)
    }

    /** Horizontal centre of the island, clamped so the pill stays on screen. */
    fun centerX(s: IslandSettings, widthPx: Float): Int {
        val margin = DisplayUtil.dp(context, 6f)
        val raw = cutout.centerX + DisplayUtil.dp(context, s.offsetXDp.toFloat())
        val minCx = widthPx / 2f + margin
        val maxCx = screenWidth - widthPx / 2f - margin
        return if (maxCx <= minCx) screenWidth / 2 else raw.toInt().coerceIn(minCx.toInt(), maxCx.toInt())
    }

    /** Top edge of the island. The expanded state keeps the same top as compact. */
    fun topFor(s: IslandSettings, heightPx: Float): Int {
        val base = if (cutout.present) {
            // Centre the pill on the camera when it fits; otherwise anchor to the top.
            (cutout.centerY - heightPx / 2f).toInt().coerceAtLeast(0)
        } else {
            ((cutout.safeTop - heightPx) / 2f).toInt().coerceAtLeast(0)
        }
        val offset = DisplayUtil.dp(context, s.offsetYDp.toFloat()).toInt()
        return (base + offset).coerceAtLeast(0)
    }

    fun leftFor(centerX: Int, widthPx: Float): Int = (centerX - widthPx / 2f).toInt()

    /** True when the compact island should be hidden because there is no activity. */
    fun shouldHideWhenIdle(s: IslandSettings): Boolean = s.style == IslandStyle.ON_ACTIVITY

    fun screenWidthPx(): Int = screenWidth

    fun screenHeightPx(): Int = screenHeight

    fun density(): Float = density
}
