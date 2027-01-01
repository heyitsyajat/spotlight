package com.spotlight.island.settings

import android.content.Context
import androidx.datastore.core.DataStore
import androidx.datastore.preferences.core.Preferences
import androidx.datastore.preferences.core.booleanPreferencesKey
import androidx.datastore.preferences.core.edit
import androidx.datastore.preferences.core.floatPreferencesKey
import androidx.datastore.preferences.core.intPreferencesKey
import androidx.datastore.preferences.preferencesDataStore
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.first
import kotlinx.coroutines.flow.map

private val Context.settingsDataStore: DataStore<Preferences> by preferencesDataStore(
    name = "spotlight_settings",
)

/**
 * Typed access to the Spotlight settings file. A single DataStore instance is
 * shared by the settings UI and the island service, so a change made in the UI is
 * applied by the service on the next emission.
 */
class SettingsRepository(private val context: Context) {

    private object Keys {
        val ENABLED = booleanPreferencesKey("enabled")
        val STYLE = intPreferencesKey("style")
        val OFFSET_X = intPreferencesKey("offset_x_dp")
        val OFFSET_Y = intPreferencesKey("offset_y_dp")
        val WIDTH = intPreferencesKey("width_dp")
        val HEIGHT = intPreferencesKey("height_dp")
        val EXPANDED_HEIGHT = intPreferencesKey("expanded_height_dp")
        val CORNER_RADIUS = intPreferencesKey("corner_radius_dp")
        val GLASS = booleanPreferencesKey("glass")
        val BLUR = booleanPreferencesKey("blur")
        val TRANSPARENCY = floatPreferencesKey("transparency")
        val REDUCE_MOTION = booleanPreferencesKey("reduce_motion")
        val DARK_THEME = booleanPreferencesKey("dark_theme")
        val AUTO_EXPAND = booleanPreferencesKey("auto_expand")
        val TAP_OUTSIDE = booleanPreferencesKey("tap_outside_dismiss")
        val MEDIA = booleanPreferencesKey("media_enabled")
        val NOTIFICATIONS = booleanPreferencesKey("notifications_enabled")
        val TIMER = booleanPreferencesKey("timer_enabled")
        val CHARGING = booleanPreferencesKey("charging_enabled")
        val PRIVACY = booleanPreferencesKey("privacy_enabled")
        val CALLS = booleanPreferencesKey("calls_enabled")
        val CALENDAR = booleanPreferencesKey("calendar_enabled")
        val BLUETOOTH = booleanPreferencesKey("bluetooth_enabled")
        val NAVIGATION = booleanPreferencesKey("navigation_enabled")
        val ALARMS = booleanPreferencesKey("alarms_enabled")
    }

    val settings: Flow<IslandSettings> = context.settingsDataStore.data.map { p ->
        IslandSettings(
            enabled = p[Keys.ENABLED] ?: true,
            style = styleOf(p[Keys.STYLE] ?: IslandStyle.PILL.ordinal),
            offsetXDp = p[Keys.OFFSET_X] ?: 0,
            offsetYDp = p[Keys.OFFSET_Y] ?: 0,
            widthDp = p[Keys.WIDTH] ?: 0,
            heightDp = p[Keys.HEIGHT] ?: 0,
            expandedHeightDp = p[Keys.EXPANDED_HEIGHT] ?: 232,
            cornerRadiusDp = p[Keys.CORNER_RADIUS] ?: 0,
            glass = p[Keys.GLASS] ?: true,
            blur = p[Keys.BLUR] ?: true,
            transparency = p[Keys.TRANSPARENCY] ?: 0.92f,
            reduceMotion = p[Keys.REDUCE_MOTION] ?: false,
            darkTheme = p[Keys.DARK_THEME],
            autoExpandImportant = p[Keys.AUTO_EXPAND] ?: true,
            tapOutsideDismiss = p[Keys.TAP_OUTSIDE] ?: true,
            mediaEnabled = p[Keys.MEDIA] ?: true,
            notificationsEnabled = p[Keys.NOTIFICATIONS] ?: true,
            timerEnabled = p[Keys.TIMER] ?: true,
            chargingEnabled = p[Keys.CHARGING] ?: true,
            privacyEnabled = p[Keys.PRIVACY] ?: true,
            callsEnabled = p[Keys.CALLS] ?: true,
            calendarEnabled = p[Keys.CALENDAR] ?: false,
            bluetoothEnabled = p[Keys.BLUETOOTH] ?: false,
            navigationEnabled = p[Keys.NAVIGATION] ?: false,
            alarmsEnabled = p[Keys.ALARMS] ?: false,
        )
    }

    suspend fun current(): IslandSettings = settings.first()

    suspend fun update(transform: (IslandSettings) -> IslandSettings) {
        val next = transform(current())
        context.settingsDataStore.edit { p ->
            p[Keys.ENABLED] = next.enabled
            p[Keys.STYLE] = next.style.ordinal
            p[Keys.OFFSET_X] = next.offsetXDp
            p[Keys.OFFSET_Y] = next.offsetYDp
            p[Keys.WIDTH] = next.widthDp
            p[Keys.HEIGHT] = next.heightDp
            p[Keys.EXPANDED_HEIGHT] = next.expandedHeightDp
            p[Keys.CORNER_RADIUS] = next.cornerRadiusDp
            p[Keys.GLASS] = next.glass
            p[Keys.BLUR] = next.blur
            p[Keys.TRANSPARENCY] = next.transparency
            p[Keys.REDUCE_MOTION] = next.reduceMotion
            if (next.darkTheme != null) p[Keys.DARK_THEME] = next.darkTheme
            p[Keys.AUTO_EXPAND] = next.autoExpandImportant
            p[Keys.TAP_OUTSIDE] = next.tapOutsideDismiss
            p[Keys.MEDIA] = next.mediaEnabled
            p[Keys.NOTIFICATIONS] = next.notificationsEnabled
            p[Keys.TIMER] = next.timerEnabled
            p[Keys.CHARGING] = next.chargingEnabled
            p[Keys.PRIVACY] = next.privacyEnabled
            p[Keys.CALLS] = next.callsEnabled
            p[Keys.CALENDAR] = next.calendarEnabled
            p[Keys.BLUETOOTH] = next.bluetoothEnabled
            p[Keys.NAVIGATION] = next.navigationEnabled
            p[Keys.ALARMS] = next.alarmsEnabled
        }
    }

    private fun styleOf(ordinal: Int): IslandStyle =
        IslandStyle.entries.firstOrNull { it.ordinal == ordinal } ?: IslandStyle.PILL
}
