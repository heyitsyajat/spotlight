package com.spotlight.island.util

import android.graphics.Bitmap
import android.graphics.Color

/**
 * Derives a lively accent colour from album artwork, in the same spirit as the
 * Windows Dynamic Island (progress bars and remaining time take the cover colour).
 */
object Accent {

    fun fromArtwork(bitmap: Bitmap?): Int? {
        if (bitmap == null || bitmap.isRecycled) return null
        val w = minOf(bitmap.width, 16)
        val h = minOf(bitmap.height, 16)
        if (w <= 0 || h <= 0) return null

        val scaled = Bitmap.createScaledBitmap(bitmap, w, h, true)
        var r = 0L
        var g = 0L
        var b = 0L
        var n = 0L
        for (x in 0 until w) {
            for (y in 0 until h) {
                val c = scaled.getPixel(x, y)
                if (Color.alpha(c) < 32) continue
                r += Color.red(c)
                g += Color.green(c)
                b += Color.blue(c)
                n++
            }
        }
        if (scaled !== bitmap) scaled.recycle()
        if (n == 0L) return null

        val fr = (r / n).toInt()
        val fg = (g / n).toInt()
        val fb = (b / n).toInt()
        val maxChannel = maxOf(fr, fg, fb).coerceAtLeast(1)
        val k = 225f / maxChannel
        return Color.rgb(
            (fr * k).toInt().coerceIn(0, 255),
            (fg * k).toInt().coerceIn(0, 255),
            (fb * k).toInt().coerceIn(0, 255),
        )
    }
}
