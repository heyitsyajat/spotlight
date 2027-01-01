package com.spotlight.island.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.PlayArrow
import androidx.compose.material3.Icon
import androidx.compose.runtime.Composable
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.res.colorResource
import androidx.compose.ui.unit.dp
import com.spotlight.island.R
import com.spotlight.island.settings.IslandSettings

/**
 * Live preview of the compact island. It reflects the appearance settings so a
 * change in the controls is visible immediately, without leaving the app.
 */
@Composable
fun IslandPreview(settings: IslandSettings) {
    val windowColor = colorResource(R.color.spotlight_window_dark)
    Box(
        modifier = Modifier
            .fillMaxWidth()
            .height(132.dp)
            .background(windowColor),
        contentAlignment = Alignment.TopCenter,
    ) {
        val height = if (settings.heightDp > 0) settings.heightDp.dp else 44.dp
        val width = if (settings.widthDp > 0) settings.widthDp.dp else 120.dp
        val shape = RoundedCornerShape(percent = 50)
        Box(
            modifier = Modifier
                .padding(top = 10.dp)
                .size(width = width, height = height)
                .clip(shape)
                .background(Color(0xFF0A0A10).copy(alpha = settings.transparency.coerceIn(0f, 1f)))
                .then(
                    if (settings.glass) {
                        Modifier.border(1.dp, Color.White.copy(alpha = 0.18f), shape)
                    } else {
                        Modifier
                    },
                ),
            contentAlignment = Alignment.CenterStart,
        ) {
            Icon(
                imageVector = Icons.Filled.PlayArrow,
                contentDescription = null,
                tint = Color.White.copy(alpha = 0.85f),
                modifier = Modifier.padding(start = width * 0.18f).size(16.dp),
            )
        }
    }
}
