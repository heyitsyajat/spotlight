# Spotlight for Android — release rules.
# The release build is currently not minified; these rules are placeholders for
# future shrinking and for the notification-listener / overlay entry points.

-keep class com.spotlight.island.service.** { *; }
-keep class com.spotlight.island.monitors.** { *; }
-dontwarn androidx.compose.**
