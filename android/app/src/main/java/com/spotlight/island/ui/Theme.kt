package com.spotlight.island.ui

import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

private val SpotlightDark = darkColorScheme(
    primary = Color(0xFF8E9BFF),
    onPrimary = Color(0xFF10142A),
    primaryContainer = Color(0xFF2A3160),
    onPrimaryContainer = Color(0xFFE2E4FF),
    background = Color(0xFF08080C),
    onBackground = Color(0xFFE8E9F0),
    surface = Color(0xFF121218),
    onSurface = Color(0xFFE8E9F0),
    surfaceVariant = Color(0xFF1C1C25),
    onSurfaceVariant = Color(0xFFB4B7C6),
    outline = Color(0xFF3A3B48),
)

private val SpotlightLight = lightColorScheme(
    primary = Color(0xFF4A55B8),
    onPrimary = Color(0xFFFFFFFF),
    primaryContainer = Color(0xFFE2E4FF),
    onPrimaryContainer = Color(0xFF10142A),
    background = Color(0xFFFAFAFC),
    onBackground = Color(0xFF14151C),
    surface = Color(0xFFFFFFFF),
    onSurface = Color(0xFF14151C),
    surfaceVariant = Color(0xFFEDEDF3),
    onSurfaceVariant = Color(0xFF5A5C6B),
    outline = Color(0xFFC7C8D3),
)

@Composable
fun SpotlightTheme(
    darkTheme: Boolean? = null,
    content: @Composable () -> Unit,
) {
    val useDark = darkTheme ?: isSystemInDarkTheme()
    MaterialTheme(
        colorScheme = if (useDark) SpotlightDark else SpotlightLight,
        content = content,
    )
}
