package com.spotlight.island.island

import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapShader
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Matrix
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Shader
import android.text.TextPaint
import android.text.TextUtils
import android.view.Choreographer
import android.view.MotionEvent
import android.view.View
import android.view.ViewConfiguration
import android.view.WindowManager
import com.spotlight.island.settings.IslandSettings
import com.spotlight.island.util.DisplayUtil
import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min

/** User actions the island can emit. */
sealed interface IslandAction {
    data object Expand : IslandAction
    data object Collapse : IslandAction
    data object TogglePlay : IslandAction
    data object Next : IslandAction
    data object Previous : IslandAction
}

/**
 * The Dynamic Island itself: a single window-sized custom view.
 *
 * Width, height, corner radius and the compact/expanded cross-fade are driven by
 * springs, so opening, closing and switching activities all move as one continuous
 * piece. The window layout parameters are updated every frame to match the
 * animated pill, which keeps the touch region exactly on the visible island.
 */
class IslandView @JvmOverloads constructor(
    context: Context,
    attrs: android.util.AttributeSet? = null,
) : View(context, attrs) {

    var settings: IslandSettings = IslandSettings()
        set(value) {
            field = value
            if (value.reduceMotion) snapAll() else {
                applyTargets()
                ensureRunning()
            }
        }

    var activity: IslandActivity? = null
        set(value) {
            val changed = field?.id != value?.id
            field = value
            if (changed) {
                switchSpring.snap(0f)
                switchSpring.target = 1f
            }
            applyTargets()
            if (settings.reduceMotion) snapAll() else ensureRunning()
        }

    var expanded: Boolean = false
        set(value) {
            if (field == value) return
            field = value
            applyTargets()
            if (settings.reduceMotion) snapAll() else ensureRunning()
        }

    /** Called for taps and media-control hits. */
    var onAction: ((IslandAction) -> Unit)? = null

    private val geometry = IslandGeometry(context)

    private val widthSpring = Spring(0f)
    private val heightSpring = Spring(0f)
    private val radiusSpring = Spring(0f)
    private val expandSpring = Spring(0f)
    private val switchSpring = Spring(1f)
    private val idleSpring = Spring(1f)
    private val pressSpring = Spring(1f)

    private val glassRect = RectF()
    private val artRect = RectF()
    private val hitPrev = RectF()
    private val hitPlay = RectF()
    private val hitNext = RectF()

    private val textPaint = TextPaint(Paint.ANTI_ALIAS_FLAG)
    private val fillPaint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val strokePaint = Paint(Paint.ANTI_ALIAS_FLAG)

    private val choreographer = Choreographer.getInstance()
    private var running = false
    private var lastNanos = 0L
    private var lastContinuousDraw = 0L

    private var downX = 0f
    private var downY = 0f
    private var downTime = 0L
    private var pressed = false

    private val touchSlop = ViewConfiguration.get(context).scaledTouchSlop
    private val longPressTimeout = ViewConfiguration.get(context).longPressTimeout.toLong()

    private val frameCallback = object : Choreographer.FrameCallback {
        override fun doFrame(frameTimeNanos: Long) {
            if (!running) return
            val dt = if (lastNanos == 0L) 1f / 60f else (frameTimeNanos - lastNanos) / 1_000_000_000f
            lastNanos = frameTimeNanos

            val moving = step(dt)
            val continuous = needsContinuous()
            if (moving || continuous) {
                if (!moving && frameTimeNanos - lastContinuousDraw < 33_000_000L) {
                    // Continuous animation (equaliser) throttled to ~30 fps.
                    choreographer.postFrameCallback(this)
                    return
                }
                lastContinuousDraw = frameTimeNanos
                invalidate()
                choreographer.postFrameCallback(this)
            } else {
                running = false
                lastNanos = 0L
                lastContinuousDraw = 0L
                invalidate()
            }
        }
    }

    override fun onAttachedToWindow() {
        super.onAttachedToWindow()
        val compact = geometry.compactSize(settings)
        val initialWidth = if (width > 0) width.toFloat() else compact.width
        val initialHeight = if (height > 0) height.toFloat() else compact.height
        widthSpring.snap(initialWidth)
        heightSpring.snap(initialHeight)
        radiusSpring.snap(geometry.compactRadius(settings, initialHeight))
        expandSpring.snap(if (expanded) 1f else 0f)
        switchSpring.snap(1f)
        idleSpring.snap(1f)
        pressSpring.snap(1f)
        applyTargets()
    }

    override fun onDetachedFromWindow() {
        running = false
        super.onDetachedFromWindow()
    }

    override fun onDraw(canvas: Canvas) {
        val w = widthSpring.value
        val h = heightSpring.value
        if (w < 2f || h < 2f) return
        val radius = radiusSpring.value.coerceIn(0f, min(w, h) / 2f)
        val idle = idleSpring.value
        val switch = switchSpring.value

        glassRect.set(0f, 0f, w, h)
        val press = pressSpring.value
        if (abs(press - 1f) > 0.001f) {
            canvas.save()
            canvas.scale(press, press, w / 2f, h / 2f)
        }

        GlassPainter.draw(
            canvas = canvas,
            rect = glassRect,
            radius = radius,
            dark = true,
            alpha = settings.transparency * idle,
            specular = if (settings.glass) 1f else 0f,
        )

        val act = activity
        if (act != null) {
            val e = expandSpring.value
            val compactAlpha = (1f - e) * idle * switch
            val expandedAlpha = e * idle * switch
            if (compactAlpha > 0.01f) drawCompact(canvas, w, h, radius, compactAlpha, act)
            if (expandedAlpha > 0.01f) drawExpanded(canvas, w, h, radius, expandedAlpha, act)
        }

        if (abs(press - 1f) > 0.001f) canvas.restore()
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                downX = event.x
                downY = event.y
                downTime = event.eventTime
                pressed = true
                pressSpring.target = 0.97f
                ensureRunning()
                return true
            }

            MotionEvent.ACTION_UP -> {
                val dt = event.eventTime - downTime
                val dist = max(abs(event.x - downX), abs(event.y - downY))
                if (pressed && dist < touchSlop && dt < longPressTimeout) {
                    handleTap(event.x, event.y)
                }
                pressed = false
                pressSpring.target = 1f
                ensureRunning()
                return true
            }

            MotionEvent.ACTION_CANCEL -> {
                pressed = false
                pressSpring.target = 1f
                ensureRunning()
                return true
            }
        }
        return super.onTouchEvent(event)
    }

    private fun handleTap(x: Float, y: Float) {
        if (expanded) {
            if (hitPrev.contains(x, y)) {
                onAction?.invoke(IslandAction.Previous)
                return
            }
            if (hitNext.contains(x, y)) {
                onAction?.invoke(IslandAction.Next)
                return
            }
            if (hitPlay.contains(x, y)) {
                onAction?.invoke(IslandAction.TogglePlay)
                return
            }
            onAction?.invoke(IslandAction.Collapse)
        } else {
            onAction?.invoke(IslandAction.Expand)
        }
    }

    // ---------------------------------------------------------------- drawing

    private fun drawCompact(canvas: Canvas, w: Float, h: Float, radius: Float, alpha: Float, act: IslandActivity) {
        val pad = dp(9f)
        val cy = h / 2f
        val accent = act.accent ?: Color.parseColor("#FF8E9BFF")

        if (act.kind == ActivityKind.MEDIA && act.artwork != null) {
            val size = h - dp(12f)
            artRect.set(pad, cy - size / 2f, pad + size, cy + size / 2f)
            drawArtwork(canvas, artRect, accent, alpha)
            val textLeft = artRect.right + dp(10f)
            val textRight = w - pad - dp(18f)
            drawTwoLines(canvas, act.title, act.subtitle, textLeft, textRight, cy, accent, alpha)
            drawEqualizer(canvas, RectF(w - pad - dp(14f), cy - dp(8f), w - pad, cy + dp(8f)), accent, alpha)
        } else {
            val iconSize = h - dp(16f)
            val iconRect = RectF(pad, cy - iconSize / 2f, pad + iconSize, cy + iconSize / 2f)
            IconPainter.draw(canvas, act.kind, iconRect, Color.WHITE, dp(1.6f))
            drawTwoLines(canvas, act.title, act.subtitle, iconRect.right + dp(10f), w - pad, cy, accent, alpha)
            val compactProgress = act.progressFraction()
            if (compactProgress > 0f) {
                drawProgressBar(canvas, RectF(iconRect.right + dp(10f), h - dp(6f), w - pad, h - dp(3f)), compactProgress, accent, alpha)
            }
        }
    }

    private fun drawExpanded(canvas: Canvas, w: Float, h: Float, radius: Float, alpha: Float, act: IslandActivity) {
        val pad = dp(18f)
        val accent = act.accent ?: Color.parseColor("#FF8E9BFF")

        if (act.kind == ActivityKind.MEDIA) {
            val artSize = dp(62f)
            artRect.set(pad, pad, pad + artSize, pad + artSize)
            if (act.artwork != null) drawArtwork(canvas, artRect, accent, alpha)
            else {
                fillPaint.color = Color.argb((60 * alpha).toInt(), 255, 255, 255)
                canvas.drawRoundRect(artRect, dp(12f), dp(12f), fillPaint)
                IconPainter.draw(canvas, ActivityKind.MEDIA, artRect, Color.argb((200 * alpha).toInt(), 255, 255, 255), dp(2f))
            }

            val textLeft = artRect.right + dp(14f)
            val textRight = w - pad
            drawTwoLines(canvas, act.title, act.subtitle, textLeft, textRight, artRect.centerY(), accent, alpha)

            val barTop = artRect.bottom + dp(18f)
            val barRect = RectF(pad, barTop, w - pad, barTop + dp(4f))
            val progress = act.progressFraction()
            drawProgressBar(canvas, barRect, progress, accent, alpha)

            val timesY = barRect.bottom + dp(15f)
            drawTimeLabels(canvas, act.positionMs, act.durationMs, pad, w - pad, timesY, alpha)

            val controlsY = timesY + dp(22f)
            val cx = w / 2f
            val r = dp(15f)
            hitPrev.set(cx - dp(46f) - r, controlsY - r, cx - dp(46f) + r, controlsY + r)
            hitPlay.set(cx - r, controlsY - r, cx + r, controlsY + r)
            hitNext.set(cx + dp(46f) - r, controlsY - r, cx + dp(46f) + r, controlsY + r)
            drawMediaControls(canvas, hitPrev, hitPlay, hitNext, act.playing == true, accent, alpha)
        } else {
            val iconSize = dp(30f)
            val iconRect = RectF(pad, pad, pad + iconSize, pad + iconSize)
            IconPainter.draw(canvas, act.kind, iconRect, Color.WHITE, dp(1.6f))
            drawTwoLines(canvas, act.title, act.subtitle, iconRect.right + dp(12f), w - pad, iconRect.centerY(), accent, alpha)
            val genericProgress = act.progressFraction()
            if (genericProgress > 0f) {
                val barTop = iconRect.bottom + dp(20f)
                drawProgressBar(canvas, RectF(pad, barTop, w - pad, barTop + dp(4f)), genericProgress, accent, alpha)
            }
        }
    }

    private fun drawTwoLines(
        canvas: Canvas,
        title: String,
        subtitle: String?,
        left: Float,
        right: Float,
        centerY: Float,
        accent: Int,
        alpha: Float,
    ) {
        val width = (right - left).coerceAtLeast(1f)
        val hasSubtitle = !subtitle.isNullOrBlank()

        textPaint.textSize = dp(12.5f)
        textPaint.isFakeBoldText = true
        textPaint.color = Color.argb((255 * alpha).toInt(), 255, 255, 255)
        val t = TextUtils.ellipsize(title, textPaint, width, TextUtils.TruncateAt.END)
        val titleY = if (hasSubtitle) centerY - dp(1f) else centerY + dp(4f)
        canvas.drawText(t, 0, t.length, left, titleY, textPaint)

        if (hasSubtitle) {
            textPaint.textSize = dp(10.5f)
            textPaint.isFakeBoldText = false
            textPaint.color = Color.argb((185 * alpha).toInt(), 205, 208, 220)
            val s = TextUtils.ellipsize(subtitle, textPaint, width, TextUtils.TruncateAt.END)
            canvas.drawText(s, 0, s.length, left, centerY + dp(13f), textPaint)
        }
    }

    private fun drawTimeLabels(canvas: Canvas, positionMs: Long, durationMs: Long, left: Float, right: Float, y: Float, alpha: Float) {
        textPaint.textSize = dp(10.5f)
        textPaint.isFakeBoldText = false
        textPaint.color = Color.argb((190 * alpha).toInt(), 220, 222, 232)
        val elapsed = formatTime(positionMs)
        val remaining = if (durationMs > 0L) "-${formatTime((durationMs - positionMs).coerceAtLeast(0L))}" else "--:--"
        canvas.drawText(elapsed, left, y, textPaint)
        val tw = textPaint.measureText(remaining)
        canvas.drawText(remaining, right - tw, y, textPaint)
    }

    private fun formatTime(ms: Long): String {
        val totalSeconds = (ms / 1000L).coerceAtLeast(0L)
        val minutes = totalSeconds / 60L
        val seconds = totalSeconds % 60L
        return "%d:%02d".format(minutes, seconds)
    }

    private fun drawProgressBar(canvas: Canvas, rect: RectF, progress: Float, accent: Int, alpha: Float) {
        val p = (progress.coerceIn(0f, 1f))
        fillPaint.color = Color.argb((70 * alpha).toInt(), 255, 255, 255)
        canvas.drawRoundRect(rect, rect.height() / 2f, rect.height() / 2f, fillPaint)
        val fill = RectF(rect.left, rect.top, rect.left + rect.width() * p, rect.bottom)
        fillPaint.color = Color.argb((235 * alpha).toInt(), Color.red(accent), Color.green(accent), Color.blue(accent))
        canvas.drawRoundRect(fill, fill.height() / 2f, fill.height() / 2f, fillPaint)
    }

    private fun drawEqualizer(canvas: Canvas, rect: RectF, accent: Int, alpha: Float) {
        val now = System.nanoTime() / 1_000_000L
        val t = now / 1000f
        val barWidth = rect.width() / 5f
        val heights = floatArrayOf(0.55f, 1f, 0.75f, 0.9f)
        val freqs = floatArrayOf(7.3f, 9.1f, 5.7f, 8.3f)
        val phases = floatArrayOf(0.3f, 1.9f, 3.1f, 4.4f)
        val playing = activity?.playing != false
        fillPaint.color = Color.argb((230 * alpha).toInt(), Color.red(accent), Color.green(accent), Color.blue(accent))
        for (i in 0 until 4) {
            val level = if (playing) 0.35f + 0.65f * abs(kotlin.math.sin(t * freqs[i] + phases[i])) else 0.3f
            val bh = rect.height() * heights[i] * level
            val left = rect.left + i * barWidth + barWidth * 0.18f
            canvas.drawRoundRect(
                left, rect.centerY() - bh / 2f,
                left + barWidth * 0.64f, rect.centerY() + bh / 2f,
                barWidth * 0.3f, barWidth * 0.3f, fillPaint,
            )
        }
    }

    private fun drawMediaControls(canvas: Canvas, prev: RectF, play: RectF, next: RectF, playing: Boolean, accent: Int, alpha: Float) {
        drawPrevGlyph(canvas, prev, alpha)
        drawNextGlyph(canvas, next, alpha)

        // Play/pause inside a soft accent disc.
        fillPaint.color = Color.argb((44 * alpha).toInt(), Color.red(accent), Color.green(accent), Color.blue(accent))
        canvas.drawCircle(play.centerX(), play.centerY(), play.width() / 2f, fillPaint)
        if (playing) drawPauseGlyph(canvas, play, Color.argb((240 * alpha).toInt(), 255, 255, 255))
        else drawPlayGlyph(canvas, play, Color.argb((240 * alpha).toInt(), 255, 255, 255))
    }

    private fun drawPrevGlyph(canvas: Canvas, rect: RectF, alpha: Float) {
        fillPaint.color = Color.argb((235 * alpha).toInt(), 255, 255, 255)
        val cx = rect.centerX()
        val cy = rect.centerY()
        val s = rect.width() * 0.18f
        canvas.drawRect(cx - s * 1.6f, cy - s * 1.6f, cx - s * 0.9f, cy + s * 1.6f, fillPaint)
        val path = android.graphics.Path().apply {
            moveTo(cx + s * 1.1f, cy - s * 1.6f)
            lineTo(cx - s * 0.2f, cy)
            lineTo(cx + s * 1.1f, cy + s * 1.6f)
            close()
        }
        canvas.drawPath(path, fillPaint)
    }

    private fun drawNextGlyph(canvas: Canvas, rect: RectF, alpha: Float) {
        fillPaint.color = Color.argb((235 * alpha).toInt(), 255, 255, 255)
        val cx = rect.centerX()
        val cy = rect.centerY()
        val s = rect.width() * 0.18f
        canvas.drawRect(cx + s * 0.9f, cy - s * 1.6f, cx + s * 1.6f, cy + s * 1.6f, fillPaint)
        val path = android.graphics.Path().apply {
            moveTo(cx - s * 1.1f, cy - s * 1.6f)
            lineTo(cx + s * 0.2f, cy)
            lineTo(cx - s * 1.1f, cy + s * 1.6f)
            close()
        }
        canvas.drawPath(path, fillPaint)
    }

    private fun drawPlayGlyph(canvas: Canvas, rect: RectF, color: Int) {
        fillPaint.color = color
        val cx = rect.centerX()
        val cy = rect.centerY()
        val s = rect.width() * 0.20f
        canvas.drawPath(android.graphics.Path().apply {
            moveTo(cx - s * 0.7f, cy - s * 1.1f)
            lineTo(cx + s * 1.2f, cy)
            lineTo(cx - s * 0.7f, cy + s * 1.1f)
            close()
        }, fillPaint)
    }

    private fun drawPauseGlyph(canvas: Canvas, rect: RectF, color: Int) {
        fillPaint.color = color
        val cx = rect.centerX()
        val cy = rect.centerY()
        val s = rect.width() * 0.18f
        canvas.drawRoundRect(cx - s * 1.1f, cy - s * 1.2f, cx - s * 0.2f, cy + s * 1.2f, s * 0.3f, s * 0.3f, fillPaint)
        canvas.drawRoundRect(cx + s * 0.2f, cy - s * 1.2f, cx + s * 1.1f, cy + s * 1.2f, s * 0.3f, s * 0.3f, fillPaint)
    }

    private fun drawArtwork(canvas: Canvas, rect: RectF, accent: Int, alpha: Float) {
        val bitmap: Bitmap = activity?.artwork ?: run {
            fillPaint.color = Color.argb((60 * alpha).toInt(), 255, 255, 255)
            canvas.drawRoundRect(rect, dp(10f), dp(10f), fillPaint)
            IconPainter.draw(canvas, ActivityKind.MEDIA, rect, Color.argb((180 * alpha).toInt(), 255, 255, 255), dp(2f))
            return
        }
        val shader = BitmapShader(bitmap, Shader.TileMode.CLAMP, Shader.TileMode.CLAMP)
        val scale = max(rect.width() / bitmap.width, rect.height() / bitmap.height)
        val matrix = Matrix()
        matrix.setScale(scale, scale)
        matrix.postTranslate(
            rect.centerX() - bitmap.width * scale / 2f,
            rect.centerY() - bitmap.height * scale / 2f,
        )
        shader.setLocalMatrix(matrix)
        fillPaint.shader = shader
        fillPaint.color = Color.argb((255 * alpha).toInt(), 255, 255, 255)
        canvas.drawRoundRect(rect, dp(10f), dp(10f), fillPaint)
        fillPaint.shader = null
    }

    // ----------------------------------------------------------------- layout

    private fun applyTargets() {
        val compact = geometry.compactSize(settings)
        val expandedSize = geometry.expandedSize(settings)
        val targetW = if (expanded) expandedSize.width else compact.width
        val targetH = if (expanded) expandedSize.height else compact.height
        val targetR = if (expanded) geometry.expandedRadius(settings) else geometry.compactRadius(settings, compact.height)

        widthSpring.target = targetW
        heightSpring.target = targetH
        radiusSpring.target = targetR
        expandSpring.target = if (expanded) 1f else 0f
        switchSpring.target = 1f
        val hide = activity == null && geometry.shouldHideWhenIdle(settings)
        idleSpring.target = if (hide) 0f else 1f
    }

    private fun snapAll() {
        widthSpring.snap(widthSpring.target)
        heightSpring.snap(heightSpring.target)
        radiusSpring.snap(radiusSpring.target)
        expandSpring.snap(expandSpring.target)
        switchSpring.snap(1f)
        idleSpring.snap(idleSpring.target)
        pressSpring.snap(1f)
        updateWindowLayout()
        invalidate()
    }

    private fun step(dt: Float): Boolean {
        var moving = false
        val response = if (expanded) Springs.OPEN_RESPONSE else Springs.CLOSE_RESPONSE
        val damping = if (expanded) Springs.OPEN_DAMPING else Springs.CLOSE_DAMPING
        if (widthSpring.step(dt, response, damping)) moving = true
        if (heightSpring.step(dt, response, damping)) moving = true
        if (radiusSpring.step(dt, response, damping)) moving = true
        if (expandSpring.step(dt, Springs.OPEN_RESPONSE, Springs.OPEN_DAMPING)) moving = true
        if (switchSpring.step(dt, Springs.SWITCH_RESPONSE, Springs.SWITCH_DAMPING)) moving = true
        if (idleSpring.step(dt, Springs.SWITCH_RESPONSE, Springs.SWITCH_DAMPING)) moving = true
        if (pressSpring.step(dt, 0.22f, 1.0f)) moving = true
        updateWindowLayout()
        return moving
    }

    private fun needsContinuous(): Boolean {
        val act = activity ?: return false
        return !settings.reduceMotion && act.kind == ActivityKind.MEDIA && act.playing == true
    }

    private fun updateWindowLayout() {
        if (!isAttachedToWindow) return
        val lp = layoutParams as? WindowManager.LayoutParams ?: return
        val w = widthSpring.value.toInt().coerceAtLeast(1)
        val h = heightSpring.value.toInt().coerceAtLeast(1)
        val cx = geometry.centerX(settings, w.toFloat())
        val top = geometry.topFor(settings, h.toFloat())
        val left = geometry.leftFor(cx, w.toFloat())
        if (lp.width == w && lp.height == h && lp.x == left && lp.y == top) return
        lp.width = w
        lp.height = h
        lp.x = left
        lp.y = top
        val wm = context.getSystemService(Context.WINDOW_SERVICE) as WindowManager
        wm.updateViewLayout(this, lp)
    }

    private fun ensureRunning() {
        if (settings.reduceMotion) {
            snapAll()
            return
        }
        if (!running && isAttachedToWindow) {
            running = true
            lastNanos = 0L
            lastContinuousDraw = 0L
            choreographer.postFrameCallback(frameCallback)
        }
    }

    private fun dp(v: Float): Float = DisplayUtil.dp(context, v)
}
