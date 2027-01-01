package com.spotlight.island.island

import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.min

/**
 * A single damped spring, integrated per frame.
 *
 * The integration is a semi-implicit Euler with sub-steps, so it stays stable at
 * both 60 Hz and 120 Hz. The parameters mirror the feel of the Windows island
 * (response in seconds, damping where 1.0 is critically damped and lower values
 * overshoot).
 */
class Spring(var value: Float, var velocity: Float = 0f) {

    var target: Float = value

    fun snap(target: Float) {
        this.target = target
        value = target
        velocity = 0f
    }

    /** Advances the spring. Returns true while it is still moving. */
    fun step(dtSec: Float, response: Float, damping: Float, eps: Float = 0.001f): Boolean {
        if (response <= 0f) {
            value = target
            velocity = 0f
            return false
        }
        val w = (2f * PI.toFloat()) / response
        val k = w * w
        val c = (4f * PI.toFloat() * damping) / response

        var remaining = dtSec.coerceIn(0f, 0.05f)
        while (remaining > 0f) {
            val h = min(remaining, 0.002f)
            velocity += (-k * (value - target) - c * velocity) * h
            value += velocity * h
            remaining -= h
        }

        val settled = abs(value - target) < eps && abs(velocity) < eps * 10f
        if (settled) {
            value = target
            velocity = 0f
        }
        return !settled
    }
}

object Springs {
    /** Opening the island: a soft, slightly lively spring. */
    const val OPEN_RESPONSE = 0.42f
    const val OPEN_DAMPING = 1.0f

    /** Closing: critically damped, never bounces past the pill. */
    const val CLOSE_RESPONSE = 0.45f
    const val CLOSE_DAMPING = 1.0f

    /** Switching between activities. */
    const val SWITCH_RESPONSE = 0.34f
    const val SWITCH_DAMPING = 0.88f
}

/** Core-Animation-style cubic-bezier easings used for fades and content offsets. */
object Easing {

    fun cubicBezier(t: Float, x1: Float, y1: Float, x2: Float, y2: Float): Float {
        if (t <= 0f) return 0f
        if (t >= 1f) return 1f
        val u = solveU(t, x1, x2)
        return bezierY(u, y1, y2)
    }

    /** CAMediaTimingFunctionName.default */
    fun standard(t: Float): Float = cubicBezier(t, 0.25f, 0.1f, 0.25f, 1f)

    fun easeOut(t: Float): Float = cubicBezier(t, 0f, 0f, 0.58f, 1f)

    fun easeInOut(t: Float): Float = cubicBezier(t, 0.42f, 0f, 0.58f, 1f)

    fun outExpo(t: Float): Float {
        if (t <= 0f) return 0f
        if (t >= 1f) return 1f
        return 1f - Math.pow(2.0, -10.0 * t.toDouble()).toFloat()
    }

    private fun bezierX(u: Float, x1: Float, x2: Float): Float {
        val v = 1f - u
        return 3f * v * v * u * x1 + 3f * v * u * u * x2 + u * u * u
    }

    private fun bezierY(u: Float, y1: Float, y2: Float): Float {
        val v = 1f - u
        return 3f * v * v * u * y1 + 3f * v * u * u * y2 + u * u * u
    }

    private fun solveU(t: Float, x1: Float, x2: Float): Float {
        var u = t
        for (i in 0 until 8) {
            val err = bezierX(u, x1, x2) - t
            val d = 3f * (1f - u) * (1f - u) * x1 + 6f * (1f - u) * u * (x2 - x1) + 3f * u * u * (1f - x2)
            if (abs(err) < 1e-4f) break
            if (abs(d) < 1e-6f) break
            u -= err / d
        }
        if (u < 0f || u > 1f) {
            var lo = 0f
            var hi = 1f
            u = t
            for (i in 0 until 24) {
                val x = bezierX(u, x1, x2)
                if (abs(x - t) < 1e-5f) break
                if (x < t) lo = u else hi = u
                u = (lo + hi) / 2f
            }
        }
        return u
    }
}
