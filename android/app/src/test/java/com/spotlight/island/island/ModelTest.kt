package com.spotlight.island.island

import org.junit.Assert.assertEquals
import org.junit.Test

class ModelTest {

    @Test
    fun progressFallsBackToPositionAndDuration() {
        val activity = IslandActivity(
            id = "media",
            kind = ActivityKind.MEDIA,
            priority = Priorities.MEDIA,
            title = "Track",
            positionMs = 30_000L,
            durationMs = 120_000L,
        )
        assertEquals(0.25f, activity.progressFraction(), 0.001f)
    }

    @Test
    fun explicitProgressWins() {
        val activity = IslandActivity(
            id = "timer",
            kind = ActivityKind.TIMER,
            priority = Priorities.TIMER,
            title = "Timer",
            progress = 0.75f,
            positionMs = 10L,
            durationMs = 100L,
        )
        assertEquals(0.75f, activity.progressFraction(), 0.001f)
    }

    @Test
    fun expiryIsHonoured() {
        val activity = IslandActivity(
            id = "x",
            kind = ActivityKind.GENERIC,
            priority = Priorities.GENERIC,
            title = "x",
            expiresAt = 500L,
        )
        assertEquals(false, activity.isExpired(499L))
        assertEquals(true, activity.isExpired(500L))
    }

    @Test
    fun coordinatorPicksHighestPriority() {
        val coordinator = ActivityCoordinator()
        coordinator.set("media", IslandActivity("media", ActivityKind.MEDIA, Priorities.MEDIA, "m"))
        coordinator.set("call", IslandActivity("call", ActivityKind.CALL, Priorities.CALL, "c"))
        assertEquals("call", coordinator.primary(0L)?.id)
        coordinator.clear("call")
        assertEquals("media", coordinator.primary(0L)?.id)
    }

    @Test
    fun coordinatorDropsExpiredActivities() {
        val coordinator = ActivityCoordinator()
        coordinator.set("old", IslandActivity("old", ActivityKind.GENERIC, Priorities.GENERIC, "o", expiresAt = 100L))
        coordinator.set("new", IslandActivity("new", ActivityKind.GENERIC, Priorities.GENERIC, "n"))
        assertEquals("new", coordinator.primary(200L)?.id)
    }
}
