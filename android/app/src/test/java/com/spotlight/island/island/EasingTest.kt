package com.spotlight.island.island

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class EasingTest {

    @Test
    fun endpointsAreExact() {
        assertEquals(0f, Easing.standard(0f), 0f)
        assertEquals(1f, Easing.standard(1f), 0f)
        assertEquals(0f, Easing.outExpo(0f), 0f)
        assertEquals(1f, Easing.outExpo(1f), 0f)
    }

    @Test
    fun standardEasingStaysInRange() {
        var t = 0f
        while (t <= 1f) {
            val v = Easing.standard(t)
            assertTrue("out of range at t=$t: $v", v >= 0f && v <= 1f)
            t += 0.05f
        }
    }

    @Test
    fun outExpoStartsFast() {
        // 1 - 2^(-10t): half-way at t=0.1, ~94% at t=0.4.
        assertEquals(0.5f, Easing.outExpo(0.1f), 1e-4f)
        assertTrue(Easing.outExpo(0.4f) > 0.9f)
        assertTrue(Easing.outExpo(0.2f) > Easing.outExpo(0.1f))
    }

    @Test
    fun outExpoStaysInRange() {
        var t = 0f
        while (t <= 1f) {
            val v = Easing.outExpo(t)
            assertTrue("out of range at t=$t: $v", v >= 0f && v <= 1f)
            t += 0.05f
        }
    }
}
