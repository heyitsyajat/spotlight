package com.spotlight.island.ui

import android.Manifest
import android.content.Intent
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.provider.Settings
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.FilterChip
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Slider
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.core.content.ContextCompat
import androidx.lifecycle.Lifecycle
import androidx.lifecycle.compose.LifecycleEventEffect
import androidx.lifecycle.compose.collectAsStateWithLifecycle
import com.spotlight.island.service.IslandNotificationService
import com.spotlight.island.service.IslandService
import com.spotlight.island.settings.IslandSettings
import com.spotlight.island.settings.IslandStyle
import com.spotlight.island.settings.SettingsRepository
import kotlinx.coroutines.launch

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun MainScreen(repository: SettingsRepository) {
    val settings by repository.settings.collectAsStateWithLifecycle(initialValue = IslandSettings())
    val context = LocalContext.current
    val scope = rememberCoroutineScope()

    var overlayGranted by remember { mutableStateOf(Settings.canDrawOverlays(context)) }
    var listenerEnabled by remember { mutableStateOf(IslandNotificationService.isEnabled(context)) }
    var notificationsGranted by remember {
        mutableStateOf(
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                ContextCompat.checkSelfPermission(
                    context,
                    Manifest.permission.POST_NOTIFICATIONS,
                ) == PackageManager.PERMISSION_GRANTED
            } else {
                true
            },
        )
    }

    val notificationPermission = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestPermission(),
    ) { granted -> notificationsGranted = granted }

    LifecycleEventEffect(Lifecycle.Event.ON_RESUME) {
        overlayGranted = Settings.canDrawOverlays(context)
        listenerEnabled = IslandNotificationService.isEnabled(context)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            notificationsGranted = ContextCompat.checkSelfPermission(
                context,
                Manifest.permission.POST_NOTIFICATIONS,
            ) == PackageManager.PERMISSION_GRANTED
        }
        if (settings.enabled && overlayGranted) IslandService.start(context)
    }

    fun update(transform: (IslandSettings) -> IslandSettings) {
        scope.launch { repository.update(transform) }
    }

    Column(
        modifier = Modifier
            .fillMaxSize()
            .verticalScroll(rememberScrollState())
            .padding(horizontal = 20.dp),
    ) {
        Spacer(Modifier.height(28.dp))
        Text("Spotlight", style = MaterialTheme.typography.headlineMedium, fontWeight = FontWeight.SemiBold)
        Text(
            "Dynamic Island for Android",
            style = MaterialTheme.typography.bodyMedium,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
        Spacer(Modifier.height(20.dp))

        SectionCard("Island") {
            ToggleRow(
                title = "Dynamic Island",
                description = "Show live activities around your camera cutout.",
                checked = settings.enabled,
            ) { enabled ->
                update { it.copy(enabled = enabled) }
                if (enabled) {
                    if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU && !notificationsGranted) {
                        notificationPermission.launch(Manifest.permission.POST_NOTIFICATIONS)
                    }
                    if (Settings.canDrawOverlays(context)) IslandService.start(context)
                } else {
                    IslandService.stop(context)
                }
            }

            Text(
                "Style",
                style = MaterialTheme.typography.labelLarge,
                modifier = Modifier.padding(top = 14.dp, bottom = 6.dp),
            )
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                IslandStyle.entries.forEach { style ->
                    FilterChip(
                        selected = settings.style == style,
                        onClick = { update { it.copy(style = style) } },
                        label = { Text(style.label()) },
                    )
                }
            }

            IslandPreview(settings)

            SliderRow(
                title = "Horizontal offset",
                value = settings.offsetXDp.toFloat(),
                range = -100f..100f,
            ) { v -> update { it.copy(offsetXDp = v.toInt()) } }
            SliderRow(
                title = "Vertical offset",
                value = settings.offsetYDp.toFloat(),
                range = -40f..80f,
            ) { v -> update { it.copy(offsetYDp = v.toInt()) } }
            SliderRow(
                title = "Island width",
                value = settings.widthDp.toFloat(),
                range = 0f..200f,
                autoLabel = "Automatic",
            ) { v -> update { it.copy(widthDp = v.toInt()) } }
            SliderRow(
                title = "Island height",
                value = settings.heightDp.toFloat(),
                range = 0f..80f,
                autoLabel = "Automatic",
            ) { v -> update { it.copy(heightDp = v.toInt()) } }
            SliderRow(
                title = "Expanded height",
                value = settings.expandedHeightDp.toFloat(),
                range = 160f..340f,
            ) { v -> update { it.copy(expandedHeightDp = v.toInt()) } }
        }

        SectionCard("Appearance") {
            SliderRow(
                title = "Transparency",
                value = settings.transparency,
                range = 0.35f..1f,
            ) { v -> update { it.copy(transparency = v) } }
            ToggleRow("Liquid Glass rim", "Specular edge and sheen.", settings.glass) {
                update { s -> s.copy(glass = it) }
            }
            ToggleRow("Background blur", "Blur what is behind the island (Android 12+).", settings.blur) {
                update { s -> s.copy(blur = it) }
            }
            ToggleRow("Reduce motion", "Snap instead of animating.", settings.reduceMotion) {
                update { s -> s.copy(reduceMotion = it) }
            }
        }

        SectionCard("Permissions") {
            PermissionRow(
                title = "Display over other apps",
                description = "Required to draw the island around the camera cutout.",
                granted = overlayGranted,
                actionLabel = "Allow",
            ) {
                context.startActivity(
                    Intent(
                        Settings.ACTION_MANAGE_OVERLAY_PERMISSION,
                        Uri.parse("package:${context.packageName}"),
                    ),
                )
            }
            PermissionRow(
                title = "Notification access",
                description = "Required for media controls and notification previews.",
                granted = listenerEnabled,
                actionLabel = "Allow",
            ) {
                context.startActivity(Intent(Settings.ACTION_NOTIFICATION_LISTENER_SETTINGS))
            }
            PermissionRow(
                title = "Notifications",
                description = "Required for the ongoing island notification.",
                granted = notificationsGranted,
                actionLabel = "Allow",
            ) {
                if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                    notificationPermission.launch(Manifest.permission.POST_NOTIFICATIONS)
                }
            }
        }

        SectionCard("Activities") {
            ToggleRow("Media playback", "Now playing, controls and album art.", settings.mediaEnabled) {
                update { s -> s.copy(mediaEnabled = it) }
            }
            ToggleRow("Notifications", "Intelligent previews.", settings.notificationsEnabled) {
                update { s -> s.copy(notificationsEnabled = it) }
            }
            ToggleRow("Timer", "Countdown and stopwatch.", settings.timerEnabled) {
                update { s -> s.copy(timerEnabled = it) }
            }
            ToggleRow("Charging and battery", "Level, charging and low battery.", settings.chargingEnabled) {
                update { s -> s.copy(chargingEnabled = it) }
            }
            ToggleRow("Camera and microphone", "Privacy indicators.", settings.privacyEnabled) {
                update { s -> s.copy(privacyEnabled = it) }
            }
            ToggleRow("Calls", "Incoming and ongoing calls.", settings.callsEnabled) {
                update { s -> s.copy(callsEnabled = it) }
            }
        }

        SectionCard("About") {
            Text(
                "Spotlight for Android brings the Dynamic Island experience to your phone. " +
                    "It is independent from Spotlight for Windows and shares only the visual identity.",
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }

        Spacer(Modifier.height(28.dp))
    }
}

