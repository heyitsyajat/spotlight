package com.spotlight.island.settings

/** How the compact island behaves when nothing is happening. */
enum class IslandStyle {
    /** Always visible pill hugging the top edge. */
    PILL,

    /** Always visible, with a flatter top that reads as a notch. */
    NOTCH,

    /** Only appears while there is a live activity. */
    ON_ACTIVITY,
}

/**
 * User-facing configuration. Defaults are chosen so the island is useful on first
 * launch and no permission is required for the local activities (timer, battery).
 */
data class IslandSettings(
    val enabled: Boolean = true,
    val style: IslandStyle = IslandStyle.PILL,

    // Position / size (dp). Zero means "derive from the cutout automatically".
    val offsetXDp: Int = 0,
    val offsetYDp: Int = 0,
    val widthDp: Int = 0,
    val heightDp: Int = 0,
    val expandedHeightDp: Int = 232,
    val cornerRadiusDp: Int = 0,

    // Appearance
    val glass: Boolean = true,
    val blur: Boolean = true,
    val transparency: Float = 0.92f,
    val reduceMotion: Boolean = false,
    val darkTheme: Boolean? = null,

    // Interaction
    val autoExpandImportant: Boolean = true,
    val tapOutsideDismiss: Boolean = true,

    // Activity toggles
    val mediaEnabled: Boolean = true,
    val notificationsEnabled: Boolean = true,
    val timerEnabled: Boolean = true,
    val chargingEnabled: Boolean = true,
    val privacyEnabled: Boolean = true,
    val callsEnabled: Boolean = true,

    // Longer-term roadmap (off by default so first-run permission prompts stay minimal)
    val calendarEnabled: Boolean = false,
    val bluetoothEnabled: Boolean = false,
    val navigationEnabled: Boolean = false,
    val alarmsEnabled: Boolean = false,
)
