package com.spotlight.island.island

import java.util.concurrent.ConcurrentHashMap

/**
 * Holds every live activity and picks the one the island should show.
 *
 * This is deliberately small in the first iteration: the primary activity is the
 * highest-priority non-expired entry. The map is keyed by activity id so a monitor
 * can replace or clear its own activity without affecting the others, which is what
 * makes simultaneous activities and smooth switching possible.
 */
class ActivityCoordinator {

    private val activities = ConcurrentHashMap<String, IslandActivity>()

    fun set(id: String, activity: IslandActivity?) {
        if (activity == null) activities.remove(id) else activities[id] = activity
    }

    fun clear(id: String) {
        activities.remove(id)
    }

    fun clearAll() {
        activities.clear()
    }

    fun primary(now: Long): IslandActivity? {
        tick(now)
        return activities.values.maxByOrNull { it.priority }
    }

    fun secondaries(now: Long, excluding: String?): List<IslandActivity> {
        tick(now)
        return activities.values
            .filter { it.id != excluding }
            .sortedByDescending { it.priority }
    }

    fun activeCount(): Int = activities.size

    private fun tick(now: Long) {
        val it = activities.entries.iterator()
        while (it.hasNext()) {
            val entry = it.next()
            if (entry.value.isExpired(now)) it.remove()
        }
    }
}
