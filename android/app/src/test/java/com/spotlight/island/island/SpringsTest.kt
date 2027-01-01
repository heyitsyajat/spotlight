package com.spotlight.island.island

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class SpringsTest {

    @Test
    fun springSettlesOnTarget() {
        val spring = Spring(0f)
        spring.target = 1f
        var t = 0f
        while (t < 2f) {
            spring.step(1f / 60f, Springs.OPEN_RESPONSE, Springs.OPEN_DAMPING)
            t += 1f / 60f
        }
        assertEquals(1f, spring.value, 0.02f)
        assertEquals(0f, spring.velocity, 0.02f)
    }

    @Test
    fun criticallyDampedSpringDoesNotOvershoot() {
        val spring = Spring(0f)
        spring.target = 1f
        var t = 0f
        var max = 0f
        while (t < 2f) {
            spring.step(1f / 60f, Springs.CLOSE_RESPONSE, Springs.CLOSE_DAMPING)
            if (spring.value > max) max = spring.value
            t += 1f / 60f
        }
        assertTrue("overshot to $max", max <= 1.05f)
    }

    @Test
    fun snapJumpsToTarget() {
        val spring = Spring(0.2f)
        spring.snap(3f)
        assertEquals(3f, spring.value, 0f)
        assertEquals(3f, spring.target, 0f)
        assertEquals(0f, spring.velocity, 0f)
    }

    @Test
    fun springRetargetsMidFlight() {
        val spring = Spring(0f)
        spring.target = 1f
        repeat(10) { spring.step(1f / 60f, Springs.OPEN_RESPONSE, Springs.OPEN_DAMPING) }
        spring.target = 0f
        var t = 0f
        while (t < 2f) {
            spring.step(1f / 60f, Springs.CLOSE_RESPONSE, Springs.CLOSE_DAMPING)
            t += 1f / 60f
        }
        assertEquals(0f, spring.value, 0.02f)
    }
}
