package com.spotlight.island.island

import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF
import kotlin.math.min

/**
 * Original vector-style glyphs drawn directly on the island canvas.
 *
 * Everything is built from primitive shapes so it can be tinted with the accent
 * colour derived from album artwork and stays crisp at any density.
 */
object IconPainter {

    fun draw(canvas: Canvas, kind: ActivityKind, bounds: RectF, color: Int, stroke: Float) {
        if (bounds.width() <= 0f || bounds.height() <= 0f) return
        val p = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            this.color = color
            this.strokeWidth = stroke
            strokeCap = Paint.Cap.ROUND
            strokeJoin = Paint.Join.ROUND
            style = Paint.Style.FILL
        }
        val w = bounds.width()
        val h = bounds.height()
        val cx = bounds.centerX()
        val cy = bounds.centerY()

        when (kind) {
            ActivityKind.MEDIA -> {
                val r = min(w, h) * 0.16f
                canvas.drawCircle(bounds.left + w * 0.30f, bounds.top + h * 0.74f, r, p)
                canvas.drawCircle(bounds.left + w * 0.72f, bounds.top + h * 0.64f, r, p)
                val s = stroke * 1.1f
                canvas.drawRect(bounds.left + w * 0.30f - s / 2, bounds.top + h * 0.16f, bounds.left + w * 0.30f + s / 2, bounds.top + h * 0.74f, p)
                canvas.drawRect(bounds.left + w * 0.72f - s / 2, bounds.top + h * 0.16f, bounds.left + w * 0.72f + s / 2, bounds.top + h * 0.64f, p)
                canvas.drawRect(bounds.left + w * 0.30f, bounds.top + h * 0.16f, bounds.left + w * 0.72f + s / 2, bounds.top + h * 0.16f + s, p)
            }

            ActivityKind.TIMER -> {
                p.style = Paint.Style.STROKE
                canvas.drawCircle(cx, cy, min(w, h) * 0.36f, p)
                p.style = Paint.Style.FILL
                canvas.drawRect(cx - stroke / 2, cy - min(w, h) * 0.36f, cx + stroke / 2, cy, p)
                canvas.drawRect(cx, cy - stroke / 2, cx + min(w, h) * 0.22f, cy + stroke / 2, p)
            }

            ActivityKind.CHARGING -> {
                val top = bounds.top + h * 0.22f
                p.style = Paint.Style.STROKE
                canvas.drawRoundRect(bounds.left + w * 0.12f, top, bounds.left + w * 0.88f, bounds.top + h * 0.78f, w * 0.08f, w * 0.08f, p)
                p.style = Paint.Style.FILL
                canvas.drawRect(bounds.left + w * 0.36f, top - h * 0.10f, bounds.left + w * 0.64f, top, p)
                val bolt = Path().apply {
                    moveTo(cx + w * 0.04f, cy - h * 0.26f)
                    lineTo(cx - w * 0.16f, cy + h * 0.06f)
                    lineTo(cx - w * 0.01f, cy + h * 0.06f)
                    lineTo(cx - w * 0.04f, cy + h * 0.26f)
                    lineTo(cx + w * 0.16f, cy - h * 0.06f)
                    lineTo(cx + w * 0.01f, cy - h * 0.06f)
                    close()
                }
                canvas.drawPath(bolt, p)
            }

            ActivityKind.CALL -> {
                val r = min(w, h) * 0.16f
                p.style = Paint.Style.FILL
                canvas.drawCircle(bounds.left + w * 0.28f, bounds.top + h * 0.28f, r, p)
                canvas.drawCircle(bounds.left + w * 0.72f, bounds.top + h * 0.72f, r, p)
                p.style = Paint.Style.STROKE
                p.strokeWidth = stroke * 2.2f
                canvas.drawPath(Path().apply {
                    moveTo(bounds.left + w * 0.28f, bounds.top + h * 0.28f)
                    quadTo(cx, cy, bounds.left + w * 0.72f, bounds.top + h * 0.72f)
                }, p)
            }

            ActivityKind.NOTIFICATION -> {
                canvas.drawCircle(cx, bounds.top + h * 0.20f, stroke * 0.9f, p)
                canvas.drawRoundRect(
                    cx - w * 0.30f, bounds.top + h * 0.26f, cx + w * 0.30f, bounds.top + h * 0.72f,
                    w * 0.16f, w * 0.16f, p,
                )
                canvas.drawRect(cx - w * 0.36f, bounds.top + h * 0.70f, cx + w * 0.36f, bounds.top + h * 0.70f + stroke, p)
                canvas.drawCircle(cx, bounds.top + h * 0.86f, stroke * 0.9f, p)
            }

            ActivityKind.CAMERA -> {
                p.style = Paint.Style.STROKE
                canvas.drawRoundRect(
                    bounds.left + w * 0.08f, bounds.top + h * 0.22f,
                    bounds.left + w * 0.92f, bounds.top + h * 0.80f,
                    w * 0.14f, w * 0.14f, p,
                )
                p.style = Paint.Style.FILL
                canvas.drawRect(bounds.left + w * 0.38f, bounds.top + h * 0.10f, bounds.left + w * 0.62f, bounds.top + h * 0.22f, p)
                p.style = Paint.Style.STROKE
                canvas.drawCircle(cx, cy, w * 0.17f, p)
                p.style = Paint.Style.FILL
                canvas.drawCircle(bounds.left + w * 0.24f, bounds.top + h * 0.34f, stroke * 0.7f, p)
            }

            ActivityKind.MIC -> {
                p.style = Paint.Style.STROKE
                canvas.drawRoundRect(
                    cx - w * 0.18f, bounds.top + h * 0.12f, cx + w * 0.18f, bounds.top + h * 0.58f,
                    w * 0.18f, w * 0.18f, p,
                )
                canvas.drawArc(
                    RectF(cx - w * 0.30f, bounds.top + h * 0.40f, cx + w * 0.30f, bounds.top + h * 0.82f),
                    0f, 180f, false, p,
                )
                p.style = Paint.Style.FILL
                canvas.drawRect(cx - stroke / 2, bounds.top + h * 0.60f, cx + stroke / 2, bounds.top + h * 0.82f, p)
                canvas.drawRect(cx - w * 0.20f, bounds.top + h * 0.82f - stroke / 2, cx + w * 0.20f, bounds.top + h * 0.82f + stroke / 2, p)
            }

            ActivityKind.NAVIGATION -> {
                canvas.drawPath(Path().apply {
                    moveTo(cx, bounds.top + h * 0.08f)
                    lineTo(bounds.left + w * 0.92f, bounds.top + h * 0.60f)
                    lineTo(bounds.left + w * 0.58f, bounds.top + h * 0.68f)
                    lineTo(bounds.left + w * 0.42f, bounds.top + h * 0.92f)
                    lineTo(bounds.left + w * 0.36f, bounds.top + h * 0.64f)
                    lineTo(bounds.left + w * 0.08f, bounds.top + h * 0.40f)
                    close()
                }, p)
            }

            ActivityKind.CALENDAR -> {
                p.style = Paint.Style.STROKE
                val l = bounds.left + w * 0.12f
                val r = bounds.left + w * 0.88f
                val t = bounds.top + h * 0.16f
                val b = bounds.top + h * 0.84f
                canvas.drawRoundRect(l, t, r, b, w * 0.08f, w * 0.08f, p)
                p.style = Paint.Style.FILL
                canvas.drawRect(l + w * 0.14f, bounds.top + h * 0.06f, l + w * 0.14f + stroke, t + stroke, p)
                canvas.drawRect(r - w * 0.14f - stroke, bounds.top + h * 0.06f, r - w * 0.14f, t + stroke, p)
                canvas.drawRect(l + w * 0.10f, bounds.top + h * 0.42f, r - w * 0.10f, bounds.top + h * 0.42f + stroke, p)
                canvas.drawRect(l + w * 0.10f, bounds.top + h * 0.62f, l + w * 0.44f, bounds.top + h * 0.62f + stroke, p)
            }

            ActivityKind.BLUETOOTH -> {
                p.style = Paint.Style.STROKE
                val right = bounds.left + w * 0.82f
                canvas.drawPath(Path().apply {
                    moveTo(cx, bounds.top + h * 0.08f)
                    lineTo(cx, bounds.top + h * 0.92f)
                    moveTo(cx, bounds.top + h * 0.08f)
                    lineTo(right, bounds.top + h * 0.30f)
                    lineTo(cx, bounds.top + h * 0.50f)
                    moveTo(cx, bounds.top + h * 0.92f)
                    lineTo(right, bounds.top + h * 0.70f)
                    lineTo(cx, bounds.top + h * 0.50f)
                }, p)
            }

            ActivityKind.HEADPHONES -> {
                p.style = Paint.Style.STROKE
                canvas.drawArc(
                    RectF(bounds.left + w * 0.12f, bounds.top + h * 0.20f, bounds.left + w * 0.88f, bounds.top + h * 0.78f),
                    180f, 180f, false, p,
                )
                p.style = Paint.Style.FILL
                canvas.drawRoundRect(
                    bounds.left + w * 0.10f, bounds.top + h * 0.58f,
                    bounds.left + w * 0.28f, bounds.top + h * 0.90f,
                    stroke, stroke, p,
                )
                canvas.drawRoundRect(
                    bounds.left + w * 0.72f, bounds.top + h * 0.58f,
                    bounds.left + w * 0.90f, bounds.top + h * 0.90f,
                    stroke, stroke, p,
                )
            }

            ActivityKind.DOWNLOAD -> {
                canvas.drawRect(cx - stroke / 2, bounds.top + h * 0.10f, cx + stroke / 2, bounds.top + h * 0.55f, p)
                canvas.drawPath(Path().apply {
                    moveTo(cx - w * 0.22f, bounds.top + h * 0.42f)
                    lineTo(cx + w * 0.22f, bounds.top + h * 0.42f)
                    lineTo(cx, bounds.top + h * 0.66f)
                    close()
                }, p)
                canvas.drawRect(bounds.left + w * 0.14f, bounds.top + h * 0.78f, bounds.left + w * 0.86f, bounds.top + h * 0.78f + stroke, p)
                canvas.drawRect(bounds.left + w * 0.14f, bounds.top + h * 0.60f, bounds.left + w * 0.14f + stroke, bounds.top + h * 0.78f, p)
                canvas.drawRect(bounds.left + w * 0.86f, bounds.top + h * 0.60f, bounds.left + w * 0.86f + stroke, bounds.top + h * 0.78f, p)
            }

            ActivityKind.ALARM -> {
                p.style = Paint.Style.STROKE
                canvas.drawCircle(cx, cy, min(w, h) * 0.32f, p)
                p.style = Paint.Style.FILL
                canvas.drawRect(cx - stroke / 2, cy - min(w, h) * 0.32f, cx + stroke / 2, cy, p)
                canvas.drawRect(cx, cy - stroke / 2, cx + min(w, h) * 0.20f, cy + stroke / 2, p)
                canvas.drawCircle(bounds.left + w * 0.16f, bounds.top + h * 0.22f, stroke * 0.9f, p)
                canvas.drawCircle(bounds.left + w * 0.84f, bounds.top + h * 0.22f, stroke * 0.9f, p)
            }

            ActivityKind.HOTSPOT -> {
                p.style = Paint.Style.STROKE
                canvas.drawArc(
                    RectF(cx - w * 0.30f, bounds.top + h * 0.16f, cx + w * 0.30f, bounds.top + h * 0.76f),
                    200f, 140f, false, p,
                )
                canvas.drawArc(
                    RectF(cx - w * 0.46f, bounds.top + h * 0.32f, cx + w * 0.46f, bounds.top + h * 0.92f),
                    200f, 140f, false, p,
                )
                p.style = Paint.Style.FILL
                canvas.drawCircle(cx, bounds.top + h * 0.80f, stroke * 0.9f, p)
            }

            ActivityKind.GENERIC -> {
                p.style = Paint.Style.STROKE
                canvas.drawCircle(cx, cy, min(w, h) * 0.34f, p)
                p.style = Paint.Style.FILL
                canvas.drawCircle(cx, cy, min(w, h) * 0.14f, p)
            }
        }
    }
}
