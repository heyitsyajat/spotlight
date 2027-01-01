# Spotlight for Android

An Android Dynamic Island that lives around the phone's front-camera cutout. It is
a **separate application** from Spotlight for Windows: it shares the Spotlight
visual identity and interaction ideas, but none of the Windows source code.

The Windows application at `../src`, `../installer`, `../build.cmd` and the Windows
CI workflow are untouched by everything in this directory.

## Status

First iteration (Phase 1) delivers:

- A `TYPE_APPLICATION_OVERLAY` island whose compact size and position are derived
  at runtime from the platform's `DisplayCutout` geometry (no hardcoded dimensions).
- Compact and expanded states with spring-driven width/height/radius transitions.
- A Liquid Glass treatment (dark translucent body, sheen, specular rim) and
  background blur on Android 12+.
- Media playback via the system `MediaSessionManager` / `MediaController`: artwork,
  title/artist, progress, play/pause, next/previous, and an expanded player.
- Tap to expand, tap the scrim (or the island) to collapse, press feedback.
- A Compose settings screen with progressive permission requests, appearance and
  alignment controls, and a live island preview.
- An activity coordinator that prioritises simultaneous activities (media today,
  with the model ready for calls, timers, charging and privacy).

Not yet implemented (roadmap): calls, timers/stopwatch, charging/battery, camera/mic
privacy indicators, notifications, calendar, Bluetooth/earphones, navigation and
alarm parsing. These are represented in the settings and the activity model, and
are enabled progressively — the app never pretends they work.

## Requirements

- Android 8.0 (API 26) or newer. Primary development target: Android 15 (API 35).
- Android Studio Ladybug or newer, or JDK 17 + Gradle for command-line builds.

## Build

```bash
cd android
./gradlew :app:assembleDebug
# APK: app/build/outputs/apk/debug/app-debug.apk
```

Unit tests (pure Kotlin logic, no device needed):

```bash
./gradlew :app:testDebugUnitTest
```

## Permissions (progressive)

1. **Display over other apps** — requested only when you enable the island.
2. **Notifications** — requested with the island toggle (Android 13+).
3. **Notification access** — requested only if you enable media controls or
   notification previews. This is what lets Android expose the active media
   session to the app; without it the media feature stays off.

No accessibility service is used, and no camera/microphone permission is
requested by the app itself.

## Layout

```
app/src/main/java/com/spotlight/island/
├── island/       IslandView, springs, geometry, glass + icon painters, activity model
├── service/      IslandService (overlay), IslandNotificationService (media + notifications)
├── monitors/     MediaSessionMonitor
├── settings/     DataStore-backed settings model and repository
├── ui/           Compose settings, theme, live preview
└── util/         Cutout detection, accent colour
```
