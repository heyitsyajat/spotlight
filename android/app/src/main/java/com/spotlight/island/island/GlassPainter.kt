package com.spotlight.island.island

import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Shader
import kotlin.math.max
import kotlin.math.min

/**
 * The Liquid Glass treatment for the island: a dark translucent body, a soft top
 * sheen, a thin light rim and a specular highlight coming from the top-left corner
 * (the light follows the pointer when one is supplied).
 */
object GlassPainter {

    fun draw(
        canvas: Canvas,
        rect: RectF,
        radius: Float,
        dark: Boolean,
        alpha: Float,
        specular: Float,
        lightX: Float = -1f,
        lightY: Float = -1f,
    ) {
        val a = alpha.coerceIn(0f, 1f)
        if (a <= 0.01f || rect.width() < 2f || rect.height() < 2f) return

        // Translucent body.
        val body = Paint(Paint.ANTI_ALIAS_FLAG)
        body.color = if (dark) {
            Color.argb((58 * a).toInt(), 12, 12, 18)
        } else {
            Color.argb((104 * a).toInt(), 255, 255, 255)
        }
        canvas.drawRoundRect(rect, radius, radius, body)

        // Soft sheen across the top half.
        val sheen = Paint(Paint.ANTI_ALIAS_FLAG)
        sheen.shader = LinearGradient(
            0f, rect.top, 0f, rect.top + rect.height() * 0.55f,
            Color.argb(((if (dark) 30 else 44) * a).toInt(), 255, 255, 255),
            Color.argb(0, 255, 255, 255),
            Shader.TileMode.CLAMP,
        )
        canvas.drawRoundRect(rect, radius, radius, sheen)

        // Specular highlight: a gradient stroke whose bright end sits at the light.
        if (specular > 0.01f) {
            val w = rect.width()
            val h = rect.height()
            val span = min(w, h) * 0.5f + max(w, h) * 0.20f
            var sx = rect.left
            var sy = rect.top
            if (lightX >= 0f && lightY >= 0f) {
                val dx = (lightX - 0.5f) * w
                val dy = (lightY - 0.5f) * h
                val len = Math.sqrt((dx * dx + dy * dy).toDouble()).toFloat()
                if (len > 0.5f) {
                    sx = rect.centerX() - (dx / len) * span * 0.5f
                    sy = rect.centerY() - (dy / len) * span * 0.5f
                }
            }
            val spec = Paint(Paint.ANTI_ALIAS_FLAG).apply {
                style = Paint.Style.STROKE
                strokeWidth = 1.8f
                shader = LinearGradient(
                    sx, sy, sx + span, sy + span,
                    Color.argb((165 * a * specular).toInt(), 255, 255, 255),
                    Color.argb(0, 255, 255, 255),
                    Shader.TileMode.CLAMP,
                )
            }
            canvas.drawRoundRect(rect, radius, radius, spec)
        }

        // Thin rim so the glass never looks like a flat black box.
        val rim = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            style = Paint.Style.STROKE
            strokeWidth = 1f
        }
        rim.color = Color.argb(((if (dark) 78 else 118) * a).toInt(), 255, 255, 255)
        canvas.drawRoundRect(rect, radius, radius, rim)
    }
}