@Composable
private fun SectionCard(title: String, content: @Composable () -> Unit) {
    Card(
        modifier = Modifier
            .fillMaxWidth()
            .padding(bottom = 16.dp),
        colors = CardDefaults.cardColors(
            containerColor = MaterialTheme.colorScheme.surfaceVariant,
        ),
    ) {
        Column(Modifier.padding(18.dp)) {
            Text(
                title,
                style = MaterialTheme.typography.titleMedium,
                fontWeight = FontWeight.SemiBold,
                modifier = Modifier.padding(bottom = 10.dp),
            )
            content()
        }
    }
}

@Composable
private fun ToggleRow(
    title: String,
    description: String,
    checked: Boolean,
    onCheckedChange: (Boolean) -> Unit,
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(Modifier.weight(1f)) {
            Text(title, style = MaterialTheme.typography.bodyLarge)
            Text(
                description,
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
        Switch(checked = checked, onCheckedChange = onCheckedChange)
    }
}

@Composable
private fun PermissionRow(
    title: String,
    description: String,
    granted: Boolean,
    actionLabel: String,
    onAction: () -> Unit,
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 6.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(Modifier.weight(1f)) {
            Text(title, style = MaterialTheme.typography.bodyLarge)
            Text(
                description,
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
        if (granted) {
            Text(
                "On",
                style = MaterialTheme.typography.labelLarge,
                color = MaterialTheme.colorScheme.primary,
                modifier = Modifier.padding(end = 8.dp),
            )
        } else {
            OutlinedButton(onClick = onAction) { Text(actionLabel) }
        }
    }
}

@Composable
private fun SliderRow(
    title: String,
    value: Float,
    range: ClosedFloatingPointRange<Float>,
    autoLabel: String? = null,
    onFinished: (Float) -> Unit,
) {
    var local by remember(value) { mutableStateOf(value) }
    Column(Modifier.padding(vertical = 6.dp)) {
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
        ) {
            Text(title, style = MaterialTheme.typography.bodyLarge)
            Text(
                if (autoLabel != null && local <= 0f) autoLabel else "${local.toInt()}",
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
        Slider(
            value = local,
            onValueChange = { local = it },
            valueRange = range,
            onValueChangeFinished = { onFinished(local) },
        )
    }
}

private fun IslandStyle.label(): String = when (this) {
    IslandStyle.PILL -> "Pill"
    IslandStyle.NOTCH -> "Notch"
    IslandStyle.ON_ACTIVITY -> "On activity"
}
